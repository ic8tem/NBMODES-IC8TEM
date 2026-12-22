#include "NbmCrossbandDialog.hpp"

#include <QSettings>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QLabel>
#include <QGroupBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QCheckBox>

// IC8TEM-Claude (5/12, B2): impostazioni della coppia crossband

namespace
{
  using nbm::crossband::Kind;
  using nbm::crossband::Profile;

  QString const kProfile {"NBM/Crossband/Profile"};
  QString const kRxCorr {"NBM/Crossband/RxCorrectionHz"};
  QString const kKind {"NBM/Crossband/CustomKind"};
  QString const kRxDial {"NBM/Crossband/CustomRxDialHz"};
  QString const kValue {"NBM/Crossband/CustomValueHz"};
  QString const kTxLow {"NBM/Crossband/CustomTxLowHz"};
  QString const kTxHigh {"NBM/Crossband/CustomTxHighHz"};
  QString const kSat {"NBM/Crossband/CustomSatName"};
  QString const kFree {"NBM/Crossband/FreeSplit"};   // voce 300: split libero

  Profile customFrom (QSettings * s)
  {
    return nbm::crossband::custom (s->value (kKind, 0).toInt () == 1 ? Kind::Inverting : Kind::Offset,
                                   s->value (kRxDial, 0).toLongLong (), s->value (kValue, 0).toLongLong (),
                                   s->value (kTxLow, 0).toLongLong (), s->value (kTxHigh, 0).toLongLong (),
                                   s->value (kSat).toString ());
  }

  QString mhz (qint64 hz) { return QString::number (hz / 1e6, 'f', 6); }
}

bool nbmCrossbandLoad (QSettings * settings, Profile * profile, qint64 * rxCorrectionHz, bool * freeSplit, QString id)
{
  if (!settings) return false;
  if (freeSplit) *freeSplit = settings->value (kFree, false).toBool ();
  if (id.isEmpty ()) id = settings->value (kProfile).toString ();
  if (id.isEmpty ()) return false;
  if (rxCorrectionHz) *rxCorrectionHz = settings->value (kRxCorr + '/' + id, 0).toLongLong ();
  if (id == QLatin1String {"custom"})
    {
      auto const p = customFrom (settings);
      if (p.rxDial <= 0 || p.value == 0) return false;   // personale non compilata: spenta
      if (profile) *profile = p;
      return true;
    }
  for (auto const& p : nbm::crossband::builtIn ())
    if (p.id == id)
      {
        if (profile) *profile = p;
        return true;
      }
  return false;
}

NbmCrossbandDialog::NbmCrossbandDialog (QSettings * settings, QWidget * parent)
  : QDialog {parent}
  , settings_ {settings}
{
  setWindowTitle (tr ("Crossband RX/TX"));
  auto * lay = new QVBoxLayout {this};
  auto * form = new QFormLayout;
  profile_ = new QComboBox {this};
  profile_->addItem (tr ("Off"), QString {});
  for (auto const& p : nbm::crossband::builtIn ()) profile_->addItem (p.name, p.id);
  profile_->addItem (tr ("Custom pair"), QStringLiteral ("custom"));
  form->addRow (tr ("RX/TX pair:"), profile_);

  rxCorr_ = new QSpinBox {this};
  rxCorr_->setRange (-200000, 200000);
  rxCorr_->setSuffix (QStringLiteral (" Hz"));
  rxCorr_->setToolTip (tr ("Added to the receive frequency sent to the rig, e.g. to compensate the drift of a QO-100 LNB. "
                           "The frequency shown does not change. Adjust it until the beacon or your own signal falls where it should."));
  form->addRow (tr ("RX correction (LNB drift):"), rxCorr_);
  // IC8TEM-Claude (11/12, voce 300, IT9FTP: «l'rtx sia visto solo come porta COM cui mandare il segnale di
  // trasmissione e la qrg quella corretta dello split o del transponder»)
  freeSplit_ = new QCheckBox {tr ("Free split: the rig is used only for PTT"), this};
  freeSplit_->setToolTip (tr ("The program sends no TX frequency to the rig: choose Settings › Radio › "
                              "Rig “None” with PTT DTR or RTS on the rig's COM port (or VOX), Split operation “None”, and tune the rig by hand. "
                              "The frequency shown and logged is the one of the pair, e.g. QO-100: RX 10489.540, "
                              "TX 2400.040 MHz (rig at 432.040 MHz with a 1968 MHz up-converter)."));
  form->addRow (QString {}, freeSplit_);
  lay->addLayout (form);

  custom_ = new QGroupBox {tr ("Custom pair"), this};
  auto * cf = new QFormLayout {custom_};
  kind_ = new QComboBox {custom_};
  kind_->addItem (tr ("Non-inverting: TX = RX + offset"));
  kind_->addItem (tr ("Inverting: TX = sum − RX (transmit in LSB)"));
  cf->addRow (tr ("Transponder:"), kind_);
  auto spin = [this] (double lo, double hi) {
      auto * s = new QDoubleSpinBox {custom_};
      s->setDecimals (6);
      s->setRange (lo, hi);
      s->setSuffix (QStringLiteral (" MHz"));
      return s;
    };
  rxDial_ = spin (0, 300000);
  cf->addRow (tr ("RX dial:"), rxDial_);
  value_ = spin (-300000, 300000);
  valueLabel_ = new QLabel {custom_};
  cf->addRow (valueLabel_, value_);
  txLow_ = spin (0, 300000);
  txHigh_ = spin (0, 300000);
  txLow_->setToolTip (tr ("Transmission is refused outside this range; leave 0 to skip the check."));
  txHigh_->setToolTip (txLow_->toolTip ());
  cf->addRow (tr ("Uplink from:"), txLow_);
  cf->addRow (tr ("Uplink to:"), txHigh_);
  satName_ = new QLineEdit {custom_};
  satName_->setPlaceholderText (tr ("e.g. AO-7 (empty: not a satellite)"));
  cf->addRow (tr ("Satellite (log SAT_NAME):"), satName_);
  lay->addWidget (custom_);

  info_ = new QLabel {this};
  info_->setWordWrap (true);
  info_->setTextFormat (Qt::PlainText);
  lay->addWidget (info_);

  auto * box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this};
  ok_ = box->button (QDialogButtonBox::Ok);
  goButton_ = box->addButton (tr ("OK and go to RX frequency"), QDialogButtonBox::ActionRole);
  connect (goButton_, &QPushButton::clicked, this, [this] {go_ = true; save (); accept ();});
  connect (box, &QDialogButtonBox::accepted, this, [this] {save (); accept ();});
  connect (box, &QDialogButtonBox::rejected, this, &QDialog::reject);
  lay->addWidget (box);

  // valori salvati
  auto const id = settings_->value (kProfile).toString ();
  auto const idx = profile_->findData (id);
  profile_->setCurrentIndex (idx < 0 ? 0 : idx);
  // correzione RX di ogni coppia (QO-100: deriva dell'LNB; non vale per RS-44 o 160 m)
  for (int i = 1; i < profile_->count (); ++i)
    {
      auto const pid = profile_->itemData (i).toString ();
      corr_[pid] = settings_->value (kRxCorr + '/' + pid, 0).toInt ();
    }
  corrId_ = profile_->currentData ().toString ();
  rxCorr_->setValue (corr_.value (corrId_, 0));
  auto const c = customFrom (settings_);
  kind_->setCurrentIndex (c.kind == Kind::Inverting ? 1 : 0);
  rxDial_->setValue (c.rxDial / 1e6);
  value_->setValue (c.value / 1e6);
  txLow_->setValue (c.txLow / 1e6);
  txHigh_->setValue (c.txHigh / 1e6);
  satName_->setText (c.satName);
  freeSplit_->setChecked (settings_->value (kFree, false).toBool ());

  for (auto * w : {profile_, kind_})
    connect (w, QOverload<int>::of (&QComboBox::currentIndexChanged), this, &NbmCrossbandDialog::refresh);
  for (auto * w : {rxDial_, value_, txLow_, txHigh_})
    connect (w, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, &NbmCrossbandDialog::refresh);
  connect (freeSplit_, &QCheckBox::toggled, this, &NbmCrossbandDialog::refresh);
  connect (rxCorr_, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int v) {
      if (!corrId_.isEmpty ()) corr_[corrId_] = v;
    });
  refresh ();
}

Profile NbmCrossbandDialog::current (bool * on) const
{
  auto const id = profile_->currentData ().toString ();
  *on = !id.isEmpty ();
  if (id == QLatin1String {"custom"})
    return nbm::crossband::custom (kind_->currentIndex () == 1 ? Kind::Inverting : Kind::Offset,
                                   qRound64 (rxDial_->value () * 1e6), qRound64 (value_->value () * 1e6),
                                   qRound64 (txLow_->value () * 1e6), qRound64 (txHigh_->value () * 1e6),
                                   satName_->text ());
  for (auto const& p : nbm::crossband::builtIn ())
    if (p.id == id) return p;
  return {};
}

void NbmCrossbandDialog::refresh ()
{
  bool on {false};
  auto const p = current (&on);
  auto const id = profile_->currentData ().toString ();
  if (id != corrId_)   // la correzione RX mostrata e' quella della coppia scelta
    {
      corrId_ = id;
      QSignalBlocker block {rxCorr_};
      rxCorr_->setValue (corr_.value (id, 0));
    }
  rxCorr_->setEnabled (on);
  freeSplit_->setEnabled (on);
  custom_->setEnabled (id == QLatin1String {"custom"});
  // coppia personale incompleta: OK la spegnerebbe senza dirlo, quindi non si puo' confermare
  bool const valid = !on || (p.rxDial > 0 && p.value != 0);
  if (ok_) ok_->setEnabled (valid);
  if (goButton_) goButton_->setEnabled (on && valid);
  valueLabel_->setText (kind_->currentIndex () == 1 ? tr ("Sum uplink + downlink:") : tr ("TX offset from RX:"));
  if (!on)
    {
      info_->setText (tr ("Off: RX and TX work as usual."));
      return;
    }
  if (!valid)
    {
      info_->setText (tr ("Custom pair: enter the RX dial and the TX offset (or the sum for an inverting transponder)."));
      return;
    }
  auto const tx = nbm::crossband::uplink (p, p.rxDial, 1500);
  QString text = tr ("RX dial %1 MHz → TX on %2 MHz for a 1500 Hz audio offset (%3).")
    .arg (mhz (p.rxDial), mhz (tx),
          p.kind == Kind::Inverting ? tr ("inverting: moving the audio up moves the uplink down")
                                    : tr ("non-inverting"));
  if (tx <= 0 || !nbm::crossband::uplinkInRange (p, tx))
    text += QLatin1Char {'\n'} + tr ("Warning: this TX frequency is invalid or outside the uplink range, transmission will be refused.");
  if (freeSplit_->isChecked ())
    text += QLatin1String {"\n\n"}
      + tr ("Free split: the rig is only the PTT. Settings › Radio: Rig “None” and PTT DTR or RTS on the rig's COM port "
            "(or VOX), Split operation “None”. The program sends no TX frequency: tune the rig by hand so that it transmits "
            "on the uplink %1 MHz at the dial (rig dial = uplink minus the up-converter oscillator, "
            "e.g. 2400.040 − 1968 = 432.040 MHz). The frequency shown is the downlink: “OK and go to RX frequency” "
            "puts it on %2 MHz. The QSO is logged on the uplink (FREQ/BAND) with the downlink in FREQ_RX/BAND_RX; "
            "transmission is refused only if the uplink falls outside the transponder.")
        .arg (mhz (nbm::crossband::txDial (p, p.rxDial, 0)), mhz (p.rxDial));
  else
    text += QLatin1String {"\n\n"}
      + tr ("Needs Settings › Radio › Split operation “Rig” or “Fake It”: RX and TX are sent to the rig separately, "
            "TX is never automatic and is refused if the rig is not on the computed TX frequency. "
            "With transverters, an upconverter or an LNB put the local oscillators in Settings › Frequencies › "
            "Station Information: the RX offset on the downlink band and the TX offset on the uplink band. "
            "The pair is active only while the RX dial is near its frequency; elsewhere everything works as usual. "
            "The QSO is logged on the uplink (FREQ/BAND) with the downlink in FREQ_RX/BAND_RX; worked-before "
            "and new-band alerts use the uplink band.");
  if (p.kind == Kind::Inverting)
    text += QLatin1String {"\n\n"}
      + tr ("Inverting transponder: the uplink must be transmitted in LSB (set Settings › Radio › Mode to “None” "
            "and put the TX VFO in LSB/LSB-D on the rig), otherwise the FT8 tones arrive upside down.");
  info_->setText (text);
}

void NbmCrossbandDialog::save ()
{
  settings_->setValue (kProfile, profile_->currentData ().toString ());
  for (auto it = corr_.cbegin (); it != corr_.cend (); ++it)
    settings_->setValue (kRxCorr + '/' + it.key (), it.value ());
  settings_->setValue (kKind, kind_->currentIndex ());
  settings_->setValue (kRxDial, qRound64 (rxDial_->value () * 1e6));
  settings_->setValue (kValue, qRound64 (value_->value () * 1e6));
  settings_->setValue (kTxLow, qRound64 (txLow_->value () * 1e6));
  settings_->setValue (kTxHigh, qRound64 (txHigh_->value () * 1e6));
  settings_->setValue (kSat, satName_->text ().trimmed ().toUpper ());
  settings_->setValue (kFree, freeSplit_->isChecked ());
}
