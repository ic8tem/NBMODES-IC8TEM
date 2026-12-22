// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 581. Vedi NbmNotices.hpp
#include "NbmNotices.hpp"

#include <QDialogButtonBox>
#include <QEvent>
#include <QListWidget>
#include <QMouseEvent>
#include <QProgressBar>
#include <QRegularExpression>
#include <QScrollBar>
#include <QStatusBar>
#include <QStatusTipEvent>
#include <QVBoxLayout>

namespace nbm
{
  namespace notices
  {
    namespace
    {
      char const * const kRed = "nbmNoticeRed";
    }

    void showRed (QStatusBar * bar, QString const& text, int ms)
    {
      if (!bar) return;
      bar->setProperty (kRed, true);
      bool const same = bar->currentMessage () == text;
      bar->showMessage (text, ms);   // messageChanged parte qui dentro, ma non se il testo e' quello di prima
      if (same) Q_EMIT bar->messageChanged (text);
      bar->setProperty (kRed, false);
    }

    bool sameButNumbers (QString const& a, QString const& b)
    {
      static QRegularExpression const number {QStringLiteral ("\\b\\d+(?:[.,]\\d+)?\\b")};
      return QString {a}.replace (number, QStringLiteral ("#")) == QString {b}.replace (number, QStringLiteral ("#"));
    }

    // ---- Strip ----
    Strip::Strip (QWidget * host, QString const& after, QStringList const& before)
      : QLabel {host}
      , after_ {after}
      , before_ {before}
      , bar_ {qobject_cast<QProgressBar *> (host)}
    {
      setObjectName (QStringLiteral ("nbmNotice"));
      setTextFormat (Qt::PlainText);
      setIndent (0);   // solo il margine del foglio di stile, contato in write ()
      setCursor (Qt::PointingHandCursor);
      setAlignment (bar_ ? Qt::AlignCenter : Qt::AlignVCenter | Qt::AlignLeft);
      setAutoFillBackground (!bar_);
      setProperty ("nbmOverBar", !bar_.isNull ());
      hide ();
    }

    void Strip::present (Notice const& n)
    {
      notice_ = n;
      auto const css = n.red ? QStringLiteral ("QLabel#nbmNotice {background: #ff6666; color: #000000; font-weight: 600; border-radius: 4px; padding: 0 6px;}")
        : QStringLiteral ("QLabel#nbmNotice {font-weight: 600; padding: 0 6px;}");
      if (styleSheet () != css) setStyleSheet (css);
      place ();
      raise ();
      if (isHidden ()) show ();
      coverBar (true);
    }

    void Strip::withdraw ()
    {
      if (isHidden ()) return;
      hide ();
      coverBar (false);
    }

    // la barra del periodo tiene l'ora scritta nel suo formato: finche' c'e' l'avviso resta senza scritta (la rimette da sola
    // il giro che la aggiorna, MainWindow, appena la proprieta' torna falsa)
    void Strip::coverBar (bool on)
    {
      if (!bar_) return;
      bar_->setProperty ("nbmNoticeOn", on);
      bar_->setProperty ("nbmBarText", QString {});
      if (on) bar_->setFormat (QString {});
    }

    void Strip::place ()
    {
      auto * host = parentWidget ();
      if (!host) return;
      auto area = host->rect ();
      if (!bar_)
        {
          int left = area.left () + 8, right = area.right () - 8;
          if (auto * w = after_.isEmpty () ? nullptr : host->findChild<QWidget *> (after_))
            if (!w->isHidden ()) left = w->geometry ().right () + 8;
          for (auto const& name : before_)
            if (auto * w = host->findChild<QWidget *> (name))
              if (!w->isHidden ()) right = qMin (right, w->geometry ().left () - 8);
          // una riga sotto il bordo alto: la linea del riquadro resta
          area = QRect {QPoint {left, area.top () + 1}, QPoint {qMax (left, right), area.bottom ()}};
        }
      if (geometry () != area) setGeometry (area);
      write ();
    }

    void Strip::write ()
    {
      auto const line = notice_.when.toString (QStringLiteral ("hh:mm:ss")) + QStringLiteral ("  ") + notice_.text.simplified ();
      ensurePolished ();
      auto const shown = fontMetrics ().elidedText (line, Qt::ElideRight, qMax (0, width () - 14));
      if (text () != shown) setText (shown);
      auto const tip = notice_.text + QLatin1Char ('\n') + tr ("Click: the last notices");
      if (toolTip () != tip) setToolTip (tip);
    }

    void Strip::mouseReleaseEvent (QMouseEvent * e)
    {
      if (e->button () == Qt::LeftButton && rect ().contains (e->pos ())) Q_EMIT clicked ();
      e->accept ();   // non al riquadro sotto
    }

    // ---- Board ----
    Board::Board (QStatusBar * bar, QObject * parent)
      : QObject {parent}
      , bar_ {bar}
      , clock_ {[] {return QDateTime::currentDateTimeUtc ();}}
    {
      longest_.setSingleShot (true);
      connect (&longest_, &QTimer::timeout, this, [this] {
          active_ = false;
          // tolto anche dalla barra nascosta: lo stesso avviso, ripetuto dopo, e' di nuovo un avviso
          if (bar_ && bar_->isHidden () && !bar_->currentMessage ().isEmpty ()) bar_->clearMessage ();
          refresh ();
        });
      if (!bar) return;
      connect (bar, &QStatusBar::messageChanged, this, &Board::message);
      bar->installEventFilter (this);
      if (bar->window () != bar) bar->window ()->installEventFilter (this);   // i suggerimenti del mouse passano di li'
      if (!bar->currentMessage ().isEmpty ()) message (bar->currentMessage ());   // scritto prima di arrivare qui
    }

    void Board::addPlace (QWidget * host, QString const& after, QStringList const& before, bool first)
    {
      if (!host) return;
      auto * strip = new Strip {host, after, before};
      connect (strip, &Strip::clicked, this, &Board::clicked);
      host->installEventFilter (this);
      if (first) strips_.prepend (strip); else strips_ << strip;
      refresh ();
    }

    void Board::message (QString const& text)
    {
      if (tip_) return;
      if (text.trimmed ().isEmpty ())   // scaduto o tolto da chi l'aveva scritto
        {
          active_ = false;
          longest_.stop ();
          refresh ();
          return;
        }
      Notice const n {clock_ (), text, bar_ && bar_->property (kRed).toBool ()};
      // un conto (ogni secondo, o ogni 5 s quello del TCI caduto), o lo stesso rifiuto ripetuto mentre si vede ancora: una riga sola, con l'ora nuova
      bool const countdown = active_ && !history_.isEmpty () && history_.first ().red == n.red
        && (history_.first ().text == text
            || (sameButNumbers (history_.first ().text, text) && history_.first ().when.secsTo (n.when) <= 6));
      if (countdown) history_.first () = n;
      else history_.prepend (n);
      while (history_.size () > kKept) history_.removeLast ();
      active_ = true;
      longest_.start (kLongestMs);
      refresh ();
      Q_EMIT changed ();
    }

    void Board::refresh ()
    {
      // vista JTDX: la barra di stato si vede e l'avviso e' gia' li'
      bool wanted = active_ && !history_.isEmpty () && bar_ && bar_->isHidden ();
      for (auto const& strip : strips_)
        {
          if (!strip) continue;
          auto * host = strip->parentWidget ();
          if (wanted && host && host->isVisible ())
            {
              strip->present (history_.first ());
              wanted = false;   // un posto solo
            }
          else strip->withdraw ();
        }
    }

    bool Board::eventFilter (QObject * o, QEvent * e)
    {
      switch (e->type ())
        {
        case QEvent::StatusTip:
          // QMainWindow scrive nella barra di stato il suggerimento della voce sotto il mouse, anche vuoto: cancellerebbe
          // l'avviso. A barra nascosta non lo ha mai visto nessuno; nella vista JTDX si scrive come prima
          if (!bar_ || o != bar_->window ()) break;
          if (!bar_->isHidden ())
            {
              tip_ = true;
              bar_->showMessage (static_cast<QStatusTipEvent *> (e)->tip ());
              tip_ = false;
            }
          return true;
        case QEvent::Resize:
        case QEvent::LayoutRequest:
        case QEvent::Show:
        case QEvent::Hide:
        case QEvent::ShowToParent:
        case QEvent::HideToParent:
          if (active_ && !refreshPending_)
            {
              refreshPending_ = true;
              QTimer::singleShot (0, this, [this] {
                  refreshPending_ = false;
                  refresh ();
                });
            }
          break;
        default: break;
        }
      return QObject::eventFilter (o, e);
    }

    // ---- Window ----
    Window::Window (Board * board, QWidget * parent)
      : QDialog {parent}
      , board_ {board}
      , list_ {new QListWidget {this}}
    {
      setObjectName (QStringLiteral ("nbmNoticesWindow"));
      setWindowTitle (tr ("Last notices"));
      setWindowFlags (windowFlags () & ~Qt::WindowContextHelpButtonHint);
      auto * l = new QVBoxLayout {this};
      list_->setWordWrap (true);
      list_->setSelectionMode (QAbstractItemView::NoSelection);
      list_->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
      l->addWidget (list_);
      auto * note = new QLabel {tr ("UTC time. The newest is at the top; in red what was refused or failed."), this};
      note->setWordWrap (true);
      l->addWidget (note);
      auto * buttons = new QDialogButtonBox {QDialogButtonBox::Close, this};
      connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
      l->addWidget (buttons);
      resize (560, 360);
      if (board) connect (board, &Board::changed, this, &Window::fill);
      fill ();
    }

    void Window::fill ()
    {
      int const at = list_->verticalScrollBar ()->value ();   // chi legge un avviso vecchio resta dov'e'
      list_->clear ();
      if (!board_) return;
      for (auto const& n : board_->history ())
        {
          auto * item = new QListWidgetItem {n.when.toString (QStringLiteral ("hh:mm:ss")) + QStringLiteral ("  ") + n.text, list_};
          if (!n.red) continue;
          item->setBackground (QColor {0xff, 0x66, 0x66});
          item->setForeground (QColor {Qt::black});
        }
      if (!list_->count ()) new QListWidgetItem {tr ("No notices yet."), list_};
      list_->doItemsLayout ();
      list_->verticalScrollBar ()->setValue (at);
    }
  }
}

#include "moc_NbmNotices.cpp"
