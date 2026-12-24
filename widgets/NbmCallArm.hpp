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
//   Calling ──DX non decodificato per N periodi (voci 250 e 752)──▶ Waiting
//   InQso ──TX spenta senza log──▶ Waiting         qualsiasi ──QSO loggato / tasto destro / Halt TX──▶ Off
#pragma once

#include <QCoreApplication>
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
    // voce 752: scatti non chiusi presto da notHeard (), e cicli di TX di tutti gli scatti dall'armamento
    int fullCalls () const {return m_fires - m_shortCalls;}
    int totalCycles () const {return m_totalCycles;}

    // una riga decodificata, PRIMA dei filtri dell'Attivita' di banda: true se il mittente e' il nominativo
    // agganciato. Se si e' in attesa la riga diventa candidata (preferita quella diretta a myCall).
    bool offerDecode (QString const& message, QString const& myCall, int index);
    bool hasCandidate () const {return m_candidate >= 0;}
    int candidate () const {return m_candidate;}

    // fine di una passata di decodifica: decide e aggiorna lo stato (la candidata si consuma sempre)
    CallArmAction onDecodeComplete (CallArmContext const& ctx);
    // lo scatto non e' riuscito (la TX non si e' accesa o la chiamata non e' partita): si torna in attesa
    void fireFailed ();
    // IC8TEM-Claude (23/12, voce 752, IK0NHT): il DX che si stava chiamando non si decodifica piu' (voce 250): di nuovo
    // in attesa, sempre armato. True se si stava chiamando.
    bool notHeard ();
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
    int m_shortCalls {0};
    int m_totalCycles {0};
    qint64 m_firedPeriod {-1};
    qint64 m_lastCountedPeriod {-1};
  };
  // IC8TEM-Claude (9/12, voce 89): scritta dell'aggancio e coda del fumetto di Abilita TX. nbmCallArmDecorate gira
  // a ogni guiUpdate (100 ms) e li rifaceva ogni volta: ora si rifanno solo quando cambia uno dei dati da cui
  // dipendono. Stessi testi e stesso contesto di traduzione («MainWindow», come i tr () di prima).
  class CallArmTexts
  {
  public:
    static void compute (bool armed, CallArmState state, QString const& call, int cycles, int maxCycles,
                         QString & text, QString & tipSuffix)
    {
          if (armed)
        {
          text = state == CallArmState::Waiting
            ? QCoreApplication::translate ("MainWindow", "Waiting for %1").arg (call)
            : state == CallArmState::Calling
            ? QCoreApplication::translate ("MainWindow", "Calling %1 (%2/%3)").arg (call).arg (cycles).arg (maxCycles)
            : QCoreApplication::translate ("MainWindow", "QSO with %1").arg (call);
          tipSuffix = QStringLiteral ("\n\n▶ ")
            + QCoreApplication::translate ("MainWindow", "Call lock: %1. As soon as %2 is decoded (even if hidden by the Band Activity filters) the call is "
                  "prepared as with a double-click and Tx is enabled, for at most the Tx watchdog time; with no answer "
                  "Tx stops and it waits again. Logging the QSO, Halt Tx or another right-click turns it off.")
              .arg (text, call);
        }
      else
        {
          text.clear ();
          tipSuffix = QStringLiteral ("\n\n▶ ")
            + QCoreApplication::translate ("MainWindow", "Right-click: wait for the callsign in the DX Call field and call it as soon as it is decoded.");
        }
    }
    // true se i testi sono cambiati
    bool update (bool armed, CallArmState state, QString const& call, int cycles, int maxCycles)
    {
      auto const key = armed ? QStringLiteral ("%1|%2|%3|%4").arg (int (state)).arg (call).arg (cycles).arg (maxCycles)
                             : QStringLiteral ("-");
      if (key == key_) return false;
      key_ = key;
      compute (armed, state, call, cycles, maxCycles, text_, tipSuffix_);
      return true;
    }
    QString const& text () const {return text_;}
    QString const& tipSuffix () const {return tipSuffix_;}
  private:
    QString key_;
    QString text_;
    QString tipSuffix_;
  };
}
