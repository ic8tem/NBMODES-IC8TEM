// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 528, IC8TEM per IK5AEQ, scelta «Variante A»): conti della vista «1024» essenziale FT8
// (widgets/NbmView1024.hpp). Numeri del bozzetto A (docs/bozzetti/V528-1024-proposta.html?v=A): a 1024x706 almeno
// 39 righe in Attivita' di banda e 26 in Frequenza RX; Tx1-Tx6 in colonna finche' Frequenza RX tiene le sue righe.
#include <QtTest>
#include <set>
#include <utility>

#include "widgets/NbmView1024.hpp"

namespace v = nbm::v1024;

class TestNbmView1024 : public QObject
{
  Q_OBJECT

private:
  static v::ColumnIn bozzettoA (int colH)
  {
    v::ColumnIn in;
    in.colH = colH;
    in.headH = 20;
    in.dxH = 22;
    in.txRowH = 19;
    in.txGap = 3;
    in.btnH = 44;
    in.gap = 6;
    in.rowPx = 15.86;
    return in;
  }

private Q_SLOTS:
  // passo di riga misurato sulla compatta di oggi (foto v528-oggi-compatta-1024x768.png, 38 righe da y=111 a y=699)
  void rowsOfTheSketch ()
  {
    QCOMPARE (v::rowsIn (664 - 20, 15.86), 39);   // Attivita' di banda del bozzetto A
    QCOMPARE (v::rowsIn (456 - 20, 15.86), 26);   // Frequenza RX del bozzetto A
    QCOMPARE (v::rowsIn (608 - 20, 15.86), 36);   // bozzetto C
    QCOMPARE (v::rowsIn (0, 15.86), 0);
    QCOMPARE (v::rowsIn (10, 15.86), 0);
    QCOMPARE (v::rowsIn (500, 0.), 0);
  }

  // l'altezza calcolata per n righe ne contiene davvero n, e un pixel in meno ne perde una
  void textHeightRoundTrip ()
  {
    for (double row : {13.0, 15.86, 16.0, 18.5})
      for (int n = 1; n <= 60; ++n)
        {
          int const h = v::textHeightFor (n, row);
          QCOMPARE (v::rowsIn (h, row), n);
          QVERIFY (v::rowsIn (h - 1, row) == n - 1);
        }
  }

  // a 1024x706 la colonna destra e' alta come Attivita' di banda (664 px): Tx in colonna e 26 righe in Frequenza RX
  void column1024 ()
  {
    auto const c = v::column (bozzettoA (664));
    QVERIFY (c.txColumn);
    QCOMPARE (c.txH, 6 * 19 + 5 * 3);
    QVERIFY2 (c.rxRows >= 26, qPrintable (QString::number (c.rxRows)));
  }

  // finestra bassa: Tx1-Tx6 tornano nella griglia 2x3 e Frequenza RX non scende sotto il minimo
  void shortWindowGoesToGrid ()
  {
    auto const c = v::column (bozzettoA (330));
    QVERIFY (!c.txColumn);
    QCOMPARE (c.txH, 3 * 19 + 2 * 3);
    QVERIFY (c.rxRows >= 8);
  }

  // niente avanti e indietro: all'altezza esatta del minimo chi e' in griglia ci resta, chi e' in colonna pure
  void hysteresis ()
  {
    // altezza a cui la colonna da' esattamente 8 righe
    int colH = 200;
    while (v::column (bozzettoA (colH)).txColumn == false || v::column (bozzettoA (colH)).rxRows != 8) ++colH;
    auto in = bozzettoA (colH);
    in.wasColumn = true;
    QVERIFY (v::column (in).txColumn);
    in.wasColumn = false;
    QVERIFY (!v::column (in).txColumn);
    // con una riga in piu' torna in colonna
    int up = colH;
    in.wasColumn = false;
    while (!v::column ((in.colH = up, in)).txColumn) ++up;
    QVERIFY (up > colH);
    QVERIFY (v::column (in).rxRows >= 9);
  }

  // la colonna non da' mai altezze negative, anche a finestra minuscola
  void neverNegative ()
  {
    for (int h = 0; h <= 900; h += 7)
      {
        auto const c = v::column (bozzettoA (h));
        QVERIFY (c.rxH >= 0);
        QVERIFY (c.rxRows >= 0);
      }
  }

  // voce 562: colonna destra larga quanto una riga intera di Frequenza RX, senza togliere le sue righe ad Attivita' di banda
  void rxColumnWidth ()
  {
    QCOMPARE (v::rxColumnWidth (1006, 8., 316), 47 * 8 + 28);           // 1024 px, Courier New 10
    QVERIFY (1006 - v::rxColumnWidth (1006, 8., 316) >= 57 * 8 + 28);
    QCOMPARE (v::rxColumnWidth (800, 8., 316), 800 - (57 * 8 + 28));    // 125%: cede la colonna destra...
    QCOMPARE (v::rxColumnWidth (700, 8., 316), 316);                    // ...ma non sotto Tx1-Tx6 e pulsanti interi
    QCOMPARE (v::rxColumnWidth (1280, 8., 316), 47 * 8 + 28);           // fino a 1280 px: il resto alla banda
    QCOMPARE (v::rxColumnWidth (1920, 8., 316), (47 * 8 + 28) * 3 / 2); // voce 583, finestra larga: cresce in proporzione
    QCOMPARE (v::rxColumnWidth (0, 8., 316), 316);
    QCOMPARE (v::rxColumnWidth (1006, 0., 316), 316);
  }

  // voce 562: la finestra torna all'altezza di prima, mai sotto il minimo ne' oltre lo schermo
  void keepHeight ()
  {
    QCOMPARE (v::keepHeight (756, 705, 515, 705), 705);
    QCOMPARE (v::keepHeight (705, 705, 515, 705), 0);    // gia' a posto
    QCOMPARE (v::keepHeight (931, 705, 740, 705), 740);  // il minimo della vista vince
    QCOMPARE (v::keepHeight (900, 0, 515, 705), 705);    // avvio: solo dentro lo schermo
    QCOMPARE (v::keepHeight (600, 0, 515, 705), 0);
    QCOMPARE (v::keepHeight (650, 705, 515, 705), 0);    // piu' bassa di prima: non si alza
    QCOMPARE (v::keepHeight (900, 850, 515, 0), 850);    // schermo ignoto
  }

  void commandsHeight ()
  {
    // 1024x705: ci sta tutto; 125% (colonna 480): quello che resta sopra 5 righe di Frequenza RX; colonna minuscola: niente
    QCOMPARE (v::commandsHeight (205, 631, 26, 240, 15.86), 205);
    QCOMPARE (v::commandsHeight (205, 480, 26, 200, 15.86), 480 - 26 - 200 - v::textHeightFor (v::kCommandsRxRows, 15.86));
    QCOMPARE (v::commandsHeight (205, 200, 26, 240, 15.86), 0);
  }

  // ogni Tx ha il suo posto, nessuna cella usata due volte, nelle due forme
  void txCellsUnique ()
  {
    for (bool colForm : {true, false})
      {
        std::set<std::pair<int, int>> used;
        for (int i = 0; i < 6; ++i)
          {
            auto const b = v::txButtonCell (i, colForm);
            auto const m = v::txMessageCell (i, colForm);
            QVERIFY (used.insert ({b.row, b.col}).second);
            QVERIFY (used.insert ({m.row, m.col}).second);
            if (colForm)
              {
                QCOMPARE (b.row, i);   // in colonna: Tx1 in alto, Tx6 in basso, messaggio a destra del suo pulsante
                QCOMPARE (m.row, i);
                QVERIFY (m.col > b.col);
              }
            else
              {
                QVERIFY (b.row < 3);   // griglia 2x3: tre righe, come la compatta
                QCOMPARE (m.row, b.row);
                QCOMPARE (m.col, b.col + 1);
              }
          }
      }
  }
};

QTEST_MAIN (TestNbmView1024)
#include "test_nbm_view1024.moc"
