// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 89): un timer che aggiorna qualcosa solo per una voce accesa del menu.
// Acceso: il timer gira. Spento: il timer si ferma e l'aggiornamento gira un'ultima volta (con la voce spenta
// l'aggiornamento svuota e nasconde, come faceva prima a ogni giro). Prova: test_nbm_timer_gate.
#ifndef NBM_TIMER_GATE_HPP
#define NBM_TIMER_GATE_HPP

#include <QAction>
#include <QTimer>

#include <functional>

namespace nbm
{
  inline void runWhileChecked (QAction * act, QTimer * timer, std::function<void ()> update)
  {
    QObject::connect (timer, &QTimer::timeout, timer, update);
    QObject::connect (act, &QAction::toggled, timer, [timer, update] (bool on) {
        if (on) timer->start ();
        else {timer->stop (); update ();}
      });
    if (act->isChecked ()) timer->start ();
  }
}

#endif
