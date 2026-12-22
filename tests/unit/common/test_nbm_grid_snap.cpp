// IC8TEM-Claude (23/12, voce 528, seguito): la griglia della compatta ritrova la sua forma uscendo dalla Vista 1024, e per
// ricordarla si legge solo quello che c'e' (widgets/NbmGridSnap.hpp).

#include <QtTest>
#include <QPushButton>

#include "widgets/NbmGridSnap.hpp"

class TestNbmGridSnap final
  : public QObject
{
  Q_OBJECT

  Q_SLOT void readsOnlyWhatTheGridHas ()
  {
    QWidget w;
    auto * g = new QGridLayout {&w};
    g->addWidget (new QPushButton {"a"}, 0, 0);
    g->addWidget (new QPushButton {"b"}, 1, 2);
    nbm::GridSnap s;
    s.take (g);
    QCOMPARE (s.rowStretch.size (), 2);   // prima 8: sei letture fuori dalla griglia
    QCOMPARE (s.colStretch.size (), 3);
    QCOMPARE (s.colMin.size (), 3);
    s.take (nullptr);
    QVERIFY (!s.valid);
    s.put ();   // senza griglia non fa niente
  }

  Q_SLOT void shapeComesBack ()
  {
    QWidget w;
    auto * g = new QGridLayout {&w};
    auto * a = new QPushButton {"a"};
    auto * b = new QPushButton {"b"};
    g->addWidget (a, 0, 0);
    g->addWidget (b, 1, 1, 1, 2, Qt::AlignRight);
    g->setColumnStretch (1, 3);
    g->setColumnMinimumWidth (0, 40);
    g->setRowStretch (1, 2);
    nbm::GridSnap s;
    s.take (g);
    // la vista 1024 li mette in colonna, piu' in basso, con altre misure
    g->removeWidget (a);
    g->removeWidget (b);
    g->addWidget (a, 5, 0);
    g->addWidget (b, 6, 4);
    g->setColumnStretch (1, 0);
    g->setColumnStretch (4, 7);
    g->setColumnMinimumWidth (4, 90);
    g->setRowStretch (6, 9);
    s.put ();
    int r, c, rs, cs;
    g->getItemPosition (g->indexOf (a), &r, &c, &rs, &cs);
    QCOMPARE (QRect (c, r, cs, rs), QRect (0, 0, 1, 1));
    g->getItemPosition (g->indexOf (b), &r, &c, &rs, &cs);
    QCOMPARE (QRect (c, r, cs, rs), QRect (1, 1, 2, 1));
    QCOMPARE (g->itemAt (g->indexOf (b))->alignment (), Qt::Alignment {Qt::AlignRight});
    QCOMPARE (g->columnStretch (1), 3);
    QCOMPARE (g->columnMinimumWidth (0), 40);
    QCOMPARE (g->rowStretch (1), 2);
    QCOMPARE (g->columnStretch (4), 0);        // quello che ha aggiunto la vista non resta
    QCOMPARE (g->columnMinimumWidth (4), 0);
    QCOMPARE (g->rowStretch (6), 0);
  }
};

QTEST_MAIN (TestNbmGridSnap)
#include "test_nbm_grid_snap.moc"
