// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 815, IC8TEM: «serve aggiungerli ovunque», «chiaro che solo i comandi per q65 vanno visti nel modo
// q65, ma in tutte le viste», e lo stesso per FT8, JT65, MSK144, FSK441 e JTTY): i comandi che stavano in una o due viste sole, portati
// in tutte. Quelli di un modo solo si vedono solo li'. Mai due stati diversi: o e' il comando vero in prestito, o una copia che lo
// segue nei due versi. Nessuno accende la TX.
//   normale, banda, Classica, MSHV: una striscia nella riga di Abilita TX, che prende solo lo spazio libero: niente righe in piu'
//     sopra le decodifiche. Quello che non ci sta esce da «Comandi »» in fondo alla striscia
//   compatta e 1024: in fondo al riquadro Comandi, che scorre
//   JTDX: accanto a F Tol e T/R, e una riga sotto solo nei modi che ne hanno bisogno
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <algorithm>
#include <functional>
#include <memory>

#include <QAbstractButton>
#include <QAction>
#include <QBoxLayout>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QWidgetAction>

#include "Logger.hpp"
#include "NbmCheckReport.hpp"
#include "NbmDxped.hpp"
#include "NbmPingDisplay.hpp"
#include "NbmTxRowsFit.hpp"

namespace
{
  using Syncs = QList<std::function<void ()>>;

  struct Cmd
  {
    QString name;                                         // per objectName: «nbm815» + name
    std::function<bool ()> shown;                         // il modo e la vista lo usano adesso
    std::function<QWidget * (QWidget *, Syncs&)> make;    // una copia nuova, coi suoi riallineamenti
    bool window {false};                                  // apre una finestra: il pannello a comparsa si chiude
  };

  // copia di una casella numerica, nei due versi; la scritta davanti sta nel prefisso
  QWidget * spinCopy (QSpinBox * src, std::function<QString ()> const& label, QWidget * parent, Syncs& syncs)
  {
    auto * c = new QSpinBox {parent};
    auto look = [c, label] (QSpinBox * s) {
        if (c->minimum () != s->minimum () || c->maximum () != s->maximum ()) c->setRange (s->minimum (), s->maximum ());
        if (c->suffix () != s->suffix ()) c->setSuffix (s->suffix ());
        if (s->specialValueText ().isEmpty ()) {if (!c->specialValueText ().isEmpty ()) c->setSpecialValueText (QString {});}
        else if (c->specialValueText () != label () + QLatin1Char (' ') + s->specialValueText ())   // voce 906: senza prefisso Qt
          c->setSpecialValueText (label () + QLatin1Char (' ') + s->specialValueText ());
        QString const l = label ();   // «S Limit» o «Sync» secondo il modo
        QString const p = l.isEmpty () ? s->prefix () : l + QLatin1Char (' ');
        if (c->prefix () != p) c->setPrefix (p);
        if (c->value () != s->value ()) c->setValue (s->value ());
        if (c->isEnabled () != s->isEnabled ()) c->setEnabled (s->isEnabled ());
      };
    c->setKeyboardTracking (false);
    c->setSingleStep (src->singleStep ());
    c->setToolTip (src->toolTip ());
    look (src);
    QObject::connect (c, QOverload<int>::of (&QSpinBox::valueChanged), src, [src] (int v) {if (src->value () != v) src->setValue (v);});
    // mentre ci si scrive si aspetta; ma se il vero e' cambiato da solo (altro modo) la copia lo segue subito, se no la freccia
    // dopo scriverebbe il valore vecchio nel modo nuovo
    syncs << [c, s = QPointer<QSpinBox> {src}, look] {
        if (!s || (c->hasFocus () && c->value () == s->value () && c->minimum () == s->minimum () && c->maximum () == s->maximum ())) return;
        QSignalBlocker k {c};
        look (s);
      };
    return c;
  }

  // copia di un interruttore, nei due versi (la scritta cambia col vero: «Sked 55'»)
  QWidget * toggleCopy (QAbstractButton * src, QWidget * parent, Syncs& syncs)
  {
    QAbstractButton * c = qobject_cast<QCheckBox *> (src) ? static_cast<QAbstractButton *> (new QCheckBox {parent}) : new QPushButton {parent};
    c->setCheckable (true);
    c->setToolTip (src->toolTip ());
    auto look = [c] (QAbstractButton * s) {
        if (c->text () != s->text ()) c->setText (s->text ());
        if (c->isChecked () != s->isChecked ()) c->setChecked (s->isChecked ());
        if (c->isEnabled () != s->isEnabled ()) c->setEnabled (s->isEnabled ());
      };
    look (src);
    QObject::connect (c, &QAbstractButton::toggled, src, [src] (bool on) {if (src->isChecked () != on) src->setChecked (on);});
    syncs << [c, s = QPointer<QAbstractButton> {src}, look] {if (s) {QSignalBlocker k {c}; look (s);}};
    return c;
  }

  // I comandi in fila (striscia) o in colonne (riquadro). Si guarda ogni mezzo secondo, e solo quando e' sullo schermo
  class CmdPanel final : public QWidget
  {
  public:
    CmdPanel (QWidget * parent, QList<Cmd> cmds, bool strip, QString const& moreText = {})
      : QWidget {parent}, cmds_ {std::move (cmds)}, strip_ {strip}
    {
      setStyleSheet (QStringLiteral ("QPushButton, QToolButton {padding-left: 4px; padding-right: 4px;}"
                                     " QPushButton:checked {background: #1e6fd9; color: white; border-color: #1e6fd9;}"));
      for (auto const& c : cmds_)
        {
          Q_UNUSED (c);
          widgets_ << nullptr;   // nasce la prima volta che il modo lo usa (PC con poca memoria)
        }
      if (strip)
        {
          moreText_ = moreText + QStringLiteral (" »");
          more_ = new QPushButton {moreText_, this};
          more_->setObjectName (QStringLiteral ("nbm815More"));
          more_->setToolTip (moreText);
          more_->setFocusPolicy (Qt::NoFocus);
          more_->hide ();
          connect (more_, &QPushButton::clicked, this, [this] {popup ();});
          setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Fixed);
        }
      else setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Fixed);
      auto * t = new QTimer {this};
      connect (t, &QTimer::timeout, this, [this] {if (isVisible () && !window ()->isMinimized ()) sync ();});
      t->start (500);
      sync ();
    }

    void sync ()
    {
      QList<bool> now;
      for (int i = 0; i < cmds_.size (); ++i)
        {
          now << cmds_[i].shown ();
          if (!now.last () || widgets_[i]) continue;
          auto * w = cmds_[i].make (this, syncs_);
          w->setObjectName (QStringLiteral ("nbm815") + cmds_[i].name);
          w->setMinimumWidth (0);
          w->hide ();
          widgets_[i] = w;
        }
      for (auto const& f : syncs_) f ();
      int h = 0, sum = 0, widest = 0, n = 0;
      for (int i = 0; i < widgets_.size (); ++i)
        if (now[i])
          {
            auto const s = widgets_[i]->sizeHint ();
            h = std::max (h, s.height ());
            widest = std::max (widest, s.width ());
            sum += s.width () + gap;
            ++n;
          }
      if (now == now_ && h == rowH_ && sum == sum_ && widest == widest_) return;
      now_ = now;
      rowH_ = h;
      sum_ = sum;
      widest_ = widest;
      shown_ = n;
      if (strip_) setMaximumWidth (n ? sum : 0);   // il resto della riga va agli altri (volumi, riempitivo)
      updateGeometry ();
      arrange ();
    }

    int shownCount () const {return shown_;}
    // per la prova: 0 il modo non lo usa, 1 si vede intero, 2 e' nel pannello di «Comandi »», -1 non si raggiunge
    int state (QString const& name) const
    {
      for (int i = 0; i < cmds_.size (); ++i)
        if (cmds_[i].name == name)
          {
            if (!now_.value (i)) return 0;
            if (overflow_.contains (i)) return more_->isVisible () && rect ().contains (more_->geometry ()) ? 2 : -1;
            return widgets_[i]->isVisible () && rect ().contains (widgets_[i]->geometry ()) && widgets_[i]->width () >= widgets_[i]->minimumSizeHint ().width () ? 1 : -1;
          }
      return 0;
    }

    QSize sizeHint () const override
    {
      if (!shown_) return {0, 0};
      if (strip_) return {moreWidth (), rowH_};
      return {widest_, heightFor (width ())};
    }
    QSize minimumSizeHint () const override
    {
      if (!shown_) return {0, 0};
      return strip_ ? QSize {moreWidth (true), rowH_} : QSize {0, heightFor (width ())};
    }

    void popup ()
    {
      QList<Cmd> rest;
      for (int i : overflow_) rest << cmds_[i];
      if (rest.isEmpty ()) return;
      auto * m = new QMenu {this};
      m->setObjectName (QStringLiteral ("nbm815Menu"));
      m->setAttribute (Qt::WA_DeleteOnClose);
      auto * box = new CmdPanel {m, rest, false};
      box->setObjectName (QStringLiteral ("nbm815Popup"));
      box->setFixedWidth (3 * box->widest_ + 2 * gap);
      box->setFixedHeight (box->sizeHint ().height ());
      for (int i = 0; i < rest.size (); ++i)
        if (rest[i].window)
          if (auto * b = qobject_cast<QPushButton *> (box->widgets_[i])) connect (b, &QPushButton::clicked, m, &QMenu::close);
      auto * a = new QWidgetAction {m};
      a->setDefaultWidget (box);
      m->addAction (a);
      m->popup (more_->mapToGlobal (QPoint {0, more_->height ()}));
    }

  protected:
    void resizeEvent (QResizeEvent * e) override
    {
      QWidget::resizeEvent (e);
      arrange ();
      if (!strip_ && heightFor (e->size ().width ()) != heightFor (e->oldSize ().width ())) updateGeometry ();
    }

  private:
    static int const gap = 4;

    // «Comandi »», o il solo «»» dove la riga e' stretta: il minimo della striscia allargava la scheda e toglieva 14 caratteri ad
    // Attivita' di banda (MSHV a 1024 px)
    int moreWidth (bool tight = false) const
    {
      if (!more_) return 0;
      auto const fm = more_->fontMetrics ();
      return more_->sizeHint ().width () - fm.horizontalAdvance (more_->text ()) + fm.horizontalAdvance (tight ? moreText_.right (1) : moreText_);
    }
    // riquadro: tre colonne se ci stanno, se no due (vista 1024 al 125%: circa 300 px)
    int columns (int w) const {return std::max (1, std::min (3, (w + gap) / std::max (1, widest_ + gap)));}
    int heightFor (int w) const
    {
      if (!shown_) return 0;
      int const c = columns (w), rows = (shown_ + c - 1) / c;
      return rows * rowH_ + (rows - 1) * gap;
    }

    void arrange ()
    {
      auto put = [this] (QWidget * w, QRect r) {
          if (isRightToLeft ()) r.moveLeft (width () - r.right () - 1);
          w->setGeometry (r);
        };
      overflow_.clear ();
      if (!strip_)
        {
          int const c = columns (width ()), cw = (width () - (c - 1) * gap) / c;
          int n = 0;
          for (int i = 0; i < widgets_.size (); ++i)
            {
              if (now_.value (i)) {put (widgets_[i], {n % c * (cw + gap), n / c * (rowH_ + gap), cw, rowH_}); ++n;}
              if (widgets_[i]) widgets_[i]->setVisible (now_.value (i));
            }
          return;
        }
      bool const all = sum_ - gap <= width ();
      bool const tight = width () < moreWidth ();
      int const moreW = moreWidth (tight), room = all ? width () : width () - moreW - gap;
      int x = 0;
      for (int i = 0; i < widgets_.size (); ++i)
        {
          if (!now_.value (i)) {if (widgets_[i]) widgets_[i]->hide (); continue;}
          int const w = widgets_[i]->sizeHint ().width ();
          // dal primo che non ci sta, tutti nel pannello: l'ordine resta quello
          bool const fits = overflow_.isEmpty () && x + w <= room;
          if (fits) {put (widgets_[i], {x, (height () - rowH_) / 2, w, rowH_}); x += w + gap;}
          else overflow_ << i;
          widgets_[i]->setVisible (fits);
        }
      if (!overflow_.isEmpty ())
        {
          QString const t = tight ? moreText_.right (1) : moreText_;
          if (more_->text () != t) more_->setText (t);
          put (more_, {x, (height () - rowH_) / 2, moreW, rowH_});
        }
      more_->setVisible (!overflow_.isEmpty ());
    }

    QList<Cmd> cmds_;
    bool strip_;
    Syncs syncs_;
    QList<QWidget *> widgets_;
    QList<bool> now_;
    QList<int> overflow_;
    QPushButton * more_ {nullptr};
    QString moreText_;
    int rowH_ {0}, sum_ {0}, widest_ {0}, shown_ {0};
  };

  // il pannello con quel nome, dovunque sia
  CmdPanel * panelOf (QObject const * where, char const * name)
  {
    return dynamic_cast<CmdPanel *> (where->findChild<QWidget *> (QString::fromLatin1 (name)));
  }
}

// mappa degli spot WSPR del mio nominativo (pagina pubblica di wspr.rocks)
void MainWindow::nbmOpenSpotMap ()
{
  QDesktopServices::openUrl (QUrl {QStringLiteral ("https://wspr.rocks/livequery/?callsign=%1").arg (m_config.my_callsign ())});
}

// where: 0 striscia (normale, banda, Classica, MSHV), 1 riquadro Comandi (compatta e 1024), 2 riga dei modi (JTDX)
static QList<Cmd> nbmV815Ping (std::function<nbm::PingDisplay * ()> const& ping)
{
  // i comandi del modo nel display MS (FSK441: Soglia, Parziali, 2° decoder, Sked, No impulsi; JTMS, ISCAT e JT6M: S Limit;
  // MSK144: Decodifica tutto, Tempo reale). Dove il display sta nella finestra (MSHV) si vedono gia'. Finche' il display non
  // e' mai stato aperto non fanno niente, e qui non ci sono: c'e' il pulsante che lo apre
  QList<Cmd> out;
  for (int i = 0; i < nbm::PingDisplay::modeCommandCount; ++i)
    out << Cmd {QStringLiteral ("Ms%1").arg (i)
                , [ping, i] {auto * d = ping (); return d && !d->embedded () && d->modeCommandApplies (i);}
                , [ping, i] (QWidget * parent, Syncs& s) -> QWidget * {
                    auto * src = ping ()->modeCommand (i);
                    if (auto * sp = qobject_cast<QSpinBox *> (src)) return spinCopy (sp, [ping, i] {auto * d = ping (); return d ? d->modeCommandLabel (i) : QString {};}, parent, s);
                    return toggleCopy (static_cast<QAbstractButton *> (src), parent, s);
                  }, false};
  return out;
}

QWidget * MainWindow::nbmV815Panel (QWidget * parent, int where, char const * name)
{
  enum {Strip, Box, Jtdx};
  QList<Cmd> cmds;
  auto always = [] {return true;};
  auto qso = [this] {return m_mode != QLatin1String ("WSPR") && m_mode != QLatin1String ("Echo") && m_mode != QLatin1String ("FreqCal");};
  // interruttore che legge e scrive un'impostazione
  auto toggle = [&] (char const * id, bool check, QString const& text, QString const& tip, std::function<bool ()> shown
                     , std::function<bool ()> get, std::function<void (bool)> set) {
      cmds << Cmd {QString::fromLatin1 (id), shown, [=] (QWidget * p, Syncs& s) -> QWidget * {
          QAbstractButton * b = check ? static_cast<QAbstractButton *> (new QCheckBox {text, p}) : new QPushButton {text, p};
          b->setCheckable (true);
          b->setToolTip (tip);
          b->setChecked (get ());
          connect (b, &QAbstractButton::toggled, this, [get, set] (bool v) {if (v != get ()) set (v);});
          s << [b, get] {if (b->isChecked () != get ()) {QSignalBlocker k {b}; b->setChecked (get ());}};
          return b;
        }, false};
    };
  auto window = [&] (char const * id, QString const& text, QString const& tip, std::function<bool ()> shown, std::function<void ()> open
                     , std::function<QString ()> live = {}) {
      cmds << Cmd {QString::fromLatin1 (id), shown, [=] (QWidget * p, Syncs& s) -> QWidget * {
          auto * b = new QPushButton {live ? live () : text, p};
          b->setToolTip (tip);
          b->setFocusPolicy (Qt::NoFocus);
          connect (b, &QPushButton::clicked, this, [this, open] {QTimer::singleShot (0, this, open);});
          if (live) s << [b, live] {if (b->text () != live ()) b->setText (live ());};
          return b;
        }, true};
    };

  if (where != Jtdx)
    {
      // quelli che stavano solo nella vista JTDX: stesse impostazioni e stesse strade (mainwindow_nbmlayout.cpp, nbmApplyJtdxLayout)
      toggle ("Spot", true, tr ("Spot"), tr ("Send the decodes to PSK Reporter (the same box as in Settings)"), always
              , [this] {return m_config.spot_to_psk_reporter_setting ();}, [this] (bool v) {
                  m_config.set_spot_to_psk_reporter (v);
                  if (v) pskSetLocal (nominalRxBand ());
                  else m_psk_Reporter.sendReport (true);
                  LOG_INFO ("Comandi: Spot (PSK Reporter) " << (v ? "acceso" : "spento"));
                });
      toggle ("OneQso", false, tr ("1 QSO"), tr ("Switch TX off after sending 73 (the same box as in Settings)"), qso
              , [this] {return m_config.disable_TX_on_73 ();}, [this] (bool v) {
                  m_config.set_disable_TX_on_73 (v);
                  LOG_INFO ("Comandi: 1 QSO (TX spento dopo il 73) " << (v ? "acceso" : "spento"));
                });
      toggle ("AnsB4", false, tr ("Ans. B4"), tr ("Answer also the stations already worked on this band (off = Ignore stations worked before on band)"), qso
              , [this] {return !ui->actionIgnoreB4->isChecked ();}, [this] (bool v) {
                  if (ui->actionIgnoreB4->isChecked () == v) ui->actionIgnoreB4->trigger ();
                });
      toggle ("SkipTx1", true, tr ("SkipTx1"), tr ("Start the QSO from Tx 2, without Tx 1 (the same as a double click on Tx 1)")
              , [this, qso] {return qso () && m_mode != QLatin1String ("JTTY");}
              , [this] {return !m_tx1_enabled_preference;}, [this] (bool v) {nbmSetTx1Wanted (!v, "SkipTx1 dei Comandi");});
      // Multi Answer (FT8 e FT4): l'interruttore stava nella scheda della compatta, altrove solo nel menu. La strada e' quella del menu
      toggle ("MultiAnswer", false, QStringLiteral ("Multi Answer"), tr ("Multi Answer on/off (also in ☰)")
              , [this] {return m_nbmMaAct && (m_mode == QLatin1String ("FT8") || m_mode == QLatin1String ("FT4"));}
              , [this] {return m_nbmMaAct && m_nbmMaAct->isChecked ();}
              , [this] (bool v) {if (m_nbmMaAct && m_nbmMaAct->isEnabled ()) m_nbmMaAct->setChecked (v);});
      // Blocca la Freq Tx: nella 1024 era solo in «Altro…» (la compatta ha il suo pulsante). Come il clic sulla casella vera
      toggle ("Hold", true, ui->cbHoldTxFreq->text (), ui->cbHoldTxFreq->toolTip ()
              , [this, where] {return where == Box && nbm1024On () && !ui->cbHoldTxFreq->isHidden ();}
              , [this] {return ui->cbHoldTxFreq->isChecked ();}
              , [this] (bool v) {ui->cbHoldTxFreq->setChecked (v); on_cbHoldTxFreq_clicked (v);});
      cmds << Cmd {QStringLiteral ("Dt"), always, [this] (QWidget * p, Syncs& s) -> QWidget * {
          auto * dt = new QDoubleSpinBox {p};
          dt->setPrefix (tr ("DT "));
          dt->setSuffix (QStringLiteral (" s"));
          dt->setDecimals (1);
          dt->setRange (0.0, 0.5);
          dt->setSingleStep (0.1);
          dt->setToolTip (tr ("Delay between PTT and the start of the TX audio (the same value as in Settings)"));
          dt->setValue (m_config.txDelay ());
          connect (dt, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, [this] (double v) {
              if (qAbs (v - m_config.txDelay ()) < 0.01) return;
              m_config.set_tx_delay (v);
              LOG_INFO ("Comandi: DT (ritardo TX) " << v << " s");
            });
          s << [this, dt] {
              if (dt->hasFocus () || qAbs (dt->value () - m_config.txDelay ()) <= 0.01) return;
              QSignalBlocker k {dt};
              dt->setValue (m_config.txDelay ());
            };
          return dt;
        }, false};
      // CL: solo FT8, come il sottomenu; ogni scelta e' la voce del menu, che scrive e fa ripartire il decoder
      cmds << Cmd {QStringLiteral ("Cl"), [this] {return m_mode == QLatin1String ("FT8");}, [this] (QWidget * p, Syncs& s) -> QWidget * {
          auto * b = new QToolButton {p};
          b->setPopupMode (QToolButton::InstantPopup);
          b->setToolButtonStyle (Qt::ToolButtonTextOnly);
          b->setFocusPolicy (Qt::NoFocus);
          if (auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuThinning"))) {b->setMenu (m); b->setToolTip (m->toolTip ());}
          auto look = [this, b] {
              int const v = m_settings->value ("NBM/CandThin", 0).toInt ();
              QString const t = v >= 10 && v <= 100 ? QStringLiteral ("CL %1 %").arg (v) : QStringLiteral ("CL Auto");
              if (b->text () != t) b->setText (t);
            };
          look ();
          s << look;
          return b;
        }, false};
      // le tre righe della JTDX (nominativi, locatori, paesi), con le spunte e il colore: la stessa finestra del menu
      window ("Highlight", tr ("Highlight"), tr ("Highlight callsigns, grids, countries…"), always, [this] {
          if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActHighlight"))) a->trigger ();
        });
      // nella vista normale questi stanno nella fascia blu e nella riga della Caccia. La striscia serve anche alla MSHV e, in WSPR,
      // alla compatta e alla 1024, che li' tornano alla scheda normale
      auto noHeader = [this, where, normal = std::make_shared<QPointer<QAction>> ()] {
          if (where == Box) return true;
          if (!*normal) *normal = findChild<QAction *> (QStringLiteral ("nbmActViewNormal"));
          return *normal && !(*normal)->isChecked ();
        };
      window ("HuntGear", QStringLiteral ("⚙"), tr ("Hunt W&P+ options"), noHeader, [this] {
          if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActHuntOptions"))) a->trigger ();
        });
      cmds << Cmd {QStringLiteral ("Dxped"), [this, noHeader] {return noHeader () && m_mode == QLatin1String ("FT8");}, [this] (QWidget * p, Syncs& s) -> QWidget * {
          auto * b = new QToolButton {p};
          b->setPopupMode (QToolButton::InstantPopup);
          b->setToolButtonStyle (Qt::ToolButtonTextOnly);
          b->setFocusPolicy (Qt::NoFocus);
          b->setMenu (m_nbmDxpedMenu);
          b->setToolTip (tr ("Fox and Hound: what is on now; click to choose"));
          auto look = [this, b] {
              auto const c = nbmDxpedCurrent ();
              QString const t = c == nbm::dxped::Choice::Off ? QStringLiteral ("Fox/Hound") : nbm::dxped::name (c);
              if (b->text () != t) b->setText (t);
            };
          look ();
          s << look;
          return b;
        }, false};
      auto bars = [] (char const * text) {return QCoreApplication::translate ("nbm::TopBars", text);};
      window ("Spectrum", bars ("Open spectrum"), bars ("Open the wide spectrum and waterfall window"), noHeader
              , [this] {on_actionWide_Waterfall_triggered ();});
      // nella MSHV il display MS e' gia' nella finestra; in WSPR lo stesso pulsante apre la mappa degli spot
      window ("MsDisplay", bars ("Open MS display"), bars ("Open the meteor scatter display (pings and their decodes)")
              , [this, noHeader] {return noHeader () && (m_mode == QLatin1String ("WSPR") || !(m_nbmPing && m_nbmPing->embedded ()));}
              , [this] {if (m_mode == QLatin1String ("WSPR")) nbmOpenSpotMap (); else nbmShowMsDisplaySoon ();}
              , [this, bars] {return m_mode == QLatin1String ("WSPR") ? bars ("Spot map") : bars ("Open MS display");});
      window ("NewProfile", QStringLiteral ("+ ") + tr ("Profile"), tr ("New profile: name, callsign and grid locator"), noHeader, [this] {nbmProfEdit (-1);});
    }
  cmds = nbmV815Ping ([this] {return m_mode == QLatin1String ("MSK144") ? m_nbmPing.data () : nullptr;}) + cmds;   // prima quelli del modo
  auto * w = new CmdPanel {parent, cmds, where != Box, tr ("Commands")};
  w->setObjectName (QString::fromLatin1 (name));
  return w;
}

// riquadro Comandi della compatta e della 1024: i comandi veri del modo subito sotto F Tol, T/R e Sottomodo; gli altri in fondo
void MainWindow::nbmV815Commands (QWidget * in, QGridLayout * pairs, std::function<QWidget * (QWidget *)> const& take)
{
  auto * v = in ? qobject_cast<QVBoxLayout *> (in->layout ()) : nullptr;
  if (!v || !pairs) return;
  if (take (m_maxDriftLabel)) pairs->addWidget (m_maxDriftLabel, 1, 2);
  if (take (ui->sbMaxDrift)) pairs->addWidget (ui->sbMaxDrift, 1, 3);
  auto * h = new QHBoxLayout;
  h->setObjectName (QStringLiteral ("nbm815Real"));
  h->setSpacing (4);
  for (QWidget * w : std::initializer_list<QWidget *> {ui->cbTx6, ui->ClrAvgButton, ui->pbBestSP, ui->syncSpinBox, ui->cbSWL, ui->cbFast9})
    if (take (w)) h->addWidget (w, qobject_cast<QCheckBox *> (w) ? 0 : 1, Qt::AlignVCenter);
  pairs->addLayout (h, 2, 0, 1, 4);
  v->addWidget (nbmV815Panel (in, 1, "nbm815Box"));
}

// Quanto del riquadro Comandi non si prende posto a Frequenza RX: ci si arriva scorrendo. Sono le righe di questa voce e, nella
// compatta, quelle oltre la decima: e' l'altezza che il riquadro aveva nella 1.17.0 in tutti i modi (216-220 px; misurato a
// 1024x768 e 1600x900), e senza il tetto in Q65 e MSK144 Frequenza RX perdeva due o tre righe. Sopra i 900 px di finestra va
// al riquadro ogni pixel in piu', senza salti
int MainWindow::nbmV815Extra () const
{
  auto * in = findChild<QWidget *> (QStringLiteral ("nbmG19CommandsInner"));
  auto * p = in ? panelOf (in, "nbm815Box") : nullptr;
  if (!p) return 0;
  int const whole = in->sizeHint ().height ();
  int base = whole;
  if (!p->isHidden () && p->sizeHint ().height () > 0) base -= p->sizeHint ().height () + 4;
  if (auto * row = in->findChild<QHBoxLayout *> (QStringLiteral ("nbm815Real")))   // Tx6, Cancella media, Best S+P...
    if (!row->isEmpty ()) base -= row->sizeHint ().height () + 4;
  if (!nbm1024On ()) base = std::min (base, 10 * (fontMetrics ().height () + 8));   // la 1024 ha il suo conto (nbm1024Arrange)
  return std::max (0, whole - base - std::max (0, height () - 900));
}

// Vista JTDX: ⚙, Sottomodo, Best S+P (FT4) e Multi Answer (FT8, FT4) nella riga di F Tol e T/R; sotto, una riga che c'e' solo nei
// modi che la usano: Max Drift, Tx6 e Cancella media (Q65, JT65), «Trasmetti al prossimo ciclo» (WSPR), FSK441 e altri modi MS
void MainWindow::nbmV815Jtdx (std::function<QWidget * (QWidget *)> const& borrow)
{
  auto * top = findChild<QWidget *> (QStringLiteral ("nbmJtdxTop"));
  auto * g = top ? qobject_cast<QGridLayout *> (top->layout ()) : nullptr;
  auto * ms = top ? top->findChild<QWidget *> (QStringLiteral ("nbmJtdxMs")) : nullptr;
  auto * h = ms ? qobject_cast<QBoxLayout *> (ms->layout ()) : nullptr;
  if (!g || !h) return;
  int const rowH = nbm::txrows::compactRowHeight (ui->tx1);
  auto fit = [rowH] (QWidget * w) {w->setMinimumWidth (0); w->setMaximumHeight (rowH);};
  auto * gear = new QPushButton {QStringLiteral ("⚙"), ms};
  gear->setObjectName (QStringLiteral ("nbmJtdxHuntGear"));
  gear->setToolTip (tr ("Hunt W&P+ options"));
  gear->setFocusPolicy (Qt::NoFocus);
  gear->setStyleSheet (QStringLiteral ("QPushButton {padding-left: 3px; padding-right: 3px;}"));
  gear->setFixedWidth (gear->fontMetrics ().horizontalAdvance (gear->text ()) + 12);
  fit (gear);
  gear->setMinimumWidth (gear->maximumWidth ());
  connect (gear, &QPushButton::clicked, this, [this] {if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActHuntOptions"))) a->trigger ();});
  h->insertWidget (0, gear);
  for (QWidget * w : std::initializer_list<QWidget *> {m_submodeLabel, ui->sbSubmode, ui->pbBestSP})
    if (borrow (w)) {fit (w); h->addWidget (w);}
  // Multi Answer nella stessa riga, che in FT8 e FT4 e' libera
  auto * ma = new QPushButton {QStringLiteral ("Multi Answer"), ms};
  ma->setObjectName (QStringLiteral ("nbmJtdxMultiAnswer"));
  ma->setCheckable (true);
  ma->setToolTip (tr ("Multi Answer on/off (also in ☰)"));
  ma->setStyleSheet (QStringLiteral ("QPushButton {padding-left: 4px; padding-right: 4px;}"
                                     " QPushButton:checked {background: #1e6fd9; color: white; border-color: #1e6fd9;}"));
  fit (ma);
  h->addWidget (ma);
  auto maSync = [this, ma] {
      bool const want = m_nbmMaAct && (m_mode == QLatin1String ("FT8") || m_mode == QLatin1String ("FT4"));
      if (ma->isHidden () == want) ma->setVisible (want);
      if (m_nbmMaAct && ma->isChecked () != m_nbmMaAct->isChecked ()) {QSignalBlocker k {ma}; ma->setChecked (m_nbmMaAct->isChecked ());}
    };
  connect (ma, &QPushButton::toggled, this, [this, maSync] (bool on) {
      if (m_nbmMaAct && m_nbmMaAct->isEnabled ()) m_nbmMaAct->setChecked (on);
      maSync ();   // se il menu dice no, il pulsante torna allo stato vero
    });
  maSync ();
  // il contenitore dell'entrata prima e' vuoto: i comandi veri sono tornati a posto uscendo
  delete top->findChild<QWidget *> (QStringLiteral ("nbmJtdxModeRow"));
  auto * row = new QWidget {top};
  row->setObjectName (QStringLiteral ("nbmJtdxModeRow"));
  auto * l = new QHBoxLayout {row};
  l->setContentsMargins (0, 0, 0, 0);
  l->setSpacing (3);
  for (QWidget * w : std::initializer_list<QWidget *> {m_maxDriftLabel, ui->sbMaxDrift, ui->cbTx6, ui->ClrAvgButton, ui->pbTxNext})
    if (borrow (w)) {fit (w); l->addWidget (w);}
  auto * panel = nbmV815Panel (row, 2, "nbmJtdxModeCmds");
  l->addWidget (panel, 1000);
  l->addStretch (1);
  int const at = g->indexOf (ms);
  int r = g->rowCount () - 1, c = 0, rs = 1, cs = 1;
  if (at >= 0) g->getItemPosition (at, &r, &c, &rs, &cs);
  g->addWidget (row, r + 1, 0, 1, 5);   // sempre la stessa riga, anche alla seconda entrata
  auto sync = [this, row, panel, maSync, gear, h, l] {
      maSync ();
      static_cast<CmdPanel *> (panel)->sync ();
      bool any = static_cast<CmdPanel *> (panel)->shownCount () > 0;
      for (QWidget * w : std::initializer_list<QWidget *> {ui->sbMaxDrift, ui->cbTx6, ui->ClrAvgButton, ui->pbTxNext}) any = any || (w->parentWidget () == row && !w->isHidden ());
      if (row->isHidden () == any) row->setVisible (any);
      // ⚙ sta nella riga sotto quando c'e': in Q65 a 1024 px spingeva Sottomodo oltre il bordo
      if (auto * to = any ? static_cast<QBoxLayout *> (l) : h; to->indexOf (gear) < 0) {(any ? h : static_cast<QBoxLayout *> (l))->removeWidget (gear); to->insertWidget (0, gear); gear->show ();}
      // IC8TEM-Claude (29/12, voce 819): con lei scende anche Sh: a 800 px la riga con Sottomodo chiedeva più della finestra
      // (443 px) e le caselle si coprivano
      if (auto * sh = ui->cbShMsgs; sh->parentWidget () == h->parentWidget () || sh->parentWidget () == row)
        if (auto * to = any ? static_cast<QBoxLayout *> (l) : h; to->indexOf (sh) < 0)
          {
            bool const hidden = sh->isHidden ();
            (any ? h : static_cast<QBoxLayout *> (l))->removeWidget (sh);
            to->insertWidget (any ? 1 : std::max (0, h->indexOf (ui->sbTR) + 1), sh);
            sh->setVisible (!hidden);
          }
      // la scheda nascosta riallinea le sue scritte (130 px), come per F Tol e T/R
      for (QWidget * x : std::initializer_list<QWidget *> {m_submodeLabel, m_maxDriftLabel, ui->sbSubmode, ui->sbMaxDrift})
        if (x && x->minimumWidth () != 0) x->setMinimumWidth (0);
    };
  sync ();
  auto * t = new QTimer {row};
  // fuori dalla vista la riga resta, nascosta, fino all'entrata dopo: il giro non deve toccare le scritte tornate nella scheda
  connect (t, &QTimer::timeout, row, [this, sync] {if (nbmJtdxViewOn () && !isMinimized ()) sync ();});
  t->start (500);
}

// 5 (revisione): con Fox, col Pile-up Q65 e con la scheda Multi Answer accesa il riquadro Comandi della compatta lascia il posto alla
// loro lista. Il pulsante «Comandi», che c'e' solo allora, lo riapre; finita quella condizione tutto torna da solo (g19CmdSync)
bool MainWindow::nbmV815Forced () const
{
  return property ("nbmCmdForce").toBool ();
}

QPushButton * MainWindow::nbmV815CommandsButton (QWidget * parent)
{
  auto * b = new QPushButton {tr ("Commands"), parent};
  b->setObjectName (QStringLiteral ("nbm815Reopen"));
  b->setCheckable (true);
  b->setFocusPolicy (Qt::NoFocus);
  b->setStyleSheet (QStringLiteral ("QPushButton {padding-left: 6px; padding-right: 6px;}"
                                    " QPushButton:checked {background: #1e6fd9; color: white; border-color: #1e6fd9;}"));
  b->hide ();
  connect (b, &QPushButton::toggled, this, [this] (bool on) {
      setProperty ("nbmCmdForce", on);
      LOG_INFO ("Vista compatta: riquadro Comandi " << (on ? "riaperto" : "richiuso") << " dall'operatore (" << m_mode << ")");
      nbmRefreshCompactMa ();
    });
  return b;
}

// rule: il riquadro ha il suo posto da se'. true = si mostra
bool MainWindow::nbmV815Want (bool g19, bool rule)
{
  if (rule && nbmV815Forced ()) setProperty ("nbmCmdForce", false);
  if (auto * b = findChild<QPushButton *> (QStringLiteral ("nbm815Reopen")))
    {
      bool const see = g19 && !rule && !nbm1024On ();
      if (b->isHidden () == see) b->setVisible (see);
      if (b->isChecked () != nbmV815Forced ()) {QSignalBlocker k {b}; b->setChecked (nbmV815Forced ());}
    }
  return rule || (g19 && nbmV815Forced ());
}

// Prova senza schermo (NBM_V815_CHECK=<file>, con NBM_TEST_GUI e NBM_TEST_NO_TX): in ogni vista e in ogni modo i comandi che
// servono si vedono o sono in «Comandi »», quelli degli altri modi no; le copie seguono le Impostazioni nei due versi; uscendo i
// comandi veri tornano al loro posto; Abilita TX non si accende mai
void MainWindow::nbmV815Check (QString const& file)
{
  struct State {QStringList out; int errors {0}; bool tx {false};};
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok) {
      st->out << (ok ? QStringLiteral ("ok      ") : QStringLiteral ("ERRORE  ")) + what;
      if (!ok) ++st->errors;
    };
  connect (ui->autoButton, &QPushButton::toggled, this, [st] (bool on) {st->tx = st->tx || on;});
  enum V {Normal, Compact, V1024, Jtdx, Mshv};
  static char const * const viewNames[] {"Normale", "Compatta", "1024", "JTDX", "MSHV"};
  static char const * const viewActs[] {"nbmActViewNormal", "nbmActViewCompact", "nbmActView1024", "nbmActViewJtdx", "nbmActViewMshv"};
  auto popups = std::make_shared<int> (0);
  // dove stanno i comandi veri nella vista normale: alla fine devono essere li', nello stesso layout
  auto places = [this] {
      QStringList l;
      for (QWidget * x : std::initializer_list<QWidget *> {m_submodeLabel, ui->sbSubmode, m_maxDriftLabel, ui->sbMaxDrift, ui->cbTx6, ui->ClrAvgButton
                                                           , ui->pbBestSP, ui->pbTxNext, ui->syncSpinBox, ui->cbSWL, ui->cbFast9})
        {
          auto * p = x->parentWidget ();
          bool in = false;
          if (p) for (auto * y : p->findChildren<QLayout *> ()) in = in || y->indexOf (x) >= 0;
          l << QStringLiteral ("%1 in %2%3").arg (x->objectName (), p ? p->objectName () : QStringLiteral ("nessuno"), in ? "" : " (fuori dal layout)");
        }
      return l;
    };
  auto start = std::make_shared<QStringList> ();
  auto look = [=] (int v, QString const& mode) {
      nbmDropAlerts (true);
      QString const w = QLatin1String (viewNames[v]) + QLatin1Char (' ') + mode;
      bool const right = (mode != QLatin1String ("FSK441") && mode != QLatin1String ("MSK144")) ? m_mode == mode : m_nbmPing && m_nbmPing->msMode () == mode && m_mode == QLatin1String ("MSK144");
      check (w + QStringLiteral (": modo giusto (%1)").arg (m_mode), right);
      // comandi veri: si vedono nel loro modo, e solo li'
      auto real = [&] (QWidget * x, bool want) {
          bool const vis = x->isVisibleTo (this);
          check (QStringLiteral ("%1: %2 %3").arg (w, x->objectName (), want ? "si vede" : "nascosto"), vis == want);
          if (!vis || !want) return;
          for (auto * p = x->parentWidget (); p; p = p->parentWidget ())
            if (auto * sc = qobject_cast<QScrollArea *> (p)) sc->ensureWidgetVisible (x, 0, 0);
          auto const part = x->visibleRegion ().boundingRect ();
          check (QStringLiteral ("%1: %2 intero (%3x%4, in vista %5x%6)").arg (w, x->objectName ()).arg (x->width ()).arg (x->height ()).arg (part.width ()).arg (part.height ())
                 , part.width () >= x->width () - 1 && part.height () >= std::min (12, x->height ()) && x->width () >= x->minimumSizeHint ().width () - 6);
        };
      bool const q65 = mode == QLatin1String ("Q65"), jt65 = mode == QLatin1String ("JT65");
      real (ui->sbSubmode, q65 || jt65);
      real (ui->sbMaxDrift, q65);
      real (ui->cbTx6, q65);
      if (!jt65) real (ui->ClrAvgButton, q65);   // in JT65 dipende dalle funzioni VHF
      real (ui->pbBestSP, mode == QLatin1String ("FT4"));
      real (ui->pbTxNext, mode == QLatin1String ("WSPR"));
      bool const wspr = mode == QLatin1String ("WSPR"), side = (v == Compact || v == V1024) && !wspr;   // in WSPR torna la scheda normale
      auto * panel = panelOf (this, v == Jtdx ? "nbmJtdxModeCmds" : side ? "nbm815Box" : "nbm815Strip");
      check (w + QStringLiteral (": pannello dei comandi"), panel);
      if (!panel) return;
      if (side)
        for (auto * p = panel->parentWidget (); p; p = p->parentWidget ())
          if (auto * sc = qobject_cast<QScrollArea *> (p)) sc->ensureWidgetVisible (panel, 0, 0);
      if (side)
        if (auto * sc = findChild<QScrollArea *> (QStringLiteral ("nbmG19Commands")); sc && sc->widget ())
          check (QStringLiteral ("%1: riquadro Comandi non tagliato a destra (%2 px in %3)").arg (w).arg (sc->widget ()->width ()).arg (sc->viewport ()->width ())
                 , sc->widget ()->width () <= sc->viewport ()->width ());
      panel->sync ();
      auto has = [&] (char const * name, bool want) {
          int const s = panel->state (QLatin1String (name));
          check (QStringLiteral ("%1: %2 %3 (%4)").arg (w, QLatin1String (name), want ? "c'e'" : "non c'e'").arg (s), want ? s > 0 : s == 0);
        };
      bool const own = v != Jtdx, bar = own && v != Normal;
      for (auto const * n : {"Spot", "Dt", "Highlight"}) has (n, own);
      for (auto const * n : {"OneQso", "AnsB4", "SkipTx1"}) has (n, own && !wspr);
      has ("Cl", own && mode == QLatin1String ("FT8"));
      for (auto const * n : {"HuntGear", "Spectrum", "NewProfile"}) has (n, bar);
      bool const ft8 = mode == QLatin1String ("FT8"), ftx = ft8 || mode == QLatin1String ("FT4");
      has ("Dxped", bar && ft8);
      has ("MultiAnswer", own && ftx);
      has ("Hold", v == V1024 && side && !ui->cbHoldTxFreq->isHidden ());
      if (v == Jtdx)
        {
          if (auto * b = findChild<QPushButton *> (QStringLiteral ("nbmJtdxMultiAnswer"))) real (b, ftx); else check (w + QStringLiteral (": Multi Answer"), false);
          if (auto * b = findChild<QPushButton *> (QStringLiteral ("nbmJtdxHuntGear"))) real (b, true); else check (w + QStringLiteral (": ⚙"), false);
        }
      // FT8 e FT4: CQ selettivo in ogni vista, e solo li'
      if (m_nbmCqDirCombo) real (m_nbmCqDirCombo, ftx);
      bool const fsk = mode == QLatin1String ("FSK441") && v != Mshv, msk = mode == QLatin1String ("MSK144") && v != Mshv;
      has ("MsDisplay", bar && !(v == Mshv && (mode == QLatin1String ("FSK441") || mode == QLatin1String ("MSK144"))));
      if (!fsk) for (auto const * n : {"Ms8", "Ms9"}) has (n, msk);
      for (auto const * n : {"Ms0", "Ms1", "Ms2", "Ms3", "Ms4", "Ms5", "Ms7"}) has (n, fsk);
      has ("Ms6", false);
      if (v == Jtdx) return;
      // le copie nei due versi, senza lasciare tracce
      if (auto * b = panel->findChild<QAbstractButton *> (QStringLiteral ("nbm815OneQso")); b && !wspr)
        {
          bool const was = m_config.disable_TX_on_73 ();
          b->setChecked (!was);
          bool const a = m_config.disable_TX_on_73 () == !was;
          m_config.set_disable_TX_on_73 (was);
          panel->sync ();
          check (w + QStringLiteral (": 1 QSO segue le Impostazioni nei due versi"), a && b->isChecked () == was);
        }
      if (auto * b = panel->findChild<QAbstractButton *> (QStringLiteral ("nbm815AnsB4")); b && !wspr)
        {
          bool const was = ui->actionIgnoreB4->isChecked ();
          b->setChecked (was);
          bool const a = ui->actionIgnoreB4->isChecked () == !was;
          ui->actionIgnoreB4->trigger ();
          panel->sync ();
          check (w + QStringLiteral (": Risp. B4 e' il contrario della voce di menu"), a && ui->actionIgnoreB4->isChecked () == was && b->isChecked () == !was);
        }
      // andata e ritorno: l'impostazione cambia con la copia e poi torna com'era
      auto trip = [&] (char const * name, std::function<bool ()> const& get) {
          auto * b = panel->findChild<QAbstractButton *> (QStringLiteral ("nbm815") + QLatin1String (name));
          if (!b || panel->state (QLatin1String (name)) == 0) return;
          bool const was = get ();
          b->setChecked (!b->isChecked ());
          bool const a = get () != was;
          b->setChecked (!b->isChecked ());
          check (QStringLiteral ("%1: %2 nei due versi").arg (w, QLatin1String (name)), a && get () == was);
        };
      trip ("SkipTx1", [this] {return m_tx1_enabled_preference;});
      trip ("Hold", [this] {return ui->cbHoldTxFreq->isChecked ();});
      if (fsk)
        if (auto * c = panel->findChild<QSpinBox *> (QStringLiteral ("nbm815Ms0")))
          if (auto * s = qobject_cast<QSpinBox *> (m_nbmPing->modeCommand (0)))
            {
              int const was = s->value ();
              c->setValue (2);
              bool const a = s->value () == 2;
              s->setValue (0);
              panel->sync ();
              check (w + QStringLiteral (": Soglia segue il display MS nei due versi"), a && c->value () == 0);
              s->setValue (was);
            }
      // il pannello a comparsa
      if (panel->state (QStringLiteral ("Highlight")) == 2)
        {
          panel->popup ();
          ++*popups;
          auto * box = panelOf (panel, "nbm815Popup");
          check (w + QStringLiteral (": «Comandi »» apre il resto (Evidenzia)"), box && box->isVisible () && box->state (QStringLiteral ("Highlight")) == 1);
          if (box) box->window ()->close ();
        }
    };
  auto view = [this] (int v) {
      return [this, v] {
          nbmDropAlerts (true);
          if (auto * a = findChild<QAction *> (QString::fromLatin1 (viewActs[v])); a && !a->isChecked ()) a->trigger ();
          QTimer::singleShot (1000, this, [this, v] {
              resize (1024, 768);
              if (v == V1024 && nbm1024CanOpenCommands () && !nbm1024CommandsOpen ()) nbm1024SetCommands (true);
            });
        };
    };
  auto mode = [this] (QString const& m) {
      return [this, m] {
          bool const fsk = m == QLatin1String ("FSK441");
          if (auto * a = m == QLatin1String ("FT8") ? ui->actionFT8 : m == QLatin1String ("FT4") ? ui->actionFT4 : m == QLatin1String ("Q65") ? ui->actionQ65
              : m == QLatin1String ("JT65") ? ui->actionJT65 : m == QLatin1String ("WSPR") ? ui->actionWSPR : ui->actionMSK144; !a->isChecked ()) a->trigger ();
          if (!fsk && m != QLatin1String ("MSK144")) return;
          QTimer::singleShot (300, this, [this, m] {
              nbmEnsurePingDisplay ();
              if (auto * b = m_nbmPing->findChild<QPushButton *> (QStringLiteral ("nbmPingMode_") + m); b && !b->isChecked ()) b->click ();
            });
        };
    };
  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  QStringList const modes {"FT8", "FT4", "Q65", "JT65", "FSK441", "MSK144", "WSPR"};
  *steps << view (Normal) << mode (QStringLiteral ("Q65")) << [=] {*start = places ();};
  for (int v : {int (Jtdx), int (Compact), int (V1024), int (Mshv), int (Normal)})
    {
      *steps << mode (QStringLiteral ("FT8")) << view (v);
      for (auto const& m : modes)
        {
          *steps << mode (m);
          if (m == QLatin1String ("WSPR")) *steps << [] {};   // la scheda di WSPR si assesta dopo
          *steps << [=] {look (v, m);};
        }
      if (v == Compact)
        *steps << mode (QStringLiteral ("FT8")) << [=] {setProperty ("nbmCmdForce", false); if (m_nbmMaAct) m_nbmMaAct->setChecked (true);} << [=] {
            // Multi Answer accesa: il riquadro lascia il posto alla scheda, «Comandi» lo riapre
            auto * b = findChild<QPushButton *> (QStringLiteral ("nbm815Reopen"));
            auto * p = panelOf (this, "nbm815Box");
            check (QStringLiteral ("Compatta, Multi Answer accesa: pulsante «Comandi» al posto del riquadro"), m_nbmMaOn && b && b->isVisible () && p && !p->isVisible ());
            if (b) b->click ();
          } << [=] {
            auto * p = panelOf (this, "nbm815Box");
            check (QStringLiteral ("Compatta, Multi Answer accesa: «Comandi» riapre il riquadro"), p && p->isVisible ());
            if (m_nbmMaAct) m_nbmMaAct->setChecked (false);
          } << [=] {
            auto * b = findChild<QPushButton *> (QStringLiteral ("nbm815Reopen"));
            check (QStringLiteral ("Compatta, Multi Answer spenta: tutto come prima"), b && b->isHidden () && !nbmV815Forced () && !m_nbmMaOn);
          };
      if (v == Mshv) *steps << mode (QStringLiteral ("MSK144"));   // il display MS torna in MSK144
    }
  *steps << mode (QStringLiteral ("Q65")) << [=] {
      // dopo il giro: i comandi veri sono nella scheda, non nei contenitori delle altre viste
      auto const now = places ();
      for (int i = 0; i < now.size (); ++i) check (QStringLiteral ("Normale: tornato al suo posto, ") + now[i], now[i] == start->value (i));
      check (QStringLiteral ("pannello «Comandi »» provato %1 volte").arg (*popups), *popups > 0);
    } << view (Jtdx) << [=] {look (Jtdx, QStringLiteral ("Q65"));} << view (Normal) << mode (QStringLiteral ("FT8"));
  auto run = std::make_shared<std::function<void (int)>> ();
  *run = [=] (int i) {
      if (i >= steps->size ())
        {
          check (QStringLiteral ("Abilita TX mai acceso"), !st->tx && !m_auto);
          nbm::writeCheckReport (file, st->out, st->errors);
          QCoreApplication::exit (st->errors ? 1 : 0);
          return;
        }
      steps->at (i) ();
      QTimer::singleShot (1800, this, [run, i] {(*run) (i + 1);});
    };
  (*run) (0);
}
