// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 741, IC8TEM: «Sì, tutti e 12»): i comandi che si trovavano solo nella vista normale o nel menu,
// portati nelle viste compatta, 1024 e JTDX (docs/VOCE-741-COMANDI-VISTE.md, numeri 1-11 e 13). Ognuno e' il comando vero in
// prestito, o una copia che lo segue nei due versi (voce 445): mai due stati diversi. Nessuno fa partire la TX: il ◀▶ passa dal
// pulsante vero, che durante la TX rifiuta. Da mainwindow_nbmlayout.cpp arrivano solo due agganci, uno per vista.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QCursor>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QWidgetAction>

#include "Logger.hpp"
#include "NbmCheckReport.hpp"
#include "NbmDxped.hpp"
#include "NbmHunt.hpp"
#include "NbmTxRowsFit.hpp"
#include "NbmWheelGuard.hpp"

namespace
{
  // il layout, anche annidato, che contiene il widget
  QLayout * layoutOf (QLayout * l, QWidget * w)
  {
    if (!l || !w) return nullptr;
    if (l->indexOf (w) >= 0) return l;
    for (int i = 0; i < l->count (); ++i)
      if (auto * r = layoutOf (l->itemAt (i)->layout (), w)) return r;
    return nullptr;
  }

  // la copia e' grigia e nascosta quando lo e' il comando vero; il giro di mezzo secondo vive quanto la copia, cioe' la vista
  void follow (QWidget * copy, QWidget * src, bool shown)
  {
    auto sync = [copy, s = QPointer<QWidget> {src}, shown] {
        if (!s) return;
        if (copy->isEnabled () != s->isEnabled ()) copy->setEnabled (s->isEnabled ());
        if (shown && copy->isHidden () != s->isHidden ()) copy->setVisible (!s->isHidden ());
      };
    sync ();
    auto * t = new QTimer {copy};
    QObject::connect (t, &QTimer::timeout, copy, sync);
    t->start (500);
  }

  // cursore che segue quello vero nei due versi; il giro serve all'AGC, che al cambio di banda si ricarica senza segnali
  QSlider * sliderCopy (QSlider * src, Qt::Orientation o, char const * name, QWidget * parent)
  {
    auto * d = new QSlider {o, parent};
    d->setObjectName (QString::fromLatin1 (name));
    d->setRange (src->minimum (), src->maximum ());
    d->setSingleStep (src->singleStep ());
    d->setPageStep (src->pageStep ());
    d->setValue (src->value ());
    auto const base = src->toolTip ();
    auto tip = [d, base] {d->setToolTip (QStringLiteral ("%1 dB\n%2").arg (d->value ()).arg (base));};
    tip ();
    QObject::connect (d, &QSlider::valueChanged, src, [src] (int v) {if (src->value () != v) src->setValue (v);});
    QObject::connect (d, &QSlider::valueChanged, d, tip);
    QObject::connect (d, &QSlider::sliderMoved, d, [d] (int v) {QToolTip::showText (QCursor::pos (), QStringLiteral ("%1 dB").arg (v), d);});
    QObject::connect (src, &QSlider::valueChanged, d, [d] (int v) {if (d->value () != v) d->setValue (v);});
    QObject::connect (src, &QSlider::rangeChanged, d, &QSlider::setRange);
    // lasciando la copia si «lascia» anche il vero, che scrive il valore nel registro (come nella compatta, voce 445)
    QObject::connect (d, &QSlider::sliderReleased, src, &QSlider::sliderReleased);
    auto * t = new QTimer {d};
    QObject::connect (t, &QTimer::timeout, d, [d, s = QPointer<QSlider> {src}, tip] {
        if (!s || d->isSliderDown () || d->value () == s->value ()) return;
        QSignalBlocker k {d};
        d->setValue (s->value ());
        tip ();
      });
    t->start (500);
    return d;
  }

  // testo gia' tradotto in tutte le lingue
  QString rightClickTip () {return QCoreApplication::translate ("CabrilloLogWindow", "Right-click here for available actions.");}

  // clic sinistro su una scritta della barra di stato
  class LabelClick final : public QObject
  {
  public:
    LabelClick (QLabel * l, std::function<void ()> f) : QObject {l}, f_ {std::move (f)} {l->installEventFilter (this);}
  protected:
    bool eventFilter (QObject *, QEvent * e) override
    {
      if (e->type () != QEvent::MouseButtonRelease || static_cast<QMouseEvent *> (e)->button () != Qt::LeftButton) return false;
      f_ ();
      return true;
    }
  private:
    std::function<void ()> f_;
  };
}

// 9: ◀▶ accanto a Tx = Rx. Il clic e' quello del pulsante vero: stesse regole, compreso il rifiuto durante la TX
QPushButton * MainWindow::nbmV741TxGap (QWidget * parent, char const * name)
{
  if (!m_nbmTxGapBtn) return nullptr;
  auto * b = new QPushButton {m_nbmTxGapBtn->text (), parent};
  b->setObjectName (QString::fromLatin1 (name));
  b->setToolTip (m_nbmTxGapBtn->toolTip ());
  b->setAccessibleName (m_nbmTxGapBtn->accessibleName ());
  b->setFocusPolicy (Qt::NoFocus);
  b->setStyleSheet (QStringLiteral ("QPushButton {padding-left: 2px; padding-right: 2px;}"));
  connect (b, &QPushButton::clicked, m_nbmTxGapBtn, &QPushButton::click);
  follow (b, m_nbmTxGapBtn, true);
  return b;
}

// 13: tasto destro su un pulsante della Caccia = le sue opzioni (la voce del menu Automatismi)
void MainWindow::nbmV741HuntMenu (QWidget * w)
{
  if (!w || w->contextMenuPolicy () == Qt::CustomContextMenu) return;
  w->setContextMenuPolicy (Qt::CustomContextMenu);
  connect (w, &QWidget::customContextMenuRequested, this, [this] {
      if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActHuntOptions"))) a->trigger ();
    });
  if (w != m_nbmHuntBtn) w->setToolTip (w->toolTip () + QLatin1Char ('\n') + rightClickTip ());
}

// Riquadro Comandi della compatta e della 1024 (dalla fine di nbmG19BuildCommands): 6, 7, 9, 13 e, nella 1024, 2
void MainWindow::nbmV741Commands (QWidget * in, std::function<QWidget * (QWidget *)> const& take)
{
  auto * v = in ? qobject_cast<QVBoxLayout *> (in->layout ()) : nullptr;
  if (!v) return;
  if (auto * r2t = in->findChild<QPushButton *> (QStringLiteral ("nbmG19CmdR2T")))
    if (auto * h = qobject_cast<QBoxLayout *> (layoutOf (v, r2t)))
      if (auto * gap = nbmV741TxGap (in, "nbmG19CmdTxGap"))
        {
          // nella 1024 al 125% la riga era gia' quasi piena: spazi stretti e il pulsante Tx ← Rx largo quanto la scritta
          gap->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
          h->setSpacing (2);
          r2t->setMinimumWidth (r2t->fontMetrics ().horizontalAdvance (r2t->text ()) + 10);
          h->addWidget (gap);
        }
  nbmV741HuntMenu (in->findChild<QPushButton *> (QStringLiteral ("nbmG19CmdHunt")));
  // Sh sulla riga di «Tx CQ», subito sopra F Tol: nessuna riga in piu'. E' la casella vera, il modo la mostra e la nasconde
  if (auto * h = qobject_cast<QBoxLayout *> (layoutOf (v, ui->cbCQTx)))
    // centrata: senza allineamento la sua altezza massima (18 px) valeva per tutta la riga e schiacciava «Rientro CQ» (giro 37)
    if (take (ui->cbShMsgs)) h->addWidget (ui->cbShMsgs, 0, Qt::AlignVCenter);
  // F Tol e T/R prima del Watchdog: a 1024x768 in MSK144 erano l'ultima riga, sotto il bordo del riquadro (giro 37). Nei modi
  // senza F Tol e T/R (FT8, FT4) la riga e' vuota e non cambia niente
  {
    auto rowOf = [v] (QWidget * w) {
        for (int i = 0; i < v->count (); ++i) if (layoutOf (v->itemAt (i)->layout (), w)) return i;
        return -1;
      };
    int const tol = rowOf (ui->sbFtol), wd = rowOf (in->findChild<QSpinBox *> (QStringLiteral ("nbmG19CmdWatchdog")));
    if (wd >= 0 && tol > wd) v->insertLayout (wd, v->takeAt (tol)->layout ());
  }
  // Ricerca e Aggiungi sulla riga di Stop e Ignora: una riga in piu' toglieva una riga a Frequenza RX. Sono i pulsanti veri, cosi'
  // vale anche il loro tasto destro (QRZ.com, hamqth.com)
  auto * stop = in->findChild<QPushButton *> (QStringLiteral ("nbmG19CmdStop"));
  auto * ign = in->findChild<QPushButton *> (QStringLiteral ("nbmG19CmdIgnore"));
  if (auto * g = stop && ign ? qobject_cast<QGridLayout *> (layoutOf (v, stop)) : nullptr)
    {
      auto * h = new QHBoxLayout;
      h->setSpacing (4);
      for (QWidget * b : std::initializer_list<QWidget *> {stop, ign}) {g->removeWidget (b); h->addWidget (b, 1);}
      for (QWidget * b : std::initializer_list<QWidget *> {ui->lookupButton, ui->addButton})
        if (take (b))
          {
            b->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Fixed);
            b->setMinimumWidth (b->fontMetrics ().horizontalAdvance (static_cast<QPushButton *> (b)->text ()) + 10);
            h->addWidget (b, 1);
          }
      g->addLayout (h, 1, 0, 1, 2);
    }
  // Vol RX: nella compatta sta gia' sotto i pulsanti (voci 405 e 424), nella 1024 quella fila e' nascosta
  if (auto * rx = findChild<QSlider *> (QStringLiteral ("nbmRxGainSlider")))
    {
      auto * row = new QWidget {in};
      auto * h = new QHBoxLayout {row};
      h->setContentsMargins (0, 0, 0, 0);
      h->setSpacing (4);
      v->addWidget (row);
      auto * l = new QLabel {tr ("Vol RX"), row};
      l->setObjectName (QStringLiteral ("nbmMuted"));
      h->addWidget (l);
      auto * s = sliderCopy (rx, Qt::Horizontal, "nbmG19CmdVolRx", row);
      s->setMinimumWidth (60);
      h->addWidget (s, 1);
      auto * val = new QLabel {row};
      val->setObjectName (QStringLiteral ("nbmMuted"));
      auto show = [val] (int db) {val->setText (QString::number (db) + tr (" dB"));};
      show (rx->value ());
      connect (rx, &QSlider::valueChanged, val, show);
      nbm::guardVolumeWheel (s, val);
      h->addWidget (val);
      // il riquadro nasce prima che la 1024 sia accesa, e passando fra le due viste resta lo stesso
      auto only1024 = [this, row] {if (row->isHidden () == nbm1024On ()) row->setVisible (nbm1024On ());};
      row->setVisible (nbm1024On ());
      auto * t = new QTimer {row};
      connect (t, &QTimer::timeout, row, only1024);
      t->start (500);
    }
}

// Vista JTDX (alla fine di nbmApplyJtdxLayout): 1-6, 8-11 e 13. modes = la tendina Modo della compatta, gia' filtrata
void MainWindow::nbmV741Jtdx (std::function<QWidget * (QWidget *)> const& borrow, QComboBox * modes)
{
  auto * top = findChild<QWidget *> (QStringLiteral ("nbmJtdxTop"));
  auto * bottom = findChild<QWidget *> (QStringLiteral ("nbmJtdxBottom"));
  if (!top || !bottom) return;
  int const rowH = nbm::txrows::compactRowHeight (ui->tx1);
  // 1 e 5: Ignora accanto a Stop; «RX: periodi» sotto Sync e SWL (la copia si mostra da se' solo in MSK144 e FSK441)
  if (auto * w = bottom->findChild<QWidget *> (QStringLiteral ("nbmJtdxButtons")))
    if (auto * g = qobject_cast<QGridLayout *> (w->layout ()))
      {
        if (borrow (ui->ignoreButton))
          {
            ui->ignoreButton->setMinimumWidth (0);
            ui->ignoreButton->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Expanding);
            g->addWidget (ui->ignoreButton, 5, 1);
          }
        auto * per = nbmMakeRxPeriodCombo (w);
        per->setProperty ("nbmRxPeriodNarrow", true);   // scritte corte: la colonna dei pulsanti e' stretta
        per->setMinimumWidth (0);
        per->setMaximumHeight (rowH);
        g->addWidget (per, 7, 0, 1, 2);
        nbmSyncRxPeriodCombos ();
      }
  // 2 e 3: Vol RX e, sotto, l'AGC software in una colonna sola accanto a Vol TX
  if (auto * bl = qobject_cast<QBoxLayout *> (bottom->layout ()))
    {
      auto * col = new QWidget {bottom};
      col->setObjectName (QStringLiteral ("nbmJtdxRxVol"));
      auto * l = new QVBoxLayout {col};
      l->setContentsMargins (0, 0, 0, 0);
      l->setSpacing (2);
      auto add = [&] (QString const& text, QSlider * src, char const * name) {
          auto * lab = new QLabel {text, col};
          if (!src) return lab;
          l->addWidget (lab, 0, Qt::AlignHCenter);
          auto * s = sliderCopy (src, Qt::Vertical, name, col);
          s->setMinimumSize (0, 40);
          s->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Ignored);   // l'altezza la decidono Tx1-Tx6, non i cursori
          nbm::guardVolumeWheel (s, lab);
          l->addWidget (s, 1, Qt::AlignHCenter);
          return lab;
        };
      auto * rxLab = add (tr ("Vol RX"), findChild<QSlider *> (QStringLiteral ("nbmRxGainSlider")), "nbmJtdxVolRx");
      add (tr ("AGC"), m_nbmRxAtten, "nbmJtdxAgc");
      bl->addWidget (col, 0);
      // finestra stretta (1024 px): la colonna in piu' toglieva 7 caratteri ad Attivita' di banda. Li' scritta corta e spazi stretti
      auto fit = [this, bl, rxLab, full = tr ("Vol RX"), col] {
          bool const narrow = width () < 1200;
          QString const text = narrow ? QStringLiteral ("RX") : full;
          if (rxLab->text () != text) rxLab->setText (text);
          if (bl->spacing () != (narrow ? 2 : 6)) bl->setSpacing (narrow ? 2 : 6);
          auto * txCol = col->parentWidget ()->findChild<QWidget *> (QStringLiteral ("nbmJtdxTx"));
          if (auto * gen = txCol ? layoutOf (txCol->layout (), ui->genStdMsgsPushButton) : nullptr)
            if (gen->spacing () != (narrow ? 3 : 6)) gen->setSpacing (narrow ? 3 : 6);
        };
      fit ();
      auto * t = new QTimer {col};
      connect (t, &QTimer::timeout, col, fit);
      t->start (500);
    }
  // 4 e 6: F Tol, T/R e Sh a destra di azimut e km. Sono le caselle vere: nei modi che non le usano la riga e' quella di prima
  // e l'avviso «Attivi e non visibili qui» non le elenca piu'. Il contenitore vuoto dell'entrata prima si toglie qui
  if (auto * g = qobject_cast<QGridLayout *> (top->layout ()))
    {
      delete top->findChild<QWidget *> (QStringLiteral ("nbmJtdxMs"));
      auto * w = new QWidget {top};
      w->setObjectName (QStringLiteral ("nbmJtdxMs"));
      auto * h = new QHBoxLayout {w};
      h->setContentsMargins (0, 0, 0, 0);
      h->setSpacing (3);
      for (QWidget * c : std::initializer_list<QWidget *> {m_frequencyToleranceLabel, ui->sbFtol, m_trPeriodLabel, ui->sbTR, ui->cbShMsgs})
        if (borrow (c))
          {
            c->setMinimumWidth (0);
            c->setMaximumHeight (rowH);
            h->addWidget (c);
          }
      int row = 6, col = 0, rs = 1, cs = 1;
      if (int const at = g->indexOf (ui->labAz); at >= 0) g->getItemPosition (at, &row, &col, &rs, &cs);
      g->addWidget (w, row, 1, 1, 4, Qt::AlignRight | Qt::AlignVCenter);
      // la scheda nascosta riallinea le sue scritte (130 px): qui coprirebbero azimut e km. Uscendo tornano le misure di prima
      auto * t = new QTimer {w};
      connect (t, &QTimer::timeout, w, [this, w] {
          // voce 819: anche le caselle, che al cambio di modo riprendevano la misura della scheda (T/R 108 px) e coprivano le vicine
          for (QWidget * l : std::initializer_list<QWidget *> {m_frequencyToleranceLabel, m_trPeriodLabel, ui->sbFtol, ui->sbTR})
            if (l && l->minimumWidth () != 0 && w->isAncestorOf (l)) l->setMinimumWidth (0);
        });
      t->start (500);
      w->show ();
    }
  // 9: ◀▶ accanto a ▲ e ▼
  if (auto * up = top->findChild<QPushButton *> (QStringLiteral ("nbmJtdxR2T")))
    if (auto * h = up->parentWidget ()->layout ())
      if (auto * gap = nbmV741TxGap (up->parentWidget (), "nbmJtdxTxGap"))
        {
          gap->setMinimumWidth (0);
          gap->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Expanding);
          h->addWidget (gap);
        }
  // 10: tasto destro su AutoTX = a chi rispondere dopo il CQ, lo stesso sottomenu di Automatismi (segue la tendina vera)
  if (auto * at = top->findChild<QPushButton *> (QStringLiteral ("nbmJtdxAutoTx")))
    {
      at->setToolTip (at->toolTip () + QLatin1Char ('\n') + rightClickTip ());
      at->setContextMenuPolicy (Qt::CustomContextMenu);
      connect (at, &QWidget::customContextMenuRequested, this, [this, at] (QPoint const& p) {
          auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuCqResponse"));
          if (m && m->menuAction ()->isVisible ()) m->popup (at->mapToGlobal (p));
        });
    }
  // 13
  nbmV741HuntMenu (top->findChild<QWidget *> (QStringLiteral ("nbmJtdxWanted")));
  nbmV741HuntMenu (m_nbmHuntBtn);
  // 8 e 11: clic su «WD:6m» e sul nome del modo nella barra di stato
  if (!mode_label.property ("nbmV741").toBool ())
    {
      mode_label.setProperty ("nbmV741", true);
      new LabelClick {&mode_label, [this, combo = QPointer<QComboBox> {modes}] {if (nbmJtdxViewOn ()) nbmV741ModeMenu (combo);}};
      new LabelClick {&watchdog_label, [this] {if (nbmJtdxViewOn ()) nbmV741WatchdogMenu ();}};
      mode_label.setCursor (Qt::PointingHandCursor);
      mode_label.setToolTip (tr ("Choose the mode"));
      watchdog_label.setCursor (Qt::PointingHandCursor);
      watchdog_label.setToolTip (tr ("TX watchdog: stops transmitting after this many minutes without operator activity (0 = off)"));
    }
  update_watchdog_label ();
}

// gli stessi modi della tendina della compatta (senza quelli nascosti, col lucchetto), le stesse azioni
void MainWindow::nbmV741ModeMenu (QComboBox * modes)
{
  if (!modes) return;
  nbmFillCompactCombos (true);
  auto * m = new QMenu {this};
  m->setObjectName (QStringLiteral ("nbmJtdxModeMenu"));
  m->setAttribute (Qt::WA_DeleteOnClose);
  for (int i = 0; i < modes->count (); ++i)
    {
      auto * src = qobject_cast<QAction *> (modes->itemData (i).value<QObject *> ());
      if (!src) continue;
      auto * a = m->addAction (modes->itemIcon (i), modes->itemText (i));
      a->setCheckable (true);
      a->setChecked (i == modes->currentIndex ());
      a->setEnabled (src->isEnabled ());
      connect (a, &QAction::triggered, this, [src = QPointer<QAction> {src}] {
          if (src && src->isEnabled () && !src->isChecked ()) src->trigger ();
        });
    }
  m->popup (mode_label.mapToGlobal (QPoint {0, 0}));
}

void MainWindow::nbmV741WatchdogMenu ()
{
  auto * m = new QMenu {this};
  m->setObjectName (QStringLiteral ("nbmJtdxWatchdogMenu"));
  m->setAttribute (Qt::WA_DeleteOnClose);
  auto * w = new QWidget {m};
  auto * h = new QHBoxLayout {w};
  h->setContentsMargins (8, 4, 8, 4);
  h->addWidget (new QLabel {tr ("Watchdog TX"), w});
  auto * s = new QSpinBox {w};
  s->setObjectName (QStringLiteral ("nbmJtdxWatchdog"));
  s->setKeyboardTracking (false);   // scrivendo «15» non deve valere per un attimo «1», che fermerebbe la TX
  s->setRange (0, 99);
  s->setSuffix (tr (" min"));
  s->setSpecialValueText (tr ("off"));
  s->setValue (m_config.watchdog ());
  connect (s, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int min) {
      if (m_nbmWatchdogSpin) m_nbmWatchdogSpin->setValue (min);   // scrive le Impostazioni e il registro
      if (m_config.watchdog () != min) m_config.set_watchdog (min);
      update_watchdog_label ();
    });
  h->addWidget (s);
  auto * a = new QWidgetAction {m};
  a->setDefaultWidget (w);
  m->addAction (a);
  m->popup (watchdog_label.mapToGlobal (QPoint {0, 0}));
  s->setFocus ();
}

// Prova senza schermo (NBM_V741_CHECK=<file>, con NBM_TEST_GUI e NBM_TEST_NO_TX): i 12 comandi vista per vista, le copie nei due
// versi, scritte intere, nessuna TX accesa
void MainWindow::nbmV741Check (QString const& file)
{
  using nbm::dxped::Choice;
  struct State {QStringList out; int errors {0}; bool tx {false}; int gap {0}; Choice dx {Choice::Off};};
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok) {
      st->out << (ok ? QStringLiteral ("ok      ") : QStringLiteral ("ERRORE  ")) + what;
      if (!ok) ++st->errors;
    };
  connect (ui->autoButton, &QPushButton::toggled, this, [st] (bool on) {st->tx = st->tx || on;});
  connect (m_nbmTxGapBtn, &QPushButton::clicked, this, [st] {++st->gap;});
  // si vede ed e' largo almeno quanto la scritta
  auto seen = [this, check] (QString const& where, QWidget * w, bool want) {
      bool const vis = w && w->isVisibleTo (this);
      check (QStringLiteral ("%1: %2 %3").arg (where, w ? w->objectName () : QStringLiteral ("(non c'e')"), want ? "si vede" : "nascosto"), vis == want);
      if (!vis || !want) return;
      // nel riquadro Comandi quello che non ci sta scorre
      for (auto * p = w->parentWidget (); p; p = p->parentWidget ())
        if (auto * sc = qobject_cast<QScrollArea *> (p)) {sc->ensureWidgetVisible (w, 0, 0); sc->horizontalScrollBar ()->setValue (0);}
      auto const part = w->visibleRegion ().boundingRect ();
      int text = 0;
      if (auto * b = qobject_cast<QPushButton *> (w)) text = b->fontMetrics ().horizontalAdvance (QString {b->text ()}.remove (QLatin1Char ('&')));
      if (auto * c = qobject_cast<QComboBox *> (w)) text = c->fontMetrics ().horizontalAdvance (c->currentText ()) + 12;
      if (auto * x = qobject_cast<QCheckBox *> (w)) text = x->sizeHint ().width () - 4;
      if (qobject_cast<QAbstractSpinBox *> (w)) text = w->minimumSizeHint ().width () - 4;
      check (QStringLiteral ("%1: %2 intero (%3x%4, scritta %5, in vista %6x%7)").arg (where, w->objectName ()).arg (w->width ()).arg (w->height ())
             .arg (text).arg (part.width ()).arg (part.height ()), w->width () >= text && w->height () >= 12 && part.width () >= w->width () - 1);
    };
  auto two = [check] (QString const& where, QSlider * copy, QSlider * src) {
      if (!copy || !src) {check (where + QStringLiteral (": cursore"), false); return;}
      int const was = src->value ();
      copy->setValue (-7);
      bool const a = src->value () == -7;
      src->setValue (-11);
      bool const b = copy->value () == -11;
      src->setValue (was);
      check (QStringLiteral ("%1: %2 segue nei due versi").arg (where, copy->objectName ()), a && b && copy->value () == was);
    };
  auto child = [this] (char const * n) {return findChild<QWidget *> (QString::fromLatin1 (n));};
  // voce 801 (IU1TKT): in ogni vista una coppia H e SH, una sola, intera e dentro la finestra
  auto pairIn = [=] (QString const& where) {
      nbm::dxped::Pair * out {nullptr};
      int n = 0;
      for (auto const& p : m_nbmDxpedPairs)
        if (p && p->isVisibleTo (this)) {out = static_cast<nbm::dxped::Pair *> (p.data ()); ++n;}
      check (where + QStringLiteral (": H e SH in un posto solo (%1)").arg (n), n == 1);
      seen (where, out ? out->hound () : nullptr, true);
      seen (where, out ? out->superHound () : nullptr, true);
      return out;
    };
  // tutti i comandi dicono la stessa scelta: Impostazioni, menu, pulsante H, pulsante in alto e ogni coppia
  auto agree = [=] (QString const& where, Choice want) {
      bool ok = nbmDxpedCurrent () == want && ui->houndButton->isChecked () == nbm::dxped::isHound (want);
      if (m_nbmDxpedMenu)
        for (auto * a : m_nbmDxpedMenu->actions ())
          if (a->property ("nbmDxped").isValid ()) ok = ok && a->isChecked () == (a->property ("nbmDxped").toInt () == static_cast<int> (want));
      for (auto const& p : m_nbmDxpedPairs)
        if (auto * pair = static_cast<nbm::dxped::Pair *> (p.data ()))
          ok = ok && pair->hound ()->isChecked () == (want == Choice::Hound) && pair->superHound ()->isChecked () == (want == Choice::SuperHound);
      if (m_nbmDxpedHeaderBtn && !m_nbmDxpedShort)
        ok = ok && m_nbmDxpedHeaderBtn->text () == (want == Choice::Off ? QStringLiteral ("Fox/Hound") : nbm::dxped::name (want));
      if (m_nbmDxpedBarBtn) ok = ok && m_nbmDxpedBarBtn->isHidden () == (want == Choice::Off);
      check (where + QStringLiteral (": tutti d'accordo su «%1»").arg (want == Choice::Off ? QStringLiteral ("spento") : nbm::dxped::name (want)), ok);
    };
  // un clic accende, un altro spegne; la scelta lasciata nella vista di prima c'e' ancora
  auto hound = [=] (QString const& where, Choice leave) {
      return [=] {
          nbmDropAlerts (true);
          m_nbmDxpedNoAsk = true;
          agree (where + QStringLiteral (", appena entrati"), st->dx);
          auto * pair = pairIn (where);
          if (!pair) return;
          auto press = [&] (QPushButton * b, Choice want) {
              b->click ();
              QCoreApplication::processEvents ();   // la richiesta parte al giro dopo
              agree (where, want);
            };
          if (st->dx != Choice::Off) press (st->dx == Choice::Hound ? pair->hound () : pair->superHound (), Choice::Off);
          press (pair->hound (), Choice::Hound);
          press (pair->superHound (), Choice::SuperHound);
          press (pair->superHound (), Choice::Off);
          bool const was = m_modeLocked;
          m_modeLocked = true;
          updateModeControlLock ();
          bool const grey = !pair->hound ()->isEnabled () && !pair->superHound ()->isEnabled ();
          m_modeLocked = was;
          updateModeControlLock ();
          check (where + QStringLiteral (": H e SH grigi col modo bloccato"), grey && pair->hound ()->isEnabled () && pair->superHound ()->isEnabled ());
          if (leave != Choice::Off) press (leave == Choice::Hound ? pair->hound () : pair->superHound (), leave);
          st->dx = leave;
        };
    };
  auto rightClick = [] (QWidget * w) {
      if (!w) return;
      QContextMenuEvent e {QContextMenuEvent::Mouse, w->rect ().center (), w->mapToGlobal (w->rect ().center ())};
      QCoreApplication::sendEvent (w, &e);
    };
  auto leftClick = [] (QWidget * w) {
      QMouseEvent e {QEvent::MouseButtonRelease, QPointF {2, 2}, w->mapToGlobal (QPoint {2, 2}), Qt::LeftButton, Qt::NoButton, Qt::NoModifier};
      QCoreApplication::sendEvent (w, &e);
    };
  auto hunt = [=] (QString const& where, QWidget * w) {
      if (m_nbmHuntDlg) m_nbmHuntDlg->hide ();
      rightClick (w);
      check (where + QStringLiteral (": tasto destro sulla Caccia apre le opzioni"), m_nbmHuntDlg && m_nbmHuntDlg->isVisible ());
      if (m_nbmHuntDlg) m_nbmHuntDlg->hide ();
    };
  auto gap = [=] (QString const& where, char const * name) {
      auto * b = findChild<QPushButton *> (QString::fromLatin1 (name));
      if (!b) return;
      int const n = st->gap;
      b->click ();
      check (where + QStringLiteral (": ◀▶ passa dal pulsante vero"), st->gap == n + 1);
    };
  auto view = [this] (char const * n) {
      return [this, n] {
          nbmDropAlerts (true);
          if (auto * a = findChild<QAction *> (QString::fromLatin1 (n)); a && !a->isChecked ()) a->trigger ();
          QTimer::singleShot (1500, this, [this] {resize (1024, 768);});
        };
    };
  auto mode = [this] (QAction * a) {return [a] {QTimer::singleShot (0, a, [a] {if (!a->isChecked ()) a->trigger ();});};};
  // voce 922: il menu si vede sempre, dalla barra blu o dal pulsante ☰ della fascia, e niente casella per toglierlo
  auto menuHere = [=] (QString const& w) {
      auto * ham = findChild<QToolButton *> (QStringLiteral ("nbmHamburger"));
      check (w + QStringLiteral (": ☰ in vista"), (menuBar ()->isVisible () && menuBar ()->height () > 8) || (ham && ham->isVisible () && !ham->visibleRegion ().isEmpty ()));
      check (w + QStringLiteral (": niente casella «Menu»"), !findChild<QWidget *> (QStringLiteral ("cbMenus")));
    };
  auto jtdx = [=] (bool ms) {
      return [=] {
          nbmDropAlerts (true);
          QString const w = ms ? QStringLiteral ("JTDX MSK144") : QStringLiteral ("JTDX FT8");
          pairIn (w);
          // voce 793: la tendina Modo accanto alla banda dice il modo vero ed e' grigia quando lo e' il menu Modo
          auto * mc = findChild<QComboBox *> (QStringLiteral ("nbmJtdxMode"));
          seen (w, mc, true);
          seen (w, ui->bandComboBox, true);
          menuHere (w);
          seen (w, child ("nbmJtdxSpot"), true);
          check (w + QStringLiteral (": tendina Modo «%1»").arg (mc ? mc->currentText () : QString {}), mc && mc->currentText () == (ms ? "MSK144" : "FT8"));
          if (mc)
            {
              bool const was = ui->menuMode->isEnabled ();
              ui->menuMode->setEnabled (false);
              bool const off = !mc->isEnabled ();
              ui->menuMode->setEnabled (true);
              check (w + QStringLiteral (": tendina Modo grigia col menu Modo"), off && mc->isEnabled ());
              ui->menuMode->setEnabled (was);
            }
          seen (w, ui->ignoreButton, true);
          seen (w, child ("nbmJtdxVolRx"), true);
          seen (w, child ("nbmJtdxAgc"), true);
          for (QWidget * x : std::initializer_list<QWidget *> {ui->sbFtol, ui->sbTR, ui->cbShMsgs}) seen (w, x, ms);
          auto * grid = child ("nbmJtdxButtons");
          seen (w, grid ? grid->findChild<QComboBox *> (QStringLiteral ("nbmRxPeriod")) : nullptr, ms);
          seen (w, child ("nbmJtdxTxGap"), !ms);
          if (ms)
            {
              nbmRefreshHiddenNote ();
              auto * note = child ("nbmHiddenNote");
              check (w + QStringLiteral (": niente avviso per F Tol e T/R"), !note || note->isHidden ());
              auto * box = child ("nbmJtdxMs");
              int const az = ui->labAz->fontMetrics ().horizontalAdvance (QStringLiteral ("Az: 325   B: 300   El: 10   12345 km"));
              // in arabo, ebraico e urdu la vista e' specchiata: azimut a destra, F Tol a sinistra
              int const free = !box ? -1 : isRightToLeft () ? ui->labAz->geometry ().right () - az - box->geometry ().right ()
                                                            : box->x () - ui->labAz->x () - az;
              check (w + QStringLiteral (": posto fra azimut e F Tol, %1 px").arg (free), free >= 0);
              return;
            }
          two (w, findChild<QSlider *> (QStringLiteral ("nbmJtdxVolRx")), findChild<QSlider *> (QStringLiteral ("nbmRxGainSlider")));
          two (w, findChild<QSlider *> (QStringLiteral ("nbmJtdxAgc")), m_nbmRxAtten);
          gap (w, "nbmJtdxTxGap");
          hunt (w, child ("nbmJtdxWanted"));
          // 10
          auto * cq = findChild<QMenu *> (QStringLiteral ("nbmMenuCqResponse"));
          rightClick (child ("nbmJtdxAutoTx"));
          check (w + QStringLiteral (": tasto destro su AutoTX apre «CQ:»"), cq && cq->isVisible () && cq->actions ().size () == ui->respondComboBox->count ());
          if (cq) cq->close ();
          // 8
          int const was = m_config.watchdog ();
          leftClick (&watchdog_label);
          auto * wd = findChild<QSpinBox *> (QStringLiteral ("nbmJtdxWatchdog"));
          check (w + QStringLiteral (": clic su WD apre i minuti"), wd && wd->value () == was);
          if (wd)
            {
              wd->setValue (9);
              check (w + QStringLiteral (": watchdog 9 in Impostazioni, scheda e barra"), m_config.watchdog () == 9
                     && (!m_nbmWatchdogSpin || m_nbmWatchdogSpin->value () == 9) && watchdog_label.text ().contains (QLatin1Char ('9')));
              wd->setValue (0);
              check (w + QStringLiteral (": watchdog spento, la scritta resta"), m_config.watchdog () == 0 && watchdog_label.isVisibleTo (this) && !watchdog_label.text ().isEmpty ());
              wd->setValue (was);
              wd->window ()->close ();
            }
          // 11
          leftClick (&mode_label);
          auto * mm = findChild<QMenu *> (QStringLiteral ("nbmJtdxModeMenu"));
          check (w + QStringLiteral (": clic sul modo apre la tendina"), mm && mm->isVisible () && mm->actions ().size () > 2);
          if (mm)
            for (auto * a : mm->actions ())
              if (a->text () == QLatin1String ("MSK144")) QTimer::singleShot (0, a, [a, mm] {a->trigger (); mm->close ();});
        };
    };
  auto side = [=] (bool ms, bool small) {
      return [=] {
          nbmDropAlerts (true);
          QString const w = (small ? QStringLiteral ("1024 ") : QStringLiteral ("Compatta ")) + (ms ? "MSK144" : "FT8");
          pairIn (w);
          seen (w, ui->lookupButton, true);
          seen (w, ui->addButton, true);
          auto * box = child ("nbmG19CommandsInner");
          check (w + QStringLiteral (": Ricerca e Aggiungi veri nel riquadro"), box && box->isAncestorOf (ui->lookupButton) && box->isAncestorOf (ui->addButton));
          seen (w, child ("nbmG19CmdTxGap"), !ms);
          seen (w, ui->cbShMsgs, ms);
          auto * vol = findChild<QSlider *> (QStringLiteral ("nbmG19CmdVolRx"));
          check (w + QStringLiteral (": Vol RX nel riquadro solo nella 1024"), vol && vol->isVisibleTo (this) == small);
          if (auto * sc = findChild<QScrollArea *> (QStringLiteral ("nbmG19Commands")); sc && sc->widget ())
            {
              QStringList wide;
              std::function<void (QLayout *, QString)> walk = [&] (QLayout * l, QString path) {
                  for (int i = 0; i < l->count (); ++i)
                    {
                      auto * it = l->itemAt (i);
                      if (it->minimumSize ().width () <= 60) continue;
                      wide << QStringLiteral ("%1/%2%3=%4").arg (path).arg (i).arg (it->widget () ? it->widget ()->objectName () : QString {}).arg (it->minimumSize ().width ());
                      if (it->layout ()) walk (it->layout (), path + QStringLiteral ("/%1").arg (i));
                    }
                };
              if (sc->widget ()->width () > sc->viewport ()->width ()) {walk (sc->widget ()->layout (), {}); st->out << wide.join (QLatin1Char (' '));}
            check (w + QStringLiteral (": riquadro non piu' largo del posto (%1 di %2)").arg (sc->widget ()->width ()).arg (sc->viewport ()->width ()),
                   sc->widget ()->width () <= sc->viewport ()->width ());
            }
          if (small) two (w, vol, findChild<QSlider *> (QStringLiteral ("nbmRxGainSlider")));
          if (ms) return;
          gap (w, "nbmG19CmdTxGap");
          hunt (w, child ("nbmG19CmdHunt"));
        };
    };
  auto open = [this] {if (nbm1024CanOpenCommands () && !nbm1024CommandsOpen ()) nbm1024SetCommands (true);};
  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  *steps << mode (ui->actionFT8) << view ("nbmActViewJtdx") << jtdx (false) << [] {} << jtdx (true)
         << view ("nbmActViewCompact") << side (true, false) << mode (ui->actionFT8) << side (false, false)
         << view ("nbmActView1024") << open << side (false, true) << mode (ui->actionMSK144) << side (true, true)
         << mode (ui->actionFT8) << view ("nbmActViewMshv") << [=] {hunt (QStringLiteral ("MSHV"), m_nbmHuntBtn);}
         << view ("nbmActViewNormal") << [=] {
        hunt (QStringLiteral ("Normale"), m_nbmHuntBtn);
        // tutto tornato al suo posto: i comandi veri non restano nei contenitori delle altre viste
        auto * jt = child ("nbmJtdxTop");
        auto * bo = child ("nbmJtdxBottom");
        bool home = true;
        for (QWidget * x : std::initializer_list<QWidget *> {ui->ignoreButton, ui->sbFtol, ui->sbTR, ui->cbShMsgs, ui->lookupButton,
                                                             ui->bandComboBox})
          home = home && !(jt && jt->isAncestorOf (x)) && !(bo && bo->isAncestorOf (x)) && layoutOf (x->parentWidget ()->layout (), x);
        check (QStringLiteral ("Normale: comandi veri tornati al loro posto"), home);
        check (QStringLiteral ("Normale: niente tendina Modo della vista JTDX"), !child ("nbmJtdxMode") && !child ("nbmJtdxBandMode"));
      } << view ("nbmActViewJtdx") << jtdx (false)   // seconda entrata: niente doppioni ne' puntatori morti
         << [=] {
        // voce 793: dalla tendina si torna in FT8 (jtdx (false) ha lasciato MSK144)
        auto * mc = findChild<QComboBox *> (QStringLiteral ("nbmJtdxMode"));
        int const at = mc ? mc->findText (QStringLiteral ("FT8")) : -1;
        check (QStringLiteral ("JTDX: tendina Modo, uno solo e con FT8"), at >= 0 && findChildren<QComboBox *> (QStringLiteral ("nbmJtdxMode")).size () == 1);
        if (at < 0) return;
        mc->setCurrentIndex (at);
        emit mc->activated (at);
      } << [=] {
        auto * mc = findChild<QComboBox *> (QStringLiteral ("nbmJtdxMode"));
        check (QStringLiteral ("JTDX: la tendina cambia il modo come il menu"), m_mode == QLatin1String ("FT8") && ui->actionFT8->isChecked ()
               && mc && mc->currentText () == QLatin1String ("FT8"));
      }
         // voce 801 (IU1TKT): H e SH in ogni vista, con la scelta che passa da una all'altra
         << hound (QStringLiteral ("H/SH JTDX"), Choice::Hound)
         << [=] {
        if (auto * pair = pairIn (QStringLiteral ("H/SH JTDX")))
          {
            rightClick (pair->hound ());
            QCoreApplication::processEvents ();
            agree (QStringLiteral ("H/SH JTDX, tasto destro su H"), Choice::SuperHound);
            st->dx = Choice::SuperHound;
          }
      } << view ("nbmActViewCompact") << hound (QStringLiteral ("H/SH compatta"), Choice::Hound)
         << [=] {menuHere (QStringLiteral ("Compatta"));}
         << view ("nbmActView1024") << hound (QStringLiteral ("H/SH 1024"), Choice::SuperHound)
         << [=] {menuHere (QStringLiteral ("1024"));}
         << view ("nbmActViewMshv") << hound (QStringLiteral ("H/SH MSHV"), Choice::Hound)
         << [=] {menuHere (QStringLiteral ("MSHV"));}
         << view ("nbmActViewNormal") << hound (QStringLiteral ("H/SH normale"), Choice::SuperHound)
         << [=] {
        seen (QStringLiteral ("H/SH normale"), m_nbmDxpedHeaderBtn, true);
        menuHere (QStringLiteral ("Normale"));
      } << [=] {
        ui->actionSWL_Mode->trigger ();
      } << hound (QStringLiteral ("H/SH normale SWL"), Choice::Off)
         << [=] {ui->actionSWL_Mode->trigger ();}
         << mode (ui->actionMSK144) << [=] {
        // fuori dall'FT8 restano in vista, spenti; un clic porta in FT8 come il menu
        QString const w = QStringLiteral ("H/SH normale MSK144");
        agree (w, Choice::Off);
        auto * pair = pairIn (w);
        if (!pair) return;
        pair->hound ()->click ();
        QCoreApplication::processEvents ();
        agree (w + QStringLiteral (", clic su H"), Choice::Hound);
        check (w + QStringLiteral (": il clic porta in FT8"), m_mode == QLatin1String ("FT8"));
      } << mode (ui->actionMSK144) << [=] {agree (QStringLiteral ("H/SH da FT8 a MSK144"), Choice::Off);};
  auto run = std::make_shared<std::function<void (int)>> ();
  *run = [=] (int i) {
      if (i >= steps->size ())
        {
          check (QStringLiteral ("Abilita TX mai acceso"), !st->tx && !m_auto);
          nbm::writeCheckReport (file, st->out, st->errors);
          QCoreApplication::exit (st->errors ? 1 : 0);
          return;
        }
      QString counter;   // voce 818: a vista assestata il contatore sta in un posto solo e non copre niente
      bool const clear = nbmQsoCountCheck (&counter);
      check (QStringLiteral ("Contatore QSO, passo %1 (%2x%3): %4").arg (i).arg (width ()).arg (height ()).arg (counter), clear);
      steps->at (i) ();
      QTimer::singleShot (3000, this, [run, i] {(*run) (i + 1);});
    };
  (*run) (0);
}
