// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 403 (richiesta di IC8TEM del 13/12/2026): nei modi MSK144, FSK441, JT6M, JTMS e ISCAT il rotore
// puo' andare sul punto HOT A o HOT B invece che sulla direzione diretta. Casella spenta di serie; opzioni nel riquadro
// «Rotore» delle Impostazioni (voce 679; prima una finestrella a parte in Strumenti). Calcolo in widgets/NbmHotSpot.hpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Configuration.hpp"
#include "widgets/NbmAircraft.hpp"
#include "widgets/NbmHotSpot.hpp"
#include "widgets/nbm_status_file.hpp"

#include <QAction>
#include <QDateTime>
#include <QMenu>
#include <QSettings>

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
  // il DX in corso usa il lato fissato all'inizio dello sked (IC8TEM 17/12); un altro locatore (KST) si calcola adesso
  bool const ok = on && nbm::hot::isMsMode (m_mode)
    && (hisGrid == m_hisGrid ? nbmHotForDx (&r) : nbmHotFor (hisGrid, &r));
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
  // voce 679: le scelte HOT A/B stanno nel riquadro «Rotore» delle Impostazioni (prima una finestrella con le stesse chiavi)
  connect (a, &QAction::triggered, this, &MainWindow::nbmOpenRotorSettings);
  if (auto * rot = findChild<QAction *> (QStringLiteral ("nbmActRotator")))
    for (auto * w : rot->associatedWidgets ())
      if (auto * m = qobject_cast<QMenu *> (w)) {m->addAction (a); return;}
  ui->menuTools->addAction (a);
}

// Campi HOT del file di stato (azimut;lettera;lato), vuoti se la casella e' spenta, il modo non e' MS o manca la tratta.
// Stesso calcolo dell'etichetta Az e del rotore.
QString MainWindow::nbmHotStatusFields () const
{
  if (!m_settings->value ("NBM/Rotor/Hot/On", false).toBool () || !nbm::hot::isMsMode (m_mode) || m_hisGrid.size () < 4) return {};
  nbm::hot::Result r;
  if (!nbmHotForDx (&r)) return {};
  return nbm::status_file::hotFields (nbm::hot::azInt (r.chosenAz), nbm::hot::letter (r.chosen).toLatin1 (), nbm::hot::chosenGeo (r));
}

// IC8TEM 17/12 (verifica 451, punto R5-6), «No, solo a inizio sked»: per il DX in corso, con il lato Automatico, il
// lato si sceglie all'inizio dello sked e resta fino al cambio di DX (nominativo o quadrato a 4 caratteri) o delle
// opzioni HOT. A meta' sked il rotore resta fermo anche se il lato migliore cambia con l'ora: file di stato, rotore
// ed etichetta Az danno sempre la stessa lettera. Niente timer: il calcolo si fa solo quando serviva gia'.
bool MainWindow::nbmHotForDx (nbm::hot::Result * r) const
{
  if (m_hisGrid.size () < 4) return false;
  auto const o = nbmHotOptions ();
  if (!nbmHotFor (m_hisGrid, r, &o)) return false;
  auto const before = m_nbmHotSked.key;
  auto const side = nbm::hot::skedSide (m_nbmHotSked, nbm::hot::skedKey (m_hisCall, m_hisGrid), o.side, r->best);
  if (o.side == nbm::hot::Side::Auto && m_nbmHotSked.key != before)
    LOG_INFO ("HOT: inizio sked con " << m_hisCall.toStdString () << " " << m_hisGrid.toStdString () << ", lato "
              << QString {nbm::hot::letter (side)}.toStdString () << " fissato fino al cambio di DX");
  *r = nbm::hot::withChosen (*r, side);
  return true;
}
