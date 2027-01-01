// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 428): finestra «Stazione». Vedi NbmStationWindow.hpp.
#include "widgets/NbmStationWindow.hpp"

#include <QCloseEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

#include "widgets/NbmStationLogic.hpp"

namespace nbm
{
  namespace
  {
    QProgressBar * makeBar (QWidget * parent)
    {
      auto * b = new QProgressBar {parent};
      b->setRange (0, 100);
      b->setValue (0);
      b->setTextVisible (false);
      b->setFixedHeight (12);
      b->setMinimumWidth (110);
      return b;
    }

    void paint (QProgressBar * bar, int percent, stationwin::Level level, bool neutral = false)
    {
      bar->setValue (percent);
      // blu per la potenza, verde/giallo/rosso per ROS e ALC (stesse soglie dell'etichetta SWR della barra di stato)
      QString const color = neutral ? QStringLiteral ("#1F6FD1")
        : level == stationwin::Level::Bad ? QStringLiteral ("#c0262d")
        : level == stationwin::Level::Warn ? QStringLiteral ("#e0a100") : QStringLiteral ("#16a34a");
      auto const style = QStringLiteral ("QProgressBar::chunk{background:%1}").arg (color);
      if (bar->styleSheet () != style) bar->setStyleSheet (style);
    }
  }

  StationWindow::StationWindow (QWidget * parent)
    : QWidget {parent, Qt::Window}
    , timer_ {new QTimer {this}}
  {
    setObjectName (QStringLiteral ("nbmStationWindow"));
    setProperty ("nbmWindow", true);   // foto della 1.19 (1/1/2027): sfondo del tema, se no nei temi scuri restava chiara
    setAttribute (Qt::WA_StyledBackground);
    setWindowTitle (tr ("Station"));
    timer_->setInterval (1000);
    connect (timer_, &QTimer::timeout, this, &StationWindow::refresh);

    // ---- rotore
    rotorBox_ = new QGroupBox {tr ("Rotator"), this};
    rotorNow_ = new QLabel {QStringLiteral ("—"), rotorBox_};
    rotorNow_->setObjectName (QStringLiteral ("nbmStationRotorNow"));
    auto f = rotorNow_->font ();
    f.setPointSizeF (f.pointSizeF () * 1.6);
    f.setBold (true);
    rotorNow_->setFont (f);
    rotorHow_ = new QLabel {rotorBox_};
    rotorHow_->setEnabled (false);   // testo grigio, come le note del bozzetto
    azSpin_ = new QSpinBox {rotorBox_};
    azSpin_->setRange (0, 359);
    azSpin_->setSuffix (QStringLiteral ("°"));
    azSpin_->setWrapping (true);
    auto * turn = new QPushButton {tr ("Turn"), rotorBox_};
    auto * stop = new QPushButton {tr ("Stop"), rotorBox_};
    stop->setObjectName (QStringLiteral ("nbmStationRotorStop"));
    stop->setStyleSheet (QStringLiteral ("QPushButton{color:#ffffff;background:#c0262d}"));
    toDx_ = new QPushButton {rotorBox_};
    toDx_->setObjectName (QStringLiteral ("nbmStationToDx"));
    longPath_ = new QPushButton {rotorBox_};
    longPath_->setObjectName (QStringLiteral ("nbmStationLongPath"));
    dxLabel_ = new QLabel {rotorBox_};
    dxLabel_->setEnabled (false);
    rotorState_ = new QLabel {rotorBox_};
    rotorState_->setWordWrap (true);
    rotorState_->hide ();

    auto * now = new QHBoxLayout;
    now->addWidget (new QLabel {tr ("Now"), rotorBox_});
    now->addWidget (rotorNow_);
    now->addStretch ();
    now->addWidget (rotorHow_);
    auto * cmd = new QHBoxLayout;
    cmd->addWidget (new QLabel {tr ("Azimuth"), rotorBox_});
    cmd->addWidget (azSpin_);
    cmd->addWidget (turn);
    cmd->addWidget (stop);
    cmd->addStretch ();
    auto * dx = new QHBoxLayout;
    dx->addWidget (toDx_);
    dx->addWidget (longPath_);
    dx->addStretch ();
    auto * rl = new QVBoxLayout {rotorBox_};
    rl->addLayout (now);
    rl->addLayout (cmd);
    rl->addLayout (dx);
    rl->addWidget (dxLabel_);
    rl->addWidget (rotorState_);
    rl->addStretch ();

    connect (turn, &QPushButton::clicked, this, [this] {Q_EMIT turnRequested (azSpin_->value ());});
    connect (stop, &QPushButton::clicked, this, &StationWindow::stopRequested);
    connect (toDx_, &QPushButton::clicked, this, [this] {
        if (dxAz_ < 0) return;
        azSpin_->setValue (dxAz_);
        Q_EMIT turnRequested (dxAz_);
      });
    connect (longPath_, &QPushButton::clicked, this, [this] {
        if (dxAz_ < 0) return;
        azSpin_->setValue (stationwin::longPath (dxAz_));
        Q_EMIT turnRequested (stationwin::longPath (dxAz_));
      });

    // ---- wattmetro (dalla radio)
    auto * meterBox = new QGroupBox {tr ("Power meter (from the radio)"), this};
    powerBar_ = makeBar (meterBox);
    swrBar_ = makeBar (meterBox);
    alcBar_ = makeBar (meterBox);
    powerText_ = new QLabel {QStringLiteral ("—"), meterBox};
    swrText_ = new QLabel {QStringLiteral ("—"), meterBox};
    alcText_ = new QLabel {QStringLiteral ("—"), meterBox};
    powerText_->setObjectName (QStringLiteral ("nbmStationPower"));
    swrText_->setObjectName (QStringLiteral ("nbmStationSwr"));
    for (auto * l : {powerText_, swrText_, alcText_}) l->setMinimumWidth (QFontMetrics {l->font ()}.horizontalAdvance (QStringLiteral ("2000 W")));
    alcName_ = new QLabel {tr ("ALC"), meterBox};
    meterHint_ = new QLabel {meterBox};
    meterHint_->setObjectName (QStringLiteral ("nbmStationMeterHint"));
    meterHint_->setWordWrap (true);
    meterHint_->setEnabled (false);
    auto * ml = new QGridLayout {meterBox};
    ml->addWidget (new QLabel {tr ("Power"), meterBox}, 0, 0);
    ml->addWidget (powerBar_, 0, 1);
    ml->addWidget (powerText_, 0, 2);
    ml->addWidget (new QLabel {tr ("SWR"), meterBox}, 1, 0);
    ml->addWidget (swrBar_, 1, 1);
    ml->addWidget (swrText_, 1, 2);
    ml->addWidget (alcName_, 2, 0);
    ml->addWidget (alcBar_, 2, 1);
    ml->addWidget (alcText_, 2, 2);
    ml->addWidget (meterHint_, 3, 0, 1, 3);
    ml->setColumnStretch (1, 1);
    ml->setRowStretch (4, 1);

    // ---- riga in basso: rotore spento, impostazioni, fase 2
    rotorOff_ = new QLabel {tr ("Rotator off."), this};
    rotorOff_->setObjectName (QStringLiteral ("nbmStationRotorOff"));
    auto * settings = new QPushButton {tr ("Rotator settings…"), this};
    connect (settings, &QPushButton::clicked, this, &StationWindow::rotorSettingsRequested);
    auto * later = new QLabel {tr ("Amplifier and antenna switch: in the next phase."), this};
    later->setEnabled (false);
    auto * bottom = new QHBoxLayout;
    bottom->addWidget (rotorOff_);
    bottom->addWidget (settings);
    bottom->addStretch ();
    bottom->addWidget (later);

    // riquadri affiancati in una riga: col rotore spento il wattmetro prende tutta la larghezza, senza vuoto a sinistra
    auto * boxes = new QHBoxLayout;
    boxes->addWidget (rotorBox_, 1);
    boxes->addWidget (meterBox, 1);
    auto * vl = new QVBoxLayout {this};
    vl->addLayout (boxes);
    vl->addLayout (bottom);

    setRotor (false, {});
    setDx ({}, -1);
    setMeters (false, false, 0, 0, 0);
  }

  bool StationWindow::rotorShown () const {return !rotorBox_->isHidden ();}

  void StationWindow::setRotor (bool on, QString const& how)
  {
    bool const changed = rotorBox_->isHidden () == on;
    rotorBox_->setVisible (on);
    rotorOff_->setVisible (!on);
    rotorHow_->setText (how);
    if (changed && isVisible ()) adjustSize ();   // senza il riquadro del rotore la finestra si stringe
  }

  void StationWindow::setRotorPosition (int az)
  {
    rotorNow_->setText (az < 0 ? QStringLiteral ("—") : QString::number (az) + QStringLiteral ("°"));
  }

  void StationWindow::clearRotorFailed () {rotorState_->hide ();}

  void StationWindow::setRotorFailed (QString const& why)
  {
    rotorState_->setText (tr ("The rotator does not answer: %1").arg (why));
    rotorState_->setStyleSheet (QStringLiteral ("QLabel{color:#c0262d}"));
    rotorState_->show ();
  }

  void StationWindow::setDx (QString const& call, int az)
  {
    dxAz_ = call.isEmpty () ? -1 : az;
    QString const dash {QStringLiteral ("—")};
    toDx_->setText (tr ("To DX (%1)").arg (dxAz_ < 0 ? dash : QString::number (dxAz_) + QStringLiteral ("°")));
    longPath_->setText (tr ("Long path (%1)").arg (dxAz_ < 0 ? dash : QString::number (stationwin::longPath (dxAz_)) + QStringLiteral ("°")));
    toDx_->setEnabled (dxAz_ >= 0);
    longPath_->setEnabled (dxAz_ >= 0);
    dxLabel_->setText (call.isEmpty () ? tr ("No DX selected") : dxAz_ < 0 ? tr ("DX: %1, no locator").arg (call) : tr ("DX: %1").arg (call));
  }

  void StationWindow::setMeters (bool reading, bool tx, unsigned powerMw, unsigned swr, unsigned alc)
  {
    if (!reading)
      {
        meterHint_->setText (tr ("Readings off: Settings › Radio › «Read and display PWR and SWR»."));
        tx = false;
      }
    else meterHint_->setText (tr ("Values only in TX. ALC if the radio sends it."));
    if (!tx) powerMw = swr = alc = 0;
    unsigned const w = qRound (powerMw / 1000.);
    if (w > maxW_) maxW_ = w;
    paint (powerBar_, stationwin::powerPercent (w, stationwin::fullScaleW (maxW_)), stationwin::Level::Ok, true);
    powerText_->setText (stationwin::wattText (powerMw));
    paint (swrBar_, stationwin::swrPercent (swr), stationwin::swrLevel (swr));
    swrText_->setText (stationwin::swrText (swr));
    paint (alcBar_, stationwin::alcPercent (alc), stationwin::alcLevel (alc));
    alcText_->setText (alc ? QString::number (alc / 10) + QStringLiteral (" %") : QStringLiteral ("—"));
  }

  void StationWindow::showEvent (QShowEvent * e)
  {
    QWidget::showEvent (e);
    timer_->start ();
    Q_EMIT refresh ();
  }

  void StationWindow::closeEvent (QCloseEvent * e)
  {
    Q_EMIT hidden ();
    QWidget::closeEvent (e);
  }

  void StationWindow::hideEvent (QHideEvent * e)
  {
    timer_->stop ();
    QWidget::hideEvent (e);
  }
}

#include "moc_NbmStationWindow.cpp"
