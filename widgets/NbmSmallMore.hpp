// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 740, IC8TEM: «più righe di decodifica e meno spazio ai comandi a 1024x768 e 1366x768», poi «si
// procedi»): regole degli schermi piccoli. «smallMore» = schermo piccolo (nbm::isSmallScreen) e voce Vista › «Più decodifiche
// sullo schermo piccolo» accesa (NBM/Layout/SmallMore, di serie). Le scelte fatte a mano vincono sempre. Funzioni pure,
// provate in tests/unit/common/test_nbm_small_more.cpp.
#ifndef NBM_SMALL_MORE_HPP
#define NBM_SMALL_MORE_HPP

#include "widgets/NbmHeaderFit.hpp"

namespace nbm
{
  namespace smallmore
  {
    inline char const * settingsKey () {return "NBM/Layout/SmallMore";}

    // idea B: quota di Attivita' di banda trascinata a mano nella vista MSHV, in millesimi (assente o 0 = automatica)
    inline char const * mshvBandKey () {return "NBM/Layout/MshvBandUserShare";}

    // idea C: vista compatta. La scheda Multi Answer sta chiusa finche' non serve: si apre con la Multi Answer accesa o dal
    // menu. Se l'operatore l'ha gia' mostrata o nascosta a mano (chiave salvata) vale la sua scelta
    inline bool maCardWanted (bool shown, bool chosen, bool maOn, bool smallMore)
    {
      return shown && (!smallMore || chosen || maOn);
    }

    // idea C: righe in piu' per Frequenza RX con l'altezza che avanza (al massimo il doppio delle 5 di sempre, piu' una)
    inline int extraRows (int spare, double rowPx)
    {
      if (spare <= 0 || rowPx <= 0) return 0;
      int const n = int (spare / rowPx);
      return n > 6 ? 6 : n;
    }

    // idea D: «Righe piu' fitte» (ogni schermo, spenta di serie): 7/8 dell'altezza di sempre, mai sotto 14 px e mai piu' alta
    inline char const * tightKey () {return "NBM/Layout/TightLines";}

    inline int tightLine (int lineSpacing)
    {
      int const h = (lineSpacing * 7 + 4) / 8;
      return h >= 14 ? h : lineSpacing < 14 ? lineSpacing : 14;
    }

    // IC8TEM-Claude (31/12, voce 863): punti in piu' o in meno del carattere delle Impostazioni con Ctrl e rotella. step 0 = come
    // nelle Impostazioni; keep = solo i limiti (6-40 punti, come lo zoom di JTTY)
    inline int decodeZoom (int base, int zoom, int step, bool keep = false)
    {
      if (!step && !keep) return 0;
      int const low = base < 6 ? base : 6, high = base > 40 ? base : 40;
      int const pt = base + zoom + step;
      return (pt < low ? low : pt > high ? high : pt) - base;
    }

    // idea A: righe Modo e Banda. In automatico sullo schermo piccolo sempre nascoste (tendine nella barra blu)
    inline bool rowsShown (headerfit::rows::Choice c, int windowWidth, bool smallMore)
    {
      if (smallMore && c == headerfit::rows::Choice::Automatic) return false;
      return headerfit::rows::shown (c, windowWidth);
    }
  }
}

#endif
