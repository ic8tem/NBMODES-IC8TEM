// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): riquadro «Icom LAN» di Impostazioni > Radio. Vedi NbmIcomLanSettings.hpp.
#include "NbmIcomLanSettings.hpp"

#include <QCheckBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <QSpinBox>

#include "Audio/NbmIcomLan.hpp"

#include "moc_NbmIcomLanSettings.cpp"

namespace nbm
{
  IcomLanBox::IcomLanBox (QWidget * parent)
    : QGroupBox {tr ("Icom LAN"), parent}
    , civPort_ {new QSpinBox {this}}
    , audioPort_ {new QSpinBox {this}}
    , user_ {new QLineEdit {this}}
    , password_ {new QLineEdit {this}}
    , audio_ {new QCheckBox {tr ("RX and TX audio over the network (48 kHz)"), this}}
    , info_ {new QLabel {this}}
  {
    setObjectName ("icomlan_group_box");
    setToolTip (tr ("Network connection to Icom radios with a LAN port (IC-7300MK2, IC-705, IC-9700, IC-7610, IC-905).\n"
                    "Write the address of the radio in Network Server (e.g. 192.168.1.50 or 192.168.1.50:50001).\n"
                    "On the radio: Network Control ON and the same user and password.\n"
                    "The model is recognised from the radio when connecting.")
                // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): di fabbrica DATA1 MOD = ACC, l'audio di rete non modula
                + QLatin1Char ('\n')
                + tr ("On the radio set the modulation input of the DATA mode in use to LAN (IC-7610: SET > Connectors > MOD Input > "
                      "DATA1 MOD, factory setting ACC), otherwise it transmits without audio."));
    for (auto * box : {civPort_, audioPort_})
      {
        box->setRange (1, 65535);
        box->setButtonSymbols (QAbstractSpinBox::NoButtons);
      }
    civPort_->setValue (icomlan::defaultCivPort);
    audioPort_->setValue (icomlan::defaultAudioPort);
    civPort_->setToolTip (tr ("UDP port of the CI-V stream (radio default 50002)"));
    audioPort_->setToolTip (tr ("UDP port of the audio stream (radio default 50003)"));
    user_->setMaxLength (16);
    password_->setMaxLength (16);
    password_->setEchoMode (QLineEdit::Password);
    user_->setToolTip (tr ("Network user name set on the radio (1-16 ASCII characters)"));
    password_->setToolTip (tr ("Network password set on the radio. It is kept in the system keychain, never in the settings file.\n"
                               "Leave it empty to keep the saved one."));
    audio_->setChecked (true);
    audio_->setToolTip (tr ("Receive and transmit audio over the network cable instead of the sound card.\n"
                            "The PTT goes through CAT."));
    info_->setWordWrap (true);
    auto * form = new QFormLayout {this};
    form->setContentsMargins (6, 4, 6, 4);
    form->addRow (tr ("CI-V port:"), civPort_);
    form->addRow (tr ("Audio port:"), audioPort_);
    form->addRow (tr ("User:"), user_);
    form->addRow (tr ("Password:"), password_);
    form->addRow (audio_);
    form->addRow (info_);
    setRadioInfo ({});
  }

  bool IcomLanBox::isIcomLanRig (QString const& rigName)
  {
    return rigName == QLatin1String {"Icom LAN"};
  }

  void IcomLanBox::load (QSettings * settings, QString const& rigName, QString const& networkPort)
  {
    civPort_->setValue (settings->value ("IcomLanCivPort", icomlan::defaultCivPort).toInt ());
    audioPort_->setValue (settings->value ("IcomLanAudioPort", icomlan::defaultAudioPort).toInt ());
    user_->setText (settings->value ("IcomLanUser").toString ());
    audio_->setChecked (settings->value ("IcomLanAudio", true).toBool ());
    password_->clear ();
    icomlan::Settings s;
    icomlan::splitHostPort (networkPort, &s.host, &s.controlPort);
    s.civPort = civPort_->value ();
    s.audioPort = audioPort_->value ();
    s.user = user_->text ().trimmed ();
    s.audio = audio_->isChecked ();
    icomlan::setSettings (s);
    icomlan::setAudioRouted (isIcomLanRig (rigName) && s.audio);
    if (isIcomLanRig (rigName)) watchSession ();
    showPasswordState (s.host);
  }

  void IcomLanBox::save (QSettings * settings) const
  {
    settings->setValue ("IcomLanCivPort", civPort_->value ());
    settings->setValue ("IcomLanAudioPort", audioPort_->value ());
    settings->setValue ("IcomLanUser", user_->text ().trimmed ());
    settings->setValue ("IcomLanAudio", audio_->isChecked ());
  }

  auto IcomLanBox::apply (QString const& rigName, QString const& networkPort) -> Applied
  {
    Applied result;
    auto const before = icomlan::settings ();
    icomlan::Settings s;
    icomlan::splitHostPort (networkPort, &s.host, &s.controlPort);
    s.civPort = civPort_->value ();
    s.audioPort = audioPort_->value ();
    s.user = user_->text ().trimmed ();
    s.audio = audio_->isChecked ();
    s.password = before.password;            // gia' letta in questa sessione
    if (s.host != before.host || s.user != before.user) s.password.clear ();
    if (!password_->text ().isEmpty ())
      {
        s.password = password_->text ();
        icomlan::storePassword (s.user, s.host, s.password);
        password_->clear ();
        result.connectionChanged = true;
      }
    result.connectionChanged = result.connectionChanged || s.host != before.host || s.controlPort != before.controlPort
      || s.civPort != before.civPort || s.audioPort != before.audioPort || s.user != before.user;
    icomlan::setSettings (s);
    bool const routed = isIcomLanRig (rigName) && s.audio;
    result.routingChanged = routed != icomlan::audioRouted ();
    icomlan::setAudioRouted (routed);
    if (isIcomLanRig (rigName)) watchSession ();
    showPasswordState (s.host);
    return result;
  }

  void IcomLanBox::watchSession ()
  {
    if (watching_) return;                  // la sessione (e il suo thread) solo se serve
    watching_ = true;
    connect (&IcomLanSession::instance (), &IcomLanSession::radioDetected, this, [this] (QString name, int civ) {
        setRadioInfo (tr ("Model: %1 (CI-V address %2h)").arg (name.isEmpty () ? icomlan::modelName (civ) : name)
                      .arg (QString::number (civ, 16).toUpper ()));
      }, Qt::QueuedConnection);
  }

  void IcomLanBox::setRadioInfo (QString const& text)
  {
    info_->setText (text.isEmpty () ? tr ("Model: recognised from the radio when connecting.") : text);
  }

  void IcomLanBox::showPasswordState (QString const& host)
  {
    auto const user = user_->text ().trimmed ();
    bool const saved = !user.isEmpty () && !host.isEmpty () && !icomlan::loadPassword (user, host).isEmpty ();
    password_->setPlaceholderText (saved ? tr ("(saved in the system keychain)") : QString {});
  }
}
