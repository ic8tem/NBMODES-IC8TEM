// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 581: gli avvisi brevi si vedono in ogni vista (NbmNotices.hpp).
#include "mainwindow.h"

#include <QAction>
#include <QMenu>
#include <QProgressBar>
#include <QStatusBar>

#include "ui_mainwindow.h"
#include "NbmClockFix.hpp"
#include "NbmNotices.hpp"

// la riga di stato della compatta nasce la prima volta che si apre quella vista: allora diventa il primo dei posti
void MainWindow::nbmNoticesAddFoot ()
{
  auto * board = qobject_cast<nbm::notices::Board *> (m_nbmNotices.data ());
  auto * foot = findChild<QWidget *> (QStringLiteral ("nbmCompactFoot"));
  if (board && foot)
    board->addPlace (foot, QStringLiteral ("nbmFootPeriod"), {QStringLiteral ("nbmProfFootBtn")}, true);
  nbmQsoCountAddFoot ();   // voce 818
}

// una volta, a viste costruite. In ogni vista l'avviso copre una scritta che c'e' gia': compatta la riga di stato, normale la
// legenda, MSHV la barra del periodo in alto; dove non c'e' nessuna delle tre, la barra della scheda
void MainWindow::nbmNoticesSetup ()
{
  if (m_nbmNotices) return;
  auto * board = new nbm::notices::Board {statusBar (), this};
  m_nbmNotices = board;
  board->setClock ([] {return nbm::clockfix::nowUtc ();});
  nbmNoticesAddFoot ();   // se il programma parte gia' nella compatta
  for (auto * legend : findChildren<QWidget *> (QStringLiteral ("nbmLegend")))
    board->addPlace (legend, {}, {QStringLiteral ("nbmProfLegendBtn"), QStringLiteral ("nbmReportButton"), QStringLiteral ("nbmVersionLabel")});
  for (char const * name : {"nbmPeriodBarTop", "nbmPeriodBar"})
    if (auto * bar = findChild<QProgressBar *> (QString::fromLatin1 (name))) board->addPlace (bar);
  connect (board, &nbm::notices::Board::clicked, this, &MainWindow::nbmShowNotices);
  auto * act = new QAction {tr ("Last notices"), this};
  act->setObjectName (QStringLiteral ("nbmActNotices"));
  connect (act, &QAction::triggered, this, &MainWindow::nbmShowNotices);
  ui->menuHelp->addAction (act);
}

void MainWindow::nbmShowNotices ()
{
  if (!m_nbmNoticesWindow)
    {
      m_nbmNoticesWindow = new nbm::notices::Window {qobject_cast<nbm::notices::Board *> (m_nbmNotices.data ()), this};
      m_nbmNoticesWindow->setAttribute (Qt::WA_DeleteOnClose);
    }
  m_nbmNoticesWindow->show ();
  m_nbmNoticesWindow->raise ();
  m_nbmNoticesWindow->activateWindow ();
}

// un rifiuto o un errore: come statusBar ()->showMessage, ma in rosso dove l'avviso copre un'altra scritta
void MainWindow::nbmRefuse (QString const& text, int ms)
{
  nbm::notices::showRed (statusBar (), text, ms);
}
