// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 174): vedi NbmAircraftAsync.hpp
#include "NbmAircraftAsync.hpp"
#include "widgets/NbmSafeResult.hpp"   // IC8TEM-Claude (20/12, voce 551)
#include "lib/nbm_qt_thread_stack.hpp"   // IC8TEM-Claude (20/12, voce 551)

#include <QFutureWatcher>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QThread>
#include <QThreadPool>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>
#include <atomic>

namespace nbm
{
  namespace aircraft
  {
    namespace
    {
      struct Batch
      {
        QHash<QString, QList<AsWindow>> byGrid;
        int ms {0};
      };
      std::atomic<int> gActive {0};
      std::atomic<int> gMaxActive {0};
      std::atomic<int> gBatches {0};
      std::atomic<int> gCancelled {0};

      // IC8TEM-Claude (11/12, voce 174, revisione): pool proprio a un solo thread, non quello globale di Qt. Nel
      // globale girano anche la decodifica veloce, il clic MSK144 e il salvataggio dei WAV: su un PC a 2 core il
      // pool ha 2 thread e un lotto lungo ne avrebbe tenuto uno, proprio in VHF con la KST aperta. Il thread scade
      // da solo dopo 10 s senza lavoro (nessun thread sempre vivo); un thread solo = mai due lotti insieme.
      QThreadPool * pool ()
      {
        // distrutto all'uscita come quello globale: aspetta il thread, che col segnale di stop finisce al locatore dopo
        static QThreadPool p;
        static bool const once = [] {
            p.setMaxThreadCount (1);
            nbm::applySafeStack (&p);   // IC8TEM-Claude (20/12, voce 551): pila sicura sul Mac (lib/nbm_qt_thread_stack.hpp), su Windows invariata
            p.setExpiryTimeout (10000);
            return true;
          } ();
        (void) once;
        return &p;
      }
    }

    struct GridWindowsJob::Impl
    {
      Ready ready;
      GridWindowsCache cache;
      QObject context;   // padrone del watcher e del timer: muore col lavoro, quindi niente chiamate dopo

      // richiesta in attesa, sempre del giro piu' recente
      QStringList pending;
      QSet<QString> pendingSet;
      GeoPoint me;
      quint64 generation {0};
      double corridorKm {0.0};
      QList<Aircraft> planes;
      QDateTime now;
      bool startQueued {false};

      // lotto in corso (uno solo)
      bool running {false};
      QSet<QString> inFlight;
      GeoPoint flMe;
      quint64 flGeneration {0};
      double flCorridorKm {0.0};
      std::shared_ptr<std::atomic_bool> flCancel;
    };

    GridWindowsJob::GridWindowsJob (Ready ready)
      : d_ {new Impl}
    {
      d_->ready = std::move (ready);
    }

    GridWindowsJob::~GridWindowsJob ()
    {
      // chiusura del programma col calcolo in corso: il thread ha solo copie e il segnale di stop (condiviso);
      // si ferma al prossimo locatore e il risultato va perso col watcher (figlio di context)
      if (d_->flCancel) d_->flCancel->store (true);
    }

    bool GridWindowsJob::running () const {return d_->running;}
    int GridWindowsJob::pending () const {return d_->pending.size ();}
    GridWindowsCache const& GridWindowsJob::cache () const {return d_->cache;}

    bool GridWindowsJob::windows (GeoPoint const& me, QString const& grid, QList<Aircraft> const& planes,
                                  quint64 generation, QDateTime const& now, double corridorKm, QList<AsWindow> * out)
    {
      if (d_->cache.lookup (me, grid, generation, corridorKm, out)) return true;
      auto const k = GridWindowsCache::key (grid);
      if (!GeoPoint::fromLocator (k).valid) {if (out) out->clear (); return true;}   // niente da calcolare
      // giro nuovo (aerei, mio locatore o corridoio cambiati): le richieste vecchie non servono piu'
      if (d_->generation != generation || d_->corridorKm != corridorKm || d_->me.valid != me.valid
          || d_->me.lat != me.lat || d_->me.lon != me.lon)
        {
          d_->pending.clear ();
          d_->pendingSet.clear ();
        }
      d_->me = me;
      d_->generation = generation;
      d_->corridorKm = corridorKm;
      d_->planes = planes;   // condivisione implicita: nessuna copia vera
      d_->now = now;
      bool const sameAsFlight = d_->running && d_->flGeneration == generation && d_->flCorridorKm == corridorKm
        && d_->flMe.valid == me.valid && d_->flMe.lat == me.lat && d_->flMe.lon == me.lon;
      if (sameAsFlight && d_->inFlight.contains (k)) return false;   // gia' nel lotto in corso
      if (!d_->pendingSet.contains (k))
        {
          d_->pendingSet.insert (k);
          d_->pending << k;
        }
      if (!d_->startQueued && !d_->running)
        {
          d_->startQueued = true;
          QTimer::singleShot (0, &d_->context, [this] {d_->startQueued = false; start ();});
        }
      return false;
    }

    void GridWindowsJob::cancel ()
    {
      d_->pending.clear ();
      d_->pendingSet.clear ();
      d_->inFlight.clear ();   // il lotto fermato non dara' risultati: chi chiede di nuovo va nel lotto dopo
      if (d_->flCancel) d_->flCancel->store (true);
      // running resta vero finche' il thread non e' davvero finito: cosi' non partono mai due lotti insieme
    }

    void GridWindowsJob::start ()
    {
      if (d_->running || d_->pending.isEmpty ()) return;
      d_->running = true;
      auto const grids = d_->pending;
      d_->inFlight = d_->pendingSet;
      d_->pending.clear ();
      d_->pendingSet.clear ();
      d_->flMe = d_->me;
      d_->flGeneration = d_->generation;
      d_->flCorridorKm = d_->corridorKm;
      auto cancel = std::make_shared<std::atomic_bool> (false);
      d_->flCancel = cancel;
      auto const me = d_->me;
      auto const planes = d_->planes;
      auto const now = d_->now;
      double const corridor = d_->corridorKm;
      gBatches.fetch_add (1);
      auto * watcher = new QFutureWatcher<Batch> {&d_->context};
      QObject::connect (watcher, &QFutureWatcherBase::finished, &d_->context, [this, watcher] {
          watcher->deleteLater ();
          auto const result = nbm::safeResult (*watcher, Batch {}, "Calcolo degli aerei");   // voce 551
          bool const cancelled = d_->flCancel && d_->flCancel->load ();
          d_->running = false;
          d_->inFlight.clear ();
          d_->flCancel.reset ();
          QStringList done;
          if (!cancelled && d_->cache.insert (d_->flMe, d_->flGeneration, d_->flCorridorKm, result.byGrid))
            done = result.byGrid.keys ();
          // richieste arrivate nel frattempo (anche di un giro nuovo): un lotto dopo l'altro, mai insieme
          if (!d_->pending.isEmpty ()) start ();
          if (!done.isEmpty () && d_->ready) d_->ready (done, result.ms);   // per ultimo: ready puo' chiedere altri locatori
        });
      watcher->setFuture (QtConcurrent::run (pool (), [me, grids, planes, now, corridor, cancel] {
          int const active = gActive.fetch_add (1) + 1;
          int seen = gMaxActive.load ();
          while (active > seen && !gMaxActive.compare_exchange_weak (seen, active)) {}
          // priorita' bassa: sui PC a 2 core decodifica e audio vengono prima (il thread e' solo di questo pool)
          QThread::currentThread ()->setPriority (QThread::LowPriority);
          QElapsedTimer clock;
          clock.start ();
          Batch out;
          out.byGrid = gridWindowsBatch (me, grids, planes, now, corridor, cancel.get ());
          out.ms = int (clock.elapsed ());
          if (cancel->load ()) gCancelled.fetch_add (1);
          gActive.fetch_sub (1);
          return out;
        }));
    }

    int GridWindowsJob::batches () {return gBatches.load ();}
    int GridWindowsJob::cancelledBatches () {return gCancelled.load ();}
    int GridWindowsJob::maxParallel () {return gMaxActive.load ();}
    bool GridWindowsJob::waitForDone (int ms) {return pool ()->waitForDone (ms);}
    void GridWindowsJob::resetCounters () {gBatches = 0; gCancelled = 0; gMaxActive = 0;}

    // ---------------------------------------------------------------- finestre verso il DX (24/12)
    namespace
    {
      QThreadPool * pathPool ()
      {
        static QThreadPool p;
        static bool const once = [] {
            p.setMaxThreadCount (1);
            nbm::applySafeStack (&p);
            p.setExpiryTimeout (10000);
            return true;
          } ();
        (void) once;
        return &p;
      }
    }

    struct PathWindowsJob::Impl
    {
      QObject context;                         // padrone dei watcher: muore col lavoro, quindi niente chiamate dopo
      std::shared_ptr<std::atomic_bool> cancel;   // vuoto = nessun lavoro in corso
    };

    PathWindowsJob::PathWindowsJob () : d_ {new Impl} {}
    PathWindowsJob::~PathWindowsJob () {cancel ();}
    bool PathWindowsJob::running () const {return bool (d_->cancel);}
    bool PathWindowsJob::waitForDone (int ms) {return pathPool ()->waitForDone (ms);}

    void PathWindowsJob::cancel ()
    {
      if (d_->cancel) d_->cancel->store (true);
      d_->cancel.reset ();
    }

    void PathWindowsJob::start (Work work, Done done)
    {
      cancel ();
      auto const token = std::make_shared<std::atomic_bool> (false);
      d_->cancel = token;
      auto * watcher = new QFutureWatcher<Result> {&d_->context};
      QObject::connect (watcher, &QFutureWatcherBase::finished, &d_->context, [this, watcher, token, done] {
          watcher->deleteLater ();
          if (token->load ()) return;          // annullato, o sostituito da un lavoro piu' nuovo
          d_->cancel.reset ();
          Result failed;
          failed.note = "calcolo non riuscito";
          done (nbm::safeResult (*watcher, failed, "Finestre degli aerei verso il DX"));
        });
      watcher->setFuture (QtConcurrent::run (pathPool (), [work, token] {
          if (token->load ()) return Result {};
          QThread::currentThread ()->setPriority (QThread::LowPriority);
          QElapsedTimer clock;
          clock.start ();
          auto out = work (*token);
          out.ms = int (clock.elapsed ());
          return out;
        }));
    }
  }
}
