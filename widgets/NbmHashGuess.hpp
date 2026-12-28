// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 799, IC8TEM: «crea commit e compila» sulle idee dello studio di Signal DX, K9CJS; solo l'idea, codice
// nostro): chi c'e' forse dietro un mittente «<...>». In FT8/FT4 una stazione di solito resta sulla sua frequenza e nel suo
// periodo: se entro 5 minuti, entro 3 Hz e nello stesso periodo (pari o dispari) si e' letto in chiaro UN SOLO nominativo, il
// fumetto lo propone. SOLO INDICAZIONE: esce da qui verso il fumetto e basta. Mai in DX Call, messaggi TX, log, filtri o sequenza.
// Si calcola quando il mouse e' sopra la riga: alla decodifica non costa niente.
#ifndef NBM_HASH_GUESS_HPP
#define NBM_HASH_GUESS_HPP

#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>
#include <cstdlib>

namespace nbm
{
  namespace hashguess
  {
    constexpr int kWindowSecs = 300;
    constexpr int kMaxHz = 3;
    constexpr int kMaxLines = 400;   // righe guardate sopra e sotto

    inline QString unresolved () {return QStringLiteral ("<...>");}

    inline bool looksLikeCall (QString const& t)
    {
      static QRegularExpression const chars {QStringLiteral ("^[A-Z0-9/]{3,11}$")};
      static QRegularExpression const letter {QStringLiteral ("[A-Z]")}, digit {QStringLiteral ("[0-9]")};
      static QRegularExpression const no {QStringLiteral ("^([A-R]{2}[0-9]{2}|R?[0-9]+|RRR|RR73|73)$")};
      return chars.match (t).hasMatch () && t.contains (letter) && t.contains (digit) && !no.match (t).hasMatch ();
    }

    // nominativo che entra intero nei messaggi normali (28 bit): non viaggia mai come <...> verso un altro normale
    inline bool standardCall (QString const& t)
    {
      static QRegularExpression const re {QStringLiteral ("^([A-Z]|[A-Z][A-Z0-9]|[0-9][A-Z])[0-9][A-Z]{1,3}(/[PR])?$")};
      static QRegularExpression const special {QStringLiteral ("^(3DA0[A-Z]{1,3}|3X[A-Z][0-9][A-Z]{1,3})(/[PR])?$")};
      return re.match (t).hasMatch () || special.match (t).hasMatch ();
    }

    struct Line
    {
      bool valid {false};
      int secs {0};
      int hz {0};
      QChar mode;
      QString target, sender;   // sender «<...>» = da indovinare; vuoto = non riconosciuto
      int senderToken {-1};     // posto del mittente nel messaggio (per il fumetto)
    };

    inline QString bare (QString t)
    {
      if (t.size () > 2 && t.startsWith ('<') && t.endsWith ('>') && t != unresolved ()) t = t.mid (1, t.size () - 2);
      return t;
    }

    // «HHMMSS SNR DT FREQ ~  messaggio  paese»: solo FT8 (~) e FT4 (+)
    inline Line parse (QString const& text)
    {
      static QRegularExpression const re {
        QStringLiteral ("^\\s*(\\d{2})(\\d{2})(\\d{2})\\s+[-+]?\\d+\\s+[-+]?\\d+\\.\\d+\\s+(\\d+)\\s+([~+])\\s+(\\S.*)$")};
      static QRegularExpression const blanks {QStringLiteral ("\\s+")};
      Line l;
      auto const m = re.match (text);
      if (!m.hasMatch ()) return l;
      l.valid = true;
      l.secs = m.captured (1).toInt () * 3600 + m.captured (2).toInt () * 60 + m.captured (3).toInt ();
      l.hz = m.captured (4).toInt ();
      l.mode = m.captured (5).at (0);
      auto const t = m.captured (6).split (blanks, Qt::SkipEmptyParts);
      int at = 1;
      if (t.value (0) == QLatin1String ("CQ") || t.value (0) == QLatin1String ("QRZ") || t.value (0) == QLatin1String ("DE"))
        {
          // «CQ DX K1ABC», «CQ 145 K1ABC», «CQ TEST K1ABC»
          if (!looksLikeCall (bare (t.value (1))) && t.value (1) != unresolved ()) at = 2;
        }
      else if (t.value (1) == QLatin1String ("RR73;")) {at = 3; l.target = bare (t.value (2));}   // «K1ABC RR73; W9XYZ <KH1/KH7Z> -08»
      else
        {
          l.target = bare (t.value (0));
          if (!looksLikeCall (l.target) && l.target != unresolved ()) return l;   // testo libero
        }
      auto const s = bare (t.value (at));
      if (s == unresolved () || looksLikeCall (s)) {l.sender = s; l.senderToken = at;}
      return l;
    }

    inline bool samePeriod (Line const& a, Line const& b)
    {
      int const d = std::abs (a.secs - b.secs);
      return d % (a.mode == QLatin1Char {'~'} ? 30 : 15) == 0;   // FT4: 00, 07, 15, 22 (secondi troncati)
    }

    struct Guess {QString call; int hz {0}; int secs {0};};

    // lines: righe della finestra in ordine; at: la riga col <...>. call vuoto = nessun suggerimento
    inline Guess guess (QStringList const& lines, int at)
    {
      static QRegularExpression const bandRe {QStringLiteral ("\\b(\\d+(?:\\.\\d+)?(?:mm|cm|m))\\b")};
      if (at < 0 || at >= lines.size ()) return {};
      auto const me = parse (lines[at]);
      if (!me.valid || me.sender != unresolved ()) return {};
      int const from = qMax (0, at - kMaxLines), to = qMin (lines.size () - 1, at + kMaxLines);
      // la banda di ogni riga la dice il separatore «------ ... 20m ...» che ha sopra
      QVector<QString> bands (to - from + 1);
      QString band;
      for (int i = from; i <= to; ++i)
        {
          if (lines[i].contains (QLatin1String ("----")))
            {
              auto const m = bandRe.match (lines[i]);
              if (m.hasMatch ()) band = m.captured (1);
            }
          bands[i - from] = band;
        }
      auto const& myBand = bands[at - from];
      Guess best;
      int bestAge = kWindowSecs + 1;
      for (int i = from; i <= to; ++i)
        {
          if (i == at) continue;
          auto const l = parse (lines[i]);
          if (!l.valid || l.mode != me.mode || l.sender.isEmpty () || l.sender == unresolved ()) continue;
          if (std::abs (l.hz - me.hz) > kMaxHz || !samePeriod (l, me)) continue;
          int age = std::abs (l.secs - me.secs);
          age = qMin (age, 86400 - age);   // a cavallo della mezzanotte
          if (age > kWindowSecs) continue;
          auto const& b = bands[i - from];
          if (!b.isEmpty () && !myBand.isEmpty () && b != myBand) continue;
          if (l.sender == me.target) continue;
          if (!best.call.isEmpty () && best.call != l.sender) return {};   // due stazioni: non si sa quale
          if (age < bestAge) {best = {l.sender, l.hz, l.secs}; bestAge = age;}
        }
      // a un nominativo normale il mittente arriva come <...> solo se e' lungo o barrato
      if (!best.call.isEmpty () && standardCall (me.target) && standardCall (best.call)) return {};
      return best;
    }

    // posizione nel testo della riga di «<...>» del mittente; -1 se il mittente non e' da indovinare
    inline int senderPosition (QString const& text)
    {
      auto const l = parse (text);
      if (!l.valid || l.sender != unresolved ()) return -1;
      return l.target == unresolved () ? text.indexOf (unresolved (), text.indexOf (unresolved ()) + 5) : text.indexOf (unresolved ());
    }
  }
}

#endif
