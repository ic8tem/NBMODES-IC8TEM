// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM 1.1.1 (bozzetto approvato il 2/12 10:56): collega le 5 nuove funzioni con interfaccia.
//   N7 chi mi sente (PSK Reporter), N8 avviso tropo/Es, R12 rotore (rotctld), L7 invio log a QRZ/Club Log,
//   U8 profili di stazione. Tutto si accende dai menu; niente rete finche' non lo accende l'utente.
#include "mainwindow.h"
#include <memory>
#include "NbmMenuTips.hpp"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmWhoHearsMe.hpp"
#include "widgets/NbmPskHeard.hpp"
#include "widgets/nbm_heard_list.hpp"
#include "widgets/nbm_heard_table.hpp"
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
#include <QScreen>
#include <QTimer>
#include <QVBoxLayout>
#include <QComboBox>
#include <QToolButton>
#include <QHash>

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
  // IC8TEM-Claude (18/12, voce 503, IC8TEM: «anche una finestra a parte con elenco di chi ci riceve pskreporter»)
  {
    auto * a = new QAction {tr ("Stations receiving me (PSK Reporter)…"), this};
    a->setObjectName (QStringLiteral ("nbmActHeardList"));
    a->setToolTip (tr ("Every station that received you in the last 30 minutes: callsign, band, mode, dB, distance, azimuth, country, locator, minutes ago. Click a column header to sort. Reads PSK Reporter."));
    connect (a, &QAction::triggered, this, [this] {nbmHeardWindow ();});
    if (auto * m = menu_of (ui->actionAstronomical_data)) m->addAction (a);
    else menuBar ()->addAction (a);
  }
  // solo per le prove a vista (NBM_TEST_GUI + NBM_HEARD_DEMO=1|empty|win): ricezioni finte, perche' in --test-mode
  // PSK Reporter non si interroga. «empty» = nessuna ricezione (riga di avviso), «win» apre anche la finestra
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_HEARD_DEMO"))
    QTimer::singleShot (3000, this, [this] {
        auto const how = qEnvironmentVariable ("NBM_HEARD_DEMO");
        qint64 const now = QDateTime::currentSecsSinceEpoch ();
        QVector<nbm::heard::Entry> v;
        if (how != QLatin1String ("empty"))
          {
            struct D {char const * call; char const * grid; int snr; int minAgo; qint64 hzOff;};
            qint64 const rx = m_operatingFrequency.rx ();
            for (auto const& d : {D {"IU1DOF", "JN44", -8, 1, 1500}, D {"K1ABC", "FN42", -19, 2, 1500}, D {"IK0NHT", "JN61", 4, 3, 1500},
                                  D {"VK2XYZ", "QF56", -22, 5, 1500}, D {"G4XYZ", "IO91", -12, 6, 1500}, D {"G4XYZ", "IO91", -3, 20, 1500},
                                  D {"JA1XYZ", "PM95", -20, 9, 1500}, D {"EA8XYZ", "", -14, 11, 1500}, D {"IW2DNI", "JN45", 0, 14, 1500},
                                  D {"PY2XYZ", "GG66", -17, 18, 1500}, D {"ZS6XYZ", "KG44", -21, 25, 1500},
                                  D {"OH6XYZ", "KP23", -10, 45, 1500},          // troppo vecchia: non si vede
                                  D {"IZ7NLJ", "JN81", -5, 4, 7000000}})        // altra banda: solo nella finestra
              {
                nbm::heard::Entry e;
                e.call = d.call;
                e.grid = d.grid;
                e.snr = d.snr;
                e.freq = rx + d.hzOff;
                e.t = now - d.minAgo * 60 - 10;
                e.mode = d.minAgo % 3 ? QStringLiteral ("FT8") : QStringLiteral ("FT4");   // voce 782
                v << e;
              }
          }
        nbm::heard::storeSet (v, now);
        LOG_INFO ("Prova NBM_HEARD_DEMO=" << how.toStdString () << ": " << v.size () << " ricezioni finte");
        nbmRefreshCompactMa ();   // la vista compatta vede il numero nuovo di nbm::heard::store ().gen
        if (how == QLatin1String ("win"))
          {
            nbmHeardWindow ();
            if (qEnvironmentVariableIsSet ("NBM_GRAB"))
              QTimer::singleShot (6000, this, [this] {
                  auto path = qEnvironmentVariable ("NBM_GRAB");
                  path.replace (QLatin1String (".png"), QLatin1String ("-finestra.png"));
                  if (m_nbmHeardWin) m_nbmHeardWin->grab ().save (path);
                  LOG_INFO ("Prova NBM_HEARD_DEMO: finestra salvata in " << path.toStdString ());
                });
          }
      });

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
    a->setToolTip (tr ("Double click a decode to turn the antenna to its azimuth. Opens Settings › Extras › Rotator."));
    // IC8TEM-Claude (23/12, voce 679): protocollo, indirizzo e porta nel riquadro «Rotore» delle Impostazioni (prima due
    // finestrelle con le stesse chiavi; la casella «acceso» prende il posto dell'indirizzo vuoto)
    connect (a, &QAction::triggered, this, &MainWindow::nbmOpenRotorSettings);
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
    // IC8TEM-Claude (1/1/2027, voce 939): anche eQSL passa dalla coda; casella, utente e password restano in Impostazioni › Avanzate
    m_nbmLogUpload->setEqsl ([this] {
        nbm::LogUpload::Creds c;
        c.a = m_config.eqsl_username ().trimmed ();
        c.b = m_config.eqsl_passwd ();
        c.c = m_config.eqsl_nickname ().trimmed ();
        return c;
      }, [this] {return m_config.eqsl_nickname ();});
    m_nbmLogUpload->setEnabled (nbm::LogUpload::Service::Eqsl, m_config.send_to_eqsl ());
    connect (m_nbmLogUpload.data (), &nbm::LogUpload::result, this, [this] (QString s, bool ok, QString d) {
        auto const line = tr ("Log upload %1: %2").arg (s, ok ? tr ("ok") : tr ("failed — %1").arg (d));
        if (ok) showStatusMessage (line); else showStatusRefusal (line);
      });
    // IC8TEM-Claude (10/12, voce 152, idea di IK2JUB): credenziali rifiutate o servizio che chiede di fermarsi:
    // un solo avviso, non modale (si puo' essere in aria), e nessun altro tentativo fino a credenziali nuove
    connect (m_nbmLogUpload.data (), &nbm::LogUpload::stopped, this, [this] (QString s, QString d) {
        bool const eqsl = s == nbm::LogUpload::name (nbm::LogUpload::Service::Eqsl);
        auto const text = (eqsl ? tr ("Automatic upload to %1 stopped: %2.\n\nThe QSOs stay in the queue and are sent when you correct the eQSL settings or at the next start.")
                           : tr ("Automatic upload to %1 stopped: %2.\n\nThe QSOs stay in the queue and are sent when the "
                              "credentials change (turn the upload option off and on again to enter them) or at the next start."))
                            .arg (s, d);
        showStatusWarning (tr ("Log upload %1 stopped: %2").arg (s, d));
        auto * box = new QMessageBox {QMessageBox::Warning, tr ("Log upload"), text, QMessageBox::Ok, this};
        box->setAttribute (Qt::WA_DeleteOnClose);
        box->setModal (false);
        box->show ();
      });
    auto askKey = [this] (QString const& service, QString const& account, QString const& prompt) {
        bool ok = false;
        auto const typed = QInputDialog::getText (this, tr ("Credentials (system keychain)"), prompt,
                                                  QLineEdit::Password, QString {}, &ok);
        // voce 835: le chiavi senza gli spazi copiati dalla pagina web, la password com'e' scritta
        auto const v = account == QLatin1String ("password") ? typed : nbm::uploadpolicy::cleanKey (typed);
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
    // IC8TEM-Claude (29/12, voce 835, IU8MHG): la chiave si cambia quando si vuole. Prima si richiedeva solo dopo un rifiuto nella
    // stessa seduta: dopo un riavvio, spegnere e riaccendere la voce teneva quella sbagliata
    auto * qrzKey = new QAction {tr ("QRZ Logbook API key…"), this};
    qrzKey->setObjectName (QStringLiteral ("nbmActQrzKey"));
    connect (qrzKey, &QAction::triggered, this, [this, askKey] {
        if (QStandardPaths::isTestModeEnabled ()) return;   // mai il portachiavi vero nelle prove
        askKey (nbm::LogUpload::service (nbm::LogUpload::Service::Qrz), "api-key", tr ("QRZ Logbook API key:"));
        if (m_nbmLogUpload->enabled (nbm::LogUpload::Service::Qrz)) m_nbmLogUpload->setEnabled (nbm::LogUpload::Service::Qrz, true);
      });
    sub->addAction (qrzKey);
    auto * club = new QAction {tr ("Upload each QSO to Club Log"), this};
    club->setObjectName (QStringLiteral ("nbmActUploadClubLog"));
    club->setCheckable (true);
    club->setChecked (m_settings->value ("NBM/Upload/ClubLog", false).toBool ());
    connect (club, &QAction::toggled, this, [this, askKey] (bool on) {
        m_settings->setValue ("NBM/Upload/ClubLog", on);
        auto const svc = nbm::LogUpload::service (nbm::LogUpload::Service::ClubLog);
        // IC8TEM-Claude (10/12, voce 152): credenziali richieste anche dopo un rifiuto di Club Log (403), prima di
        // accendere; l'e-mail gia' salvata si ripropone
        // IC8TEM-Claude (28/12, voce 796): col token niente e-mail, password e chiave API. Chi non ha ancora niente parte dal token:
        // per i programmi nuovi Club Log non da' piu' le chiavi API; lasciandolo vuoto resta la strada di prima
        bool const refused = m_nbmLogUpload->credentialsRefused (nbm::LogUpload::Service::ClubLog);
        bool const hasToken = !nbm::keychain::load (svc, "api-token").isEmpty ();
        if (on && (hasToken ? refused : nbm::keychain::load (svc, "email").isEmpty ())) nbmClubLogToken ();
        if (on && nbm::keychain::load (svc, "api-token").isEmpty () && (refused || nbm::keychain::load (svc, "email").isEmpty ()))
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
    auto * token = new QAction {tr ("Club Log token…"), this};
    token->setObjectName (QStringLiteral ("nbmActClubLogToken"));
    connect (token, &QAction::triggered, this, [this] {
        nbmClubLogToken ();
        if (m_nbmLogUpload->enabled (nbm::LogUpload::Service::ClubLog)) m_nbmLogUpload->setEnabled (nbm::LogUpload::Service::ClubLog, true);
      });
    sub->addAction (token);
    nbmLotwInstall (sub);   // voce 797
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
            showStatusRefusal (tr ("Wavelog: upload failed, %1 QSO queued — %2").arg (left).arg (msg));
          }
      });
    if (m_nbmWavelogQueue->pending () > 0)
      {
        LOG_INFO ("WAVELOG: " << m_nbmWavelogQueue->pending () << " QSO in coda dalla sessione precedente");
        QTimer::singleShot (20000, m_nbmWavelogQueue.data (), &nbm::wavelog::Queue::pump);
      }
  }

  // ---- U8: profili a un clic ----
  // IC8TEM-Claude (22/12, voce 650, IC8TEM: «puoi fare due tipi di profili»): le stesse voci del pulsante «▾»: i leggeri («Nominativo e
  // locatore») e i completi («Radio, audio e impostazioni»), che sono le Configurazioni di WSJT-X. Le scrive nbmProfFillMenu
  // (mainwindow_profili.cpp), a ogni apertura. Dal 13/12 qui c'erano tutti e due, il pulsante mostrava solo i leggeri
  {
    auto * menu = menuBar ()->addMenu (tr ("&Profiles"));
    menu->setObjectName (QStringLiteral ("nbmMenuProfiles"));   // IC8TEM-Claude (5/12, menu ad albero)
    menu->setToolTipsVisible (true);
    connect (menu, &QMenu::aboutToShow, this, [this, menu] {
        nbmProfFillMenu (menu);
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
// voce 679: una strada sola per le scelte del rotore. Passa da File › Impostazioni (con il rinvio a fine periodo che
// protegge la decodifica); le chiavi cambiate le applica nbmV526Apply (protocollo, server, HOT, finestra Stazione)
void MainWindow::nbmOpenRotorSettings ()
{
  m_config.select_box (QStringLiteral ("nbmRotorGroup"));
  ui->actionSettings->trigger ();
}

// voce 827: chi conta come utente LoTW (giorni, «oppure dal», «fino al»). Stessa strada del rotore
void MainWindow::nbmOpenLotwSettings ()
{
  m_config.select_box (QStringLiteral ("groupBox_11"));
  ui->actionSettings->trigger ();
}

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
      for (int c = 0; c < table->columnCount (); ++c)   // «Distanza massima» non ci stava
        table->setColumnWidth (c, qMax (table->columnWidth (c), table->fontMetrics ().horizontalAdvance (table->horizontalHeaderItem (c)->text ()) + 24));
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

// IC8TEM-Claude (18/12, voce 503, IU1DOF: «si possano indicare le stazioni che ci ricevono»; IC8TEM: «anche una finestra
// a parte con elenco di chi ci riceve pskreporter»). Banda e distanza si calcolano una volta per risposta di PSK Reporter
// (al massimo ogni 5-10 minuti), non a ogni ridisegno: sui PC vecchi resta solo l'ordinamento di poche centinaia di righe.
void MainWindow::nbmHeardEnrich ()
{
  static quint32 doneGen = 0;
  static QString doneGrid;
  auto& st = nbm::heard::store ();
  auto const myGrid = m_config.my_grid ().left (6);
  if (st.gen == doneGen && myGrid == doneGrid) return;
  doneGen = st.gen;
  doneGrid = myGrid;
  QHash<QString, QPair<int, int>> placeOf;   // stesso locatore, stesso calcolo (voce 782: anche il puntamento)
  for (auto& e : st.entries)
    {
      e.band = m_config.bands ()->find (Frequency (e.freq));
      auto it = placeOf.constFind (e.grid);
      if (it == placeOf.cend ())
        {
          int km = 0, az = 0;
          bool const ok = nbmGridDistAz (e.grid, &km, &az);
          it = placeOf.insert (e.grid, ok ? qMakePair (km, az) : qMakePair (-1, -1));
        }
      e.km = it->first;
      e.az = it->second;
    }
}

QString MainWindow::nbmHeardCountry (QString const& call) const
{
  auto const country = m_nbmWho && m_nbmWho->countryOf ? m_nbmWho->countryOf (call) : QString {};
  return country.isEmpty () ? QStringLiteral ("—") : country;
}

namespace
{
  // voce 782: spostando o ridimensionando la finestra parte il timer che salva (solo il timer: niente impostazioni in uscita)
  class NbmHeardGeometry final : public QObject
  {
  public:
    NbmHeardGeometry (QTimer * later, QObject * parent) : QObject {parent}, later_ {later} {}
    bool eventFilter (QObject * o, QEvent * e) override
    {
      if (e->type () == QEvent::Resize || e->type () == QEvent::Move) later_->start ();
      return QObject::eventFilter (o, e);
    }
  private:
    QTimer * later_;
  };
}

void MainWindow::nbmHeardWindow ()
{
  if (!m_nbmHeardWin)
    {
      m_nbmHeardWin = new QWidget {this, Qt::Window};
      m_nbmHeardWin->setObjectName ("nbmHeardWindow");
      m_nbmHeardWin->setProperty ("nbmWindow", true);   // sfondo del tema (vedi NbmTheme)
      m_nbmHeardWin->setAttribute (Qt::WA_StyledBackground);
      m_nbmHeardWin->setWindowTitle (tr ("Stations receiving me (PSK Reporter)"));
      bool const placed = m_nbmHeardWin->restoreGeometry (m_settings->value ("NBM/Heard/Geometry").toByteArray ());
      auto * v = new QVBoxLayout {m_nbmHeardWin};
      auto * top = new QHBoxLayout;
      auto * bandBox = new QComboBox {m_nbmHeardWin};
      bandBox->setObjectName ("nbmHeardBand");
      bandBox->setSizeAdjustPolicy (QComboBox::AdjustToContents);
      top->addWidget (bandBox);
      top->addStretch (1);
      v->addLayout (top);
      // IC8TEM-Claude (25/12, voce 782, IK6BFH Paolino: «tabellare con distanze puntamento e livello di ricezione»; IC8TEM:
      // «ordinabile per le varie colonne»): tabella in widgets/nbm_heard_table.hpp. Ordine e larghezze restano salvati
      auto * tree = new nbm::heard::TableView {{tr ("Callsign"), tr ("Band"), tr ("Mode"), QStringLiteral ("dB"), tr ("Distance"), tr ("Azimuth"),
                                                tr ("Country"), tr ("Locator"), tr ("Minutes ago")},
                                               tr ("Click to sort by this column; click again to reverse the order."), m_nbmHeardWin};
      tree->setObjectName ("nbmHeardTree");
      tree->restoreLayoutState (m_settings->value ("NBM/Heard/Columns").toByteArray ());
      // IC8TEM-Claude (29/12, foto di notte): a 820 px «Minuti fa» restava fuori alla prima apertura: larga quanto le colonne,
      // se lo schermo basta
      if (!placed)
        {
          int const room = (screen () ? screen ()->availableGeometry ().width () : 1024) - 40;
          m_nbmHeardWin->resize (std::min (room, std::max (820, tree->header ()->length () + 60)), 460);
        }
      {
        auto const save = [this, tree] {
            m_settings->setValue ("NBM/Heard/Columns", tree->layoutState ());
            m_settings->setValue ("NBM/Heard/Geometry", m_nbmHeardWin->saveGeometry ());
          };
        // trascinando un bordo arrivano decine di segnali: si salva mezzo secondo dopo l'ultimo
        auto * later = new QTimer {m_nbmHeardWin};
        later->setSingleShot (true);
        later->setInterval (500);
        connect (later, &QTimer::timeout, m_nbmHeardWin, save);
        m_nbmHeardWin->installEventFilter (new NbmHeardGeometry {later, m_nbmHeardWin});
        connect (tree->header (), &QHeaderView::sectionResized, later, [later] (int, int, int) {later->start ();});
        connect (tree->header (), &QHeaderView::sectionMoved, m_nbmHeardWin, [save] (int, int, int) {save ();});
        connect (tree->header (), &QHeaderView::sortIndicatorChanged, m_nbmHeardWin, [save] (int, Qt::SortOrder) {save ();});
      }
      v->addWidget (tree, 1);
      auto * status = new QLabel {m_nbmHeardWin};
      status->setObjectName ("nbmHeardStatus");
      status->setWordWrap (true);
      v->addWidget (status);
      struct Countries {quint32 gen {0}; QHash<QString, QString> of;};
      auto countries = std::make_shared<Countries> ();
      auto refresh = [this, tree, bandBox, status, countries] {
          if (!m_nbmHeardWin || !m_nbmHeardWin->isVisible ()) return;
          nbmHeardEnrich ();
          auto const& st = nbm::heard::store ();
          qint64 const nowS = QDateTime::currentSecsSinceEpoch ();
          // bande presenti nell'ultima mezz'ora
          {
            QStringList bands;
            for (auto const& e : nbm::heard::pick (st.entries, nowS, 30 * 60, {}, false, 0))
              if (!e.band.isEmpty () && !bands.contains (e.band)) bands << e.band;
            QStringList now;
            for (int i = 1; i < bandBox->count (); ++i) now << bandBox->itemText (i);
            if (now != bands || !bandBox->count ())
              {
                auto const cur = bandBox->currentData ().toString ();
                QSignalBlocker b {bandBox};
                bandBox->clear ();
                bandBox->addItem (tr ("all bands"), QString {});
                for (auto const& b : bands) bandBox->addItem (b, b);
                int const idx = bandBox->findData (cur);
                bandBox->setCurrentIndex (idx >= 0 ? idx : 0);
              }
          }
          auto const rows = nbm::heard::pick (st.entries, nowS, 30 * 60, bandBox->currentData ().toString (), false, 0);
          // paese: si cerca una volta per nominativo e per risposta di PSK Reporter, non ogni minuto
          if (countries->gen != st.gen) {countries->of.clear (); countries->gen = st.gen;}
          auto const myGrid = m_config.my_grid ().left (6).toUpper ();
          QVector<nbm::heard::TableRow> table;
          table.reserve (rows.size ());
          for (auto const& e : rows)
            {
              nbm::heard::TableRow r;
              r.e = e;
              if (r.e.km < 0 && myGrid.size () >= 4 && r.e.grid == myGrid) r.e.km = 0;   // stesso locatore: 0 km, nessun puntamento
              auto it = countries->of.constFind (e.call);
              if (it != countries->of.cend ()) r.country = *it;
              else
                {
                  // vuoto = cty.dat non ancora letto (finestra aperta all'avvio): non si ricorda, si ricerca al giro dopo
                  if (m_nbmWho && m_nbmWho->countryOf) r.country = m_nbmWho->countryOf (e.call);
                  if (!r.country.isEmpty ()) countries->of.insert (e.call, r.country);
                }
              table << r;
            }
          tree->setRows (table, nowS, m_config.miles ());
          bool const underline = m_settings->value ("NBM/PskUnderline", true).toBool ();
          QString s = !st.fetchedS
            ? (QStandardPaths::isTestModeEnabled () ? tr ("No PSK Reporter data in test mode.") : tr ("Waiting for PSK Reporter…"))
            : rows.isEmpty () && nowS - st.fetchedS > 20 * 60
              ? tr ("No recent data: PSK Reporter last answered at %1 UTC.").arg (QDateTime::fromSecsSinceEpoch (st.fetchedS, Qt::UTC).toString ("hh:mm"))
            : rows.isEmpty () ? tr ("No station has received you in the last %1 minutes.").arg (30)
            : tr ("%n station(s) in the last 30 minutes · updated %1 UTC", nullptr, rows.size ())
                .arg (QDateTime::fromSecsSinceEpoch (st.fetchedS, Qt::UTC).toString ("hh:mm"));
          if (!underline)
            s += QStringLiteral ("\n") + tr ("The yellow underline «has copied me» is off: the list is read from PSK Reporter only while this window is open, every 5 minutes.");
          status->setText (s);
        };
      connect (bandBox, QOverload<int>::of (&QComboBox::currentIndexChanged), m_nbmHeardWin, [refresh] (int) {refresh ();});
      if (m_nbmPsk) connect (m_nbmPsk, &nbm::PskHeard::updated, m_nbmHeardWin, [refresh] (int) {refresh ();});
      if (m_nbmWho) connect (m_nbmWho.data (), &nbm::WhoHearsMe::changed, m_nbmHeardWin, refresh);
      // una volta al minuto (eta' e righe scadute) e solo a finestra visibile; senza le sottolineature gialle la
      // finestra chiede lei a PSK Reporter, come «Chi mi sente», con lo stesso limite (5 minuti e limite comune)
      auto * timer = new QTimer {m_nbmHeardWin};
      timer->setObjectName ("nbmHeardTimer");
      timer->setInterval (60 * 1000);
      auto * kick = new QTimer {m_nbmHeardWin};   // il primo giro subito all'apertura
      kick->setObjectName ("nbmHeardKick");
      kick->setSingleShot (true);
      kick->setInterval (0);
      auto tick = [this, timer, refresh] {
          if (!m_nbmHeardWin->isVisible ()) {timer->stop (); return;}
          if (m_nbmWho && !m_settings->value ("NBM/PskUnderline", true).toBool ()) m_nbmWho->fetch (m_config.my_callsign ());
          refresh ();
        };
      connect (timer, &QTimer::timeout, m_nbmHeardWin, tick);
      connect (kick, &QTimer::timeout, m_nbmHeardWin, tick);
    }
  // voce 808: dal pulsante in vista una finestra ridotta a icona deve tornare su, non restare giu'
  if (m_nbmHeardWin->isMinimized ()) m_nbmHeardWin->setWindowState (m_nbmHeardWin->windowState () & ~Qt::WindowMinimized);
  m_nbmHeardWin->show ();
  m_nbmHeardWin->raise ();
  m_nbmHeardWin->activateWindow ();
  if (auto * timer = m_nbmHeardWin->findChild<QTimer *> ("nbmHeardTimer")) timer->start ();   // poi ogni minuto
  if (auto * kick = m_nbmHeardWin->findChild<QTimer *> ("nbmHeardKick")) kick->start ();
}
