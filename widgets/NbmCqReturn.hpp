#ifndef NBM_CQ_RETURN_HPP
#define NBM_CQ_RETURN_HPP

// IC8TEM-Claude (11/12, voce 350, IC8TEM: «mi serve un bottone per il rientro sulla frequenza di CQ»):
// pulsante «Rientro CQ». In meteor scatter (MSK144, FSK441) si chiama CQ sulla propria frequenza, poi dalla chat KST
// o dal cluster si va su una frequenza di sked (es. 144,325 per PD4DX); finito il QSO bisogna tornare a mano al dial
// del CQ (e alle frequenze audio TX/RX). Il programma memorizza da solo il dial, le frequenze audio, il modo e la banda
// ogni volta che parte la trasmissione di un CQ; il pulsante ci riporta con un clic, senza trasmettere.
// Scelta fra due letture: NON la frequenza della casella «Tx CQ nnn» (quella dove WSJT-X trasmette il CQ restando in
// ascolto sul dial), ma il dial da cui si chiamava CQ: con «Tx CQ» acceso e' il dial di ascolto, quindi tornandoci
// anche il CQ su nnn torna com'era. Qui solo decisioni pure (test: test_nbm_cq_return).

#include <QString>
#include <QtGlobal>

namespace nbm
{
  namespace cqret
  {
    // dove si chiamava CQ l'ultima volta
    struct Memo
    {
      qint64 dialHz {0};
      int txHz {0};
      int rxHz {0};
      QString mode;
      QString band;
      bool valid () const {return dialHz > 0 && !mode.isEmpty ();}
    };

    // stato attuale del programma
    struct Now
    {
      qint64 dialHz {0};
      int txHz {0};
      int rxHz {0};
      QString mode;
      QString band;
      bool busy {false};   // in trasmissione, Accorda, PTT o «Abilita TX» acceso: niente cambi di frequenza
      bool txShown {true}; // MSK144: la frequenza audio TX e' nascosta, non conta per «gia' li'» (revisione)
    };

    enum class State
    {
      Ready,          // il clic riporta al CQ
      NoMemo,         // nessun CQ trasmesso finora
      Busy,           // in TX
      OtherBand,      // il CQ era su un'altra banda: il cambio di banda resta all'operatore
      OtherMode,      // il CQ era in un altro modo
      AlreadyThere    // gia' sul dial e sulle frequenze audio del CQ
    };

    // «CQ IC8TEM JN70», «CQ 325 IC8TEM JN70», «CQ DX ...»; non «IC8TEM PD4DX RR73» ne' «CQCQ»
    inline bool isCq (QString const& message)
    {
      auto const m = message.trimmed ().toUpper ();
      return m == QLatin1String ("CQ") || m.startsWith (QLatin1String ("CQ "));
    }

    inline bool sameBand (Memo const& m, Now const& n)
    {
      if (!m.band.isEmpty () && !n.band.isEmpty ()) return m.band == n.band;
      // banda sconosciuta (fuori dalla tabella delle bande): entro 1 MHz e' la stessa
      return qAbs (m.dialHz - n.dialHz) <= 1000000;
    }

    // revisione (11/12): il CQ che il programma riprende da solo sulla frequenza di sked (MS «poi CQ» dopo
    // NBM/MsGiveUpMin, FT8 «ripetizioni, poi CQ») non deve cancellare il CQ vero. Vale solo un CQ che e' stato la
    // PRIMA trasmissione su quel dial: se su quel dial si e' chiamato prima qualcuno (lo sked), i CQ dopo non contano.
    struct FirstTx
    {
      qint64 dialHz {0};
      bool wasCq {false};
    };

    // a ogni avvio di TX (non Accorda); dice se su questo dial la prima trasmissione e' stata un CQ
    inline bool firstTxWasCq (FirstTx& f, qint64 dialHz, QString const& message)
    {
      if (dialHz != f.dialHz)
        {
          f.dialHz = dialHz;
          f.wasCq = isCq (message);
        }
      return f.wasCq;
    }

    // all'avvio della TX: se il messaggio e' un CQ memorizza dove si e'; true se la memoria e' cambiata
    // (allora va salvata nelle impostazioni)
    inline bool memorize (Memo& memo, Now const& now, QString const& message)
    {
      if (!isCq (message) || now.dialHz <= 0 || now.mode.isEmpty ()) return false;
      if (memo.dialHz == now.dialHz && memo.txHz == now.txHz && memo.rxHz == now.rxHz
          && memo.mode == now.mode && memo.band == now.band) return false;
      memo.dialHz = now.dialHz;
      memo.txHz = now.txHz;
      memo.rxHz = now.rxHz;
      memo.mode = now.mode;
      memo.band = now.band;
      return true;
    }

    inline State state (Memo const& memo, Now const& now)
    {
      if (!memo.valid ()) return State::NoMemo;
      if (now.busy) return State::Busy;
      if (!sameBand (memo, now)) return State::OtherBand;
      if (memo.mode != now.mode) return State::OtherMode;
      if (memo.dialHz == now.dialHz && (!now.txShown || memo.txHz == now.txHz) && memo.rxHz == now.rxHz)
        return State::AlreadyThere;
      return State::Ready;
    }

    // 12/12 (IZ8DSX, IC-9700: «MSK144 144360 va a 277»): «Tx CQ nnn» manda il CQ su MHz + nnn kHz. Vale solo se
    // l'operatore vede sia la casella sia la frequenza nnn: nella vista JTDX la casella era prestata da sola, senza
    // scritta, e la TX andava su 144,277 senza che la frequenza si vedesse da nessuna parte.
    // IC8TEM-Claude (16/12, voce 416, IK5AEQ): nei modi MS di MSHV (FSK441, JTMS, ISCAT, JT6M, MSKMS, con la radio in
    // MSK144) il CQ e' la macro Tx6 senza kHz («CQ IK5AEQ»): con la casella spuntata la TX andava sulla frequenza nnn
    // senza annunciarla e le risposte arrivavano dove non si ascolta. Li' il CQ con la QRG e' la macro Tx7 di MSHV e il
    // proprio CQ non sposta la radio (REQUISITI, FSK441 proposta 7)
    inline bool callingFrequencyActive (bool boxEnabled, bool boxShown, bool boxChecked, bool frequencyShown,
                                        bool mshvMacroMode = false)
    {
      return boxEnabled && boxShown && boxChecked && frequencyShown && !mshvMacroMode;
    }

    // IC8TEM-Claude (17/12, voce 460, verifica 451 R3-6 e richiesta della sessione generale): quando la casella «Tx CQ»
    // e la frequenza nnn sono attive. La casella vale solo se il modo la mostra, il nominativo e' semplice o composto
    // della lista corta, e non siamo in un modo MS di MSHV; la frequenza solo con la casella attiva e spuntata (come la
    // da' on_cbCQTx_toggled). Va ricalcolata a ogni cambio di modo E alla chiusura delle Impostazioni: prima un
    // nominativo diventato composto lasciava la casella attiva fino al cambio di modo successivo.
    struct CqTxEnabled
    {
      bool box;
      bool frequency;
    };
    inline CqTxEnabled cqTxEnabled (bool shownByMode, bool callOk, bool mshvMode, bool boxChecked)
    {
      bool const box = shownByMode && callOk && !mshvMode;
      return {box, box && boxChecked};
    }
  }
}

#endif
