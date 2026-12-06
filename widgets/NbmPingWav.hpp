// NBMODES-IC8TEM - spezzoni WAV dei ping MSK144 (GPLv3)
// IC8TEM-Claude (6/12, voce 9a, IC8TEM: «solo i ping decodificati, uno spezzone corto per decodifica»): con
// «Salva le decodificate» in MSK144 non si salva piu' l'intero periodo ma un WAV breve per ogni ping decodificato.
// Funzione pura: dagli istanti delle decodifiche ai tratti di campioni da salvare (le decodifiche vicine, per
// esempio due righe dello stesso ping, finiscono in un solo spezzone). La prova test_nbm_ping_wav.
#ifndef NBM_PING_WAV_HPP
#define NBM_PING_WAV_HPP

#include <QVector>
#include <algorithm>
#include <cmath>

namespace nbm
{
  struct PingSlice
  {
    int first {0};    // primo campione
    int count {0};    // numero di campioni
    double t {0.0};   // secondi dall'inizio del periodo della prima decodifica dello spezzone (per il nome)
  };

  // times: secondi dall'inizio del periodo; total: campioni disponibili; before/after: secondi tenuti prima e dopo
  // l'istante della decodifica (il ping MSK144 dura da decine di ms a qualche secondo; 0,5 + 1,5 s lo contengono)
  inline QVector<PingSlice> pingSlices (QVector<double> times, int sampleRate, int total,
                                        double before = 0.5, double after = 1.5)
  {
    QVector<PingSlice> out;
    if (sampleRate <= 0 || total <= 0) return out;
    std::sort (times.begin (), times.end ());
    for (double const t : times)
      {
        if (!std::isfinite (t) || t < 0) continue;
        int const a = std::max (0, int (std::floor ((t - before) * sampleRate)));
        int const b = std::min (total, int (std::ceil ((t + after) * sampleRate)));
        if (b <= a) continue;
        if (!out.isEmpty () && a <= out.last ().first + out.last ().count)
          {
            auto& last = out.last ();   // si sovrappone al precedente: lo allunga
            last.count = std::max (last.first + last.count, b) - last.first;
          }
        else
          out.append ({a, b - a, t});
      }
    return out;
  }
}

#endif
