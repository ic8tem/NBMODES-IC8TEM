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
            beatAt_ = lastLoop_ = now;
            return Verdict::Ok;
          }
        bool const gap = now - lastLoop_ > kSuspendGapMs;
        lastLoop_ = now;
        if (beat != lastBeat_)
          {
            lastBeat_ = beat;
            qint64 const stall = now - beatAt_;
            beatAt_ = now;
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

    private:
      bool armed_ = false;
      bool alarmed_ = false;
      quint64 lastBeat_ = 0;
      qint64 beatAt_ = 0;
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
    Texts messageTexts (qint64 stallSeconds, QString const& zipPath, bool zipOk, bool pttRequested);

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
      std::mutex mutex;
      // come fermare la radio da un altro thread: accoda Transceiver::stop nel thread della radio e chiama done (dal
      // thread della radio) quando e' stata eseguita. Vuota = nessuna radio
      std::function<void (std::function<void ()> done)> rigStop;
    };
    inline Board& board () {static Board b; return b;}
    inline void setTxRequested (bool on) {board ().txRequested.store (on);}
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
