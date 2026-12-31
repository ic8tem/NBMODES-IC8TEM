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
// IC8TEM-Claude (22/12, voce 562, IC8TEM: «commit ik5aeq: versione gui 1024 migliorare»): il riquadro Comandi si apre da
// «Altro…» (o dalla scritta «Attivi e non visibili qui») sotto i pulsanti: Tx/Rx Hz, Rapporto, F Tol, T/R, risposta al CQ e
// CQ selettivo; la colonna destra e' larga quanto una riga intera di Frequenza RX; la fascia sta sempre dentro la finestra
// (in MSK144 l'orologio copriva la frequenza); cambiando vista la finestra non cresce.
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
#include "NbmViewInventory.hpp"

#include <algorithm>
#include <functional>
#include <memory>

#include <QAbstractTextDocumentLayout>
#include <QAction>
#include <QActionGroup>
#include <QBoxLayout>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QGuiApplication>
#include <QLineEdit>
#include <QSpinBox>
#include <QTextStream>
#include <QScreen>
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
#include <QScrollArea>

#include "Logger.hpp"
#include "NbmCompactBarFit.hpp"
#include "NbmGridSnap.hpp"
#include "NbmView1024.hpp"
#include "NbmBoxClear.hpp"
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
  QPointer<QAction> tuneAct, decodeAct, holdAct, commandsAct;
  bool dxFitAsked {false};
  // voce 562: riga dei secondi con livello audio e Vol TX accanto, quando la fascia e' piena
  QPointer<QWidget> bar, below, level, levelDb;
  bool belowOn {false}, barFitAsked {false};
  int commandsRoom {0};                    // voce 562: posto per il riquadro Comandi (nbm1024Arrange)
  bool commandsOpen {false};                // voce 562: riquadro Comandi aperto (NBM/Layout/View1024Commands)
  int keepId {0};                           // voce 562: ultimo nbm1024KeepHeight chiesto (i precedenti non contano piu')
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
  nbm::GridSnap dxSnap, btnSnap, txSnap;         // forme della compatta (si rimettono uscendo)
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
    // voce 562: riga DX piu' stretta o azimut e km piu' lunghi (MSK144: anche B ed El)
    if (on && o == dxW && !dxFitAsked && (e->type () == QEvent::LayoutRequest || e->type () == QEvent::Resize))
      {
        dxFitAsked = true;
        QTimer::singleShot (0, mw, [this] {dxFitAsked = false; if (mw->nbm1024FitDx ()) mw->nbm1024Arrange (true);});
      }
    if (on && o == bar && !barFitAsked && (e->type () == QEvent::LayoutRequest || e->type () == QEvent::Resize))
      {
        barFitAsked = true;
        QTimer::singleShot (0, mw, [this] {barFitAsked = false; mw->nbm1024FitBar ();});
      }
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
              // voce 562: altezza di adesso, prima che l'altra vista la faccia crescere. I tentativi partono a cambio finito (il
              // cambio blocca per secondi: i timer armati qui scadevano tutti insieme, prima dell'assestamento)
              QTimer::singleShot (0, this, [this, h = height ()] {nbm1024KeepHeight (h);});
              m_nbm1024->rebuild = true;   // scelta dell'operatore: la colonna della compatta si rifa' da capo
              nbm1024Release ();
            }
          // restando nella compatta: la colonna si rifa' com'era
          if (chosen == findChild<QAction *> (QStringLiteral ("nbmActViewCompact")) && m_nbm1024)
            QTimer::singleShot (0, this, [this] {nbmRefreshCompactMa (); nbmFitMainArrangementSoon ();});
        });
    }
  m_nbm1024->act = a;
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_V1024_CHECK"))
    QTimer::singleShot (6000, this, [this] {nbm1024Check (qEnvironmentVariable ("NBM_V1024_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CLOW_CHECK"))   // voce 583
    QTimer::singleShot (6000, this, [this] {nbmCompactLowCheck (qEnvironmentVariable ("NBM_CLOW_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_V655_CHECK"))   // voci 655-658
    QTimer::singleShot (6000, this, [this] {nbmV655Check (qEnvironmentVariable ("NBM_V655_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_FT4_CHECK"))   // voce 748
    QTimer::singleShot (6000, this, [this] {nbmFt4Check (qEnvironmentVariable ("NBM_FT4_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_SPOT_CHECK"))   // voce 765
    QTimer::singleShot (6000, this, [this] {nbmSpotCheck (qEnvironmentVariable ("NBM_SPOT_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_UDPLOG_CHECK"))   // voce 789
    QTimer::singleShot (6000, this, [this] {nbmUdpLogCheck (qEnvironmentVariable ("NBM_UDPLOG_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_Q65_CHECK"))   // voci 768-770
    QTimer::singleShot (6000, this, [this] {nbmQ65Check (qEnvironmentVariable ("NBM_Q65_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_MATX_CHECK"))   // voce 843
    QTimer::singleShot (6000, this, [this] {nbmMaTxCheck (qEnvironmentVariable ("NBM_MATX_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_V741_CHECK"))   // voce 741
    QTimer::singleShot (6000, this, [this] {nbmV741Check (qEnvironmentVariable ("NBM_V741_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_V862_CHECK"))   // voci 862-872
    QTimer::singleShot (6000, this, [this] {nbmV862Check (qEnvironmentVariable ("NBM_V862_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_V827_CHECK"))   // voce 827
    QTimer::singleShot (6000, this, [this] {nbmV827Check (qEnvironmentVariable ("NBM_V827_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_V815_CHECK"))   // voce 815
    QTimer::singleShot (6000, this, [this] {nbmV815Check (qEnvironmentVariable ("NBM_V815_CHECK"));});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_INV"))   // voci 740 e 741
    QTimer::singleShot (6000, this, [this] {
        // NBM_INV_LINES: quante righe d'esempio nei due pannelli
        for (int i = 0; i < qEnvironmentVariableIntValue ("NBM_INV_LINES"); ++i)
          for (auto * b : {ui->decodedTextBrowser, ui->decodedTextBrowser2})
            b->insertText (QStringLiteral ("1204%1 -12  0.1 1220 ~  CQ ZS6ABC KG33").arg (15 * (i % 4), 2, 10, QLatin1Char {'0'}), i % 3 ? QColor {} : QColor {0xc0, 0x60, 0x60});
        // NBM_INV_ACTS: voci di menu da scattare, a righe gia' scritte
        for (auto const& name : qEnvironmentVariable ("NBM_INV_ACTS").split (QLatin1Char {','}, Qt::SkipEmptyParts))
          if (auto * a = findChild<QAction *> (name)) a->trigger ();
        nbmViewInventory (this, qEnvironmentVariable ("NBM_INV"), [this] {nbmDropAlerts (true);});});
  connect (a, &QAction::triggered, this, [this] {
      bool const was = m_settings->value ("NBM/Layout/View1024", false).toBool ();
      m_settings->setValue ("NBM/Layout/View1024", true);
      if (!was) LOG_INFO ("Vista 1024 accesa dall'operatore");
      int const before = height ();   // voce 562: la compatta, entrando, chiede piu' altezza per un attimo (705 -> 756)
      auto * compactToggle = findChild<QAction *> (QStringLiteral ("nbmActCompact"));
      bool const inCompact = compactToggle ? compactToggle->isChecked () : false;
      // la compatta, alla prima volta, apre lo Spettro sotto la finestra (voce 60): su 1024x768 finirebbe sulla barra
      // delle applicazioni. Nella vista 1024 lo Spettro resta dove l'ha messo l'operatore (☰ › Vista › Spettro)
      if (!inCompact && !m_settings->value ("NBM/Layout/CompactSpectrumPlaced", false).toBool ())
        m_settings->setValue ("NBM/Layout/CompactSpectrumPlaced", true);
      if (!inCompact && compactToggle) compactToggle->setChecked (true);   // la compatta, poi nbm1024AfterCompact
      else nbm1024AfterCompact ();
      if (!was) nbm1024KeepHeight (before);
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
  if (m_nbm1024 && m_nbm1024->on)
    {
      if (forget) QTimer::singleShot (0, this, [this, h = height ()] {nbm1024KeepHeight (h);});   // voce 562: Ctrl+Maiusc+P
      nbm1024Release ();
    }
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
  s.bar = bar;
  s.level = byName ("nbmCompactLevel");
  if (!s.levelDb && !s.belowOn && s.level && bar->layout ())   // l'etichetta dei dB, subito dopo la barretta
    if (auto * it = bar->layout ()->itemAt (bar->layout ()->indexOf (s.level) + 1)) s.levelDb = qobject_cast<QLabel *> (it->widget ());

  if (first)
    {
      nbmCompactLowReset ();   // voce 583: la forma da ricordare e' quella intera della compatta
      nbmSyncRxPeriodCombos ();   // voce 562: «RX: entrambi» nella fascia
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
          d->setMinimumWidth (60);   // voce 562: cede 30 px quando la fascia e' piena (MSK144)
          d->setMaximumWidth (90);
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
      if (!s.belowOn && bl->indexOf (s.vol) < 0)
        {
          int at = -1;
          if (auto * g = findChild<QWidget *> (QStringLiteral ("nbmCompactGrid"))) at = bl->indexOf (g);
          bl->insertWidget (at >= 0 ? at + 1 : bl->count (), s.vol);
        }
      s.vol->show ();
    }
  bar->setProperty (nbm::compactbar::Fitter::keepLevelBarProperty (), true);   // voce 562: la barretta del livello resta
  s.commandsOpen = m_settings->value ("NBM/Layout/View1024Commands", false).toBool ();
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
    resize (ui->dxCallEntry, fm.horizontalAdvance (QStringLiteral ("IK0NHT/PM")) + 12 + nbm::BoxClear::room (), -1);   // voce 767: con la «×»
    resize (ui->dxGridEntry, fm.horizontalAdvance (QStringLiteral ("JN61AB")) + 12, -1);
  }
  resize (ui->DX_Call_Button, -1, txH);
  resize (ui->dxCallEntry, -1, txH);
  resize (ui->dxGridEntry, -1, txH);
  resize (findChild<QWidget *> (QStringLiteral ("nbmPeriodBarTop")), -1, 16);
  resize (dxW, -1, -1);   // voce 562: solo per rimettere uscendo le misure che cambia nbm1024Arrange
  resize (bw, -1, -1);
  if (auto * dg = qobject_cast<QGridLayout *> (dxW->layout ()))
    {
      QWidget * const row[] {ui->DX_Call_Button, ui->dxCallEntry, ui->dxGridEntry, ui->label_4, ui->labAz};   // «Locatore» e' nascosta
      for (auto * w : row) if (w) dg->removeWidget (w);
      for (int c = 0; c < 5; ++c) dg->setColumnStretch (c, c == 1 || c == 2 ? 1 : 0);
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
          // IC8TEM-Claude (22/12, voce 562, IK5AEQ): in MSK144 F Tol, T/R e Rapporto (e in FT8 Tx/Rx Hz, risposta al CQ e CQ
          // selettivo) non si potevano cambiare senza uscire dalla vista
          s.commandsAct = m->addAction (tr ("Mode commands: Tx/Rx Hz, report, F Tol, T/R, CQ"));
          s.commandsAct->setObjectName (QStringLiteral ("nbm1024CommandsAct"));
          s.commandsAct->setCheckable (true);
          s.commandsAct->setToolTip (tr ("Shows the Commands box of the compact view under the buttons; RX frequency gets shorter"));
          connect (s.commandsAct.data (), &QAction::triggered, this, [this] (bool on) {
              // voce 815: con Fox e col Pile-up Q65 il riquadro si apre quando lo chiede l'operatore
              if (on && !nbm1024CanOpenCommands ()) {setProperty ("nbmCmdForce", true); m_nbm1024->commandsOpen = false;}
              nbm1024SetCommands (on);
              if (!on) setProperty ("nbmCmdForce", false);
            });
          if (m_nbmMaAct) m->addAction (m_nbmMaAct);   // la stessa voce del menu ☰ › Automazione
          m->addSeparator ();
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
              if (z.commandsAct) {z.commandsAct->setEnabled (nbm1024On ()); z.commandsAct->setChecked (z.commandsOpen && nbm1024CanOpenCommands ());}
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
  if (first) dxW->installEventFilter (&s);
  if (first) bar->installEventFilter (&s);
  QTimer::singleShot (0, this, [this] {nbm1024FitBar ();});
  nbm1024FitDx ();
  s.txColumn = true;
  nbmRefreshCompactMa ();   // voce 562: riquadro Comandi gia' aperto o chiuso prima dei conti dell'altezza (finisce con nbm1024Enforce)
  nbm1024Arrange (true);
  nbm1024Enforce ();
  if (first)
    {
      LOG_INFO ("Vista 1024 applicata (finestra " << width () << "x" << height () << ")");
      s.lastRows.clear ();
      // voce 562: avvio gia' in questa vista, mai piu' alta dello schermo (la finestra si apre dopo)
      QTimer::singleShot (0, this, [this, id = s.keepId] {if (m_nbm1024->keepId == id) nbm1024KeepHeight (0);});
      nbmRefreshCompactBar ();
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
  // 23/12 (voce 562, foto con schermo non piccolo): il minimo del foglio di stile (20 px, 22 il campo evidenziato) vince sul
  // massimo messo dalla vista (19) e il bordo sotto di Tx6 restava fuori. Altezza vera di ogni riga; txMore = quello in piu'
  QWidget * const tb[] {ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6};
  QWidget * const tx[] {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6};
  auto trueH = [] (QWidget const * w) {return std::max (std::min (w->sizeHint ().height (), w->maximumHeight ()), w->minimumHeight ());};
  int txMore = 0;
  in.txRowH = QWIDGETSIZE_MAX;
  for (int i = 0; i < 6; ++i)
    {
      int const row = std::max (trueH (tx[i]), trueH (tb[i]));
      in.txRowH = std::min (in.txRowH, row);
      txMore += row;
    }
  txMore -= 6 * in.txRowH;
  in.txGap = std::max (0, tg->verticalSpacing ());
  in.btnH = bw->sizeHint ().height ();
  // voce 562 (prova a 819x476): il minimo dei pulsanti e delle caselle col foglio di stile e' di 4 px e a corto di altezza la
  // riga DX e i pulsanti si schiacciavano, mentre Frequenza RX teneva la sua. Ora cede Frequenza RX
  if (dxW->minimumHeight () != in.dxH) dxW->setMinimumHeight (in.dxH);
  if (bw->minimumHeight () != in.btnH) bw->setMinimumHeight (in.btnH);
  in.gap = side->layout () ? std::max (0, side->layout ()->spacing ()) : 2;
  // revisione: l'avviso «⚠ Attivi e non visibili qui» (MSK144, Q65) sta in fondo alla colonna: la sua altezza si toglie
  // a Frequenza RX come quella della riga DX
  if (auto * note = findChild<QWidget *> (QStringLiteral ("nbmHiddenNote")))
    if (note->isVisibleTo (this) && side->isAncestorOf (note)) in.dxH += note->sizeHint ().height () + std::max (0, in.gap);
  // voce 562: riquadro Comandi aperto, alto quanto il suo contenuto (se manca posto cede lui, fino a due righe)
  // column () conta tre spazi uguali; quello fra Frequenza RX e la colonna e' di rightLayout (8-12 px) e Tx1-Tx6 hanno 8 px di margine
  int const colGap = s.rightCol->layout () ? std::max (0, s.rightCol->layout ()->spacing ()) : in.gap;
  in.dxH += colGap - in.gap + 8 + txMore;
  int const noCommandsH = in.dxH;
  auto * const area = qobject_cast<QScrollArea *> (s.commands.data ());
  int const fullH = area && area->widget () ? area->widget ()->sizeHint ().height () - nbmV815Extra () : 0;
  bool const commandsShown = area && !area->isHidden ();
  if (commandsShown) in.dxH += fullH + colGap;
  in.rowPx = rowPitch (ui->decodedTextBrowser2);
  if (in.rowPx <= 0) in.rowPx = rowPitch (ui->decodedTextBrowser);
  if (in.rowPx <= 0) in.rowPx = 15.86;
  in.wasColumn = s.txColumn;
  auto const c = nbm::v1024::column (in);
  // posto per il riquadro Comandi: diventa il suo massimo (qui e in g19CmdSync), il minimo resta quello della compatta
  s.commandsRoom = nbm::v1024::commandsHeight (QWIDGETSIZE_MAX, in.colH, in.headH, noCommandsH + c.txH + in.btnH + 3 * in.gap + colGap, in.rowPx);
  if (commandsShown)
    {
      int const maxH = std::max (area->minimumHeight (), std::min (fullH, s.commandsRoom));
      if (area->maximumHeight () != maxH) area->setMaximumHeight (maxH);
    }
  // riquadro alto quanto le righe piu' gli 8 px di margine della pila di schede, come la compatta (voce 562, foto a
  // 1920x1000: il margine si contava dalle righe della compatta, col carattere piu' grande calava e tagliava il bordo di Tx6).
  // 23/12: il confronto non contava gli 8 px
  int const h = c.txH + txMore + 8;
  if (!force && c.txColumn == s.txColumn && ui->controls_stack_widget->minimumHeight () >= h) return;   // piu' alto: coda del Fox
  s.txColumn = c.txColumn;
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
  for (QWidget * w : {s.maBox.data (), s.vital.data (), s.foot.data (), s.grid.data (), s.tune.data ()})
    hide (w);
  if (!s.commandsOpen) hide (s.commands);   // voce 562
  // voce 562: «F Tol» e' allineata alla scheda dei comandi (130 px): nel riquadro Comandi stretto basta la sua scritta
  int const tolW = m_frequencyToleranceLabel ? m_frequencyToleranceLabel->fontMetrics ().horizontalAdvance (m_frequencyToleranceLabel->text ()) + 6 : 0;
  if (s.commandsOpen && tolW > 0 && m_frequencyToleranceLabel->minimumWidth () > tolW
      && s.commands && s.commands->isAncestorOf (m_frequencyToleranceLabel))
    {
      bool known = false;
      for (auto& z : s.sized)
        if (z.w == m_frequencyToleranceLabel)
          {
            known = true;
            z.min = m_frequencyToleranceLabel->minimumSize ();   // carattere cambiato nella 1024: uscendo vale la misura nuova
          }
      if (!known) s.sized.append ({m_frequencyToleranceLabel, m_frequencyToleranceLabel->minimumSize (), m_frequencyToleranceLabel->maximumSize ()});
      m_frequencyToleranceLabel->setMinimumWidth (tolW);
    }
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

// IC8TEM-Claude (22/12, voce 562, IK5AEQ, foto a 1024x705): una riga FT8 finiva con «…» in Frequenza RX (300 px, 36
// caratteri) e ad Attivita' di banda avanzavano ~240 px vuoti. Larghezza di serie; il divisore si trascina come prima e la
// scelta dell'operatore vale sempre
int MainWindow::nbm1024RightWidth (int total)
{
  if (!nbm1024On () || !m_nbm1024->rightCol) return 0;
  QFontMetricsF const fm {ui->decodedTextBrowser2->contentFont ()};
  return nbm::v1024::rxColumnWidth (total, fm.horizontalAdvance (QString {40, QLatin1Char ('0')}) / 40., m_nbm1024->rightCol->minimumWidth ());
}

// IC8TEM-Claude (22/12, voce 562, foto al 125% in MSK144): nella fascia l'orologio copriva la frequenza, «TX 2nd/even» e
// «RX: entrambi i periodi» erano tagliati e il livello audio non c'era, neanche in FT8. A 819 px i pezzi essenziali, anche
// con le cifre piccole, sono piu' larghi della finestra. Solo allora livello audio e Vol TX vanno accanto alla barra dei
// secondi, che e' larga e quasi vuota. Tornano nella fascia quando ci starebbero con un margine (niente avanti e indietro)
void MainWindow::nbm1024FitBar ()
{
  if (!nbm1024On () || !m_nbm1024->bar) return;
  auto& s = *m_nbm1024;
  auto * bl = s.bar->layout ();
  if (!bl || !s.vol || !s.level || s.bar->width () < 300) return;   // fascia non ancora disposta
  nbm::compactbar::Fitter * fit = nullptr;
  for (auto * c : s.bar->children ()) if ((fit = dynamic_cast<nbm::compactbar::Fitter *> (c))) break;
  if (!fit) return;
  fit->fit ();
  if (!s.belowOn)
    {
      if (fit->last ().hideLevel || fit->last ().need > s.bar->width ()) nbm1024BarBelow (true);
    }
  else if (nbm::compactbar::at (nbm::compactbar::lastStep - 1, fit->widths ()).need + s.level->width () + s.vol->sizeHint ().width () + 2 * 4 + 24
           <= s.bar->width ())   // lo stesso scalino di prima di scendere, con un margine: non dipende da come ci si arriva
    nbm1024BarBelow (false);
}

void MainWindow::nbm1024BarBelow (bool below)
{
  auto& s = *m_nbm1024;
  auto * per = findChild<QWidget *> (QStringLiteral ("nbmPeriodRowTop"));   // voce 801: la barra dei secondi con H e SH
  auto * bl = s.bar ? qobject_cast<QBoxLayout *> (s.bar->layout ()) : nullptr;
  if (!per || !bl || !s.level || !s.vol || s.belowOn == below) return;
  auto * col = ui->verticalLayout_6;
  bool const perShown = !per->isHidden ();
  if (below)
    {
      int const at = col->indexOf (per);
      if (at < 0) return;
      if (!s.below)
        {
          s.below = new QWidget {ui->centralWidget};
          s.below->setObjectName (QStringLiteral ("nbm1024Below"));
          auto * h = new QHBoxLayout {s.below};
          h->setContentsMargins (0, 0, 4, 0);
          h->setSpacing (6);
        }
      auto * h = static_cast<QHBoxLayout *> (s.below->layout ());
      s.belowOn = true;
      s.bar->setProperty (nbm::compactbar::Fitter::levelBelowProperty (), true);
      col->removeWidget (per);
      for (QWidget * w : {s.level.data (), s.levelDb.data (), s.vol.data ()}) if (w) bl->removeWidget (w);
      h->addWidget (per, 1);
      h->addWidget (s.level, 0, Qt::AlignVCenter);
      if (s.levelDb) h->addWidget (s.levelDb);
      h->addWidget (s.vol);
      col->insertWidget (at, s.below, 0);
      s.below->show ();
    }
  else
    {
      int const at = col->indexOf (s.below);
      auto * h = s.below->layout ();
      s.belowOn = false;
      s.bar->setProperty (nbm::compactbar::Fitter::levelBelowProperty (), false);
      for (QWidget * w : {per, s.level.data (), s.levelDb.data (), s.vol.data ()}) if (w) h->removeWidget (w);
      col->removeWidget (s.below);
      s.below->hide ();
      col->insertWidget (at, per, 0);
      int i = s.wp ? bl->indexOf (s.wp) : -1;   // prima di W&P, com'erano
      if (i < 0) i = bl->count ();
      bl->insertWidget (i, s.level, 0, Qt::AlignVCenter);
      if (s.levelDb) bl->insertWidget (i + 1, s.levelDb);
      int const g = s.grid ? bl->indexOf (s.grid) : -1;
      bl->insertWidget (g >= 0 ? g + 1 : bl->count (), s.vol);
    }
  per->setVisible (perShown);   // cambiando genitore Qt li nasconde: si rimettono com'erano
  if (s.on) s.vol->show ();
  LOG_INFO ("Vista 1024: livello audio e Vol TX " << (below ? "sulla riga dei secondi (fascia piena)" : "di nuovo nella fascia")
            << ", fascia " << s.bar->width () << " px");
  nbmRefreshCompactBar ();   // il livello lo mostra lei
  nbm1024Arrange (true);
}

// IC8TEM-Claude (22/12, voce 562, foto al 125% in MSK144): «Az: 143 B: 164 El: 30 276 km» accanto a DX era tagliato dai due lati.
// Se i pezzi della riga non ci stanno, azimut e km vanno sotto. Il conto non dipende da dove sta adesso: niente avanti e indietro
bool MainWindow::nbm1024FitDx ()
{
  if (!nbm1024On () || !m_nbm1024->dxW) return false;
  QWidget * const dxW = m_nbm1024->dxW;
  auto * g = qobject_cast<QGridLayout *> (dxW->layout ());
  int const at = g ? g->indexOf (ui->labAz) : -1;
  if (at < 0 || dxW->width () <= 0) return false;
  auto const m = g->contentsMargins ();
  int need = m.left () + m.right () + ui->labAz->sizeHint ().width ();
  for (QWidget * w : {static_cast<QWidget *> (ui->DX_Call_Button), static_cast<QWidget *> (ui->dxCallEntry), static_cast<QWidget *> (ui->dxGridEntry)})
    need += std::max (w->minimumWidth (), w->minimumSizeHint ().width ()) + std::max (0, g->horizontalSpacing ());
  bool const below = need > dxW->width () && !ui->labAz->text ().isEmpty ();
  int r = 0, c = 0, rs = 0, cs = 0;
  g->getItemPosition (at, &r, &c, &rs, &cs);
  if ((r == 1) == below) return false;
  g->removeWidget (ui->labAz);
  if (below) g->addWidget (ui->labAz, 1, 0, 1, 5);
  else g->addWidget (ui->labAz, 0, 4);
  return true;
}

int MainWindow::nbm1024CommandsHeight (int full) const
{
  return nbm1024On () ? std::min (full, m_nbm1024->commandsRoom) : 0;
}

bool MainWindow::nbm1024CommandsOpen () const
{
  return nbm1024On () && m_nbm1024->commandsOpen;
}

bool MainWindow::nbm1024CanOpenCommands () const
{
  auto const op = m_config.special_op_id ();
  return nbm1024On () && (nbmV815Forced () || (op != SpecOp::FOX && !(m_mode == "Q65" && op == SpecOp::Q65_PILEUP)));
}

void MainWindow::nbm1024SetCommands (bool on)
{
  if (!nbm1024CanOpenCommands () || m_nbm1024->commandsOpen == on) return;
  auto& s = *m_nbm1024;
  s.commandsOpen = on;
  m_settings->setValue ("NBM/Layout/View1024Commands", on);
  LOG_INFO ("Vista 1024: riquadro Comandi " << (on ? "aperto" : "chiuso") << " dall'operatore (" << m_mode << ")");
  if (on)
    {
      s.hid.removeAll (s.commands);
      // il blocco d'ascolto, nascosto nella colonna, va in cima al riquadro (nbmListenPlaceG19): li' si vede
      if (auto * listen = findChild<QWidget *> (QStringLiteral ("nbmListenBlock")))
        if (s.hid.removeAll (QPointer<QWidget> {listen}) > 0) listen->show ();
    }
  nbmRefreshCompactMa ();     // mostra o nasconde il riquadro (g19CmdSync), poi nbm1024Enforce
  nbmRefreshHiddenNote ();    // la scritta «Attivi e non visibili qui» se ne va, o torna
  nbm1024Arrange (true);
}

// IC8TEM-Claude (22/12, voce 562): cambiando vista i widget passano da un posto all'altro e per un attimo la somma dei minimi
// supera lo schermo: la finestra cresceva (705 -> 756 entrando, 753-931 uscendo) e restava cosi', oltre i 768 px. A
// disposizione assestata torna all'altezza di prima (before; 0 = solo dentro lo schermo). Se l'operatore sta
// ridimensionando, decide lui
void MainWindow::nbm1024KeepHeight (int before)
{
  if (!m_nbm1024) return;
  int const id = ++m_nbm1024->keepId;
  for (int ms : {0, 400, 1200})
    QTimer::singleShot (ms, this, [this, before, id] {
        if (!m_nbm1024 || m_nbm1024->keepId != id || !isVisible () || isMaximized () || isFullScreen () || isMinimized ()) return;
        if (QGuiApplication::mouseButtons () != Qt::NoButton) {++m_nbm1024->keepId; return;}
        // lo schermo delle prove offscreen e' di 800x600: li' non conta
        int const screenH = screen () && QGuiApplication::platformName () != QLatin1String ("offscreen") ? screen ()->availableGeometry ().height () - (frameGeometry ().height () - height ()) : 0;
        int const minH = std::max (minimumHeight (), minimumSizeHint ().height ());
        int const want = nbm::v1024::keepHeight (height (), before, minH, screenH);
        if (want <= 0) return;
        LOG_INFO ("Vista 1024: altezza della finestra " << height () << " -> " << want << " px (prima del cambio di vista "
                  << before << ", schermo " << screenH << ", minimo " << minH << ")");
        resize (width (), want);
      });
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
  if (s.belowOn) nbm1024BarBelow (false);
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
  // voce 562: W&P e Locatori tornano nel conto della fascia (inView); se non ci stanno li fa cedere di nuovo lei
  if (auto * bar = findChild<QWidget *> (QStringLiteral ("nbmCompactBar")))
    bar->setProperty (nbm::compactbar::Fitter::keepLevelBarProperty (), false);
  if (s.grid) s.grid->show ();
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
  nbmSyncRxPeriodCombos ();   // voce 562: di nuovo la scritta intera
  nbmWaitPounceSync ();
  nbm1024SyncAction ();
  LOG_INFO ("Vista 1024 tolta: widget tornati come nella vista compatta" << (rebuild ? " (colonna rifatta)" : ""));
}

// IC8TEM-Claude (22/12, voce 562, IK5AEQ): prova senza schermo, solo con NBM_TEST_GUI (ctest test_wsjtx_view1024_*). A
// NBM_V1024_SIZE (di serie 1024x705: 1024x768 meno barra delle applicazioni, titolo e bordi) sceglie le viste dal menu come
// l'operatore e controlla: finestra non cresciuta, fascia senza pezzi schiacciati, comandi interi e non uno sull'altro,
// righe delle decodifiche, F Tol e T/R raggiungibili in MSK144. Scrive OK/ERRORE nel file ed esce con 1 se c'e' un errore
void MainWindow::nbm1024Check (QString const& file)
{
  int w = 1024, h = 705;
  auto const sz = qEnvironmentVariable ("NBM_V1024_SIZE").split (QLatin1Char ('x'));
  if (sz.size () == 2 && sz[0].toInt () > 0 && sz[1].toInt () > 0) {w = sz[0].toInt (); h = sz[1].toInt ();}
  int const minBand = qEnvironmentVariableIsSet ("NBM_V1024_ROWS") ? qEnvironmentVariableIntValue ("NBM_V1024_ROWS") : 30;
  m_settings->setValue ("NBM/Layout/View1024Commands", false);   // una prova morta a meta' non cambia la successiva
  if (isMaximized ()) showNormal ();
  resize (w, h);
  ui->dxCallEntry->setText (QStringLiteral ("IK0NHT"));
  ui->dxGridEntry->setText (QStringLiteral ("JN61"));
  auto lines = std::make_shared<QStringList> ();
  auto errors = std::make_shared<int> (0);
  auto check = [lines, errors] (QString const& what, bool ok, QString const& detail) {
      if (!ok) ++*errors;
      *lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what + QStringLiteral (": ") + detail;
    };
  auto act = [this] (char const * name) {if (auto * a = findChild<QAction *> (QString::fromLatin1 (name))) a->trigger ();};
  auto size = [this, w, h, check] (QString const& when, bool in1024 = true) {
      // uscendo, la vista normale o la compatta possono avere un minimo piu' alto della finestra (125%)
      int const maxH = in1024 ? h : std::max (h, std::max (minimumHeight (), minimumSizeHint ().height ()));
      check (when + QStringLiteral (", misura"), height () <= maxH && height () >= h - 2 && width () == w, QStringLiteral ("%1x%2, chiesta %3x%4").arg (width ()).arg (height ()).arg (w).arg (h));
      check (when + QStringLiteral (", vista"), nbm1024On () == in1024, in1024 ? QStringLiteral ("1024") : QStringLiteral ("un'altra"));
    };
  auto view = [this, check, minBand] (QString const& when, bool commands) {
      nbmDropAlerts (true);   // avvisi del collaudo; quelli veri del PC di prova restano fuori (nbmCompactLowCheck)
      nbm1024Arrange (true);
      for (int i = 0; i < 3; ++i) QCoreApplication::processEvents (QEventLoop::ExcludeUserInputEvents);
      // fascia: nessun pezzo piu' stretto del suo minimo, nessuno sopra il vicino, livello audio e frequenza ci sono
      QStringList bad;
      int right = 0;
      auto * bar = findChild<QWidget *> (QStringLiteral ("nbmCompactBar"));
      if (auto * bl = bar ? bar->layout () : nullptr)
        for (int i = 0; i < bl->count (); ++i)
          if (auto * x = bl->itemAt (i)->widget ())
            if (!x->isHidden ())
              {
                if (x->width () < bl->itemAt (i)->minimumSize ().width () || x->x () < right || x->geometry ().right () >= bar->width ())
                  bad << QStringLiteral ("%1 x=%2 w=%3 min=%4").arg (x->objectName ()).arg (x->x ()).arg (x->width ()).arg (bl->itemAt (i)->minimumSize ().width ());
                if (auto * cb = qobject_cast<QComboBox *> (x))
                  if (cb->fontMetrics ().horizontalAdvance (cb->currentText ()) + 20 > cb->width ())
                    bad << QStringLiteral ("«%1» tagliato in %2 px").arg (cb->currentText ()).arg (cb->width ());
                right = x->geometry ().right ();
              }
      auto const mg = ui->verticalLayout_6->contentsMargins ();
      if (mg.left () + mg.right () > 0) bad << QStringLiteral ("margini di lato %1 e %2 px, la vista li vuole a zero").arg (mg.left ()).arg (mg.right ());
      check (when + QStringLiteral (", fascia"), bar && bar->isVisible () && bad.isEmpty (), bad.isEmpty () ? QStringLiteral ("%1 px usati").arg (right) : bad.join (QStringLiteral ("; ")));
      auto * level = findChild<QWidget *> (QStringLiteral ("nbmCompactLevel"));
      check (when + QStringLiteral (", livello audio"), level && level->isVisible () && level->visibleRegion ().boundingRect ().size () == level->size ()
             && m_nbm1024->vol && m_nbm1024->vol->isVisible () && m_nbm1024->vol->width () >= m_nbm1024->vol->minimumSizeHint ().width (),
             m_nbm1024->belowOn ? QStringLiteral ("con Vol TX sulla riga dei secondi") : QStringLiteral ("con Vol TX nella fascia"));
      // comandi: visibili, dentro la finestra, scritta intera, nessuno sopra un altro
      QList<QWidget *> must {ui->DX_Call_Button, ui->dxCallEntry, ui->dxGridEntry, ui->autoButton, ui->stopTxButton, ui->monitorButton,
                             ui->logQSOButton, m_nbm1024->more, ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6,
                             ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6, findChild<QWidget *> (QStringLiteral ("nbmG19Auto"))};
      bad.clear ();
      if (commands)
        {
          // riquadro Comandi: ogni comando intero (se il riquadro scorre, dopo averlo portato in vista). «Stop», «Ignora» e
          // «Caccia W&P+» si schiacciavano a pochi pixel
          auto * area = qobject_cast<QScrollArea *> (m_nbm1024->commands.data ());
          int n = 0;
          for (auto * x : area && area->widget () ? area->widget ()->findChildren<QWidget *> () : QList<QWidget *> {})
            {
              if (!x->isVisible () || !(qobject_cast<QAbstractButton *> (x) || qobject_cast<QAbstractSpinBox *> (x) || qobject_cast<QComboBox *> (x))) continue;
              // tutto il comando: ensureWidgetVisible porta in vista solo il cursore di una casella, e ne restavano fuori 2-3 px
              QPoint const at = x->mapTo (area->widget (), QPoint {});
              area->ensureVisible (at.x (), at.y () + x->height () / 2, 0, x->height () / 2 + 1);
              ++n;
              auto * b = qobject_cast<QAbstractButton *> (x);
              if (b && b->fontMetrics ().horizontalAdvance (QString {b->text ()}.remove (QLatin1Char ('&'))) + 4 > b->width ())
                bad << QStringLiteral ("riquadro: «%1» tagliato in %2 px").arg (b->text ()).arg (b->width ());
              if (x->height () < x->fontMetrics ().height () - 2 || x->visibleRegion ().boundingRect ().height () < x->height ())
                bad << QStringLiteral ("riquadro: %1 alto %2, visibile %3").arg (x->objectName ()).arg (x->height ()).arg (x->visibleRegion ().boundingRect ().height ());
            }
          // la barra orizzontale non c'e': piu' largo del riquadro vuol dire tagliato a destra
          if (area && area->widget () && area->widget ()->width () > area->viewport ()->width ())
            bad << QStringLiteral ("riquadro largo %1 su %2").arg (area->widget ()->width ()).arg (area->viewport ()->width ());
          for (QWidget * x : {static_cast<QWidget *> (ui->rptSpinBox), static_cast<QWidget *> (ui->sbFtol), static_cast<QWidget *> (ui->sbTR)})
            if (!area || !area->isAncestorOf (x) || !x->isVisible ()) bad << x->objectName () + QStringLiteral (" non e' nel riquadro");
          check (when + QStringLiteral (", riquadro Comandi"), n >= 8 && bad.isEmpty (),
                 bad.isEmpty () ? QStringLiteral ("%1 comandi interi, alto %2 su %3").arg (n).arg (area ? area->height () : 0)
                                    .arg (area && area->widget () ? area->widget ()->height () : 0) : bad.join (QStringLiteral ("; ")));
          bad.clear ();
        }
      QList<QPair<QWidget *, QRect>> rects;
      for (auto * x : must)
        {
          if (!x) {bad << QStringLiteral ("manca un comando"); continue;}
          QRect const r {x->mapTo (this, QPoint {}), x->size ()};
          auto * b = qobject_cast<QAbstractButton *> (x);
          bool const text = !b || b->fontMetrics ().horizontalAdvance (QString {b->text ()}.remove (QLatin1Char ('&'))) + 4 <= b->width ();
          bool const tall = x->height () >= x->fontMetrics ().height ();
          if (!x->isVisible () || !rect ().contains (r) || x->visibleRegion ().boundingRect ().size () != x->size () || !text || !tall)
            bad << QStringLiteral ("%1 %2x%3 a %4,%5 visibile %6x%7").arg (x->objectName ()).arg (r.width ()).arg (r.height ()).arg (r.x ()).arg (r.y ())
                     .arg (x->visibleRegion ().boundingRect ().width ()).arg (x->visibleRegion ().boundingRect ().height ());
          for (auto const& o : rects)
            if (o.second.intersects (r)) bad << x->objectName () + QStringLiteral (" sopra ") + o.first->objectName ();
          rects << qMakePair (x, r);
        }
      // azimut e km interi (le scritte di un QLabel si tagliano senza avviso)
      ui->labAz->ensurePolished ();
      if (ui->labAz->text ().isEmpty () || ui->labAz->sizeHint ().width () > ui->labAz->width () || !ui->labAz->isVisible ())
        bad << QStringLiteral ("azimut «%1» largo %2, posto %3").arg (ui->labAz->text ()).arg (ui->labAz->sizeHint ().width ()).arg (ui->labAz->width ());
      check (when + QStringLiteral (", comandi"), bad.isEmpty (), bad.isEmpty () ? QStringLiteral ("%1 interi").arg (must.size ()) : bad.join (QStringLiteral ("; ")));
      // righe
      double pitch = rowPitch (ui->decodedTextBrowser);
      if (pitch <= 0) pitch = 15.86;
      int const band = wholeRows (ui->decodedTextBrowser, pitch), rx = wholeRows (ui->decodedTextBrowser2, pitch);
      QFontMetricsF const fm {ui->decodedTextBrowser2->contentFont ()};
      double const chars = (ui->decodedTextBrowser2->viewport ()->width () - 8) / (fm.horizontalAdvance (QString {40, QLatin1Char ('0')}) / 40.);
      double const bandChars = (ui->decodedTextBrowser->viewport ()->width () - 8) / (fm.horizontalAdvance (QString {40, QLatin1Char ('0')}) / 40.);
      check (when + QStringLiteral (", righe"), band >= minBand && rx >= (commands ? nbm::v1024::kCommandsRxRows : 8),
             QStringLiteral ("Attivita' di banda %1 da %2 caratteri, Frequenza RX %3 da %4 caratteri").arg (band).arg (bandChars, 0, 'f', 1).arg (rx).arg (chars, 0, 'f', 1));
      check (when + QStringLiteral (", larghezza"), chars >= 47 || width () < 1024, QStringLiteral ("Frequenza RX %1 caratteri").arg (chars, 0, 'f', 1));
    };
  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  *steps << [act] {act ("nbmActView1024");}
         << [size, view] {size (QStringLiteral ("FT8 1024")); view (QStringLiteral ("FT8 1024"), false);}
         << [this] {QTimer::singleShot (0, this, [this] {ui->actionMSK144->trigger ();});}   // una modale non ferma la prova
         << [this, size, view, check] {
              size (QStringLiteral ("MSK144 1024"));
              view (QStringLiteral ("MSK144 1024"), false);
              auto * note = findChild<QToolButton *> (QStringLiteral ("nbmHiddenNote"));
              bool const shown = note && note->isVisible ();
              if (shown) note->click ();
              check (QStringLiteral ("MSK144, clic su «Attivi e non visibili qui»"), shown && nbm1024CommandsOpen (), note ? note->text () : QStringLiteral ("manca la scritta"));
            }
         << [this, size, view, check] {
              size (QStringLiteral ("MSK144 con i comandi"));
              view (QStringLiteral ("MSK144 con i comandi"), true);
              auto * note = findChild<QWidget *> (QStringLiteral ("nbmHiddenNote"));
              check (QStringLiteral ("MSK144 con i comandi, scritta"), !note || !note->isVisible (), QStringLiteral ("nascosta"));
              nbm1024SetCommands (false);
            }
         << [this] {QTimer::singleShot (0, this, [this] {ui->actionFT8->trigger ();});}
         << [size, view] {size (QStringLiteral ("di nuovo FT8")); view (QStringLiteral ("di nuovo FT8"), false);}
         << [act] {act ("nbmActViewNormal");}
         << [size, act] {size (QStringLiteral ("poi normale"), false); act ("nbmActView1024");}
         << [size, act] {size (QStringLiteral ("poi 1024")); act ("nbmActViewCompact");}
         << [this, size, act, check] {
              size (QStringLiteral ("poi compatta"), false);
              auto * grid = findChild<QWidget *> (QStringLiteral ("nbmCompactGrid"));
              check (QStringLiteral ("poi compatta, Locatori"), grid && (!grid->isHidden () || nbm::compactbar::Fitter::yielded (grid)), QStringLiteral ("di nuovo nella fascia"));
              act ("nbmActView1024");
            }
         // revisione: rientro nella 1024 coi comandi gia' aperti (il minimo del riquadro poteva far crescere la finestra)
         << [this] {nbm1024SetCommands (true);}
         << [act] {act ("nbmActViewNormal");}
         << [act] {act ("nbmActView1024");}
         << [this, size, check] {
              size (QStringLiteral ("rientro coi comandi aperti"));
              check (QStringLiteral ("rientro coi comandi aperti, riquadro"), nbm1024CommandsOpen () && m_nbm1024->commands && m_nbm1024->commands->isVisible (),
                     QStringLiteral ("in vista"));
              nbm1024SetCommands (false);
            };
  auto next = std::make_shared<std::function<void (int)>> ();
  *next = [this, file, steps, next, lines, errors] (int i) {
      if (i < steps->size ())
        {
          (*steps)[i] ();
          QTimer::singleShot (2200, this, [next, i] {(*next) (i + 1);});
          return;
        }
      *lines << QStringLiteral ("errori: %1").arg (*errors);
      QFile f {file};
      if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        {
          QTextStream ts {&f};
          ts.setCodec ("UTF-8");
          for (auto const& l : *lines) ts << l << '\n';
        }
      LOG_INFO ("Prova voce 562 (vista 1024) scritta in " << file.toStdString ());
      QCoreApplication::exit (*errors ? 1 : 0);
    };
  QTimer::singleShot (500, this, [next] {(*next) (0);});
}
