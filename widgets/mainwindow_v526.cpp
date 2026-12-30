// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 526, IC8TEM: «ok tutti approvati, compila»; proposta docs/PROPOSTA-526-IMPOSTAZIONI.md):
// le impostazioni NBMODES portate nelle linguette di WSJT-X restano anche nei menu. Dopo l'OK delle Impostazioni
// Configuration emette nbm_keys_changed con le chiavi cambiate; qui:
//  - le voci di menu con le stesse chiavi prendono il nuovo stato con trigger(), cosi' parte il loro gestore come per un
//    clic dell'operatore (nbm::CfgMore::syncActions);
//  - le chiavi che hanno una copia in memoria si rileggono (blocco della TX, server cluster, rotore, orologio).
// Tutto si fa una volta, dopo che la finestra delle Impostazioni si e' chiusa. Niente timer.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "widgets/NbmCfgMore.hpp"
#include "widgets/NbmCpuLoadPage.hpp"
#include "widgets/NbmResources.hpp"
#include "widgets/NbmTheme.hpp"
#include "widgets/NbmTxLock.hpp"
#include "widgets/NbmNtp.hpp"
#include "widgets/NbmClockPopup.hpp"
#include "widgets/NbmRotator.hpp"
#include "widgets/NbmWideWatch.hpp"
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QMenu>
#include <QMetaObject>
#include <QOperatingSystemVersion>
#include <QSettings>
#include <QStandardPaths>

namespace
{
  QString cfgName (QString key) {return QStringLiteral ("nbmCfg_") + key.replace (QLatin1Char {'/'}, QLatin1Char {'_'});}
}

// IC8TEM-Claude (30/12, voce 854, IZ7NLJ): carattere e allineamento dell'elenco delle frequenze (Impostazioni › Generale)
void MainWindow::nbmFreqListLook ()
{
  auto const font = m_settings->value (QStringLiteral ("NBM/FreqList/Font")).toString ();
  auto const align = m_settings->value (QStringLiteral ("NBM/FreqList/Align"), QStringLiteral ("right")).toString ();
  ui->bandComboBox->setListLook (font, align);
}

void MainWindow::nbmV526Setup ()
{
  nbmFreqListLook ();
  // le righe di CPU LOAD con una chiave che ora ha una casella nelle Impostazioni si agganciano a quella casella (live):
  // altrimenti all'OK scriverebbero in due la stessa chiave e vincerebbe l'ultimo.
  // 22/12: le caselle nascono alla prima apertura delle Impostazioni (nbm_settings_built, collegamento diretto: si
  // riaggancia prima che la pagina CPU LOAD rilegga i valori); finche' non ci sono restano gli agganci di prima
  auto rebind = [this] {
  if (auto * page = m_config.nbm_cpu_load_page ())
    {
      auto * dlg = page->window ();
      using Binding = nbm::CpuLoadPage::Binding;
      auto box = [this, page, dlg] (char const * id, char const * key) {
          auto * b = dlg->findChild<QCheckBox *> (cfgName (QLatin1String {key}));
          if (!b) return;
          QString const row = QLatin1String {id};
          page->bind (row, Binding {
              [b] {return int (b->isChecked ());},
              [b] (int v) {if (b->isChecked () != (v != 0)) b->setChecked (v != 0);},
              true,
              [b] {return b->isEnabled ();}});
          connect (b, &QCheckBox::toggled, page, [page, row] {page->sourceChanged (row);});
        };
      box ("superfox", "NBM/SuperFoxProbe");
      box ("late_mshv", "NBM/Late/Mshv");
      box ("tci_server", "NBM/TciServer");
      box ("rigctld", "NBM/RigctldServer");
      box ("call3_daily", "NBM/DailyUpdates");
      box ("g7vrd", "NBM/G7VRD");
      box ("log_copy", "NBM/LogDailyCopy");
      if (auto * c = dlg->findChild<QComboBox *> (cfgName (QStringLiteral ("NBM/GpuWaterfall"))))
        {
          page->bind (QStringLiteral ("gpu"), Binding {
              [c] {return c->currentIndex ();},
              [c] (int v) {if (v >= 0 && v < c->count ()) c->setCurrentIndex (v);},
              true});
          connect (c, QOverload<int>::of (&QComboBox::currentIndexChanged), page, [page] {page->sourceChanged (QStringLiteral ("gpu"));});
        }
    }
  };
  connect (&m_config, &Configuration::nbm_settings_built, this, rebind);
  rebind ();   // se le caselle ci sono gia' (non succede all'avvio: senza caselle non fa niente)
  // dopo l'OK, in coda: la finestra delle Impostazioni e' gia' chiusa e on_actionSettings_triggered ha finito
  connect (&m_config, &Configuration::nbm_keys_changed, this, [this] (QStringList const& keys) {
      QMetaObject::invokeMethod (this, [this, keys] {nbmV526Apply (keys);}, Qt::QueuedConnection);
    });
}

void MainWindow::nbmV526Apply (QStringList const& keys)
{
  using nbm::CfgMore;
  auto has = [&keys] (char const * k) {return keys.contains (QLatin1String {k});};
  auto hasPrefix = [&keys] (char const * p) {
      for (auto const& k : keys) if (k.startsWith (QLatin1String {p})) return true;
      return false;
    };

  if (hasPrefix ("NBM/FreqList/")) nbmFreqListLook ();   // voce 854
  if (hasPrefix ("NBM/Upload/Tqsl")) nbmLotwSetup ();   // voce 797: posizione o programma nuovi valgono subito

  // voci di menu con le stesse chiavi: l'etichetta si mette qui e non alla creazione, perche' il menu ad albero
  // puo' rifare alcune voci
  struct Tag {char const * name; char const * key; QVariant def;};
  Tag const tags[] {
    {"nbmActAlc", "NBM/AlcAuto", true},
    {"nbmActAlcWarn", "NBM/AlcWarn", false},
    {"nbmActPowerWarn", "NBM/PowerWarn", false},
    {"nbmActSend73AfterRr73", "NBM/Send73AfterRr73", true},
    {"nbmActUploadQrz", "NBM/Upload/Qrz", false},
    {"nbmActUploadClubLog", "NBM/Upload/ClubLog", false},
    {"nbmActUploadLotw", "NBM/Upload/Lotw", false},   // voce 797
    {"nbmActCall3Auto", "NBM/DailyUpdates", true},
    {"nbmActG7vrd", "NBM/G7VRD", true},
    {"nbmActDupeWarn", "NBM/DupeWarn", true},
    {"nbmActLogDailyCopy", "NBM/LogDailyCopy", true},
    {"nbmActTci", "NBM/TciServer", false},
    {"nbmActRigctld", "NBM/RigctldServer", false},
    {"nbmActHoundAuto", "NBM/HoundAuto", true},
    {"nbmActHoundFreqWarn", "NBM/HoundFreqWarn", true},   // voce 817
    {"nbmActSuperFoxProbe", "NBM/SuperFoxProbe", nbm::cpuCount () >= 4},
    {"nbmActMenuTips", "NBM/MenuTips", true},
    {"nbmActCountryPrefix", "NBM/PrefixBesideCountry", false},
  };
  for (auto const& t : tags) CfgMore::tag (findChild<QAction *> (QLatin1String {t.name}), QLatin1String {t.key}, t.def);
  // gruppi esclusivi a valori: disegno della cascata (indice = valore), massimo JT65, tema (nome italiano in data())
  if (auto * menu = findChild<QMenu *> (QStringLiteral ("nbmMenuWfDraw")))
    {
      int i = 0;
      // solo le tre voci del disegno: nello stesso menu c'e' anche la maschera delle portanti, spuntabile
      for (auto * a : menu->actions ())
        if (a->isCheckable () && i < 3) CfgMore::tagValue (a, QStringLiteral ("NBM/GpuWaterfall"), i++);
    }
  if (auto * menu = findChild<QMenu *> (QStringLiteral ("nbmMenuJt65Max")))
    {
      static int const values[] {0, 4, 8, 16, 32};
      int i = 0;
      for (auto * a : menu->actions ())
        if (a->isCheckable () && i < 5) CfgMore::tagValue (a, QStringLiteral ("NBM/Jt65MaxDecodes"), values[i++]);
    }
  if (has ("NBM/Theme"))
    {
      auto const names = nbm::themeNames ();
      for (auto * a : findChildren<QAction *> ())
        if (a->isCheckable () && names.contains (a->data ().toString ()))
          CfgMore::tagValue (a, QStringLiteral ("NBM/Theme"), a->data ().toString ());
    }
  int const synced = CfgMore::syncActions (this, m_settings, keys);
  LOG_INFO ("Impostazioni (voce 526): chiavi cambiate " << keys.join (QStringLiteral (", ")).toStdString ()
            << "; voci di menu allineate: " << synced);

  // voce 614: server TCI o rigctld spento dalle Impostazioni quando non era partito (porta occupata all'avvio): la voce
  // del menu era gia' spenta, syncActions non la tocca e l'errore rosso della riga «Rete» restava. Per prefisso: la
  // porta della sorgente e' quella letta all'avvio, e con lo stesso OK l'operatore puo' averla cambiata
  auto serverOff = [&] (char const * key, QString const& prefix) {
      if (!has (key) || m_settings->value (QLatin1String {key}, false).toBool ()) return false;
      bool removed = false;
      for (auto const& s : m_nbmNetIssues.keys ())
        if (s.startsWith (prefix)) removed = m_nbmNetIssues.remove (s) > 0 || removed;
      return removed;
    };
  bool const rigOff = serverOff ("NBM/RigctldServer", QStringLiteral ("rigctld "));
  bool const tciOff = serverOff ("NBM/TciServer", QStringLiteral ("TCI "));
  if (rigOff || tciOff) nbmRefreshMockup ();

  // blocco della TX fra istanze: copia in memoria (non nelle prove che fingono il gruppo)
  bool const txlockTest = QStandardPaths::isTestModeEnabled ()
    && (qEnvironmentVariableIsSet ("NBM_TEST_TXLOCK_HOLD") || qEnvironmentVariableIntValue ("NBM_TEST_TXLOCK_TRY") > 0);
  if (hasPrefix ("NBM/TxLock/") && !txlockTest)
    {
      m_nbmTxLockOn = m_settings->value (QStringLiteral ("NBM/TxLock/Enabled"), false).toBool ();
      m_nbmTxLockGroup = nbm::txlock::normalizeGroup (m_settings->value (QStringLiteral ("NBM/TxLock/Group")).toString ());
      m_settings->setValue (QStringLiteral ("NBM/TxLock/Group"), m_nbmTxLockGroup);   // come la finestrella: gia' normalizzato
      LOG_INFO ("OPZIONE blocco TX fra istanze: " << (m_nbmTxLockOn ? "acceso" : "spento")
                << ", gruppo «" << m_nbmTxLockGroup.toStdString () << "» (Impostazioni)");
    }

  // server DX cluster per i logger: si riavvia se serve; la finestra larga, se c'e', riprende le sue caselle
  if (hasPrefix ("NBM/Feeds/"))
    {
      nbmApplyFeeds ();
      if (m_nbmWide)
        {
          nbm::WideWatch::Feeds f;
          f.udp = m_settings->value ("NBM/Feeds/Udp", false).toBool ();
          f.allWide = m_settings->value ("NBM/Feeds/AllWide", false).toBool ();
          f.server = m_settings->value ("NBM/Feeds/Server", false).toBool ();
          f.lan = m_settings->value ("NBM/Feeds/ServerLan", false).toBool ();
          f.port = qBound (1024, m_settings->value ("NBM/Feeds/ServerPort", 7300).toInt (), 65535);
          m_nbmWide->setFeeds (f);
        }
    }
  if (has ("NBM/RigctldPort"))
    showStatusMessage (tr ("rigctld server: the new port takes effect at the next start"));

  // rotore: protocollo e server come all'avvio (mainwindow_nbmnew.cpp)
  if (hasPrefix ("NBM/Rotor/") && m_nbmRotator)
    {
      bool const pst = m_settings->value ("NBM/Rotor/Proto", "pst").toString () != "rotctld";
      m_nbmRotator->setProtocol (pst ? nbm::Rotator::PstRotatorUdp : nbm::Rotator::Rotctld);
      m_nbmRotator->setServer (m_settings->value ("NBM/Rotor/Host", "127.0.0.1").toString (),
                               quint16 (m_settings->value ("NBM/Rotor/Port", pst ? 12040 : 4533).toUInt ()));
      if (!pst && m_settings->value ("NBM/Rotor/On", false).toBool ()) m_nbmRotator->poll ();
      if (hasPrefix ("NBM/Rotor/Hot/"))
        {
          m_nbmHotSked = nbm::hot::SkedLatch {};   // il lato fissato a inizio sked si rifa' con le regole nuove
          on_dxGridEntry_textChanged (m_hisGrid);
          writeStatusFiles ();
        }
      nbmStationRefresh ();
    }

  // orologio: server NTP e correzione automatica, come il menu sul tasto destro (mainwindow_orologio.cpp)
  if (has ("NBM/NtpServer") && m_nbmNtp)
    {
      auto server = m_settings->value ("NBM/NtpServer").toString ().trimmed ();
      if (server.isEmpty ()) server = QStringLiteral ("pool.ntp.org");
      m_nbmNtp->setServer (server);
      m_nbmNtp->query ();
    }
  if (has ("NBM/ClockFixAuto"))
    {
      bool const on = m_settings->value ("NBM/ClockFixAuto", true).toBool ();
      if (on) m_nbmClockHidden = 1e9;
      else if (m_nbmClockQueuedAuto) m_nbmClockQueued = false;
      if (m_nbmClockPopup) m_nbmClockPopup->setAutoFix (on);
      nbmClockFixRefresh ();
    }
}
