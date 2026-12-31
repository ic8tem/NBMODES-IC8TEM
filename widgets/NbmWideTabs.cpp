// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmWideTabs.hpp"

#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabBar>
#include <QVBoxLayout>

#include "moc_NbmWideTabs.cpp"

namespace nbm
{
  using wide::Use;

  WideTabs::WideTabs (QWidget * parent)
    : QWidget {parent}
    , bar_ {new QTabBar {this}}
    , loRow_ {new QWidget {this}}
    , lo_ {new QDoubleSpinBox {loRow_}}
    , map65_ {new QWidget {this}}
    , map65Text_ {new QLabel {map65_}}
    , clash_ {new QLabel {this}}
    , waiting_ {new QLabel {this}}
  {
    auto * v = new QVBoxLayout {this};
    v->setContentsMargins (0, 0, 0, 0);
    // nell'ordine di wide::Use
    bar_->setObjectName (QStringLiteral ("nbmWideTabs"));
    bar_->setExpanding (false);
    bar_->setDrawBase (false);
    bar_->addTab (tr ("HF and 50 MHz"));
    bar_->addTab (tr ("VHF and up, with transverter"));
    bar_->addTab (QStringLiteral ("MAP65 / QMAP"));
    bar_->setToolTip (tr ("Only the open tab listens. Each one keeps its own channels and modes"));
    v->addWidget (bar_);

    auto * h = new QHBoxLayout {loRow_};
    h->setContentsMargins (0, 0, 0, 0);
    h->addWidget (new QLabel {tr ("Transverter offset (RF − IF)"), loRow_});
    lo_->setObjectName (QStringLiteral ("nbmWideLo"));
    lo_->setDecimals (6);
    lo_->setRange (-30000.0, 50000.0);
    lo_->setSuffix (QStringLiteral (" MHz"));
    lo_->setToolTip (tr ("Only for this tab, for example 116 MHz from 144 to 28 MHz. 0 = no transverter. Then press Apply"));
    h->addWidget (lo_);
    h->addStretch (1);
    v->addWidget (loRow_);

    auto * m = new QHBoxLayout {map65_};
    m->setContentsMargins (0, 0, 0, 0);
    map65Text_->setObjectName (QStringLiteral ("nbmWideMap65"));
    map65Text_->setWordWrap (true);
    m->addWidget (map65Text_, 1);
    auto * open = new QPushButton {tr ("MAP65 / QMAP / MSKMAP from the SDR…"), map65_};
    open->setObjectName (QStringLiteral ("nbmWideOpenMap65"));
    connect (open, &QPushButton::clicked, this, &WideTabs::openMap65);
    m->addWidget (open);
    v->addWidget (map65_);
    setMap65Status (false, false, {}, 0);

    clash_->setObjectName (QStringLiteral ("nbmErrorBanner"));
    clash_->setWordWrap (true);
    v->addWidget (clash_);
    waiting_->setObjectName (QStringLiteral ("nbmWideWaiting"));
    waiting_->setWordWrap (true);
    waiting_->setText (QStringLiteral ("⏳ ") + tr ("Transmitting: the change starts by itself when the transmission ends"));
    waiting_->hide ();
    v->addWidget (waiting_);
    connect (bar_, &QTabBar::currentChanged, this, [this] {
        refresh ();
        Q_EMIT useChanged ();
      });
    refresh ();
  }

  Use WideTabs::use () const {return Use (qMax (0, bar_->currentIndex ()));}

  void WideTabs::setUse (Use u)
  {
    QSignalBlocker block {bar_};
    if (int (u) < bar_->count ()) bar_->setCurrentIndex (int (u));
    refresh ();
  }

  double WideTabs::loHz () const {return wide::loOf (use (), typedLoHz ());}
  double WideTabs::typedLoHz () const {return qRound64 (lo_->value () * 1e6);}
  void WideTabs::setLoHz (double hz) {lo_->setValue (hz / 1e6);}

  void WideTabs::setClash (QString const& text)
  {
    clash_->setText (text.isEmpty () ? QString {} : QStringLiteral ("⚠ ") + text);
    clash_->setVisible (!text.isEmpty ());
  }

  QString WideTabs::clash () const {return clash_->text ();}
  void WideTabs::setWaiting (bool on) {if (waiting_->isHidden () == on) waiting_->setVisible (on);}

  void WideTabs::setMap65Status (bool asked, bool receiving, QString const& receiver, double centreHz)
  {
    map65Text_->setText (receiving ? tr ("MAP65 or QMAP is receiving from %1, centre %2 MHz.").arg (receiver, wide::formatMHz (centreHz))
                         : asked ? tr ("The receiver is assigned to MAP65 or QMAP, but nothing is reaching them: their window tells why.")
                                   : tr ("MAP65 and QMAP are not receiving from NBMODES."));
  }

  void WideTabs::setMsk144Page (QWidget * page)
  {
    if (!page || msk144_) return;
    msk144_ = page;
    layout ()->addWidget (page);
    bar_->addTab (QStringLiteral ("MSK144"));
    refresh ();
  }

  void WideTabs::refresh ()
  {
    auto const u = use ();
    setClash ({});                           // lo ridice chi configura il ricevitore
    loRow_->setVisible (u == Use::Vhf);
    map65_->setVisible (u == Use::Eme);
    if (msk144_) msk144_->setVisible (u == Use::Msk144);
  }
}
