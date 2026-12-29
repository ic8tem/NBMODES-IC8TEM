// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S5): motore ExtIO (Windows). Carica una DLL ExtIO_*.dll (HDSDR/Winrad), anche
// quella dell'IC-7610 per l'uscita I/Q sulla porta USB 2 (DLL Icom, non inclusa nell'installer).
//
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): prima NBMODES a 64 bit
// rifiutava le DLL a 32 bit, cioe' quasi tutte. Ora il motore guarda l'architettura della DLL e sceglie da solo il
// collegamento: dentro NBMODES se e' la stessa, col ponte nbm-extio32.exe se la DLL e' a 32 bit e NBMODES a 64. Per
// l'operatore non cambia niente, e name () resta "extio".
//
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): anche le DLL della stessa architettura
// girano in un processo a parte (nbm-extio64.exe, o nbm-extio32.exe per NBMODES a 32 bit): una DLL che si pianta o chiama
// ExitProcess (ExtIO_sddc) chiudeva NBMODES. Dentro NBMODES solo se quel programma manca o non parte. Attenuatore, guadagno e
// AGC della DLL si vedono e si scelgono (onControls, setControl), e le sue regolazioni si conservano.
//
// Config oltre a device, centerHz e rate: extioShowGui (finestra della DLL aperta all'avvio), extioSetRate (campionamento
// piu' basso della DLL che basti per rate; di serie la DLL tiene il suo), extioOpenMs e extioCloseMs (attese massime),
// extioSettings (file dove conservare le regolazioni della DLL; vuoto = non si conservano) e controls (voce 813: mappa "att", "mgc",
// "agc" -> testo dell'opzione da rimettere appena aperta).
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
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QMetaObject>
#include <QObject>
#include <QPointer>
#include <QSaveFile>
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
        if (!p.settings.isEmpty ()) state_->keeper.reset (new extio::SettingsKeeper {p.settings, p.dll});
        NbmExtIoHost& host = state_->host;
        host.dll = &state_->dll[0];
        host.flags = (p.showGui ? NbmExtIoOpenShow : 0) | (p.setRate ? NbmExtIoOpenSetRate : 0)
          | (state_->keeper ? NbmExtIoOpenSettings : 0);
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
                if (state->keeper) state->saved = state->keeper->load ();
                if (!state->saved.isEmpty ())
                  {
                    state->host.settings = state->saved.constData ();
                    state->host.settingsSize = quint32 (state->saved.size ());
                  }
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

      void setControl (int kind, int index) override
      {
        if (state_ && kind >= 0) nbmExtIoHostPost (&state_->host, NbmExtIoCmdControl, quint32 (kind), index);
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
        std::unique_ptr<extio::SettingsKeeper> keeper;   // voce 813: usato solo dal thread dell'ospite
        QByteArray saved;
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
        if (state->keeper && state->keeper->message (*head, data)) return 1;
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
      int bits {0};                    // 0 = non si sa: la prova a caricare NBMODES
      bool native {false};             // si puo' aprire anche dentro NBMODES
      bool bridge {false};
    };

    // IC8TEM-Claude (17/12, voce 461): si guarda l'architettura della DLL. Voce 565: quelle a 32 bit passano dal ponte
    Dll look (QString const& path)
    {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly))
        return {QCoreApplication::translate ("nbm::SdrAudioInput", "ExtIO DLL not loaded: %1")
                .arg (QDir::toNativeSeparators (path) + ": " + f.errorString ())};
      quint16 const machine = peMachine (f.read (4096));
      if (!machine) return {{}, 0, true, false};
      if (machine == peMachineOfThisBuild ())
        {
          int const bits = QT_POINTER_SIZE * 8;
          if (qEnvironmentVariableIntValue ("NBM_EXTIO_DIRECT")) return {{}, bits, true, false};   // per le prove
          auto const program = extio::bridgeProgram (bits);
          bool const there = QFileInfo::exists (program);
          if (!there) LOG_WARN ("ExtIO: manca " << QDir::toNativeSeparators (program) << ", apro la DLL dentro NBMODES");
          return {{}, bits, true, there};
        }
      if (machine == PeMachineI386 && peMachineOfThisBuild () == PeMachineAmd64) return {{}, 32, false, true};
      if (machine == PeMachineAmd64)
        return {QCoreApplication::translate ("nbm::SdrAudioInput", "this ExtIO DLL is 64-bit and this NBMODES is 32-bit: it cannot be loaded (use the 64-bit NBMODES)")};
      return {QCoreApplication::translate ("nbm::SdrAudioInput", "this ExtIO DLL is for another processor (PE machine 0x%1): it cannot be loaded").arg (machine, 0, 16)};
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

      // voce 813: qui niente attese; il valore vero torna con onControls, anche se la DLL ha rifiutato
      void setControl (QString const& id, int option) override
      {
        wanted_.remove (id);           // l'operatore ha scelto: quello salvato non vale piu'
        for (auto const& c : shown_)
          if (c.id == id && option >= 0 && option < c.options.size () && link_ && !dead_)
            {
              controlAsked_ = true;
              link_->setControl (kindOf (id), option);
            }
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
        params_.settings = config.value ("extioSettings").toString ();
        wanted_ = config.value ("controls").toMap ();
        shown_.clear ();
        controlAsked_ = false;
        logLeft_ = MaxLog;
        warnLeft_ = MaxWarnings;
        lastText_.clear ();
        sinceTexts_.start ();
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
      bool centerIsRadio () const override {return radioCenter_;}   // voce 821
      bool centerRead () const override {return centerRead_;}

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
        bits_ = dll.bits;
        native_ = dll.native;
        connectLink (dll.bridge);
      }

      void connectLink (bool bridge)
      {
        // voce 833: la DLL porta la radio dove le si dice. Se il motore automatico sa dove sta, si parte da li', letta adesso;
        // finche' non lo sa, o si trasmette, si aspetta (al piu' extioOpenMs)
        if (radioCentre)
          {
            double const at = radioCentre ();
            if (!(at > 0))
              {
                QTimer::singleShot (200, ctx_.get (), [this, bridge] {if (opening_) connectLink (bridge);});
                return;
              }
            params_.centerHz = center_ = askedHz_ = at;
          }
        LOG_INFO ("ExtIO: apro " << QDir::toNativeSeparators (params_.dll)
                  << (!bridge ? " (dentro NBMODES)" : bits_ == 32 ? " (32 bit, col ponte)" : " (64 bit, col ponte)"));
        bridge_ = bridge;
        link_ = bridge ? extio::makeBridgeLink (bits_) : extio::makeDirectLink ();
        link_->start (params_, this);
        if (seq_) link_->setCenter (seq_, askedHz_);   // chiesto a un ponte che poi non e' partito
      }

      // Voce 813, dal thread del collegamento: il ponte non c'e' o non parte (un antivirus). Una DLL della stessa architettura si
      // apre lo stesso dentro NBMODES
      void noBridge (QString const& why) override
      {
        if (!native_) return gone (why);
        post ([this, why, link = links_.load ()] {
            if (!opening_ || !link_ || link != links_) return;
            LOG_WARN ("ExtIO: il ponte non va (" << why << "), apro la DLL dentro NBMODES");
            link_->mute ();
            ++links_;                  // quello che aveva gia' messo in coda non conta piu'
            SdrClosings::start (name (), [old = std::move (link_)] {old->stop (false);});
            connectLink (false);
          });
      }

      // thread della sorgente: la DLL e' partita, o no
      void opened (QString const& error)
      {
        opening_ = false;
        dead_ = !error.isEmpty ();
        sinceOpened_.start ();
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
            // voce 833: banda cambiata proprio mentre partiva: la radio l'ha riportata indietro la DLL, e il paracadute deve saperlo
            double const now = radioCentre ? radioCentre () : 0;
            if (now > 0 && std::abs (now - params_.centerHz) > 1000.0)
              {
                LOG_WARN ("ExtIO: mentre si apriva a " << qint64 (params_.centerHz) << " Hz la radio e' andata a " << qint64 (now) << " Hz");
                if (onCenterAsked) onCenterAsked (params_.centerHz);
              }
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
              post ([this, hello, read = head.value != 0] {centerRead_ = read; started (hello);});
            }
            break;
          case NbmExtIoMsgError:
            if (head.value == NbmExtIoErrProtocol && native_ && bridge_) noBridge (errorText (head.value, head.detail));
            else post ([this, text = errorText (head.value, head.detail)] {if (opening_) opened (text);});
            break;
          case NbmExtIoMsgRate:
            newRate (number (head, data));
            break;
          case NbmExtIoMsgCenter:
            post ([this, seq = head.value, read = head.detail != 0, hz = number (head, data)] {centerRead_ = read; centerAnswer (seq, hz);});
            break;
          case NbmExtIoMsgRun:
            flush ();
            post ([this, on = head.value != 0] {run (on);});
            break;
          case NbmExtIoMsgControls:
            {
              NbmExtIoControls c;
              if (head.size < sizeof c) break;
              std::memcpy (&c, data, sizeof c);
              post ([this, c] {controlsRead (c);});
            }
            break;
          case NbmExtIoMsgText:
            dllText (int (head.value), QByteArray {static_cast<char const *> (data), int (head.size)});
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
        post ([this, why, link = links_.load ()] {
            if (link != links_) return;   // quello di un ponte lasciato (noBridge)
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

      // ---- regolazioni e messaggi della DLL, voce 813 ----

      static int kindOf (QString const& id)
      {
        return id == QLatin1String ("att") ? NbmExtIoAtt : id == QLatin1String ("mgc") ? NbmExtIoMgc : NbmExtIoAgc;
      }

      // un attenuatore positivo e' un preamplificatore: il segno si scrive
      static QStringList decibels (float const * db, int n, bool sign)
      {
        QStringList texts;
        for (int i = 0; i < n; ++i)
          {
            double const v = double (db[i]);
            if (!(std::abs (v) < 1000)) texts << QString {"#%1"}.arg (i + 1);   // non e' un numero sensato
            else texts << (sign && v > 0 ? "+" : "") + QString::number (std::round (v * 10) / 10 + 0.0) + " dB";
          }
        return texts;
      }

      // thread della sorgente
      void controlsRead (NbmExtIoControls const& c)
      {
        if (!link_ || dead_ || opening_) return;
        auto const count = [&c] (int kind, int max) {return std::max (0, std::min<int> (c.count[kind], max));};
        IqControls list;
        auto const add = [&] (int kind, char const * id, QString const& label, QStringList const& options) {
            if (options.isEmpty ()) return;
            IqControl x;
            x.id = id;
            x.label = label;
            x.options = options;
            x.current = c.current[kind] < options.size () ? c.current[kind] : -1;
            list << x;
          };
        add (NbmExtIoAtt, "att", QCoreApplication::translate ("nbm::SdrAudioInput", "Attenuator"),
             decibels (c.att, count (NbmExtIoAtt, NbmExtIoMaxGains), true));
        QStringList agcs;
        for (int i = 0; i < count (NbmExtIoAgc, NbmExtIoMaxAgcs); ++i)
          {
            auto const text = QString::fromLocal8Bit (c.agc[i], int (qstrnlen (c.agc[i], NbmExtIoAgcText))).simplified ();
            agcs << (text.isEmpty () ? QString {"#%1"}.arg (i + 1) : text);
          }
        add (NbmExtIoAgc, "agc", QCoreApplication::translate ("nbm::SdrAudioInput", "AGC"), agcs);
        add (NbmExtIoMgc, "mgc", QCoreApplication::translate ("nbm::SdrAudioInput", "Gain"),
             decibels (c.mgc, count (NbmExtIoMgc, NbmExtIoMaxGains), false));
        // Quelle salvate, appena aperta. Il guadagno puo' comparire solo dopo che l'AGC e' cambiato: si aspetta un po', ma non per
        // sempre, se no piu' tardi si cambierebbe una cosa che l'operatore non ha chiesto
        if (sinceOpened_.elapsed () > 5000) wanted_.clear ();
        for (auto const& x : list)
          {
            if (!wanted_.contains (x.id)) continue;
            int const at = x.options.indexOf (wanted_.take (x.id).toString ());
            if (at >= 0 && at != x.current) link_->setControl (kindOf (x.id), at);
          }
        if (list == shown_ && !controlAsked_) return;
        controlAsked_ = false;
        shown_ = list;
        if (onControls) onControls (list);
      }

      // Dal thread del collegamento. Ci sono DLL che scrivono di continuo: un limite di righe ogni dieci minuti, e lo stesso avviso
      // non si ripete all'operatore
      void dllText (int status, QByteArray const& bytes)
      {
        if (sinceTexts_.elapsed () > 600000)
          {
            logLeft_ = MaxLog;
            warnLeft_ = MaxWarnings;
            lastText_.clear ();
            sinceTexts_.start ();
          }
        bool const warning = status <= 150;
        int& left = warning ? warnLeft_ : logLeft_;
        if (left <= 0 || (warning && bytes == lastText_)) return;
        --left;
        auto text = QString::fromUtf8 (bytes);
        if (text.toUtf8 () != bytes) text = QString::fromLocal8Bit (bytes);
        text = text.simplified ();
        if (text.isEmpty ()) return;
        if (status <= 149) LOG_ERROR ("ExtIO, errore dalla DLL: " << text);
        else if (warning) LOG_WARN ("ExtIO, avviso dalla DLL: " << text);
        else LOG_INFO ("ExtIO, dalla DLL: " << text);
        if (!left) LOG_WARN ("ExtIO: la DLL scrive troppo, per un po' non registro altri messaggi come questo");
        if (!warning) return;
        lastText_ = bytes;
        post ([this, text] {if (onWarning) onWarning ("ExtIO: " + text);});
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
      static int constexpr MaxLog = 200, MaxWarnings = 20;   // righe della DLL in dieci minuti

      std::thread looking_;            // guarda il file della DLL, poi launch ()
      extio::Params params_;
      std::unique_ptr<extio::Link> link_;   // da launch () a close ()
      std::unique_ptr<QObject> ctx_;   // vive nel thread della sorgente
      QString label_ {"extio"};
      std::atomic<double> rate_ {0}, center_ {0};
      std::atomic<bool> dead_ {false}, paused_ {false};
      // voce 813. Come e' collegata: li scrive il thread della sorgente prima di far partire il collegamento che li legge
      int bits_ {0};
      bool native_ {false}, bridge_ {false};
      std::atomic<int> links_ {0};     // collegamenti lasciati per strada (noBridge)
      // messaggi della DLL: solo in message (), poi open () a collegamento chiuso
      int logLeft_ {MaxLog}, warnLeft_ {MaxWarnings};
      QByteArray lastText_;
      QElapsedTimer sinceTexts_;
      // solo nel thread della sorgente
      IqControls shown_;               // l'ultimo elenco dato a onControls
      QVariantMap wanted_;             // regolazioni salvate, ancora da rimettere
      bool controlAsked_ {false};      // la prossima lettura va detta comunque
      QElapsedTimer sinceOpened_;
      double askedHz_ {0}, told_ {0};
      bool answered_ {true}, answering_ {false};
      bool centerRead_ {false};        // voce 821: detto dalla DLL (GetHWLO)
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

  // ---- regolazioni conservate, voce 813 ----

  namespace
  {
    // {"nbmodesExtIo": 1, "dlls": {"extio_x.dll": ["...", {"base64": "..."}]}}: i byte che non sono UTF-8 vanno in base64
    QJsonObject readSettingsFile (QString const& path)
    {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly)) return {};
      return QJsonDocument::fromJson (f.read (16 << 20)).object ().value ("dlls").toObject ();
    }
  }

  extio::SettingsKeeper::SettingsKeeper (QString const& file, QString const& dll)
    : file_ {file}, dll_ {QFileInfo {dll}.fileName ().toLower ()}
  {
  }

  extio::SettingsKeeper::~SettingsKeeper ()
  {
    if (writer_.joinable ()) writer_.join ();
  }

  QByteArray extio::SettingsKeeper::load ()
  {
    last_.clear ();
    QByteArray all;
    for (auto const& v : readSettingsFile (file_).value (dll_).toArray ())
      {
        auto value = v.isString () ? v.toString ().toUtf8 ()
          : QByteArray::fromBase64 (v.toObject ().value ("base64").toString ().toLatin1 ());
        // un file toccato a mano: uno zero in mezzo sposterebbe tutti quelli dopo
        if (value.contains ('\0') || value.size () > NBM_EXTIO_MAX_SETTING || last_.size () >= NBM_EXTIO_MAX_SETTINGS)
          {
            LOG_WARN ("ExtIO: regolazioni conservate non valide, non le uso: " << file_);
            last_.clear ();
            return {};
          }
        last_ << value;
        all += value;
        all += '\0';
      }
    if (!last_.isEmpty ()) LOG_INFO ("ExtIO: rimetto " << last_.size () << " regolazioni della DLL");
    return all;
  }

  bool extio::SettingsKeeper::message (NbmExtIoHeader const& head, void const * data)
  {
    if (head.type == NbmExtIoMsgSetting)
      {
        if (!head.value) coming_.clear ();
        if (int (head.value) == coming_.size () && head.value < NBM_EXTIO_MAX_SETTINGS && head.size <= NBM_EXTIO_MAX_SETTING)
          coming_ << QByteArray {static_cast<char const *> (data), int (head.size)};
        return true;
      }
    if (head.type != NbmExtIoMsgSettings) return false;
    auto const values = coming_;
    coming_.clear ();
    if (values.isEmpty () || quint32 (values.size ()) != head.value || (values == last_ && !failed_)) return true;
    last_ = values;
    std::lock_guard<std::mutex> lock {mutex_};
    pending_ = values;
    if (writing_) return true;         // lo prende il thread che sta gia' scrivendo
    if (writer_.joinable ()) writer_.join ();   // ha finito: writing_ e' l'ultima cosa che tocca
    writing_ = true;
    writer_ = std::thread {[this] {write ();}};
    return true;
  }

  void extio::SettingsKeeper::write ()
  {
    for (;;)
      {
        QList<QByteArray> values;
        {
          std::lock_guard<std::mutex> lock {mutex_};
          if (pending_.isEmpty ())
            {
              writing_ = false;
              return;
            }
          values.swap (pending_);
        }
        QJsonArray list;
        for (auto const& v : values)
          {
            auto const text = QString::fromUtf8 (v);
            if (text.toUtf8 () == v) list << text;
            else list << QJsonObject {{"base64", QString::fromLatin1 (v.toBase64 ())}};
          }
        // le altre DLL restano. Un file che c'e' ma non si legge (lo tiene un altro programma) non si sostituisce
        failed_ = QFile::exists (file_) && !QFile {file_}.open (QIODevice::ReadOnly);
        if (failed_)
          {
            LOG_WARN ("ExtIO: " << file_ << " non si legge, regolazioni della DLL non conservate");
            continue;
          }
        auto dlls = readSettingsFile (file_);
        dlls[dll_] = list;
        QDir {}.mkpath (QFileInfo {file_}.absolutePath ());
        QSaveFile f {file_};           // il file buono si sostituisce solo quando quello nuovo e' intero
        if (!f.open (QIODevice::WriteOnly)
            || f.write (QJsonDocument {QJsonObject {{"nbmodesExtIo", 1}, {"dlls", dlls}}}.toJson ()) < 0 || !f.commit ())
          {
            failed_ = true;
            LOG_WARN ("ExtIO: regolazioni della DLL non conservate in " << file_ << ": " << f.errorString ());
          }
      }
  }

  std::unique_ptr<extio::Link> extio::makeDirectLink () {return std::unique_ptr<extio::Link> {new DirectLink};}
  std::unique_ptr<IqBackend> makeExtIoBackend () {return std::unique_ptr<IqBackend> {new ExtIoBackend};}
}
#endif
