// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 740): più decodifiche sugli schermi piccoli. Le regole sono in NbmSmallMore.hpp, le misure e le
// immagini in docs/VOCE-740-SCHERMI-PICCOLI.md. Qui le voci del menu Vista; la disposizione resta in mainwindow_nbmlayout.cpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmSmallMore.hpp"
#include "NbmTheme.hpp"
#include <QAction>
#include <QMenu>
#include <QSettings>
#include <QTimer>

bool MainWindow::nbmSmallMore () const
{
  return nbm::isSmallScreen () && m_settings->value (QString::fromLatin1 (nbm::smallmore::settingsKey ()), true).toBool ();
}

// chiamata da nbmModeBandRowsSetup: il posto nel menu lo da' mainwindow_nbmmenus.cpp
void MainWindow::nbmSmallMoreSetup ()
{
  auto * act = new QAction {tr ("More decodes on the small screen"), this};
  act->setObjectName (QStringLiteral ("nbmActSmallMore"));
  act->setCheckable (true);
  act->setChecked (m_settings->value (QString::fromLatin1 (nbm::smallmore::settingsKey ()), true).toBool ());
  act->setVisible (nbm::isSmallScreen ());   // sugli altri schermi non cambia niente: la voce non c'e'
  connect (act, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue (QString::fromLatin1 (nbm::smallmore::settingsKey ()), on);
      LOG_INFO ("Piu' decodifiche sullo schermo piccolo: " << (on ? "acceso" : "spento, disposizione di prima"));
      nbmSmallMoreApply ();
    });
  ui->menuView->addAction (act);
  QTimer::singleShot (0, this, [this] {nbmLegendPlace ();});   // a finestra costruita
}
