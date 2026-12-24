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
        // IC8TEM-Claude (23/12, voce 752, IK0NHT: «non ha smesso di chiamare la stazione di dx dopo non averla ascoltata
        // per 6 passaggi», registro del 19/12 09:55 RA9YE: «chiamo per al massimo 180 cicli»): vale anche mentre chiama
        // l'aggancio (voce 90). Prima li' contava solo il watchdog, e col watchdog a 90 minuti si chiamava per 90 minuti
        && !c.dx.isEmpty () && c.ntx != 6
        // IC8TEM-Claude (11/12, revisione 1.9.0): non al Tx4 (RR73), come la voce 85: il QSO e' gia' chiuso da parte mia
        // e gli RR73 in piu' della voce 237 hanno il loro limite; contarli fermava la TX come watchdog e bloccava la Caccia
        && c.ntx != 4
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
    // IC8TEM-Claude (11/12, revisione 1.9.0): un DX a slot multipli (Multi Answer di MSHV: SMSG «A RR73; B <DX> -nn»,
    // oppure righe a due stazioni diverse nello stesso periodo) lavora sempre qualcuno: con la sola ultima riga la TX
    // restava in pausa quasi sempre. Per questi DX la pausa non vale per kMultiSlotPeriods periodi dall'ultima prova.
    constexpr int kMultiSlotPeriods {9};

    // chiave del periodo «hhmmss» (o «hhmm») -> secondi del giorno; -1 se non si capisce
    inline int periodSeconds (QString const& key)
    {
      auto const k = key.trimmed ();
      if (k.size () != 6 && k.size () != 4) return -1;
      for (auto const ch : k) if (!ch.isDigit ()) return -1;
      int const hh = k.left (2).toInt ();
      int const mm = k.mid (2, 2).toInt ();
      int const ss = k.size () == 6 ? k.mid (4, 2).toInt () : 0;
      if (hh > 23 || mm > 59 || ss > 59) return -1;
      return hh * 3600 + mm * 60 + ss;
    }

    // true = il periodo a e' piu' vecchio di b (a cavallo della mezzanotte vale la distanza piu' corta)
    inline bool periodOlder (int a, int b)
    {
      if (a < 0 || b < 0) return false;
      int const d = (b - a + 86400) % 86400;
      return d > 0 && d < 43200;
    }

    struct BusyState
    {
      QString dx;
      QString other;               // con chi sta lavorando
      qint64 sinceMs {0};          // ultima riga del DX verso l'altro
      QString trackDx;             // DX a cui si riferiscono i campi qui sotto
      int period {-1};             // periodo (secondi del giorno) dell'ultima riga del DX
      QStringList periodTo;        // a chi ha scritto il DX in quel periodo (anche RR73/73)
      qint64 multiSinceMs {0};     // ultima volta che il DX si e' visto lavorare a slot multipli
      void clear () {dx.clear (); other.clear (); sinceMs = 0;}
      void reset () {clear (); trackDx.clear (); period = -1; periodTo.clear (); multiSinceMs = 0;}
    };

    // DX a slot multipli visto da meno di kMultiSlotPeriods periodi
    inline bool multiSlot (BusyState const& s, qint64 nowMs, double trPeriod)
    {
      return s.multiSinceMs > 0 && nowMs - s.multiSinceMs < qint64 (1000.0 * kMultiSlotPeriods * trPeriod);
    }

    // ogni riga decodificata: aggiorna lo stato «il DX sta lavorando un altro». periodKey: decodedtext.string ().left (6)
    // (vuota = non si sa: niente confronto fra periodi)
    inline void noteBusy (BusyState & s, QString const& message, QString const& dxBase, QString const& myBase,
                          BaseOf baseOf, qint64 nowMs, QString const& periodKey = {})
    {
      if (dxBase.isEmpty ()) {s.reset (); return;}
      if (s.trackDx != dxBase) {s.reset (); s.trackDx = dxBase;}
      auto const w = message.simplified ().split (' ', Qt::SkipEmptyParts);
      if (w.size () < 2) return;
      auto const from = sender (message);
      if (from.isEmpty () || baseOf (from) != dxBase) return;
      // IC8TEM-Claude (11/12, revisione 1.9.0): una riga tardiva (MSHV, Decodium su PC lento) di un periodo gia'
      // superato non deve riaccendere «DX occupato» dopo l'RR73 sentito nel periodo dopo
      int const period = periodSeconds (periodKey);
      if (periodOlder (period, s.period)) return;
      if (period >= 0 && period != s.period) {s.period = period; s.periodTo.clear ();}
      if (w[0] == QLatin1String ("CQ") || w[0] == QLatin1String ("QRZ")) {s.clear (); return;}   // e' di nuovo libero
      // SMSG «A RR73; B <DX> -nn»: chiude con A e lavora B nello stesso messaggio, e' un DX a slot multipli
      if (w[1] == QLatin1String ("RR73;") && w.size () >= 4)
        {
          s.multiSinceMs = nowMs;
          s.clear ();
          return;
        }
      auto const to = baseOf (bare (w[0]));
      // due destinatari diversi nello stesso periodo (in qualunque ordine, anche una chiusura RR73/73): slot multipli
      // (le righe doppie, per esempio normale e tardiva, hanno lo stesso destinatario; «<...>» non si conta)
      if (period >= 0 && to.size () >= 3 && !to.contains ('.'))
        {
          if (!s.periodTo.contains (to)) s.periodTo << to;
          if (s.periodTo.size () >= 2)
            {
              s.multiSinceMs = nowMs;
              s.clear ();
              return;
            }
        }
      if (to == myBase) {s.clear (); return;}                                                    // risponde a me
      auto const& last = w.back ();
      bool const end = last == QLatin1String ("RR73") || last == QLatin1String ("73");
      if (end) {s.clear (); return;}                                                             // ha chiuso con l'altro
      if (w[0] == QLatin1String ("DE") || bare (w[0]).size () < 3) return;
      s.dx = dxBase;
      s.other = to;
      s.sinceMs = nowMs;
    }

    // voce 520: nell'ultimo periodo di ricezione il DX lavorava un altro (la chiamata non e' una ripetizione senza
    // risposta). Un DX a slot multipli lavora sempre qualcuno: per lui le ripetizioni si contano come prima
    inline bool workingOther (BusyState const& s, QString const& dxBase, qint64 nowMs, double trPeriod)
    {
      if (dxBase.isEmpty () || s.dx != dxBase || multiSlot (s, nowMs, trPeriod)) return false;
      // conta il periodo della riga, non quando e' arrivata: una riga tardiva del giro prima non vale per questo
      qint64 const sinceMs = s.period >= 0 ? (nowMs % 86400000 - 1000 * qint64 (s.period) + 86400000) % 86400000 : nowMs - s.sinceMs;
      return sinceMs < qint64 (2000.0 * trPeriod);
    }

    // all'ora della TX: true = salta questo periodo (Abilita TX resta acceso)
    inline bool holdTx (BusyState const& s, bool enabled, QString const& dxBase, int ntx, bool txEnabled, bool autoSeq,
                        bool multiAnswer, bool specialOperation, QString const& mode, qint64 nowMs, double trPeriod)
    {
      if (!enabled || !txEnabled || !autoSeq || multiAnswer || specialOperation) return false;
      if (mode != QLatin1String ("FT8") && mode != QLatin1String ("FT4") && mode != QLatin1String ("FT2")) return false;
      if (ntx != 1 && ntx != 2) return false;   // solo mentre lo chiamo; dal Tx3 in poi il QSO con me e' avviato
      if (s.dx.isEmpty () || s.dx != dxBase) return false;
      if (multiSlot (s, nowMs, trPeriod)) return false;   // revisione 1.9.0: DX a slot multipli, nessuna pausa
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

    // ---- voce 250, «poi attendi il DX» ------------------------------------------------------------------------------
    // IC8TEM-Claude (11/12, IK0NHT via IC8TEM: «se io ti chiamo per x volte senza averti decodificato nbmode si dovrebbe
    // mettere in waiting anziche' necessariamente fermarsi»): cosa fare quando scatta la regola 250. La TX si ferma
    // sempre (come il watchdog, il DX resta); con «poi attendi il DX» (NBM/DxNotDecodedWait, spento di serie) si arma
    // anche l'aggancio della voce 90 sul DX: appena il DX torna a farsi decodificare NBMODES lo richiama da solo per i
    // cicli del watchdog, poi riprende ad attendere, finche' il QSO va a log, Halt TX o tasto destro su Abilita TX.
    // Se l'aggancio e' gia' armato su un ALTRO nominativo resta il solo stop: non si toglie all'operatore la sua attesa.
    // Revisione 11/12: resta il solo stop anche con Caccia W&P+, Multi Answer o Fox/Hound (blocked): li' l'aggancio non
    // scatta mai e l'attesa sarebbe rimasta armata per ore, pronta a chiamare un DX vecchio a Caccia spenta.
    // Revisione di rel1100: se l'aggancio e' gia' armato sullo STESSO nominativo (KeepArm) non lo si riarma: un aggancio
    // messo a mano dall'operatore (tasto destro) sarebbe diventato un'attesa automatica, con i limiti qui sotto (3
    // richiami, chiusa se cambia nominativo), e un riarmo azzererebbe anche il conto dei richiami. Resta com'e'.
    enum class NotHeardAction {Stop, Wait, KeepArm};

    inline NotHeardAction notHeardAction (bool thenWait, bool blocked, bool callArmArmed, bool callArmSameCall)
    {
      if (!thenWait || blocked) return NotHeardAction::Stop;
      if (callArmArmed) return callArmSameCall ? NotHeardAction::KeepArm : NotHeardAction::Stop;
      return NotHeardAction::Wait;
    }

    // Revisione 11/12: l'attesa armata da sola (non dal tasto destro dell'operatore) ha due limiti.
    // 1) Finisce se l'operatore prende un'altra strada mentre si attende: TX accesa verso un altro nominativo o col CQ,
    //    oppure un altro nominativo scritto nel campo DX. Senza, al ritorno del DX lo scatto gli portava via la chiamata.
    inline bool autoWaitOperatorMoved (bool txEnabled, bool callingCq, bool hisCallIsTarget, bool dxFieldEmpty,
                                       bool dxFieldIsTarget)
    {
      if (txEnabled && (callingCq || !hisCallIsTarget)) return true;
      return !dxFieldEmpty && !dxFieldIsTarget;
    }

    // 2) Al massimo autoWaitMaxCalls richiami (ognuno lungo quanto il watchdog) senza QSO, poi l'attesa si chiude:
    //    un DX che fa CQ ma non mi sente non deve far trasmettere NBMODES senza fine con nessuno alla radio.
    constexpr int autoWaitMaxCalls = 3;
    // IC8TEM-Claude (23/12, voce 752): i richiami chiusi presto dalla voce 250 (DX sparito di nuovo) non consumano i 3
    // richiami, se no col QSB l'attesa finirebbe subito; il tetto delle TX in tutto resta quello di 3 richiami interi
    inline bool autoWaitExhausted (int fullCalls, int totalCycles, int maxCyclesPerCall)
    {
      return fullCalls >= autoWaitMaxCalls || totalCycles >= autoWaitMaxCalls * maxCyclesPerCall;
    }
  }
}
