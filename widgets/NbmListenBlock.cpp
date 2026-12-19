#include "NbmListenBlock.hpp"

#include <QActionGroup>
#include <QCheckBox>
#include <QCoreApplication>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QResizeEvent>
#include <QStyle>
#include <QVBoxLayout>

#include "NbmBypass.hpp"
#include "moc_NbmListenBlock.cpp"

// IC8TEM-Claude (16/12, voce 410): vedi NbmListenBlock.hpp
namespace nbm
{
  namespace listen
  {
    namespace
    {
      enum {BDepth, BNb2, BZap, BAgcc, BFilters, BBypass, BCq, BMore};
    }

    void Hub::bind (Id id, QAbstractButton * holder, bool serie)
    {
      if (!holder) return;
      items_[id].box = holder;
      items_[id].serie = serie;
      connect (holder, &QAbstractButton::toggled, this, &Hub::changed);
    }

    void Hub::bind (Id id, QAction * holder, bool serie)
    {
      if (!holder) return;
      items_[id].action = holder;
      items_[id].serie = serie;
      connect (holder, &QAction::changed, this, &Hub::changed);   // anche abilitata/disabilitata dal modo
    }

    void Hub::bindChoice (Id id, std::function<bool ()> differs)
    {
      items_[id].differs = std::move (differs);
    }

    bool Hub::has (Id id) const {return items_[id].box || items_[id].action;}

    bool Hub::on (Id id) const
    {
      auto const& i = items_[id];
      if (i.box) return i.box->isChecked ();
      return i.action && i.action->isChecked ();
    }

    void Hub::set (Id id, bool value)
    {
      auto const& i = items_[id];
      if (value && (id == CqOnly || id == Swl) && !applies (id, mode_))
        {
          Q_EMIT changed ();   // chi ha cliccato torna allo stato vero
          return;
        }
      // l'azione si «clicca»: chi ascolta triggered (WSJT-X) e chi ascolta toggled ricevono tutti e due
      if (i.box) i.box->setChecked (value);
      else if (i.action && i.action->isChecked () != value) i.action->trigger ();
      Q_EMIT changed ();
    }

    QString Hub::toolTip (Id id) const
    {
      auto const& i = items_[id];
      if (i.box) return i.box->toolTip ();
      if (!i.action) return {};
      // una QAction senza suggerimento restituisce il proprio testo: non serve ripeterlo
      return i.action->toolTip () == i.action->text () ? QString {} : i.action->toolTip ();
    }

    void Hub::setMode (QString const& mode)
    {
      if (mode == mode_) return;
      mode_ = mode;
      Q_EMIT changed ();
    }

    int Hub::othersChanged () const
    {
      int n = 0;
      for (int k = 0; k < IdCount; ++k)
        {
          auto const id = Id (k);
          auto const& i = items_[k];
          if (inBlock (id)) continue;
          if (i.differs) {if (i.differs ()) ++n;}
          else if (has (id) && on (id) != i.serie) ++n;
        }
      return n;
    }

    QString whyNot (Id id, QString const& mode)
    {
      auto const where = modes (id);
      if (!where.isEmpty ())
        return QCoreApplication::translate ("NbmListen", "No effect in %1: it works in %2.").arg (mode, where.join (", "));
      return QCoreApplication::translate ("NbmListen", "No effect in %1.").arg (mode);
    }

    Block::Block (Hub * hub, QList<QAction *> const& depth, bool captions, QWidget * parent)
      : QWidget {parent}
      , hub_ {hub}
      , top_ {new QHBoxLayout}
      , bottom_ {new QHBoxLayout}
    {
      setObjectName (QStringLiteral ("nbmListenBlock"));
      auto * lines = new QVBoxLayout {this};
      lines->setContentsMargins (0, 0, 0, 0);
      lines->setSpacing (3);
      for (auto * l : {top_, bottom_}) {l->setSpacing (3); lines->addLayout (l);}
      // spento: l'aspetto del tema; acceso: verde come «Filtri»; grigio: in questo modo non fa niente
      // IC8TEM-Claude (19/12, voce 530, IT9SVJ: «restringere ulteriormente i bottoni»): niente margine verticale e minimo 15 px
      // (Qt aggiunge 3 px ai QToolButton dopo il minimo): 20 px con MS Shell Dlg (erano 30-33); 3 px fra i pulsanti
      setStyleSheet (QStringLiteral (
          "QToolButton {padding: 0px 6px; min-height: 15px;}"
          // la freccia sta nel testo (come nel bozzetto): quella di Qt finiva sopra il nome della profondita'
          "QToolButton#nbmListenDepth::menu-indicator {image: none; width: 0px;}"
          "QToolButton[nbmState=\"on\"] {background: #1f7a2e; color: #e9ffe9; border: 1px solid #2fa443; border-radius: 4px; font-weight: 700;}"
          "QToolButton[nbmState=\"grey\"], QToolButton[nbmState=\"greyon\"] {color: #8a919a; border: 1px dashed #8a919a; border-radius: 4px; background: transparent;}"
          "QLabel {color: #7a828c;}")
          + nbm::bypass::style (QStringLiteral ("QToolButton#nbmListenBypass")));
      if (captions)
        {
          signal_ = new QLabel {tr ("Signal"), this};
          rows_ = new QLabel {tr ("Lines"), this};
        }
      char const * const names[] {"nbmListenDepth", "nbmListenNb2", "nbmListenZap", "nbmListenAgcc", "nbmListenFilters",
                                  "nbmListenBypass", "nbmListenCq", "nbmListenMore"};
      for (int i = 0; i < 8; ++i)
        {
          auto * b = new QToolButton {this};
          b->setObjectName (QString::fromLatin1 (names[i]));
          b->setToolButtonStyle (Qt::ToolButtonTextOnly);
          b->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Fixed);
          b->setCursor (Qt::PointingHandCursor);
          button_[i] = b;
        }
      button_[BNb2]->setText (QStringLiteral ("NB2"));
      button_[BZap]->setText (QStringLiteral ("ZAP"));
      button_[BAgcc]->setText (QStringLiteral ("AGCc"));
      button_[BFilters]->setText (tr ("Filters"));
      button_[BBypass]->setText (tr ("Bypass"));
      button_[BCq]->setText (QStringLiteral ("CQ/73"));
      button_[BMore]->setText (tr ("More…"));

      // la profondita': le stesse tre azioni del menu, in una tendina
      auto * menu = new QMenu {button_[BDepth]};
      menu->setObjectName (QStringLiteral ("nbmListenDepthMenu"));
      for (auto * a : depth)
        {
          depth_ << a;
          menu->addAction (a);
          connect (a, &QAction::changed, this, &Block::sync);
        }
      button_[BDepth]->setMenu (menu);
      button_[BDepth]->setPopupMode (QToolButton::InstantPopup);

      connect (button_[BMore], &QToolButton::clicked, this, &Block::moreRequested);
      auto toggle = [this] (int b, std::function<Id ()> id) {
          button_[b]->setCheckable (true);
          connect (button_[b], &QToolButton::clicked, this, [this, id] {
              if (!hub_) return;
              auto const which = id ();
              hub_->set (which, !hub_->on (which));
              sync ();   // il clic ha gia' cambiato il pulsante: torna allo stato vero
            });
        };
      toggle (BNb2, [this] {return blockNb2 (hub_->mode ());});
      toggle (BZap, [] {return Zap;});
      toggle (BAgcc, [] {return Agcc;});
      toggle (BFilters, [] {return Filters;});
      toggle (BBypass, [] {return Bypass;});
      toggle (BCq, [] {return CqOnly;});
      button_[BFilters]->setContextMenuPolicy (Qt::CustomContextMenu);
      connect (button_[BFilters], &QWidget::customContextMenuRequested, this, [this] (QPoint const& pos) {
          Q_EMIT filtersMenuRequested (button_[BFilters]->mapToGlobal (pos));
        });
      if (hub_) connect (hub_.data (), &Hub::changed, this, &Block::sync);
      arrange (TwoRows);   // parte stretto: non allarga la colonna; con posto, resizeEvent lo mette su una riga
      sync ();
    }

    // larghezza di una riga: la scritta e i pulsanti da 'first' a 'last'
    int Block::rowWidth (int first, int last, QLabel * caption) const
    {
      int w = caption ? caption->sizeHint ().width () + top_->spacing () : 0;
      for (int i = first; i <= last; ++i) w += button_[i]->sizeHint ().width () + (i > first ? top_->spacing () : 0);
      return w;
    }

    int Block::oneRowWidth (bool captions) const
    {
      return rowWidth (BDepth, BAgcc, captions ? signal_ : nullptr) + 12 + rowWidth (BFilters, BMore, captions ? rows_ : nullptr);
    }

    int Block::twoRowsWidth () const
    {
      return qMax (rowWidth (BDepth, BAgcc, signal_), rowWidth (BFilters, BMore, rows_));
    }

    Block::Form Block::fitting (int width) const
    {
      if (width >= oneRowWidth (true)) return OneRow;
      return width >= oneRowWidth (false) ? OneRowBare : TwoRows;
    }

    void Block::arrange (Form form)
    {
      form_ = form;
      for (auto * l : {top_, bottom_})
        while (auto * item = l->takeAt (0)) delete item;   // i pulsanti restano: si tolgono solo le voci del layout
      // le due scritte larghe uguale, cosi' in due righe i pulsanti cominciano allineati
      int cw = 0;
      for (auto * c : {signal_, rows_}) if (c) cw = qMax (cw, c->sizeHint ().width ());
      for (auto * c : {signal_, rows_})
        if (c)
          {
            c->setMinimumWidth (form == TwoRows ? cw : 0);
            c->setVisible (form != OneRowBare);
          }
      if (signal_) top_->addWidget (signal_);
      for (int i = BDepth; i <= BAgcc; ++i) top_->addWidget (button_[i]);
      auto * l = form == TwoRows ? bottom_ : top_;
      if (form != TwoRows) l->addSpacing (8);
      if (rows_) l->addWidget (rows_);
      for (int i = BFilters; i <= BMore; ++i) l->addWidget (button_[i]);
      updateGeometry ();
    }

    QSize Block::sizeHint () const
    {
      int const h = button_[BNb2]->sizeHint ().height ();
      if (form_ == TwoRows) return {twoRowsWidth (), 2 * h + 4};
      return {oneRowWidth (form_ == OneRow), h};
    }

    QSize Block::minimumSizeHint () const
    {
      // la larghezza minima e' quella delle due righe: il blocco non allarga mai la finestra
      return {twoRowsWidth (), sizeHint ().height ()};
    }

    void Block::resizeEvent (QResizeEvent * e)
    {
      QWidget::resizeEvent (e);
      auto const form = fitting (e->size ().width ());
      if (form != form_) arrange (form);
    }

    void Block::changeEvent (QEvent * e)
    {
      QWidget::changeEvent (e);
      if (e->type () == QEvent::FontChange || e->type () == QEvent::LanguageChange) updateGeometry ();
    }

    bool Block::event (QEvent * e)
    {
      if (e->type () == QEvent::Show) sync ();
      return QWidget::event (e);
    }

    void Block::look (QToolButton * b, Id id, QString const& text)
    {
      bool const on = hub_->on (id);
      bool const applies = listen::applies (id, hub_->mode ());
      QString const state = applies ? (on ? QStringLiteral ("on") : QStringLiteral ("off"))
                                    : (on ? QStringLiteral ("greyon") : QStringLiteral ("grey"));
      {
        QSignalBlocker k {b};
        b->setChecked (on);
      }
      QString const shown = !applies && on ? QString {QChar (0x2713)} + ' ' + text : text;
      if (b->text () != shown) b->setText (shown);
      QString tip = hub_->toolTip (id);
      if (!applies) tip = whyNot (id, hub_->mode ()) + (tip.isEmpty () ? QString {} : QStringLiteral ("\n\n") + tip);
      b->setToolTip (tip);
      if (b->property ("nbmState").toString () != state)
        {
          b->setProperty ("nbmState", state);
          b->style ()->unpolish (b);
          b->style ()->polish (b);
        }
    }

    void Block::sync ()
    {
      if (!hub_) return;
      QString const mode = hub_->mode ();
      // profondita': il nome della voce scelta
      {
        QString text;
        for (auto const& a : depth_) if (a && a->isChecked ()) text = a->text ().remove ('&');
        if (text.isEmpty ()) text = tr ("Depth");
        bool const applies = listen::applies (Depth, mode);
        auto * b = button_[BDepth];
        text += QStringLiteral (" \u25BE");
        if (b->text () != text) b->setText (text);
        b->setToolTip (applies ? tr ("Decoding depth") : whyNot (Depth, mode));
        QString const state = applies ? QStringLiteral ("off") : QStringLiteral ("grey");
        if (b->property ("nbmState").toString () != state)
          {
            b->setProperty ("nbmState", state);
            b->style ()->unpolish (b);
            b->style ()->polish (b);
          }
      }
      look (button_[BNb2], blockNb2 (mode), QStringLiteral ("NB2"));
      look (button_[BZap], Zap, QStringLiteral ("ZAP"));
      look (button_[BAgcc], Agcc, QStringLiteral ("AGCc"));
      look (button_[BFilters], Filters, tr ("Filters"));
      look (button_[BBypass], Bypass, tr ("Bypass"));
      look (button_[BCq], CqOnly, QStringLiteral ("CQ/73"));
      int const n = hub_->othersChanged ();
      QString const more = n ? tr ("More (%1)").arg (n) : tr ("More…");
      if (button_[BMore]->text () != more) button_[BMore]->setText (more);
      button_[BMore]->setToolTip (tr ("All the other reception options; the number says how many differ from the default"));
      // una scritta piu' lunga (la spunta, «Altro (3)») puo' non stare piu' su una riga senza che la larghezza cambi
      if (testAttribute (Qt::WA_Resized) && fitting (width ()) != form_) arrange (fitting (width ()));
    }

    Panel::Panel (Hub * hub, QList<Row> const& rows, QList<QAbstractButton *> const& footers, QWidget * parent)
      : QDialog {parent}
      , hub_ {hub}
    {
      setObjectName (QStringLiteral ("nbmListenPanel"));
      setWindowTitle (tr ("Reception options"));
      auto * columns = new QHBoxLayout {this};
      columns->setSpacing (14);
      struct Head {Group group; QString title; QString sub;};
      QList<Head> const heads {
        {Group::Decoding, tr ("Decoding"), tr ("how hard the decoder works")},
        {Group::Cleaning, tr ("Signal cleaning"), tr ("changes the audio before the decoder")},
        {Group::Rows, tr ("Lines to show"), tr ("touches neither audio nor decoder")}};
      for (auto const& head : heads)
        {
          auto * v = new QVBoxLayout;
          v->setSpacing (3);
          columns->addLayout (v, 1);
          auto * title = new QLabel {head.title, this};
          {QFont f = title->font (); f.setBold (true); title->setFont (f);}
          v->addWidget (title);
          auto * sub = new QLabel {head.sub, this};
          sub->setObjectName (QStringLiteral ("nbmMuted"));
          v->addWidget (sub);
          for (auto const& r : rows)
            {
              if (r.group != head.group) continue;
              auto * line = new QFrame {this};
              auto * h = new QHBoxLayout {line};
              h->setContentsMargins (0, 0, 0, 0);
              h->setSpacing (6);
              QCheckBox * box {nullptr};
              QLabel * name {nullptr};
              if (r.check)
                {
                  box = new QCheckBox {r.text, line};
                  box->setObjectName (QStringLiteral ("nbmListenRow%1").arg (int (r.id)));
                  box->setToolTip (r.tip);
                  auto const id = r.id;
                  connect (box, &QCheckBox::clicked, this, [this, id] (bool on) {
                      if (!hub_) return;
                      hub_->set (id, on);
                      sync ();
                    });
                  h->addWidget (box, 1);
                }
              else
                {
                  name = new QLabel {r.text, line};
                  name->setToolTip (r.tip);
                  h->addWidget (name, 1);
                }
              if (r.extra)
                {
                  r.extra->setParent (line);
                  h->addWidget (r.extra);
                }
              auto * note = new QLabel {r.note, line};
              note->setObjectName (QStringLiteral ("nbmMuted"));
              {QFont f = note->font (); f.setPointSizeF (f.pointSizeF () * 0.85); note->setFont (f);}
              h->addWidget (note);
              v->addWidget (line);
              lines_ << Line {r, box, name, note};
            }
          if (head.group == Group::Decoding)
            {
              auto * always = new QLabel {tr ("superldpc and SD decoder: always on"), this};
              always->setObjectName (QStringLiteral ("nbmMuted"));
              v->addWidget (always);
            }
          if (head.group == Group::Rows && !footers.isEmpty ())
            {
              auto * f = new QHBoxLayout;
              for (auto * b : footers)
                {
                  b->setParent (this);
                  f->addWidget (b);
                }
              f->addStretch (1);
              v->addSpacing (6);
              v->addLayout (f);
            }
          v->addStretch (1);
        }
      if (hub_) connect (hub_.data (), &Hub::changed, this, [this] {if (isVisible ()) sync ();});
      sync ();
    }

    void Panel::sync ()
    {
      if (!hub_) return;
      QString const mode = hub_->mode ();
      for (auto const& l : lines_)
        {
          bool const applies = listen::applies (l.row.id, mode);
          // la riga grigia resta cliccabile, come oggi nei menu: dice solo che qui non ha effetto
          QString const css = applies ? QString {} : QStringLiteral ("color: #8a919a;");
          QString const tip = applies ? l.row.tip
              : whyNot (l.row.id, mode) + (l.row.tip.isEmpty () ? QString {} : QStringLiteral ("\n\n") + l.row.tip);
          QWidget * const w = l.box ? static_cast<QWidget *> (l.box) : static_cast<QWidget *> (l.name);
          if (w->styleSheet () != css) w->setStyleSheet (css);
          w->setToolTip (tip);
          if (l.box)
            {
              QSignalBlocker k {l.box};
              l.box->setChecked (hub_->on (l.row.id));
            }
          if (l.row.syncExtra) l.row.syncExtra ();
        }
    }
  }
}
