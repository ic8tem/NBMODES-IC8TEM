// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 525 seguito): i campi dei parametri del server TCI per gli altri programmi (vedi .hpp)
#include "NbmTciServerParams.hpp"
#include "SettingsDialogLayout.hpp"   // 20/12: la pagina delle Impostazioni ricalcola l'altezza

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QLabel>
#include <QNetworkInterface>
#include <QSpinBox>
#include <QTcpServer>
#include <QVBoxLayout>

namespace nbm
{
  TciServerParamsEditor::TciServerParamsEditor (QWidget * parent)
    : QWidget {parent}
    , port_ {new QSpinBox}
    , address_ {new QComboBox}
    , lanWarning_ {new QLabel}
    , audio_ {new QCheckBox {tr ("Send the RX audio to the programs that ask for it")}}
    , cat_ {new QComboBox}
    , rate_ {new QComboBox}
    , type_ {new QComboBox}
    , channels_ {new QComboBox}
    , error_ {new QLabel}
  {
    setObjectName (QStringLiteral ("nbmTciServerParams"));
    auto * v = new QVBoxLayout {this};
    v->setContentsMargins (0, 0, 0, 0);
    // IC8TEM (19/12): «si, lo scrivi nei manuali, e nelle impostazioni»: la nota si vede sopra i campi, in Impostazioni e
    // nella finestrina del menu
    auto * note = new QLabel {tr ("If the server is on, it restarts by itself with the new parameters. "
                                  "Transmission and TX audio from the other programs stay blocked.")};
    note->setObjectName (QStringLiteral ("nbmTciServerNote"));
    note->setWordWrap (true);
    note->setStyleSheet (QStringLiteral ("font-weight: bold;"));
    v->addWidget (note);
    auto * form = new QFormLayout;
    v->addLayout (form);

    port_->setRange (tcirelay::kMinPort, tcirelay::kMaxPort);
    port_->setObjectName (QStringLiteral ("nbmTciServerPort"));
    port_->setToolTip (tr ("Default 41001. Not the port of the radio's TCI server (ExpertSDR 40001, Thetis 50001) "
                           "nor the one of the rigctld server."));
    form->addRow (tr ("Port:"), port_);

    address_->addItem (tr ("Only this PC (127.0.0.1)"), false);
    address_->addItem (tr ("Local network (the PCs of your home network)"), true);
    address_->setToolTip (tr ("Only this PC is the safe choice. Local network lets a logger or a skimmer on another "
                              "PC of the house connect too."));
    form->addRow (tr ("Listen on:"), address_);

    lanWarning_->setWordWrap (true);
    lanWarning_->setStyleSheet (QStringLiteral ("color: #b45309;"));
    lanWarning_->setText (tr ("Warning: every PC of your local network can connect without a password, receive the RX audio "
                              "and, if allowed below, change the frequency. Public addresses are refused, but never open this port on the router. "
                              "Windows may ask to let NBMODES through the firewall: allow it only for private networks."));
    lanWarning_->hide ();
    form->addRow (lanWarning_);

    audio_->setToolTip (tr ("Programs that ask for audio_start receive the audio NBMODES is receiving, in the format they choose."));
    form->addRow (audio_);

    cat_->addItem (tr ("Read only (frequency, mode, split, TX)"), false);
    cat_->addItem (tr ("Read and change the frequency"), true);
    cat_->setToolTip (tr ("Transmission, TX audio, mode and split stay with NBMODES in both cases."));
    form->addRow (tr ("CAT:"), cat_);

    for (int r : {12000, 24000, 48000}) rate_->addItem (tr ("%1 Hz").arg (r), r);
    type_->addItem (tr ("16-bit integer"), int (tcirelay::Int16));
    type_->addItem (tr ("24-bit integer"), int (tcirelay::Int24));
    type_->addItem (tr ("32-bit integer"), int (tcirelay::Int32));
    type_->addItem (tr ("32-bit float"), int (tcirelay::Float32));
    channels_->addItem (tr ("Mono"), 1);
    channels_->addItem (tr ("Stereo"), 2);
    auto * fmtRow = new QHBoxLayout;
    fmtRow->addWidget (rate_);
    fmtRow->addWidget (type_);
    fmtRow->addWidget (channels_);
    fmtRow->addStretch (1);
    auto * fmtLbl = new QLabel {tr ("Default audio:")};
    fmtLbl->setToolTip (tr ("The format a program receives until it asks for another one. Most TCI programs choose "
                            "their own; 48000 Hz, 32-bit float, stereo is the one of ExpertSDR."));
    form->addRow (fmtLbl, fmtRow);

    error_->setWordWrap (true);
    error_->setStyleSheet (QStringLiteral ("color: #c62828;"));
    error_->hide ();
    v->addWidget (error_);

    connect (port_, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int) {clearError ();});
    connect (address_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int) {follow (); clearError ();});
    connect (audio_, &QCheckBox::toggled, this, [this] (bool) {follow ();});
    setParams (tcirelay::ServerParams {});
  }

  void TciServerParamsEditor::follow ()
  {
    bool const lan = address_->currentData ().toBool ();
    if (lanWarning_->isHidden () == lan)
      {
        lanWarning_->setVisible (lan);
        SettingsDialogLayout::refreshPageHeight (lanWarning_);   // 20/12: avviso intero anche in Impostazioni
      }
    // il formato di serie serve solo se l'audio passa
    rate_->setEnabled (audio_->isChecked ());
    type_->setEnabled (audio_->isChecked ());
    channels_->setEnabled (audio_->isChecked ());
  }

  void TciServerParamsEditor::setParams (tcirelay::ServerParams const& p)
  {
    auto const pick = [] (QComboBox * c, QVariant const& v) {
        int const i = c->findData (v);
        if (i >= 0) c->setCurrentIndex (i);
      };
    port_->setValue (p.port);
    pick (address_, p.lan);
    audio_->setChecked (p.audio);
    pick (cat_, p.catWrite);
    pick (rate_, int (p.format.rate));
    pick (type_, int (p.format.type));
    pick (channels_, int (p.format.channels));
    follow ();
    clearError ();
  }

  tcirelay::ServerParams TciServerParamsEditor::params () const
  {
    tcirelay::ServerParams p;
    p.port = port_->value ();
    p.lan = address_->currentData ().toBool ();
    p.audio = audio_->isChecked ();
    p.catWrite = cat_->currentData ().toBool ();
    p.format.rate = quint32 (rate_->currentData ().toInt ());
    p.format.type = quint32 (type_->currentData ().toInt ());
    p.format.channels = quint32 (channels_->currentData ().toInt ());
    p.format.frames = tcirelay::clampFrames (p.format.frames, p.format.channels);
    return p;
  }

  QString TciServerParamsEditor::check (int radioTciPort, int rigctldPort, int savedPort, bool savedLan, bool serverOn)
  {
    auto const p = params ();
    bool busy = false;
    // revisione: si prova anche quando cambia solo l'indirizzo (un altro programma puo' tenere la porta sulla rete),
    // ma non se la porta salvata la tiene il nostro server acceso (darebbe «occupata» per colpa sua)
    if (p.port != savedPort || (p.lan != savedLan && !serverOn))
      {
        // sullo stesso indirizzo dove ascoltera' il server
        QTcpServer probe;
        busy = !probe.listen (p.lan ? QHostAddress::AnyIPv4 : QHostAddress::LocalHost, quint16 (p.port));
        probe.close ();
      }
    using tcirelay::PortIssue;
    QString why;
    switch (tcirelay::portIssue (p.port, radioTciPort, rigctldPort, busy))
      {
      case PortIssue::None: clearError (); return {};
      case PortIssue::OutOfRange: why = tr ("Port %1 is not between %2 and %3.").arg (p.port).arg (tcirelay::kMinPort).arg (tcirelay::kMaxPort); break;
      case PortIssue::SameAsRadio: why = tr ("Port %1 is the port of the radio's TCI server: choose another one (default 41001).").arg (p.port); break;
      case PortIssue::SameAsRigctld: why = tr ("Port %1 is already used by the NBMODES rigctld server.").arg (p.port); break;
      case PortIssue::Busy: why = tr ("Port %1 is already in use by another program on this computer.").arg (p.port); break;
      }
    error_->setText (why);
    error_->show ();
    SettingsDialogLayout::refreshPageHeight (error_);
    return why;
  }

  void TciServerParamsEditor::clearError ()
  {
    if (error_->isHidden ()) return;
    error_->hide ();
    SettingsDialogLayout::refreshPageHeight (error_);
  }
  QWidget * TciServerParamsEditor::portField () const {return port_;}

  QString TciServerParamsEditor::lanAddress ()
  {
    // revisione: niente schede virtuali (Hyper-V, WSL, VirtualBox, VMware: dagli altri PC non si raggiungono); fra
    // quelle vere prima 192.168, poi 10, poi 172.16, ultimo 169.254
    QString best;
    int bestRank = 99;
    for (auto const& itf : QNetworkInterface::allInterfaces ())
      {
        auto const flags = itf.flags ();
        if (!(flags & QNetworkInterface::IsUp) || !(flags & QNetworkInterface::IsRunning)
            || (flags & QNetworkInterface::IsLoopBack) || itf.type () == QNetworkInterface::Virtual)
          continue;
        auto const name = itf.humanReadableName ().toLower ();
        if (name.contains (QLatin1String ("vethernet")) || name.contains (QLatin1String ("virtualbox"))
            || name.contains (QLatin1String ("vmware")) || name.contains (QLatin1String ("wsl"))
            || name.contains (QLatin1String ("hyper-v")))
          continue;
        for (auto const& e : itf.addressEntries ())
          {
            bool v4 {false};
            auto const ip = e.ip ().toIPv4Address (&v4);
            if (!v4 || !tcirelay::lanPeerAllowed (ip) || (ip >> 24) == 127u) continue;
            int const rank = (ip >> 16) == 0xc0a8u ? 0 : (ip >> 24) == 10u ? 1 : (ip >> 16) == 0xa9feu ? 3 : 2;
            if (rank < bestRank) {bestRank = rank; best = e.ip ().toString ();}
          }
      }
    return best;
  }

  QString TciServerParamsEditor::menuText (tcirelay::ServerParams const& p)
  {
    if (!p.lan) return tr ("TCI server for other programs (ws://127.0.0.1:%1)").arg (p.port);
    auto const ip = lanAddress ();
    return tr ("TCI server for other programs (ws://%1:%2, local network)").arg (ip.isEmpty () ? QStringLiteral ("0.0.0.0") : ip).arg (p.port);
  }

  QString TciServerParamsEditor::sourceName (tcirelay::ServerParams const& p)
  {
    return QStringLiteral ("TCI %1:%2").arg (p.lan ? QStringLiteral ("0.0.0.0") : QStringLiteral ("127.0.0.1")).arg (p.port);
  }
}
