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

    // IC8TEM-Claude (1/1, voce 935, IC8TEM: «Chiudi a fine QSO»): l'operatore ha chiesto di uscire a QSO finito. Finito vuol dire
    // registrato (o lasciato) e col mio ultimo messaggio gia' trasmesso: un 73 ancora da mandare parte. Le stazioni nuove (CQ,
    // Multi Answer) non fanno aspettare. Passato il tetto si ferma la TX e si chiude lo stesso: l'operatore puo' essersene andato
    class ExitAtEnd
    {
    public:
      enum class Step {Wait, Stop, Close};
      struct Now
      {
        bool qsoOpen {false};        // uno dei QSO che c'erano alla domanda e' ancora aperto
        bool transmitting {false};
        bool enableTx {false};
        bool window {false};         // finestra modale o menu aperti: la principale non si chiude sotto di loro
      };
      static constexpr long long kSettleMs = 3000;     // TX spenta, QSO finito
      static constexpr long long kStopMs = 10000;      // dopo lo stop della TX, al massimo
      static long long capMs (double periodS)
      {
        double const ms = 8000.0 * periodS;
        return ms < 300000.0 ? 300000 : ms > 1800000.0 ? 1800000 : static_cast<long long> (ms);
      }

      void arm (long long nowMs, double periodS)
      {
        *this = ExitAtEnd {};
        armed_ = true;
        startMs_ = nowMs;
        periodMs_ = static_cast<long long> (1000.0 * periodS);
        capMs_ = capMs (periodS);
      }
      void cancel () {armed_ = false;}
      bool waiting () const {return armed_ && stopMs_ < 0;}   // un Arresta TX dell'operatore l'annulla; quello di Step::Stop no

      Step step (Now const& s, long long nowMs)
      {
        if (!armed_) return Step::Wait;
        if (txNow_ && !s.transmitting) txEndMs_ = nowMs;
        txNow_ = s.transmitting;
        if (stopMs_ >= 0)
          return s.window || (s.transmitting && nowMs - stopMs_ < kStopMs) ? Step::Wait : Step::Close;
        if (nowMs - startMs_ < capMs_)
          {
            if (s.qsoOpen) doneMs_ = -1;
            else if (doneMs_ < 0) doneMs_ = nowMs;
            if (doneMs_ < 0 || s.transmitting) return Step::Wait;
            // una TX finita col QSO (o dopo) era il mio ultimo messaggio; se no si lascia il tempo a quella che deve partire
            bool const sent = txEndMs_ >= 0 && txEndMs_ >= doneMs_ - kSettleMs;
            if (!sent && nowMs - doneMs_ < (s.enableTx ? 2 * periodMs_ : kSettleMs)) return Step::Wait;
          }
        if (s.enableTx || s.transmitting)
          {
            stopMs_ = nowMs;
            return Step::Stop;
          }
        return s.window ? Step::Wait : Step::Close;
      }
    private:
      bool armed_ {false};
      bool txNow_ {false};
      long long startMs_ {0};
      long long periodMs_ {15000};
      long long capMs_ {300000};
      long long doneMs_ {-1};
      long long txEndMs_ {-1};
      long long stopMs_ {-1};
    };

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
