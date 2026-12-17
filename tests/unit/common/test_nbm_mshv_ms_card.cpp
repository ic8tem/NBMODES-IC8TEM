// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 95): scheda dei comandi compatta della vista MSHV nei modi meteor scatter
// (widgets/NbmMshvMsCard.hpp). Una scheda finta con la stessa forma di quella vera: riga [DX | Tx1-Tx6 | strumento],
// sotto i comandi su tre righe.
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTest>
#include <QVBoxLayout>

#include "widgets/NbmMshvMsCard.hpp"

namespace
{
  struct FakeCard
  {
    QWidget card;
    QVBoxLayout * upper {nullptr};
    QHBoxLayout * row {nullptr};
    QWidget * rowW {nullptr};
    QWidget * dx {nullptr};
    QLabel * rig {nullptr};
    QLabel * ftol {nullptr};
    QWidget * stack {nullptr};
    QWidget * meter {nullptr};
    QWidget * commands {nullptr};
    QHBoxLayout * row2 {nullptr};
    QHBoxLayout * row3 {nullptr};
    QPushButton * gen {nullptr};
    QList<QLineEdit *> tx;
    nbm::MshvMsCard c;

    FakeCard ()
    {
      upper = new QVBoxLayout {&card};
      rowW = new QWidget {&card};
      row = new QHBoxLayout {rowW};
      dx = new QWidget {rowW};
      auto * dxl = new QVBoxLayout {dx};
      rig = new QLabel {QStringLiteral ("DX Lab Suite Commander"), dx};
      dxl->addWidget (rig);
      dxl->addWidget (new QLineEdit {QStringLiteral ("SM7WW"), dx});
      dxl->addWidget (new QLineEdit {QStringLiteral ("JO65"), dx});
      dxl->addWidget (new QPushButton {QStringLiteral ("Ricerca"), dx});
      stack = new QWidget {rowW};
      auto * g = new QGridLayout {stack};
      for (int i = 0; i < 6; ++i)
        {
          auto * e = new QLineEdit {QStringLiteral ("SM7WW IC8FAX R-03"), stack};
          e->setMinimumWidth (90);
          g->addWidget (new QPushButton {QStringLiteral ("Tx%1").arg (i + 1), stack}, i / 2, (i % 2) * 2);
          g->addWidget (e, i / 2, (i % 2) * 2 + 1);
          tx << e;
        }
      meter = new QWidget {rowW};
      row->addWidget (dx, 0);
      row->addWidget (stack, 1, Qt::AlignTop);
      row->addWidget (meter, 0);
      upper->addWidget (rowW, 0);
      commands = new QWidget {&card};
      auto * cv = new QVBoxLayout {commands};
      auto * row1 = new QHBoxLayout;
      ftol = new QLabel {QStringLiteral ("F Tol"), commands};
      ftol->setMinimumWidth (130);   // allineata in colonna con «Deriva massima»
      row1->addWidget (ftol);
      row1->addWidget (new QSpinBox {commands});
      for (auto const& t : {QStringLiteral ("Rx"), QStringLiteral ("Rapporto"), QStringLiteral ("T/R")})
        {
          row1->addWidget (new QLabel {t, commands});
          row1->addWidget (new QSpinBox {commands});
        }
      row2 = new QHBoxLayout;
      row2->addWidget (new QCheckBox {QStringLiteral ("Auto Seq"), commands});
      gen = new QPushButton {QStringLiteral ("Genera messaggi standard"), commands};
      row2->addWidget (gen);
      row2->addWidget (new QPushButton {QStringLiteral ("Log QSO"), commands});
      row2->addStretch (1);
      row3 = new QHBoxLayout;
      row3->addWidget (new QCheckBox {QStringLiteral ("BP"), commands});
      row3->addWidget (new QCheckBox {QStringLiteral ("Menu"), commands});
      row3->addStretch (1);
      cv->addLayout (row1);
      cv->addLayout (row2);
      cv->addLayout (row3);
      upper->addWidget (commands, 0);
      upper->addStretch (1);

      c.row = row;
      c.stack = stack;
      c.upper = upper;
      c.commands = commands;
      c.row2 = row2;
      c.row3 = row3;
      c.moveDown = gen;
      for (auto * e : tx) c.fields << e;
      c.hide << rig;
      c.loose << ftol;
      card.show ();
    }
  };
}

class MshvMsCardTest : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void wantSideHasHysteresis ()
  {
    // fuori dai modi MS o dalla vista MSHV mai
    QVERIFY (!nbm::mshvMsWantSide (false, false, 2000, 1000));
    QVERIFY (!nbm::mshvMsWantSide (false, true, 2000, 1000));
    // misura non ancora fatta: si prova
    QVERIFY (nbm::mshvMsWantSide (true, false, 500, 0));
    // per entrare 24 px di margine, per restare no
    QVERIFY (!nbm::mshvMsWantSide (true, false, 1010, 1000));
    QVERIFY (nbm::mshvMsWantSide (true, false, 1024, 1000));
    QVERIFY (nbm::mshvMsWantSide (true, true, 1000, 1000));
    QVERIFY (!nbm::mshvMsWantSide (true, true, 999, 1000));
  }

  // voce 415 (IC8FAX): la misura bassa si corregge col minimo vero della forma in uso
  void sideNeedAddsWhatTheMeasureMissed ()
  {
    // registro di IC8FAX: misurata 1492, minimo vero 1661, 1553 px disponibili: non entrano
    int const need = nbm::mshvMsSideNeed (1492, 1492, 1661);
    QCOMPARE (need, 1661);
    QVERIFY (!nbm::mshvMsWantSide (true, true, 1553, need));
    QVERIFY (!nbm::mshvMsWantSide (true, false, 1553, need));
    // la forma in uso non e' la piu' stretta: si aggiunge solo la differenza
    QCOMPARE (nbm::mshvMsSideNeed (1400, 1492, 1661), 1569);
    // misura giusta o minimo piu' basso: resta la misura
    QCOMPARE (nbm::mshvMsSideNeed (1492, 1492, 1492), 1492);
    QCOMPARE (nbm::mshvMsSideNeed (1492, 1492, 1400), 1492);
    // forma in uso non misurata (scheda che scorre) o misura non fatta: niente correzione
    QCOMPARE (nbm::mshvMsSideNeed (1492, 0, 1661), 1492);
    QCOMPARE (nbm::mshvMsSideNeed (0, 1492, 1661), 0);
  }

  void msPanelsGrowWithTheWindow ()
  {
    QCOMPARE (nbm::mshvMsPanelHeight (768), 112);   // 1366x768: come prima
    QCOMPARE (nbm::mshvMsPanelHeight (900), 112);
    QCOMPARE (nbm::mshvMsPanelHeight (1000), 129);  // IC8FAX, finestra di circa 1600x1000
    QCOMPARE (nbm::mshvMsPanelHeight (1080), 144);
    QCOMPARE (nbm::mshvMsPanelHeight (1440), 144);  // mai oltre: il resto va alle decodifiche
    for (int h = 700; h < 1200; h += 10)
      QVERIFY (nbm::mshvMsPanelHeight (h) <= nbm::mshvMsPanelHeight (h + 10));
  }

  void txFieldFitsATypicalMsMessage ()
  {
    QLineEdit e;
    int const w = nbm::mshvMsTxFieldWidth (&e);
    QVERIFY (w >= QFontMetrics {e.font ()}.horizontalAdvance (QStringLiteral ("SM7WW IC8FAX R-03")) + 24);
    // molto piu' stretto di un campo lungo tutta la riga (circa 580 px nella foto di IC8FAX)
    QVERIFY (w < 400);
  }

  void commandsGoBesideTxAndCardGetsLower ()
  {
    FakeCard f;
    QApplication::processEvents ();
    int const hBefore = f.card.sizeHint ().height ();
    int const fieldW = 170;
    nbm::setMshvMsSide (f.c, true, fieldW);
    QApplication::processEvents ();
    QVERIFY (f.c.side);
    // i comandi stanno nella riga, subito dopo Tx1-Tx6, e si vedono
    QCOMPARE (f.row->indexOf (f.commands), f.row->indexOf (f.stack) + 1);
    QCOMPARE (f.upper->indexOf (f.commands), -1);
    QVERIFY (f.commands->isVisible ());
    QCOMPARE (f.row->stretch (f.row->indexOf (f.stack)), 0);
    // Genera messaggi standard in testa all'ultima riga dei comandi
    QCOMPARE (f.row3->indexOf (f.gen), 0);
    QCOMPARE (f.row2->indexOf (f.gen), -1);
    // Tx1-Tx6 stretti, il doppione della radio nascosto
    for (auto * e : f.tx)
      {
        QCOMPARE (e->minimumWidth (), fieldW);
        QCOMPARE (e->maximumWidth (), fieldW);
      }
    QVERIFY (f.rig->isHidden ());
    QCOMPARE (f.ftol->minimumWidth (), 0);   // niente buco dopo «F Tol»
    // la scheda e' piu' bassa: i comandi non hanno piu' righe proprie sotto
    QVERIFY2 (f.card.sizeHint ().height () < hBefore,
              qPrintable (QStringLiteral ("prima %1, dopo %2").arg (hBefore).arg (f.card.sizeHint ().height ())));
    // una seconda chiamata non cambia niente
    nbm::setMshvMsSide (f.c, true, fieldW);
    QCOMPARE (f.row3->indexOf (f.gen), 0);
  }

  void everythingGoesBack ()
  {
    FakeCard f;
    QApplication::processEvents ();
    int const hBefore = f.card.sizeHint ().height ();
    int const upperAt = f.upper->indexOf (f.commands);
    int const row2At = f.row2->indexOf (f.gen);
    nbm::setMshvMsSide (f.c, true, 170);
    nbm::setMshvMsSide (f.c, false, 0);
    QApplication::processEvents ();
    QVERIFY (!f.c.side);
    QCOMPARE (f.upper->indexOf (f.commands), upperAt);
    QCOMPARE (f.row->indexOf (f.commands), -1);
    QVERIFY (f.commands->isVisible ());
    QCOMPARE (f.row->stretch (f.row->indexOf (f.stack)), 1);
    QCOMPARE (f.row2->indexOf (f.gen), row2At);
    QCOMPARE (f.row3->indexOf (f.gen), -1);
    for (auto * e : f.tx)
      {
        QCOMPARE (e->minimumWidth (), 90);
        QCOMPARE (e->maximumWidth (), QWIDGETSIZE_MAX);
      }
    QVERIFY (!f.rig->isHidden ());
    QCOMPARE (f.ftol->minimumWidth (), 130);
    QCOMPARE (f.card.sizeHint ().height (), hBefore);
  }

  void hiddenStaysHidden ()
  {
    // un doppione gia' nascosto (per esempio nessuna radio) resta nascosto uscendo
    FakeCard f;
    f.rig->hide ();
    nbm::setMshvMsSide (f.c, true, 170);
    nbm::setMshvMsSide (f.c, false, 0);
    QVERIFY (f.rig->isHidden ());
  }
};

QTEST_MAIN (MshvMsCardTest)
#include "test_nbm_mshv_ms_card.moc"
