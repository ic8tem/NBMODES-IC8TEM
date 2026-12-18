// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 487, IC8TEM: «se comunque dovesse bloccarsi, puoi proporre un popup in cui annunci la
// chiusura per blocco e se riesci a preparare lo zip per l'assistenza»): cane da guardia della finestra.
// La finestra (thread dell'interfaccia) fa avanzare un contatore ogni secondo con un QTimer. Un thread a parte guarda il
// contatore: se non si muove da N secondi la finestra e' ferma. Allora, sempre dal thread di guardia e senza la finestra:
//   - scrive nel registro verboso cosa stava facendo la finestra (ultimo evento in consegna, ultima azione
//     dell'utente, PTT chiesto, CAT, decoder);
//   - prepara il pacchetto per l'assistenza (nbm::support::create, che non usa la finestra);
//   - mostra un MessageBox di Windows (fatto dal suo thread: funziona anche con la finestra ferma, anche su Windows 7)
//     «NBMODES non risponde da N s ... Chiudo il programma?» Si = chiudi, No = aspetta (il pulsante di serie e' No);
//   - se l'utente chiude: prima chiede al thread della radio di fermarsi (Transceiver::stop toglie il PTT e lo split),
//     aspetta al massimo 3 s, poi scarica il registro, toglie il blocco dell'istanza ed esce.
// Mai chiusura automatica: chiude solo chi preme Si. Se la finestra si riprende, il messaggio sparisce da solo.
// Sospensione del PC: se il thread di guardia stesso non e' girato per piu' di 5 s il conto riparte da zero.
// Fuori da Windows il cane da guardia e' spento (niente MessageBox nativo).
// Le decisioni sono funzioni pure (test_nbm_gui_watch).
#ifndef NBM_GUI_WATCH_HPP
#define NBM_GUI_WATCH_HPP

#include <QtGlobal>
#include <QString>
#include <atomic>
#include <functional>
#include <mutex>

namespace nbm
{
  namespace guiwatch
  {
    // IC8TEM-Claude (17/12, voce 487, IC8TEM: «60 s»): soglia di serie 60 s su tutti i PC (orologio monotono del
    // thread di guardia). envSeconds: NBM_GUI_WATCH_S (-1 = non data); 0 = cane da guardia spento; i valori dati si
    // tengono fra 10 e 600 s. Restituisce 0 se spento. logicalCores resta per il registro e per eventuali ritocchi
    inline qint64 thresholdMs (int logicalCores, qint64 envSeconds)
    {
      Q_UNUSED (logicalCores);
      if (envSeconds == 0) return 0;
      if (envSeconds > 0) return qBound<qint64> (10, envSeconds, 600) * 1000;
      return 60000;
    }

    // IC8TEM-Claude (17/12, voce 487, sessione generale: «sospendila durante avvio, import ADIF, Impostazioni e
    // dialog modali»): niente falsi allarmi sui PC lenti. Nei primi 3 minuti dall'avvio e con un dialog modale aperto
    // all'ultimo battito la soglia sale a 3 minuti; con una pausa (Impostazioni, import ADIF) a 10 minuti. Non spenta
    // del tutto: un blocco vero dentro un dialog (o subito dopo la sua chiusura, quando l'ultimo battito diceva
    // ancora «dialog aperto») si vede lo stesso
    static constexpr qint64 kStartupMs = 180000;
    static constexpr qint64 kModalMs = 180000;
    static constexpr qint64 kPausedMs = 600000;
    inline qint64 effectiveThresholdMs (qint64 base, qint64 sinceStartMs, bool paused, bool modal = false)
    {
      if (base <= 0) return 0;
      if (paused) return qMax (base, kPausedMs);
      if (modal) return qMax (base, kModalMs);
      if (sinceStartMs < kStartupMs) return qMax (base, kStartupMs);
      return base;
    }

    // seconda domanda dopo «Aspetta»: fermo da almeno ancora max(soglia, 60 s)
    inline qint64 nextAskMs (qint64 stallMs, qint64 threshold) {return stallMs + qMax<qint64> (threshold, 60000);}

    // IC8TEM-Claude (18/12, voce 494, IC8TEM: «Ferma la TX dopo 15 s»): con la finestra ferma nessuno puo' finire la
    // TX (la fine della TX la decide la finestra): il PTT resterebbe giu' per sempre, e con il Tune anche la portante.
    // Dopo 15 s di finestra ferma con PTT o Tune chiesti il cane da guardia toglie audio e PTT dal suo thread; l'avviso
    // con lo zip resta a 60 s. Sempre 15 s, anche all'avvio, con un dialog aperto o in una pausa (Impostazioni, import
    // ADIF): in TX la finestra deve rispondere comunque. Con una soglia di prova piu' bassa (NBM_GUI_WATCH_S=10) si
    // ferma alla soglia, cosi' la TX e' sempre ferma prima del messaggio. baseThreshold <= 0: cane da guardia spento
    static constexpr qint64 kTxStopMs = 15000;
    inline qint64 txStopAfterMs (qint64 baseThreshold)
    {
      if (baseThreshold <= 0) return 0;
      return qMin (kTxStopMs, baseThreshold);
    }

    // ferma o no: finestra ferma da almeno stopAfterMs, PTT o Tune chiesti, e non gia' fermata in questo blocco
    // (txHeld: fermata e la finestra non l'ha ancora vista)
    inline bool shouldStopTx (qint64 stallMs, bool txRequested, bool txHeld, qint64 stopAfterMs)
    {
      return stopAfterMs > 0 && txRequested && !txHeld && stallMs >= stopAfterMs;
    }

    // esito dell'arresto, per il registro e per il messaggio a 60 s
    enum class TxStop {None, Done, Unconfirmed};
    inline TxStop txStopOutcome (bool haveRig, bool rigDone, bool haveAudio, bool audioDone)
    {
      if (!haveRig && !haveAudio) return TxStop::Unconfirmed;
      return (!haveRig || rigDone) && (!haveAudio || audioDone) ? TxStop::Done : TxStop::Unconfirmed;
    }

    enum class Verdict {Idle, Ok, Suspended, Hung, Recovered};

    // il thread di guardia la chiama circa ogni secondo, con il suo orologio monotono e il contatore della finestra
    class Tracker
    {
    public:
      static constexpr qint64 kSuspendGapMs = 5000;   // il thread di guardia stesso fermo: PC sospeso o in ginocchio

      Verdict step (qint64 now, quint64 beat, qint64 threshold)
      {
        if (threshold <= 0) return Verdict::Idle;
        if (!armed_)
          {
            // si arma al primo battito: prima del ciclo degli eventi (avvio) non si guarda
            if (beat == 0) {lastLoop_ = now; return Verdict::Idle;}
            armed_ = true;
            lastBeat_ = beat;
            beatAt_ = lastBeatAt_ = lastLoop_ = now;
            return Verdict::Ok;
          }
        bool const gap = now - lastLoop_ > kSuspendGapMs;
        lastLoop_ = now;
        if (beat != lastBeat_)
          {
            lastBeat_ = beat;
            qint64 const stall = now - beatAt_;
            beatAt_ = lastBeatAt_ = now;
            if (alarmed_)
              {
                alarmed_ = false;
                nextAsk_ = 0;
                lastStallMs_ = stall;
                return Verdict::Recovered;
              }
            return Verdict::Ok;
          }
        if (gap)
          {
            beatAt_ = now;   // il tempo passato in sospensione non conta
            return Verdict::Suspended;
          }
        qint64 const stall = now - beatAt_;
        lastStallMs_ = stall;
        if (stall >= (nextAsk_ ? nextAsk_ : threshold))
          {
            alarmed_ = true;
            nextAsk_ = nextAskMs (stall, threshold);
            return Verdict::Hung;
          }
        return Verdict::Ok;
      }

      // il thread di guardia e' stato fermo apposta (messaggio aperto, pacchetto in preparazione): non e' una
      // sospensione; e la domanda successiva parte da adesso, non da quando il messaggio si e' aperto
      void resumed (qint64 now, qint64 threshold)
      {
        lastLoop_ = now;
        if (alarmed_ && armed_) nextAsk_ = qMax (nextAsk_, nextAskMs (now - beatAt_, threshold));
      }

      bool alarmed () const {return alarmed_;}
      qint64 stallMs () const {return lastStallMs_;}
      // voce 494: da quanto la finestra e' ferma adesso (0 appena dopo un battito o una sospensione, 0 se non armato)
      qint64 stalledMs (qint64 now) const {return armed_ ? qMax<qint64> (0, now - beatAt_) : 0;}
      // voce 494, per la TX: dall'ultimo battito vero, senza ripartire dopo una «sospensione». Revisione avversaria:
      // sul PC con 4 GB che lavora sul file di paging anche il thread di guardia salta piu' di 5 s, proprio quando la
      // finestra e' ferma, e con stalledMs i 15 s ripartivano ogni volta. Dopo una sospensione vera del PC la finestra
      // batte subito (il passo dopo la sospensione non decide: Verdict::Suspended), quindi niente arresti a vuoto
      qint64 txStalledMs (qint64 now) const {return armed_ ? qMax<qint64> (0, now - lastBeatAt_) : 0;}

    private:
      bool armed_ = false;
      bool alarmed_ = false;
      quint64 lastBeat_ = 0;
      qint64 beatAt_ = 0;
      qint64 lastBeatAt_ = 0;   // voce 494: istante dell'ultimo battito, non toccato dalle sospensioni
      qint64 lastLoop_ = 0;
      qint64 nextAsk_ = 0;
      qint64 lastStallMs_ = 0;
    };

    // testo del messaggio (tradotto da chi lo chiama). pttState: 0 nessun PTT chiesto, 1 PTT chiesto
    struct Texts
    {
      QString title;
      QString body;
    };
    // txStop (voce 494): la TX e' gia' stata fermata dal cane da guardia (Done) o non confermata (Unconfirmed)
    Texts messageTexts (qint64 stallSeconds, QString const& zipPath, bool zipOk, bool pttRequested,
                        TxStop txStop = TxStop::None);

    // ---- dalla finestra e dalla configurazione (thread dell'interfaccia) ----
    // avvia il thread di guardia; dataDir/iniPath/instance/homeDir/screens per il pacchetto per l'assistenza
    void start (QString const& dataDir, QString const& iniPath, QString const& instance, QString const& homeDir,
                bool testMode, QString const& screens);
    void beat (bool decoderBusy, bool modalOpen = false);   // ogni secondo, dal QTimer della finestra
    void disarm ();                 // chiusura normale: da qui in poi non si guarda piu'
    void stop ();                   // fine del programma: ferma e aspetta il thread di guardia
    void noteUserAction (QString const& what);   // ultima azione dell'utente (clic, tasto), dal filtro degli eventi

    // ---- dalla configurazione (Configuration.cpp): solo header, cosi' i test che includono Configuration.cpp non
    // hanno bisogno del cane da guardia ne' del pacchetto per l'assistenza ----
    struct Board
    {
      std::atomic<bool> txRequested {false};   // PTT o Tune chiesti alla radio
      std::atomic<bool> catStuck {false};      // voce 479: thread della radio fermo
      std::atomic<int> paused {0};             // lavori lunghi voluti nel thread della finestra (Pause)
      // voce 494: TX fermata dal cane da guardia e non ancora vista dalla finestra. Finche' e' vero la configurazione
      // rifiuta PTT, Tune e audio TCI e manda alla radio PTT e Tune spenti; la finestra, appena riparte, spegne
      // «Abilita TX», ferma la TX come Halt e lo toglie (takeTxHeld)
      std::atomic<bool> txHeld {false};
      // voce 494, revisione avversaria: esito vero di Transceiver::release_ptt, scritto dal thread della radio
      // (TransceiverBase). 0 non ancora fatto (anche: rimandato alla fine di un set in corso), 1 PTT tolto, -1 errore
      // della porta, -2 la radio dice ancora PTT acceso. Il segno di fine in coda dice solo che la richiesta e' passata,
      // non che il PTT e' giu'
      std::atomic<int> rigReleaseResult {0};
      std::mutex mutex;
      // come fermare la radio da un altro thread: accoda Transceiver::stop nel thread della radio e chiama done (dal
      // thread della radio) quando e' stata eseguita. Vuota = nessuna radio
      std::function<void (std::function<void ()> done)> rigStop;
      // voce 494: come togliere PTT e Tune senza chiudere la radio (Transceiver::release_ptt, in coda al thread della
      // radio) e come fermare l'audio di TX (Modulator, in coda al thread dell'audio). done dal thread che l'ha fatto
      std::function<void (std::function<void ()> done)> rigRelease;
      std::function<void (std::function<void ()> done)> audioStop;
    };
    inline Board& board () {static Board b; return b;}
    inline void setTxRequested (bool on) {board ().txRequested.store (on);}
    inline bool txHeld () {return board ().txHeld.load ();}
    // dalla finestra (thread dell'interfaccia): vero una volta sola dopo un arresto del cane da guardia
    inline bool takeTxHeld () {return board ().txHeld.exchange (false);}
    inline void setRigRelease (std::function<void (std::function<void ()> done)> f)
    {
      std::lock_guard<std::mutex> lock {board ().mutex};
      board ().rigRelease = std::move (f);
    }
    inline void setAudioStop (std::function<void (std::function<void ()> done)> f)
    {
      std::lock_guard<std::mutex> lock {board ().mutex};
      board ().audioStop = std::move (f);
    }
    inline void setCatStuck (bool on) {board ().catStuck.store (on);}
    // pausa per la durata di un lavoro lungo nel thread della finestra (Impostazioni, import ADIF): la soglia sale a
    // 10 minuti (effectiveThresholdMs). Solo header: va bene anche nelle librerie e nei test
    struct Pause
    {
      Pause () {++board ().paused;}
      ~Pause () {--board ().paused;}
      Pause (Pause const&) = delete;
      Pause& operator= (Pause const&) = delete;
    };
    inline void setRigStop (std::function<void (std::function<void ()> done)> f)
    {
      std::lock_guard<std::mutex> lock {board ().mutex};
      board ().rigStop = std::move (f);
    }
  }
}

#endif
