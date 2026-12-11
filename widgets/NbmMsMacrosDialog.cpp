#include "NbmMsMacrosDialog.hpp"

#include <QSettings>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QRadioButton>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <QFormLayout>

// IC8TEM-Claude (11/12, voce 148): stesse parti e stesso ordine della finestra Macros di MSHV (hvmakros.cpp);
// regione e tipo cambiano subito le 7 macro del gruppo JTMS/FSK441/ISCAT/JT6M, come in MSHV (MacrChanged)
NbmMsMacrosDialog::NbmMsMacrosDialog (QSettings * settings, QWidget * parent)
  : QDialog {parent}
  , settings_ {settings}
{
  setWindowTitle (tr ("MS macros (as MSHV)"));
  auto const cur = nbm::fsk441::loadMacros (settings_);

  auto * top = new QVBoxLayout {this};

  auto * gbRegion = new QGroupBox {tr ("Macros by region:"), this};
  auto * hr = new QHBoxLayout {gbRegion};
  for (int i = 0; i < 3; ++i)
    {
      region_[i] = new QRadioButton {tr ("Region %1").arg (i + 1), gbRegion};
      hr->addWidget (region_[i]);
    }
  top->addWidget (gbRegion);

  auto * gbKind = new QGroupBox {tr ("Macros option for JTMS, FSK441, ISCAT, JT6M:"), this};
  auto * hk = new QHBoxLayout {gbKind};
  kind_[0] = new QRadioButton {tr ("Report"), gbKind};
  kind_[1] = new QRadioButton {tr ("Grid"), gbKind};
  kind_[2] = new QRadioButton {tr ("RSQ and serial number"), gbKind};
  for (auto * k : kind_) hk->addWidget (k);
  top->addWidget (gbKind);

  auto * legend = new QLabel {tr ("My call = %M   His call = %T   Report (RST or RSQ) = %R\n"
                                  "4 character locator = %G4   6 character locator = %G6\n"
                                  "Random QRG = %QRG   Serial number = %N\n"
                                  "My suffix = %O   His suffix = %H\n"
                                  "Separating numeral + my suffix = %SO   Separating numeral + his suffix = %SH"), this};
  legend->setAlignment (Qt::AlignCenter);
  top->addWidget (legend);

  auto * hab = new QHBoxLayout;
  auto column = [this] (QString const& title, QLineEdit ** edits, QStringList const& texts, void (NbmMsMacrosDialog::*fill) ()) {
      auto * gb = new QGroupBox {title, this};
      auto * v = new QVBoxLayout {gb};
      for (int i = 0; i < 7; ++i)
        {
          auto * h = new QHBoxLayout;
          h->addWidget (new QLabel {QStringLiteral ("Tx%1").arg (i + 1), gb});
          edits[i] = new QLineEdit {texts.value (i), gb};
          edits[i]->setMaxLength (28);   // come MSHV
          edits[i]->setMinimumWidth (180);
          h->addWidget (edits[i]);
          v->addLayout (h);
        }
      auto * def = new QPushButton {tr ("Set default macros"), gb};
      connect (def, &QPushButton::clicked, this, fill);
      v->addWidget (def);
      return gb;
    };
  hab->addWidget (column (tr ("Macros for JTMS, FSK441, ISCAT, JT6M"), a_, cur.a, &NbmMsMacrosDialog::fillA));
  hab->addWidget (column (tr ("Macros for MSKMS"), b_, cur.b, &NbmMsMacrosDialog::fillB));
  top->addLayout (hab);

  // campi che in MSHV stanno nella finestra principale: TX RSQ, numero progressivo e QRG
  auto * gbVal = new QGroupBox {tr ("Values used by the macros"), this};
  auto * form = new QFormLayout {gbVal};
  rsq_ = new QLineEdit {cur.rsq, gbVal};
  rsq_->setInputMask (QStringLiteral ("999"));
  rsq_->setMaximumWidth (60);
  rsq_->setToolTip (tr ("%R with \"RSQ and serial number\": readability 1-5, strength and quality 1-9 (as MSHV, default 599)."));
  form->addRow (tr ("TX RSQ:"), rsq_);
  serial_ = new QSpinBox {gbVal};
  serial_->setRange (1, 999);
  serial_->setValue (cur.serial);
  serial_->setToolTip (tr ("%N, sent with 3 digits (001); it goes up by one at every logged QSO with \"RSQ and serial number\"."));
  form->addRow (tr ("Serial number:"), serial_);
  qrg_ = new QLineEdit {cur.qrg, gbVal};
  qrg_->setMaxLength (3);
  qrg_->setMaximumWidth (60);
  qrg_->setPlaceholderText (tr ("dial"));
  qrg_->setToolTip (tr ("%QRG: the 3 kHz digits where you listen (e.g. 370 for 144.370). "
                        "Empty: the kHz digits of the current frequency."));
  form->addRow (tr ("QRG (kHz):"), qrg_);
  top->addWidget (gbVal);

  auto * note = new QLabel {tr ("NBMODES has six Tx lines: Tx7 (CQ with the QRG, as in MSHV) is kept here; "
                                "to call CQ with the QRG put that macro in Tx6. The automatic sequence of NBMODES "
                                "follows the messages of these macros (report, RSQ or locator)."), this};
  note->setWordWrap (true);
  top->addWidget (note);

  auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this};
  connect (bb, &QDialogButtonBox::accepted, this, [this] {save (); accept ();});
  connect (bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
  top->addWidget (bb);

  region_[qBound (0, cur.region, 2)]->setChecked (true);
  kind_[qBound (0, cur.kind, 2)]->setChecked (true);
  for (auto * r : region_) connect (r, &QRadioButton::toggled, this, [this] (bool on) {if (on && !loading_) fillA ();});
  for (auto * k : kind_) connect (k, &QRadioButton::toggled, this, [this] (bool on) {if (on && !loading_) fillA ();});
  loading_ = false;
}

void NbmMsMacrosDialog::fillA ()
{
  int region = 0, kind = 0;
  for (int i = 0; i < 3; ++i)
    {
      if (region_[i]->isChecked ()) region = i;
      if (kind_[i]->isChecked ()) kind = i;
    }
  auto const l = nbm::fsk441::defaultMacrosA (region, kind);
  for (int i = 0; i < 7; ++i) a_[i]->setText (l.value (i));
}

void NbmMsMacrosDialog::fillB ()
{
  auto const l = nbm::fsk441::defaultMacrosB ();
  for (int i = 0; i < 7; ++i) b_[i]->setText (l.value (i));
}

void NbmMsMacrosDialog::save ()
{
  nbm::fsk441::Macros m;
  for (int i = 0; i < 3; ++i)
    {
      if (region_[i]->isChecked ()) m.region = i;
      if (kind_[i]->isChecked ()) m.kind = i;
    }
  for (int i = 0; i < 7; ++i)
    {
      m.a << a_[i]->text ().trimmed ().toUpper ();
      m.b << b_[i]->text ().trimmed ().toUpper ();
    }
  m.rsq = rsq_->text ().trimmed ();
  m.serial = serial_->value ();
  m.qrg = qrg_->text ().trimmed ();
  nbm::fsk441::saveMacros (settings_, m);
}
