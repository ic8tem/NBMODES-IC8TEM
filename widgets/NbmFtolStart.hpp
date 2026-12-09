// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 93, IC8TEM: «fai partire F Tol MSK144 sempre da 500»): in MSK144 F Tol riparte dal
// massimo (500 Hz) a ogni avvio e a ogni ingresso nel modo, qualunque valore sia salvato in Ftol_MSK144. Un tester
// aveva 50 Hz salvato: il display MS segnava i ping su tutta la banda, ma mskrtd e la decodifica del clic cercano
// solo in Rx +/- F Tol e due giorni di ping non hanno dato decodifiche. L'operatore puo' ancora stringere F Tol
// durante la sessione; il valore torna a 500 al prossimo avvio o cambio di modo.
#ifndef NBM_FTOL_START_HPP
#define NBM_FTOL_START_HPP

#include <QString>

namespace nbm
{
  constexpr int kMsk144FtolMax = 500;

  // F Tol con cui un modo parte: in MSK144 sempre il massimo, negli altri modi il valore salvato
  inline int startFtol (QString const& mode, int saved)
  {
    return mode == QStringLiteral ("MSK144") ? kMsk144FtolMax : saved;
  }
}

#endif
