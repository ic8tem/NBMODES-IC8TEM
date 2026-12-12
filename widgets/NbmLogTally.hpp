#ifndef NBM_LOG_TALLY_HPP
#define NBM_LOG_TALLY_HPP

// IC8TEM-Claude (12/12, log di IZ7NLJ, IC8TEM: «tutte»): righe del registro verboso che si ripetono di continuo.
// Nel log di IZ7NLJ (11/12 sera e 12/12 mattina) 2992 righe «LOCATORI dal cluster DM4X» e 745 «Decodifica
// sostituita»: il registro gira prima (copie in verbose-logs) e le righe utili si perdono in mezzo.
// Regola: le prime fullLines righe intere, poi solo un riepilogo ogni intervalMs con il conto delle righe saltate.
// Dopo una pausa lunga quanto l'intervallo (e nessuna riga in sospeso) si riparte con le righe intere.
// Il riepilogo esce con la riga dopo l'intervallo e dice da quando conta (sinceMs: prima riga contata).
// Logica pura: chi la usa passa l'ora (ms). Prova: test_nbm_ms_pick_queue.

#include <QtGlobal>

namespace nbm
{
  class LogTally
  {
  public:
    enum class Say {Full, Summary, Quiet};

    explicit LogTally (int fullLines = 5, qint64 intervalMs = 5 * 60 * 1000)
      : full_ {fullLines}, interval_ {intervalMs} {}

    // un evento all'ora now: Full = scrivere la riga intera; Summary = scrivere il riepilogo (take () righe, compresa
    // questa); Quiet = solo contata
    Say note (qint64 now)
    {
      if (seen_ && pending_ == 0 && now - lastEvent_ >= interval_) shown_ = 0;   // pausa lunga: si riparte
      seen_ = true;
      lastEvent_ = now;
      if (shown_ < full_)
        {
          ++shown_;
          lastSay_ = now;
          return Say::Full;
        }
      if (pending_++ == 0) since_ = now;
      if (now - lastSay_ >= interval_)
        {
          lastSay_ = now;
          return Say::Summary;
        }
      return Say::Quiet;
    }

    // righe contate dall'ultimo riepilogo (e azzera il conto)
    int take ()
    {
      int const n = pending_;
      pending_ = 0;
      return n;
    }

    int pending () const {return pending_;}
    qint64 sinceMs () const {return since_;}   // ora della prima riga contata nel riepilogo in corso
    qint64 intervalMs () const {return interval_;}

  private:
    int full_;
    qint64 interval_;
    int shown_ {0};
    int pending_ {0};
    bool seen_ {false};
    qint64 lastEvent_ {0};
    qint64 lastSay_ {0};
    qint64 since_ {0};
  };
}

#endif
