// NBMODES-IC8TEM - ordine della chiusura del programma (GPLv3)
//
// IC8TEM-Claude (22/12, voci 584 e 585, dal controllo incrociato di 553, 555, 559 e 563):
//  - alla chiusura prima la TX, poi i QSO (senza finestre), la radio e tutto il resto; le finestre che aspettano l'operatore solo
//    dopo un «Si'» suo, a TX ferma. L'avviso sul file della Multi Answer divisa esce a programma gia' smontato (main.cpp);
//  - chiusura chiesta da un altro programma, dall'aggiornamento, da un cambio di configurazione o da Windows che si spegne:
//    nessuna finestra; il file si dice nel registro verboso e al prossimo avvio;
//  - il riavvio dell'aggiornamento aspetta che la finestra Log QSO sia chiusa, la coda vuota e l'importazione finita;
//  - la TX si ferma subito, prima di scrivere e di aspettare qualunque cosa (voce 626);
//  - nessuna attesa senza fine a finestra gia' sparita: il filo dell'audio fermo nel driver si abbandona (voce 652), e tutta la
//    chiusura ha un limite (NbmCloseGuard.hpp).
// Solo decisioni pure, cosi' si provano senza la finestra principale (test_nbm_close_order).
#ifndef NBM_CLOSE_ORDER_HPP
#define NBM_CLOSE_ORDER_HPP

#include <atomic>

namespace nbm
{
  namespace closing
  {
    struct Station
    {
      bool transmitting {false};
      bool autoTx {false};
      bool tune {false};
      bool ptt {false};
      bool modalWindow {false};
      bool closing {false};
      bool logWindow {false};   // finestra Log QSO aperta (non e' modale: activeModalWidget non la vede)
      bool logQueue {false};    // QSO in coda per il log
      bool importing {false};   // voce 627: importazione di QSO in corso (il riavvio la butterebbe via)
    };

    // voce 627: che cosa resta di un'importazione fermata dalla chiusura: da dire solo se nel log non e' entrato niente
    inline bool importLost (bool stopped, bool failed, int written)
    {
      return written <= 0 && (stopped || failed);
    }

    inline bool idleForUpdate (Station const& s)
    {
      return !s.transmitting && !s.autoTx && !s.tune && !s.ptt && !s.modalWindow && !s.closing
        && !s.logWindow && !s.logQueue && !s.importing;
    }

    // voce 696 (IU1DOF, 22/12: «ha crashato», era il riavvio dell'aggiornamento mentre era al PC): si riavvia solo se per due
    // minuti sono fermi la stazione, il mouse e la tastiera, e un minuto prima lo si dice a video. Un passo ogni 20 s
    struct UpdateWait
    {
      enum class Say {Nothing, Announce, Withdraw, Restart};
      int ticks {0};
      bool told {false};
      int pause {0};   // passi da saltare dopo un tentativo fallito

      // il riavvio non e' partito (disco pieno, cartella non scrivibile): si riprova dopo mezz'ora, e di nuovo con l'avviso
      void failed () {pause = 90;}

      // inputIdleMs: da quanto non si toccano mouse e tastiera (< 0 = non si sa). silent: il riavvio non puo' partire (MAP65,
      // un altro NBMODES...): si prova lo stesso, per dire che cosa si aspetta, ma senza annunciarlo
      Say step (bool idle, long long inputIdleMs, bool silent)
      {
        if (!idle || (inputIdleMs >= 0 && inputIdleMs < 30000)) return reset ();
        if (pause > 0)
          {
            --pause;
            return Say::Nothing;
          }
        ++ticks;
        if (!told && !silent && ticks >= 3)
          {
            told = true;
            ticks = 3;
            return Say::Announce;
          }
        if (ticks < 6) return Say::Nothing;
        ticks = 0;
        told = false;
        return Say::Restart;
      }

      Say reset ()
      {
        bool const was = told;
        ticks = 0;
        told = false;
        return was ? Say::Withdraw : Say::Nothing;
      }
    };

    // la domanda «Vuoi chiudere?»: mai mentre Windows si spegne (ferma tutto: dopo pochi secondi Windows uccide il
    // processo e si perdono i QSO in sospeso e le impostazioni)
    inline bool askOperator (bool alreadyClosing, bool confirmed, bool valid, bool visible, bool interactive, bool windowsSession)
    {
      return !alreadyClosing && !confirmed && valid && visible && interactive && !windowsSession;
    }

    // dove sta il file della Multi Answer divisa: subito a chi ha risposto «Si'», se no al prossimo avvio
    inline bool tellAtExit (bool operatorSaidYes, bool restarting)
    {
      return operatorSaidYes && !restarting;
    }

    // IC8TEM-Claude (22/12, voce 652): ~MainWindow aspettava il filo dell'audio senza limite. Con la scheda USB staccata, un
    // SDR piantato o CoreAudio fermo quella chiamata non torna mai: NBMODES restava acceso senza finestre, e sul Mac il
    // doppio clic dopo non mostrava niente. Di solito il filo finisce in pochi millesimi; se no si va avanti senza aspettarlo.
    constexpr int kAudioWaitMs = 5000;

    // voce 707: di quei 5 s, quanti ne ha un ricevitore SDR per chiudersi, in un filo suo. Una DLL ExtIO aperta se ne prende al massimo
    // 3; una lasciata mentre si apriva puo' volerne di piu', e allora si esce diretti
    constexpr int kSdrWaitMs = 3500;

    // fili abbandonati cosi' e ancora vivi: con uno solo il processo non puo' finire per la strada normale (i distruttori
    // gli toglierebbero la memoria di sotto, o lo aspetterebbero): main.cpp esce diretto, a cose salvate
    inline std::atomic<int>& abandonedThreads ()
    {
      static std::atomic<int> n {0};
      return n;
    }

    // quanto main.cpp aspetta i lavori in sottofondo (copie di file, letture) prima di uscire diretto: li aspettava
    // ~QApplication, senza limite. Le scritture del log non passano di li' (nbmLogHeldQsosNow, nbmImportStopAndWait)
    constexpr int kPoolWaitMs = 30000;

    // vero = si esce diretti, saltando i distruttori
    inline bool exitDirect (int mshvThreads, int abandoned, bool poolDone)
    {
      return mshvThreads > 0 || abandoned > 0 || !poolDone;
    }
  }
}

#endif
