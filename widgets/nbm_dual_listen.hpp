// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 396, registri di IW2DNI con SunSDR via TCI): regole del doppio ascolto (popup 7, radio +
// I/Q dell'SDR alla stessa frequenza), senza Qt Widgets, provate da tests/unit/common/test_nbm_dual_listen.cpp.
#ifndef NBM_DUAL_LISTEN_HPP
#define NBM_DUAL_LISTEN_HPP

#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace nbm
{
  namespace dual
  {
    // Chiave per riconoscere la stessa decodifica sulla radio e sull'SDR (S+R). Il nominativo in hash si scrive in
    // modi diversi: «<...>» se non risolto, «<IU8ABC>» se risolto, e DecodedText::message () toglie del tutto le
    // parentesi. Registro del 12/12: 0 S+R su 775 con «<>», anche a testo identico. Qui ogni parola fra parentesi
    // diventa «<>»; la radio va annotata col testo che le parentesi le ha ancora (DecodedText::message0 ()).
    // Solo una parola: nei messaggi brevi MSK144 «<K1ABC W9XYZ> R+03» le parentesi tengono due nominativi e QSO
    // diversi con lo stesso rapporto darebbero la stessa chiave (revisione del 12/12).
    inline QString key (QString msg)
    {
      static QRegularExpression const hashed {QStringLiteral ("<[^<> ]*>")};
      msg = msg.trimmed ().left (37);
      msg.replace (hashed, QStringLiteral ("<>"));
      return msg.simplified ();
    }

    // nominativo base: la parte piu' lunga fra le barre (IW2DNI/P -> IW2DNI, EA8/IW2DNI -> IW2DNI)
    inline QString baseCall (QString call)
    {
      call = call.trimmed ().toUpper ().remove (QLatin1Char ('<')).remove (QLatin1Char ('>'));
      QString best;
      for (auto const& part : call.split (QLatin1Char ('/'), Qt::SkipEmptyParts))
        if (part.size () > best.size ()) best = part;
      return best;
    }

    // la riga e' trasmessa da me? Messaggi standard «A B ...»: il mittente e' la seconda parola. Nei CQ («CQ B», «CQ DX
    // B», «CQ POTA B») e' l'ultima parola che non e' un locatore. Serve per scartare la nostra TX ascoltata dall'SDR.
    inline bool fromMe (QString const& msg, QString const& myCall)
    {
      auto const me = baseCall (myCall);
      if (me.isEmpty ()) return false;
      auto const w = msg.simplified ().toUpper ().split (QLatin1Char (' '), Qt::SkipEmptyParts);
      if (w.size () < 2) return false;
      if (w[0] == QLatin1String ("CQ") || w[0] == QLatin1String ("QRZ") || w[0] == QLatin1String ("DE"))
        {
          static QRegularExpression const grid {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$")};
          for (int i = w.size () - 1; i >= 1; --i)
            if (!grid.match (w[i]).hasMatch ()) return baseCall (w[i]) == me;
          return false;
        }
      return baseCall (w[1]) == me;
    }

    // popup 7: un periodo in cui abbiamo trasmesso non va al decoder del secondo canale. Lo stesso ricevitore della
    // radio sente la nostra TX a +40 dB e nient'altro (registro del 12/12: 18 righe «S» nostre su 19 periodi TX, 0
    // stazioni diverse); decodificarlo costa CPU e mette in Attivita' di banda, ALL.TXT e UDP la nostra riga come «S».
    // Conta la TX per piu' di meta' del periodo (campioni arrivati in TX): m_transmitting si spegne 100-200 ms dopo il
    // confine (in MSK144 fino a un tick di guiUpdate) e con l'orologio corretto la TX puo' sconfinare di qualche
    // secondo nel periodo vicino; quei pezzi non devono far saltare un periodo di RX (revisione del 12/12).
    // Con la «Pausa in TX» della voce 392 (JTSkimmer F20) la sorgente SDR manda zeri al posto del secondo canale sulla
    // banda della radio, anche a frequenza diversa e per mezzo secondo dopo la TX: silentFraction = parte del periodo
    // in silenzio digitale (nbm::wide::digitalSilence). Una sola decisione per periodo: la TX contata coi campioni e gli
    // zeri della pausa sono la stessa TX, il periodo si salta una volta sola e non si somma niente.
    enum class Skip {No, Transmitted, Paused};
    inline Skip skipPeriod (bool sameFreq, qint64 txSamples, qint64 periodSamples, double silentFraction = 0.0)
    {
      if (sameFreq && periodSamples > 0 && txSamples * 2 > periodSamples) return Skip::Transmitted;
      if (silentFraction > 0.5) return Skip::Paused;
      return Skip::No;
    }

    // secondi del giorno da «hhmmss» (prime 6 cifre), -1 se non e' un orario
    inline int secondsOfDay (QString const& hhmmss)
    {
      auto const t = hhmmss.trimmed ().left (6);
      bool ok = false;
      int const v = t.toInt (&ok);
      if (!ok || t.size () != 6) return -1;
      int const h = v / 10000, m = v / 100 % 100, s = v % 100;
      if (h > 23 || m > 59 || s > 59) return -1;
      return h * 3600 + m * 60 + s;
    }

    // S+R: la radio ha la stessa riga nello stesso periodo o in quello accanto (orologi un po' diversi). Prima valeva
    // tutto entro 2 minuti: un CQ ripetuto, sentito solo dall'SDR al periodo N+2, risultava S+R e spariva.
    // periodS col decimale (m_TRperiod): in FT4 (7,5 s) gli orari dei periodi sono 120000, 120007, 120015, quindi
    // due periodi accanto distano 7 o 8 s; si arrotonda per eccesso (revisione della sera: con int () era 7 e 8 s
    // davano «solo S»). Il periodo N+2 (15 s) resta escluso.
    inline bool samePeriod (int radioSod, int sdrSod, double periodS)
    {
      if (radioSod < 0 || sdrSod < 0 || !(periodS > 0)) return false;
      int d = std::abs (radioSod - sdrSod);
      d = std::min (d, 86400 - d);   // mezzanotte
      return d <= int (std::ceil (periodS));
    }

    // S+R, S o in attesa (revisione della sera, punto 10): MSHV puo' dare la riga dell'SDR prima che la radio finisca
    // la passata finale dello stesso periodo (su un PC a 2 core la radio trova le deboli verso i 16-17 s). Se la radio
    // non l'ha ancora e sta decodificando, la riga aspetta la fine della decodifica (o 4 s) e si ricontrolla.
    enum class Sr {Both, Hold, SdrOnly};

    // IC8TEM-Claude (31/12, voce 771, IK0NHT: «Manca il flag [S]?»): segno in fondo alla riga sentita solo dall'SDR, dopo le 37
    // colonne del messaggio. Prima era una «S» nuda. E' solo per la vista e per ALL.TXT: agli altri programmi va la riga senza
    inline QString sdrMark () {return QStringLiteral ("[S]");}
    inline QString withoutSdrMark (QString line)
    {
      auto const mark = QLatin1Char (' ') + sdrMark ();
      if (!line.endsWith (mark)) return line;
      line.chop (mark.size ());
      return line.trimmed ();   // senza il riempimento: il Reply di un altro programma torna solo se il testo e' uguale
    }

    // la riga doppia di una DXpedition, «A RR73; B <LUI> -10», a video sono due righi (DisplayText::displayDecodedText)
    inline QStringList shownRows (QString const& msg)
    {
      static QRegularExpression const compound {R"(^(\S+) RR73; (\S+) (<[^>]+>)\s*([+-]\d+)?)"};
      auto const m = compound.match (msg.trimmed ());
      if (!m.hasMatch ()) return {msg};
      return {m.captured (1) + ' ' + m.captured (3) + QStringLiteral (" RR73"),
              (m.captured (2) + ' ' + m.captured (3) + ' ' + m.captured (4)).trimmed ()};
    }
    inline Sr srVerdict (bool radioHasIt, bool radioDecoding)
    {
      if (radioHasIt) return Sr::Both;
      return radioDecoding ? Sr::Hold : Sr::SdrOnly;
    }
  }
}

#endif
