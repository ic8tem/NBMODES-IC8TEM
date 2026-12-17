// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM 1.1.1 (bozzetto approvato il 2/12 10:56): collega le 5 nuove funzioni con interfaccia.
//   N7 chi mi sente (PSK Reporter), N8 avviso tropo/Es, R12 rotore (rotctld), L7 invio log a QRZ/Club Log,
//   U8 profili di stazione. Tutto si accende dai menu; niente rete finche' non lo accende l'utente.
#include "mainwindow.h"
#include "NbmMenuTips.hpp"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmWhoHearsMe.hpp"
#include "widgets/NbmTropoAlert.hpp"
#include "widgets/NbmRotator.hpp"
#include "widgets/NbmStationWindow.hpp"
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmWavelogQueue.hpp"
#include "widgets/NbmKeychain.hpp"
#include "Configuration.hpp"
#include "MultiSettings.hpp"
#include "models/Bands.hpp"
#include "Radio.hpp"
#include "qt_helpers.hpp"
#include <QAction>
#include <QCursor>
#include <QCheckBox>
#include <QDateTime>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QComboBox>
#include <QToolButton>

extern "C" void azdist_ (char * MyGrid, char * HisGrid, double * utch, int * nAz, int * nEl,
                         int * nDmiles, int * nDkm, int * nHotAz, int * nHotABetter,
                         fortran_charlen_t, fortran_charlen_t);

// distanza (km) e azimut dalla mia stazione al locatore dato; false se manca un locatore
bool MainWindow::nbmGridDistAz (QString const& hisGrid, int * km, int * az) const
{
  auto const my = m_config.my_grid ().left (6);
  auto const his = hisGrid.left (6);
  if (my.size () < 4 || his.size () < 4) return false;
  double utch = 0.0;
  int nAz = 0, nEl = 0, nDmiles = 0, nDkm = 0, nHotAz = 0, nHotABetter = 0;
  azdist_ (const_cast<char *> ((my + "      ").left (6).toLatin1 ().constData ()),
           const_cast<char *> ((his + "      ").left (6).toLatin1 ().constData ()), &utch,
           &nAz, &nEl, &nDmiles, &nDkm, &nHotAz, &nHotABetter, (fortran_charlen_t) 6, (fortran_charlen_t) 6);
  if (km) *km = nDkm;
  if (az) *az = nAz;
  return nDkm > 0;
}

void MainWindow::nbmSetupNewFeatures ()
{
  nbmHoundAutoSetup ();   // IC8TEM-Claude (9/12, voce 7): Hound automatico
  auto menu_of = [this] (QAction * a) -> QMenu * {
      for (auto * m : menuBar ()->findChildren<QMenu *> ())
        if (m->actions ().contains (a)) return m;
      return nullptr;
    };

  // ---- N7: chi mi sente (PSK Reporter) ----
  m_nbmWho = new nbm::WhoHearsMe {&m_network_manager, this};
  m_nbmWho->countryOf = [this] (QString const& call) {
      return m_logBook.countries ()->lookup (call).identity (AD1CCty::EntityView::DXCC).abbreviated_name;
    };
  m_nbmWho->distance = [this] (QString const& grid, int * km, int * az) {return nbmGridDistAz (grid, km, az);};
  m_nbmWho->bandOf = [this] (qint64 hz) {return m_config.bands ()->find (hz);};
  {
    auto * a = new QAction {tr ("Who hears me (PSK Reporter)…"), this};
    a->setObjectName (QStringLiteral ("nbmActWhoHearsMe"));   // IC8TEM-Claude (5/12, menu ad albero)
    a->setToolTip (tr ("Countries that received me in the last 30 minutes, by band: stations, max distance, mean SNR, direction. Reads PSK Reporter."));
    connect (a, &QAction::triggered, this, [this] {nbmWhoHearsMeWindow ();});
    if (auto * m = menu_of (ui->actionAstronomical_data)) {m->addSeparator (); m->addAction (a);}
    else menuBar ()->addAction (a);
  }

  // ---- N8: avviso tropo / Es (dalle sole decodifiche) ----
  m_nbmTropo = new nbm::TropoAlert {};

  // ---- R12: rotore (rotctld di Hamlib) ----
  m_nbmRotator = new nbm::Rotator {this};
  {
    // protocollo: "pst" = PstRotator UDP (predefinito per la stazione IC8TEM), "rotctld" = Hamlib TCP
    bool const pst = m_settings->value ("NBM/Rotor/Proto", "pst").toString () != "rotctld";
    m_nbmRotator->setProtocol (pst ? nbm::Rotator::PstRotatorUdp : nbm::Rotator::Rotctld);
    auto const host = m_settings->value ("NBM/Rotor/Host", "127.0.0.1").toString ();
    auto const port = quint16 (m_settings->value ("NBM/Rotor/Port", pst ? 12040 : 4533).toUInt ());
    m_nbmRotator->setServer (host, port);
  }
  connect (m_nbmRotator.data (), &nbm::Rotator::position, this, [this] (int az) {m_nbmRotorAz = az;});
  {
    auto * a = new QAction {tr ("Rotator (rotctld)…"), this};
    a->setObjectName (QStringLiteral ("nbmActRotator"));   // IC8TEM-Claude (5/12, menu ad albero)
    a->setToolTip (tr ("Click a decode to turn the antenna to its azimuth (Hamlib rotctld). Set the server here."));
    connect (a, &QAction::triggered, this, [this] {
        bool ok = false;
        // IC8TEM-Claude (16/12, voce 428): prima si sceglie il protocollo (di serie PstRotator, porta 12040); prima
        // la finestrella chiedeva solo l'indirizzo «rotctld» con la porta 4533 anche per PstRotator
        QStringList const protos {tr ("PstRotator (UDP)"), tr ("Hamlib rotctld (TCP)")};
        bool const wasPst = m_nbmRotator->protocol () == nbm::Rotator::PstRotatorUdp;
        auto const proto = QInputDialog::getItem (this, tr ("Rotator (rotctld)"), tr ("Protocol:"), protos, wasPst ? 0 : 1, false, &ok);
        if (!ok) return;
        bool const pst = proto == protos.first ();
        QString const defPort = pst ? QStringLiteral ("12040") : QStringLiteral ("4533");
        auto const cur = m_settings->value ("NBM/Rotor/Host", "127.0.0.1").toString () + ":"
          + (pst == wasPst ? m_settings->value ("NBM/Rotor/Port", defPort).toString () : defPort);
        auto const text = QInputDialog::getText (this, tr ("Rotator (rotctld)"),
          tr ("Rotator address (host:port), empty to turn the rotator off:"), QLineEdit::Normal, cur, &ok);
        if (!ok) return;
        if (text.trimmed ().isEmpty ()) {m_settings->setValue ("NBM/Rotor/On", false); showStatusMessage (tr ("Rotator off")); return;}
        auto const parts = text.split (':');
        m_settings->setValue ("NBM/Rotor/Proto", pst ? QStringLiteral ("pst") : QStringLiteral ("rotctld"));
        m_nbmRotator->setProtocol (pst ? nbm::Rotator::PstRotatorUdp : nbm::Rotator::Rotctld);
        m_settings->setValue ("NBM/Rotor/Host", parts.value (0).trimmed ());
        m_settings->setValue ("NBM/Rotor/Port", parts.value (1, defPort).toUInt ());
        m_settings->setValue ("NBM/Rotor/On", true);
        m_nbmRotator->setServer (parts.value (0).trimmed (), quint16 (parts.value (1, defPort).toUInt ()));
        m_nbmRotator->poll ();
        showStatusMessage (tr ("Rotator: %1").arg (text.trimmed ()));
      });
    if (auto * m = menu_of (ui->actionAstronomical_data)) m->addAction (a);
  }
  nbmSetupMsHot ();   // voce 403: HOT A/B al rotore nei modi MS, subito dopo la voce del rotore
  // IC8TEM-Claude (16/12, voce 428, IZ0JNY): Strumenti › Stazione… (rotore e wattmetro in una finestra). Creata qui,
  // prima di nbmBuildMainMenu (), cosi' entra nel menu ☰; la finestra nasce solo al primo clic
  {
    auto * a = new QAction {tr ("Station (rotator, power, SWR)…"), this};
    a->setObjectName (QStringLiteral ("nbmActStation"));
    a->setToolTip (tr ("One window for the rotator and the power, SWR and ALC read from the radio."));
    connect (a, &QAction::triggered, this, &MainWindow::nbmStationOpen);
    if (auto * m = menu_of (ui->actionAstronomical_data)) m->addAction (a);
  }
  connect (m_nbmRotator.data (), &nbm::Rotator::position, this, [this] (int az) {
      if (m_nbmStationWin && m_nbmStationWin->isVisible ())
        {
          m_nbmStationWin->setRotorPosition (az);
          m_nbmStationWin->clearRotorFailed ();
        }
    });
  connect (m_nbmRotator.data (), &nbm::Rotator::failed, this, [this] (QString why) {
      if (m_nbmStationWin && m_nbmStationWin->isVisible ()) m_nbmStationWin->setRotorFailed (why);
    });
  // prova (solo NBM_TEST_GUI): NBM_STATION_GRAB=<png> apre la finestra e la fotografa; con NBM_STATION_DEMO=1 mostra
  // valori d'esempio (rotore acceso, DX, 62 W) invece di quelli della radio di prova
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_STATION_GRAB"))
    QTimer::singleShot (9000, this, [this] {
        nbmStationOpen ();
        if (qEnvironmentVariable ("NBM_STATION_DEMO") == QLatin1String {"1"})
          {
            disconnect (m_nbmStationWin.data (), &nbm::StationWindow::refresh, this, nullptr);
            m_nbmStationWin->setRotor (true, QStringLiteral ("PstRotator UDP 127.0.0.1:12040"));
            m_nbmStationWin->setRotorPosition (47);
            m_nbmStationWin->setDx (QStringLiteral ("IK7FPV"), 52);
            m_nbmStationWin->setMeters (true, true, 62000, 130, 300);
            m_nbmStationWin->adjustSize ();
          }
        QTimer::singleShot (1500, this, [this] {
            if (!m_nbmStationWin) return;
            bool const ok = m_nbmStationWin->grab ().save (qEnvironmentVariable ("NBM_STATION_GRAB"));
            LOG_INFO ("Stazione: foto di prova " << (ok ? "salvata" : "NON salvata"));
          });
      });

  // ---- L7: invio del log a QRZ Logbook e Club Log ----
  {
    QDir data {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
    m_nbmLogUpload = new nbm::LogUpload {&m_network_manager, data.absoluteFilePath ("uploads-in-coda.adi"), this};
    m_nbmLogUpload->setMyCall (m_config.my_callsign ());
    m_nbmLogUpload->setEnabled (nbm::LogUpload::Service::Qrz, m_settings->value ("NBM/Upload/Qrz", false).toBool ());
    m_nbmLogUpload->setEnabled (nbm::LogUpload::Service::ClubLog, m_settings->value ("NBM/Upload/ClubLog", false).toBool ());
    connect (m_nbmLogUpload.data (), &nbm::LogUpload::result, this, [this] (QString s, bool ok, QString d) {
        showStatusMessage (tr ("Log upload %1: %2").arg (s, ok ? tr ("ok") : tr ("failed — %1").arg (d)));
      });
    // IC8TEM-Claude (10/12, voce 152, idea di IK2JUB): credenziali rifiutate o servizio che chiede di fermarsi:
    // un solo avviso, non modale (si puo' essere in aria), e nessun altro tentativo fino a credenziali nuove
    connect (m_nbmLogUpload.data (), &nbm::LogUpload::stopped, this, [this] (QString s, QString d) {
        auto const text = tr ("Automatic upload to %1 stopped: %2.\n\nThe QSOs stay in the queue and are sent when the "
                              "credentials change (turn the upload option off and on again to enter them) or at the next start.")
                            .arg (s, d);
        showStatusWarning (tr ("Log upload %1 stopped: %2").arg (s, d));
        auto * box = new QMessageBox {QMessageBox::Warning, tr ("Log upload"), text, QMessageBox::Ok, this};
        box->setAttribute (Qt::WA_DeleteOnClose);
        box->setModal (false);
        box->show ();
      });
    auto askKey = [this] (QString const& service, QString const& account, QString const& prompt) {
        bool ok = false;
        auto const v = QInputDialog::getText (this, tr ("Credentials (system keychain)"), prompt,
                                              QLineEdit::Password, QString {}, &ok);
        if (ok && !v.isEmpty ())
          {
            if (nbm::keychain::available ()) nbm::keychain::store (service, account, v);
            else showStatusMessage (tr ("No system keychain: the credential lasts only for this session"));
          }
      };
    auto * sub = new QMenu {tr ("Log upload (QRZ, Club Log)"), this};
    sub->setObjectName (QStringLiteral ("nbmMenuLogUpload"));   // IC8TEM-Claude (5/12, menu ad albero)
    auto * qrz = new QAction {tr ("Upload each QSO to QRZ Logbook"), this};
    qrz->setObjectName (QStringLiteral ("nbmActUploadQrz"));
    qrz->setCheckable (true);
    qrz->setChecked (m_settings->value ("NBM/Upload/Qrz", false).toBool ());
    connect (qrz, &QAction::toggled, this, [this, askKey] (bool on) {
        m_settings->setValue ("NBM/Upload/Qrz", on);
        // IC8TEM-Claude (10/12, voce 152): la chiave si chiede anche quando QRZ l'ha rifiutata, e prima di accendere
        // (accendere fa partire la coda: senza chiave sarebbe subito un avviso «credenziali mancanti»)
        if (on && (m_nbmLogUpload->credentialsRefused (nbm::LogUpload::Service::Qrz)
                   || nbm::keychain::load (nbm::LogUpload::service (nbm::LogUpload::Service::Qrz), "api-key").isEmpty ()))
          askKey (nbm::LogUpload::service (nbm::LogUpload::Service::Qrz), "api-key", tr ("QRZ Logbook API key:"));
        m_nbmLogUpload->setEnabled (nbm::LogUpload::Service::Qrz, on);
      });
    sub->addAction (qrz);
    auto * club = new QAction {tr ("Upload each QSO to Club Log"), this};
    club->setObjectName (QStringLiteral ("nbmActUploadClubLog"));
    club->setCheckable (true);
    club->setChecked (m_settings->value ("NBM/Upload/ClubLog", false).toBool ());
    connect (club, &QAction::toggled, this, [this, askKey] (bool on) {
        m_settings->setValue ("NBM/Upload/ClubLog", on);
        auto const svc = nbm::LogUpload::service (nbm::LogUpload::Service::ClubLog);
        // IC8TEM-Claude (10/12, voce 152): credenziali richieste anche dopo un rifiuto di Club Log (403), prima di
        // accendere; l'e-mail gia' salvata si ripropone
        if (on && (m_nbmLogUpload->credentialsRefused (nbm::LogUpload::Service::ClubLog)
                   || nbm::keychain::load (svc, "email").isEmpty ()))
          {
            bool ok = false;
            auto const email = QInputDialog::getText (this, tr ("Club Log"), tr ("Club Log e-mail:"), QLineEdit::Normal,
                                                      nbm::keychain::load (svc, "email"), &ok);
            if (ok && !email.isEmpty () && nbm::keychain::available ()) nbm::keychain::store (svc, "email", email);
            askKey (svc, "password", tr ("Club Log password:"));
            askKey (svc, "api-key", tr ("Club Log application API key:"));
          }
        m_nbmLogUpload->setEnabled (nbm::LogUpload::Service::ClubLog, on);
      });
    sub->addAction (club);
    if (auto * m = menu_of (ui->actionAstronomical_data)) m->addMenu (sub);
  }

  // ---- IC8TEM-Claude (10/12, voce 203, idea da wavelog/WaveLogGate): QSO a Wavelog/Cloudlog in coda ----
  // L'invio resta quello di Impostazioni > Rapporti > Cloudlog/Wavelog (URL, chiave API, profilo di stazione,
  // pulsante Test). Qui: coda persistente wavelog-in-coda.adi, un QSO alla volta, nuovo tentativo a tempo, e
  // niente finestra modale a ogni errore. La chiave non compare mai nei messaggi (nbm::wavelog::redact).
  {
    QDir data {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
    m_cloudlog.setUploadWarningsShown (false);
    m_nbmWavelogQueue = new nbm::wavelog::Queue {&m_cloudlog, &m_config, [this] {return m_config.cloudlog_enabled ();},
                                                 data.absoluteFilePath ("wavelog-in-coda.adi"), this};
    connect (m_nbmWavelogQueue.data (), &nbm::wavelog::Queue::status, this, [this] (bool ok, QString msg, int left) {
        if (ok)
          {
            nbmNetOk (QStringLiteral ("Wavelog"));
            LOG_INFO ("WAVELOG: QSO inviato, in coda " << left);
            if (left > 0) showStatusMessage (tr ("Wavelog: QSO sent, %1 still queued").arg (left));
          }
        else
          {
            nbmNetProblem (QStringLiteral ("Wavelog"), msg);
            LOG_WARN ("WAVELOG: invio non riuscito, in coda " << left << ": " << msg.toStdString ());
            showStatusMessage (tr ("Wavelog: upload failed, %1 QSO queued — %2").arg (left).arg (msg));
          }
      });
    if (m_nbmWavelogQueue->pending () > 0)
      {
        LOG_INFO ("WAVELOG: " << m_nbmWavelogQueue->pending () << " QSO in coda dalla sessione precedente");
        QTimer::singleShot (20000, m_nbmWavelogQueue.data (), &nbm::wavelog::Queue::pump);
      }
  }

  // ---- U8: profili di stazione a un clic ----
  // Ogni profilo e' una Configurazione di WSJT-X (radio, audio, tutto). Lo switch usa
  // MultiSettings::select_configuration, cioe' lo stesso meccanismo sicuro del menu
  // "Configurazioni": qui non tocchiamo mai radio o audio, cambiamo solo profilo con un clic.
  {
    auto * menu = menuBar ()->addMenu (tr ("&Profiles"));
    menu->setObjectName (QStringLiteral ("nbmMenuProfiles"));   // IC8TEM-Claude (5/12, menu ad albero)
    menu->setToolTipsVisible (true);
    connect (menu, &QMenu::aboutToShow, this, [this, menu] {
        menu->clear ();
        // IC8TEM-Claude (13/12, foto 1024x768 della vista JTDX della -13dic-d): il pulsante «▾» dei sottoprofili nella barra
        // dei menu tagliava ancora «Apri spettro» e «Apri display MS». I sottoprofili (nominativo e locatore) stanno qui in
        // testa al menu Profili, in tutte le viste; il pulsante resta nascosto. Azioni nuove che richiamano quelle del «▾»
        // (che nbmProfRebuild ricrea), cosi' clear () qui non tocca le sue
        if (m_nbmProfBtn && m_nbmProfBtn->menu () && !m_nbmProfBtn->menu ()->actions ().isEmpty ())
          {
            menu->addSection (tr ("Callsign sub-profiles"));
            for (auto * src : m_nbmProfBtn->menu ()->actions ())
              {
                if (src->isSeparator ()) {menu->addSeparator (); continue;}
                auto * a = menu->addAction (src->text ());
                a->setObjectName (src->objectName ());   // voce 412: stesso fumetto della voce copiata
                a->setCheckable (src->isCheckable ());
                a->setChecked (src->isChecked ());
                connect (a, &QAction::triggered, src, &QAction::trigger);
              }
            menu->addSection (tr ("Configurations (radio, audio, everything)"));
          }
        // nomi come memorizzati nell'INI (ampersand gia' in forma escaped: vanno bene
        // sia per il confronto sia come testo del menu, dove '&&' e' un '&' letterale)
        QString current = m_multi_settings->configuration_name ();
        QStringList others;
        {
          QSettings probe {m_multi_settings->settings ()->fileName (), QSettings::IniFormat};
          probe.beginGroup ("MultiSettings");
          if (current.isEmpty ()) current = probe.value ("CurrentName", tr ("Default")).toString ();
          others = probe.childGroups ();
          probe.endGroup ();
        }
        QStringList all;
        all << current;
        for (auto const& n : others) if (n != current && !all.contains (n)) all << n;
        all.sort (Qt::CaseInsensitive);
        for (auto const& name : all)
          {
            auto * a = menu->addAction (name);
            a->setObjectName (QStringLiteral ("nbmActConfigSwitch"));   // voce 412
            a->setCheckable (true);
            bool const isCur = (name == current);
            a->setChecked (isCur);
            a->setEnabled (!isCur);          // il profilo attivo non e' cliccabile
            if (!isCur)
              connect (a, &QAction::triggered, this, [this, name] {
                  // lo stesso switch del menu Configurazioni: chiude e riapre con radio/audio del profilo
                  m_multi_settings->select_configuration (name);
                });
          }
        if (all.size () < 2)
          {
            menu->addSeparator ();
            auto * hint = menu->addAction (tr ("Create more profiles from Configurations…"));
            hint->setObjectName (QStringLiteral ("nbmActProfMore"));   // voce 412
            connect (hint, &QAction::triggered, this, [this] {ui->menuConfig->exec (QCursor::pos ());});
          }
        else
          {
            menu->addSeparator ();
            auto * manage = nbm::named (menu->addAction (tr ("Manage profiles (Configurations)…")), "nbmActProfManage");
            connect (manage, &QAction::triggered, this, [this] {ui->menuConfig->exec (QCursor::pos ());});
          }
      });
  }

  LOG_INFO ("Funzioni nuove 1.1.1 collegate: N7 chi mi sente, N8 tropo/Es, R12 rotore, L7 invio log, U8 profili");
}

// chiamata dal percorso delle decodifiche FT8/FT4: alimenta l'avviso tropo/Es con le stazioni sentite
void MainWindow::nbmTropoObserve (QString const& call, QString const& grid, QString const& band, int snr)
{
  if (!m_nbmTropo || grid.size () < 4) return;
  int km = 0, az = 0;
  if (!nbmGridDistAz (grid, &km, &az)) return;
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  m_nbmTropo->observe (band, call, grid, km, az, snr, now);
  auto const a = m_nbmTropo->check (band, now);
  if (!a.band.isEmpty ())
    {
      QStringList st;
      for (auto const& h : a.stations) st << QString {"%1 %2 km %3 dB"}.arg (h.call).arg (h.km).arg (h.snr);
      auto const msg = tr ("%1 opening to %2° on %3: %4").arg (a.kind.toUpper (), QString::number (a.az), a.band, st.join (", "));
      LOG_INFO ("APERTURA " << msg.toStdString ());
      showStatusMessage (msg);
    }
}

// finestra N7: tabella di chi mi sente, aggiornata ogni 5 minuti
// IC8TEM-Claude (16/12, voce 428, IZ0JNY): finestra «Stazione». Nasce al primo clic; a finestra chiusa non c'e'
// nessun timer e nbmStationFeed () esce subito (solo il controllo del puntatore)
void MainWindow::nbmStationOpen ()
{
  if (!m_nbmStationWin)
    {
      m_nbmStationWin = new nbm::StationWindow {this};
      // riquadro del rotore gia' giusto prima di rimettere la grandezza salvata (altrimenti il primo refresh la cambia)
      m_nbmStationWin->setRotor (m_settings->value ("NBM/Rotor/On", false).toBool (), {});
      m_nbmStationWin->restoreGeometry (m_settings->value ("NBM/Station/Geometry").toByteArray ());
      connect (m_nbmStationWin.data (), &nbm::StationWindow::refresh, this, &MainWindow::nbmStationRefresh);
      connect (m_nbmStationWin.data (), &nbm::StationWindow::hidden, this, [this] {
          m_settings->setValue ("NBM/Station/Geometry", m_nbmStationWin->saveGeometry ());
        });
      connect (m_nbmStationWin.data (), &nbm::StationWindow::turnRequested, this, [this] (int az) {
          if (!m_settings->value ("NBM/Rotor/On", false).toBool ()) return;
          m_nbmRotator->turnTo (az);
        });
      connect (m_nbmStationWin.data (), &nbm::StationWindow::stopRequested, this, [this] {
          if (m_settings->value ("NBM/Rotor/On", false).toBool ()) m_nbmRotator->stop ();
        });
      connect (m_nbmStationWin.data (), &nbm::StationWindow::rotorSettingsRequested, this, [this] {
          if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActRotator"))) a->trigger ();
          nbmStationRefresh ();
        });
    }
  m_nbmStationWin->show ();
  m_nbmStationWin->raise ();
  m_nbmStationWin->activateWindow ();
}

void MainWindow::nbmStationRefresh ()
{
  if (!m_nbmStationWin || !m_nbmStationWin->isVisible () || m_nbmStationWin->isMinimized ()) return;
  bool const on = m_settings->value ("NBM/Rotor/On", false).toBool ();
  bool const pst = m_nbmRotator->protocol () == nbm::Rotator::PstRotatorUdp;
  auto const host = m_settings->value ("NBM/Rotor/Host", "127.0.0.1").toString ();
  auto const port = m_settings->value ("NBM/Rotor/Port", pst ? 12040 : 4533).toString ();
  m_nbmStationWin->setRotor (on, QStringLiteral ("%1 %2:%3").arg (pst ? QStringLiteral ("PstRotator UDP") : QStringLiteral ("rotctld"), host, port));
  if (on)
    {
      // PstRotator via UDP non risponde: si mostra l'ultimo azimut mandato. rotctld si interroga ogni 2 s
      if (pst) m_nbmStationWin->setRotorPosition (m_nbmRotator->lastAzimuth ());
      else if (++m_nbmStationTicks % 2 == 0) m_nbmRotator->poll ();
    }
  int az = -1;
  if (m_hisCall.isEmpty () || m_hisGrid.isEmpty () || !nbmGridDistAz (m_hisGrid, nullptr, &az)) az = -1;
  m_nbmStationWin->setDx (m_hisCall, az);
  nbmStationFeed (m_rigState);   // anche in RX, per pulire le barre
}

void MainWindow::nbmStationFeed (Transceiver::TransceiverState const& s)
{
  if (!m_nbmStationWin || !m_nbmStationWin->isVisible () || m_nbmStationWin->isMinimized ()) return;
  bool const tx = s.online () && (s.ptt () || m_transmitting || m_tune);
  m_nbmStationWin->setMeters (m_config.PWR_and_SWR (), tx, s.power (), s.swr (), s.alc ());
}

void MainWindow::nbmWhoHearsMeWindow ()
{
  if (!m_nbmWho) return;
  if (!m_nbmWhoWin)
    {
      m_nbmWhoWin = new QWidget {this, Qt::Window};
      m_nbmWhoWin->setProperty ("nbmWindow", true);   // IC8TEM-Claude (6/12): sfondo del tema (vedi NbmTheme)
      m_nbmWhoWin->setAttribute (Qt::WA_StyledBackground);
      m_nbmWhoWin->setWindowTitle (tr ("Who hears me (PSK Reporter)"));
      m_nbmWhoWin->resize (560, 420);
      auto * v = new QVBoxLayout {m_nbmWhoWin};
      auto * bandBox = new QComboBox {m_nbmWhoWin};
      bandBox->setObjectName ("nbmWhoBand");
      auto * status = new QLabel {m_nbmWhoWin};
      status->setObjectName ("nbmWhoStatus");
      auto * table = new QTableWidget {0, 5, m_nbmWhoWin};
      table->setObjectName ("nbmWhoTable");
      table->setHorizontalHeaderLabels ({tr ("Country"), tr ("Stations"), tr ("Max distance"), tr ("Mean SNR"), tr ("Azimuth")});
      table->horizontalHeader ()->setStretchLastSection (true);
      table->setEditTriggers (QAbstractItemView::NoEditTriggers);
      v->addWidget (bandBox);
      v->addWidget (table);
      v->addWidget (status);
      auto refresh = [this, table, bandBox, status] {
          auto const band = bandBox->currentText ();
          auto const rows = m_nbmWho->rows (band == tr ("all bands") ? QString {} : band);
          table->setRowCount (rows.size ());
          for (int i = 0; i < rows.size (); ++i)
            {
              auto const& r = rows[i];
              table->setItem (i, 0, new QTableWidgetItem {r.country});
              table->setItem (i, 1, new QTableWidgetItem {QString::number (r.stations)});
              table->setItem (i, 2, new QTableWidgetItem {r.maxKm ? QString {"%1 km"}.arg (r.maxKm) : QString {"-"}});
              table->setItem (i, 3, new QTableWidgetItem {QString::number (int (r.snrMean))});
              table->setItem (i, 4, new QTableWidgetItem {r.maxKm ? QString {"%1°"}.arg (r.az) : QString {"-"}});
            }
          status->setText (m_nbmWho->updated ().isValid ()
            ? tr ("Updated %1 UTC").arg (m_nbmWho->updated ().toString ("hh:mm")) : tr ("Waiting for PSK Reporter…"));
        };
      connect (m_nbmWho.data (), &nbm::WhoHearsMe::changed, m_nbmWhoWin, [this, bandBox, refresh] {
          auto const cur = bandBox->currentText ();
          QSignalBlocker b {bandBox};
          bandBox->clear ();
          bandBox->addItem (tr ("all bands"));
          bandBox->addItems (m_nbmWho->bands ());
          int const idx = bandBox->findText (cur);
          if (idx >= 0) bandBox->setCurrentIndex (idx);
          refresh ();
        });
      connect (bandBox, &QComboBox::currentTextChanged, m_nbmWhoWin, [refresh] (QString const&) {refresh ();});
      auto * timer = new QTimer {m_nbmWhoWin};
      connect (timer, &QTimer::timeout, m_nbmWhoWin, [this] {m_nbmWho->fetch (m_config.my_callsign ());});
      timer->start (5 * 60 * 1000);
    }
  m_nbmWhoWin->show ();
  m_nbmWhoWin->raise ();
  m_nbmWho->fetch (m_config.my_callsign ());
}
