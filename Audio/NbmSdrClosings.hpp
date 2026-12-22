// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 707, seguito di 565 e 634): un ricevitore SDR si chiude in un thread a parte. Quello della sorgente
// e' anche il thread dell'audio della radio e della trasmissione: aspettando li' una DLL si fermava tutto.
//
// Qui si tengono le chiusure in corso. Chi apre un ricevitore aspetta, nel suo thread, quelle cominciate prima: puo' essere lo
// stesso apparecchio, anche con un altro motore (SDRplay e la sua DLL ExtIO). La fine di NBMODES le aspetta tutte. Fa eccezione
// una DLL ExtIO lasciata mentre si apriva: chissa' quando torna. Si chiude da sola, e l'aspetta solo chi riapre una ExtIO.
#ifndef NBM_SDR_CLOSINGS_HPP
#define NBM_SDR_CLOSINGS_HPP

#include <QString>
#include <QStringList>
#include <QtGlobal>
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace nbm
{
  class SdrClosings
  {
  public:
    static int constexpr WaitMs = 10000;   // chi apre non aspetta di piu': se non e' finita c'e' una DLL piantata

    // close () gira in un thread suo; da qui in poi conta come chiusura in corso, col nome del motore. Non aspetta niente
    template<typename F> static void start (QString const& name, F close)
    {
      auto& s = shared ();
      std::lock_guard<std::mutex> lock {s.mutex};
      quint64 const id = ++s.last;
      s.running.emplace (id, Closing {name, std::thread {[id, close = std::move (close)] () mutable {
          {
            auto work = std::move (close);
            work ();
          }                            // anche quello che teneva se n'e' andato: solo adesso e' finita
          auto& s = shared ();
          std::lock_guard<std::mutex> lock {s.mutex};
          auto const self = s.running.find (id);
          s.ended.push_back (std::move (self->second.thread));
          s.running.erase (self);
          s.changed.notify_all ();
        }}});
    }

    // l'ultima cominciata, da dare a wait ()
    static quint64 last ()
    {
      std::lock_guard<std::mutex> lock {shared ().mutex};
      return shared ().last;
    }

    // Aspetta le chiusure cominciate fino a last; falso = dopo ms ce n'e' ancora una in corso
    static bool wait (quint64 last, int ms)
    {
      auto& s = shared ();
      std::vector<std::thread> ended;
      bool all = false;
      {
        std::unique_lock<std::mutex> lock {s.mutex};
        all = s.changed.wait_for (lock, std::chrono::milliseconds (ms),
                                  [&] {return s.running.empty () || s.running.begin ()->first > last;});
        ended.swap (s.ended);
      }
      for (auto& t : ended) t.join ();   // ha gia' finito: rende il suo handle, che un thread staccato con MinGW perde
      return all;
    }

    // i motori che si stanno ancora chiudendo
    static QStringList running ()
    {
      auto& s = shared ();
      std::lock_guard<std::mutex> lock {s.mutex};
      QStringList names;
      for (auto const& r : s.running) names << r.second.name;
      return names;
    }

  private:
    struct Closing
    {
      QString name;
      std::thread thread;
    };
    struct Shared
    {
      std::mutex mutex;
      std::condition_variable changed;
      std::map<quint64, Closing> running;
      std::vector<std::thread> ended;
      quint64 last {0};
    };
    static Shared& shared () {static auto * s = new Shared; return *s;}   // mai distrutto: una DLL piantata puo' finire dopo
  };
}

#endif
