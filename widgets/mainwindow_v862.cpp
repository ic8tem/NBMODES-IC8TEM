// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, 1.19, voce 866): Q65, contatore dei periodi sommati
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>

// voce 866 (IC8TEM: contatore dei periodi sommati accanto ad «Abilita Media», pari e dispari separati). Il conto lo da' il decoder
// a fine periodo; prima si vedeva solo come due numeri senza nome nella barra di stato. even < 0 = fuori dal Q65
void MainWindow::nbmQ65Averages (int even, int odd)
{
  auto * act = ui->actionInclude_averaging;
  if (!act->property ("nbmText").isValid ()) act->setProperty ("nbmText", act->text ());
  auto const text = act->property ("nbmText").toString ();
  if (even < 0)
    {
      act->setText (text);
      if (!ndecodes_label.toolTip ().isEmpty ()) ndecodes_label.setText (QStringLiteral ("0"));   // c'era il conto del Q65
      ndecodes_label.setToolTip ({});
      return;
    }
  auto const count = tr ("even %1 · odd %2", "summed Q65 periods").arg (even).arg (odd);
  act->setText (text + QStringLiteral ("\t") + count);   // dopo il tab: a destra, nella colonna delle scorciatoie
  ndecodes_label.setText (count);
  ndecodes_label.setToolTip (tr ("Q65 periods summed so far for averaging, even and odd sequence. «Clear Avg» starts again from zero."));
}
