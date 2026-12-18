// NBMODES-IC8TEM - misura del lavoro della finestra con tante decodifiche (GPLv3)
// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Mostro prima le importanti»): pile-up oltre 100 decodifiche per periodo su
// PC a 2 core. Prima di cambiare l'ordine delle righe si misura dove la finestra rallenta davvero: per ogni riga del
// decoder il tempo che la finestra ci mette (visualizzazione, Attivita' di banda, Multi Answer, ALL.TXT, UDP...) e, per
// ogni gruppo di righe che arriva insieme (una lettura di readFromStdout), quanto la finestra resta occupata di fila.
// A fine periodo una riga nel registro verboso («PILE-UP GUI»), solo dai 40 in su (o sempre nelle prove).
// Costo: due letture dell'orologio per riga.
#ifndef NBM_PILEUP_HPP
#define NBM_PILEUP_HPP

#include <QElapsedTimer>
#include <QtGlobal>

namespace nbm
{
  namespace pileup
  {
    struct Summary
    {
      int lines {0};
      qint64 totalUs {0};       // tempo della finestra per tutte le righe del periodo
      qint64 maxLineUs {0};     // la riga piu' lenta
      qint64 maxBurstUs {0};    // il gruppo di righe arrivate insieme piu' lungo (finestra occupata di fila)
      int maxBurstLines {0};    // quante righe aveva
      int bursts {0};
    };

    class Meter
    {
    public:
      // inizio di una lettura delle righe del decoder (readFromStdout)
      void burstBegin ()
      {
        closeBurst ();
      }

      void line (qint64 us)
      {
        ++s_.lines;
        s_.totalUs += us;
        if (us > s_.maxLineUs) s_.maxLineUs = us;
        burstUs_ += us;
        ++burstLines_;
      }

      // fine del periodo (passata finale): il riassunto, e si riparte da zero
      Summary periodEnd ()
      {
        closeBurst ();
        Summary const out = s_;
        s_ = {};
        return out;
      }

    private:
      void closeBurst ()
      {
        if (!burstLines_) return;
        ++s_.bursts;
        if (burstUs_ > s_.maxBurstUs) {s_.maxBurstUs = burstUs_; s_.maxBurstLines = burstLines_;}
        burstUs_ = 0;
        burstLines_ = 0;
      }

      Summary s_;
      qint64 burstUs_ {0};
      int burstLines_ {0};
    };

    // dalla creazione alla distruzione: il tempo di una riga
    class LineClock
    {
    public:
      explicit LineClock (Meter& m) : m_ {m} {t_.start ();}
      ~LineClock () {m_.line (t_.nsecsElapsed () / 1000);}
      LineClock (LineClock const&) = delete;
      LineClock& operator= (LineClock const&) = delete;

    private:
      Meter& m_;
      QElapsedTimer t_;
    };
  }
}

#endif
