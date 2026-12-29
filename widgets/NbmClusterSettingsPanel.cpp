// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmClusterSettingsPanel.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QTcpSocket>
#include <QVBoxLayout>

#include "Logger.hpp"
#include "NbmAddressLabel.hpp"
#include "NbmAutoSpot.hpp"
#include "NbmCluster.hpp"
#include "NbmClusterCall.hpp"
#include "NbmClusterRetry.hpp"
#include "NbmKeychain.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  ClusterSettingsPanel::ClusterSettingsPanel (ClusterClient * client, QSettings * settings, std::function<QString ()> myCall, QWidget * parent)
    : QWidget {parent}
    , client_ {client}
    , settings_ {settings}
    , myCall_ {std::move (myCall)}
    , keychain_ {keychain::available ()}
  {
    setObjectName (QStringLiteral ("nbmClusterSettingsPanel"));
    auto * v = new QVBoxLayout {this};
    auto * title = new QLabel {QString {"📡 "} + tr ("DX cluster: settings"), this};
    title->setObjectName ("nbmCardTitle");
    v->addWidget (title);
    auto * g = new QGridLayout;

    server_ = new QComboBox {this};
    server_->setObjectName (QStringLiteral ("nbmClusterServer"));
    server_->setEditable (true);
    server_->setSizeAdjustPolicy (QComboBox::AdjustToMinimumContentsLengthWithIcon);
    server_->setMinimumContentsLength (16);
    server_->lineEdit ()->setPlaceholderText (tr ("host:port, e.g. dxspider.example:7300"));
    auto * add = new QPushButton {tr ("Add server…"), this};
    connect (add, &QPushButton::clicked, this, [this] {
        bool ok {false};
        auto const s = QInputDialog::getText (this, tr ("Add server"), tr ("host:port"), QLineEdit::Normal, {}, &ok).trimmed ();
        if (ok && !s.isEmpty ()) {server_->addItem (s); server_->setCurrentText (s);}
      });
    auto * srow = new QHBoxLayout;
    srow->addWidget (server_, 1);
    srow->addWidget (add);
    auto * scolumn = new QVBoxLayout;   // voce 105
    scolumn->addLayout (srow);
    auto * serverError = addressLabel (this, server_->lineEdit (), address::Field::Cluster);
    scolumn->addWidget (serverError);
    connect (server_, QOverload<int>::of (&QComboBox::activated), serverError, [this] (int) {
        Q_EMIT server_->lineEdit ()->editingFinished ();
      });
    g->addWidget (new QLabel {tr ("Server"), this}, 0, 0, Qt::AlignTop);
    g->addLayout (scolumn, 0, 1);

    // voce 792: il nominativo e' quello del profilo in uso e qui si legge soltanto; si scrive l'SSID
    auto * crow = new QHBoxLayout;
    callLabel_ = new QLabel {this};
    crow->addWidget (callLabel_);
    ssid_ = new QLineEdit {this};
    ssid_->setObjectName (QStringLiteral ("nbmClusterSsid"));
    ssid_->setPlaceholderText (QStringLiteral ("SSID"));
    ssid_->setValidator (new QRegularExpressionValidator {QRegularExpression {QStringLiteral ("[1-9][0-9]?")}, ssid_});
    ssid_->setMaximumWidth (60);
    crow->addWidget (ssid_);
    auto * cnote = new QLabel {tr ("callsign of the profile in use"), this};
    cnote->setObjectName ("nbmMuted");
    cnote->setWordWrap (true);
    crow->addWidget (cnote, 1);
    g->addWidget (new QLabel {tr ("Callsign"), this}, 1, 0);
    g->addLayout (crow, 1, 1);

    password_ = new QLineEdit {this};
    password_->setObjectName (QStringLiteral ("nbmClusterPassword"));
    password_->setEchoMode (QLineEdit::Password);
    password_->setToolTip (keychain_ ? tr ("Saved only in the system keychain, never in the settings file.")
                                     : tr ("No system keychain found: the password is used for this session only "
                                           "and is not written in the settings file."));
    auto * prow = new QHBoxLayout;
    prow->addWidget (password_, 1);
    auto * pnote = new QLabel {keychain_ ? tr ("in the system keychain") : tr ("this session only (not saved)"), this};
    pnote->setObjectName ("nbmMuted");
    prow->addWidget (pnote);
    g->addWidget (new QLabel {tr ("Password"), this}, 2, 0);
    g->addLayout (prow, 2, 1);

    startup_ = new QPlainTextEdit {this};
    startup_->setObjectName (QStringLiteral ("nbmClusterStartup"));
    startup_->setPlaceholderText ("set/ft8\nsh/dx 30");
    startup_->setMaximumHeight (70);
    g->addWidget (new QLabel {tr ("Startup commands"), this}, 3, 0, Qt::AlignTop);
    g->addWidget (startup_, 3, 1);
    v->addLayout (g);

    reconnect_ = new QCheckBox {tr ("automatic reconnection"), this};
    reconnect_->setObjectName (QStringLiteral ("nbmClusterReconnect"));
    v->addWidget (reconnect_);
    useBackup_ = new QCheckBox {tr ("backup server if the first does not answer"), this};
    useBackup_->setObjectName (QStringLiteral ("nbmClusterUseBackup"));
    useBackup_->setToolTip (tr ("After two failed attempts on the first server the backup one is used. "
                                "The first server is tried again every 15 minutes, never while transmitting."));
    backup_ = new QLineEdit {this};
    backup_->setObjectName (QStringLiteral ("nbmClusterBackup"));
    backup_->setPlaceholderText (tr ("host:port"));
    v->addWidget (useBackup_);
    v->addWidget (backup_);
    v->addWidget (addressLabel (this, backup_, address::Field::Cluster));   // voce 105
    // IC8TEM-Claude (29/12, voce 838, IC8FAX): spento di serie, e' una pubblicazione a nome dell'operatore
    autoSpot_ = new QCheckBox {tr ("spot every logged QSO automatically"), this};
    autoSpot_->setObjectName (QStringLiteral ("nbmClusterAutoSpot"));
    autoSpot_->setToolTip (tr ("When a QSO is logged, the station you worked is spotted on the DX cluster with your callsign: everybody sees it. "
                               "Only while the cluster is connected, and only once for the same station and band."));
    v->addWidget (autoSpot_);
    // IC8TEM-Claude (4/12, JTDX-2): abilita la voce "Spot to DXSummit…" sulle decodifiche (spenta di base, come in JTDX)
    dxSummit_ = new QCheckBox {tr ("Enable DXSummit spotting"), this};
    dxSummit_->setObjectName (QStringLiteral ("nbmClusterDxSummit"));
    dxSummit_->setToolTip (tr ("Adds \"Spot to DXSummit…\" to the right-click menu of the decodes. "
                               "A spot is sent to dxsummit.fi only after you confirm it."));
    v->addWidget (dxSummit_);
    result_ = new QLabel {this};
    result_->setObjectName ("nbmMuted");
    result_->setWordWrap (true);
    v->addWidget (result_);

    auto * buttons = new QHBoxLayout;
    auto * testB = new QPushButton {tr ("Test connection"), this};
    auto * cancel = new QPushButton {tr ("Cancel"), this};
    auto * saveB = new QPushButton {tr ("Save"), this};
    saveB->setObjectName (QStringLiteral ("nbmClusterSave"));
    cancel->setObjectName (QStringLiteral ("nbmClusterCancel"));
    buttons->addWidget (testB);
    buttons->addStretch (1);
    buttons->addWidget (cancel);
    buttons->addWidget (saveB);
    v->addLayout (buttons);
    v->addStretch (1);
    connect (testB, &QPushButton::clicked, this, &ClusterSettingsPanel::test);
    connect (cancel, &QPushButton::clicked, this, [this] {load (); Q_EMIT cancelled ();});
    connect (saveB, &QPushButton::clicked, this, &ClusterSettingsPanel::save);
    load ();
  }

  QString ClusterSettingsPanel::call () const {return clustercall::login (myCall_ ? myCall_ () : QString {}, {});}

  void ClusterSettingsPanel::load ()
  {
    loadedCall_ = call ();
    auto servers = settings_->value ("NBM/Cluster/Servers").toStringList ();
    auto const current = settings_->value ("NBM/Cluster/Server").toString ();
    if (!current.isEmpty () && !servers.contains (current)) servers.prepend (current);
    server_->clear ();
    server_->addItems (servers);
    server_->setCurrentText (current);
    callLabel_->setText ((loadedCall_.isEmpty () ? tr ("not set") : loadedCall_) + QStringLiteral (" -"));
    ssid_->setText (clustercall::loadSsid (*settings_));
    ssid_->setToolTip (tr ("Number after the callsign, e.g. 2 for %1. Needed only if another program uses the same callsign on this cluster.")
                       .arg (clustercall::login (loadedCall_.isEmpty () ? QStringLiteral ("IC8TEM") : loadedCall_, QStringLiteral ("2"))));
    password_->setText (client_->settings ().password);   // setText azzera anche isModified
    startup_->setPlainText (settings_->value ("NBM/Cluster/Startup").toString ());
    reconnect_->setChecked (settings_->value ("NBM/Cluster/AutoReconnect", true).toBool ());
    auto const backup = clusterretry::savedBackup (*settings_);   // voce 506: riserva di serie
    useBackup_->setChecked (backup.on);
    backup_->setText (backup.server);
    autoSpot_->setChecked (settings_->value (autospot::kKey, false).toBool ());
    dxSummit_->setChecked (settings_->value ("NBM/DxSummit/Enabled", false).toBool ());
    result_->clear ();
  }

  void ClusterSettingsPanel::callsignChanged () {if (call () != loadedCall_) load ();}

  void ClusterSettingsPanel::test ()
  {
    QString host;
    quint16 port {0};
    address::splitHostPort (server_->currentText (), 7300, &host, &port);
    QTcpSocket probe;
    result_->setText (tr ("testing…"));
    result_->repaint ();
    probe.connectToHost (host, port);
    bool const ok = probe.waitForConnected (5000);
    result_->setText (ok ? tr ("✓ %1 answers").arg (server_->currentText ()) : tr ("✗ %1: %2").arg (server_->currentText (), probe.errorString ()));
    LOG_INFO ("DX cluster, prova collegamento " << server_->currentText () << ": " << (ok ? "OK" : probe.errorString ()));
    probe.abort ();
  }

  void ClusterSettingsPanel::save ()
  {
    // profilo cambiato mentre si scriveva: la password a video e' di chi c'era prima, non si salva a nome di un altro
    if (call () != loadedCall_)
      {
        load ();
        result_->setText (QStringLiteral ("⚠ ") + tr ("callsign of the profile in use") + QStringLiteral (": ") + loadedCall_);
        return;
      }
    auto const server = server_->currentText ().trimmed ();
    QStringList list;
    for (int i = 0; i < server_->count (); ++i) list << server_->itemText (i);
    if (!server.isEmpty () && !list.contains (server)) list.prepend (server);
    settings_->setValue ("NBM/Cluster/Servers", list);
    settings_->setValue ("NBM/Cluster/Server", server);
    settings_->setValue (clustercall::kSsid, clustercall::cleanSsid (ssid_->text ()));
    if (startup_->toPlainText () != settings_->value ("NBM/Cluster/Startup").toString ())   // voce 792: di chi li ha scritti
      settings_->setValue (clustercall::kStartupCall, loadedCall_);
    settings_->setValue ("NBM/Cluster/Startup", startup_->toPlainText ());
    settings_->setValue ("NBM/Cluster/AutoReconnect", reconnect_->isChecked ());
    settings_->setValue ("NBM/Cluster/UseBackup", useBackup_->isChecked ());
    settings_->setValue ("NBM/Cluster/Backup", backup_->text ().trimmed ());
    settings_->setValue ("NBM/Cluster/BackupChosen", true);   // voce 506: da qui vale la scelta dell'operatore, anche vuota
    settings_->setValue (autospot::kKey, autoSpot_->isChecked ());
    settings_->setValue ("NBM/DxSummit/Enabled", dxSummit_->isChecked ());   // IC8TEM-Claude (4/12, JTDX-2)
    auto const account = clustercall::login (loadedCall_, ssid_->text ());
    client_->keepPassword (account, password_->text ());
    if (keychain_)
      {
        bool stored {false};
        // IC8TEM-Claude (22/12, voce 650): solo se l'operatore l'ha cancellata. In un profilo nuovo il campo si apre vuoto anche se
        // la password di questo nominativo c'e': il salvataggio toglieva quella degli altri profili
        if (password_->text ().isEmpty ()) {if (password_->isModified ()) keychain::remove ("NBMODES-IC8TEM/DX cluster", account);}
        else stored = keychain::store ("NBMODES-IC8TEM/DX cluster", account, password_->text ());
        // voce 792: non si spegne quando il nominativo di adesso non ha password: quella di un altro profilo non si leggeva piu'
        if (stored) settings_->setValue ("NBM/Cluster/PasswordInKeychain", true);
        LOG_INFO ("DX cluster: password " << (password_->text ().isEmpty () ? "tolta dal" : (stored ? "salvata nel" : "NON salvata nel"))
                  << " portachiavi del sistema");
      }
    LOG_INFO ("DX cluster: impostazioni salvate, server " << server << ", spot automatico " << (autoSpot_->isChecked () ? "acceso" : "spento"));
    Q_EMIT saved ();
  }
}
