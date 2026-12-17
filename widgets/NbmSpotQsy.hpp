// -*- Mode: C++ -*-
#ifndef NBM_SPOT_QSY_HPP
#define NBM_SPOT_QSY_HPP

// IC8TEM-Claude (17/12, voce 459, verifica 451 punto 2; IC8TEM: «Cambia e spegni TX»): con Abilita TX acceso un doppio
// clic su uno spot (ascolto largo, Telnet, tabella cluster) cambiava banda e al periodo dopo partiva il messaggio
// vecchio sulla banda nuova (c'era gia' nella 1.10.0). Ora si va sulla banda dello spot e Abilita TX si spegne; se un
// messaggio e' gia' in aria finisce il suo periodo (come quando si spegne Abilita TX) e lo spot si prende dopo.
// Funzione pura: provata in test_nbm_spot_qsy.
namespace nbm
{
  namespace spotqsy
  {
    enum class Action
    {
      Qsy,          // niente TX armata: QSY come sempre
      QsyTxOff,     // Abilita TX acceso fra due periodi: si spegne, poi QSY
      AfterTx,      // messaggio in aria: Abilita TX si spegne, il periodo finisce, poi QSY
      Refuse        // Tune acceso: niente QSY (lo spegne solo l'operatore)
    };

    inline Action decide (bool autoTx, bool transmitting, bool tuning)
    {
      if (tuning) return Action::Refuse;
      if (transmitting) return Action::AfterTx;
      return autoTx ? Action::QsyTxOff : Action::Qsy;
    }

    // dopo la TX lo spot si prende solo se nel frattempo l'operatore non ha riacceso Abilita TX o il Tune (ha cambiato
    // idea) e se la TX e' finita davvero (PTT giu' e niente ritardi del PTT in corso)
    enum class Pending {Wait, Apply, Drop};

    inline Pending pendingStep (bool autoTx, bool tuning, bool txBusy, bool timedOut)
    {
      if (autoTx || tuning) return Pending::Drop;
      if (!txBusy) return Pending::Apply;
      return timedOut ? Pending::Drop : Pending::Wait;
    }
  }
}

#endif
