#include "NbmClockPopup.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QLayout>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QTimer>
#include <QVBoxLayout>

// IC8TEM-Claude (17/12): popup esterno dell'orologio, vedi NbmClockPopup.hpp

namespace nbm
{
  ClockPopup::ClockPopup (QWidget * mainWindow)
    : QFrame {mainWindow, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus}
    , main_ {mainWindow}
    , title_ {new QLabel {this}}
    , detail_ {new QLabel {this}}
    , fix_ {new QPushButton {this}}
    , undo_ {new QPushButton {QCoreApplication::translate ("MainWindow", "Remove correction"), this}}
    , close_ {new QPushButton {QStringLiteral ("✕"), this}}
    , auto_ {new QCheckBox {QCoreApplication::translate ("MainWindow", "Correct automatically"), this}}
    , autoClose_ {new QTimer {this}}
  {
    setObjectName ("nbmClockPopup");
    setAttribute (Qt::WA_ShowWithoutActivating);
    setFocusPolicy (Qt::NoFocus);
    title_->setObjectName ("nbmClockPopupTitle");
    title_->setWordWrap (true);
    detail_->setObjectName ("nbmClockPopupDetail");
    detail_->setWordWrap (true);
    fix_->setObjectName ("nbmClockPopupFix");
    undo_->setObjectName ("nbmClockPopupUndo");
    undo_->setToolTip (QCoreApplication::translate ("MainWindow", "Go back to the PC clock as it is (correction 0 s)"));
    close_->setObjectName ("nbmClockPopupClose");
    close_->setToolTip (QCoreApplication::translate ("MainWindow", "Close: it comes back only if the measure changes"));
    close_->setFixedWidth (28);
    auto_->setObjectName ("nbmClockPopupAuto");
    auto_->setToolTip (QCoreApplication::translate ("MainWindow", "Apply the correction by itself: from NTP when a server answers, otherwise from the average DT of the FT8/FT4 decodes"));
    // niente pulsante predefinito e niente tastiera: Invio e Spazio restano alla finestra principale
    for (auto * b : {fix_, undo_, close_})
      {
        b->setAutoDefault (false);
        b->setDefault (false);
        b->setFocusPolicy (Qt::NoFocus);
        b->setCursor (Qt::PointingHandCursor);
      }
    auto_->setFocusPolicy (Qt::NoFocus);

    auto * top = new QHBoxLayout;
    top->setContentsMargins (0, 0, 0, 0);
    top->addWidget (title_, 1);
    top->addWidget (close_, 0, Qt::AlignTop);
    auto * buttons = new QHBoxLayout;
    buttons->setContentsMargins (0, 0, 0, 0);
    buttons->addWidget (fix_);
    buttons->addWidget (undo_);
    buttons->addStretch (1);
    auto * l = new QVBoxLayout {this};
    l->setContentsMargins (12, 8, 8, 10);
    l->setSpacing (6);
    l->addLayout (top);
    l->addWidget (detail_);
    l->addLayout (buttons);
    l->addWidget (auto_);
    setFixedWidth (380);

    connect (fix_, &QPushButton::clicked, this, &ClockPopup::fixClicked);
    connect (undo_, &QPushButton::clicked, this, &ClockPopup::undoClicked);
    connect (close_, &QPushButton::clicked, this, [this] {
        autoClose_->stop ();
        hide ();
        Q_EMIT closedByUser ();
      });
    connect (auto_, &QCheckBox::toggled, this, &ClockPopup::autoFixChanged);
    autoClose_->setSingleShot (true);
    connect (autoClose_, &QTimer::timeout, this, [this] {
        if (underMouse ()) {autoClose_->start (5000); return;}   // l'operatore la sta leggendo
        hide ();
      });
    if (main_) main_->installEventFilter (this);
    hide ();
  }

  void ClockPopup::showApplied (QString const& title, QString const& detail)
  {
    title_->setText (title);
    detail_->setText (detail);
    fix_->hide ();
    present (false);
    autoClose_->start (30000);
  }

  void ClockPopup::showWarn (QString const& title, QString const& detail, QString const& fixText, bool canFix)
  {
    title_->setText (title);
    detail_->setText (detail);
    fix_->setText (fixText);
    fix_->setVisible (canFix);
    autoClose_->stop ();   // l'avviso resta finche' non si corregge o si chiude
    present (true);
  }

  void ClockPopup::setUndoVisible (bool on) {undo_->setVisible (on);}

  void ClockPopup::setAutoFix (bool on)
  {
    QSignalBlocker block {auto_};
    auto_->setChecked (on);
  }

  void ClockPopup::setDetailTip (QString const& tip)
  {
    setToolTip (tip);
    detail_->setToolTip (tip);
  }

  void ClockPopup::present (bool warn)
  {
    QString const edge = warn ? QStringLiteral ("#c0392b") : QStringLiteral ("#4f8a4f");
    QString const css = QStringLiteral (
        "QFrame#nbmClockPopup {background: #23272b; border: 2px solid %1; border-radius: 6px;}"
        "QLabel#nbmClockPopupTitle {color: white; font-weight: 700; font-size: 11pt;}"
        "QLabel#nbmClockPopupDetail {color: #d8d8d8;}"
        "QCheckBox#nbmClockPopupAuto {color: #d8d8d8;}"
        "QPushButton#nbmClockPopupFix {color: #1d1d1d; background: #ffd76a; border: none; border-radius: 3px; padding: 3px 10px; font-weight: 700;}"
        "QPushButton#nbmClockPopupUndo {color: #d8d8d8; background: transparent; border: 1px solid #6b6b6b; border-radius: 3px; padding: 3px 10px;}"
        "QPushButton#nbmClockPopupClose {color: white; background: transparent; border: none; font-weight: 700;}"
        "QPushButton#nbmClockPopupClose:hover {background: %1; border-radius: 3px;}").arg (edge);
    if (styleSheet () != css) setStyleSheet (css);
    // larghezza fissa e testo a capo: l'altezza va dal layout per quella larghezza (adjustSize la sbagliava e
    // tagliava le ultime righe del testo)
    layout ()->activate ();
    int const h = layout ()->hasHeightForWidth () ? layout ()->totalHeightForWidth (width ()) : sizeHint ().height ();
    resize (width (), qMax (h, sizeHint ().height ()));
    place ();
    if (!isVisible ()) show ();
    raise ();
    // foto delle prove (solo con NBM_TEST_GUI=1): NBM_GRAB_CLOCK=<cartella> salva ogni popup mostrato, numerato
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_GRAB_CLOCK"))
      {
        static int shot = 0;
        QString const file = QStringLiteral ("%1/orologio-%2.png").arg (qEnvironmentVariable ("NBM_GRAB_CLOCK")).arg (++shot);
        QTimer::singleShot (600, this, [this, file] {if (isVisible ()) grab ().save (file);});
      }
  }

  void ClockPopup::place ()
  {
    if (!main_) return;
    // in alto a destra della finestra principale, sotto il menu; dentro lo schermo
    QRect const g = main_->geometry ();
    QPoint p {g.right () - width () - 16, g.top () + 40};
    if (auto * s = main_->screen ())
      {
        QRect const a = s->availableGeometry ();
        p.setX (qBound (a.left (), p.x (), qMax (a.left (), a.right () - width ())));
        p.setY (qBound (a.top (), p.y (), qMax (a.top (), a.bottom () - height ())));
      }
    if (pos () != p) move (p);
  }

  bool ClockPopup::eventFilter (QObject * o, QEvent * e)
  {
    if (o == main_ && isVisible ())
      switch (e->type ())
        {
        case QEvent::Move:
        case QEvent::Resize:
        case QEvent::Show:
          place ();
          break;
        default:
          break;
        }
    return QFrame::eventFilter (o, e);
  }
}
