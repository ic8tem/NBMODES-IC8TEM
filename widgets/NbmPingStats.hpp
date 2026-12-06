// NBMODES-IC8TEM - ping del periodo MS e statistica della sessione (GPLv3)
// IC8TEM-Claude (6/12, voce 9d, IC8TEM: «elenco dei ping del periodo (… anche non decodificati), statistica
// della sessione …, clic per ridecodificare piu' comodo»). Parte pura (niente widget): quali ping sono stati
// decodificati e i conti della sessione. La prova test_nbm_ping_stats.
#ifndef NBM_PING_STATS_HPP
#define NBM_PING_STATS_HPP

#include <QVector>
#include <QtGlobal>
#include <algorithm>

namespace nbm
{
  struct PingSeg
  {
    double t0 {0}, t1 {0};   // secondi dall'inizio del periodo
    double peakDb {0};       // sopra il rumore
    double freqHz {0};
  };

  // un ping conta come decodificato se una decodifica cade dentro, con 0,5 s di margine (la t della riga e'
  // l'inizio della trama trovata, che puo' stare poco prima o poco dopo il tratto sopra soglia)
  inline bool pingDecoded (PingSeg const& s, QVector<double> const& decodeTimes)
  {
    for (double const t : decodeTimes)
      if (t > s.t0 - 0.5 && t < s.t1 + 0.5) return true;
    return false;
  }

  struct PingSessionStats
  {
    int periods {0};          // periodi con almeno un ping
    int pings {0};
    int decodedPings {0};
    int decodes {0};          // righe decodificate (anche piu' d'una per ping)
    qint64 totalMs {0};       // somma delle durate dei ping
    double bestDb {0};
    int longestMs {0};

    void addPeriod (QVector<PingSeg> const& segs, QVector<double> const& decodeTimes)
    {
      if (segs.isEmpty () && decodeTimes.isEmpty ()) return;
      ++periods;
      decodes += decodeTimes.size ();
      for (auto const& s : segs)
        {
          ++pings;
          if (pingDecoded (s, decodeTimes)) ++decodedPings;
          int const ms = int ((s.t1 - s.t0) * 1000.0 + 0.5);
          totalMs += ms;
          longestMs = std::max (longestMs, ms);
          bestDb = std::max (bestDb, s.peakDb);
        }
    }
    int percentDecoded () const {return pings ? (100 * decodedPings + pings / 2) / pings : 0;}
    int averageMs () const {return pings ? int (totalMs / pings) : 0;}
  };
}

#endif
