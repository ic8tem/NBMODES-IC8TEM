// NBMODES-IC8TEM - quanto dura ogni passaggio dell'apertura della radio (GPLv3)
// IC8TEM-Claude (22/12, voce 556, IZ1KGY: «un pò lento il collegamento al "Test CAT" (rispetto ad altri)»): dal registro
// si vedeva solo la durata totale, da 0,15 a 9 s secondo la radio, senza sapere dove passava il tempo. Qui la finestra
// apre una sessione (begin), il thread della radio dice in che passaggio e' (enter) e alla fine esce una riga sola per
// il registro. Solo misure: nessun comando alla radio e nessuna attesa in piu'.
// Le prove sono in test_nbm_cat_timing.
#ifndef NBM_CAT_TIMING_HPP
#define NBM_CAT_TIMING_HPP

#include <QElapsedTimer>
#include <QList>
#include <QMutex>
#include <QMutexLocker>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace cat
  {
    class OpenTiming
    {
    public:
      enum class Step
        {
          Prepare,      // finestra: chiusura chiesta alla radio di prima, creazione della nuova
          Queue,        // attesa del thread della radio (sta chiudendo quella di prima)
          Start,        // avvio nel thread della radio, compresa la radio del solo PTT su un'altra porta
          Port,         // porta e primo contatto (rig_open di Hamlib, anche la porta del solo PTT)
          Server,       // collegamento a OmniRig, HRD, Commander, TCI, Icom LAN
          Answer,       // attesa della prima risposta di quel programma
          Vfo,
          Resolution,
          Audio,
          FirstRead,
          Deliver       // stato pronto, in viaggio verso la finestra
        };

      // per il registro (in italiano, come le altre righe)
      static char const * name (Step s)
      {
        switch (s)
          {
          case Step::Prepare: return "preparazione";
          case Step::Queue: return "attesa del thread della radio";
          case Step::Start: return "avvio";
          case Step::Port: return "porta e primo contatto";
          case Step::Server: return "collegamento al programma o alla rete";
          case Step::Answer: return "attesa della risposta";
          case Step::Vfo: return "VFO";
          case Step::Resolution: return "passo di frequenza";
          case Step::Audio: return "audio";
          case Step::FirstRead: return "prima lettura";
          case Step::Deliver: return "consegna alla finestra";
          }
        return "?";
      }

      struct Entry {Step step; qint64 ms;};
      struct Report
      {
        bool valid {false};
        qint64 total {0};
        qint64 closing {-1};     // chiusura della radio di prima, dentro Queue (-1: nessuna)
        Step last {Step::Prepare};
        QList<Entry> steps;

        Entry longest () const
        {
          Entry best {Step::Prepare, -1};
          for (auto const& e : steps) if (e.ms > best.ms) best = e;
          return best;
        }
        QString text () const
        {
          QStringList parts;
          for (auto const& e : steps)
            {
              auto part = QStringLiteral ("%1 %2").arg (QString::fromLatin1 (name (e.step))).arg (e.ms);
              if (Step::Queue == e.step && closing >= 0)
                part += QStringLiteral (" (chiusura della radio di prima %1)").arg (closing);
              parts << part;
            }
          return parts.join (QStringLiteral (", "));
        }
      };

      // finestra: comincia un'apertura. Azzera quella di prima, anche se non era finita
      void begin ()
      {
        QMutexLocker lock {&mutex_};
        active_ = true;
        accepted_ = false;
        delivered_ = false;
        sequence_ = 0;
        closing_ = -1;
        steps_.clear ();
        clock_.start ();
        open (Step::Prepare);
      }

      // finestra: comando di avvio mandato al thread della radio con questo numero
      void queued (unsigned sequence)
      {
        QMutexLocker lock {&mutex_};
        if (!active_) return;
        sequence_ = sequence;
        open (Step::Queue);
      }

      // thread della radio: la radio di prima si e' chiusa (vale solo se una nuova sta aspettando)
      void closed (qint64 ms)
      {
        QMutexLocker lock {&mutex_};
        if (active_ && !accepted_) closing_ = ms;
      }

      // thread della radio: avvio cominciato. Un altro numero (la radio del solo PTT parte con 0, oppure una radio di
      // prima ancora in avvio) non conta
      void started (unsigned sequence)
      {
        QMutexLocker lock {&mutex_};
        if (!active_ || accepted_ || !sequence || sequence != sequence_) return;
        accepted_ = true;
        open (Step::Start);
      }

      // thread della radio: comincia questo passaggio, finisce quello prima. Fuori da un'apertura non fa nulla
      void enter (Step step)
      {
        QMutexLocker lock {&mutex_};
        if (!active_ || !accepted_ || delivered_) return;
        open (step);
        delivered_ = Step::Deliver == step;
      }

      // finestra: radio in linea o guasto. Valido una volta sola per apertura. Il TCI puo' dirsi in linea a meta'
      // apertura (un comando servito mentre aspetta il server): la misura si chiude solo dopo Deliver, un guasto sempre
      Report finish (bool online)
      {
        QMutexLocker lock {&mutex_};
        if (!active_ || (online && !delivered_)) return {};
        auto const now = clock_.elapsed ();
        close (now);
        active_ = false;
        Report r;
        r.valid = true;
        r.total = now;
        r.closing = closing_;
        r.last = current_;
        r.steps = steps_;
        return r;
      }

      // finestra, mentre si aspetta: falso se non c'e' un'apertura in corso
      bool progress (Step * step, qint64 * elapsed) const
      {
        QMutexLocker lock {&mutex_};
        if (!active_) return false;
        *step = current_;
        *elapsed = clock_.elapsed ();
        return true;
      }

    private:
      void close (qint64 now)
      {
        if (!steps_.isEmpty ()) for (auto& e : steps_) if (e.step == current_) {e.ms += now - since_; break;}
      }
      void open (Step step)
      {
        auto const now = clock_.elapsed ();
        close (now);
        current_ = step;
        since_ = now;
        for (auto const& e : steps_) if (e.step == step) return;   // passaggio ripetuto: i tempi si sommano
        steps_ << Entry {step, 0};
      }

      mutable QMutex mutex_;
      QElapsedTimer clock_;
      bool active_ {false};
      bool accepted_ {false};
      bool delivered_ {false};
      unsigned sequence_ {0};
      qint64 closing_ {-1};
      qint64 since_ {0};
      Step current_ {Step::Prepare};
      QList<Entry> steps_;
    };

    // una sola radio per processo: la finestra e il thread della radio usano la stessa
    inline OpenTiming& openTiming ()
    {
      static OpenTiming timing;
      return timing;
    }
  }
}

#endif
