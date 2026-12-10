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
  // l'istante della decodifica.
  // IC8TEM-Claude (10/12, voce 148, IC8TEM: «ma possiamo correggere il salvataggio dei wave a 5sec?»): erano 0,5 + 1,5 s;
  // i 53 WAV di JT6M del 10/12 21:27-21:33 duravano 2,01 s e decoder6m di MSHV ne vuole almeno 3,9 (wsjt1_jt6m):
  // non si potevano rianalizzare. Ora 1 + 4 s, e vicino al bordo del periodo la finestra si sposta per restare di 5 s
  inline QVector<PingSlice> pingSlices (QVector<double> times, int sampleRate, int total,
                                        double before = 1.0, double after = 4.0)
  {
    QVector<PingSlice> out;
    if (sampleRate <= 0 || total <= 0) return out;
    std::sort (times.begin (), times.end ());
    for (double const t : times)
      {
        if (!std::isfinite (t) || t < 0) continue;
        int a = std::max (0, int (std::floor ((t - before) * sampleRate)));
        int b = std::min (total, int (std::ceil ((t + after) * sampleRate)));
        if (b <= a) continue;
        int const want = int (std::ceil ((before + after) * sampleRate));
        if (b - a < want)   // tagliata dal bordo: si sposta verso l'interno del periodo (voce 148)
          {
            if (b == total) a = std::max (0, b - want);
            else if (a == 0) b = std::min (total, want);
          }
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
