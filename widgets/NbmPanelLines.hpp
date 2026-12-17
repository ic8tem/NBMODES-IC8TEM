#ifndef NBM_PANEL_LINES_HPP_
#define NBM_PANEL_LINES_HPP_
// IC8TEM-Claude (17/12, voce 481 A14, IC8TEM: «Sì, 2000 righe sui 4 GB»): quante righe tengono i pannelli delle
// decodifiche (DisplayText). Lo storico pesa sulla RAM della GUI (nella corsa di 30 minuti della voce 481 +11 MB, cresce
// fino al tetto): sui PC con 4 GB o meno si ferma a 2000 righe, sopra resta 5000 come in WSJT-X. Un PC «da 4 GB» dice
// meno di 4096 MB (3,2-3,9 GB con la scheda video integrata o Windows a 32 bit), uno da 6 GB circa 5,9 GB: la soglia
// e' 5000 MB. RAM non nota (0 o meno): 5000.
#include <QtGlobal>

namespace nbm
{
  constexpr int kPanelLinesSmallPc = 2000;
  constexpr int kPanelLinesDefault = 5000;

  constexpr int panelMaxLines (qint64 totalRamMB)
  {
    return totalRamMB > 0 && totalRamMB < 5000 ? kPanelLinesSmallPc : kPanelLinesDefault;
  }
}
#endif
