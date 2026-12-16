// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM 1.1.1 (bozzetto approvato il 2/12 10:56): collega le 5 nuove funzioni con interfaccia.
//   N7 chi mi sente (PSK Reporter), N8 avviso tropo/Es, R12 rotore (rotctld), L7 invio log a QRZ/Club Log,
//   U8 profili di stazione. Tutto si accende dai menu; niente rete finche' non lo accende l'utente.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmWhoHearsMe.hpp"
#include "widgets/NbmTropoAlert.hpp"
#include "widgets/NbmRotator.hpp"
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
        auto const cur = m_settings->value ("NBM/Rotor/Host", "127.0.0.1").toString ()
          + ":" + m_settings->value ("NBM/Rotor/Port", 4533).toString ();
        auto const text = QInputDialog::getText (this, tr ("Rotator (rotctld)"),
          tr ("rotctld address (host:port), empty to turn the rotator off:"), QLineEdit::Normal, cur, &ok);
        if (!ok) return;
        if (text.trimmed ().isEmpty ()) {m_settings->setValue ("NBM/Rotor/On", false); showStatusMessage (tr ("Rotator off")); return;}
        auto const parts = text.split (':');
        m_settings->setValue ("NBM/Rotor/Host", parts.value (0).trimmed ());
        m_settings->setValue ("NBM/Rotor/Port", parts.value (1, "4533").toUInt ());
        m_settings->setValue ("NBM/Rotor/On", true);
        m_nbmRotator->setServer (parts.value (0).trimmed (), quint16 (parts.value (1, "4533").toUInt ()));
        m_nbmRotator->poll ();
        showStatusMessage (tr ("Rotator: %1").arg (text.trimmed ()));
      });
    if (auto * m = menu_of (ui->actionAstronomical_data)) m->addAction (a);
  }
  nbmSetupMsHot ();   // voce 403: HOT A/B al rotore nei modi MS, subito dopo la voce del rotore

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
            connect (hint, &QAction::triggered, this, [this] {ui->menuConfig->exec (QCursor::pos ());});
          }
        else
          {
            menu->addSeparator ();
            auto * manage = menu->addAction (tr ("Manage profiles (Configurations)…"));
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
