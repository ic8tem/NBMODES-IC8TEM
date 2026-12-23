// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 487): cane da guardia della finestra (vedi NbmGuiWatch.hpp)
#include "NbmGuiWatch.hpp"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <memory>
#include <string>
#include <mutex>
#include <thread>

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QEvent>
#include <QMetaEnum>
#include <QObject>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <QWidget>

#include <boost/log/core.hpp>

#include "Logger.hpp"
#include "NbmInstanceLock.hpp"
#include "NbmSupportBundle.hpp"

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace nbm
{
  namespace guiwatch
  {
    namespace
    {
      QString tr (char const * text) {return QCoreApplication::translate ("GuiWatch", text);}

      // ---- stato condiviso fra la finestra e il thread di guardia ----
      std::atomic<quint64> g_beat {0};
      std::atomic<bool> g_armed {false};
      std::atomic<bool> g_reset {false};
      std::atomic<bool> g_exiting {false};        // stop (): niente piu' registro dal thread di guardia          // nuova finestra (cambio di configurazione): il conto riparte
      std::atomic<bool> g_decoderBusy {false};
      std::atomic<bool> g_modal {false};          // all'ultimo battito c'era un dialog modale aperto
      std::atomic<bool> g_explicit {false};       // soglia data con NBM_GUI_WATCH_S (prove): niente aumenti
      // ultimo evento consegnato a un oggetto della finestra: se la finestra si ferma dentro un evento, e' questo
      std::atomic<char const *> g_lastClass {nullptr};
      std::atomic<char const *> g_lastParentClass {nullptr};
      std::atomic<int> g_lastType {0};

      std::timed_mutex g_mutex;                   // tutto quello che segue
      QString g_lastAction;
      qint64 g_lastActionMs = 0;                  // ora UTC in ms
      support::Inputs g_inputs;
      qint64 g_threshold = 0;

      QString yesNo (bool b) {return b ? QStringLiteral ("si'") : QStringLiteral ("no");}

      // filtro degli eventi dell'applicazione: due scritture atomiche per evento (costo trascurabile anche sui PC
      // vecchi); testo solo per i clic e i tasti dell'utente
      class Probe : public QObject
      {
      public:
        using QObject::QObject;
        bool eventFilter (QObject * o, QEvent * e) override
        {
          auto const t = e->type ();
          g_lastType.store (static_cast<int> (t), std::memory_order_relaxed);
          g_lastClass.store (o->metaObject ()->className (), std::memory_order_relaxed);
          g_lastParentClass.store (o->parent () ? o->parent ()->metaObject ()->className () : nullptr, std::memory_order_relaxed);
          if ((t == QEvent::MouseButtonRelease || t == QEvent::KeyPress) && o->isWidgetType ())
            {
              auto const* w = static_cast<QWidget *> (o);
              QString what = t == QEvent::KeyPress ? QStringLiteral ("tasto su ") : QStringLiteral ("clic su ");
              what += QString::fromLatin1 (o->metaObject ()->className ());
              if (!o->objectName ().isEmpty ()) what += QStringLiteral (" «") + o->objectName () + QStringLiteral ("»");
              if (w->window () && !w->window ()->windowTitle ().isEmpty () && w->window () != w)
                what += QStringLiteral (" nella finestra «") + w->window ()->windowTitle ().left (60) + QStringLiteral ("»");
              noteUserAction (what);
            }
          return false;
        }
      };

      QString eventName (int type)
      {
        auto const me = QMetaEnum::fromType<QEvent::Type> ();
        auto const* k = me.valueToKey (type);
        return k ? QString::fromLatin1 (k) : QString::number (type);
      }

      QString statusText (qint64 stallMs)
      {
        QString action = QStringLiteral ("nessuna");
        {
          std::unique_lock<std::timed_mutex> lock {g_mutex, std::defer_lock};
          if (lock.try_lock_for (std::chrono::milliseconds (500)) && !g_lastAction.isEmpty ())
            action = g_lastAction + QStringLiteral (" (%1 s prima)").arg ((QDateTime::currentMSecsSinceEpoch () - g_lastActionMs) / 1000);
        }
        auto const* cls = g_lastClass.load ();
        auto const* parent = g_lastParentClass.load ();
        return QStringLiteral ("FINESTRA FERMA da %1 s: ultimo evento in consegna %2 a %3%4; ultima azione dell'utente: %5;"
                               " PTT/Tune chiesti alla radio: %6; thread della radio fermo (voce 479): %7;"
                               " decoder occupato: %8; battiti della finestra: %9; dialog modale o lavoro lungo: %10")
          .arg (stallMs / 1000).arg (eventName (g_lastType.load ()))
          .arg (cls ? QString::fromLatin1 (cls) : QStringLiteral ("?"))
          .arg (parent ? QStringLiteral (" (figlio di %1)").arg (QString::fromLatin1 (parent)) : QString {})
          .arg (action, yesNo (board ().txRequested.load ()), yesNo (board ().catStuck.load ()), yesNo (g_decoderBusy.load ()))
          .arg (g_beat.load ())
          .arg (yesNo (g_modal.load () || board ().paused.load () > 0));
      }

      // lavoro che puo' bloccarsi (registro con la sua coda piena, disco lento) in un thread a parte con un limite:
      // il messaggio deve comparire comunque. Il thread si stacca; se non finisce resta li' fino all'uscita.
      template <typename F>
      bool runLimited (F f, int ms)
      {
        auto done = std::make_shared<std::atomic<bool>> (false);
        try
          {
            // IC8TEM-Claude (22/12, voce 551): un'eccezione qui dentro (memoria finita) chiudeva il programma
            std::thread {[f, done] () mutable {try {f ();} catch (...) {} done->store (true);}}.detach ();
          }
        catch (...)
          {
            return false;
          }
        QElapsedTimer t;
        t.start ();
        while (!done->load () && t.elapsed () < ms) QThread::msleep (50);
        return done->load ();
      }

      // IC8TEM-Claude (17/12, voce 487, revisione avversaria): il registro verboso ha un sink sincrono con un mutex; se
      // la finestra e' ferma proprio mentre scrive (disco lento, antivirus), una LOG_* diretta fermerebbe anche il cane
      // da guardia, cioe' niente messaggio e niente chiusura. Ogni riga in un thread a parte, al massimo 500 ms
      void logLimited (int level, std::string const& text)
      {
        if (g_exiting.load ()) return;
        runLimited ([level, text] {
            if (level >= 2) LOG_ERROR (text);
            else if (level == 1) LOG_WARN (text);
            else LOG_INFO (text);
          }, 500);
      }

#ifdef Q_OS_WIN
      // ---- MessageBox con i pulsanti «Chiudi» e «Aspetta» (gancio CBT del solo thread di guardia, da Windows 95) ----
      thread_local HHOOK t_hook = nullptr;
      thread_local HWND t_box = nullptr;
      thread_local quint64 t_beatAtShow = 0;
      thread_local bool t_recovered = false;
      thread_local int t_autoAnswer = 0;          // solo prove: IDYES o IDNO dopo 3 s
      thread_local int t_ticks = 0;
      thread_local bool t_yesNo = true;          // il messaggio «PTT non confermato» (OK) non sparisce da solo
      std::wstring t_close, t_wait;

      void CALLBACK boxTimer (HWND hwnd, UINT, UINT_PTR, DWORD)
      {
        ++t_ticks;
        if (t_yesNo && g_beat.load () != t_beatAtShow)   // la finestra si e' ripresa: il messaggio non serve piu'
          {
            t_recovered = true;
            PostMessageW (hwnd, WM_COMMAND, MAKEWPARAM (IDNO, BN_CLICKED), 0);
          }
        else if (t_autoAnswer && t_ticks >= 6)
          PostMessageW (hwnd, WM_COMMAND, MAKEWPARAM (t_autoAnswer, BN_CLICKED), 0);
      }

      LRESULT CALLBACK cbtHook (int code, WPARAM wp, LPARAM lp)
      {
        wchar_t cls[16] = {};
        if (code == HCBT_ACTIVATE && !t_box && GetClassNameW (reinterpret_cast<HWND> (wp), cls, 16) && !wcscmp (cls, L"#32770"))
          {
            t_box = reinterpret_cast<HWND> (wp);
            if (!t_close.empty ()) SetDlgItemTextW (t_box, IDYES, t_close.c_str ());
            if (!t_wait.empty ()) SetDlgItemTextW (t_box, IDNO, t_wait.c_str ());
            SetTimer (t_box, 1, 500, boxTimer);
          }
        return CallNextHookEx (t_hook, code, wp, lp);
      }

      // vero = chiudi. *recovered: la finestra si e' ripresa mentre il messaggio era aperto
      bool ask (Texts const& texts, bool * recovered, UINT icon = MB_ICONWARNING, bool yesNoBox = true)
      {
        t_box = nullptr;
        t_recovered = false;
        t_ticks = 0;
        t_yesNo = yesNoBox;
        t_beatAtShow = g_beat.load ();
        t_close = tr ("Close").toStdWString ();
        t_wait = tr ("Wait").toStdWString ();
        t_autoAnswer = 0;
        if (QStandardPaths::isTestModeEnabled ())
          {
            auto const a = qEnvironmentVariable ("NBM_GUI_WATCH_ANSWER");
            if (a == QStringLiteral ("close")) t_autoAnswer = yesNoBox ? IDYES : IDOK;
            else if (a == QStringLiteral ("wait")) t_autoAnswer = yesNoBox ? IDNO : IDOK;
          }
        t_hook = SetWindowsHookExW (WH_CBT, cbtHook, nullptr, GetCurrentThreadId ());
        int const r = MessageBoxW (nullptr, texts.body.toStdWString ().c_str (), texts.title.toStdWString ().c_str (),
                                   (yesNoBox ? MB_YESNO | MB_DEFBUTTON2 : MB_OK) | icon | MB_TOPMOST | MB_SETFOREGROUND);
        if (t_hook) UnhookWindowsHookEx (t_hook);
        t_hook = nullptr;
        t_box = nullptr;
        if (recovered) *recovered = t_recovered;
        return r == IDYES && !t_recovered;
      }
#endif

      void forcedExit (qint64 stallMs, bool txRequested)
      {
        logLimited (2, "FINESTRA FERMA da " + std::to_string (stallMs / 1000) + " s: l'utente ha scelto di chiudere NBMODES dal messaggio del cane da guardia");
        // 1) la radio: Transceiver::stop nel thread della radio toglie il PTT e lo split (come la chiusura normale)
        // revisione: la funzione si chiama tenendo il mutex (accoda solo due eventi): ~Configuration::impl la toglie
        // prendendo lo stesso mutex, quindi non si emette mai su una configurazione gia' distrutta
        auto done = std::make_shared<std::atomic<bool>> (false);
        bool haveRig = false;
        for (int i = 0; i < 10; ++i)   // al massimo 0,5 s: la configurazione lo tiene solo per un istante
          {
            std::unique_lock<std::mutex> lock {board ().mutex, std::try_to_lock};
            if (lock.owns_lock ())
              {
                if (board ().rigStop) {haveRig = true; board ().rigStop ([done] {done->store (true);});}
                break;
              }
            QThread::msleep (50);
          }
        bool rigStopped = false;
        if (haveRig)
          {
            QElapsedTimer t;
            t.start ();
            while (!done->load () && t.elapsed () < 3000) QThread::msleep (50);
            rigStopped = done->load ();
            logLimited (1, std::string {"Cane da guardia: arresto della radio (PTT tolto, split tolto) "}
                        + (rigStopped ? "eseguito dal thread della radio" : "NON confermato entro 3 s (thread della radio fermo o occupato)"));
          }
#ifdef Q_OS_WIN
        if (txRequested && !rigStopped)
          {
            Texts t;
            t.title = tr ("NBMODES is not responding");
            t.body = tr ("I could not confirm that the PTT was released: the radio may still be transmitting.\n\n"
                         "Switch the radio to receive by hand (or turn it off) now.");
            ask (t, nullptr, MB_ICONERROR, false);
          }
#else
        Q_UNUSED (txRequested);
#endif
        // 2) registro e blocco dell'istanza; le impostazioni non si possono salvare da qui (gli oggetti sono della
        // finestra, ferma magari proprio dentro QSettings): restano quelle dell'ultimo salvataggio
        runLimited ([] {
            LOG_ERROR ("Chiusura forzata dal cane da guardia della finestra: impostazioni non salvate da qui (restano"
                       " quelle dell'ultimo salvataggio), blocco dell'istanza tolto");
            boost::log::core::get ()->flush ();
            std::fflush (nullptr);
          }, 3000);
        if (auto const& release = nbm::instance::beforeForcedExit ()) release ();
#ifdef Q_OS_WIN
        TerminateProcess (GetCurrentProcess (), 3);
#endif
        std::_Exit (3);
      }

      // IC8TEM-Claude (18/12, voce 494, IC8TEM: «Ferma la TX dopo 15 s»): finestra ferma in TX. Dal thread di guardia,
      // senza la finestra:
      //   1) txHeld: da qui la configurazione (thread della finestra, quando riparte) rifiuta PTT, Tune e audio TCI e
      //      la finestra spegne «Abilita TX» (MainWindow::nbmGuiWatchTxHeld). Prima di tutto il resto, cosi' anche se
      //      la finestra riparte a meta' la TX non torna;
      //   2) l'audio di TX: Modulator (e flusso JTTY) fermati in coda al thread dell'audio, vivo anche a finestra ferma.
      //      Con il VOX e' questo che toglie la TX;
      //   3) il PTT: Transceiver::release_ptt in coda al thread della radio (CAT, DTR/RTS, TCI, OmniRig, DX Lab, HRD
      //      passano tutti da li'); toglie anche il Tune e l'audio TCI. La radio resta collegata.
      // Le funzioni le registrano la finestra (audio) e la configurazione (radio) e le tolgono, con lo stesso mutex,
      // prima di distruggere gli oggetti: chiamarle tenendo il mutex non tocca mai oggetti gia' distrutti (come rigStop).
      // Si aspetta al massimo 3 s la conferma dei due thread. Non coperto: un thread della radio fermo esso stesso
      // (voce 479, «thread della radio fermo» nel registro): allora il PTT CAT/DTR/RTS non si puo' togliere da qui e il
      // messaggio a 60 s chiede di mettere la radio in ricezione a mano. Un PTT dato da un programma esterno (MMTTY in
      // JTTY) non passa da NBMODES. Dalla revisione avversaria, non coperti nemmeno: (a) JTTY avviato da MMTTY con il
      // VOX (g_iptt 0): l'audio e' di NBMODES ma nessun PTT e' chiesto, quindi txRequested resta falso e qui non si
      // ferma nulla; (b) se questo thread sta preparando il pacchetto per l'assistenza (fino a 60 s, dopo un blocco
      // senza TX) l'arresto di un nuovo blocco in TX arriva solo dopo; (c) un release arrivato nel ciclo annidato di
      // start o di un poll del TCI (non di set) si fa subito, raro perche' la chiusura della radio azzera txRequested;
      // (d) un Reply UDP (JTAlert, GridTracker) o un testo JTTY arrivati durante il blocco e letti dopo che la finestra
      // ha gia' spento «Abilita TX» possono riavviare la TX: e' una richiesta esterna, come a finestra viva
      TxStop stopTx (qint64 stallMs)
      {
        board ().txHeld.store (true);
        board ().rigReleaseResult.store (0);
        auto const audioDone = std::make_shared<std::atomic<bool>> (false);
        auto const rigDelivered = std::make_shared<std::atomic<bool>> (false);
        bool haveAudio = false, haveRig = false;
        for (int i = 0; i < 10; ++i)   // al massimo 0,5 s: chi registra le funzioni tiene il mutex solo per un istante
          {
            std::unique_lock<std::mutex> lock {board ().mutex, std::try_to_lock};
            if (lock.owns_lock ())
              {
                if (board ().audioStop) {haveAudio = true; board ().audioStop ([audioDone] {audioDone->store (true);});}
                if (board ().rigRelease) {haveRig = true; board ().rigRelease ([rigDelivered] {rigDelivered->store (true);});}
                break;
              }
            QThread::msleep (50);
          }
        logLimited (2, "FINESTRA FERMA da " + std::to_string (stallMs / 1000) + " s durante la trasmissione: il cane da"
                    " guardia ferma la TX (voce 494): audio di TX " + (haveAudio ? "fermato" : "non raggiungibile")
                    + ", PTT e Tune " + (haveRig ? "tolti" : "non raggiungibili (nessuna radio)")
                    + "; «Abilita TX» si spegne quando la finestra riparte");
        // revisione avversaria: il PTT conta come tolto solo con l'esito vero di release_ptt (rigReleaseResult), non
        // con il segno di fine in coda: un release rimandato alla fine di un set in corso, o finito con un errore della
        // porta, non e' un PTT giu'
        auto const rigResult = [] {return board ().rigReleaseResult.load ();};
        QElapsedTimer t;
        t.start ();
        while (((haveAudio && !audioDone->load ()) || (haveRig && rigResult () == 0)) && t.elapsed () < 3000)
          QThread::msleep (50);
        int const rig = rigResult ();
        auto const outcome = txStopOutcome (haveRig, rig == 1, haveAudio, audioDone->load ());
        logLimited (outcome == TxStop::Done ? 1 : 2, std::string {"Cane da guardia, arresto della TX: "}
                    + "audio " + (!haveAudio ? "-" : audioDone->load () ? "fermo (thread dell'audio)" : "NON confermato entro 3 s")
                    + ", PTT " + (!haveRig ? "-" : rig == 1 ? "tolto (thread della radio)"
                                  : rig == -2 ? "NON confermato: la radio dice ancora PTT acceso (comando ignorato, radio non pronta)"
                                  : rig < 0 ? "NON confermato: errore della porta (radio fuori linea, la chiusura riprova il PTT giu')"
                                  : rigDelivered->load () ? "NON confermato entro 3 s (la radio era a meta' di un comando)"
                                  : "NON confermato entro 3 s (thread della radio fermo o occupato: radio in ricezione a mano)"));
        return outcome;
      }

      class WatchThread : public QThread
      {
      public:
        void run () override
        {
          QElapsedTimer clock;
          clock.start ();
          qint64 startedAt = 0;
          Tracker tracker;
          bool zipDone = false;
          QString zipPath;
          bool zipOk = false;
          TxStop txStop = TxStop::None;   // voce 494: TX fermata in questo blocco (per il messaggio a 60 s)
          quint64 txStopBeat = 0;
          while (!isInterruptionRequested ())
            {
              QThread::msleep (1000);
              if (g_reset.exchange (false)) {tracker = Tracker {}; zipDone = false; startedAt = clock.elapsed (); txStop = TxStop::None;}
              if (!g_armed.load ()) {tracker = Tracker {}; continue;}
              qint64 threshold;
              {
                std::unique_lock<std::timed_mutex> lock {g_mutex, std::defer_lock};
                if (!lock.try_lock_for (std::chrono::milliseconds (500))) continue;
                threshold = g_threshold;
              }
              qint64 const baseThreshold = threshold;
              if (!g_explicit.load ())
                threshold = effectiveThresholdMs (threshold, clock.elapsed () - startedAt,
                                                  board ().paused.load () > 0, g_modal.load ());
              auto const v = tracker.step (clock.elapsed (), g_beat.load (), threshold);
              // voce 494: la finestra si e' mossa dopo l'arresto: il prossimo blocco e' un altro
              if (txStop != TxStop::None && g_beat.load () != txStopBeat) txStop = TxStop::None;
              if (v != Verdict::Idle && v != Verdict::Suspended
                  && shouldStopTx (tracker.txStalledMs (clock.elapsed ()), board ().txRequested.load (), board ().txHeld.load (),
                                   txStopAfterMs (baseThreshold)))
                {
                  txStopBeat = g_beat.load ();
                  qint64 const stall = tracker.txStalledMs (clock.elapsed ());
                  txStop = stopTx (stall);   // revisione avversaria: prima l'arresto, poi le righe del registro
                  logLimited (2, statusText (stall).toStdString ());
                  tracker.resumed (clock.elapsed (), threshold);   // fermo apposta fino a 3,5 s: non e' una sospensione
                }
              switch (v)
                {
                case Verdict::Suspended:
                  logLimited (0, "Cane da guardia della finestra: il PC era sospeso o fermo, il conto riparte");
                  break;
                case Verdict::Recovered:
                  logLimited (1, "Cane da guardia: la finestra risponde di nuovo (era ferma da " + std::to_string (tracker.stallMs () / 1000) + " s)");
                  break;
                case Verdict::Hung:
                  {
                    qint64 const stall = tracker.stallMs ();
                    quint64 const beatAtHung = g_beat.load ();
                    bool const tx = board ().txRequested.load ();
                    auto const status = statusText (stall);
                    logLimited (2, status.toStdString ());
                    if (!zipDone)
                      {
                        zipDone = true;
                        support::Inputs in;
                        {
                          std::unique_lock<std::timed_mutex> lock {g_mutex, std::defer_lock};
                          if (lock.try_lock_for (std::chrono::milliseconds (500))) in = g_inputs;
                        }
                        auto const dir = qEnvironmentVariable ("NBM_SUPPORT_BUNDLE_DIR");
                        zipPath = QDir {dir.isEmpty () ? support::defaultFolder () : dir}.filePath (support::fileName (QDateTime::currentDateTimeUtc ()));
                        auto ok = std::make_shared<std::atomic<bool>> (false);
                        // fino a 60 s: il registro di oggi (fino a 32 MB) si comprime su un PC lento
                        runLimited ([in, zipPath, ok] {
                            QString error;
                            ok->store (support::create (zipPath, in, support::plan (in), &error));
                          }, 60000);
                        // revisione: create scrive nel registro dopo aver rinominato lo zip; se il registro e' fermo
                        // lo zip c'e' lo stesso
                        zipOk = ok->load () || QFile::exists (zipPath);
                      }
                    bool recovered = false;
#ifdef Q_OS_WIN
                    if (g_beat.load () != beatAtHung)   // ripresa mentre si preparava il pacchetto: niente messaggio
                      {
                        tracker.resumed (clock.elapsed (), threshold);
                        break;
                      }
                    bool const close = ask (messageTexts (stall / 1000, QDir::toNativeSeparators (zipPath), zipOk, tx, txStop), &recovered);
                    tracker.resumed (clock.elapsed (), threshold);
                    if (close) forcedExit (tracker.stallMs (), board ().txRequested.load ());
                    if (!recovered) logLimited (1, "Cane da guardia: l'utente ha scelto di aspettare ancora");
#endif
                    Q_UNUSED (recovered);
                  }
                  break;
                default:
                  break;
                }
            }
        }
      };

      WatchThread * g_thread = nullptr;   // mai distrutto: se non si ferma in tempo, finisce con il processo
      Probe * g_probe = nullptr;
    }

    Texts messageTexts (qint64 stallSeconds, QString const& zipPath, bool zipOk, bool pttRequested, TxStop txStop)
    {
      Texts t;
      t.title = tr ("NBMODES is not responding");
      t.body = tr ("NBMODES has not responded for %1 s.").arg (stallSeconds) + QStringLiteral ("\n\n");
      if (zipOk)
        t.body += tr ("I prepared the support package in:\n%1\nSend it to IC8TEM with a few words on what you were doing.").arg (zipPath);
      else
        t.body += tr ("I could not prepare the support package (Help menu, when NBMODES works again).");
      t.body += QStringLiteral ("\n\n");
      // voce 494: la TX e' gia' stata fermata dopo 15 s
      if (txStop == TxStop::Done)
        t.body += tr ("The transmission was stopped (PTT and audio released). It will not restart by itself:"
                      " Enable TX is switched off when NBMODES recovers.") + QStringLiteral ("\n\n");
      else if (txStop == TxStop::Unconfirmed)
        t.body += tr ("WARNING: I tried to stop the transmission but the radio did not confirm it."
                      " Switch the radio to receive by hand now.") + QStringLiteral ("\n\n");
      else if (pttRequested)
        t.body += tr ("WARNING: the radio was asked to transmit. Before closing, NBMODES tries to release the PTT;"
                      " if the radio stays in transmission, switch it to receive by hand.") + QStringLiteral ("\n\n");
      t.body += tr ("Close the program?\n\n"
                    "Close: NBMODES closes now (the latest changes to the window, band and mode may not be saved).\n"
                    "Wait: give it more time; this message goes away by itself if NBMODES recovers.");
      return t;
    }

    void start (QString const& dataDir, QString const& iniPath, QString const& instance, QString const& homeDir,
                bool testMode, QString const& screens)
    {
#ifdef Q_OS_WIN
      bool ok = false;
      qint64 env = qEnvironmentVariableIntValue ("NBM_GUI_WATCH_S", &ok);
      qint64 const threshold = thresholdMs (QThread::idealThreadCount (), ok ? env : -1);
      g_explicit.store (ok && env > 0);
      {
        std::lock_guard<std::timed_mutex> lock {g_mutex};
        g_inputs.dataDir = dataDir;
        g_inputs.iniPath = iniPath;
        g_inputs.instance = instance;
        g_inputs.homeDir = homeDir;
        g_inputs.testMode = testMode;
        g_inputs.screens = screens;
        g_threshold = threshold;
      }
      if (!threshold)
        {
          LOG_INFO ("Cane da guardia della finestra: spento (NBM_GUI_WATCH_S=0)");
          return;
        }
      g_exiting.store (false);
      g_beat.store (0);
      g_reset.store (true);
      g_armed.store (true);
      if (!g_probe)
        {
          g_probe = new Probe {QCoreApplication::instance ()};
          QCoreApplication::instance ()->installEventFilter (g_probe);
        }
      if (!g_thread)
        {
          g_thread = new WatchThread;
          g_thread->setObjectName (QStringLiteral ("nbm-gui-watch"));
          g_thread->start (QThread::HighPriority);
        }
      LOG_INFO ("Cane da guardia della finestra: attivo, soglia " << threshold / 1000 << " s");
      // prova (solo --test-mode): NBM_TEST_GUI_HANG=<s> ferma la finestra per <s> secondi 15 s dopo l'avvio
      int const hang = testMode ? qEnvironmentVariableIntValue ("NBM_TEST_GUI_HANG") : 0;
      // voce 494: con NBM_TEST_GUI_HANG_TX=1 il blocco avviene «in TX»: si accende solo il segnale «PTT chiesto» del
      // cane da guardia (niente PTT, niente audio veri), per provare l'arresto a 15 s e la ripresa senza TX
      bool const hangTx = hang > 0 && qEnvironmentVariableIntValue ("NBM_TEST_GUI_HANG_TX") == 1;
      if (hang > 0)
        QTimer::singleShot (15000, g_probe, [hang, hangTx] {
            if (hangTx)
              {
                setTxRequested (true);
                LOG_WARN ("PROVA NBM_TEST_GUI_HANG_TX: segnale «PTT chiesto» acceso (simulato, niente TX vera)");
              }
            LOG_WARN ("PROVA NBM_TEST_GUI_HANG: la finestra si ferma per " << hang << " s");
            QThread::sleep (static_cast<unsigned long> (hang));
            LOG_WARN ("PROVA NBM_TEST_GUI_HANG: la finestra riparte");
          });
#else
      Q_UNUSED (dataDir); Q_UNUSED (iniPath); Q_UNUSED (instance); Q_UNUSED (homeDir); Q_UNUSED (testMode); Q_UNUSED (screens);
      LOG_INFO ("Cane da guardia della finestra: spento fuori da Windows");
#endif
    }

    void beat (bool decoderBusy, bool modalOpen)
    {
      g_decoderBusy.store (decoderBusy, std::memory_order_relaxed);
      g_modal.store (modalOpen, std::memory_order_relaxed);
      g_beat.fetch_add (1);
    }

    void disarm ()
    {
      g_armed.store (false);
    }

    void stop ()
    {
      g_exiting.store (true);
      g_armed.store (false);
      if (g_thread)
        {
          g_thread->requestInterruption ();
          g_thread->wait (2500);   // senza limite no: se il thread e' dentro il messaggio si esce lo stesso
        }
      if (g_probe && QCoreApplication::instance ()) QCoreApplication::instance ()->removeEventFilter (g_probe);
    }

    void noteUserAction (QString const& what)
    {
      std::unique_lock<std::timed_mutex> lock {g_mutex, std::defer_lock};
      if (!lock.try_lock_for (std::chrono::milliseconds (20))) return;
      g_lastAction = what;
      g_lastActionMs = QDateTime::currentMSecsSinceEpoch ();
    }
  }
}
