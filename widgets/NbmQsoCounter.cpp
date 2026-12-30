// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 818). Vedi NbmQsoCounter.hpp
#include "NbmQsoCounter.hpp"

#include <algorithm>

#include <QChildEvent>
#include <QCheckBox>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPushButton>
#include <QRadioButton>
#include <QStatusBar>
#include <QVBoxLayout>

#include "NbmClockFix.hpp"

namespace nbm
{
  namespace qsocount
  {
    namespace
    {
      int constexpr kMargin = 10;   // px vuoti ai due lati della scritta
    }

    QPair<int, int> widestGap (int width, QList<QPair<int, int>> taken)
    {
      std::sort (taken.begin (), taken.end ());
      QPair<int, int> best {0, 0};
      int from {0};
      auto const look = [&] (int to) {if (to - from > best.second - best.first) best = {from, to};};
      for (auto const& t : taken)
        {
          look (std::min (t.first, width));
          from = std::max (from, t.second);
        }
      look (width);
      return best;
    }

    // ---- Label ----
    Label::Label (QWidget * host)
      : QLabel {host}
    {
      setObjectName (QStringLiteral ("nbmQsoCount"));
      setTextFormat (Qt::PlainText);
      setAlignment (Qt::AlignCenter);
      setCursor (Qt::PointingHandCursor);
      setAttribute (Qt::WA_LayoutUsesWidgetRect);
      hide ();
    }

    // fermata qui: MainWindow::mousePressEvent, con la frequenza o Accorda selezionati, muove la radio
    void Label::mousePressEvent (QMouseEvent * e)
    {
      e->accept ();
    }

    void Label::mouseReleaseEvent (QMouseEvent * e)
    {
      if (e->button () == Qt::LeftButton && rect ().contains (e->pos ())) Q_EMIT clicked ();
      e->accept ();
    }

    // ---- Counter ----
    Counter::Counter (QObject * parent)
      : QObject {parent}
    {
      soon_.setSingleShot (true);
      soon_.setInterval (0);
      connect (&soon_, &QTimer::timeout, this, &Counter::refresh);
    }

    void Counter::addPlace (QWidget * host, bool first)
    {
      if (!host) return;
      for (auto const& l : labels_) if (l && l->parentWidget () == host) return;
      auto * label = new Label {host};
      label->lower ();   // l'avviso breve (voce 581) ci passa sopra
      connect (label, &Label::clicked, this, &Counter::clicked);
      host->installEventFilter (this);
      // voce 819: un pezzo accanto puo' spostarsi o allargarsi senza che la fascia riceva niente (layout rifatto sul posto): la
      // scritta gli restava sopra
      for (auto * child : host->children ()) watch (child);
      // vista JTDX: il messaggio della barra di stato e' disegnato sul fondo, sotto la scritta
      if (auto * bar = qobject_cast<QStatusBar *> (host)) connect (bar, &QStatusBar::messageChanged, this, &Counter::refresh);
      if (first) labels_.prepend (label); else labels_ << label;
      refreshSoon ();
    }

    void Counter::watch (QObject * child)
    {
      auto * w = qobject_cast<QWidget *> (child);
      if (w && !w->isWindow () && !qobject_cast<Label *> (w)) w->installEventFilter (this);
    }

    void Counter::present (QString const& full, QString const& brief, QString const& tip)
    {
      if (full == full_ && brief == brief_ && tip == tip_) return;
      full_ = full;
      brief_ = brief;
      tip_ = tip;
      refresh ();
    }

    bool Counter::put (Label * label, QString const& text)
    {
      auto * host = label->parentWidget ();
      if (!host || !host->isVisible () || text.isEmpty ()) return false;
      QList<QPair<int, int>> taken;
      auto const take = [&taken] (QRect const& r) {if (!r.isEmpty ()) taken << qMakePair (r.left (), r.right () + 1);};
      for (auto * child : host->children ())
        if (auto * w = qobject_cast<QWidget *> (child))
          if (w != label && !w->isHidden () && !w->isWindow () && w->objectName () != QLatin1String ("nbmNotice")) take (w->geometry ());
      if (auto * menu = qobject_cast<QMenuBar *> (host))
        for (auto * a : menu->actions ()) if (a->isVisible ()) take (menu->actionGeometry (a));
      auto const gap = widestGap (host->width (), taken);
      label->ensurePolished ();
      auto const m = label->contentsMargins ();
      int const w = label->fontMetrics ().horizontalAdvance (text) + m.left () + m.right () + 4;
      if (gap.second - gap.first < w + 2 * kMargin) return false;
      int const x = host->layoutDirection () == Qt::RightToLeft ? gap.first + kMargin : gap.second - kMargin - w;
      QRect const at {x, 0, w, host->height ()};
      if (label->text () != text) label->setText (text);
      if (label->toolTip () != tip_) label->setToolTip (tip_);
      if (label->geometry () != at) label->setGeometry (at);
      if (label->isHidden ()) label->show ();
      return true;
    }

    void Counter::refresh ()
    {
      soon_.stop ();
      Label * shown {nullptr};
      bool wait {false};   // un messaggio nella barra di stato: si aspetta che finisca, senza saltare in un altro posto
      for (auto const& l : labels_)
        if (l)
          if (auto * bar = qobject_cast<QStatusBar *> (l->parentWidget ()))
            wait = wait || (bar->isVisible () && !bar->currentMessage ().isEmpty ());
      if (!wait)
        for (auto const& text : {full_, brief_})
          for (auto const& l : labels_)
            if (l && !shown && put (l, text)) shown = l;
      for (auto const& l : labels_) if (l && l != shown && !l->isHidden ()) l->hide ();
    }

    void Counter::refreshSoon ()
    {
      if (!soon_.isActive ()) soon_.start ();   // tante modifiche insieme, un conto solo, a disposizione finita
    }

    bool Counter::eventFilter (QObject * o, QEvent * e)
    {
      if (e->type () == QEvent::ChildPolished)
        {
          watch (static_cast<QChildEvent *> (e)->child ());
          return QObject::eventFilter (o, e);
        }
      switch (e->type ())
        {
        case QEvent::Move:
        case QEvent::Resize:
        case QEvent::LayoutRequest:
        case QEvent::Show:
        case QEvent::Hide:
        case QEvent::ShowToParent:
        case QEvent::HideToParent:
        case QEvent::ActionAdded:
        case QEvent::ActionRemoved:
        case QEvent::ActionChanged:
        case QEvent::StyleChange:
        case QEvent::FontChange:
          if (!full_.isEmpty ()) refreshSoon ();
          break;
        default: break;
        }
      return QObject::eventFilter (o, e);
    }

    // ---- Window ----
    Window::Window (Choice const& choice, QDateTime const& now, QWidget * parent, QString const& counts)
      : QDialog {parent}
      , on_ {new QCheckBox {tr ("Show the counter"), this}}
      , all_ {new QRadioButton {tr ("Whole log"), this}}
      , since_ {new QRadioButton {tr ("Since (UTC):"), this}}
      , from_ {new QDateTimeEdit {this}}
    {
      setObjectName (QStringLiteral ("nbmQsoCountWindow"));
      setWindowTitle (tr ("QSO and grid counter"));
      setWindowFlags (windowFlags () & ~Qt::WindowContextHelpButtonHint);
      from_->setObjectName (QStringLiteral ("nbmQsoCountFrom"));
      from_->setTimeSpec (Qt::UTC);
      from_->setDisplayFormat (QStringLiteral ("yyyy-MM-dd HH:mm"));
      from_->setCalendarPopup (true);
      auto const minute = [] (QDateTime const& t) {return QDateTime::fromSecsSinceEpoch (t.toSecsSinceEpoch () / 60 * 60, Qt::UTC);};
      from_->setDateTime (minute (choice.from.isValid () ? choice.from : now));
      on_->setChecked (choice.on);
      (choice.from.isValid () ? since_ : all_)->setChecked (true);
      auto * fresh = new QPushButton {tr ("From now"), this};
      fresh->setObjectName (QStringLiteral ("nbmQsoCountNow"));
      fresh->setAutoDefault (false);
      fresh->setToolTip (tr ("Starts counting from this minute, for example at the start of a contest"));
      connect (fresh, &QPushButton::clicked, this, [this, minute] {
          from_->setDateTime (minute (nbm::clockfix::nowUtc ()));
          since_->setChecked (true);
        });
      connect (from_, &QDateTimeEdit::dateTimeChanged, since_, [this] {since_->setChecked (true);});
      auto * row = new QHBoxLayout;
      row->addWidget (since_);
      row->addWidget (from_);
      row->addWidget (fresh);
      row->addStretch (1);
      auto * note = new QLabel {tr ("Grids are counted by their first 4 characters: JO32cg and JO32 are the same grid."), this};
      note->setWordWrap (true);
      auto * buttons = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this};
      connect (buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
      connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
      auto * l = new QVBoxLayout {this};
      if (!counts.isEmpty ())
        {
          auto * text = new QLabel {counts, this};
          text->setObjectName (QStringLiteral ("nbmQsoCountNumbers"));
          text->setTextFormat (Qt::PlainText);
          l->addWidget (text);
        }
      l->addWidget (on_);
      l->addWidget (all_);
      l->addLayout (row);
      l->addWidget (note);
      l->addWidget (buttons);
    }

    Choice Window::choice () const
    {
      return {on_->isChecked (), since_->isChecked () ? from_->dateTime () : QDateTime {}};
    }
  }
}
