// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 98): Tx1-Tx6 nella disposizione JTDX a 900 px di altezza (widgets/NbmTxRowsFit.hpp).
// Ricostruisce la colonna destra della vista JTDX a 1440x900 (comandi in alto, filtri, Frequenza RX che prende il
// resto, sotto la scheda dei messaggi con sei righe Tx n / pallino / messaggio) e prova che:
//  - col massimo lasciato dalla vista compatta (tre righe) le sei righe vengono schiacciate: e' il difetto della
//    1.6.0 visto da IZ7NLJ (passaggio compatta -> JTDX);
//  - con fitColumn ogni riga e' alta almeno quanto il minimo del suo campo (leggibile), anche con carattere grande
//    e anche a 768 px; quello che manca lo cede Frequenza RX;
//  - uscendo (unfitColumn + capTabs a tre righe) tornano il minimo e il massimo della vista compatta.
#include <QtTest>
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QTabBar>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>

#include "widgets/NbmTxRowsFit.hpp"

namespace
{
  // colonna destra della vista JTDX, abbastanza fedele per le altezze
  struct JtdxColumn
  {
    QWidget root;
    QWidget * top {nullptr};
    QTextEdit * rx {nullptr};
    QTabWidget * tabs {nullptr};
    QGridLayout * grid {nullptr};
    QLineEdit * tx[6] {};
    QPushButton * txb[6] {};

    explicit JtdxColumn (int pointSize)
    {
      QFont f = root.font ();
      f.setPointSize (pointSize);
      root.setFont (f);
      auto * v = new QVBoxLayout {&root};
      v->setContentsMargins (4, 6, 4, 6);
      v->setSpacing (8);
      // testata della finestra, barra in alto, comandi (5 righe) e filtri (3 righe): altezza fissa
      top = new QWidget {&root};
      auto * tl = new QVBoxLayout {top};
      tl->setContentsMargins (0, 0, 0, 0);
      tl->setSpacing (3);
      for (int i = 0; i < 8; ++i) tl->addWidget (new QPushButton {QStringLiteral ("riga %1").arg (i), top});
      auto * banner = new QWidget {top};
      banner->setFixedHeight (110);   // titolo NBMODES-IC8TEM e menu
      tl->insertWidget (0, banner);
      v->addWidget (top, 0);
      // Frequenza RX: almeno tre righe, prende lo spazio che avanza
      rx = new QTextEdit {&root};
      rx->setMinimumHeight (3 * rx->fontMetrics ().lineSpacing () + 12);
      QSizePolicy p {rx->sizePolicy ()};
      p.setVerticalPolicy (QSizePolicy::Ignored);
      rx->setSizePolicy (p);
      v->addWidget (rx, 1);
      // riga «Genera messaggi standard»
      v->addWidget (new QPushButton {QStringLiteral ("Genera messaggi standard"), &root}, 0);
      // scheda dei messaggi (barra delle schede nascosta come in NBMODES)
      tabs = new QTabWidget {&root};
      tabs->tabBar ()->hide ();
      tabs->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);
      auto * page = new QWidget;
      page->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);
      grid = new QGridLayout {page};
      grid->setVerticalSpacing (3);
      for (int i = 0; i < 6; ++i)
        {
          tx[i] = new QLineEdit {QStringLiteral ("K9STL IZ7NLJ JN81"), page};
          txb[i] = new QPushButton {QStringLiteral ("Tx %1").arg (i + 1), page};
          grid->addWidget (tx[i], i, 0);
          grid->addWidget (new QRadioButton {page}, i, 1);
          grid->addWidget (txb[i], i, 2);
        }
      grid->setColumnStretch (0, 1);
      tabs->addTab (page, QStringLiteral ("Messaggi"));
      tabs->addTab (new QWidget, QStringLiteral ("Coda Fox"));
      v->addWidget (tabs, 0);
      v->addSpacing (30);   // barra di stato
    }

    void show (int w, int h)
    {
      root.resize (w, h);
      root.show ();
      QVERIFY (QTest::qWaitForWindowExposed (&root));
      root.layout ()->activate ();
      QCoreApplication::processEvents ();
    }

    // riga piu' bassa fra le sei, e quanto le manca per essere leggibile (minimo del campo)
    int worstShortfall () const
    {
      int worst = 0;
      for (int i = 0; i < 6; ++i)
        {
          int const need = std::max (tx[i]->minimumSizeHint ().height (), tx[i]->fontMetrics ().height () + 4);
          worst = std::max (worst, need - tx[i]->height ());
        }
      return worst;
    }
  };
}

class TestNbmJtdxTxRows : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void pageHeightSameAs160 ()
  {
    // stessi numeri di nbmCapTxTabs della 1.6.0
    QCOMPARE (nbm::txrows::pageHeight (24, 3), 3 * 24 + 2 * 6 + 8);
    QCOMPARE (nbm::txrows::pageHeight (24, 6), 6 * 24 + 5 * 6 + 8);
  }

  // il difetto della 1.6.0: massimo di tre righe (lasciato dalla vista compatta) con sei righe in colonna
  void compactCapSquashesSixRows ()
  {
    JtdxColumn c {9};
    nbm::txrows::capTabs (c.tabs, c.tx[0], c.txb[0], false);
    c.show (420, 900);
    QVERIFY2 (c.worstShortfall () > 4, "con il massimo di tre righe le sei righe dovrebbero risultare schiacciate");
  }

  void jtdxRowsReadable_data ()
  {
    QTest::addColumn<int> ("pointSize");
    QTest::addColumn<int> ("height");
    QTest::addColumn<bool> ("fromCompact");
    QTest::addColumn<bool> ("narrowRows");
    for (int pt : {8, 9, 11, 14})
      for (int h : {900, 768, 1080})
        for (bool fromCompact : {true, false})
          for (bool narrow : {true, false})
            if (!(pt == 14 && h == 768))   // carattere 14 a 768 px: nemmeno la colonna finta (8 righe fisse) ci sta
            QTest::newRow (qPrintable (QStringLiteral ("%1pt-%2-%3-%4").arg (pt).arg (h).arg (fromCompact ? "da-compatta" : "diretta")
                                         .arg (narrow ? "righe-strette" : "righe-1.6.0")))
              << pt << h << fromCompact << narrow;
  }

  void jtdxRowsReadable ()
  {
    QFETCH (int, pointSize);
    QFETCH (int, height);
    QFETCH (bool, fromCompact);
    QFETCH (bool, narrowRows);
    JtdxColumn c {pointSize};
    // da compatta: la vista compatta aveva lasciato il massimo di tre righe; diretta: quello della colonna
    nbm::txrows::capTabs (c.tabs, c.tx[0], c.txb[0], !fromCompact);
    int const tabsMin = c.tabs->minimumHeight ();
    // come la vista JTDX: righe alte quanto il campo di testo e pulsanti Tx n limitati a quella (o la riga della 1.6.0)
    int const row = narrowRows ? nbm::txrows::compactRowHeight (c.tx[0]) : nbm::txrows::rowHeight (c.tx[0], c.txb[0]);
    if (narrowRows) for (auto * b : c.txb) b->setMaximumHeight (row);
    nbm::txrows::fitColumn (c.tabs, c.grid, row);
    c.show (420, height);
    QVERIFY2 (c.worstShortfall () <= 0,
              qPrintable (QStringLiteral ("riga Tx alta %1 px, ne servono almeno %2")
                            .arg (c.tx[5]->height ()).arg (c.tx[5]->minimumSizeHint ().height ())));
    // righe tutte uguali e una sotto l'altra, senza sovrapporsi
    for (int i = 1; i < 6; ++i)
      {
        QCOMPARE (c.tx[i]->height (), c.tx[0]->height ());
        QVERIFY (c.tx[i]->geometry ().top () > c.tx[i - 1]->geometry ().bottom ());
      }
    // la sesta riga dentro la scheda (non tagliata dal bordo)
    QVERIFY (c.tx[5]->mapTo (c.tabs, QPoint {0, c.tx[5]->height ()}).y () <= c.tabs->height ());
    // Frequenza RX ha ceduto lo spazio ma resta con le sue tre righe
    QVERIFY (c.rx->height () >= c.rx->minimumHeight ());

    // pulsanti Tx n interi: la scritta ci sta in altezza (anche col limite della riga stretta)
    for (auto * b : c.txb)
      QVERIFY2 (b->height () >= b->fontMetrics ().height () + 2,
                qPrintable (QStringLiteral ("pulsante alto %1 px, scritta %2 px").arg (b->height ()).arg (b->fontMetrics ().height ())));
    // uscendo dalla vista: minimi via, massimo di nuovo a tre righe (vista compatta)
    nbm::txrows::unfitColumn (c.tabs, c.grid, tabsMin);
    nbm::txrows::capTabs (c.tabs, c.tx[0], c.txb[0], false);
    QCOMPARE (c.tabs->minimumHeight (), tabsMin);
    QCOMPARE (c.tabs->maximumHeight (), nbm::txrows::pageHeight (nbm::txrows::rowHeight (c.tx[0], c.txb[0]), 3));
    for (int r = 0; r < 6; ++r) QCOMPARE (c.grid->rowMinimumHeight (r), 0);
  }

  // altre pagine (Coda Fox): nessun massimo, anche in JTDX
  void otherPagesUncapped ()
  {
    JtdxColumn c {9};
    c.tabs->setCurrentIndex (1);
    nbm::txrows::capTabs (c.tabs, c.tx[0], c.txb[0], false);
    QCOMPARE (c.tabs->maximumHeight (), QWIDGETSIZE_MAX);
  }
};

QTEST_MAIN (TestNbmJtdxTxRows)
#include "test_nbm_jtdx_tx_rows.moc"
