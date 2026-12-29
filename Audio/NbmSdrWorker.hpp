// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 707, seguito di 565 e 634): un motore I/Q che si apre, si sintonizza e si chiude in un thread suo
// (SDRplay e IC-7610: le loro DLL rispondono anche dopo mezzo secondo). Nel thread della sorgente ci sono l'audio della radio e
// la trasmissione: fermo piu' di 200 ms, mancavano campioni al periodo che si stava ricevendo.
//
// Per la sorgente e' un motore come le ExtIO (voce 565): open () torna subito con opening () vero, e com'e' andata lo dice
// onOpened. Il motore vero (engine) resta scritto con chiamate che aspettano, e puo' chiamare onSamples, onHealth e onWarning da
// qualsiasi thread: i campioni passano da li', il resto va in coda al thread della sorgente. Si apre una volta sola.
#ifndef NBM_SDR_WORKER_HPP
#define NBM_SDR_WORKER_HPP

#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSdrClosings.hpp"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QMetaObject>
#include <QObject>
#include <QTimer>
#include <algorithm>
#include <atomic>
#include <complex>
#include <cmath>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  class WorkerBackend final : public IqBackend
  {
  public:
    // rate: il campionamento che avra', da dire prima che sia aperto. tunes: setCenterHz lo sposta; se no il centro lo dice la
    // sorgente (setRadioCenterHz: l'IC-7610 sta sul Main)
    WorkerBackend (std::unique_ptr<IqBackend> engine, double (* rate) (QVariantMap const& config), bool tunes)
      : name_ {engine->name ()}
      , keepsTrying_ {engine->keepsTrying ()}
      , tunes_ {tunes}
      , rateFor_ {rate}
      , state_ {std::make_shared<State> ()}
    {
      state_->engine = std::move (engine);
    }
    ~WorkerBackend () override {close ();}

    QString name () const override {return name_;}
    double sampleRate () const override {return rate_;}
    double centerHz () const override {return center_;}
    bool opening () const override {return opening_;}
    bool stopped () const override {return stopped_;}
    bool keepsTrying () const override {return keepsTrying_;}
    void setRadioCenterHz (double hz) override {center_ = hz;}
    int channels () const override {return channels_;}
    void setControl (QString const& id, int option) override {if (state_ && !stopped_) state_->order ([id, option] (State& s) {s.settings.emplace_back (id, option);});}
    void setTransmitting (bool on) override {if (state_) state_->engine->setTransmitting (on);}   // un atomico: va da ogni thread

    bool open (QVariantMap const& config, QString *) override
    {
      rate_ = rateFor_ (config);
      center_ = config.value ("centerHz").toDouble ();
      opening_ = true;
      ctx_.reset (new QObject);
      auto * const s = state_.get ();  // vive quanto il motore
      s->owner = this;
      s->engine->onSamples = [s] (std::complex<float> const * x, int n) {
          std::lock_guard<std::mutex> lock {s->feed};
          if (s->ready && s->owner->onSamples) s->owner->onSamples (x, n);
        };
      s->engine->onPair = [s] (std::complex<float> const * a, std::complex<float> const * b, int n) {   // voce 813
          std::lock_guard<std::mutex> lock {s->feed};
          if (s->ready && s->owner->onPair) s->owner->onPair (a, b, n);
        };
      s->engine->onControls = [s] (IqControls const& list) {
          s->tell ([list] (WorkerBackend& b) {if (b.onControls) b.onControls (list);});
        };
      s->engine->onHealth = [s] (int code, int detail) {
          s->tell ([code, detail, stopped = s->engine->stopped ()] (WorkerBackend& b) {
              b.stopped_ = stopped;
              if (b.onHealth) b.onHealth (code, detail);
            });
        };
      s->engine->onWarning = [s] (QString const& text) {
          s->tell ([text] (WorkerBackend& b) {if (b.onWarning) b.onWarning (text);});
        };
      worker_ = std::thread {[state = state_, config, earlier = SdrClosings::last ()] {state->run (config, earlier);}};
      QTimer::singleShot (config.value ("openMs", 30000).toInt (), ctx_.get (), [this] {opened (0, noAnswer ());});
      return true;
    }

    void close () override
    {
      if (!worker_.joinable ()) return;
      {
        std::lock_guard<std::mutex> lock {state_->feed};
        state_->owner = nullptr;       // da qui niente piu' campioni ne' avvisi
        state_->ready = false;
      }
      ctx_.reset ();                   // quelli ancora in coda si scartano
      opening_ = false;
      state_->order ([] (State& s) {s.close = true;});
      SdrClosings::start (name_, [state = std::move (state_), worker = std::move (worker_)] () mutable {worker.join ();});
    }

    // la sorgente chiama coi suoi lucchetti presi: qui non si aspetta niente
    bool setCenterHz (double hz) override
    {
      if (!answering_) refused_.clear ();   // una richiesta nuova si prova sempre: il rifiuto di prima poteva essere di un momento
      if (!tunes_ || !state_ || stopped_ || std::find (refused_.begin (), refused_.end (), hz) != refused_.end ()) return false;
      if (hz == center_) return true;
      center_ = hz;
      state_->order ([to = Centre {hz, ++asked_}] (State& s) {s.centre = to;});
      return true;
    }

  private:
    struct Centre
    {
      double hz;
      quint64 asked;                   // numero della richiesta
    };

    // Quello che e' del thread, e finisce con lui: la sorgente puo' averlo lasciato da un pezzo
    struct State
    {
      std::unique_ptr<IqBackend> engine;
      std::mutex mutex;                // gli ordini
      std::condition_variable wake;
      bool close {false};
      std::optional<Centre> centre;    // da chiedere: vale l'ultimo
      quint64 tuned {0};               // l'ultimo centro provato; solo nel thread del ricevitore
      std::vector<std::pair<QString, int>> settings;   // voce 813: regolazioni da fare, in fila
      std::mutex feed;                 // owner e ready. Prima dei lucchetti della sorgente, mai dopo; e mai con mutex
      WorkerBackend * owner {nullptr};
      bool ready {false};              // la sorgente ha fatto i canali

      template<typename F> void order (F f)
      {
        {
          std::lock_guard<std::mutex> lock {mutex};
          f (*this);
        }
        wake.notify_all ();
      }

      // nel thread della sorgente; dopo WorkerBackend::close () piu' niente
      template<typename F> void tell (F f)
      {
        std::lock_guard<std::mutex> lock {feed};
        if (owner) QMetaObject::invokeMethod (owner->ctx_.get (), [b = owner, f] {f (*b);}, Qt::QueuedConnection);
      }

      void run (QVariantMap const& config, quint64 earlier)
      {
        SdrClosings::wait (earlier, SdrClosings::WaitMs);
        // ancora quella di questo motore: la sua DLL e' piantata, e non la si chiama una seconda volta. Un altro invece va
        bool const stuck = SdrClosings::running ().contains (engine->name ());
        {
          std::lock_guard<std::mutex> lock {mutex};
          if (close) return;           // intanto la sorgente ha rinunciato
        }
        QElapsedTimer t;
        t.start ();
        auto error = noAnswer ();
        if (stuck || !engine->open (config, &error))
          {
            tell ([error] (WorkerBackend& b) {b.opened (0, error);});
            return;
          }
        tune ();                       // il centro chiesto mentre si apriva
        LOG_INFO ("SDR: " << engine->name () << " aperto in " << t.elapsed () << " ms");
        tell ([rate = engine->sampleRate (), n = engine->channels (), real = engine->centerHz (), seen = tuned] (WorkerBackend& b) {
            b.channels_ = n;
            // voce 813: un modulo di SoapySDR puo' aprirsi un po' piu' in la' del centro chiesto. I conti si fanno col centro vero
            if (b.tunes_ && b.asked_ == seen && real > 0 && std::abs (real - b.center_) >= 1.0) b.center_ = real;
            b.opened (rate, {});
          });
        while (next ()) tune ();
        t.start ();
        engine->close ();
        LOG_INFO ("SDR: " << engine->name () << " chiuso in " << t.elapsed () << " ms");
      }

      // aspetta un ordine; falso = si chiude
      bool next ()
      {
        std::unique_lock<std::mutex> lock {mutex};
        wake.wait (lock, [this] {return close || centre || !settings.empty ();});
        return !close;
      }

      void tune ()
      {
        std::optional<Centre> to;
        std::vector<std::pair<QString, int>> set;
        {
          std::lock_guard<std::mutex> lock {mutex};
          std::swap (to, centre);
          set.swap (settings);
        }
        for (auto const& s : set) engine->setControl (s.first, s.second);
        if (to) tuned = to->asked;
        if (to && !engine->setCenterHz (to->hz))
          tell ([to = *to, real = engine->centerHz ()] (WorkerBackend& b) {b.refused (to, real);});
      }
    };

    static QString noAnswer ()
    {
      return QCoreApplication::translate ("nbm::SdrAudioInput", "the receiver does not answer: close the other programs that use it, or restart NBMODES");
    }

    void opened (double rate, QString const& error)
    {
      if (!opening_) return;           // e' arrivato dopo openMs: gia' dato per perso
      opening_ = false;
      if (!error.isEmpty ()) stopped_ = true;   // se no resta com'e': il cavo puo' essersi staccato proprio adesso
      if (rate > 0) rate_ = rate;
      if (onOpened) onOpened (error);
      if (!error.isEmpty ()) return;
      std::lock_guard<std::mutex> lock {state_->feed};
      state_->ready = true;
    }

    // Il ricevitore non ci va: la sorgente rifa' i conti col centro vero, e intanto i centri gia' rifiutati non glieli si chiede
    // piu', se no si ricomincerebbe da capo senza fine
    void refused (Centre const& to, double real)
    {
      if (to.asked != asked_) return;  // dopo se n'e' chiesto un altro, o lo stesso: vale quella risposta
      refused_.push_back (to.hz);
      center_ = real;
      answering_ = true;
      if (onCenterChanged) onCenterChanged (real);
      answering_ = false;
    }

    QString const name_;
    bool const keepsTrying_, tunes_;
    double (* const rateFor_) (QVariantMap const&);
    std::shared_ptr<State> state_;
    std::thread worker_;
    std::unique_ptr<QObject> ctx_;     // vive nel thread della sorgente
    std::atomic<double> rate_ {0}, center_ {0};
    std::atomic<int> channels_ {1};
    // solo nel thread della sorgente
    bool opening_ {false}, stopped_ {false}, answering_ {false};
    quint64 asked_ {0};
    std::vector<double> refused_;
  };
}

#endif
