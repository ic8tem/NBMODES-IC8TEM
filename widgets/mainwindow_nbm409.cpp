// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 409): apertura delle finestre «Telnet cluster» e «Dati aerei». Le finestre stanno in
// NbmTelnetWindow e NbmAirDataWindow; qui solo cio' che tocca MainWindow (collegamento, QSY, stato di Airscatter).
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTabWidget>
#include <QTimer>

#include "Configuration.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "widgets/NbmAircraft.hpp"
#include "widgets/NbmAircraftBand.hpp"
#include "widgets/NbmAirDataWindow.hpp"
#include "widgets/NbmCluster.hpp"
#include "widgets/NbmTelnetWindow.hpp"

void MainWindow::nbmTelnetWindow ()
{
  if (auto * w = nbm::TelnetWindow::find (this))
    {
      w->show ();
      w->raise ();
      w->activateWindow ();
      return;
    }
  if (!m_nbmCluster) return;
  auto * w = new nbm::TelnetWindow {m_nbmCluster, m_settings, this};
  // Connetti/Scollega come il pulsante della tabella DX cluster (stessa connessione, mai un secondo accesso)
  connect (w, &nbm::TelnetWindow::toggleConnection, this, [this] {
      if (m_nbmCluster->isConnected ())
        {
          m_settings->setValue ("NBM/Cluster/Connected", false);
          m_nbmCluster->disconnectFromCluster ();
        }
      else
        {
          if (m_settings->value ("NBM/Cluster/Server").toString ().isEmpty ()) {nbmClusterSettings (); return;}
          m_settings->setValue ("NBM/Cluster/Connected", true);
          nbmApplyClusterSettings ();
          m_nbmCluster->connectToCluster ();
        }
    });
  // voce 839: le impostazioni del cluster stanno in questa finestra; il nominativo e' quello del profilo in uso (voce 792)
  w->setMyCall ([this] {return m_config.my_callsign ();});
  connect (w, &nbm::TelnetWindow::settingsSaved, this, &MainWindow::nbmApplyClusterSettings);
  // doppio clic su una riga «DX de»: QSY e nominativo, mai la TX (scelta del bozzetto approvato il 14/12)
  // IC8TEM-Claude (17/12, voce 459, IC8TEM: «Cambia e spegni TX»): con la TX armata Abilita TX si spegne (nbmSpotQsy);
  // con un messaggio in aria anche nominativo e messaggi aspettano la fine del periodo (prima cambiavano in aria)
  connect (w, &nbm::TelnetWindow::spotActivated, this, [this] (nbm::ClusterSpot const& s) {
      LOG_INFO ("Telnet cluster: QSY " << s.kHz << " kHz su " << s.dx);
      if (nbmSpotOtherMode (QStringLiteral ("Telnet cluster"), s.kHz, s.dx, s.grid, s.mode ())) return;   // voce 765
      nbmSpotQsy (QStringLiteral ("Telnet cluster"), s.dx + QStringLiteral (" ") + QString::number (s.kHz, 'f', 1)
                  + QStringLiteral (" kHz"), [this, s] {
          int audio = 0;
          auto const dial = nbmSpotDial (s.kHz, s.mode (), audio);   // voce 766: in FT8 e FT4 dial di lavoro e nota
          if (!requestNominalFrequencyChange (dial, FrequencyRequestOrigin::User))
            {
              LOG_INFO ("Telnet cluster: QSY verso " << s.dx << " rifiutato, nominativo non cambiato");
              return;
            }
          if (audio > 0) ui->RxFreqSpinBox->setValue (audio);
          ui->dxCallEntry->setText (s.dx);
          if (!s.grid.isEmpty ()) ui->dxGridEntry->setText (s.grid);
          genStdMsgs (m_rpt);
        });
    });
  LOG_INFO ("Telnet cluster: finestra aperta");
  w->show ();
  // prova a vista (solo NBM_TEST_GUI): NBM_TELNET_DEMO=127.0.0.1:porta di un cluster finto, NBM_TELNET_GRAB=<png>
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_TELNET_DEMO"))
    {
      auto s = m_nbmCluster->settings ();
      s.server = qEnvironmentVariable ("NBM_TELNET_DEMO");
      s.backup.clear ();
      s.useBackup = false;
      s.password.clear ();
      if (s.callsign.isEmpty ()) s.callsign = QStringLiteral ("IZ0TST");
      m_nbmCluster->setSettings (s);
      m_nbmCluster->connectToCluster ();
      if (qEnvironmentVariableIsSet ("NBM_TELNET_GRAB"))
        QTimer::singleShot (9000, w, [w] {w->grab ().save (qEnvironmentVariable ("NBM_TELNET_GRAB"));});
    }
}

// IC8TEM-Claude (29/12, voce 839, IC8FAX: «unisci la finestra di impostazioni del cluster a quella del telnet visibile»): la
// voce di menu «Impostazioni DX cluster…» e i pulsanti di prima aprono la finestra Telnet col riquadro delle impostazioni
void MainWindow::nbmClusterSettings ()
{
  nbmTelnetWindow ();
  auto * w = nbm::TelnetWindow::find (this);
  if (!w) return;
  w->showSettings (true);
  // voce 105: foto di prova, come NBM_FILTER_GRAB
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CLUSTER_GRAB"))
    QTimer::singleShot (1500, w, [w] {w->grab ().save (qEnvironmentVariable ("NBM_CLUSTER_GRAB")); w->close ();});
}

void MainWindow::nbmAirDataWindow ()
{
  if (auto * w = nbm::AirDataWindow::find (this))
    {
      w->show ();
      w->raise ();
      w->activateWindow ();
      return;
    }
  auto * w = new nbm::AirDataWindow {m_settings, this};
  // perche' non c'e' scambio: stesse condizioni di nbmAircraftPoll (riletta ogni 5 s solo a finestra aperta)
  w->setStatusProvider ([this] {
      if (!m_settings->value ("NBM/AS/On", false).toBool ())
        return nbm::AirDataWindow::tr ("Aircraft scatter is off (Accessories › Aircraft scatter): no exchange.");
      // voce 603: dai 2 m in su (prima da 50 MHz) e mai su QO-100
      auto const band = nbm::aircraftBand (qint64 (m_operatingFrequency.rx ()), nbmCrossbandEngaged () ? &m_nbmXband : nullptr);
      if (band == nbm::AircraftBand::Below2m)
        return nbm::AirDataWindow::tr ("Aircraft scatter works from 144 MHz up: no exchange on this band.");
      if (band == nbm::AircraftBand::Qo100)
        return nbm::AirDataWindow::tr ("Aircraft scatter is paused on QO-100: no exchange.");
      if (!nbm::GeoPoint::fromLocator (m_config.my_grid ()).valid)
        return nbm::AirDataWindow::tr ("My locator is missing (Settings): no exchange.");
      if (!nbm::GeoPoint::fromLocator (ui->dxGridEntry->text ()).valid)
        return nbm::AirDataWindow::tr ("DX locator missing: no exchange until a DX locator is entered.");
      auto const vrs = nbm::airdata::vrsAccess (m_settings);
      return vrs.ready () ? nbm::AirDataWindow::tr ("Exchange every 30 s. Order: adsb.fi, then VHF e Superiori, then OpenSky.")
                          : nbm::AirDataWindow::tr ("Exchange every 30 s. Order: adsb.fi, then OpenSky.");
    });
  LOG_INFO ("Dati aerei: finestra aperta");
  w->show ();
  // prova a vista (solo NBM_TEST_GUI): NBM_AIRDATA_DEMO=<cartella con airplanes.json, opensky.json, vrs.json, token.json>,
  // NBM_AIRDATA_GRAB=<png> (con _testo.png e _richiesta.png per le altre due schede). Nessuna rete.
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_AIRDATA_DEMO"))
    {
      QDir const dir {qEnvironmentVariable ("NBM_AIRDATA_DEMO")};
      struct F {char const * file; nbm::airdata::Service s; char const * req;};
      for (auto const& f : {F {"token.json", nbm::airdata::Service::OpenSkyToken, "POST https://auth.opensky-network.org/auth/realms/opensky-network/protocol/openid-connect/token"},
                            F {"opensky.json", nbm::airdata::Service::OpenSky, "GET https://opensky-network.org/api/states/all?lamin=39.5&lomin=10.0&lamax=45.0&lomax=17.0"},
                            F {"vrs.json", nbm::airdata::Service::Vrs, "GET http://vrs.example.invalid:8080/VirtualRadar/AircraftList.json?fNBnd=45.000&fSBnd=39.500&fWBnd=10.000&fEBnd=17.000"},
                            F {"airplanes.json", nbm::airdata::Service::AdsbFi, "GET https://opendata.adsb.fi/api/v3/lat/42.2/lon/13.3/dist/200"}})
        {
          QFile file {dir.filePath (f.file)};
          if (!file.open (QIODevice::ReadOnly)) continue;
          nbm::AirExchange x;
          x.utc = QDateTime::currentDateTimeUtc ();
          x.service = f.s;
          x.request = f.req;
          x.headers << QStringLiteral ("User-Agent: NBMODES-IC8TEM/prova");
          auto const h = nbm::AirDataWindow::tr ("(hidden)");
          if (f.s != nbm::airdata::Service::AdsbFi) x.headers << nbm::airdata::headerLine ("Authorization", "x", h);
          x.http = 200;
          x.ms = 180;
          x.body = file.readAll ();
          x.bytes = x.body.size ();
          if (f.s == nbm::airdata::Service::OpenSkyToken)
            {
              x.sentBody = nbm::airdata::hideFormSecrets (QStringLiteral ("grant_type=client_credentials&client_id=a&client_secret=b"), h);
              x.body = nbm::airdata::hideJsonSecrets (QString::fromUtf8 (x.body), h).toUtf8 ();
            }
          if (f.s == nbm::airdata::Service::OpenSky) x.limit = QStringLiteral ("3988");
          w->add (x);
        }
      if (qEnvironmentVariableIsSet ("NBM_AIRDATA_GRAB"))
        {
          auto const png = qEnvironmentVariable ("NBM_AIRDATA_GRAB");
          auto * tabs = w->findChild<QTabWidget *> ();
          QTimer::singleShot (6000, w, [w, png] {w->grab ().save (png);});
          QTimer::singleShot (7000, w, [w, tabs, png] {
              if (tabs) tabs->setCurrentIndex (1);
              QTimer::singleShot (500, w, [w, png] {w->grab ().save (QString {png}.replace (".png", "_testo.png"));});
            });
          QTimer::singleShot (8500, w, [w, tabs, png] {
              if (tabs) tabs->setCurrentIndex (2);
              QTimer::singleShot (500, w, [w, png] {w->grab ().save (QString {png}.replace (".png", "_richiesta.png"));});
            });
        }
    }
}
