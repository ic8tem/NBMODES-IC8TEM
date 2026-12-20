// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 320, IC8TEM: «vedi la linea rossa? mi serve stringere!», risposta: «(a) finestra piu'
// stretta»): scheda dei comandi della vista normale nella compattazione 4 (widgets/NbmCardNarrow.hpp). Ricostruisce
// la scheda com'e' nella 1.9.0 (frequenza/orologio, Tx1-Tx6 e la colonna dei volumi con W&P, Caccia W&P+, Locatori
// e Watchdog su una riga; sotto Tx pari/Blocca la Freq Tx, i parametri Tx/frecce/Rx/Rapporto, Auto Seq con la risposta
// al CQ, Genera messaggi standard, Macro, Log QSO, Cancella, Ignora; CQ/73, BP, Menu'; i pulsanti grandi) in italiano,
// inglese e tedesco, e prova che:
//  - com'era (compattazione 3) la scheda chiede piu' di 800 px e a 640 px testi e pulsanti escono dalla vista:
//    e' il difetto della schermata di IC8TEM;
//  - stretta (volumi sotto Tx1-Tx6, comandi e parametri su due righe) entra in 640 px in italiano e in inglese, e
//    alla sua larghezza minima nessun testo o pulsante e' tagliato, in tutte e tre le lingue;
//  - andata e ritorno rimettono i pulsanti e i parametri nello stesso ordine, e una seconda chiamata non sposta nulla;
//  - un pulsante prestato a un'altra vista resta dov'e'; rimesso al posto sbagliato, torna in ordine;
//  - clipped vede un pulsante schiacciato e uno fuori dalla parte visibile di un riquadro che scorre.
// IC8TEM-Claude (11/12, voce 321, revisione dell'unione 1.10.0 con la voce 350): anche in MSK144, con «Tx CQ nnn»,
// «Tx CQ», «Rientro CQ», SWL e Best S+P accesi nella riga 1 (che arrivava a circa 800 px), la scheda stretta entra.
#include <QtTest>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include "widgets/NbmCardNarrow.hpp"
#include "widgets/NbmCqDirected.hpp"   // voce 529: voci del CQ selettivo

namespace
{
  struct Lang
  {
    char const * name;
    char const * txFirst, * hold, * period;
    char const * tx, * rx, * report;
    char const * autoSeq, * cq, * genStd, * macros, * log, * erase, * ignore;
    char const * cq73, * bp, * menus;
    char const * enable, * halt, * monitor, * decode, * tune, * stop;
    char const * volRx, * agc, * volTx, * level;
    char const * wp, * hunt, * grid, * watchdog;
    char const * cqBack;
  };
  Lang const italian {"it", "1° pari", "Blocca la Freq Tx", "RX: entrambi", "Tx", "Rx", "Rapporto",
                      "Auto Seq", "CQ: nessuno", "Genera messaggi standard", "Macro", "Log QSO", "Cancella", "Ignora",
                      "CQ/73", "BP", "Menù", "Abilita TX", "Ferma TX", "Monitor", "Decodifica", "Accorda", "Stop",
                      "Vol RX", "AGC", "Vol TX", "livello", "W&&P", "Caccia W&&P+", "Locatori e DXCC…", "Watchdog TX",
                      "Rientro CQ"};
  Lang const english {"en", "Tx even/1st", "Hold Tx Freq", "RX: both", "Tx", "Rx", "Report",
                      "Auto Seq", "CQ: None", "Generate Std Msgs", "Macros", "Log QSO", "Erase", "Ignore",
                      "CQ/73", "BP", "Menus", "Enable TX", "Halt TX", "Monitor", "Decode", "Tune", "Stop",
                      "Vol RX", "AGC", "Vol TX", "level", "W&&P", "Hunt W&&P+", "Locators and DXCC…", "Watchdog TX",
                      "Back to CQ"};
  Lang const german {"de", "Tx gerade/1.", "Tx-Frequenz halten", "RX: beide", "Tx", "Rx", "Rapport",
                     "Auto Seq", "CQ: keine", "Std.-Nachrichten erzeugen", "Makros", "QSO loggen", "Löschen", "Ignorieren",
                     "CQ/73", "BP", "Menüs", "TX aktivieren", "TX stoppen", "Monitor", "Dekodieren", "Abstimmen", "Stopp",
                     "Vol RX", "AGC", "Vol TX", "Pegel", "W&&P", "Jagd W&&P+", "Locator und DXCC…", "Watchdog TX",
                     "Back to CQ"};

  // la scheda: un riquadro che scorre (parte alta) e sotto la riga dei pulsanti grandi, come in mainwindow_nbmlayout
  struct Card
  {
    QWidget * root {nullptr};
    QScrollArea * scroll {nullptr};
    QVBoxLayout * upperV {nullptr};
    QWidget * infoRowW {nullptr};
    QHBoxLayout * infoRow {nullptr};
    QWidget * vol {nullptr};
    QHBoxLayout * volRow {nullptr};
    QBoxLayout * modePanel {nullptr};
    QBoxLayout * seq {nullptr};
    QGridLayout * form {nullptr};
    QHBoxLayout * row2 {nullptr};
    QHBoxLayout * row2b {nullptr};
    QHBoxLayout * row1 {nullptr};
    QHBoxLayout * row1b {nullptr};
    QHBoxLayout * cqGroup {nullptr};
    QPushButton * genStd {nullptr};
    QList<QWidget *> after;   // Macro, Log QSO, Cancella, Ignora, Azzera media (nascosto), Echo (nascosto)
    QList<QLayoutItem *> formOrder;

    explicit Card (Lang const& l, bool msk = false)
    {
      root = new QWidget;
      auto * v = new QVBoxLayout {root};
      v->setContentsMargins (12, 10, 12, 10);
      v->setSpacing (10);
      scroll = new QScrollArea {root};
      scroll->setFrameShape (QFrame::NoFrame);
      scroll->setWidgetResizable (true);
      auto * upper = new QWidget;
      upperV = new QVBoxLayout {upper};
      upperV->setContentsMargins (0, 0, 0, 0);
      upperV->setSpacing (10);
      // riga info: frequenza/orologio/DX, Tx1-Tx6, volumi
      infoRowW = new QWidget {upper};
      infoRow = new QHBoxLayout {infoRowW};
      infoRow->setContentsMargins (0, 0, 0, 0);
      infoRow->setSpacing (18);
      auto * info = new QWidget {infoRowW};
      auto * iv = new QVBoxLayout {info};
      iv->setContentsMargins (0, 0, 0, 0);
      auto * freq = new QLabel {QStringLiteral ("144,174 000"), info};
      QFont ff {QStringLiteral ("Courier New"), 18, QFont::Bold};
      freq->setFont (ff);
      iv->addWidget (freq);
      auto * clock = new QLabel {QStringLiteral ("18:26:39  TX 15/45"), info};
      clock->setFont (ff);
      iv->addWidget (clock);
      auto * dx = new QHBoxLayout;
      auto * dxCall = new QLineEdit {info};
      dxCall->setMinimumWidth (100);
      auto * dxGrid = new QLineEdit {info};
      dxGrid->setMinimumWidth (70);
      dx->addWidget (dxCall);
      dx->addWidget (dxGrid);
      iv->addLayout (dx);
      infoRow->addWidget (info, 0);
      auto * txs = new QWidget {infoRowW};
      auto * tg = new QGridLayout {txs};
      tg->setContentsMargins (0, 0, 0, 0);
      for (int i = 0; i < 6; ++i)
        {
          tg->addWidget (new QPushButton {QStringLiteral ("Tx%1").arg (i + 1), txs}, i, 0);
          auto * e = new QLineEdit {txs};
          e->setMinimumWidth (150);
          tg->addWidget (e, i, 1);
        }
      infoRow->addWidget (txs, 1, Qt::AlignTop);
      // volumi: una riga di cursori (in colonna accanto a Tx1-Tx6) e sotto W&P, Caccia, Locatori, Watchdog
      vol = new QWidget {infoRowW};
      auto * volV = new QVBoxLayout {vol};
      volV->setContentsMargins (0, 0, 0, 0);
      volV->setSpacing (6);
      volRow = new QHBoxLayout;
      volRow->setSpacing (8);
      for (auto const * t : {l.volRx, l.agc, l.volTx})
        {
          auto * g = new QHBoxLayout;
          g->addWidget (new QLabel {QString::fromUtf8 (t), vol});
          auto * s = new QSlider {Qt::Horizontal, vol};
          s->setMinimumWidth (90);
          g->addWidget (s, 1);
          volRow->addLayout (g);
        }
      volRow->addWidget (new QLabel {QString::fromUtf8 (l.level), vol});
      volRow->setDirection (QBoxLayout::TopToBottom);
      volV->addLayout (volRow);
      auto * ra = new QHBoxLayout;
      for (auto const * t : {l.wp, l.hunt}) ra->addWidget (new QPushButton {QString::fromUtf8 (t), vol});
      ra->addWidget (new QPushButton {QStringLiteral ("⚙"), vol});
      ra->addStretch (1);
      volV->addLayout (ra);
      auto * rb = new QHBoxLayout;
      rb->addWidget (new QPushButton {QString::fromUtf8 (l.grid), vol});
      rb->addSpacing (12);
      rb->addWidget (new QLabel {QString::fromUtf8 (l.watchdog), vol});
      auto * wd = new QSpinBox {vol};
      wd->setSuffix (QStringLiteral (" min"));
      rb->addWidget (wd);
      rb->addStretch (1);
      volV->addLayout (rb);
      infoRow->addWidget (vol, 0, Qt::AlignTop);
      upperV->addWidget (infoRowW);
      // comandi
      auto * more = new QWidget {upper};
      auto * moreV = new QVBoxLayout {more};
      moreV->setContentsMargins (0, 0, 0, 0);
      moreV->setSpacing (8);
      auto * panel = new QWidget {more};
      modePanel = new QBoxLayout {QBoxLayout::TopToBottom, panel};   // compattazione 3: in colonna
      modePanel->setContentsMargins (0, 0, 0, 0);
      auto * checks = new QHBoxLayout;
      checks->addWidget (new QCheckBox {QString::fromUtf8 (l.txFirst), panel});
      checks->addWidget (new QCheckBox {QString::fromUtf8 (l.hold), panel});
      auto * per = new QComboBox {panel};
      per->addItem (QString::fromUtf8 (l.period));
      checks->addWidget (per);
      checks->addStretch (1);
      modePanel->addLayout (checks);
      auto * fp = new QWidget {panel};
      form = new QGridLayout {fp};
      form->setContentsMargins (0, 0, 0, 0);
      form->setHorizontalSpacing (12);
      form->setVerticalSpacing (6);
      auto spinRow = [fp] (char const * label, QString const& suffix, int value, bool shown) {
          auto * r = new QHBoxLayout;
          r->setSpacing (4);
          auto * lb = new QLabel {QString::fromUtf8 (label), fp};
          auto * sb = new QSpinBox {fp};
          sb->setRange (-50, 5000);
          sb->setValue (value);
          sb->setSuffix (suffix);
          sb->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
          r->addWidget (lb);
          r->addWidget (sb);
          lb->setVisible (shown);
          sb->setVisible (shown);
          return r;
        };
      auto * arrows = new QHBoxLayout;
      for (int i = 0; i < 3; ++i)
        {
          auto * b = new QToolButton {fp};
          b->setText (i == 2 ? QStringLiteral ("◀▶") : QStringLiteral ("▲"));
          b->setMinimumWidth (34);
          arrows->addWidget (b);
        }
      // stesso ordine della griglia vera: Tx, sottomodo, frecce/F Tol, F Tol, deriva, Rx, Rapporto, opzioni, T/R, sync
      QList<QLayout *> const items {spinRow (l.tx, QStringLiteral (" Hz"), 1500, true), spinRow ("Submode", {}, 0, false),
                                    arrows, spinRow ("F Tol", {}, 50, false), spinRow ("Max Drift", {}, 0, false),
                                    spinRow (l.rx, QStringLiteral (" Hz"), 1500, true), spinRow (l.report, {}, -15, true),
                                    spinRow ("Opt", {}, 0, false), spinRow ("T/R", QStringLiteral (" s"), 15, false),
                                    spinRow ("Sync", {}, 0, false)};
      for (int i = 0; i < items.size (); ++i)
        {
          form->addLayout (items[i], 0, i, Qt::AlignLeft | Qt::AlignVCenter);
          formOrder << form->itemAt (form->count () - 1);
        }
      modePanel->addWidget (fp, 0, Qt::AlignLeft);
      // riga 1 come in nbmBuildMockupLayout: gruppo Tx CQ/SWL (acceso solo in MSK144) e parametri del modo
      row1 = new QHBoxLayout;
      row1->setSpacing (12);
      cqGroup = new QHBoxLayout;
      cqGroup->setSpacing (12);
      auto * hl11 = new QHBoxLayout;
      auto * cqf = new QSpinBox {more};
      cqf->setPrefix (QStringLiteral ("Tx CQ "));
      cqf->setRange (0, 999);
      cqf->setValue (260);
      hl11->addWidget (cqf);
      hl11->addWidget (new QCheckBox {QStringLiteral ("Tx CQ"), more});
      auto * back = new QToolButton {more};
      back->setText (QString::fromUtf8 (l.cqBack));
      back->setStyleSheet (QStringLiteral ("QToolButton{padding:1px 4px;}"));
      hl11->addWidget (back);
      auto * rxAll = new QCheckBox {QStringLiteral ("Rx All Freqs"), more};
      rxAll->hide ();
      hl11->addWidget (rxAll);
      auto * hl15 = new QHBoxLayout;
      auto * dxped = new QLabel {QStringLiteral ("DXpedition"), more};
      dxped->hide ();
      hl15->addWidget (dxped);
      hl15->addWidget (new QCheckBox {QStringLiteral ("SWL"), more});
      hl15->addWidget (new QPushButton {QStringLiteral ("Best S+P"), more});
      for (auto * w : more->findChildren<QWidget *> ())
        if ((hl11->indexOf (w) >= 0 || hl15->indexOf (w) >= 0) && !msk) w->hide ();   // in FT8 spento
      cqGroup->addLayout (hl11);
      cqGroup->addLayout (hl15);
      row1->addLayout (cqGroup);
      row1->addWidget (panel);
      row1->addStretch (1);
      moreV->addLayout (row1);
      row1b = new QHBoxLayout;
      row1b->setSpacing (12);
      row1b->addStretch (1);
      moreV->addLayout (row1b);
      row2 = new QHBoxLayout;
      row2->setSpacing (8);
      auto * seqW = new QVBoxLayout;   // compattazione 3: Auto Seq sopra la risposta al CQ
      seq = seqW;
      seqW->addWidget (new QCheckBox {QString::fromUtf8 (l.autoSeq), more});
      auto * cq = new QComboBox {more};
      cq->addItem (QString::fromUtf8 (l.cq));
      cq->setMinimumWidth (160);
      seqW->addWidget (cq);
      row2->addLayout (seqW);
      genStd = new QPushButton {QString::fromUtf8 (l.genStd), more};
      row2->addWidget (genStd);
      for (auto const * t : {l.macros, l.log, l.erase, l.ignore})
        {
          auto * b = new QPushButton {QString::fromUtf8 (t), more};
          b->setObjectName (QString::fromUtf8 (t));
          after << b;
          row2->addWidget (b);
          if (t == l.macros)
            {
              // IC8TEM-Claude (19/12, voce 529): il CQ selettivo dopo «Macro», come nbmCqDirCreate (voce piu' larga
              // «CQ SOTA»): la scheda stretta deve starci ancora
              auto * cqd = new QComboBox {more};
              cqd->setObjectName (QStringLiteral ("nbmCqDirCombo"));
              cqd->addItems (nbm::cqdir::choices ());
              cqd->setSizeAdjustPolicy (QComboBox::AdjustToContents);
              cqd->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
              after << cqd;
              row2->addWidget (cqd);
            }
        }
      for (auto const * t : {"Clear Avg", "Echo"})   // nascosti in FT8, come ClrAvgButton e sbEchoAvg
        {
          auto * b = new QPushButton {QString::fromLatin1 (t), more};
          b->hide ();
          after << b;
          row2->addWidget (b);
        }
      row2->addStretch (1);
      moreV->addLayout (row2);
      row2b = new QHBoxLayout;
      row2b->setSpacing (8);
      row2b->addStretch (1);
      moreV->addLayout (row2b);
      auto * row3 = new QHBoxLayout;
      row3->setSpacing (14);
      for (auto const * t : {l.cq73, l.bp, l.menus}) row3->addWidget (new QCheckBox {QString::fromUtf8 (t), more});
      row3->addStretch (1);
      moreV->addLayout (row3);
      upperV->addWidget (more);
      upperV->addStretch (1);
      scroll->setWidget (upper);
      v->addWidget (scroll, 1);
      // pulsanti grandi (10 pt grassetto, larghezza dal testo come in mainwindow_nbmlayout)
      auto * big = new QHBoxLayout;
      big->setSpacing (8);
      for (auto const * t : {l.enable, l.halt, l.monitor, l.decode, l.tune, l.stop})
        {
          auto * b = new QPushButton {QString::fromUtf8 (t), root};
          QFont f = b->font ();
          f.setPointSizeF (10);
          f.setBold (true);
          b->setFont (f);
          b->setMinimumWidth (QFontMetrics {f}.horizontalAdvance (b->text ()) + 20);
          big->addWidget (b);
        }
      big->addStretch (1);
      v->addLayout (big);
      // misure da finestra mostrata (stile applicato): prima di show i pulsanti hanno le misure di serie
      root->resize (1400, 1200);
      root->show ();
      QApplication::processEvents ();
    }
    ~Card () {delete root;}

    // compattazione 4 (on) o 3, come nbmSetCardCompact: volumi sotto Tx1-Tx6 in riga, righe dei comandi a capo
    void narrow (bool on)
    {
      bool const hidden = vol->isHidden ();   // il cambio di genitore lo nasconde (come in nbmSetCardCompact)
      if (on)
        {
          infoRow->removeWidget (vol);
          volRow->setDirection (QBoxLayout::LeftToRight);
          upperV->insertWidget (upperV->indexOf (infoRowW) + 1, vol, 0);
        }
      else
        {
          upperV->removeWidget (vol);
          volRow->setDirection (QBoxLayout::TopToBottom);
          infoRow->addWidget (vol, 0, Qt::AlignTop);
        }
      vol->setVisible (!hidden);
      nbm::card::splitRow (row2, row2b, genStd, after, on);
      nbm::card::regridForm (form, on, 5);
      nbm::card::moveItem (row1, row1b, cqGroup, 0, on);
    }
    // larghezza minima vera: il riquadro che scorre si fa misurare dal contenuto (come NbmVScroll). Come
    // nbmMeasureMinWidth: prima si buttano le misure in cache di ogni widget e layout (dopo uno spostamento
    // restano quelle vecchie finche' il ciclo degli eventi non passa)
    int minWidth () const
    {
      for (auto * w : root->findChildren<QWidget *> ())
        {
          if (w->layout ())
            {
              for (auto * l : w->layout ()->findChildren<QLayout *> ()) l->invalidate ();
              w->layout ()->invalidate ();
            }
          w->updateGeometry ();
        }
      root->layout ()->invalidate ();
      root->layout ()->activate ();
      scroll->widget ()->layout ()->activate ();
      int const upper = scroll->widget ()->minimumSizeHint ().width () + 2 * scroll->frameWidth ();
      auto const m = root->layout ()->contentsMargins ();
      return std::max (root->minimumSizeHint ().width (), upper + m.left () + m.right ());
    }
    QStringList cutAt (int w)
    {
      root->resize (w, 1200);
      root->show ();
      QApplication::processEvents ();
      root->layout ()->activate ();
      QApplication::processEvents ();
      return nbm::card::clipped (root);
    }
  };
}

class TestNbmCardNarrow : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase ()
  {
    // come le altre prove della scheda: in offscreen il carattere di serie e' piu' largo di quello vero
    QApplication::setFont (QFont {QStringLiteral ("Segoe UI"), 9});
  }

  void wideCardIsTooWide_data ()
  {
    QTest::addColumn<int> ("lang");
    QTest::newRow ("it") << 0;
    QTest::newRow ("en") << 1;
  }
  void wideCardIsTooWide ()
  {
    QFETCH (int, lang);
    Card c {lang ? english : italian};
    int const w = c.minWidth ();
    QVERIFY2 (w > 800, qPrintable (QStringLiteral ("scheda com'era: %1 px").arg (w)));
    auto const cut = c.cutAt (640);
    QVERIFY2 (!cut.isEmpty (), "a 640 px qualcosa deve uscire dalla vista (difetto di partenza)");
  }

  void narrowCardFits_data ()
  {
    QTest::addColumn<int> ("lang");
    QTest::addColumn<int> ("maxW");
    QTest::newRow ("it") << 0 << 640;
    QTest::newRow ("en") << 1 << 640;
    QTest::newRow ("de") << 2 << 760;
  }
  void narrowCardFits ()
  {
    QFETCH (int, lang);
    QFETCH (int, maxW);
    Card c {lang == 0 ? italian : lang == 1 ? english : german};
    int const wide = c.minWidth ();
    c.narrow (true);
    int const w = c.minWidth ();
    qInfo ("%s: scheda %d px com'era, %d px stretta", lang == 0 ? "it" : lang == 1 ? "en" : "de", wide, w);
    QVERIFY2 (w <= maxW, qPrintable (QStringLiteral ("stretta: %1 px (massimo %2)").arg (w).arg (maxW)));
    QVERIFY2 (w < wide - 150, "deve guadagnare almeno 150 px");
    auto const cut = c.cutAt (w);
    QVERIFY2 (cut.isEmpty (), qPrintable (QStringLiteral ("tagliati a %1 px: %2").arg (w).arg (cut.join (' '))));
    // tornando larga, tutto torna dentro alla sua misura
    c.narrow (false);
    int const back = c.minWidth ();
    QCOMPARE (back, wide);
    QVERIFY (c.cutAt (back).isEmpty ());
  }

  // voce 321: MSK144, gruppo Tx CQ / Rientro CQ / SWL acceso
  void narrowCardFitsMsk_data ()
  {
    QTest::addColumn<int> ("lang");
    QTest::addColumn<int> ("maxW");
    QTest::newRow ("it") << 0 << 640;
    QTest::newRow ("en") << 1 << 640;
    QTest::newRow ("de") << 2 << 760;
  }
  void narrowCardFitsMsk ()
  {
    QFETCH (int, lang);
    QFETCH (int, maxW);
    Card ft8 {lang == 0 ? italian : lang == 1 ? english : german};
    ft8.narrow (true);
    int const wFt8 = ft8.minWidth ();
    Card c {lang == 0 ? italian : lang == 1 ? english : german, true};
    int const wide = c.minWidth ();
    // il difetto: senza mandare a capo il gruppo, la riga 1 fa piu' larga la scheda stretta che in FT8
    c.narrow (true);
    nbm::card::moveItem (c.row1b, c.row1, c.cqGroup, 0, true);   // gruppo di nuovo nella riga 1 (in fondo: la larghezza e' la stessa)
    QVERIFY (c.row1->indexOf (c.cqGroup) >= 0);
    int const before = c.minWidth ();
    QVERIFY (nbm::card::moveItem (c.row1, c.row1b, c.cqGroup, 0, true));
    int const w = c.minWidth ();
    qInfo ("%s MSK144: scheda %d px com'era, %d stretta senza il gruppo a capo, %d stretta (FT8 %d)",
           lang == 0 ? "it" : lang == 1 ? "en" : "de", wide, before, w, wFt8);
    QVERIFY2 (before > wFt8, "in MSK144 la riga 1 deve allargare la scheda stretta (difetto di partenza)");
    QVERIFY2 (w <= maxW, qPrintable (QStringLiteral ("stretta in MSK144: %1 px (massimo %2)").arg (w).arg (maxW)));
    QVERIFY2 (w <= wFt8 + 10, qPrintable (QStringLiteral ("MSK144 %1 px, FT8 %2").arg (w).arg (wFt8)));
    auto const cut = c.cutAt (w);
    QVERIFY2 (cut.isEmpty (), qPrintable (QStringLiteral ("tagliati a %1 px: %2").arg (w).arg (cut.join (' '))));
    // andata e ritorno: il gruppo torna primo nella riga 1, una seconda chiamata non sposta nulla
    QVERIFY (!nbm::card::moveItem (c.row1, c.row1b, c.cqGroup, 0, true));
    c.narrow (false);
    QCOMPARE (c.row1->indexOf (c.cqGroup), 0);
    QCOMPARE (c.cqGroup->parent (), static_cast<QObject *> (c.row1));
    QCOMPARE (c.row1b->count (), 1);
    QVERIFY (!nbm::card::moveItem (c.row1, c.row1b, c.cqGroup, 0, false));
    QCOMPARE (c.minWidth (), wide);
  }

  // voce 322: misure vecchie e banda a tutta altezza con la finestra bassa
  void staleMeasureAndLowWindow ()
  {
    QVERIFY (nbm::card::staleMeasure (816, 986, -1));    // MSHV in MSK144: riga dei comandi cresciuta dopo la misura
    QVERIFY (!nbm::card::staleMeasure (816, 986, 986));  // gia' rimisurata con lo stesso minimo: niente giri a vuoto
    QVERIFY (nbm::card::staleMeasure (816, 990, 986));   // il minimo e' cambiato ancora
    QVERIFY (!nbm::card::staleMeasure (858, 860, -1));   // 4 px di tolleranza
    QVERIFY (!nbm::card::staleMeasure (858, 700, -1));   // piu' stretta: le misure bastano
    QVERIFY (!nbm::card::staleMeasure (0, 900, -1));     // mai misurata
    QVERIFY (nbm::card::lowWindowBandFirst (true, true, false, 768));
    QVERIFY (nbm::card::lowWindowBandFirst (true, true, true, 900));    // schermo basso
    QVERIFY (!nbm::card::lowWindowBandFirst (true, true, false, 1000));  // finestra alta: come prima
    QVERIFY (!nbm::card::lowWindowBandFirst (false, true, false, 768)); // scelta dal menu: resta quella
    QVERIFY (!nbm::card::lowWindowBandFirst (true, false, false, 768)); // compatta, JTDX, WSPR, MSHV coi comandi a destra di Tx1-Tx6
    // voce 323: la MSHV con la finestra bassa diventa Automatica (banda a tutta altezza sotto lo spettro); alta resta classica
    QVERIFY (nbm::card::lowWindowBandFirst (true, true, false, 740));    // 1024x768 meno la barra delle applicazioni
    QVERIFY (!nbm::card::lowWindowBandFirst (true, true, false, 984));   // 1280x1024: classica disegnata da IC8TEM
  }

  // voce 322: un minimo fisso piu' piccolo di quello delle scritte (DX_controls_widget, 154 px nel .ui) fa schiacciare i
  // pulsanti quando la colonna si stringe; senza il minimo fisso conta quello vero e nulla si taglia
  // IC8TEM-Claude (19/12, voce 523): volumi nella colonna Stato solo se ci stanno, con 12 px di margine per entrare
  void volumesInAsideWithMargin ()
  {
    QVERIFY (nbm::card::volumesInAside (true, false, 265, 245));    // IW2DNI 1346x975: ~265 px liberi, scheda ~245
    QVERIFY (!nbm::card::volumesInAside (true, false, 271, 260));   // ci starebbe, ma senza margine non entra
    QVERIFY (nbm::card::volumesInAside (true, true, 270, 260));     // gia' dentro: resta
    QVERIFY (nbm::card::volumesInAside (true, true, 260, 260));
    QVERIFY (!nbm::card::volumesInAside (true, true, 259, 260));    // non ci sta piu': tornano nella scheda dei comandi
    QVERIFY (!nbm::card::volumesInAside (false, true, 900, 260));   // colonna piegata, staccata, altre viste
    QVERIFY (!nbm::card::volumesInAside (true, false, 900, 0));     // misura non ancora fatta
  }

  void fixedMinimumSqueezesButtons ()
  {
    QWidget w;
    auto * row = new QHBoxLayout {&w};
    row->setContentsMargins (0, 0, 0, 0);
    auto * dx = new QWidget {&w};
    auto * g = new QGridLayout {dx};
    g->setContentsMargins (0, 0, 0, 0);
    auto * call = new QPushButton {QStringLiteral ("DX-Rufzeichen"), dx};
    call->setObjectName (QStringLiteral ("DX_Call_Button"));
    call->setMinimumWidth (0);
    g->addWidget (call, 0, 0);
    auto * look = new QPushButton {QStringLiteral ("Nachschlagen"), dx};
    auto * add = new QPushButton {QStringLiteral ("Hinzufügen"), dx};
    add->setObjectName (QStringLiteral ("addButton"));
    for (auto * b : {look, add})
      {
        b->ensurePolished ();
        b->setMinimumWidth (b->minimumSizeHint ().width ());
        b->setSizePolicy (QSizePolicy::Ignored, b->sizePolicy ().verticalPolicy ());
      }
    g->addWidget (look, 1, 0);
    g->addWidget (add, 1, 1);
    row->addWidget (dx);
    row->addWidget (new QLineEdit {&w}, 1);
    int const real = dx->minimumSizeHint ().width ();
    dx->setMinimumWidth (real / 2);   // come i 154 px del .ui
    w.show ();
    w.layout ()->activate ();
    w.resize (dx->minimumWidth () + 60, 200);
    QApplication::processEvents ();
    auto const cut = nbm::card::clipped (&w);
    QVERIFY2 (!cut.isEmpty (), "con il minimo fisso qualcosa deve risultare tagliato");
    dx->setMinimumWidth (0);   // la correzione
    w.layout ()->invalidate ();
    w.layout ()->activate ();
    w.resize (w.minimumSizeHint ().width (), 200);
    QApplication::processEvents ();
    auto const after = nbm::card::clipped (&w);
    QVERIFY2 (after.isEmpty (), qPrintable (after.join (' ')));
  }

  void roundTripKeepsOrder ()
  {
    Card c {italian};
    QList<QWidget *> before;
    for (int i = 0; i < c.row2->count (); ++i)
      if (auto * w = c.row2->itemAt (i)->widget ()) before << w;
    c.narrow (true);
    // in FT8: Tx e le frecce sopra, Rx e Rapporto sotto
    int r = -1, col = -1, rs = 0, cs = 0;
    c.form->getItemPosition (c.form->indexOf (c.formOrder[0]), &r, &col, &rs, &cs);
    QCOMPARE (r, 0);
    c.form->getItemPosition (c.form->indexOf (c.formOrder[2]), &r, &col, &rs, &cs);
    QCOMPARE (r, 0);
    QCOMPARE (col, 1);   // subito dopo «Tx»: il sottomodo nascosto va in fondo alla riga, niente buco
    c.form->getItemPosition (c.form->indexOf (c.formOrder[5]), &r, &col, &rs, &cs);
    QCOMPARE (r, 1);
    QCOMPARE (col, 0);
    c.form->getItemPosition (c.form->indexOf (c.formOrder[6]), &r, &col, &rs, &cs);
    QCOMPARE (r, 1);
    QCOMPARE (col, 1);
    for (auto * w : c.after) QVERIFY (c.row2b->indexOf (w) >= 0);
    QCOMPARE (c.row2b->indexOf (c.after.first ()), 0);
    // una seconda chiamata non sposta nulla
    QVERIFY (!nbm::card::splitRow (c.row2, c.row2b, c.genStd, c.after, true));
    QVERIFY (!nbm::card::regridForm (c.form, true, 5));
    c.narrow (false);
    QList<QWidget *> again;
    for (int i = 0; i < c.row2->count (); ++i)
      if (auto * w = c.row2->itemAt (i)->widget ()) again << w;
    QCOMPARE (again, before);
    QCOMPARE (c.row2b->count (), 1);   // resta solo il riempitivo
    for (int k = 0; k < c.formOrder.size (); ++k)
      {
        c.form->getItemPosition (c.form->indexOf (c.formOrder[k]), &r, &col, &rs, &cs);
        QCOMPARE (r, 0);
        QCOMPARE (col, k);
      }
    QVERIFY (!nbm::card::splitRow (c.row2, c.row2b, c.genStd, c.after, false));
    QVERIFY (!nbm::card::regridForm (c.form, false, 5));
  }

  void borrowedWidgetStaysAndOrderIsRestored ()
  {
    Card c {italian};
    // voce 529: dopo Macro ora c'e' il CQ selettivo, Log QSO si cerca per nome
    QWidget * log = nullptr;
    for (auto * w : c.after) if (w->objectName () == QString::fromUtf8 (italian.log)) log = w;
    QVERIFY (log);
    // prestato (come fa la vista compatta): fuori dalle due righe
    c.row2->removeWidget (log);
    c.narrow (true);
    QCOMPARE (c.row2b->indexOf (log), -1);
    QCOMPARE (c.row2->indexOf (log), -1);
    // restituito al posto sbagliato (in fondo alla seconda riga)
    c.row2b->insertWidget (nbm::card::beforeTrailingStretch (c.row2b), log);
    QVERIFY (nbm::card::splitRow (c.row2, c.row2b, c.genStd, c.after, true));
    QCOMPARE (c.row2b->indexOf (log), 2);   // dopo Macro e CQ selettivo, come prima
    c.narrow (false);
    QCOMPARE (c.row2->indexOf (log), c.row2->indexOf (c.genStd) + 3);
  }

  void clippedSeesSqueezedAndHidden ()
  {
    QWidget w;
    auto * l = new QHBoxLayout {&w};
    auto * ok = new QPushButton {QStringLiteral ("Abilita TX"), &w};
    ok->setObjectName (QStringLiteral ("intero"));
    auto * calls = new QLabel {QStringLiteral ("IK0NHT IZ8XYZ DL5EAG OH5K 9A1AA EA8ZZ RR73 -12 -08"), &w};
    calls->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Preferred);   // come la riga «chi mi chiama»
    calls->setObjectName (QStringLiteral ("tagliataApposta"));
    l->addWidget (calls);
    auto * squeezed = new QPushButton {QStringLiteral ("Genera messaggi standard"), &w};
    squeezed->setObjectName (QStringLiteral ("schiacciato"));
    squeezed->setFixedWidth (40);
    squeezed->setMinimumWidth (0);
    l->addWidget (ok);
    l->addWidget (squeezed);
    auto * sa = new QScrollArea {&w};
    sa->setFixedWidth (120);
    auto * inner = new QWidget;
    auto * il = new QHBoxLayout {inner};
    auto * far = new QPushButton {QStringLiteral ("Ignora"), inner};
    far->setObjectName (QStringLiteral ("fuoriVista"));
    il->addSpacing (300);
    il->addWidget (far);
    sa->setWidget (inner);
    l->addWidget (sa);
    w.show ();
    QApplication::processEvents ();
    auto const cut = nbm::card::clipped (&w);
    QVERIFY2 (cut.join (' ').contains (QStringLiteral ("schiacciato(")), qPrintable (cut.join (' ')));
    QVERIFY2 (cut.join (' ').contains (QStringLiteral ("fuoriVista(vede")), qPrintable (cut.join (' ')));
    QVERIFY2 (!cut.join (' ').contains (QStringLiteral ("intero(")), qPrintable (cut.join (' ')));   // «Abilita TX» intero
    QVERIFY2 (!cut.join (' ').contains (QStringLiteral ("tagliataApposta(")), qPrintable (cut.join (' ')));
  }
};

QTEST_MAIN (TestNbmCardNarrow)
#include "test_nbm_card_narrow.moc"
