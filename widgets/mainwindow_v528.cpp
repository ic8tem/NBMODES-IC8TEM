// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 528, IC8TEM per il tester IK5AEQ: «voglio un bozzetto grafico preciso per 1024x768 con almeno
// 30 righe di decodifica e l'essenziale per ft8»; scelta «Variante A», bozzetto docs/bozzetti/V528-1024-proposta.html?v=A,
// scheda docs/PROPOSTA-528-1024.md). Vista › Disposizione finestra › «Vista 1024 (essenziale FT8)».
//
// E' la vista compatta (G19: Attivita' di banda a tutta altezza a sinistra, a destra Frequenza RX e i comandi) con meno
// cose dentro. Resta in vista solo l'essenziale per l'FT8:
//  - fascia in alto: ☰, banda, modo, frequenza, orologio, TX 00/30, livello audio, Vol TX (nuovo qui), stato della radio;
//  - sotto la fascia la barra dei secondi della voce 527 (nbmPeriodBarTop, «09:13:07 UTC · 1° pari · 8 s»), messa e
//    aggiornata dalla compatta (nbm::periodbar): la vista non ne aggiunge un'altra;
//  - colonna destra: Frequenza RX alta quanto resta, Nominativo DX e Locatore su una riga, Tx1-Tx6 in colonna, Abilita TX,
//    Ferma TX, Monitor / Auto, Log QSO e «Altro…» (Accorda, Decodifica, Cancella, Blocca Freq Tx, Genera messaggi).
// Va nei menu o nelle finestre a parte: spettro, Multi Answer, riquadro Comandi (opzioni d'ascolto, Tx/Rx Hz, Rapporto),
// Vol RX, W&P e Locatori/DXCC (menu ☰), fascia in basso.
//
// Tutto sta in questo file, perche' altre voci (527, 529, 530) toccano widgets/mainwindow_nbmlayout.cpp: li' ci sono solo
// gli agganci (cerca «voce 528»). I widget della compatta si trovano per nome (findChild), senza toccare NbmMockup.
// La vista non cambia la compatta: ogni cosa spostata o nascosta torna com'era uscendo (nbm1024Release), sia verso la
// compatta sia verso le altre viste. Si ricorda nell'.ini: NBM/Layout/Compact = true e NBM/Layout/View1024 = true.
//
// PC vecchi (Windows 7, 4 GB): niente costruito finche' la vista non si sceglie; nessun timer in piu'
// (la barra dei secondi e' quella della 527, che si ridisegna solo quando cambia il secondo).

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <algorithm>

#include <QAbstractTextDocumentLayout>
#include <QAction>
#include <QActionGroup>
#include <QBoxLayout>
#include <QEvent>
#include <QResizeEvent>
#include <QFontMetrics>
#include <QFontMetricsF>
#include <QGridLayout>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QSplitter>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextLayout>
#include <QTimer>
#include <QToolButton>

#include "Logger.hpp"
#include "NbmView1024.hpp"
#include "NbmWaitPounce.hpp"
#include "NbmWheelGuard.hpp"

namespace
{
  QLayout * findIn (QLayout * l, QWidget * w)
  {
    if (!l || !w) return nullptr;
    if (l->indexOf (w) >= 0) return l;
    for (int i = 0; i < l->count (); ++i)
      if (auto * r = findIn (l->itemAt (i)->layout (), w)) return r;
    return nullptr;
  }

  QLayout * layoutOf (QWidget * w)
  {
    return w && w->parentWidget () ? findIn (w->parentWidget ()->layout (), w) : nullptr;
  }

  // posti dei widget in una griglia della compatta, presi entrando e rimessi uscendo: cosi' la compatta ritrova la sua
  // forma qualunque fosse (pulsanti su 4 o su 3 colonne, DX su tre righe, Tx1-Tx6 in 2x3)
  struct GridSnap
  {
    struct Item {QPointer<QWidget> w; int r, c, rs, cs; Qt::Alignment a;};
    QPointer<QGridLayout> g;
    QList<Item> items;
    QList<int> colStretch, rowStretch, colMin;
    bool valid {false};

    void take (QGridLayout * grid)
    {
      g = grid;
      items.clear ();
      colStretch.clear ();
      rowStretch.clear ();
      colMin.clear ();
      valid = grid != nullptr;
      if (!grid) return;
      for (int i = 0; i < grid->count (); ++i)
        if (auto * w = grid->itemAt (i)->widget ())
          {
            Item it;
            it.w = w;
            grid->getItemPosition (i, &it.r, &it.c, &it.rs, &it.cs);
            it.a = grid->itemAt (i)->alignment ();
            items << it;
          }
      for (int c = 0; c < std::max (grid->columnCount (), 8); ++c) {colStretch << grid->columnStretch (c); colMin << grid->columnMinimumWidth (c);}
      for (int r = 0; r < std::max (grid->rowCount (), 8); ++r) rowStretch << grid->rowStretch (r);
    }
    void put () const
    {
      if (!valid || !g) return;
      for (auto const& it : items) if (it.w) g->removeWidget (it.w);
      for (int c = 0; c < colStretch.size (); ++c) {g->setColumnStretch (c, colStretch[c]); g->setColumnMinimumWidth (c, colMin[c]);}
      for (int r = 0; r < rowStretch.size (); ++r) g->setRowStretch (r, rowStretch[r]);
      for (auto const& it : items) if (it.w) g->addWidget (it.w, it.r, it.c, it.rs, it.cs, it.a);
    }
  };

  // passo di riga vero di un pannello delle decodifiche: distanza fra l'inizio di due paragrafi di una riga fra gli
  // ultimi (margini dei paragrafi compresi). IC8TEM-Claude (20/12, voce 528, foto): prima l'altezza di un paragrafo
  // (~15 px) e, a pannello vuoto, il carattere del cursore: il registro diceva 43 e 30 righe, la foto ne mostrava 40 e
  // 24. Pannello vuoto: 0 (si usa il passo dell'altro pannello)
  double rowPitch (QTextEdit * t)
  {
    if (!t) return 0;
    if (auto * dl = t->document ()->documentLayout ())
      {
        int n = 0;
        for (auto b = t->document ()->lastBlock (); b.isValid () && b.previous ().isValid () && n < 8; b = b.previous (), ++n)
          {
            auto const p = b.previous ();
            if (b.layout () && p.layout () && b.layout ()->lineCount () == 1 && p.layout ()->lineCount () == 1)
              {
                double const h = dl->blockBoundingRect (b).top () - dl->blockBoundingRect (p).top ();
                if (h > 6 && h < 60) return h;
              }
          }
      }
    return 0;
  }

  int wholeRows (QTextEdit * t, double line)
  {
    if (!t || !t->isVisible ()) return 0;
    double const h = t->viewport ()->height () - 2 * t->document ()->documentMargin ();
    return line > 0 ? std::max (0, int (h / line + 1e-6)) : 0;
  }
}

// stato della vista (nasce alla prima scelta; figlio della finestra: si cancella con lei)
struct MainWindow::Nbm1024 final : QObject
{
  explicit Nbm1024 (MainWindow * w) : QObject {w}, mw {w} {}

  MainWindow * mw;
  bool on {false};                          // la vista e' applicata adesso
  bool txColumn {true};                     // Tx1-Tx6 in colonna (falso: griglia 2x3 della compatta)
  QPointer<QAction> act;                    // Vista › Disposizione finestra › Vista 1024
  QPointer<QWidget> vol;                    // Vol TX nella fascia
  QPointer<QSlider> volSlider;
  QPointer<QLabel> volValue;
  QPointer<QToolButton> more;               // «Altro…»
  QPointer<QAction> tuneAct, decodeAct, holdAct;
  QPointer<QWidget> rightCol;               // colonna destra (per il ricalcolo quando cambia altezza)
  QList<QPointer<QWidget>> hid;             // nascosti dalla vista: tornano visibili uscendo
  QSize stackMin, stackMax;                 // misure del riquadro Tx1-Tx6 della compatta
  int tabsMax {QWIDGETSIZE_MAX};            // massimo della scheda dei messaggi nella compatta (tre righe)
  QPointer<QWidget> dxW, bw;                // riga DX e griglia dei pulsanti della colonna G19
  // misure cambiate dalla vista (righe Tx e pulsanti piu' bassi, campi DX piu' larghi): tornano com'erano uscendo
  struct Sized {QPointer<QWidget> w; QSize min, max;};
  QList<Sized> sized;
  QString dxText;                           // scritta del pulsante «Nominativo DX» (nella vista: «DX»)
  bool rebuild {false};                     // uscita scelta dall'operatore: la colonna della compatta si rifa' (nbm1024Release)
  bool stackSaved {false};
  GridSnap dxSnap, btnSnap, txSnap;         // forme della compatta (si rimettono uscendo)
  QTimer settle;                            // conteggio delle righe a disposizione assestata (registro verboso)
  QString lastRows;
  bool settleHooked {false};
  // pezzi della compatta che la vista nasconde, trovati una volta per nome (nbm1024Enforce gira spesso: niente findChild li')
  QPointer<QWidget> side, maBox, commands, vital, foot, grid, tune, wp;

  bool eventFilter (QObject * o, QEvent * e) override
  {
    // solo quando cambia l'altezza: trascinando il divisore cambia la larghezza e i conti non cambiano (revisione)
    if (on && o == rightCol && e->type () == QEvent::Resize)
      if (static_cast<QResizeEvent *> (e)->oldSize ().height () != static_cast<QResizeEvent *> (e)->size ().height ())
        QTimer::singleShot (0, mw, [m = mw] {m->nbm1024Arrange (false);});
    return QObject::eventFilter (o, e);
  }
};

bool MainWindow::nbm1024On () const
{
  return m_nbm1024 && m_nbm1024->on;
}

// voce di menu, accanto alle altre viste (chiamata da nbmlayout a menu delle viste costruito)
void MainWindow::nbm1024Setup ()
{
  auto * arr = findChild<QMenu *> (QStringLiteral ("nbmMenuArrangement"));
  auto * compact = findChild<QAction *> (QStringLiteral ("nbmActViewCompact"));
  if (!arr || !compact || findChild<QAction *> (QStringLiteral ("nbmActView1024"))) return;
  if (!m_nbm1024) m_nbm1024 = new Nbm1024 {this};
  auto * a = new QAction {tr ("1024 view (essential FT8)"), arr};
  a->setObjectName (QStringLiteral ("nbmActView1024"));
  a->setToolTip (tr ("For 1024x768 screens: Band Activity at full height with at least 39 lines, on the right RX frequency, "
                     "DX call and locator, Tx1-Tx6 and the essential buttons. Spectrum, Multi Answer and the other commands "
                     "are in the ☰ menu or in their own windows"));
  a->setCheckable (true);
  // subito sotto «Vista compatta», nello stesso gruppo esclusivo
  QList<QAction *> const acts = arr->actions ();
  int const at = acts.indexOf (compact);
  arr->insertAction (at >= 0 && at + 1 < acts.size () ? acts.at (at + 1) : nullptr, a);
  if (auto * grp = compact->actionGroup ())
    {
      grp->addAction (a);
      // il gruppo riceve il clic prima delle voci (collegato prima): uscendo dalla 1024 verso un'altra vista, i widget
      // tornano al loro posto della compatta prima che l'altra vista li prenda
      connect (grp, &QActionGroup::triggered, this, [this, a] (QAction * chosen) {
          if (chosen == a || !m_nbm1024) return;
          if (m_settings->value ("NBM/Layout/View1024", false).toBool ())
            {
              m_settings->setValue ("NBM/Layout/View1024", false);
              LOG_INFO ("Vista 1024 spenta dall'operatore (scelta " << chosen->objectName ().toStdString () << ")");
            }
          if (m_nbm1024->on)
            {
              m_nbm1024->rebuild = true;   // scelta dell'operatore: la colonna della compatta si rifa' da capo
              nbm1024Release ();
            }
          // restando nella compatta: la colonna si rifa' com'era
          if (chosen == findChild<QAction *> (QStringLiteral ("nbmActViewCompact")) && m_nbm1024)
            QTimer::singleShot (0, this, [this] {nbmRefreshCompactMa (); nbmFitMainArrangementSoon ();});
        });
    }
  m_nbm1024->act = a;
  connect (a, &QAction::triggered, this, [this] {
      bool const was = m_settings->value ("NBM/Layout/View1024", false).toBool ();
      m_settings->setValue ("NBM/Layout/View1024", true);
      if (!was) LOG_INFO ("Vista 1024 accesa dall'operatore");
      auto * compactToggle = findChild<QAction *> (QStringLiteral ("nbmActCompact"));
      bool const inCompact = compactToggle ? compactToggle->isChecked () : false;
      // la compatta, alla prima volta, apre lo Spettro sotto la finestra (voce 60): su 1024x768 finirebbe sulla barra
      // delle applicazioni. Nella vista 1024 lo Spettro resta dove l'ha messo l'operatore (☰ › Vista › Spettro)
      if (!inCompact && !m_settings->value ("NBM/Layout/CompactSpectrumPlaced", false).toBool ())
        m_settings->setValue ("NBM/Layout/CompactSpectrumPlaced", true);
      if (!inCompact && compactToggle) compactToggle->setChecked (true);   // la compatta, poi nbm1024AfterCompact
      else nbm1024AfterCompact ();
      nbmSyncViewActions ();
    });
}

// spunta della voce (da nbmSyncViewActions): nella 1024 la voce «Vista compatta» non e' spuntata
void MainWindow::nbm1024SyncAction ()
{
  if (!m_nbm1024 || !m_nbm1024->act) return;
  bool const want = m_nbm1024->on;
  if (m_nbm1024->act->isChecked () != want)
    {
      QSignalBlocker b {m_nbm1024->act.data ()};
      m_nbm1024->act->setChecked (want);   // gruppo esclusivo: toglie la spunta alla compatta
    }
}

// fine di nbmApplyCompact: se la compatta e' accesa e la 1024 e' scelta, la vista si applica (anche all'avvio)
void MainWindow::nbm1024AfterCompact ()
{
  if (!m_settings->value ("NBM/Layout/View1024", false).toBool ()) return;
  auto * side = findChild<QWidget *> (QStringLiteral ("nbmG19Side"));
  auto * compactToggle = findChild<QAction *> (QStringLiteral ("nbmActCompact"));
  if (!compactToggle || !compactToggle->isChecked () || !side || !layoutOf (side)) return;   // WSPR: niente colonna G19
  if (!m_nbm1024) m_nbm1024 = new Nbm1024 {this};
  nbm1024Enter ();
  nbm1024SyncAction ();
}

// inizio di nbmApplyCompact (false) e di nbmApplyCompactSide (false): i widget tornano al posto della compatta prima che
// la compatta li riporti a casa (se no restavano nascosti: la compatta rimette lo stato di visibilita' di quel momento)
void MainWindow::nbm1024BeforeCompactOff (bool forget)
{
  if (forget && m_settings->value ("NBM/Layout/View1024", false).toBool ())
    {
      m_settings->setValue ("NBM/Layout/View1024", false);
      LOG_INFO ("Vista 1024 spenta con la vista compatta");
    }
  if (m_nbm1024 && m_nbm1024->on) nbm1024Release ();
}

void MainWindow::nbm1024Enter ()
{
  auto& s = *m_nbm1024;
  auto * bar = findChild<QWidget *> (QStringLiteral ("nbmCompactBar"));
  auto * side = findChild<QWidget *> (QStringLiteral ("nbmG19Side"));
  auto * dxW = findChild<QWidget *> (QStringLiteral ("nbmG19Dx"));
  auto * bw = findChild<QWidget *> (QStringLiteral ("nbmG19Buttons"));
  if (!bar || !side || !dxW || !bw) return;
  bool const first = !s.on;
  s.on = true;
  s.side = side;
  s.dxW = dxW;
  s.bw = bw;
  auto byName = [this] (char const * n) {return findChild<QWidget *> (QString::fromLatin1 (n));};
  s.maBox = byName ("nbmG19MaBox");
  s.commands = byName ("nbmG19Commands");
  s.vital = byName ("nbmG19Vital");
  s.foot = byName ("nbmCompactFoot");
  s.grid = byName ("nbmCompactGrid");
  s.tune = byName ("nbmTuneBox");
  s.wp = byName ("nbmCompactWp");

  if (first)
    {
      s.dxSnap.take (qobject_cast<QGridLayout *> (dxW->layout ()));
      s.btnSnap.take (qobject_cast<QGridLayout *> (bw->layout ()));
      s.txSnap.take (ui->gridLayout_6);
    }
  // margini e spaziature a zero come nella MSHV (la compatta li rimette ogni volta che si riapplica)
  nbmMshvTighten (ui->centralWidget, true);

  // fascia: Vol TX accanto al livello, W&P e Locatori/DXCC nel menu ☰
  if (auto * bl = qobject_cast<QBoxLayout *> (bar->layout ()))
    {
      if (!s.vol)
        {
          auto * v = new QWidget {bar};
          v->setObjectName (QStringLiteral ("nbm1024Vol"));
          auto * h = new QHBoxLayout {v};
          h->setContentsMargins (0, 0, 0, 0);
          h->setSpacing (4);
          auto * lab = new QLabel {tr ("Vol TX"), v};
          lab->setObjectName (QStringLiteral ("nbmMuted"));
          auto * src = ui->outAttenuation;
          auto * d = new QSlider {Qt::Horizontal, v};
          d->setObjectName (QStringLiteral ("nbm1024VolSlider"));
          d->setRange (src->minimum (), src->maximum ());
          d->setInvertedAppearance (src->invertedAppearance ());
          d->setInvertedControls (src->invertedControls ());
          d->setSingleStep (src->singleStep ());
          d->setPageStep (src->pageStep ());
          d->setValue (src->value ());
          d->setFixedWidth (90);
          d->setToolTip (src->toolTip ());
          auto * val = new QLabel {v};
          val->setObjectName (QStringLiteral ("nbmMuted"));
          val->setMinimumWidth (val->fontMetrics ().horizontalAdvance (QStringLiteral ("-00,0 dB")));
          auto show = [val, d] {val->setText (QLocale {}.toString (d->value () / 10., 'f', 1) + QStringLiteral (" dB"));};
          show ();
          // copia legata al cursore vero, come i cursori della compatta (voci 405 e 424): stesso valore, stessa memoria per banda
          connect (d, &QSlider::valueChanged, src, [src] (int x) {if (src->value () != x) src->setValue (x);});
          connect (src, &QSlider::valueChanged, d, [d] (int x) {if (d->value () != x) d->setValue (x);});
          connect (src, &QSlider::rangeChanged, d, &QSlider::setRange);
          connect (d, &QSlider::sliderReleased, src, &QSlider::sliderReleased);   // voce 445 (1.10): traccia nel registro
          connect (d, &QSlider::valueChanged, val, show);
          nbm::guardVolumeWheel (d, val);   // voce 446: rotella solo dopo un clic
          h->addWidget (lab);
          h->addWidget (d);
          h->addWidget (val);
          s.vol = v;
          s.volSlider = d;
          s.volValue = val;
        }
      if (bl->indexOf (s.vol) < 0)
        {
          int at = -1;
          if (auto * g = findChild<QWidget *> (QStringLiteral ("nbmCompactGrid"))) at = bl->indexOf (g);
          bl->insertWidget (at >= 0 ? at + 1 : bl->count (), s.vol);
        }
      s.vol->show ();
    }
  // IC8TEM-Claude (19/12, voce 528 dopo l'unione della 527): qui c'era un segnaposto della barra dei secondi (striscia di
  // 6 px con i conti copiati dalla 527). Ora la barra e' quella della 527 sotto la fascia della compatta (nbmPeriodBarTop,
  // stessi conti nbm::periodbar e stessa scritta delle altre viste): una barra sola sullo schermo

  // misure dei widget: si annota l'originale una volta sola, poi si cambia (nbm1024Release le rimette)
  auto resize = [&s] (QWidget * w, int minW, int maxH) {
      if (!w) return;
      bool known = false;
      for (auto const& z : s.sized) if (z.w == w) known = true;
      if (!known) s.sized.append ({w, w->minimumSize (), w->maximumSize ()});
      if (minW >= 0) w->setMinimumWidth (minW);
      if (maxH >= 0) w->setMaximumHeight (maxH);
    };
  // IC8TEM-Claude (19/12, voce 528, prima foto a 1024x768): righe Tx1-Tx6 alte 30 px e pulsanti 35: Frequenza RX
  // arrivava a 21 righe invece di 26. Righe alte quanto il carattere piu' 5 px (20/12, seconda foto: con +8 Frequenza RX
  // aveva 403 px, 24 righe; ne servono 436 per 26), pulsanti piu' 8, riga DX come le righe Tx, barra dei secondi della
  // 527 alta 16 px (era 20); fra i pezzi della colonna la spaziatura la stringe nbmMshvTighten (piu' sopra)
  int const txH = ui->tx1->fontMetrics ().height () + 5;
  for (QWidget * w : {static_cast<QWidget *> (ui->tx1), static_cast<QWidget *> (ui->tx2), static_cast<QWidget *> (ui->tx3),
                      static_cast<QWidget *> (ui->tx4), static_cast<QWidget *> (ui->tx5), static_cast<QWidget *> (ui->tx6),
                      static_cast<QWidget *> (ui->txb1), static_cast<QWidget *> (ui->txb2), static_cast<QWidget *> (ui->txb3),
                      static_cast<QWidget *> (ui->txb4), static_cast<QWidget *> (ui->txb5), static_cast<QWidget *> (ui->txb6)})
    resize (w, -1, txH);
  // colonna destra: DX e Locatore su una riga. Prima foto: «Nominativo DX» e «Locatore» lasciavano «INHT» e «JN6»;
  // ora il pulsante dice «DX» (stesso clic), l'etichetta Locatore e' nascosta e i due campi entrano interi
  if (s.dxText.isEmpty ()) s.dxText = ui->DX_Call_Button->text ();
  ui->DX_Call_Button->setText (tr ("DX"));
  {
    QFontMetrics const fm {ui->dxCallEntry->font ()};
    resize (ui->dxCallEntry, fm.horizontalAdvance (QStringLiteral ("IK0NHT/PM")) + 12, -1);
    resize (ui->dxGridEntry, fm.horizontalAdvance (QStringLiteral ("JN61AB")) + 12, -1);
  }
  resize (ui->DX_Call_Button, -1, txH);
  resize (ui->dxCallEntry, -1, txH);
  resize (ui->dxGridEntry, -1, txH);
  resize (findChild<QWidget *> (QStringLiteral ("nbmPeriodBarTop")), -1, 16);
  if (auto * dg = qobject_cast<QGridLayout *> (dxW->layout ()))
    {
      QWidget * const row[] {ui->DX_Call_Button, ui->dxCallEntry, ui->label_4, ui->dxGridEntry, ui->labAz};
      for (auto * w : row) if (w) dg->removeWidget (w);
      for (int c = 0; c < 5; ++c) dg->setColumnStretch (c, c == 1 || c == 3 ? 1 : 0);
      for (int i = 0; i < 5; ++i) if (row[i]) dg->addWidget (row[i], 0, i);
    }
  // pulsanti: Abilita TX, Ferma TX, Monitor / Auto, Log QSO, Altro…; Accorda, Decodifica e Cancella nel menu «Altro…»
  if (auto * bg = qobject_cast<QGridLayout *> (bw->layout ()))
    {
      if (!s.more)
        {
          s.more = new QToolButton {bw};
          s.more->setObjectName (QStringLiteral ("nbm1024More"));
          s.more->setText (tr ("More…"));
          s.more->setPopupMode (QToolButton::InstantPopup);
          s.more->setToolButtonStyle (Qt::ToolButtonTextOnly);
          s.more->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Fixed);
          s.more->setToolTip (tr ("Tune, Decode, Erase, Hold Tx Freq and Generate standard messages"));
          auto * m = new QMenu {s.more};
          s.tuneAct = m->addAction (ui->tuneButton->text ());
          s.tuneAct->setCheckable (true);
          connect (s.tuneAct.data (), &QAction::triggered, this, [this] {ui->tuneButton->click ();});   // come il clic su Accorda
          s.decodeAct = m->addAction (ui->DecodeButton->text ());
          s.decodeAct->setCheckable (true);
          connect (s.decodeAct.data (), &QAction::triggered, this, [this] {ui->DecodeButton->click ();});
          connect (m->addAction (ui->EraseButton->text ()), &QAction::triggered, this, [this] {ui->EraseButton->click ();});
          m->addSeparator ();
          s.holdAct = m->addAction (ui->cbHoldTxFreq->text ());
          s.holdAct->setCheckable (true);
          connect (s.holdAct.data (), &QAction::triggered, this, [this] {ui->cbHoldTxFreq->click ();});   // come la casella
          connect (m->addAction (ui->genStdMsgsPushButton->text ().remove (QLatin1Char ('&'))), &QAction::triggered, this,
                   [this] {ui->genStdMsgsPushButton->click ();});
          // spunte e voci abilitate come i pulsanti veri, lette all'apertura (niente collegamenti fissi da tenere a mente)
          connect (m, &QMenu::aboutToShow, this, [this] {
              if (!m_nbm1024) return;
              auto& z = *m_nbm1024;
              if (z.tuneAct) {z.tuneAct->setChecked (ui->tuneButton->isChecked ()); z.tuneAct->setEnabled (ui->tuneButton->isEnabled ());}
              if (z.decodeAct) {z.decodeAct->setChecked (ui->DecodeButton->isChecked ()); z.decodeAct->setEnabled (ui->DecodeButton->isEnabled ());}
              if (z.holdAct)
                {
                  z.holdAct->setChecked (ui->cbHoldTxFreq->isChecked ());
                  z.holdAct->setEnabled (ui->cbHoldTxFreq->isEnabled ());
                  z.holdAct->setText (ui->cbHoldTxFreq->text () + QStringLiteral ("  %1 Hz").arg (ui->TxFreqSpinBox->value ()));
                }
            });
          s.more->setMenu (m);
        }
      auto * tune = findChild<QWidget *> (QStringLiteral ("nbmTuneBox"));
      auto * autoB = findChild<QPushButton *> (QStringLiteral ("nbmG19Auto"));
      for (QWidget * w : {static_cast<QWidget *> (ui->autoButton), static_cast<QWidget *> (ui->stopTxButton),
                          static_cast<QWidget *> (ui->monitorButton), tune, static_cast<QWidget *> (ui->logQSOButton),
                          static_cast<QWidget *> (ui->DecodeButton), static_cast<QWidget *> (autoB),
                          static_cast<QWidget *> (ui->EraseButton), static_cast<QWidget *> (s.more.data ())})
        if (w) bg->removeWidget (w);
      int const btnH = ui->autoButton->fontMetrics ().height () + 8;
      for (QWidget * w : {static_cast<QWidget *> (ui->autoButton), static_cast<QWidget *> (ui->stopTxButton),
                          static_cast<QWidget *> (ui->monitorButton), static_cast<QWidget *> (autoB),
                          static_cast<QWidget *> (ui->logQSOButton), static_cast<QWidget *> (s.more.data ())})
        resize (w, -1, btnH);
      auto put = [bg] (QWidget * w, int r, int c) {if (w) bg->addWidget (w, r, c);};
      put (ui->autoButton, 0, 0);
      put (ui->stopTxButton, 0, 1);
      put (ui->monitorButton, 0, 2);
      put (autoB, 1, 0);
      put (ui->logQSOButton, 1, 1);
      put (s.more, 1, 2);
      s.more->show ();
      for (int c = 0; c < 4; ++c)
        {
          bg->setColumnStretch (c, c < 3 ? 1 : 0);
          bg->setColumnMinimumWidth (c, 0);
        }
    }
  // Tx1-Tx6: la forma (colonna o griglia) la decide nbm1024Arrange con l'altezza vera della colonna
  if (!s.stackSaved)
    {
      s.stackMin = ui->controls_stack_widget->minimumSize ();
      s.stackMax = ui->controls_stack_widget->maximumSize ();
      s.tabsMax = ui->tabWidget->maximumHeight ();
      s.stackSaved = true;
    }
  s.rightCol = ui->rh_decodes_widget ? ui->rh_decodes_widget->parentWidget () : nullptr;
  if (s.rightCol && first) s.rightCol->installEventFilter (&s);
  s.txColumn = true;
  nbm1024Arrange (true);
  nbm1024Enforce ();
  if (first)
    {
      LOG_INFO ("Vista 1024 applicata (finestra " << width () << "x" << height () << ")");
      s.lastRows.clear ();
    }
  nbmFitMainArrangementSoon ();
  // righe a disposizione assestata, nel registro verboso (si conta l'area vera dei due pannelli)
  s.settle.setSingleShot (true);
  s.settle.setInterval (1500);
  if (!s.settleHooked && (s.settleHooked = true))
    connect (&s.settle, &QTimer::timeout, this, [this] {
        if (!nbm1024On ()) return;
        double bandPitch = rowPitch (ui->decodedTextBrowser), rxPitch = rowPitch (ui->decodedTextBrowser2);
        if (bandPitch <= 0) bandPitch = rxPitch > 0 ? rxPitch : 15.86;   // stesso carattere nei due pannelli
        if (rxPitch <= 0) rxPitch = bandPitch;
        int const band = wholeRows (ui->decodedTextBrowser, bandPitch);
        int const rx = wholeRows (ui->decodedTextBrowser2, rxPitch);
        QString const now = QStringLiteral ("%1/%2/%3x%4").arg (band).arg (rx).arg (width ()).arg (height ());
        if (now == m_nbm1024->lastRows) return;
        m_nbm1024->lastRows = now;
        LOG_INFO ("Vista 1024: finestra " << width () << "x" << height () << ", Attivita' di banda " << band << " righe ("
                  << ui->decodedTextBrowser->viewport ()->width () << " px di larghezza), Frequenza RX " << rx << " righe, Tx1-Tx6 "
                  << (m_nbm1024->txColumn ? "in colonna" : "in griglia 2x3"));
      });
  s.settle.start ();
}

// Tx1-Tx6 in colonna o nella griglia 2x3, secondo l'altezza della colonna destra (conti in NbmView1024.hpp)
void MainWindow::nbm1024Arrange (bool force)
{
  if (!nbm1024On ()) return;
  auto& s = *m_nbm1024;
  QWidget * const dxW = s.dxW, * const bw = s.bw, * const side = s.side;   // presi in nbm1024Enter (niente findChild qui)
  auto * tg = ui->gridLayout_6;
  if (!dxW || !bw || !side || !tg || !s.rightCol) return;
  nbm::v1024::ColumnIn in;
  in.colH = s.rightCol->contentsRect ().height ();
  in.headH = std::max (0, ui->rh_decodes_widget->height () - ui->decodedTextBrowser2->height ());
  if (in.headH <= 0 || in.headH > 60) in.headH = 26;
  in.dxH = dxW->sizeHint ().height ();
  in.txRowH = std::min (std::max (ui->tx1->sizeHint ().height (), ui->txb1->sizeHint ().height ()), ui->tx1->maximumHeight ());
  in.txGap = std::max (0, tg->verticalSpacing ());
  in.btnH = bw->sizeHint ().height ();
  in.gap = side->layout () ? std::max (0, side->layout ()->spacing ()) : 2;
  // revisione: l'avviso «⚠ Attivi e non visibili qui» (MSK144, Q65) sta in fondo alla colonna: la sua altezza si toglie
  // a Frequenza RX come quella della riga DX
  if (auto * note = findChild<QWidget *> (QStringLiteral ("nbmHiddenNote")))
    if (note->isVisibleTo (this) && side->isAncestorOf (note)) in.dxH += note->sizeHint ().height () + std::max (0, in.gap);
  in.rowPx = rowPitch (ui->decodedTextBrowser2);
  if (in.rowPx <= 0) in.rowPx = rowPitch (ui->decodedTextBrowser);
  if (in.rowPx <= 0) in.rowPx = 15.86;
  in.wasColumn = s.txColumn;
  auto const c = nbm::v1024::column (in);
  if (!force && c.txColumn == s.txColumn && ui->controls_stack_widget->maximumHeight () >= c.txH) return;
  s.txColumn = c.txColumn;
  QWidget * const tb[] {ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6};
  QWidget * const tx[] {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6};
  for (int i = 0; i < 6; ++i) {tg->removeWidget (tb[i]); tg->removeWidget (tx[i]);}
  for (int col = 0; col < 8; ++col) tg->setColumnStretch (col, 0);
  for (int r = 0; r < 8; ++r) tg->setRowStretch (r, 0);
  for (int i = 0; i < 6; ++i)
    {
      auto const b = nbm::v1024::txButtonCell (i, c.txColumn);
      auto const m = nbm::v1024::txMessageCell (i, c.txColumn);
      tg->addWidget (tb[i], b.row, b.col);
      tg->addWidget (tx[i], m.row, m.col);
    }
  if (c.txColumn) tg->setColumnStretch (1, 1);
  else {tg->setColumnStretch (1, 1); tg->setColumnStretch (3, 1);}
  // riquadro alto quanto le righe (piu' il margine della pila di schede, come la compatta)
  int const extra = std::max (0, s.stackMin.height () - nbm::v1024::txHeight (3, in.txRowH, 6));
  int const h = c.txH + std::min (extra, 8);
  ui->controls_stack_widget->setMinimumHeight (h);
  ui->controls_stack_widget->setMaximumHeight (h + 4);
  // revisione: la compatta limita la scheda dei messaggi a tre righe (nbmCapTxTabs): in colonna sei righe si accavallavano
  ui->tabWidget->setMaximumHeight (ui->tabWidget->currentIndex () == 0 ? h : QWIDGETSIZE_MAX);
  if (s.settleHooked) s.settle.start ();   // righe vere nel registro a disposizione assestata (dopo l'ultimo ricalcolo)
  LOG_INFO ("Vista 1024: colonna destra " << in.colH << " px, Tx1-Tx6 " << (c.txColumn ? "in colonna" : "in griglia 2x3")
            << ", Frequenza RX circa " << c.rxRows << " righe");
}

// pezzi nascosti dalla vista: la compatta li rimette quando ricalcola (Multi Answer, riquadro Comandi, fascia in basso,
// W&P): si ripassa a ogni suo aggiornamento (fine di nbmRefreshCompactMa e di nbmRefreshCompactBar). Solo confronti, niente
// lavoro se e' gia' tutto a posto
void MainWindow::nbm1024Enforce ()
{
  if (!nbm1024On ()) return;
  auto& s = *m_nbm1024;
  auto hide = [&s] (QWidget * w) {
      if (!w || w->isHidden ()) return;
      w->hide ();
      if (!s.hid.contains (w)) s.hid << w;
    };
  for (QWidget * w : {s.maBox.data (), s.commands.data (), s.vital.data (), s.foot.data (), s.grid.data (), s.tune.data ()})
    hide (w);
  hide (ui->DecodeButton);
  hide (ui->EraseButton);
  hide (ui->label_4);   // «Locatore»: il campo accanto a DX basta (prima foto: i campi tagliati)
  // nella colonna G19 restano solo DX, Tx1-Tx6 e pulsanti (il blocco d'ascolto, voce 410, va nel menu Decodifica)
  if (s.side)
    if (auto * l = s.side->layout ())
      for (int i = 0; i < l->count (); ++i)
        if (auto * w = l->itemAt (i)->widget ())
          if (w != ui->controls_stack_widget && w->objectName () != QLatin1String ("nbmG19Dx")
              && w->objectName () != QLatin1String ("nbmG19Buttons")
              && w->objectName () != QLatin1String ("nbmHiddenNote"))   // «⚠ Attivo, non mostrato qui: T/R 30 s» resta (MSK144)
            hide (w);
  if (QWidget * wp = s.wp)
    if (!wp->property (nbm::wp::viewHiddenProperty).toBool ())
      {
        nbm::wp::setViewHidden (wp, true);
        if (!s.hid.contains (wp)) s.hid << wp;
      }
  // Frequenza RX prende l'altezza che resta (la compatta la tiene alle sue righe e da' il resto alla Multi Answer)
  if (auto * rl = qobject_cast<QBoxLayout *> (layoutOf (ui->rh_decodes_widget)))
    {
      int const i = rl->indexOf (ui->rh_decodes_widget);
      if (i >= 0 && rl->stretch (i) != 1) rl->setStretch (i, 1);
    }
}

// fuori dalla vista: tutto torna com'era nella compatta (poi, se si esce anche dalla compatta, ci pensa lei)
void MainWindow::nbm1024Release ()
{
  if (!m_nbm1024 || !m_nbm1024->on) return;
  auto& s = *m_nbm1024;
  bool const rebuild = s.rebuild;
  s.rebuild = false;
  s.on = false;
  s.settle.stop ();
  if (s.vol)
    {
      if (auto * l = layoutOf (s.vol)) l->removeWidget (s.vol);
      s.vol->hide ();
    }
  for (auto const& w : s.hid)
    if (w)
      {
        if (w->property (nbm::wp::viewHiddenProperty).toBool () && w->objectName () == QLatin1String ("nbmCompactWp"))
          nbm::wp::setViewHidden (w, false);
        else
          w->show ();
      }
  s.hid.clear ();
  // DX, pulsanti e Tx1-Tx6 nella forma della compatta presa entrando
  if (s.more)
    {
      if (auto * l = layoutOf (s.more)) l->removeWidget (s.more);
      s.more->hide ();
    }
  s.dxSnap.put ();
  s.btnSnap.put ();
  s.txSnap.put ();
  s.dxSnap.valid = s.btnSnap.valid = s.txSnap.valid = false;
  for (auto const& z : s.sized)
    if (z.w)
      {
        z.w->setMinimumSize (z.min);
        z.w->setMaximumSize (z.max);
      }
  s.sized.clear ();
  if (!s.dxText.isEmpty ()) ui->DX_Call_Button->setText (s.dxText);
  s.dxText.clear ();
  if (s.stackSaved)
    {
      ui->controls_stack_widget->setMinimumSize (s.stackMin);
      ui->controls_stack_widget->setMaximumSize (s.stackMax);
      ui->tabWidget->setMaximumHeight (s.tabsMax);
      s.stackSaved = false;
    }
  // Frequenza RX torna alle sue righe (la compatta da' il resto alla Multi Answer)
  if (auto * rl = qobject_cast<QBoxLayout *> (layoutOf (ui->rh_decodes_widget)))
    {
      int const i = rl->indexOf (ui->rh_decodes_widget);
      if (i >= 0) rl->setStretch (i, 0);
    }
  if (!m_settings->value ("NBM/Layout/Mshv", false).toBool ())   // la MSHV i margini stretti li vuole: li rimette lei
    nbmMshvTighten (ui->centralWidget, false);
  if (auto * foot = findChild<QWidget *> (QStringLiteral ("nbmCompactFoot")))
    {
      auto * compactToggle = findChild<QAction *> (QStringLiteral ("nbmActCompact"));
      foot->setVisible (compactToggle && compactToggle->isChecked ());
    }
  // IC8TEM-Claude (20/12, voce 528, foto dei cambi di vista): le griglie DX e pulsanti tornavano alla forma presa entrando,
  // prima che la compatta finisse di sistemarle (pulsanti stretti con le scritte tagliate, «Accorda» → «Ac»), e la
  // finestra cresceva nelle viste dopo (compatta 1024x844, normale 881, MSHV 1013 invece di 768/796/931 senza la 1024).
  // Quando l'operatore sceglie un'altra vista la colonna della compatta si rifa' da capo, come aprendo la compatta: i
  // widget tornano a casa e vengono ripresi. Non dagli agganci dentro nbmApplyCompact/nbmApplyCompactSide (sarebbe
  // ricorsivo): li' la compatta se ne va subito dopo e rimette lei ogni widget a casa
  if (rebuild)
    if (auto * side = findChild<QWidget *> (QStringLiteral ("nbmG19Side")))
      if (layoutOf (side))
        {
          nbmApplyCompactSide (false);
          nbmApplyCompactSide (true);
          nbmFitMainArrangementSoon ();
        }
  nbmWaitPounceSync ();
  nbm1024SyncAction ();
  LOG_INFO ("Vista 1024 tolta: widget tornati come nella vista compatta" << (rebuild ? " (colonna rifatta)" : ""));
}
