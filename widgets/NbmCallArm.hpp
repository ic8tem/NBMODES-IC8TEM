// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 90): aggancio di un nominativo col tasto destro su «Abilita TX».
// Parole di IC8TEM: «se io clicco con tasto destro su Abilita TX ed il campo del nominativo e' compilato con un
// call, appena vedi quel call prima di applicare i filtri, passi in trasmissione per un numero di volte pari al
// watchdog. Poi riprendi ad attendere».
//
// Qui solo la logica, senza finestre (provata da test_nbm_call_arm); l'aggancio alla finestra principale e'
// in widgets/mainwindow_nbmcallarm.cpp.
//
//   Off ──tasto destro (campo DX pieno)──▶ Waiting ──decodifica del call (anche filtrata)──▶ Calling
//   Calling ──risposta (QSO avanti)──▶ InQso        Calling ──cicli del watchdog finiti / TX spenta──▶ Waiting
//   InQso ──TX spenta senza log──▶ Waiting         qualsiasi ──QSO loggato / tasto destro / Halt TX──▶ Off
#pragma once

#include <QString>

namespace nbm
{
  enum class CallArmState {Off, Waiting, Calling, InQso};

  // cosa deve fare la finestra principale a fine decodifica
  enum class CallArmAction
  {
    None,     // niente da fare
    Fire,     // preparare la chiamata come col doppio clic sulla riga scelta e accendere la TX
    GiveUp,   // cicli del watchdog finiti senza risposta: spegnere la TX, si torna in attesa
    Resume,   // la TX si e' spenta da sola (watchdog, operatore, fine QSO senza log): di nuovo in attesa
  };

  // lo stato della finestra principale a fine decodifica
  struct CallArmContext
  {
    qint64 nowMs {0};
    double trPeriod {15.0};      // durata del periodo T/R in secondi
    int watchdogMinutes {0};     // Impostazioni › Generale › Tx watchdog (0 = spento)
    bool txEnabled {false};      // «Abilita TX» acceso
    bool qsoAdvanced {false};    // il corrispondente ha risposto: QSO oltre la chiamata con lui
    bool logPending {false};     // finestra di log aperta in attesa di OK
    bool blocked {false};        // Fox/Hound, Multi Answer, Caccia: lo scatto non tocca la loro TX
    bool busyOtherQso {false};   // QSO in corso con un altro nominativo
  };

  class CallArm
  {
  public:
    // il tasto destro: arma con il nominativo del campo DX, o disarma se gia' armato.
    // Torna true se dopo il gesto l'aggancio e' armato. Campo vuoto (o non un nominativo): resta spento.
    bool toggle (QString const& dxCallField);
    bool arm (QString const& call);
    void disarm ();

    bool armed () const {return m_state != CallArmState::Off;}
    CallArmState state () const {return m_state;}
    QString call () const {return m_call;}
    int cycles () const {return m_cycles;}      // TX fatte dall'ultimo scatto
    int fires () const {return m_fires;}        // scatti dall'armamento

    // una riga decodificata, PRIMA dei filtri dell'Attivita' di banda: true se il mittente e' il nominativo
    // agganciato. Se si e' in attesa la riga diventa candidata (preferita quella diretta a myCall).
    bool offerDecode (QString const& message, QString const& myCall, int index);
    bool hasCandidate () const {return m_candidate >= 0;}
    int candidate () const {return m_candidate;}

    // fine di una passata di decodifica: decide e aggiorna lo stato (la candidata si consuma sempre)
    CallArmAction onDecodeComplete (CallArmContext const& ctx);
    // lo scatto non e' riuscito (la TX non si e' accesa o la chiamata non e' partita): si torna in attesa
    void fireFailed ();
    // QSO loggato: se e' il nominativo agganciato l'aggancio si spegne (true)
    bool qsoLogged (QString const& call);
    // Halt TX dell'operatore: e' prioritario, l'aggancio si spegne (true se era armato)
    bool halt ();

    // TX al massimo per il tempo del watchdog: un ciclo e' un periodo di TX con il suo periodo di RX
    static int maxCycles (int watchdogMinutes, double trPeriod);
    // mittente di un messaggio decodificato («CQ [DX] K1ABC FN42», «IC8TEM K1ABC -10», «<PJ4/K1ABC> IC8TEM»)
    static QString senderOf (QString const& message);
    static bool sameCall (QString const& a, QString const& b);
    static QString normalized (QString const& call);
    static bool looksLikeCall (QString const& word);
    // indice di periodo: le passate anticipate e la finale dello stesso periodo danno lo stesso valore
    static qint64 periodIndex (qint64 nowMs, double trPeriod);

  private:
    CallArmState m_state {CallArmState::Off};
    QString m_call;
    int m_candidate {-1};
    bool m_candidateToMe {false};
    int m_cycles {0};
    int m_fires {0};
    qint64 m_firedPeriod {-1};
    qint64 m_lastCountedPeriod {-1};
  };
}
