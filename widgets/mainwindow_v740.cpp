// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 740): più decodifiche sugli schermi piccoli. Le regole sono in NbmSmallMore.hpp, le misure e le
// immagini in docs/VOCE-740-SCHERMI-PICCOLI.md. Qui le voci del menu Vista; la disposizione resta in mainwindow_nbmlayout.cpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmSmallMore.hpp"
#include "NbmTheme.hpp"
#include "displaytext.h"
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

  // idea D: su ogni schermo, spenta di serie
  bool const tight = m_settings->value (QString::fromLatin1 (nbm::smallmore::tightKey ()), false).toBool ();
  DisplayText::setNbmTightLines (tight);
  auto * lines = new QAction {tr ("Closer lines"), this};
  lines->setObjectName (QStringLiteral ("nbmActTightLines"));
  lines->setCheckable (true);
  lines->setChecked (tight);
  connect (lines, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue (QString::fromLatin1 (nbm::smallmore::tightKey ()), on);
      LOG_INFO ("Righe piu' fitte nelle decodifiche: " << (on ? "accese" : "spente"));
      DisplayText::setNbmTightLines (on);
      for (auto * t : findChildren<DisplayText *> ()) t->nbmLineHeights ();
    });
  ui->menuView->addAction (lines);

  // IC8TEM-Claude (30/12, voce 853, IZ7NLJ): nominativi fra < > un punto piu' piccoli, su ogni schermo, spenta di serie
  bool const smallHash = m_settings->value (QStringLiteral ("NBM/Layout/SmallHashCalls"), false).toBool ();
  DisplayText::setNbmSmallHash (smallHash);
  auto * hash = new QAction {tr ("Smaller calls between < >"), this};
  hash->setObjectName (QStringLiteral ("nbmActSmallHash"));
  hash->setCheckable (true);
  hash->setChecked (smallHash);
  connect (hash, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue (QStringLiteral ("NBM/Layout/SmallHashCalls"), on);
      LOG_INFO ("Nominativi fra < > un punto piu' piccoli: " << (on ? "accesi" : "spenti"));
      DisplayText::setNbmSmallHash (on);
      for (auto * t : findChildren<DisplayText *> ()) t->nbmSmallHashRows ();
    });
  ui->menuView->addAction (hash);
  QTimer::singleShot (0, this, [this] {nbmLegendPlace ();});   // a finestra costruita
}
  // IC8TEM-Claude (31/12, voce 862, IC8TEM: «righe alterne in Attività di banda, scelta spenta di serie»)
  bool const stripes = m_settings->value (QStringLiteral ("NBM/Layout/BandStripes"), false).toBool ();
  ui->decodedTextBrowser->setNbmStripes (stripes);
  auto * alt = new QAction {tr ("Alternate row shading in Band Activity"), this};
  alt->setObjectName (QStringLiteral ("nbmActBandStripes"));
  alt->setCheckable (true);
  alt->setChecked (stripes);
  connect (alt, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue (QStringLiteral ("NBM/Layout/BandStripes"), on);
      LOG_INFO ("Righe alterne in Attivita' di banda: " << (on ? "accese" : "spente"));
      ui->decodedTextBrowser->setNbmStripes (on);
    });
  ui->menuView->addAction (alt);

