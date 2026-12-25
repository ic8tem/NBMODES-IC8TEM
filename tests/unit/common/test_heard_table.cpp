// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (25/12, voce 782, IK6BFH): tabella di «Stazioni che mi ricevono» (widgets/nbm_heard_table.hpp): ordine
// numerico per colonna, dati mancanti in fondo nei due versi, ordine, selezione e scorrimento conservati agli aggiornamenti.
#include <QtTest>
#include "widgets/nbm_heard_table.hpp"

using namespace nbm::heard;

namespace
{
  qint64 const now = 1000000;

  TableRow mk (char const * call, char const * band, qint64 freq, int snr, int km, int az, char const * country, int age)
  {
    TableRow r;
    r.e.call = call;
    r.e.band = band;
    r.e.freq = freq;
    r.e.mode = "FT8";
    r.e.snr = snr;
    r.e.km = km;
    r.e.az = az;
    if (km >= 0) r.e.grid = "JN61";
    r.e.t = now - age;
    r.country = country;
    return r;
  }
  QVector<TableRow> sample ()
  {
    return {mk ("A", "20m", 14074000, -9, 900, 90, "Italy", 600), mk ("B", "160m", 1840000, -21, 10000, 350, "japan", 60),
            mk ("C", "6m", 50313000, 4, -1, -1, "", 120), mk ("D", "40m", 7074000, -10, 1200, 8, "England", 700)};
  }
  QString calls (QVector<TableRow> const& v)
  {
    QString s;
    for (auto const& r : v) s += r.e.call;
    return s;
  }
  QString sorted (int column, Qt::SortOrder order)
  {
    auto v = sample ();
    sortRows (v, column, order);
    return calls (v);
  }
  QVector<TableRow> many (int n)
  {
    QVector<TableRow> v;
    for (int i = 0; i < n; ++i)
      v << mk (qPrintable (QStringLiteral ("S%1").arg (i)), "20m", 14074000, -(i * 7 % 25), i % 9 ? i * 37 % 19000 : -1, i % 9 ? i % 360 : -1, "Italy", i);
    return v;
  }
  QStringList labels () {return {"Call", "Band", "Mode", "dB", "Distance", "Azimuth", "Country", "Locator", "Minutes ago"};}
}

class TestHeardTable : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void numericOrder ()
  {
    QCOMPARE (sorted (ColSnr, Qt::AscendingOrder), QStringLiteral ("BDAC"));        // -21 -10 -9 4, non per testo
    QCOMPARE (sorted (ColSnr, Qt::DescendingOrder), QStringLiteral ("CADB"));
    QCOMPARE (sorted (ColDistance, Qt::AscendingOrder), QStringLiteral ("ADBC"));   // 900 1200 10000, ignota in fondo
    QCOMPARE (sorted (ColAzimuth, Qt::AscendingOrder), QStringLiteral ("DABC"));    // 8 90 350
    QCOMPARE (sorted (ColAge, Qt::AscendingOrder), QStringLiteral ("BCAD"));
    QCOMPARE (sorted (ColAge, Qt::DescendingOrder), QStringLiteral ("DACB"));
    QCOMPARE (sorted (ColBand, Qt::AscendingOrder), QStringLiteral ("BDAC"));       // 160 40 20 6 m
    QCOMPARE (sorted (ColCall, Qt::DescendingOrder), QStringLiteral ("DCBA"));
  }

  void missingLastBothWays ()
  {
    QCOMPARE (sorted (ColDistance, Qt::DescendingOrder), QStringLiteral ("BDAC"));
    QCOMPARE (sorted (ColAzimuth, Qt::DescendingOrder), QStringLiteral ("BADC"));
    QCOMPARE (sorted (ColCountry, Qt::AscendingOrder), QStringLiteral ("DABC"));    // maiuscole e minuscole uguali
    QCOMPARE (sorted (ColCountry, Qt::DescendingOrder), QStringLiteral ("BADC"));
    QVERIFY (sorted (ColGrid, Qt::DescendingOrder).endsWith ('C'));
    auto v = sample ();
    v[0].e.hasSnr = false;
    v[0].e.mode.clear ();
    v[0].e.band.clear ();
    for (int c : {int (ColSnr), int (ColMode), int (ColBand)})
      for (auto o : {Qt::AscendingOrder, Qt::DescendingOrder})
        {
          sortRows (v, c, o);
          QCOMPARE (v.last ().e.call, QStringLiteral ("A"));
        }
  }

  void cellTexts ()
  {
    TableModel m;
    m.setRows (sample (), now, false);   // dalla piu' recente: B C A D
    auto const text = [&m] (int row, int column) {return m.data (m.index (row, column)).toString ();};
    QCOMPARE (text (0, ColDistance), QStringLiteral ("10000 km"));
    QCOMPARE (text (0, ColAzimuth), QStringLiteral ("350") + QChar {0x00b0});
    QCOMPARE (text (0, ColSnr), QStringLiteral ("-21"));
    QCOMPARE (text (0, ColAge), QStringLiteral ("1"));
    QCOMPARE (text (1, ColCall), QStringLiteral ("C"));
    for (int c : {int (ColDistance), int (ColAzimuth), int (ColCountry), int (ColGrid)}) QVERIFY (text (1, c).isEmpty ());
    m.setRows (sample (), now, true);
    QCOMPARE (text (0, ColDistance), QStringLiteral ("6214 mi"));
  }

  void refreshKeepsOrderSelectionAndScroll ()
  {
    TableView view {labels (), "tip"};
    view.resize (700, 300);
    view.show ();
    view.setRows (many (1000), now, false);
    view.header ()->setSortIndicator (ColDistance, Qt::DescendingOrder);
    auto const& t = view.table ();
    QCOMPARE (t.sortColumn (), int (ColDistance));
    int const row = 400;
    auto const call = t.rows ()[row].e.call;
    view.setCurrentIndex (t.index (row, ColSnr));
    view.verticalScrollBar ()->setValue (395);
    QCOMPARE (view.verticalScrollBar ()->value (), 395);

    auto next = many (1000);
    std::reverse (next.begin (), next.end ());
    next << mk ("NEW", "20m", 14074000, 1, 19999, 5, "Japan", 0);
    view.setRows (next, now + 60, false);
    QCOMPARE (t.rowCount (), 1001);
    QCOMPARE (t.rows ().first ().e.call, QStringLiteral ("NEW"));
    QCOMPARE (t.rows ().last ().e.km, -1);
    QCOMPARE (view.currentIndex ().row (), row + 1);
    QCOMPARE (t.rows ()[view.currentIndex ().row ()].e.call, call);
    QVERIFY (view.selectionModel ()->isRowSelected (row + 1, {}));
    QCOMPARE (view.verticalScrollBar ()->value (), 395);

    // clic su un'altra intestazione: la stazione scelta resta quella
    view.header ()->setSortIndicator (ColCall, Qt::AscendingOrder);
    QCOMPARE (t.rows ()[view.currentIndex ().row ()].e.call, call);

    // la stazione scelta sparisce, poi la lista si svuota
    view.setRows ({mk ("ONLY", "20m", 14074000, 1, 10, 5, "Japan", 0)}, now, false);
    QVERIFY (!view.currentIndex ().isValid ());
    view.setRows ({}, now, false);
    QCOMPARE (t.rowCount (), 0);
  }

  void headerClickTogglesOrder ()
  {
    TableView view {labels (), "tip"};
    view.resize (900, 300);
    view.show ();
    view.setRows (sample (), now, false);
    auto const click = [&view] (int column) {
        auto * h = view.header ();
        QTest::mouseClick (h->viewport (), Qt::LeftButton, {}, {h->sectionViewportPosition (column) + h->sectionSize (column) / 2, h->height () / 2});
      };
    click (ColDistance);   // primo clic: la piu' lontana in cima
    QCOMPARE (calls (view.table ().rows ()), QStringLiteral ("BDAC"));
    click (ColDistance);
    QCOMPARE (calls (view.table ().rows ()), QStringLiteral ("ADBC"));
    click (ColAzimuth);
    QCOMPARE (calls (view.table ().rows ()), QStringLiteral ("DABC"));
  }

  void layoutIsRemembered ()
  {
    QByteArray state;
    {
      TableView view {labels (), "tip"};
      view.header ()->setSortIndicator (ColSnr, Qt::DescendingOrder);
      view.header ()->resizeSection (ColCountry, 211);
      state = view.layoutState ();
    }
    TableView view {labels (), "tip"};
    view.restoreLayoutState (state);
    QCOMPARE (view.header ()->sectionSize (ColCountry), 211);
    QVERIFY (view.isSortingEnabled ());
    view.setRows (sample (), now, false);
    QCOMPARE (calls (view.table ().rows ()), QStringLiteral ("CADB"));
    // uno stato rovinato non cambia niente
    view.restoreLayoutState ("non e' uno stato");
    QCOMPARE (view.header ()->sectionSize (ColCountry), 211);
    QCOMPARE (view.table ().sortColumn (), int (ColSnr));
  }

  void thousandRowsAreCheap ()
  {
    TableView view {labels (), "tip"};
    view.show ();
    auto const v = many (1000);
    QElapsedTimer timer;
    timer.start ();
    for (int i = 0; i < 20; ++i) view.setRows (v, now + i, false);
    qInfo () << "aggiornamento di 1000 righe:" << timer.nsecsElapsed () / 20 / 1000 << "us";
    QVERIFY (timer.elapsed () < 20 * 500);
  }
};

QTEST_MAIN (TestHeardTable)
#include "test_heard_table.moc"
