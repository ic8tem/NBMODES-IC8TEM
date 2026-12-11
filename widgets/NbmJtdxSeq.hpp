// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voci 250 e 251, IC8TEM: «da 250 a 255», studio di JTDX 2.2.160 rc9): tre regole della sequenza
// automatica prese da JTDX, scritte come funzioni pure per provarle da sole (test_nbm_jtdx_seq).
//
// 250 «TX spenta se il DX non si decodifica per N periodi» (JTDX rc4: «Disable Tx if station not decoded N periods in
//     row», chiave NotDecoded). Diversa da «Ripetizioni senza risposta» (voce 85): quella conta le risposte mancate, questa
//     il DX sparito del tutto (QSB, QSY, ha chiuso). Si guarda a ogni inizio TX: se nel periodo di ricezione appena finito
//     il DX non e' stato decodificato (nessuna riga che parte da lui, nemmeno verso altri) il conto sale; a N la TX si
//     ferma come col watchdog (Abilita TX spento, il DX resta). Le righe della fase tardiva arrivano dopo l'inizio della
//     TX: contano per la finestra successiva, quindi non fanno mai fermare la TX per sbaglio.
// 251 «Pausa se il DX lavora un altro» (JTDX rc4: «Halt/Resume TX», chiave SeqHaltTxReplyOther): mentre lo chiamo (Tx1 o
//     Tx2, lui non mi ha ancora risposto) e lui manda un messaggio a un'altra stazione, non trasmetto (Abilita TX resta
//     acceso); quando chiude quel QSO (RR73/73 o CQ) o non lo sento piu' per 4 periodi, riprendo da solo.
//     «CQ direzionali solo se per me» (JTDX StrictDirectionalCQ): la risposta automatica ai CQ (W&P, «CQ: First/Max Dist…»)
//     salta «CQ NA …» se sono in Europa, «CQ DX …» dallo stesso continente e «CQ 145 …» (QSY); il doppio clic
//     dell'operatore resta libero.
#pragma once

#include <algorithm>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace jtdxseq
  {
    // nominativo senza <>, portatile e simili si confrontano col nominativo base (lo fa chi chiama: baseOf)
    using BaseOf = QString (*) (QString const&);

    inline QString bare (QString w) {return w.remove ('<').remove ('>');}

    // mittente di un messaggio standard «A B ...» (B), o del CQ «CQ [dir] B ...»; vuoto se non si capisce
    inline QString sender (QString const& message)
    {
      auto const w = message.simplified ().split (' ', Qt::SkipEmptyParts);
      if (w.size () < 2) return {};
      if (w[0] == QLatin1String ("CQ") || w[0] == QLatin1String ("QRZ"))
        {
          static QRegularExpression const callLike {"[0-9].*[A-Z]|[A-Z].*[0-9]"};
          if (w.size () >= 3 && w[1].size () <= 4 && !w[1].contains (callLike)
              && w[1] != QLatin1String ("DE"))
            return bare (w[2]);   // CQ DX K1ABC FN42, CQ 145 K1ABC
          return bare (w[1]);
        }
      if (w[0] == QLatin1String ("DE")) return bare (w[1]);
      // revisione 11/12: messaggio composto del Fox «K1ABC RR73; W9XYZ <KH7Z> -10» (le < > gia' tolte): il mittente e'
      // la quarta parola, non «RR73;»
      if (w[1] == QLatin1String ("RR73;") && w.size () >= 4) return bare (w[3]);
      return bare (w[1]);
    }

    // ---- voce 250 -------------------------------------------------------------------------------------------------
    struct HeardContext
    {
      int maxPeriods {0};           // NBM/DxNotDecodedPeriods (0 = spento, di serie)
      bool txEnabled {false};
      bool autoSeq {false};
      bool tune {false};
      bool multiAnswer {false};
      bool specialOperation {false};
      bool callArmCalling {false};  // voce 90: l'aggancio chiama il suo DX, conta il watchdog
      QString mode;
      int ntx {1};
      QString dx;                   // nominativo base del DX (casella DX Call)
    };

    struct HeardState
    {
      QString dx;
      int missed {0};
      qint64 lastTxMs {0};
      qint64 heardMs {0};          // ultima riga decodificata che parte dal DX
      void reset () {dx.clear (); missed = 0; lastTxMs = 0;}
    };

    inline bool heardApplies (HeardContext const& c, QString const& txMessage)
    {
      return c.maxPeriods > 0 && c.txEnabled && c.autoSeq && !c.tune && !c.multiAnswer && !c.specialOperation
        && !c.callArmCalling && !c.dx.isEmpty () && c.ntx != 6
        && (c.mode == QLatin1String ("FT8") || c.mode == QLatin1String ("FT4") || c.mode == QLatin1String ("FT2"))
        && !txMessage.simplified ().startsWith (QLatin1String ("CQ "));
    }

    // ogni riga decodificata (anche della fase tardiva): se parte dal DX, il DX e' vivo
    inline void noteDecode (HeardState & s, QString const& message, QString const& dxBase, BaseOf baseOf, qint64 nowMs)
    {
      if (dxBase.isEmpty ()) return;
      auto const from = sender (message);
      if (!from.isEmpty () && baseOf (from) == dxBase) s.heardMs = nowMs;
    }

    // a ogni inizio TX; true = la TX va fermata (conto gia' azzerato)
    inline bool onTxStartHeard (HeardContext const& c, QString const& txMessage, qint64 nowMs, double trPeriod,
                                HeardState & s)
    {
      if (!heardApplies (c, txMessage)) {s.reset (); return false;}
      bool const consecutive = s.lastTxMs > 0 && nowMs - s.lastTxMs < qint64 (2500.0 * trPeriod);
      if (c.dx != s.dx || !consecutive)
        {
          // prima TX verso questo DX (o dopo una pausa): non si giudica, il DX l'ho appena sentito o scelto io
          s.dx = c.dx;
          s.missed = 0;
          s.lastTxMs = nowMs;
          return false;
        }
      bool const heard = s.heardMs > s.lastTxMs;
      s.missed = heard ? 0 : s.missed + 1;
      s.lastTxMs = nowMs;
      // revisione 11/12: almeno 2 periodi. Con 1 una riga del DX decodificata tardi (PC lento, fase tardiva) arriva dopo
      // l'inizio della TX seguente e il periodo sembrerebbe vuoto: TX fermata con il DX in aria
      if (s.missed >= std::max (2, c.maxPeriods))
        {
          s.reset ();
          return true;
        }
      return false;
    }

    // ---- voce 251: pausa se il DX lavora un altro -------------------------------------------------------------------
    struct BusyState
    {
      QString dx;
      QString other;               // con chi sta lavorando
      qint64 sinceMs {0};          // ultima riga del DX verso l'altro
      void clear () {dx.clear (); other.clear (); sinceMs = 0;}
    };

    // ogni riga decodificata: aggiorna lo stato «il DX sta lavorando un altro»
    inline void noteBusy (BusyState & s, QString const& message, QString const& dxBase, QString const& myBase,
                          BaseOf baseOf, qint64 nowMs)
    {
      if (dxBase.isEmpty ()) {s.clear (); return;}
      if (s.dx != dxBase) s.clear ();
      auto const w = message.simplified ().split (' ', Qt::SkipEmptyParts);
      if (w.size () < 2) return;
      auto const from = sender (message);
      if (from.isEmpty () || baseOf (from) != dxBase) return;
      if (w[0] == QLatin1String ("CQ") || w[0] == QLatin1String ("QRZ")) {s.clear (); return;}   // e' di nuovo libero
      auto const to = baseOf (bare (w[0]));
      if (to == myBase) {s.clear (); return;}                                                    // risponde a me
      auto const& last = w.back ();
      bool const end = last == QLatin1String ("RR73") || last == QLatin1String ("73");
      if (end) {s.clear (); return;}                                                             // ha chiuso con l'altro
      if (w[0] == QLatin1String ("DE") || bare (w[0]).size () < 3) return;
      s.dx = dxBase;
      s.other = to;
      s.sinceMs = nowMs;
    }

    // all'ora della TX: true = salta questo periodo (Abilita TX resta acceso)
    inline bool holdTx (BusyState const& s, bool enabled, QString const& dxBase, int ntx, bool txEnabled, bool autoSeq,
                        bool multiAnswer, bool specialOperation, QString const& mode, qint64 nowMs, double trPeriod)
    {
      if (!enabled || !txEnabled || !autoSeq || multiAnswer || specialOperation) return false;
      if (mode != QLatin1String ("FT8") && mode != QLatin1String ("FT4") && mode != QLatin1String ("FT2")) return false;
      if (ntx != 1 && ntx != 2) return false;   // solo mentre lo chiamo; dal Tx3 in poi il QSO con me e' avviato
      if (s.dx.isEmpty () || s.dx != dxBase) return false;
      // non lo sento lavorare l'altro da 4 periodi: riprendo (QSO finito senza che lo sentissi chiudere)
      return nowMs - s.sinceMs < qint64 (4000.0 * trPeriod);
    }

    // ---- voce 251: CQ direzionali ----------------------------------------------------------------------------------
    // true = il CQ e' direzionale e non e' per me (la risposta automatica lo salta). myContinent/dxContinent: «EU»,
    // «NA»… dal cty.dat; vuoti = non si sa, non si blocca. Le parole che non sono continenti, DX o cifre (POTA, TEST,
    // JA, FD…) non bloccano: sono attivita' o paesi che il programma non puo' giudicare con sicurezza.
    inline bool directedCqNotForMe (QString const& message, QString const& myContinent, QString const& dxContinent)
    {
      auto const w = message.simplified ().split (' ', Qt::SkipEmptyParts);
      if (w.size () < 3 || w[0] != QLatin1String ("CQ")) return false;
      auto const& dir = w[1];
      static QStringList const continents {"EU", "AF", "AS", "NA", "SA", "OC", "AN"};
      if (dir.size () == 3 && dir.toInt () > 0 && dir.at (0).isDigit () && dir.at (2).isDigit ()) return true;   // CQ 145: QSY
      if (continents.contains (dir)) return !myContinent.isEmpty () && dir != myContinent;
      if (dir == QLatin1String ("DX"))
        return !myContinent.isEmpty () && !dxContinent.isEmpty () && myContinent == dxContinent;
      return false;
    }
  }
}
