// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 745: «Attendi e chiama» resta armato dopo uno stop per QRM (decisioni pure, senza Qt Widgets)
// IC8TEM-Claude (24/12, voce 745, IC8TEM: «Sì, finché non lo spengo»; idea di WSJT-X 3.1 beta 13, riscritta da zero).
//
// Lo «stop per QRM» e' quello di nbm::txondx: chiamo il DX vicino alla sua frequenza e lui risponde a un altro. La TX si ferma
// come prima; prima si spegneva anche il pulsante «Attendi e chiama», ora resta acceso e il DX si richiama quando fa CQ o
// chiude con l'altro. Ogni altro stop (operatore, watchdog, guasto, tempo della chiamata finito) lo spegne come prima.
// Casi, limiti e motivi: docs/STUDIO-745-747.md
#ifndef NBM_WAIT_CALL_KEEP_HPP
#define NBM_WAIT_CALL_KEEP_HPP

#include <QString>

namespace nbm
{
  namespace waitcall
  {
    // dove si era quando la TX si e' fermata: se cambia qualcosa l'attesa finisce
    struct Where
    {
      QString call;        // nominativo base del DX
      QString mode;
      QString band;
      double period {0.};
    };

    inline bool samePlace (Where const& a, Where const& b)
    {
      return !a.call.isEmpty () && a.call == b.call && a.mode == b.mode && a.band == b.band
        && qAbs (a.period - b.period) < 0.01;
    }

    enum class AfterBusyStop
    {
      Off,             // il pulsante si spegne (o era gia' spento)
      Keep,            // resta armato sullo stesso DX
      WatchdogSpent    // chiamato per tutto il tempo del watchdog, sommando i richiami: si spegne e lo si dice
    };

    // armed: pulsante acceso; ordinary: nessuna attivita' speciale (Fox, Hound, contest); robot: Caccia o Multi Answer, che il
    // DX occupato lo lasciano loro; txDone: TX fatte dall'armamento; maxTx: quelle che stanno nel watchdog. Ogni stop
    // azzera il watchdog vero: senza la somma, uno stop per QRM ogni tanto farebbe trasmettere per ore con nessuno alla radio
    inline AfterBusyStop afterBusyStop (bool armed, bool ordinary, bool robot, int txDone, int maxTx)
    {
      if (!armed || !ordinary || robot) return AfterBusyStop::Off;
      return txDone >= maxTx ? AfterBusyStop::WatchdogSpent : AfterBusyStop::Keep;
    }

    // Il DX chiude con l'altro (RR73, RRR, 73): per chi attende e' il momento di chiamare, non uno stop. La stessa riga passa
    // prima dall'attesa (che accende la TX) e poi dall'auto-sequenza, che la rifermava subito.
    inline bool closesOtherQso (bool armed, QString const& exchange)
    {
      return armed && (exchange == QLatin1String ("RR73") || exchange == QLatin1String ("RRR") || exchange == QLatin1String ("73"));
    }
  }
}

#endif
