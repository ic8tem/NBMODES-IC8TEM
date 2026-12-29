#include "NbmListenBlock.hpp"

#include <QShowEvent>
#include <QScreen>
#include <QGridLayout>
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
      enum {BDepth, BAp, BNb2, BZap, BAgcc, BFilters, BBypass, BCq, BMore};   // voce 567: AP accanto alla profondita'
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

    void Hub::bindReason (Id id, std::function<QString ()> why)
    {
      items_[id].why = std::move (why);
    }

    void Hub::bindAp (std::function<ApUse ()> use) {ap_ = std::move (use);}

    QString Hub::reason (Id id) const
    {
      if (id == ApDecode) return whyAp (ap (), mode_);
      return items_[id].why ? items_[id].why () : QString {};
    }

    bool Hub::has (Id id) const
    {
      auto const& i = items_[holder (id)];
      return i.box || i.action;
    }

    bool Hub::on (Id id) const
    {
      if (id == ApDecode && ap () != ApUse::Switch) return ap () == ApUse::AlwaysOn;
      auto const& i = items_[holder (id)];
      if (i.box) return i.box->isChecked ();
      return i.action && i.action->isChecked ();
    }

    void Hub::set (Id id, bool value)
    {
      auto const& i = items_[holder (id)];
      if ((value && (id == CqOnly || id == Swl) && !applies (id, mode_)) || (id == ApDecode && ap () != ApUse::Switch))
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
      auto const& i = items_[holder (id)];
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

    QString whyAp (ApUse use, QString const& mode)
    {
      switch (use)
        {
        case ApUse::Switch: break;
        case ApUse::AlwaysOn:
          return mode == "FT4"
            ? QCoreApplication::translate ("NbmListen", "In FT4 AP is always on, except with the Fast depth.")
            : QCoreApplication::translate ("NbmListen", "Here AP is always on and cannot be switched off.");
        case ApUse::Off:
          if (mode == "JT65")
            return QCoreApplication::translate ("NbmListen", "In JT65 AP needs one of these: VHF features, submode B or C, «Sh».");
          return mode == "FT4"
            ? QCoreApplication::translate ("NbmListen", "In FT4 AP is off with the Fast depth and in Fox or Hound.")
            : QCoreApplication::translate ("NbmListen", "Here AP is off and cannot be switched on.");
        case ApUse::NoSwitch:
          return QCoreApplication::translate ("NbmListen", "%1 has no AP switch.").arg (mode);
        }
      return {};
    }

    static int const kNarrowGain = 6;   // px in meno per pulsante coi margini stretti: 3 per lato, vedi il foglio di stile

    Block::Block (Hub * hub, QList<QAction *> const& depth, bool captions, QWidget * parent)
      : QWidget {parent}
      , hub_ {hub}
      , inner_ {new QWidget {this}}
      , lines_ {new QVBoxLayout {inner_}}
    {
      setObjectName (QStringLiteral ("nbmListenBlock"));
      inner_->setObjectName (QStringLiteral ("nbmListenInner"));
      lines_->setContentsMargins (0, 0, 0, 0);
      lines_->setSpacing (3);
      for (auto& l : line_)
        {
          l = new QHBoxLayout;
          l->setSpacing (3);
          lines_->addLayout (l);   // vuote non contano (ne' altezza ne' spaziatura)
        }
      lines_->addStretch (1);   // se il blocco riceve piu' altezza del necessario, le righe restano in alto
      // spento: l'aspetto del tema; acceso: verde come «Filtri»; grigio: in questo modo non fa niente
      // IC8TEM-Claude (19/12, voce 530, IT9SVJ: «restringere ulteriormente i bottoni»): niente margine verticale e minimo 15 px
      // (Qt aggiunge 3 px ai QToolButton dopo il minimo): 20 px con MS Shell Dlg (erano 30-33); 3 px fra i pulsanti
      setStyleSheet (QStringLiteral (
          "QToolButton {padding: 0px 6px; min-height: 15px;}"
          // voce 567: posto stretto (vista 1024 al 125%, circa 300 px): 3 px per lato, cosi' «AP» ci sta senza andare a capo
          "QToolButton[nbmTight=\"true\"] {padding: 0px 3px;}"   // la differenza e' kNarrowGain
          // la freccia sta nel testo (come nel bozzetto): quella di Qt finiva sopra il nome della profondita'
          "QToolButton#nbmListenDepth::menu-indicator {image: none; width: 0px;}"
          "QToolButton[nbmState=\"on\"] {background: #1f7a2e; color: #e9ffe9; border: 1px solid #2fa443; border-radius: 4px; font-weight: 700;}"
          "QToolButton[nbmState=\"grey\"], QToolButton[nbmState=\"greyon\"] {color: #8a919a; border: 1px dashed #8a919a; border-radius: 4px; background: transparent;}"
          "QLabel {color: #7a828c;}")
          + nbm::bypass::style (QStringLiteral ("QToolButton#nbmListenBypass")));
      if (captions)
        {
          // voce 567: gia' dentro inner_: si parte senza scritte, e cambiando genitore al primo uso Qt le nascondeva per un giro
          signal_ = new QLabel {tr ("Signal"), inner_};
          rows_ = new QLabel {tr ("Lines"), inner_};
        }
      char const * const names[] {"nbmListenDepth", "nbmListenAp", "nbmListenNb2", "nbmListenZap", "nbmListenAgcc", "nbmListenFilters",
                                  "nbmListenBypass", "nbmListenCq", "nbmListenMore"};
      for (int i = BDepth; i <= BMore; ++i)
        {
          auto * b = new QToolButton {this};
          b->setObjectName (QString::fromLatin1 (names[i]));
          b->setToolButtonStyle (Qt::ToolButtonTextOnly);
          b->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Fixed);
          b->setCursor (Qt::PointingHandCursor);
          button_[i] = b;
        }
      button_[BAp]->setText (QStringLiteral ("AP"));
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
      toggle (BAp, [] {return ApDecode;});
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
      // voce 567: clic destro su «AP», i suoi parametri (lo stesso menu di ☰ › Decodifica)
      button_[BAp]->setContextMenuPolicy (Qt::CustomContextMenu);
      connect (button_[BAp], &QWidget::customContextMenuRequested, this, [this] (QPoint const& pos) {
          Q_EMIT apMenuRequested (button_[BAp]->mapToGlobal (pos));
        });
      if (hub_) connect (hub_.data (), &Hub::changed, this, &Block::sync);
      arrange (TwoRowsBare);   // parte stretto: non allarga la colonna; con posto, resizeEvent lo mette su una riga
      sync ();
    }

    // larghezza di una riga: la scritta e i pulsanti da 'first' a 'last'
    // voce 567: la misura coi margini di sempre o stretti non dipende da come sono adesso: la forma scelta non cambia idea
    int Block::buttonWidth (int button, bool narrow) const
    {
      return button_[button]->sizeHint ().width () + (narrow_ ? kNarrowGain : 0) - (narrow ? kNarrowGain : 0);
    }

    int Block::rowWidth (int first, int last, QLabel * caption, bool narrow) const
    {
      int const sp = line_[0]->spacing ();
      int w = caption ? caption->sizeHint ().width () + sp : 0;
      for (int i = first; i <= last; ++i) w += buttonWidth (i, narrow) + (i > first ? sp : 0);
      return w;
    }

    int Block::oneRowWidth (bool captions, bool narrow) const
    {
      return rowWidth (BDepth, BAgcc, captions ? signal_ : nullptr, narrow) + 12 + rowWidth (BFilters, BMore, captions ? rows_ : nullptr, narrow);
    }

    // IC8TEM-Claude (19/12, voce 536, IK0NHT): le due scritte sono larghe uguale (la piu' larga): prima la misura delle due righe
    // contava ognuna con la sua e, con «Righe» piu' larga di «Segnale», la riga di «Altro (1)» restava qualche px sotto il vero
    int Block::twoRowsWidth () const
    {
      return bare_ ? qMax (rowWidth (BDepth, BAgcc, nullptr, true), rowWidth (BFilters, BMore, nullptr, true)) : captionedWidth ();
    }

    int Block::captionedWidth () const
    {
      int const caps = signal_ ? captionWidth () + line_[0]->spacing () : 0;
      // voce 567: coi margini di sempre anche quando adesso sono stretti: chi decide se stringere vede la stessa misura e
      // non cambia idea a ogni giro
      return caps + qMax (rowWidth (BDepth, BAgcc, nullptr, false), rowWidth (BFilters, BMore, nullptr, false));
    }

    int Block::captionWidth () const
    {
      int cw = 0;
      for (auto * c : {signal_, rows_}) if (c) cw = qMax (cw, c->sizeHint ().width ());
      return cw;
    }

    // due pulsanti per riga, larghi uguale (fattore 1): ognuno quanto il piu' largo della coppia. Voce 567: AGCc, quinto del
    // primo gruppo, sta da solo nella sua riga, largo mezza riga come gli altri
    int Block::widestPair (bool narrow) const
    {
      int w = 0;
      auto pairs = [&] (int first, int last) {
          for (int i = first; i <= last; i += 2)
            {
              int const right = i < last ? buttonWidth (i + 1, narrow) : 0;
              w = qMax (w, 2 * qMax (buttonWidth (i, narrow), right) + line_[0]->spacing ());
            }
        };
      pairs (BDepth, BAgcc);
      pairs (BFilters, BMore);
      return w;
    }

    int Block::formWidth (Form form) const
    {
      int const cw = captionWidth ();
      switch (form)
        {
        case OneRow: return oneRowWidth (true, bare_);
        case OneRowBare: return oneRowWidth (false, bare_);
        case OneRowTight: return oneRowWidth (false, true);
        case TwoRows: return twoRowsWidth ();
        case TwoRowsBare: return qMax (rowWidth (BDepth, BAgcc, nullptr, bare_), rowWidth (BFilters, BMore, nullptr, bare_));
        case WrapPairs: return (signal_ ? cw + line_[0]->spacing () : 0) + widestPair (bare_);
        case WrapPairsAbove: return qMax (cw, widestPair (bare_));
        case WrapSingle:
          {
            int w = cw;
            for (int i = BDepth; i <= BMore; ++i) w = qMax (w, buttonWidth (i, bare_));
            return w;
          }
        }
      return twoRowsWidth ();
    }

    int Block::linesOf (Form form) const
    {
      int const caps = signal_ ? 2 : 0;   // righe delle sole scritte (forme con le scritte sopra)
      switch (form)
        {
        case OneRow: case OneRowBare: case OneRowTight: return 1;
        case TwoRows: case TwoRowsBare: return 2;
        case WrapPairs: return 5;
        case WrapPairsAbove: return 5 + caps;
        case WrapSingle: return 9 + caps;
        }
      return 2;
    }

    int Block::formHeight (Form form) const
    {
      int bh = 0;
      for (auto * b : button_) bh = qMax (bh, b->sizeHint ().height ());
      int const ch = signal_ ? signal_->sizeHint ().height () : 0;
      int const n = linesOf (form);
      int const capLines = (form == WrapPairsAbove || form == WrapSingle) && signal_ ? 2 : 0;
      return (n - capLines) * qMax (bh, capLines ? 0 : ch) + capLines * ch + (n - 1) * lines_->spacing ();
    }

    Block::Form Block::fitting (int width) const
    {
      Form const last = wrap_ ? WrapSingle : TwoRowsBare;
      for (int f = OneRow; f < last; ++f)
        if (width >= formWidth (Form (f))) return Form (f);
      return last;
    }

    void Block::arrange (Form form)
    {
      form_ = form;
      setNarrow (bare_ || form == OneRowTight);
      for (auto * l : line_)
        while (auto * item = l->takeAt (0)) delete item;   // i pulsanti restano: si tolgono solo le voci del layout
      // le due scritte larghe uguale, cosi' in due righe i pulsanti cominciano allineati
      int const cw = captionWidth ();
      bool const capsLeft = form == TwoRows || form == WrapPairs;
      for (auto * c : {signal_, rows_})
        if (c)
          {
            c->setMinimumWidth (capsLeft ? cw : 0);
            c->setVisible (form != OneRowBare && form != OneRowTight && form != TwoRowsBare && !(bare_ && form == TwoRows));
          }
      int const sp = line_[0]->spacing ();
      if (form == OneRow || form == OneRowBare || form == OneRowTight)
        {
          auto * l = line_[0];
          if (signal_) l->addWidget (signal_);
          for (int i = BDepth; i <= BAgcc; ++i) l->addWidget (button_[i]);
          l->addSpacing (8);
          if (rows_) l->addWidget (rows_);
          for (int i = BFilters; i <= BMore; ++i) l->addWidget (button_[i]);
        }
      else
        {
          auto pair = [&] (int at, int i, int last) {
              line_[at]->addWidget (button_[i], 1);
              if (i < last) line_[at]->addWidget (button_[i + 1], 1);
              else
                {
                  line_[at]->addSpacing (0);   // voce 567: mezza riga vuota, il pulsante resta in colonna
                  line_[at]->addStretch (1);
                }
            };
          // un gruppo (la scritta e i suoi pulsanti) dalla riga 'at': torna la prima riga libera
          auto group = [&] (int at, QLabel * cap, int first, int last) {
              if (form == TwoRows || form == TwoRowsBare)
                {
                  if (cap && !bare_ && form == TwoRows) line_[at]->addWidget (cap);
                  for (int i = first; i <= last; ++i) line_[at]->addWidget (button_[i]);
                  return at + 1;
                }
              if (form == WrapPairs)
                {
                  int const rows = (last - first) / 2 + 1;
                  for (int r = 0; r < rows; ++r)
                    {
                      if (cap && r == 0) line_[at]->addWidget (cap);
                      else if (cap) line_[at + r]->addSpacing (cw + sp);   // sotto la scritta: i pulsanti restano in colonna
                      pair (at + r, first + 2 * r, last);
                    }
                  return at + rows;
                }
              if (cap) line_[at++]->addWidget (cap);
              if (form == WrapPairsAbove) for (int i = first; i <= last; i += 2) pair (at++, i, last);
              else for (int i = first; i <= last; ++i) line_[at++]->addWidget (button_[i], 1);
              return at;
            };
          group (group (0, signal_, BDepth, BAgcc), rows_, BFilters, BMore);
        }
      updateGeometry ();
    }

    void Block::setWrap (bool on)
    {
      if (wrap_ == on) return;
      wrap_ = on;
      auto pol = sizePolicy ();
      pol.setHeightForWidth (on);
      setSizePolicy (pol);
      if (testAttribute (Qt::WA_Resized) && fitting (width ()) != form_) arrange (fitting (width ()));
      updateGeometry ();
    }

    void Block::setNarrow (bool on)
    {
      if (narrow_ == on) return;
      narrow_ = on;
      for (auto * b : button_)
        {
          b->setProperty ("nbmTight", on);
          b->style ()->unpolish (b);
          b->style ()->polish (b);
          QEvent restyled {QEvent::StyleChange};   // senza, il pulsante tiene in memoria la misura di prima
          QCoreApplication::sendEvent (b, &restyled);
        }
    }

    void Block::setTight (bool on)
    {
      if (bare_ == on) return;
      bare_ = on;
      arrange (testAttribute (Qt::WA_Resized) ? fitting (width ()) : TwoRowsBare);
      setWrap (on);
    }

    int Block::heightForWidth (int width) const
    {
      return formHeight (fitting (width));
    }

    QSize Block::sizeHint () const
    {
      return {formWidth (form_), formHeight (form_)};
    }

    QSize Block::minimumSizeHint () const
    {
      // la larghezza minima e' quella della forma piu' stretta (due righe; a capo, un pulsante per riga): il blocco non
      // allarga mai la colonna che lo ospita. A capo l'altezza la da' heightForWidth: qui basta una riga
      if (wrap_) return {formWidth (WrapSingle), formHeight (OneRow)};
      return {formWidth (TwoRowsBare), sizeHint ().height ()};
    }

    void Block::resizeEvent (QResizeEvent * e)
    {
      QWidget::resizeEvent (e);
      // revisione (voce 536): prima la forma nuova, poi la misura del contenitore e subito il layout: altrimenti i
      // pulsanti restavano per un giro nella forma vecchia, schiacciati sotto la loro scritta
      auto const form = fitting (e->size ().width ());
      if (form != form_) arrange (form);
      inner_->setGeometry (rect ());
      lines_->activate ();
    }

    void Block::changeEvent (QEvent * e)
    {
      QWidget::changeEvent (e);
      if (e->type () == QEvent::FontChange || e->type () == QEvent::LanguageChange)
        {
          if (testAttribute (Qt::WA_Resized) && fitting (width ()) != form_) arrange (fitting (width ()));
          updateGeometry ();
        }
    }

    bool Block::event (QEvent * e)
    {
      if (e->type () == QEvent::Show) sync ();
      return QWidget::event (e);
    }

    void Block::look (QToolButton * b, Id id, QString const& text)
    {
      bool const on = hub_->on (id);
      // voce 567: anche un motivo diverso dal modo (AP: Fox, Hound, profondita') lo fa grigio
      QString const why = listen::applies (id, hub_->mode ()) ? hub_->reason (id) : whyNot (id, hub_->mode ());
      bool const applies = why.isEmpty ();
      QString const state = applies ? (on ? QStringLiteral ("on") : QStringLiteral ("off"))
                                    : (on ? QStringLiteral ("greyon") : QStringLiteral ("grey"));
      {
        QSignalBlocker k {b};
        b->setChecked (on);
      }
      QString const shown = !applies && on ? QString {QChar (0x2713)} + ' ' + text : text;
      if (b->text () != shown) b->setText (shown);
      QString tip = hub_->toolTip (id);
      if (!applies) tip = why + (tip.isEmpty () ? QString {} : QStringLiteral ("\n\n") + tip);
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
      look (button_[BAp], ApDecode, QStringLiteral ("AP"));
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
      // IC8TEM-Claude (19/12, voce 536, IK0NHT): misure nuove anche quando la forma resta (chi ospita il blocco tiene in memoria
      // l'altezza per larghezza e il minimo); solo se le scritte hanno cambiato misura
      quint32 hints = 0;   // revisione: senza segno, il conto puo' traboccare
      for (int i = BDepth; i <= BMore; ++i) hints = hints * 31u + quint32 (buttonWidth (i, false));
      if (hints != hints_) {hints_ = hints; updateGeometry ();}
    }

    Panel::Panel (Hub * hub, QList<Row> const& rows, QList<QAbstractButton *> const& footers, QWidget * parent)
      : QDialog {parent}
      , hub_ {hub}
    {
      setObjectName (QStringLiteral ("nbmListenPanel"));
      setWindowTitle (tr ("Receive options"));   // voce 567: lo stesso nome della scheda
      grid_ = new QGridLayout {this};
      grid_->setHorizontalSpacing (14);
      grid_->setVerticalSpacing (10);
      struct Head {Group group; QString title; QString sub;};
      QList<Head> const heads {
        {Group::Decoding, tr ("Decoding"), tr ("how hard the decoder works")},
        {Group::Cleaning, tr ("Signal cleaning"), tr ("changes the audio before the decoder")},
        {Group::Rows, tr ("Lines to show"), tr ("touches neither audio nor decoder")}};
      for (auto const& head : heads)
        {
          auto * part = new QWidget {this};
          parts_ << part;
          auto * v = new QVBoxLayout {part};
          v->setContentsMargins (0, 0, 0, 0);
          v->setSpacing (3);
          auto * title = new QLabel {head.title, part};
          {QFont f = title->font (); f.setBold (true); title->setFont (f);}
          v->addWidget (title);
          auto * sub = new QLabel {head.sub, part};
          sub->setObjectName (QStringLiteral ("nbmMuted"));
          v->addWidget (sub);
          for (auto const& r : rows)
            {
              if (r.group != head.group) continue;
              auto * line = new QFrame {part};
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
              auto * always = new QLabel {tr ("SD decoder: always on"), part};
              always->setObjectName (QStringLiteral ("nbmMuted"));
              v->addWidget (always);
            }
          if (head.group == Group::Rows && !footers.isEmpty ())
            {
              auto * f = new QHBoxLayout;
              for (auto * b : footers)
                {
                  b->setParent (part);
                  f->addWidget (b);
                }
              f->addStretch (1);
              v->addSpacing (6);
              v->addLayout (f);
            }
          v->addStretch (1);
        }
      fitTo (QWIDGETSIZE_MAX);
      if (hub_) connect (hub_.data (), &Hub::changed, this, [this] {if (isVisible ()) sync ();});
      sync ();
    }

    // IC8TEM-Claude (29/12, voce 819): le tre colonne chiedono da 1030 a 1187 px secondo la lingua e a 1024 il pannello usciva
    // dallo schermo. Se non ci stanno, «Pulizia del segnale» e «Righe da mostrare» vanno una sotto l'altra
    void Panel::fitTo (int width)
    {
      auto const place = [this] (bool three) {
          if (columns_ == (three ? 3 : 2)) return;
          columns_ = three ? 3 : 2;
          for (auto * w : parts_) grid_->removeWidget (w);
          if (three)
            for (int i = 0; i < parts_.size (); ++i) grid_->addWidget (parts_[i], 0, i);
          else
            {
              grid_->addWidget (parts_[0], 0, 0, 2, 1);
              grid_->addWidget (parts_[1], 0, 1);
              grid_->addWidget (parts_[2], 1, 1);
            }
          for (int i = 0; i < 3; ++i) grid_->setColumnStretch (i, i < columns_ ? 1 : 0);
          grid_->setRowStretch (three ? 0 : 1, 1);
          grid_->setRowStretch (three ? 1 : 0, 0);
          grid_->activate ();
        };
      place (true);
      if (grid_->totalMinimumSize ().width () > width) place (false);
    }

    void Panel::showEvent (QShowEvent * e)
    {
      if (auto const * s = parentWidget () && parentWidget ()->screen () ? parentWidget ()->screen () : screen ())
        fitTo (s->availableGeometry ().width () - 24);   // 24: i bordi della finestra
      if (!e->spontaneous ()) adjustSize ();
      QDialog::showEvent (e);
    }

    void Panel::sync ()
    {
      if (!hub_) return;
      QString const mode = hub_->mode ();
      for (auto const& l : lines_)
        {
          QString const why = listen::applies (l.row.id, mode) ? hub_->reason (l.row.id) : whyNot (l.row.id, mode);
          // la riga grigia resta cliccabile, come oggi nei menu: dice solo che qui non ha effetto
          QString const css = why.isEmpty () ? QString {} : QStringLiteral ("color: #8a919a;");
          QString const tip = why.isEmpty () ? l.row.tip
              : why + (l.row.tip.isEmpty () ? QString {} : QStringLiteral ("\n\n") + l.row.tip);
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
