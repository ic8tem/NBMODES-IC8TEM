#include "SplashScreen.hpp"

#include <QPixmap>
#include <QVBoxLayout>
#include <QCheckBox>
#include <QCoreApplication>
#include <QEvent>
#include <QKeyEvent>

#include "revision_utils.hpp"
#include "pimpl_impl.hpp"

#include "moc_SplashScreen.cpp"

class SplashScreen::impl
{
public:
  impl ()
    // IC8TEM-Claude (17/12, voce 489): la scritta era fissa in inglese, ora si traduce («Non mostrare più»)
    : checkbox_ {QCoreApplication::translate ("SplashScreen", "Do not show this again")}
  {
    main_layout_.addStretch ();
    main_layout_.addWidget (&checkbox_, 0, Qt::AlignRight);
  }

  QVBoxLayout main_layout_;
  QCheckBox checkbox_;
};

SplashScreen::SplashScreen ()
  : QSplashScreen {QPixmap {":/splash.png"}, Qt::WindowStaysOnTopHint}
{
  setLayout (&m_->main_layout_);

  setObjectName ("SplashScreen");
  setWindowTitle (QCoreApplication::translate ("SplashScreen", "NBMODES-IC8TEM — Welcome"));
  setAccessibleName (windowTitle ());
  setAccessibleDescription (
    QCoreApplication::translate ("SplashScreen",
      "NBMODES-IC8TEM startup information. Esc to close."));
  m_->checkbox_.setObjectName ("doNotShowSplashAgain");
  m_->checkbox_.setAccessibleName (m_->checkbox_.text ());

  // A QSplashScreen is a non-activating window and never becomes the key
  // window, so a key press event override would never fire. Filter the
  // application instead so Escape dismisses the splash regardless of which
  // window holds focus, giving keyboard and assistive-tech users a dismiss
  // path that the mouse-only click-to-dismiss does not.
  QCoreApplication::instance ()->installEventFilter (this);

  showMessage ("<h2>" + QString {"NBMODES-IC8TEM v" +
        QCoreApplication::applicationVersion() + " " +
        revision ()}.simplified () + "</h2>"
    "di Costantino Cerrotta, IC8TEM &mdash; basato su WSJT-X 3.3.0-beta8 (K1JT e WSJT Development Group)<br />"
    "Segnalazioni: https://github.com/ic8tem/NBMODES-IC8TEM/issues<br />"
    "(salva i file .wav quando serve)<br /><br />"
    "<b>Crediti e licenze nel menu Aiuto &rsaquo; Informazioni.</b><br />"
    "<img src=\":/icon_128x128.png\" />"
    "<img src=\":/gpl-v3-logo.svg\" height=\"80\" />", Qt::AlignCenter);
  connect (&m_->checkbox_, &QCheckBox::stateChanged, [this] (int s) {
      if (Qt::Checked == s) Q_EMIT disabled ();
    });
}

SplashScreen::~SplashScreen ()
{
}

// IC8TEM-Claude (17/12, voce 489, IC8TEM: «non funziona il tickbox di eliminazione dal prossimo avvio»): quando
// all'avvio si apre una finestra modale (primo avvio, messaggi con exec, domande) Qt disabilita tutte le altre
// finestre, anche questa, che pero' resta in primo piano (WindowStaysOnTopHint) fino ai 20 s di MainWindow. Prova
// del 17/12 su una copia della 1.10.0 (--test-mode --force-setup): dalla comparsa della finestra del primo avvio la
// schermata risulta disabilitata per Windows per 15 s, la casella non riceve piu' i clic del mouse e la schermata
// copre la finestra a cui si deve rispondere. Qt manda WindowBlocked proprio in quel momento: si nasconde, come gia'
// fa MainWindow prima di alcuni messaggi d'errore (m_splash->hide ()). Le finestre modali solo verso un'altra
// finestra (WindowModal) non la bloccano: per quelle non arriva niente e la schermata resta.
bool SplashScreen::event (QEvent * e)
{
  if (QEvent::WindowBlocked == e->type () && isVisible ())
    {
      hide ();
    }
  return QSplashScreen::event (e);
}

bool SplashScreen::eventFilter (QObject * object, QEvent * event)
{
  if (isVisible () && QEvent::KeyPress == event->type ()
      && Qt::Key_Escape == static_cast<QKeyEvent *> (event)->key ())
    {
      close ();
      return true;
    }
  return QSplashScreen::eventFilter (object, event);
}
