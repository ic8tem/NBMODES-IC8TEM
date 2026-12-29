// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 833, IK0XBX: «crea un ibrido di funzionamento»): motore «IC-7610 (automatico)». Prova una strada per
// volta (Audio/NbmIc7610Auto.hpp) coi motori che ci sono gia', ExtIO e IC-7610 diretto, e si tiene la prima che si apre.
//
// Mai due insieme: la [USB 2] serve un programma per volta, e la strada dopo aspetta che quella di prima si sia chiusa davvero.
// Una DLL ExtIO che si apre ma non manda campioni conta come non aperta, se c'e' ancora la diretta da provare.
// Mai all'infinito: ognuna si prova una volta, poi ci si ferma e lo si dice. A radio spenta non si apre niente: si guarda ogni 5 s
// se Windows la vede.
//
// La radio non si sposta: la DLL ExtIO si apre dove la radio sta in quel momento (radioCentre) e il centro non glielo si chiede mai
// (voci 806 e 810). Se la frequenza non l'ha detta la radio la ExtIO non si apre; in trasmissione nessuna. La diretta il centro non lo cambia.
// Con tutte e due il centro lo dice la radio (setRadioCenterHz): name () e' sempre "ic7610", cosi' transverter e Doppler danno gli
// stessi conti.
//
// Tutto nel thread della sorgente; solo i dischi e le attese stanno in un thread a parte (think).
#include "Audio/NbmSdrInput.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QMetaObject>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <atomic>
#include <memory>
#include <thread>
#include <utility>
#include "Audio/NbmIc7610Auto.hpp"
#include "Audio/NbmIqSources.hpp"
#include "Audio/NbmSdrClosings.hpp"
#if defined (Q_OS_WIN)
#include "Audio/NbmSdrExtIo.hpp"
#endif
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "widgets/NbmCloseOrder.hpp"

namespace nbm
{
  std::unique_ptr<IqBackend> makeIcomD3xxBackend ();
#if defined (Q_OS_WIN)
  std::unique_ptr<IqBackend> makeExtIoBackend ();
  d3xx::UsbDriver icomUsbDriver (QString * services);

  namespace
  {
    class Ic7610AutoBackend final : public IqBackend
    {
    public:
      ~Ic7610AutoBackend () override {close ();}

      QString name () const override {return QStringLiteral ("ic7610");}
      QString label () const override
      {
        return !engine_ || opening_ ? QStringLiteral ("IC-7610")
          : route_ == ic7610::Route::ExtIo ? QStringLiteral ("IC-7610 (ExtIO)") : QStringLiteral ("IC-7610 (FTD3XX)");
      }
      double sampleRate () const override {return engine_ && !opening_ ? engine_->sampleRate () : Rate;}
      double centerHz () const override {return center_;}
      bool setCenterHz (double) override {return false;}
      void setRadioCenterHz (double hz) override
      {
        center_ = hz;
        if (engine_) engine_->setRadioCenterHz (hz);
      }
      void setTransmitting (bool on) override
      {
        tx_ = on;
        if (engine_) engine_->setTransmitting (on);
      }
      void showWindow (bool on) override
      {
        config_["extioShowGui"] = on;
        if (engine_) engine_->showWindow (on);
      }
      void setControl (QString const& id, int option) override {if (engine_) engine_->setControl (id, option);}
      bool opening () const override {return opening_;}
      bool stopped () const override {return dead_ || (!opening_ && engine_ && engine_->stopped ());}
      bool keepsTrying () const override {return opening_ || (engine_ && engine_->keepsTrying ());}

      bool open (QVariantMap const& config, QString *) override
      {
        close ();
        config_ = config;
        center_ = config.value ("centerHz").toDouble ();
        opening_ = true;
        dead_ = false;
        waited_ = false;
        live_ = false;
        noDriver_ = 0;
        ctx_.reset (new QObject);
        look ();
        return true;
      }

      void close () override
      {
        ctx_.reset ();                 // quello che e' in coda si scarta
        opening_ = false;
        if (engine_) engine_->close ();
        engine_.reset ();
        if (thinking_.joinable ())
          SdrClosings::start (ic7610::autoKey (), [t = std::move (thinking_)] () mutable {t.join ();});
      }

    private:
      static double constexpr Rate = 1920000.0;
      static int constexpr PollMs = 5000, CentreMs = 500;
      static int constexpr SamplesMs = 8000;
      // una DLL che non risponde ci mette fino a 10 s a farsi chiudere (NbmSdrExtIo.cpp)
      static int constexpr ClosingMs = 20000;

      // f in un thread a parte, poi then (risultato) in questo, se intanto non ci si e' chiusi
      template<typename F, typename Then> void think (F f, Then then)
      {
        if (thinking_.joinable ()) thinking_.join ();   // ha gia' dato la sua risposta
        auto * const here = new QObject;
        thinking_ = std::thread {[here, alive = QPointer<QObject> {ctx_.get ()}, f = std::move (f), then = std::move (then)] {
            auto const result = f ();
            QMetaObject::invokeMethod (here, [here, alive, then, result] {
                here->deleteLater ();
                if (alive) then (result);
              }, Qt::QueuedConnection);
          }};
      }

      struct Look
      {
        d3xx::UsbDriver driver {d3xx::UsbDriver::Unknown};
        QString line;                  // per il registro
        bool free {true};
        bool only64 {false};           // la DLL ExtIO c'e' ma e' a 64 bit, e NBMODES no
        QList<ic7610::Step> steps;
      };

      void look ()
      {
        think ([last = SdrClosings::last (), device = config_.value ("device").toString (), appDir = QCoreApplication::applicationDirPath ()] {
            Look l;
            if (!(l.free = allClosed (last))) return l;
            QString services;
            l.driver = icomUsbDriver (&services);
            l.line = d3xx::usbDriverLine (l.driver, services);
            if (l.driver == d3xx::UsbDriver::NotSeen) return l;
            QStringList roots;
            for (auto const * v : {"ProgramFiles(x86)", "ProgramW6432", "ProgramFiles"})
              {
                auto const r = qEnvironmentVariable (v);
                if (!r.isEmpty () && !roots.contains (r, Qt::CaseInsensitive)) roots << r;
              }
            auto const user = ic7610::userFiles (device), known = ic7610::knownExtIo (appDir, roots);
            l.steps = ic7610::plan (user, known, d3xx::processMachine (), l.driver, true);
            l.only64 = ic7610::only64 (user + known, d3xx::processMachine ());
            return l;
          }, [this] (Look const& l) {looked (l);});
      }

      // Una DLL aperta dentro NBMODES che non risponde si lascia li' (NbmSdrExtIo.cpp): la chiusura finisce, ma la radio e' ancora sua
      static bool allClosed (quint64 last) {return SdrClosings::wait (last, ClosingMs) && closing::abandonedThreads () <= 0;}

      void looked (Look const& l)
      {
        if (l.line != line_ && !l.line.isEmpty ()) LOG_INFO (l.line.toStdString ());   // non ogni 5 s
        line_ = l.line;
        driver_ = l.driver;
        bool const absent = driver_ == d3xx::UsbDriver::NotSeen;
        // appena accesa, Windows puo' essere ancora all'opera col suo driver
        bool const early = waited_ && driver_ == d3xx::UsbDriver::NoDriver && ++noDriver_ < 3;
        if (absent || early)
          {
            if (absent && !waited_ && onWarning) onWarning (d3xx::noDeviceMessage (driver_));
            if (!waited_ && onHealth) onHealth (1, -1);   // riga SDR: non collegata, non «in avvio»
            waited_ = true;
            QTimer::singleShot (PollMs, ctx_.get (), [this] {look ();});
            return;
          }
        if (waited_ && onHealth) onHealth (0, -1);
        steps_ = l.steps;
        extioError_.clear ();
        directError_.clear ();
        warning_.clear ();
        extioFirst_ = l.only64;
        if (l.only64)
          extioError_ = QCoreApplication::translate ("nbm::SdrAudioInput", "this ExtIO DLL is 64-bit and this NBMODES is 32-bit: it cannot be loaded (use the 64-bit NBMODES)");
        if (!l.free) stuck ();
        next ();
      }

      // quella di prima non si chiude: aprirne un'altra vorrebbe dire due insieme
      void stuck ()
      {
        LOG_ERROR ("IC-7610 automatico: " << SdrClosings::running ().join (QStringLiteral (", ")).toStdString () << " non si chiude, mi fermo");
        steps_.clear ();
        extioError_ = QCoreApplication::translate ("nbm::SdrAudioInput", "the ExtIO DLL is still busy: close the other source that uses it, or restart NBMODES");
        extioFirst_ = true;
      }

      void next (int tries = 0)
      {
        if (steps_.isEmpty ())
          {
            auto const why = ic7610::failure (driver_, extioError_, directError_, extioFirst_);
            opening_ = false;
            dead_ = true;
            if (onOpened) onOpened (why);
            return;
          }
        if (tx_)                       // voce 634: in trasmissione non si apre niente
          {
            QTimer::singleShot (CentreMs, ctx_.get (), [this, tries] {next (tries);});
            return;
          }
        auto const step = steps_.first ();
        auto config = config_;
        config["rate"] = Rate;
        config["device"] = step.file;
        if (step.route == ic7610::Route::ExtIo)
          {
            // Aprendosi, la DLL porta li' il Main: se non si sa dove sta la radio non la si apre
            double const at = radioCentre ? radioCentre () : 0;
            // mezzo minuto perche' il CAT risponda; icomCatMs solo per le prove
            if (!(at > 0) && tries * CentreMs < config_.value ("icomCatMs", 30000).toInt ())
              {
                QTimer::singleShot (CentreMs, ctx_.get (), [this, tries] {next (tries + 1);});
                return;
              }
            if (!(at > 0))
              {
                steps_.removeFirst ();
                LOG_WARN ("IC-7610 automatico: non si sa su che frequenza sta la radio, salto la DLL ExtIO per non spostarla");
                extioError_ = QCoreApplication::translate ("nbm::SdrAudioInput", "the radio does not answer (CAT), and without its frequency the ExtIO DLL would move it: check the connection of the radio, then open the SDR source again.");
                extioFirst_ = true;
                return next ();
              }
            config["centerHz"] = at;
            config["extioHoldCenter"] = true;
            config["extioSetRate"] = false;
            config["extioSettings"] = iqsources::extioSettingsFile (step.file);
          }
        steps_.removeFirst ();
        route_ = step.route;
        file_ = step.file;
        bool const extio = route_ == ic7610::Route::ExtIo;
        LOG_INFO ("IC-7610 automatico: provo " << (extio ? "la DLL ExtIO " + QDir::toNativeSeparators (step.file).toStdString ()
                                                         : std::string {"la FTD3XX.dll"}));
        engine_ = extio ? makeExtIoBackend () : makeIcomD3xxBackend ();
        if (extio) engine_->holdCenter ();
        engine_->onSamples = [this] (std::complex<float> const * x, int n) {
            seen_ = true;
            if (live_ && onSamples) onSamples (x, n);
          };
        seen_ = false;
        // Tra qui e StartHW passano il file, il ponte e il firmware, e intanto l'operatore puo' cambiare banda o trasmettere: la
        // frequenza la rilegge il motore subito prima di partire, e finche' si trasmette aspetta
        if (extio) engine_->radioCentre = [this] {return tx_ || !radioCentre ? 0.0 : radioCentre ();};
        engine_->onRateChanged = [this] (double fs) {if (!opening_ && onRateChanged) onRateChanged (fs);};
        engine_->onHealth = [this] (int code, int detail) {if (!opening_ && onHealth) onHealth (code, detail);};
        engine_->onControls = [this] (IqControls const& list) {if (onControls) onControls (list);};
        engine_->onCenterAsked = [this] (double hz) {if (onCenterAsked) onCenterAsked (hz);};
        // mentre si prova, quello che dice una strada puo' non contare piu': vale solo se e' lei che si apre
        engine_->onWarning = [this] (QString const& text) {
            if (opening_) warning_ = text;
            else if (onWarning) onWarning (text);
          };
        engine_->onOpened = [this] (QString const& error) {
            if (error.isEmpty ())
              {
                sinceOpen_.start ();
                check ();
              }
            else QMetaObject::invokeMethod (ctx_.get (), [this, error] {failed (error);}, Qt::QueuedConnection);   // e' una sua chiamata
          };
        engine_->setTransmitting (tx_);
        QString error;
        if (!engine_->open (config, &error))
          QMetaObject::invokeMethod (ctx_.get (), [this, error] {failed (error);}, Qt::QueuedConnection);
      }

      // la DLL ExtIO dice di essersi aperta: se non arriva niente si passa alla strada dopo
      void check ()
      {
        if (route_ == ic7610::Route::Direct || steps_.isEmpty () || seen_) return opened ();
        if (tx_) sinceOpen_.start ();  // in trasmissione l'I/Q puo' fermarsi
        if (engine_->stopped () || sinceOpen_.elapsed () > SamplesMs)
          return failed (QCoreApplication::translate ("MainWindow", "no I/Q samples are arriving"));
        QTimer::singleShot (100, ctx_.get (), [this] {check ();});
      }

      void opened ()
      {
        opening_ = false;
        steps_.clear ();
        engine_->setRadioCenterHz (center_);
        LOG_INFO ("IC-7610 automatico: in uso " << label ().toStdString ());
        if (onOpened) onOpened ({});
        live_ = true;                  // adesso i canali ci sono
        if (!warning_.isEmpty () && onWarning) onWarning (warning_);
      }

      void failed (QString const& error)
      {
        bool const extio = route_ == ic7610::Route::ExtIo;
        LOG_WARN ("IC-7610 automatico: " << (extio ? "ExtIO" : "FTD3XX") << " non si apre: " << error.toStdString ());
        auto& kept = extio ? extioError_ : directError_;
        if (kept.isEmpty ()) kept = error;
        // manca il ponte per una DLL a 32 bit: il suo messaggio dice gia' che cosa fare
        if (extio && d3xx::processMachine () == d3xx::PeMachine::X64 && d3xx::peMachineOfFile (file_) == d3xx::PeMachine::X86
            && !QFileInfo::exists (extio::bridgeProgram (32))) extioFirst_ = true;
        live_ = false;
        engine_->close ();
        engine_.reset ();
        warning_.clear ();
        if (onControls) onControls ({});   // le regolazioni erano di quella DLL
        // Se quella di prima non ha lasciato la radio la prossima non si apre
        think ([last = SdrClosings::last ()] {return allClosed (last);}, [this] (bool free) {
            if (!free) stuck ();
            next ();
          });
      }

      QVariantMap config_;
      std::unique_ptr<IqBackend> engine_;
      std::unique_ptr<QObject> ctx_;
      std::thread thinking_;
      QList<ic7610::Step> steps_;      // ancora da provare
      ic7610::Route route_ {ic7610::Route::Direct};
      d3xx::UsbDriver driver_ {d3xx::UsbDriver::Unknown};
      QString line_, file_, extioError_, directError_, warning_;
      QElapsedTimer sinceOpen_;
      std::atomic<bool> seen_ {false}, live_ {false};   // dal thread dei campioni
      double center_ {0};
      int noDriver_ {0};
      bool opening_ {false}, dead_ {false}, waited_ {false}, extioFirst_ {false}, tx_ {false};
    };
  }

  std::unique_ptr<IqBackend> makeIc7610AutoBackend () {return std::unique_ptr<IqBackend> {new Ic7610AutoBackend};}
#else
  // Linux e macOS: la strada e' una sola
  std::unique_ptr<IqBackend> makeIc7610AutoBackend () {return makeIcomD3xxBackend ();}
#endif
}
