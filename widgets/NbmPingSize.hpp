// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
// grandezza delle scritte»): misure del display MS in finestra a parte e passo delle etichette della scala dei secondi.
// Funzioni pure (niente Qt): la prova tests/unit/common/test_nbm_ping_size.cpp. Le scritte non si toccano: si
// restringono la finestra, le cascate, le fasce nere e i margini; la scala dei secondi dirada le etichette.
#ifndef NBM_PING_SIZE_HPP
#define NBM_PING_SIZE_HPP

#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace pingsize
  {
    // misura di partenza della finestra fino alla 1.10.0 (e minimo di fatto: la riga dei comandi in alto non andava a capo,
    // la finestra non scendeva sotto circa 1450 px)
    constexpr int kOldWidth = 1240;
    constexpr int kOldHeight = 880;
    // misura di partenza dalla voce 464: il 34% in meno in larghezza e in altezza (il 33% chiesto piu' un margine)
    constexpr int kDefaultWidth = 820;
    constexpr int kDefaultHeight = 570;
    // margini della cascata dentro il pannello (px): a sinistra c'erano 44 px di fondo scuro senza niente, a destra 14
    constexpr int kOldPanelLeft = 44;
    constexpr int kPanelLeft = 14;
    constexpr int kPanelRight = 14;
    // altezza minima di un pannello (scala dei secondi, cascata e fascia della curva) in finestra a parte; era 190 per
    // ciascuno dei due pannelli e fissava la finestra a oltre 620 px di altezza
    constexpr int kOldPanelMinHeight = 190;
    constexpr int kPanelMinHeight = 100;

    // riduzione in percentuale (arrotondata per difetto) di una misura rispetto alla vecchia
    inline int shrinkPercent (int oldValue, int newValue)
    {
      return oldValue > 0 ? int (std::floor (100.0 * (oldValue - newValue) / oldValue)) : 0;
    }

    // passo (s) delle etichette della scala dei secondi: il primo della serie 1, 2, 5, 10, 15, 30, 60 per cui due etichette
    // vicine restano distanziate di almeno gapPx pixel (larghezza dell'etichetta piu' larga: labelPx). Le etichette
    // stanno ai multipli del passo (0, 2, 4... oppure 0, 5, 10...). Senza posto per nessuna, il passo piu' lungo.
    inline double axisLabelStep (double periodSeconds, int plotWidthPx, int labelPx, int gapPx = 6)
    {
      static constexpr double steps[] {1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0};
      if (periodSeconds <= 0 || plotWidthPx <= 0) return steps[sizeof steps / sizeof *steps - 1];
      double const pxPerSecond = plotWidthPx / periodSeconds;
      for (double const s : steps)
        if (s * pxPerSecond >= labelPx + gapPx) return s;
      return steps[sizeof steps / sizeof *steps - 1];
    }

    // l'etichetta a t secondi si disegna se e' un multiplo del passo (con la tolleranza dei numeri in virgola mobile)
    inline bool axisLabelAt (double t, double step)
    {
      if (step <= 0) return false;
      double const k = t / step;
      return std::fabs (k - std::round (k)) < 1e-6;
    }
  }
}

#endif
