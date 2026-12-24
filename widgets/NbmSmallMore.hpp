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

    // idea A: righe Modo e Banda. In automatico sullo schermo piccolo sempre nascoste (tendine nella barra blu)
    inline bool rowsShown (headerfit::rows::Choice c, int windowWidth, bool smallMore)
    {
      if (smallMore && c == headerfit::rows::Choice::Automatic) return false;
      return headerfit::rows::shown (c, windowWidth);
    }
  }
}

#endif
