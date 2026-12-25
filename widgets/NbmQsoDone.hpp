// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voci 769 e 770, DK5EW in Q65: «delete TX lines after QSO», «Automatically deleted after QSO TX or RX 73
// would be nice», «stay in CQ after QSO finished without activate TX again»). Regole pure della fine del QSO:
// - 769: nominativo, locatore e Tx1-Tx5 si vuotano da soli a QSO finito, cioe' col 73 ricevuto o col mio messaggio finale finito e
//   un periodo di ascolto intero senza altre sue richieste, e solo se il QSO e' gia' nel log. Se ripete R+rapporto (o il suo RR73
//   dopo il mio 73) non ha ricevuto il finale: resta tutto com'e' e il messaggio si puo' ripetere;
// - 770: dopo quel QSO la TX riparte col CQ, solo se si stava gia' chiamando CQ e niente l'ha fermata (Halt TX, Abilita TX tolta,
//   watchdog, guasto, cambio di frequenza o di modo).
#ifndef NBM_QSO_DONE_HPP
#define NBM_QSO_DONE_HPP

#include <QString>
#include <QStringList>

#include "Radio.hpp"

namespace nbm
{
  namespace qsodone
  {
    // il mio ultimo messaggio finale (RR73 o 73) a una stazione
    struct Final
    {
      QString call;             // nominativo come nella casella
      bool my73 {false};        // il mio finale era 73 (non RR73): un altro RR73 suo vuol dire che non l'ha ricevuto
      qint64 startMs {0};       // inizio del periodo in cui e' partito
      double trPeriod {60.0};
      bool his73 {false};       // ha risposto 73: finito
      bool asksAgain {false};   // chiede ancora il finale
      bool cq {false};          // prima di questo QSO chiamavo CQ (770)
      bool cleared {false};     // 769 gia' decisa
      bool valid () const {return !call.isEmpty ();}
      qint64 periodMs () const {return qint64 (trPeriod * 1000.0);}
    };

    enum class Heard {Nothing, Done, Again};

    inline Heard heard (Final const& f, QString const& message, QString const& myCall)
    {
      auto w = message.simplified ().toUpper ().split (' ');
      auto const base = [&w] (int i) {return Radio::base_callsign (QString {w.value (i)}.remove ('<').remove ('>'));};
      if (!f.valid () || w.size () < 3 || myCall.isEmpty ()
          || base (0) != Radio::base_callsign (myCall) || base (1) != Radio::base_callsign (f.call)) return Heard::Nothing;
      auto const what = w.at (2);
      if (what == QLatin1String ("73")) return Heard::Done;
      if (what == QLatin1String ("RR73") || what == QLatin1String ("RRR")) return f.my73 ? Heard::Again : Heard::Done;
      return Heard::Again;
    }

    inline void note (Final& f, Heard h)
    {
      if (h == Heard::Done) {f.his73 = true; f.asksAgain = false;}
      if (h == Heard::Again && !f.his73) f.asksAgain = true;
    }

    // tempo passato dalla fine del periodo di ascolto dopo il mio finale (negativo: sta ancora ascoltando)
    inline qint64 sinceListened (Final const& f, qint64 nowMs) {return nowMs - f.startMs - 2 * f.periodMs ();}

    struct Now
    {
      qint64 ms {0};
      bool enabled {false};        // la scelta dell'operatore
      bool sameContact {false};    // stesso nominativo, modo, banda e periodo del finale
      bool transmitting {false};   // in aria, o PTT in corso, o Accorda
      bool cqOnAir {false};        // 788: quello che sto trasmettendo e' il mio CQ
      bool autoTx {false};         // Abilita TX
      int ntx {6};
      bool decoding {false};
      bool otherDriver {false};    // Multi Answer, Fox/Hound, contest, aggancio: la fine del QSO la decidono loro
      bool logged {false};         // 769: il QSO e' nel log
    };

    // IC8TEM-Claude (25/12, voce 788, DK5EW: «so not direct after 73 QSO received but after 1. CQ after QSO»): il suo 73 arriva a
    // fine periodo e il QSO entra nel log quando il CQ sta gia' partendo: col CQ in aria non c'e' niente da aspettare
    inline bool clearNow (Final const& f, Now const& n)
    {
      if (!f.valid () || f.cleared || !n.enabled || !n.sameContact || (n.transmitting && !n.cqOnAir) || n.otherDriver || !n.logged) return false;
      if (n.autoTx && n.ntx != 6) return false;   // la TX sta per mandargli ancora qualcosa
      if (f.his73) return true;
      // il 40% del periodo dopo: su un PC lento la decodifica finisce a periodo nuovo gia' cominciato
      return !f.asksAgain && !n.decoding && sinceListened (f, n.ms) >= f.periodMs () * 2 / 5;
    }

    enum class Cq {Wait, Go, Drop};

    inline Cq cqStep (Final const& f, Now const& n)
    {
      if (!f.valid () || !f.cq || !n.enabled || n.otherDriver) return Cq::Drop;
      if (n.autoTx && n.ntx == 6) return Cq::Drop;     // si chiama gia' CQ
      if (n.transmitting || n.autoTx) return Cq::Wait;   // il finale (anche ripetuto) deve finire
      qint64 const tr = f.periodMs ();
      qint64 const late = sinceListened (f, n.ms);
      if (late > 6 * tr) return Cq::Drop;   // mai una TX che parte da sola molto dopo
      if (f.asksAgain) return Cq::Wait;
      if (f.his73) return Cq::Go;
      if (late < 0 || n.decoding) return Cq::Wait;
      qint64 const inPair = late % (2 * tr);
      // nel mio periodo solo appena cominciato: un CQ entrato tardi non si decodifica. Nel suo sempre: parte al prossimo
      return inPair < tr * 3 / 20 || inPair >= tr ? Cq::Go : Cq::Wait;
    }
  }
}

#endif
