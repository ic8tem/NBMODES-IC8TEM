// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 403 (richiesta di IC8TEM del 13/12/2026): nei modi MSK144, FSK441, JT6M, JTMS e ISCAT il rotore
// puo' andare sul punto HOT A o HOT B invece che sulla direzione diretta. Casella spenta di serie; opzioni in una
// finestrella a parte (Strumenti), non nelle Impostazioni generali. Calcolo in widgets/NbmHotSpot.hpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Configuration.hpp"
#include "widgets/NbmAircraft.hpp"
#include "widgets/NbmHotSpot.hpp"
#include "widgets/nbm_status_file.hpp"

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QMenu>
#include <QRadioButton>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

namespace
{
  nbm::hot::Side sideFromKey (QString const& k)
  {
    if (k == QLatin1String {"A"}) return nbm::hot::Side::A;
    if (k == QLatin1String {"B"}) return nbm::hot::Side::B;
    return nbm::hot::Side::Auto;
  }

  double utcHoursNow ()
  {
    auto const t = QDateTime::currentDateTimeUtc ().time ();
    return t.msecsSinceStartOfDay () / 3600000.0;
  }

  QString geoName (char c)
  {
    switch (c)
      {
      case 'N': return MainWindow::tr ("north");
      case 'E': return MainWindow::tr ("east");
      case 'S': return MainWindow::tr ("south");
      default: return MainWindow::tr ("west");
      }
  }
}

nbm::hot::Options MainWindow::nbmHotOptions () const
{
  nbm::hot::Options o;
  o.method = m_settings->value ("NBM/Rotor/Hot/Method", "ams").toString () == QLatin1String {"km"}
    ? nbm::hot::Method::SideKm : nbm::hot::Method::AmsTable;
  o.sideKm = qBound (10, m_settings->value ("NBM/Rotor/Hot/Km", 150).toInt (), 400);
  o.layerKm = qBound (70, m_settings->value ("NBM/Rotor/Hot/LayerKm", 90).toInt (), 130);
  o.side = sideFromKey (m_settings->value ("NBM/Rotor/Hot/Side", "auto").toString ());
  return o;
}

bool MainWindow::nbmHotFor (QString const& hisGrid, nbm::hot::Result * r, nbm::hot::Options const* opt) const
{
  auto const me = nbm::GeoPoint::fromLocator (m_config.my_grid ());
  auto const dx = nbm::GeoPoint::fromLocator (hisGrid);
  if (!me.valid || !dx.valid) return false;
  *r = nbm::hot::compute (me.lat, me.lon, dx.lat, dx.lon, utcHoursNow (), opt ? *opt : nbmHotOptions ());
  return r->valid;
}

// Azimut da mandare al rotore per il DX col locatore hisGrid. directAz e' l'azimut diretto gia' calcolato.
// Mai per gli aerei: il popup aircraft scatter chiama turnTo direttamente.
int MainWindow::nbmRotorTarget (int directAz, QString const& hisGrid, QString * note) const
{
  bool const on = m_settings->value ("NBM/Rotor/Hot/On", false).toBool ();
  nbm::hot::Result r;
  bool const ok = on && nbm::hot::isMsMode (m_mode) && nbmHotFor (hisGrid, &r);
  int const az = nbm::hot::rotorAzimuth (directAz, on, m_mode, ok ? r : nbm::hot::Result {});
  if (ok && note)
    *note = tr ("Rotator: HOT %1 %2° (direct %3°, %4 side; the DX points to HOT %5)")
      .arg (nbm::hot::letter (r.chosen)).arg (az).arg (directAz)
      .arg (geoName (nbm::hot::chosenGeo (r))).arg (nbm::hot::letter (r.chosen == nbm::hot::Side::A ? nbm::hot::Side::B : nbm::hot::Side::A));
  if (ok)
    LOG_INFO ("ROTORE HOT " << QString {nbm::hot::letter (r.chosen)}.toStdString () << ": " << az << " gradi invece di "
              << directAz << " (" << m_mode.toStdString () << ", " << qRound (r.distKm) << " km, scarto "
              << QString::number (r.offsetDeg, 'f', 1).toStdString () << ")");
  return az;
}

void MainWindow::nbmSetupMsHot ()
{
  auto * a = new QAction {tr ("Meteor scatter HOT A/B for the rotator…"), this};
  a->setObjectName (QStringLiteral ("nbmActMsHot"));   // menu ad albero: Strumenti, dopo il rotore
  a->setToolTip (tr ("In MSK144, FSK441, JT6M, JTMS and ISCAT send the rotator to HOT A or HOT B instead of the direct bearing"));
  connect (a, &QAction::triggered, this, &MainWindow::nbmShowHotOptions);
  if (auto * rot = findChild<QAction *> (QStringLiteral ("nbmActRotator")))
    for (auto * w : rot->associatedWidgets ())
      if (auto * m = qobject_cast<QMenu *> (w)) {m->addAction (a); return;}
  ui->menuTools->addAction (a);
}

void MainWindow::nbmShowHotOptions ()
{
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Meteor scatter HOT A/B"));
  auto * v = new QVBoxLayout {&dlg};
  auto * on = new QCheckBox {tr ("Send the rotator to HOT A or HOT B instead of the direct bearing"), &dlg};
  on->setChecked (m_settings->value ("NBM/Rotor/Hot/On", false).toBool ());
  v->addWidget (on);
  auto * modes = new QLabel {tr ("Only in MSK144, FSK441, JT6M, JTMS and ISCAT; other modes and aircraft scatter use the direct bearing."), &dlg};
  modes->setWordWrap (true);
  v->addWidget (modes);

  auto * f = new QFormLayout;
  auto * side = new QComboBox {&dlg};
  side->addItem (tr ("Automatic (best side for sporadic meteors now)"), "auto");
  side->addItem (tr ("HOT A (left of the path)"), "A");
  side->addItem (tr ("HOT B (right of the path)"), "B");
  side->setCurrentIndex (qMax (0, side->findData (m_settings->value ("NBM/Rotor/Hot/Side", "auto").toString ())));
  f->addRow (tr ("Hot spot"), side);

  auto * ams = new QRadioButton {tr ("AMS Bulletin 203 table (as WSJT-X)"), &dlg};
  auto * geo = new QRadioButton {tr ("Geometric: distance from the path line"), &dlg};
  auto * grp = new QButtonGroup {&dlg};
  grp->addButton (ams);
  grp->addButton (geo);
  bool const isKm = m_settings->value ("NBM/Rotor/Hot/Method", "ams").toString () == QLatin1String {"km"};
  geo->setChecked (isKm);
  ams->setChecked (!isKm);
  auto * km = new QSpinBox {&dlg};
  km->setRange (10, 400);
  km->setSuffix (" km");
  km->setValue (m_settings->value ("NBM/Rotor/Hot/Km", 150).toInt ());
  km->setToolTip (tr ("Distance of the hot spots from the middle of the path, at right angles (W8WN: 50–150 km)"));
  auto * layer = new QSpinBox {&dlg};
  layer->setRange (70, 130);
  layer->setSuffix (" km");
  layer->setValue (m_settings->value ("NBM/Rotor/Hot/LayerKm", 90).toInt ());
  layer->setToolTip (tr ("Mean height of the meteor trails (E layer): it changes only the elevation shown, not the azimuth"));
  f->addRow (tr ("Method"), ams);
  f->addRow (QString {}, geo);
  f->addRow (tr ("Distance from the path"), km);
  f->addRow (tr ("Trail height"), layer);
  v->addLayout (f);

  auto * result = new QLabel {&dlg};
  result->setWordWrap (true);
  result->setTextInteractionFlags (Qt::TextSelectableByMouse);
  result->setMinimumWidth (420);
  v->addWidget (result);
  auto * src = new QLabel {tr ("Table: AMS Bulletin 203 (W8WN page). Side by local time: OZ1RH. "
                               "To look at the same point your correspondent uses the other letter: your A is their B."), &dlg};
  src->setWordWrap (true);
  src->setStyleSheet ("color:#6d6d6d;font-size:11px;");
  v->addWidget (src);
  // revisione: YA-ROT che legge il file di stato riceve solo il locatore e sceglie da solo (YA-ROT 1.0.1, 13 gradi)
  auto * yarot = new QLabel {tr ("Valid for the rotator driven by NBMODES (Tools › Rotator: rotctld or PstRotator UDP, also towards YA-ROT). "
                                 "YA-ROT reading the status file gets only the locator and computes HOT by itself."), &dlg};
  yarot->setWordWrap (true);
  yarot->setStyleSheet ("color:#6d6d6d;font-size:11px;");
  v->addWidget (yarot);

  auto options = [=] {
      nbm::hot::Options o;
      o.method = geo->isChecked () ? nbm::hot::Method::SideKm : nbm::hot::Method::AmsTable;
      o.sideKm = km->value ();
      o.layerKm = layer->value ();
      o.side = sideFromKey (side->currentData ().toString ());
      return o;
    };
  auto refresh = [=] {
      km->setEnabled (geo->isChecked ());
      auto const grid = ui->dxGridEntry->text ().trimmed ();
      auto const call = ui->dxCallEntry->text ().trimmed ();
      auto const o = options ();
      nbm::hot::Result r;
      if (grid.size () < 4 || !nbmHotFor (grid, &r, &o))
        {
          result->setText (tr ("Enter the DX call and locator to see the azimuth."));
          return;
        }
      result->setText (tr ("%1 %2: %3 km, direct %4°\nHOT A %5° · HOT B %6° · offset %7° · elevation %8°\n"
                           "Best now for sporadic meteors: %9 side = HOT %10. Sent to the rotator: %11°.")
                       .arg (call, grid).arg (qRound (r.distKm)).arg (nbm::hot::azInt (r.directAz))
                       .arg (nbm::hot::azInt (r.azA)).arg (nbm::hot::azInt (r.azB))
                       .arg (QString::number (r.offsetDeg, 'f', 1)).arg (QString::number (r.elDeg, 'f', 0))
                       .arg (geoName (r.bestGeo)).arg (nbm::hot::letter (r.best))
                       .arg (nbm::hot::rotorAzimuth (nbm::hot::azInt (r.directAz), on->isChecked (), m_mode, r)));
    };
  connect (side, QOverload<int>::of (&QComboBox::currentIndexChanged), &dlg, refresh);
  connect (ams, &QRadioButton::toggled, &dlg, refresh);
  connect (km, QOverload<int>::of (&QSpinBox::valueChanged), &dlg, refresh);
  connect (layer, QOverload<int>::of (&QSpinBox::valueChanged), &dlg, refresh);
  connect (on, &QCheckBox::toggled, &dlg, refresh);
  refresh ();

  auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg};
  connect (bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect (bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  v->addWidget (bb);
  if (dlg.exec () != QDialog::Accepted) return;
  m_settings->setValue ("NBM/Rotor/Hot/On", on->isChecked ());
  m_settings->setValue ("NBM/Rotor/Hot/Side", side->currentData ().toString ());
  m_settings->setValue ("NBM/Rotor/Hot/Method", geo->isChecked () ? "km" : "ams");
  m_settings->setValue ("NBM/Rotor/Hot/Km", km->value ());
  m_settings->setValue ("NBM/Rotor/Hot/LayerKm", layer->value ());
  LOG_INFO ("Opzioni HOT salvate: " << (on->isChecked () ? "accese" : "spente") << ", lato "
            << side->currentData ().toString ().toStdString () << ", " << (geo->isChecked () ? "geometrico " : "tabella AMS ")
            << km->value () << " km, quota " << layer->value () << " km");
  if (!m_hisGrid.isEmpty ()) on_dxGridEntry_textChanged (m_hisGrid);   // etichetta Az con le opzioni nuove
  writeStatusFiles ();   // IC8TEM 16/12: «Azimut HOT nel file di stato», subito con le opzioni nuove
}

// Campi HOT del file di stato (azimut;lettera;lato), vuoti se la casella e' spenta, il modo non e' MS o manca la tratta.
// Stesso calcolo dell'etichetta Az e del rotore.
QString MainWindow::nbmHotStatusFields () const
{
  if (!m_settings->value ("NBM/Rotor/Hot/On", false).toBool () || !nbm::hot::isMsMode (m_mode) || m_hisGrid.size () < 4) return {};
  nbm::hot::Result r;
  if (!nbmHotFor (m_hisGrid, &r)) return {};
  return nbm::status_file::hotFields (nbm::hot::azInt (r.chosenAz), nbm::hot::letter (r.chosen).toLatin1 (), nbm::hot::chosenGeo (r));
}
