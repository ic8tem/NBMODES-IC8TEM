// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 740): più decodifiche sugli schermi piccoli. Le regole sono in NbmSmallMore.hpp, le misure e le
// immagini in docs/VOCE-740-SCHERMI-PICCOLI.md. Qui le voci del menu Vista; la disposizione resta in mainwindow_nbmlayout.cpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmSmallMore.hpp"
#include "NbmTheme.hpp"
#include "displaytext.h"
#include "qt_helpers.hpp"
#include <QAction>
#include <QMenu>
#include <QSettings>
#include <QTimer>

bool MainWindow::nbmSmallMore () const
{
  return nbm::isSmallScreen () && m_settings->value (QString::fromLatin1 (nbm::smallmore::settingsKey ()), true).toBool ();
}

// voce 863: step 0 = come nelle Impostazioni. In JTTY resta il suo ingrandimento, che c'era gia'
void MainWindow::nbmZoomDecodes (int step)
{
  if (m_mode == QLatin1String ("JTTY")) return zoomJttyFont (step);
  int const base = m_config.decoded_text_font ().pointSize ();
  if (base <= 0) return;
  int const zoom = nbm::smallmore::decodeZoom (base, m_nbmDecodeZoom, step);
  if (zoom != m_nbmDecodeZoom)
    {
      m_nbmDecodeZoom = zoom;
      m_settings->setValue (QStringLiteral ("NBM/Layout/DecodeZoom"), zoom);
      // rifare migliaia di righe costa: una volta sola quando la rotella si ferma
      if (!m_nbmZoomTimer)
        {
          m_nbmZoomTimer = new QTimer {this};
          m_nbmZoomTimer->setSingleShot (true);
          m_nbmZoomTimer->setInterval (120);
          connect (m_nbmZoomTimer, &QTimer::timeout, this, [this] {
              LOG_INFO ("Carattere delle decodifiche: " << jttyDisplayFont ().pointSize () << " pt (" << m_nbmDecodeZoom << " sulle Impostazioni)");
              nbmDecodeFontOnly (jttyDisplayFont ());
              nbmFitMainArrangementSoon ();
            });
        }
      m_nbmZoomTimer->start ();
    }
  showStatusMessage (tr ("Text size of the decodes: %1 pt").arg (base + zoom));
}

// solo il carattere dei pannelli e dei titoli: setDecodedTextFont svuota anche le liste di Fox
void MainWindow::nbmDecodeFontOnly (QFont const& font)
{
  for (auto * t : {ui->decodedTextBrowser, ui->decodedTextBrowser2, ui->houndQueueTextBrowser, ui->foxTxListTextBrowser}) t->setContentFont (font);
  if (m_nbmQo100Comp) m_nbmQo100Comp->setContentFont (font);
  ui->Tx_Message->setFont (font);
  QString const css = "QLabel {" + font_as_stylesheet (font) + '}';
  for (auto * l : {ui->lh_decodes_headings_label, ui->rh_decodes_headings_label})
    {
      // al posto dello stile di prima, non in coda: a ogni scatto della rotella si allungherebbe
      QString s = l->styleSheet ();
      if (QString const was = l->property ("nbmFontCss").toString (); !was.isEmpty ()) s.remove (was);
      l->setStyleSheet (s + css);
      l->setProperty ("nbmFontCss", css);
    }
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

  // IC8TEM-Claude (31/12, voce 863, IC8TEM: «Ctrl e rotella cambiano la grandezza del carattere delle decodifiche, Ctrl+0 torna a
  // quella delle Impostazioni»): la differenza in punti si salva; un carattere nuovo scelto nelle Impostazioni la azzera
  m_nbmDecodeZoom = m_settings->value (QStringLiteral ("NBM/Layout/DecodeZoom"), 0).toInt ();
  for (auto * t : {ui->decodedTextBrowser, ui->decodedTextBrowser2}) connect (t, &DisplayText::nbmZoom, this, &MainWindow::nbmZoomDecodes);
  auto * size = new QAction {tr ("Text size of the decodes as in Settings"), this};
  size->setObjectName (QStringLiteral ("nbmActDecodeSize"));
  size->setShortcut (QKeySequence {Qt::CTRL + Qt::Key_0});
  connect (size, &QAction::triggered, this, [this] {nbmZoomDecodes (0);});
  ui->menuView->addAction (size);
  addAction (size);   // la scorciatoia vale anche col menu chiuso o nascosto
  QTimer::singleShot (0, this, [this] {nbmLegendPlace ();});   // a finestra costruita
}
