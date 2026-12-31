// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (30/12, voce 850, IC8TEM: «correggi il verde del già lavorato nel tema scuro»): il verde di serie dei temi
// scuri era #00bf00 (JTDX): testo dei CQ quasi illeggibile (contrasto 1,8) e piu' vistoso di ogni novita'. Il nuovo e' quello
// di defaults/nbmodes-defaults.ini (colore.scuro.Lavorato); la prova controlla che siano uguali. In un file a parte dalla voce
// 878, che lo usa importando da JTDX
#ifndef NBM_WORKED_GREEN_HPP
#define NBM_WORKED_GREEN_HPP

#include <QColor>

namespace nbm
{
  namespace notifyColors
  {
    inline QColor oldDarkWorkedGreen () {return QColor {0x00, 0xbf, 0x00};}
    inline QColor darkWorkedGreen () {return QColor {0x1a, 0x44, 0x1a};}
  }
}

#endif
