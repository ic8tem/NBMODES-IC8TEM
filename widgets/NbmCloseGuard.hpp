// NBMODES-IC8TEM - limite di tutta la chiusura (GPLv3)
//
// IC8TEM-Claude (22/12, voce 652, revisione avversaria): il filo dell'audio non e' l'unico che puo' non finire. A finestra
// sparita la chiusura aspetta anche i WAV in lettura e in salvataggio, la lettura del log, il processo del decoder, la porta
// del pedale, la memoria condivisa con QMAP: tutte attese senza limite, e con un disco di rete o un driver fermo NBMODES
// restava acceso senza finestre lo stesso. Un filo che dorme guarda l'orologio: se la chiusura non ha finito entro kWholeMs,
// il processo esce (main.cpp dice come). Parte quando QSO e log sono scritti (closeEvent), si ferma se la finestra torna
// (cambio di configurazione) e mentre un messaggio aspetta l'operatore. La prova: test_nbm_close_order.
#ifndef NBM_CLOSE_GUARD_HPP
#define NBM_CLOSE_GUARD_HPP

#include <QElapsedTimer>
#include <QThread>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace nbm
{
  namespace closing
  {
    // piu' di una chiusura lenta ma buona su un PC vecchio: processi della fase tardiva e decoder circa 20 s, audio 5, radio 10,
    // piu' i file. Se taglia la riscrittura di CALL3.TXT i locatori restano nel file in attesa (voce 492)
    constexpr int kWholeMs = 60000;

    class Guard
    {
    public:
      // che cosa fare a tempo scaduto, nel filo del guardiano. Senza, non succede niente
      void whenLate (std::function<void ()> f)
      {
        std::lock_guard<std::mutex> hold {mutex_};
        late_ = std::move (f);
      }

      // blocchi (istanza, radio) da lasciare a tempo scaduto, prima di late_. Con un filo fermo dentro un driver Windows non
      // riesce a finire il processo (voce 479, IK0LYL): un blocco rimasto suo non farebbe ripartire NBMODES, o senza la radio.
      // Chi li possiede li toglie di qui (f vuota) prima di distruggerli: con il mutex, tornati da qui non si toccano piu'
      void release (std::string const& what, std::function<void ()> f)
      {
        std::lock_guard<std::mutex> hold {mutex_};
        if (f) locks_[what] = std::move (f);
        else locks_.erase (what);
      }

      // da capo se era gia' partito. Falso: il sistema non da' un filo, e si chiude come prima
      bool start (int ms = kWholeMs)
      {
        int const turn = ++turn_;
        try
          {
            std::thread {[this, turn, ms] {watch (turn, ms);}}.detach ();
          }
        catch (...)
          {
            return false;
          }
        return true;
      }

      // con il mutex: tornati da qui, late_ non parte piu'
      void stop ()
      {
        std::lock_guard<std::mutex> hold {mutex_};
        ++turn_;
      }

    private:
      void watch (int turn, int ms)
      {
        QElapsedTimer t;
        t.start ();
        while (t.elapsed () < ms)
          {
            QThread::msleep (50);
            if (turn != turn_) return;
          }
        std::lock_guard<std::mutex> hold {mutex_};
        if (turn != turn_) return;
        letGo ();
        try
          {
            if (late_) late_ ();
          }
        catch (...) {}
      }

      // in un filo suo e al massimo 2 s: con il disco fermo si ferma anche lui, e il processo deve uscire lo stesso
      void letGo ()
      {
        if (locks_.empty ()) return;
        auto const done = std::make_shared<std::atomic<bool>> (false);
        try
          {
            std::thread {[locks = locks_, done] {
                for (auto const& l : locks)
                  try {l.second ();} catch (...) {}
                *done = true;
              }}.detach ();
          }
        catch (...)
          {
            return;
          }
        for (int i = 0; i < 40 && !*done; ++i) QThread::msleep (50);
      }

      std::mutex mutex_;
      std::function<void ()> late_;
      std::map<std::string, std::function<void ()>> locks_;
      std::atomic<int> turn_ {0};
    };

    // uno solo, mai distrutto: il suo filo puo' dormire ancora quando passano i distruttori statici
    inline Guard& guard ()
    {
      static Guard& g = *new Guard;
      return g;
    }
  }
}

#endif
