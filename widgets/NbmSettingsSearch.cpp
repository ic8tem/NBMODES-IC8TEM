// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 233: casella «Cerca nelle impostazioni». Vedi NbmSettingsSearch.hpp.
#include "NbmSettingsSearch.hpp"

#include <QAbstractItemView>
#include <QBoxLayout>
#include <QCheckBox>
#include <QCompleter>
#include <QFrame>
#include <QKeyEvent>
#include <QRegularExpression>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QTabWidget>
#include <QTimer>
#include <QToolBox>

#include <algorithm>

#include "Logger.hpp"
#include "NbmDecodiumIdeas.hpp"

namespace nbm
{
  namespace
  {
    // ultima riga utile di un testo (le etichette lunghe a capo diventano una riga sola)
    QString plain (QString const& t)
    {
      auto s = t;
      s.replace (QStringLiteral ("<br>"), QStringLiteral (" ")).replace (QStringLiteral ("<br/>"), QStringLiteral (" "))
        .replace (QStringLiteral ("<br />"), QStringLiteral (" "));
      static QRegularExpression const tags {QStringLiteral ("<[^>]*>")};   // revisione: una volta sola (PC lenti)
      s.remove (tags);
      s.replace (QStringLiteral ("&amp;"), QStringLiteral ("&")).replace (QStringLiteral ("&nbsp;"), QStringLiteral (" "));
      s.replace (QStringLiteral ("&&"), QStringLiteral ("\x01"));
      s.remove (QLatin1Char ('&'));
      s.replace (QChar {0x01}, QLatin1Char ('&'));
      s = s.simplified ();
      if (s.endsWith (QLatin1Char (':'))) s.chop (1);
      if (s.size () > 70) s = s.left (67) + QStringLiteral ("…");
      return s;
    }
  }

  namespace
  {
    // voce 855: come isVisibleTo, ma le linguette interne chiuse contano come visibili (si aprono scegliendo la voce)
    bool shownInPage (QWidget const * w, QWidget const * page)
    {
      for (auto const * p = w; p && p != page; p = p->parentWidget ())
        {
          auto const * stack = qobject_cast<QStackedWidget const *> (p->parentWidget ());
          if (p->isHidden () && !(stack && qobject_cast<QTabWidget const *> (stack->parentWidget ()))) return false;
        }
      return true;
    }
  }

  void showInnerTabs (QWidget * target, QWidget const * stop)
  {
    for (auto * child = target; child && child != stop; child = child->parentWidget ())
      if (auto * stack = qobject_cast<QStackedWidget *> (child->parentWidget ()))
        if (auto * tw = qobject_cast<QTabWidget *> (stack->parentWidget ())) tw->setCurrentWidget (child);
  }

  SettingsSearch::SettingsSearch (QTabWidget * tabs, QWidget * parent)
    : QWidget {parent}
    , tabs_ {tabs}
    , edit_ {new QLineEdit {this}}
    , completer_ {new QCompleter {this}}
    , model_ {new QStandardItemModel {this}}
  {
    setObjectName (QStringLiteral ("nbmSettingsSearch"));
    auto * h = new QHBoxLayout {this};
    h->setContentsMargins (0, 0, 0, 0);
    edit_->setObjectName (QStringLiteral ("nbmSettingsSearchEdit"));
    edit_->setPlaceholderText (tr ("Search the settings (e.g. PTT, serial port, UDP)…"));
    edit_->setClearButtonEnabled (true);
    edit_->setToolTip (tr ("Type one or more words: the list shows the matching settings; choose one to open its "
                           "tab and see the field flash."));
    h->addWidget (edit_, 1);
    completer_->setModel (model_);
    completer_->setCompletionMode (QCompleter::UnfilteredPopupCompletion);
    completer_->setCaseSensitivity (Qt::CaseInsensitive);
    completer_->setMaxVisibleItems (12);
    completer_->setWidget (edit_);   // niente setCompleter: il testo scritto non viene sostituito dalla scelta
    connect (edit_, &QLineEdit::textEdited, this, &SettingsSearch::refresh);
    // revisione: Invio con l'elenco chiuso va al primo risultato e non arriva alla finestra (che chiuderebbe le
    // Impostazioni con OK); con l'elenco aperto lo gestisce il QCompleter (activated), una volta sola
    edit_->installEventFilter (this);
    connect (completer_, QOverload<QModelIndex const&>::of (&QCompleter::activated), this, [this] (QModelIndex const& i) {
        go (i.data (Qt::UserRole).toInt ());
      });
  }

  bool SettingsSearch::eventFilter (QObject * o, QEvent * e)
  {
    if (o == edit_ && e->type () == QEvent::KeyPress)
      {
        auto const key = static_cast<QKeyEvent *> (e)->key ();
        if (key == Qt::Key_Return || key == Qt::Key_Enter)
          {
            if (!completer_->popup ()->isVisible () && model_->rowCount ())
              go (model_->item (0)->data (Qt::UserRole).toInt ());
            return true;
          }
      }
    return QWidget::eventFilter (o, e);
  }

  void SettingsSearch::rebuild ()
  {
    entries_.clear ();
    for (int t = 0; t < tabs_->count (); ++t)
      {
        auto * page = tabs_->widget (t);
        if (!page) continue;
        QString const tabName = plain (tabs_->tabText (t));
        auto add = [&] (QWidget * target, QWidget * focus, QString const& text, QString const& tip) {
            auto const p = plain (text);
            if (p.size () < 2) return;
            Entry e;
            e.target = target;
            e.focus = focus ? focus : target;
            // riquadro che la contiene, se c'e': «Radio › Controllo CAT › Porta seriale»
            QString group;
            for (auto * a = target->parentWidget (); a && a != page; a = a->parentWidget ())
              if (auto * g = qobject_cast<QGroupBox *> (a); g && !g->title ().isEmpty () && g != target)
                {group = plain (g->title ()); break;}
            e.shown = tabName + QStringLiteral (" › ") + (group.isEmpty () ? QString {} : group + QStringLiteral (" › ")) + p;
            e.norm = search::normalize (p + QLatin1Char (' ') + group);
            e.tipNorm = search::normalize (tip);
            entries_ << e;
          };
        for (auto * w : page->findChildren<QWidget *> ())
          {
            if (w == this || isAncestorOf (w) || !shownInPage (w, page)) continue;
            if (auto * inner = qobject_cast<QTabWidget *> (w))   // voce 855: anche il nome delle linguette interne
              for (int k = 0; k < inner->count (); ++k) add (inner->widget (k), nullptr, inner->tabText (k), QString {});
            if (auto * l = qobject_cast<QLabel *> (w))
              {
                if (l->text ().isEmpty () || !l->pixmap (Qt::ReturnByValue).isNull ()) continue;
                add (l, l->buddy (), l->text (), l->buddy () ? l->buddy ()->toolTip () : l->toolTip ());
              }
            else if (qobject_cast<QCheckBox *> (w) || qobject_cast<QRadioButton *> (w) || qobject_cast<QPushButton *> (w))
              {
                auto * b = static_cast<QAbstractButton *> (w);
                add (b, b, b->text (), b->toolTip ());
              }
            else if (auto * g = qobject_cast<QGroupBox *> (w))
              {
                if (!g->title ().isEmpty ()) add (g, g, g->title (), g->toolTip ());
              }
          }
      }
    dirty_ = false;
  }

  void SettingsSearch::refresh (QString const& text)
  {
    if (text.trimmed ().isEmpty ()) {model_->clear (); dirty_ = true; return;}
    if (dirty_) rebuild ();
    auto const q = search::normalize (text);
    struct Hit {int score; int entry;};
    QVector<Hit> hits;
    for (int i = 0; i < entries_.size (); ++i)
      {
        if (!entries_[i].target) continue;
        int sc = search::score (q, entries_[i].norm);
        if (!sc) sc = search::score (q, entries_[i].tipNorm) / 3;   // trovato solo nel fumetto: vale meno
        if (sc > 0) hits << Hit {sc, i};
      }
    std::stable_sort (hits.begin (), hits.end (), [] (Hit const& a, Hit const& b) {return a.score > b.score;});
    model_->clear ();
    QStringList seen;
    for (auto const& h : hits)
      {
        auto const& shown = entries_[h.entry].shown;
        if (seen.contains (shown)) continue;   // la stessa voce due volte (etichetta e casella)
        seen << shown;
        auto * item = new QStandardItem {shown};
        item->setData (h.entry, Qt::UserRole);
        model_->appendRow (item);
        if (model_->rowCount () >= 40) break;
      }
    if (!model_->rowCount ())
      {
        auto * item = new QStandardItem {tr ("(nothing found)")};
        item->setData (-1, Qt::UserRole);
        item->setEnabled (false);
        model_->appendRow (item);
      }
    completer_->complete ();
  }

  void SettingsSearch::go (int entry)
  {
    if (entry < 0 || entry >= entries_.size () || !entries_[entry].target) return;
    auto * target = entries_[entry].target.data ();
    // scheda e sottoschede che la contengono
    QWidget * child = target;
    for (auto * a = target->parentWidget (); a; child = a, a = a->parentWidget ())
      {
        if (auto * stack = qobject_cast<QStackedWidget *> (a))
          {
            if (auto * tw = qobject_cast<QTabWidget *> (stack->parentWidget ())) tw->setCurrentWidget (child);
            else stack->setCurrentWidget (child);
          }
        if (a == tabs_) break;
      }
    LOG_INFO ("Cerca nelle impostazioni (voce 233): «" << edit_->text ().toStdString () << "» -> «"
              << entries_[entry].shown.toStdString () << "»");
    QPointer<QWidget> t {target};
    QPointer<QWidget> f {entries_[entry].focus};
    QTimer::singleShot (0, this, [this, t, f] {   // dopo il cambio di scheda, a disposizione rifatta
        if (!t) return;
        for (auto * a = t->parentWidget (); a; a = a->parentWidget ())
          if (auto * sa = qobject_cast<QScrollArea *> (a)) sa->ensureWidgetVisible (t, 20, 40);
        QTimer::singleShot (0, this, [this, t, f] {
            if (!t) return;
            flash (t);
            if (f && f->isEnabled () && f->focusPolicy () != Qt::NoFocus) f->setFocus (Qt::OtherFocusReason);
          });
      });
  }

  void SettingsSearch::flash (QWidget * w)
  {
    auto * win = w->window ();
    auto * frame = new QFrame {win};
    frame->setAttribute (Qt::WA_TransparentForMouseEvents);
    frame->setStyleSheet (QStringLiteral ("QFrame {border: 3px solid #ff8c00; border-radius: 4px; background: transparent;}"));
    auto const topLeft = w->mapTo (win, QPoint {0, 0});
    frame->setGeometry (QRect {topLeft - QPoint {4, 4}, w->size () + QSize {8, 8}});
    frame->show ();
    frame->raise ();
    // due lampeggi, poi sparisce
    for (int i = 1; i <= 3; ++i)
      QTimer::singleShot (i * 350, frame, [frame, i] {frame->setVisible (i % 2 == 0);});
    QTimer::singleShot (1700, frame, &QObject::deleteLater);
  }

  SettingsSearch * installSettingsSearch (QTabWidget * tabs)
  {
    auto * dlg = tabs ? tabs->parentWidget () : nullptr;
    auto * box = dlg ? qobject_cast<QBoxLayout *> (dlg->layout ()) : nullptr;
    if (!box) return nullptr;
    auto * s = new SettingsSearch {tabs, dlg};
    box->insertWidget (std::max (0, box->indexOf (tabs)), s);
    return s;
  }
}
