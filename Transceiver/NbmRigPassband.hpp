// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 253, IC8TEM: «da 250 a 255», JTDX 2.2.160 «Use Rig Rx bw info»): banda passante RX della
// radio letta dal CAT (Hamlib: larghezza del filtro in USB/DATA-USB; TCI: rx_filter_band), scritta dal thread della
// radio e letta dal decoder. 0 = non si sa: il decoder fa come prima. Con l'opzione accesa (spenta di serie) FT8/FT4
// cercano segnali solo dentro il filtro: niente candidati dove la radio non fa passare nulla, meno CPU sui PC vecchi.
#pragma once

#include <QtGlobal>

#include <atomic>

namespace nbm
{
  namespace rigpassband
  {
    inline std::atomic<int> lowHz {0};
    inline std::atomic<int> highHz {0};

    inline void set (int low, int high)
    {
      if (high - low < 300 || high > 8000 || low < 0) {lowHz = 0; highHz = 0; return;}   // valori strani: non si usa
      lowHz = low;
      highHz = high;
    }
    inline void clear () {lowHz = 0; highHz = 0;}

    // limiti del decoder dentro il filtro, con 100 Hz di margine; tocca solo se il filtro e' davvero piu' stretto
    // e lascia sempre almeno 500 Hz (un filtro letto male non deve spegnere la decodifica)
    inline void clamp (int & nfa, int & nfb, int low, int high)
    {
      if (high <= 0 || high - low < 300) return;
      int a = qMax (nfa, low - 100);
      int b = qMin (nfb, high + 100);
      if (b - a < 500) return;
      nfa = a;
      nfb = b;
    }
  }
}
