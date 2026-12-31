// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, 1.19, voci 865 e 866): Q65, contatore dei periodi sommati e fine della finestra comune della Luna
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QTimer>

#include "Logger.hpp"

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

// voce 865 (IC8TEM: «avvisi 10min 3min 1min»): un controllo ogni 10 s, solo in Q65 EME e col locatore del DX
void MainWindow::nbmMoonEndSetup ()
{
  auto * t = new QTimer {this};
  connect (t, &QTimer::timeout, this, &MainWindow::nbmMoonEndCheck);
  t->start (10000);
}

void MainWindow::nbmMoonEndCheck ()
{
  auto const call = ui->dxCallEntry->text ().trimmed (), grid = ui->dxGridEntry->text ().trimmed ();
  if (!nbmQ65Eme () || m_operatingFrequency.rx () < 50000000 || call.isEmpty () || grid.size () < 4) return nbmMoonEndStep ({}, -1);
  nbmMoonEndStep (call + QLatin1Char (' ') + grid, nbm::moonend::secondsLeft ([this, &grid] (int ahead) {
      double mine = -90., his = -90.;
      return nbmMoonData (grid, nullptr, &mine, &his, nullptr, ahead) && mine > 0. && his > 0.;
    }));
}

void MainWindow::nbmMoonEndStep (QString const& dx, int left)
{
  auto const key = [] (int minutes) {return QStringLiteral ("moonend%1").arg (minutes);};
  int const now = m_nbmMoonEnd.step (dx, left);
  if (left >= 0 && !now) return;
  // il nuovo prende il posto di quello prima; finita la finestra, o cambiato il DX, non resta niente
  for (int const minutes : {10, 3, 1}) if (minutes != now) nbmClearAlert (key (minutes));
  if (!now) return;
  LOG_INFO ("Q65 EME: la finestra comune della Luna con " << dx << " finisce fra " << left << " s");
  nbmShowAlert (key (now), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("EME – common Moon window"),
                tr ("The Moon window with %1 ends in %2 min.").arg (dx.section (QLatin1Char (' '), 0, 0)).arg ((left + 59) / 60),
                nbm::alerts::kFrontMs);
}
