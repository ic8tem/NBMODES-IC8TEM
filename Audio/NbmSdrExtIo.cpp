// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S5): motore ExtIO (Windows). Carica una DLL ExtIO_*.dll (HDSDR/Winrad), anche
// quella dell'IC-7610 per l'uscita I/Q sulla porta USB 2 (DLL Icom, non inclusa nell'installer).
//
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): prima NBMODES a 64 bit
// rifiutava le DLL a 32 bit, cioe' quasi tutte. Ora il motore guarda l'architettura della DLL e sceglie da solo il
// collegamento: dentro NBMODES se e' la stessa, col ponte nbm-extio32.exe se la DLL e' a 32 bit e NBMODES a 64. Per
// l'operatore non cambia niente, e name () resta "extio".
//
// Config oltre a device, centerHz e rate: extioShowGui (finestra della DLL aperta all'avvio), extioSetRate (campionamento
// piu' basso della DLL che basti per rate; di serie la DLL tiene il suo), extioOpenMs e extioCloseMs (attese massime).
//
// Una DLL puo' metterci secondi ad aprirsi (carica il firmware nella radio, apre un riquadro se la radio manca) o non rispondere
// piu'. Nel thread della sorgente ci sono anche l'audio della radio e la trasmissione: percio' open () torna subito, e come e'
// andata lo dice onOpened. Anche close () torna subito (voce 707): la DLL si chiude in un altro thread, e chi riapre l'aspetta.
// E in un altro thread se ne guarda il file: un disco che dormiva o una cartella di rete possono metterci secondi.
//
// Thread: la DLL chiama da thread suoi. I campioni vanno a onSamples da li', con feedMutex_; tutto il resto passa in coda
// (ctx_) al thread della sorgente, quello di open (): onOpened, onRateChanged, onCenterChanged, onHealth e onWarning.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmPeMachine.hpp"
#include "Audio/NbmRadioCenter.hpp"

#if defined (Q_OS_WIN)
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>
#include "Audio/NbmSdrClosings.hpp"
#include "Audio/NbmSdrExtIo.hpp"
#include "Audio/extio32/nbm-extio-host.h"
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "widgets/NbmCloseOrder.hpp"

namespace nbm
{
  namespace
  {
    // ---- DLL dentro NBMODES ----

    // Prima la DLL girava nel thread della sorgente, senza un ciclo di messaggi per le sue finestre, e SetHWLO si chiamava coi
    // lucchetti della sorgente presi: se la DLL aspettava la fine di una callback, ferma su quei lucchetti, si bloccava tutto.
    // Ora ha un thread suo (l'ospite). Se si pianta, stop () la lascia li' invece di aspettarla per sempre.
    class DirectLink final : public extio::Link
    {
    public:
      ~DirectLink () override {stop (true);}

      void start (extio::Params const& p, extio::Listener * listener) override
      {
        closeMs_ = p.closeMs;
        state_ = std::make_shared<State> ();
        state_->dll = QDir::toNativeSeparators (p.dll).toStdWString ();
        state_->listener = listener;
        NbmExtIoHost& host = state_->host;
        host.dll = &state_->dll[0];
        host.flags = (p.showGui ? NbmExtIoOpenShow : 0) | (p.setRate ? NbmExtIoOpenSetRate : 0);
        host.center = p.centerHz;
        host.wantRate = p.rate;
        host.deliver = &DirectLink::deliver;
        host.user = state_.get ();
        thread_ = std::thread {[state = state_, ms = 4 * closeMs_, earlier = SdrClosings::last ()] {
            SdrClosings::wait (earlier, SdrClosings::WaitMs);
            if (takeTurn (*state, ms))
              {
                DWORD before = 0;      // niente finestre di Windows se alla DLL ne manca un'altra: lo dice NBMODES
                SetThreadErrorMode (SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &before);
                nbmExtIoHostRun (&state->host);
                leaveTurn ();
              }
            std::lock_guard<std::mutex> lock {state->mutex};
            state->done = true;
            if (state->left) --closing::abandonedThreads ();
            state->finished.notify_all ();
          }};
      }

      void mute () override
      {
        if (!state_) return;
        std::lock_guard<std::mutex> lock {state_->feed};
        state_->listener = nullptr;
      }

      void stop (bool opened) override
      {
        if (!state_) return;
        int const ms = opened ? closeMs_ : 4 * closeMs_;
        nbmExtIoHostPost (&state_->host, NbmExtIoCmdClose, 0, 0);
        bool done = false;
        {
          std::unique_lock<std::mutex> lock {state_->mutex};
          done = state_->finished.wait_for (lock, std::chrono::milliseconds (ms), [this] {return state_->done;});
          state_->left = !done;
          if (!done) ++closing::abandonedThreads ();   // voce 707: se NBMODES finisce prima di lei, esce diretto (voce 652)
        }
        if (done) thread_.join ();
        else
          {
            LOG_ERROR ("ExtIO: la DLL non si chiude dopo " << ms << " ms, la lascio: per usarla ancora serve riavviare NBMODES");
            thread_.detach ();
          }
        state_.reset ();
      }

      void setCenter (quint32 seq, double hz) override
      {
        if (state_) nbmExtIoHostPost (&state_->host, NbmExtIoCmdCenter, seq, hz);
      }

      void showGui (bool on) override
      {
        if (state_) nbmExtIoHostPost (&state_->host, NbmExtIoCmdShow, on, 0);
      }

    private:
      struct State                     // resta vivo finche' il thread dell'ospite non finisce
      {
        State () {InitializeCriticalSection (&host.lock);}
        ~State () {DeleteCriticalSection (&host.lock);}
        State (State const&) = delete;
        State& operator= (State const&) = delete;
        NbmExtIoHost host {};
        std::wstring dll;
        std::mutex feed;               // listener
        extio::Listener * listener {nullptr};
        std::mutex mutex;              // done e left
        std::condition_variable finished;
        bool done {false};
        bool left {false};             // stop () s'e' stancata di aspettarla: se n'andra' da sola
      };

      // La callback ExtIO e' una sola, e gli ospiti vanno uno per volta: chi arriva aspetta che finisca quello di prima (una DLL
      // lasciata andare mentre si apriva). Se non finisce c'e' un'altra sorgente aperta, o una DLL mai chiusa
      struct Turn
      {
        std::mutex mutex;
        std::condition_variable free;
        bool busy {false};
      };
      static Turn& turn () {static auto * t = new Turn; return *t;}   // mai distrutto: serve anche ai thread lasciati li'

      static void leaveTurn ()
      {
        std::lock_guard<std::mutex> lock {turn ().mutex};
        turn ().busy = false;
        turn ().free.notify_all ();
      }

      static bool takeTurn (State& state, int ms)
      {
        bool mine = false;
        {
          std::unique_lock<std::mutex> lock {turn ().mutex};
          mine = turn ().free.wait_for (lock, std::chrono::milliseconds (ms), [] {return !turn ().busy;});
          if (mine) turn ().busy = true;
        }
        std::lock_guard<std::mutex> lock {state.feed};
        if (mine && state.listener) return true;
        if (mine) leaveTurn ();        // intanto la sorgente ha rinunciato
        else if (state.listener)
          state.listener->gone (QCoreApplication::translate ("nbm::SdrAudioInput", "the ExtIO DLL is still busy: close the other source that uses it, or restart NBMODES"));
        return false;
      }

      static int deliver (NbmExtIoHost * host, NbmExtIoHeader const * head, void const * data)
      {
        auto * state = static_cast<State *> (host->user);
        std::lock_guard<std::mutex> lock {state->feed};
        if (!state->listener) return 0;
        state->listener->message (*head, data);
        state->listener->flush ();
        return 1;
      }

      std::shared_ptr<State> state_;
      std::thread thread_;
      int closeMs_ {2500};
    };

    // ---- file della DLL ----

    struct Dll
    {
      QString error;                   // vuoto = si puo' aprire
      bool bridge {false};
    };

    // IC8TEM-Claude (17/12, voce 461): si guarda l'architettura della DLL. Voce 565: quelle a 32 bit passano dal ponte
    Dll look (QString const& path)
    {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly))
        return {QCoreApplication::translate ("nbm::SdrAudioInput", "ExtIO DLL not loaded: %1")
                .arg (QDir::toNativeSeparators (path) + ": " + f.errorString ()), false};
      quint16 const machine = peMachine (f.read (4096));
      if (!machine || machine == peMachineOfThisBuild ()) return {};
      if (machine == PeMachineI386 && peMachineOfThisBuild () == PeMachineAmd64) return {{}, true};
      if (machine == PeMachineAmd64)
        return {QCoreApplication::translate ("nbm::SdrAudioInput", "this ExtIO DLL is 64-bit and this NBMODES is 32-bit: it cannot be loaded (use the 64-bit NBMODES)"), false};
      return {QCoreApplication::translate ("nbm::SdrAudioInput", "this ExtIO DLL is for another processor (PE machine 0x%1): it cannot be loaded").arg (machine, 0, 16), false};
    }

    // ---- motore ----

    class ExtIoBackend final : public IqBackend, private extio::Listener
    {
    public:
      ~ExtIoBackend () override {close ();}
      QString name () const override {return "extio";}
      QString label () const override {return label_;}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}
      bool stopped () const override {return dead_ || paused_;}
      bool opening () const override {return opening_;}
      void showWindow (bool on) override
      {
        params_.showGui = on;          // se non e' ancora partita
        if (link_ && !dead_) link_->showGui (on);
      }

      bool open (QVariantMap const& config, QString *) override
      {
        close ();
        QFileInfo const file {config.value ("device").toString ()};
        params_.dll = file.absoluteFilePath ();
        params_.centerHz = config.value ("centerHz").toDouble ();
        params_.rate = config.value ("rate", 192000).toDouble ();
        params_.setRate = config.value ("extioSetRate").toBool ();
        params_.showGui = config.value ("extioShowGui").toBool ();
        params_.closeMs = config.value ("extioCloseMs", 2500).toInt ();
        label_ = "ExtIO " + file.completeBaseName ();
        radioCenter_ = config.value ("extioHoldCenter").toBool () || extioCenterIsRadio (file.completeBaseName ());
        if (!radioCenter_ && onCenterAsked) onCenterAsked (params_.centerHz);   // voce 810: la DLL ci va appena aperta
        rate_ = params_.rate;
        center_ = askedHz_ = params_.centerHz;
        answered_ = true;
        answering_ = false;
        chain_ = 0;
        told_ = 0;
        seq_ = 0;
        sinceAsk_.start ();
        dead_ = paused_ = false;
        lost_ = lostLogged_ = 0;
        full32_ = false;
        opening_ = true;
        step_ = NbmExtIoStepLoad;
        sinceOpen_.start ();
        {
          std::lock_guard<std::mutex> lock {feedMutex_};
          feeding_ = true;
          rateGate_ = 0;
          buf_.clear ();
        }
        ctx_.reset (new QObject);
        // Il motore puo' chiudersi, o finire, prima che il file sia letto: la risposta torna in questo thread con here, che
        // vive per conto suo, e vale solo se il ctx_ di adesso c'e' ancora
        auto * const here = new QObject;
        looking_ = std::thread {[this, here, alive = QPointer<QObject> {ctx_.get ()}, path = params_.dll] {
            QMetaObject::invokeMethod (here, [this, here, alive, dll = look (path)] {
                here->deleteLater ();
                if (alive) launch (dll);
              }, Qt::QueuedConnection);
          }};
        // mezzo minuto: qualche secondo per il firmware e' normale, e a un riquadro della DLL l'operatore deve poter rispondere
        QTimer::singleShot (config.value ("extioOpenMs", 30000).toInt (), ctx_.get (), [this] {
            static char const * const names[] {"LoadLibrary", "InitHW", "OpenHW", "StartHW"};
            if (opening_)
              opened (QCoreApplication::translate ("nbm::SdrAudioInput", "the ExtIO DLL does not answer (%1)")
                      .arg (names[std::min<quint32> (step_, 3)]));
          });
        return true;
      }

      void close () override
      {
        {
          std::lock_guard<std::mutex> lock {feedMutex_};
          feeding_ = false;            // da qui niente piu' campioni a onSamples
        }
        if (link_) link_->mute ();
        if (link_ || looking_.joinable ())
          SdrClosings::start (name (), [looking = std::move (looking_), link = std::move (link_), opened = !opening_ && !dead_] () mutable {
              if (looking.joinable ()) looking.join ();
              if (link) link->stop (opened);
            });
        ctx_.reset ();                 // gli eventi ancora in coda si scartano
        opening_ = false;
        if (lost_) LOG_WARN ("ExtIO: in tutto " << lost_ << " campioni I/Q persi");
        lost_ = 0;
      }

      // La sorgente chiama coi suoi lucchetti presi: qui niente attese ne' feedMutex_, il comando parte da un altro thread.
      // Il centro vero arriva dopo, in centerAnswer
      // Voce 806: se il centro e' la frequenza della radio (IC-7610) no, come col motore nativo: la sposta solo il CAT, e il centro
      // nuovo lo dice la DLL
      void holdCenter () override {radioCenter_ = true;}

      bool setCenterHz (double hz) override
      {
        if (radioCenter_) return false;
        if (dead_ || (!link_ && !opening_)) return false;
        if (!link_)                    // se ne sta ancora guardando il file: partira' da qui
          {
            params_.centerHz = center_ = askedHz_ = hz;
            if (onCenterAsked) onCenterAsked (hz);
            return true;
          }
        // onCenterChanged fa ricalcolare tutto alla sorgente, che puo' chiedere un altro centro: se la DLL non ne accetta
        // nessuno (fuori dai suoi limiti) si girerebbe a vuoto per sempre. Una richiesta gia' rifiutata non si ripete, e
        // quelle nate da una risposta sono al piu' MaxChain di fila
        if (hz == askedHz_) return !answered_ || std::abs (center_ - hz) < 1.0;
        if (!answering_) chain_ = 0;
        else if (chain_ >= MaxChain) return false;
        askedHz_ = hz;
        answered_ = false;
        sinceAsk_.start ();
        center_ = hz;
        link_->setCenter (++seq_, hz);
        if (onCenterAsked) onCenterAsked (hz);   // voce 810
        return true;
      }

    private:
      template<typename F> void post (F f)
      {
        QMetaObject::invokeMethod (ctx_.get (), std::move (f), Qt::QueuedConnection);
      }

      static double number (NbmExtIoHeader const& head, void const * data)
      {
        double v = 0;
        if (head.size >= sizeof v) std::memcpy (&v, data, sizeof v);
        return v;
      }

      // thread della sorgente: il file e' stato letto
      void launch (Dll const& dll)
      {
        if (!opening_) return;         // e' arrivato dopo extioOpenMs: gia' data per persa
        // IC8TEM-Claude (16/12, voce 381 seguito, IC8TEM: «fai partire altre sessioni che sono ferme»): messaggi d'errore del
        // motore in inglese con la traduzione italiana (prima solo italiano anche con l'interfaccia in inglese); si vedono nel
        // riquadro «Errore della sorgente SDR» (voce 381)
        if (!dll.error.isEmpty ()) return opened (dll.error);
        LOG_INFO ("ExtIO: apro " << QDir::toNativeSeparators (params_.dll)
                  << (dll.bridge ? " (32 bit, col ponte)" : " (dentro NBMODES)"));
        link_ = dll.bridge ? extio::makeBridgeLink () : extio::makeDirectLink ();
        link_->start (params_, this);
      }

      // thread della sorgente: la DLL e' partita, o no
      void opened (QString const& error)
      {
        opening_ = false;
        dead_ = !error.isEmpty ();
        if (onOpened) onOpened (error);
      }

      void started (NbmExtIoHello const& hello)
      {
        if (opening_)
          {
            auto const hwName = QString::fromLocal8Bit (hello.name).simplified ();
            auto const hwModel = QString::fromLocal8Bit (hello.model).simplified ();
            if (!hwName.isEmpty ()) label_ = "ExtIO " + hwName;
            if (!hwModel.isEmpty () && hwModel != hwName) label_ += " " + hwModel;
            if (extioCenterIsRadio (hwName + ' ' + hwModel)) radioCenter_ = true;   // voce 806: DLL con un altro nome
            if (radioCenter_) LOG_INFO ("ExtIO: il centro e' la frequenza della radio, NBMODES non lo sposta");
            else if (onCenterAsked) onCenterAsked (askedHz_);   // voce 810: ci va adesso, l'apertura puo' durare mezzo minuto
            if (hello.rate > 0) rate_ = hello.rate;
            if (hello.center > 0 && !seq_) center_ = hello.center;   // con un centro gia' chiesto vale la sua risposta
            LOG_INFO ("ExtIO: " << hwName << " " << hwModel << ", formato " << hello.type << ", " << rate_.load ()
                      << " S/s, centro " << qint64 (center_) << " Hz, blocchi " << hello.pairs << ", aperta in "
                      << sinceOpen_.elapsed () << " ms");
            opened ({});
          }
        std::lock_guard<std::mutex> lock {feedMutex_};
        --rateGate_;
      }

      // thread del collegamento o della DLL, un messaggio per volta e nell'ordine del flusso
      void message (NbmExtIoHeader const& head, void const * data) override
      {
        switch (head.type)
          {
          case NbmExtIoMsgData:
            feed (head, data);
            break;
          case NbmExtIoMsgStep:
            step_ = head.value;
            break;
          case NbmExtIoMsgHello:
            {
              NbmExtIoHello hello;
              if (head.size < sizeof hello) break;
              std::memcpy (&hello, data, sizeof hello);
              hello.name[sizeof hello.name - 1] = hello.model[sizeof hello.model - 1] = 0;
              rateSeen_ = hello.rate > 0 ? hello.rate : rate_.load ();
              holdSamples ();
              post ([this, hello] {started (hello);});
            }
            break;
          case NbmExtIoMsgError:
            post ([this, text = errorText (head.value, head.detail)] {if (opening_) opened (text);});
            break;
          case NbmExtIoMsgRate:
            newRate (number (head, data));
            break;
          case NbmExtIoMsgCenter:
            post ([this, seq = head.value, hz = number (head, data)] {centerAnswer (seq, hz);});
            break;
          case NbmExtIoMsgRun:
            flush ();
            post ([this, on = head.value != 0] {run (on);});
            break;
          }
      }

      void flush () override
      {
        std::lock_guard<std::mutex> lock {feedMutex_};
        deliver ();
      }

      void gone (QString const& why) override
      {
        flush ();
        post ([this, why] {
            if (opening_) return opened (why);
            if (dead_) return;         // il motivo l'ha gia' detto la DLL
            dead_ = true;
            LOG_ERROR ("ExtIO: flusso finito, " << why);
            if (onHealth) onHealth (5, -1);
            if (onWarning) onWarning (why);
          });
      }

      static QString errorText (quint32 code, quint32 detail)
      {
        switch (code)
          {
          case NbmExtIoErrProtocol:
            return QCoreApplication::translate ("nbm::SdrAudioInput", "the 32-bit bridge for ExtIO DLLs is from another NBMODES version: install NBMODES again");
          case NbmExtIoErrLoad:
            // la DLL c'e' (l'abbiamo letta): «modulo non trovato» vuol dire che ne manca una da cui dipende
            return QCoreApplication::translate ("nbm::SdrAudioInput", "ExtIO DLL not loaded: %1")
              .arg (detail == ERROR_MOD_NOT_FOUND
                    ? QCoreApplication::translate ("nbm::SdrAudioInput", "another DLL that it needs is missing (often the Visual C++ runtime)")
                    : qt_error_string (int (detail)).simplified ());
          case NbmExtIoErrInit:
            return QCoreApplication::translate ("nbm::SdrAudioInput", "InitHW: device not found");
          case NbmExtIoErrFormat:
            return QCoreApplication::translate ("nbm::SdrAudioInput", "ExtIO I/Q format %1 not supported").arg (detail);
          case NbmExtIoErrOpen:
            return QCoreApplication::translate ("nbm::SdrAudioInput", "OpenHW: opening failed");
          case NbmExtIoErrStart:
            return QCoreApplication::translate ("nbm::SdrAudioInput", "StartHW: stream not started");
          default:
            return QCoreApplication::translate ("nbm::SdrAudioInput", "the DLL is not a complete ExtIO (InitHW/OpenHW/StartHW/StopHW/CloseHW/SetCallback)");
          }
      }

      // Campionamento nuovo, anche il primo: i blocchi dopo questo messaggio sono gia' a quello, ma i canali sono fatti per il
      // vecchio. Si saltano finche' la sorgente non li ha rifatti (onOpened e onRateChanged, nel suo thread)
      void holdSamples ()
      {
        std::lock_guard<std::mutex> lock {feedMutex_};
        ++rateGate_;
      }

      void newRate (double rate)
      {
        flush ();
        if (!(rate > 0) || rate == rateSeen_) return;
        rateSeen_ = rate;
        holdSamples ();
        post ([this, rate] {
            rate_ = rate;
            LOG_INFO ("ExtIO: la DLL passa a " << rate << " S/s");
            if (onRateChanged) onRateChanged (rate);
            std::lock_guard<std::mutex> lock {feedMutex_};
            --rateGate_;
          });
      }

      // thread della sorgente: centro vero, dopo un comando o perche' l'ha cambiato la DLL
      void centerAnswer (quint32 seq, double hz)
      {
        if (seq != seq_) return;       // risposta a un comando gia' superato: vale la prossima
        answered_ = true;
        if (!(hz > 0) || std::abs (hz - center_) < 0.5) return;
        // spostato dalla DLL da sola: la stessa richiesta di prima ora ha di nuovo senso. Entro 2 s dal comando invece e'
        // la vera risposta della radio (le DLL in rete la danno in ritardo)
        if (sinceAsk_.elapsed () > 2000) askedHz_ = 0;
        center_ = hz;
        if (hz != told_) LOG_INFO ("ExtIO: centro vero " << qint64 (hz) << " Hz");
        told_ = hz;
        ++chain_;
        answering_ = true;
        if (onCenterChanged) onCenterChanged (hz);
        answering_ = false;
      }

      void run (bool on)
      {
        if (paused_ == !on) return;
        paused_ = !on;
        LOG_INFO ("ExtIO: la DLL " << (on ? "ha fatto ripartire" : "ha fermato") << " il flusso");
        if (onHealth) onHealth (on ? 0 : 5, -1);
        if (!on && onWarning)
          onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "the ExtIO DLL stopped the I/Q stream: start it again from its window, or reopen the SDR source"));
      }

      // ---- campioni ----

      void feed (NbmExtIoHeader const& head, void const * data)
      {
        quint32 const bytes = nbmExtIoPairBytes (head.format & NbmExtIoFormatMask);
        if (!bytes) return;
        size_t const n = head.size / bytes;
        std::lock_guard<std::mutex> lock {feedMutex_};
        if (!feeding_ || rateGate_) return;
        if (head.value) fillLost (head.value);
        size_t const at = buf_.size ();
        buf_.resize (at + n);
        convert (head.format, data, n, buf_.data () + at);
        if (buf_.size () >= MaxBatch) deliver ();
      }

      void deliver ()                  // con feedMutex_
      {
        if (!buf_.empty () && feeding_ && onSamples) onSamples (buf_.data (), int (buf_.size ()));
        buf_.clear ();
      }

      // campioni persi: al loro posto zeri, cosi' il tempo resta giusto (MAP65 e QMAP contano i campioni dall'inizio del
      // minuto)
      void fillLost (quint32 pairs)
      {
        lost_ += pairs;
        if (!lostLogged_ || lostLog_.elapsed () > 10000)
          {
            LOG_WARN ("ExtIO: " << lost_ - lostLogged_ << " campioni I/Q persi, PC troppo occupato");
            lostLogged_ = lost_;
            lostLog_.start ();
          }
        for (size_t left = std::min<size_t> (pairs, size_t (2 * rate_)); left;)
          {
            size_t const n = std::min<size_t> (left, MaxBatch);
            buf_.resize (buf_.size () + n);
            deliver ();
            left -= n;
          }
      }

      template<typename Read> static void toComplex (bool swapIq, size_t n, std::complex<float> * out, Read read)
      {
        if (swapIq) for (size_t i = 0; i < n; ++i) out[i] = {read (2 * i + 1), read (2 * i)};
        else for (size_t i = 0; i < n; ++i) out[i] = {read (2 * i), read (2 * i + 1)};
      }

      // campioni della DLL in complessi con piena scala 1,0
      void convert (int format, void const * data, size_t n, std::complex<float> * out)
      {
        bool const swapIq = format & NbmExtIoSwapIq;
        switch (format & NbmExtIoFormatMask)
          {
          case NbmExtIoPcm16:
            toComplex (swapIq, n, out, [s = static_cast<qint16 const *> (data)] (size_t i) {return s[i] / 32768.f;});
            break;
          case NbmExtIoPcm24:
            toComplex (swapIq, n, out, [b = static_cast<quint8 const *> (data)] (size_t i) {
                quint8 const * p = b + 3 * i;
                return (qint32 (quint32 (p[0]) << 8 | quint32 (p[1]) << 16 | quint32 (p[2]) << 24) >> 8) / 8388608.f;
              });
            break;
          case NbmExtIoPcm24in32:
            {
              // Il tipo 6 sono 24 bit dentro 32 (prima si divideva per 2^31: segnale 48 dB troppo basso). Qualche DLL sotto
              // questo tipo manda i 32 bit pieni (HDSDR ha un caso apposta per quella di Hermes): si vede dai valori
              auto const * s = static_cast<qint32 const *> (data);
              if (!full32_ && std::any_of (s, s + 2 * n, [] (qint32 v) {return v > 1 << 24 || v < -(1 << 24);}))
                {
                  full32_ = true;
                  LOG_INFO ("ExtIO: campioni a 32 bit pieni sotto il tipo 6, livello corretto");
                }
              float const scale = full32_ ? 2147483648.f : 8388608.f;
              toComplex (swapIq, n, out, [s, scale] (size_t i) {return s[i] / scale;});
            }
            break;
          case NbmExtIoPcm32:
            toComplex (swapIq, n, out, [s = static_cast<qint32 const *> (data)] (size_t i) {return s[i] / 2147483648.f;});
            break;
          case NbmExtIoFloat32:
            toComplex (swapIq, n, out, [s = static_cast<float const *> (data)] (size_t i) {return s[i];});
            break;
          case NbmExtIoPcmU8:
            toComplex (swapIq, n, out, [b = static_cast<quint8 const *> (data)] (size_t i) {return (b[i] - 127.5f) / 128.f;});
            break;
          case NbmExtIoPcmS8:
            toComplex (swapIq, n, out, [b = static_cast<qint8 const *> (data)] (size_t i) {return b[i] / 128.f;});
            break;
          }
      }

      static size_t constexpr MaxBatch = 16384;   // coppie per onSamples: il lucchetto della sorgente non si tiene a lungo
      static int constexpr MaxChain = 4;

      std::thread looking_;            // guarda il file della DLL, poi launch ()
      extio::Params params_;
      std::unique_ptr<extio::Link> link_;   // da launch () a close ()
      std::unique_ptr<QObject> ctx_;   // vive nel thread della sorgente
      QString label_ {"extio"};
      std::atomic<double> rate_ {0}, center_ {0};
      std::atomic<bool> dead_ {false}, paused_ {false};
      // solo nel thread della sorgente
      double askedHz_ {0}, told_ {0};
      bool answered_ {true}, answering_ {false};
      bool radioCenter_ {false};       // voce 806: il centro e' la frequenza della radio
      int chain_ {0};
      quint32 seq_ {0};
      QElapsedTimer sinceAsk_, sinceOpen_;
      bool opening_ {false};           // open () e' tornata, onOpened non e' ancora partita
      std::atomic<quint32> step_ {0};  // NbmExtIoStep…, per dire dove si e' piantata
      // flusso
      double rateSeen_ {0};            // solo in message ()
      std::mutex feedMutex_;           // tutto quello che segue; mai preso coi lucchetti della sorgente
      bool feeding_ {false};
      int rateGate_ {0};               // cambi di campionamento non ancora eseguiti dalla sorgente
      std::vector<std::complex<float>> buf_;
      bool full32_ {false};
      qint64 lost_ {0}, lostLogged_ {0};
      QElapsedTimer lostLog_;
    };
  }

  std::unique_ptr<extio::Link> extio::makeDirectLink () {return std::unique_ptr<extio::Link> {new DirectLink};}
  std::unique_ptr<IqBackend> makeExtIoBackend () {return std::unique_ptr<IqBackend> {new ExtIoBackend};}
}
#endif
