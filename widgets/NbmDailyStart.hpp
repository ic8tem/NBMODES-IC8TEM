// -*- Mode: C++ -*-
#ifndef NBM_DAILY_START_HPP
#define NBM_DAILY_START_HPP

#include <QtGlobal>

// IC8TEM-Claude (22/12, voce 566, punto 8): il primo aggiornamento quotidiano (CALL3.TXT ed elenco LoTW, 20-40 s di CPU
// su un PC vecchio) partiva 20 s dopo l'avvio, insieme alla lettura del log ADIF e di LoTW e alle prime decodifiche.
// Ora parte quando quei due caricamenti sono finiti, non prima di 3 minuti e non oltre 10.
namespace nbm
{
  namespace dailystart
  {
    static constexpr qint64 kNotBeforeMs = 3 * 60 * 1000;
    static constexpr qint64 kNotAfterMs = 10 * 60 * 1000;
    static constexpr int kCheckMs = 15 * 1000;

    inline bool due (qint64 sinceStartMs, bool logLoaded, bool lotwIdle)
    {
      if (sinceStartMs < kNotBeforeMs) return false;
      return (logLoaded && lotwIdle) || sinceStartMs >= kNotAfterMs;
    }
  }
}

#endif
