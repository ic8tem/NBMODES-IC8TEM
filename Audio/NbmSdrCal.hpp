// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 392, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA): conti puri della sorgente SDR,
// senza Qt ne' MainWindow, cosi' si provano in tests/unit/common/test_nbm_sdr_cal.cpp.
//  - correzione in ppm dell'oscillatore dell'SDR (F2 dello studio memoria/studio-jtskimmer-funzioni.md): idea presa dal
//    dialogo «Frequency calibration» di JTSkimmer, conti riscritti da noi;
//  - pausa delle decodifiche SDR durante la propria TX (F20), con una coda dopo la fine della TX.
#ifndef NBM_SDR_CAL_HPP
#define NBM_SDR_CAL_HPP

#include <cmath>

namespace nbm
{
  namespace sdrcal
  {
    // Nell'SDR l'oscillatore locale e il campionamento vengono dallo stesso quarzo: se il quarzo corre di ppm parti per
    // milione, un segnale vero a S Hz (in FI) compare nell'I/Q come S/(1+ppm*1e-6). Per ascoltare S il canale va quindi
    // messo a S/(1+ppm*1e-6). Con ppm = 0 non cambia nulla.
    inline double correctIf (double ifHz, double ppm)
    {
      return ifHz / (1.0 + ppm * 1e-6);
    }

    // Calibrazione da un segnale noto (es. una stazione FT8 la cui nota vera e' nota, o una portante): dial della radio
    // (RF, Hz), nota mostrata dalla decodifica dell'SDR e nota vera. Con il ppm in uso ppmOld la frequenza mostrata e'
    // (dial + nota mostrata), quella vera (dial + nota vera): il nuovo ppm le fa coincidere.
    // Ritorna ppmOld se i dati non hanno senso (dial o frequenze non positive).
    inline double calibratePpm (double ppmOld, double dialHz, double shownAudioHz, double trueAudioHz)
    {
      double const shown = dialHz + shownAudioHz;
      double const real = dialHz + trueAudioHz;
      if (dialHz <= 0 || shown <= 0 || real <= 0) return ppmOld;
      return ((1.0 + ppmOld * 1e-6) * real / shown - 1.0) * 1e6;
    }

    // Pausa in TX: si scartano i campioni dei canali SDR (banda larga, secondo canale) mentre si trasmette e per
    // tailMs dopo (il relè e l'AGC dell'SDR tornano a posto). txEndMs = fine dell'ultima TX (0 = mai).
    inline bool txPaused (bool enabled, bool transmitting, long long nowMs, long long txEndMs, long long tailMs = 500)
    {
      if (!enabled) return false;
      if (transmitting) return true;
      return txEndMs > 0 && nowMs >= txEndMs && nowMs - txEndMs < tailMs;
    }
  }
}

#endif
