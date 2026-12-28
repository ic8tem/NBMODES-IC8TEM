// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (25/12, voce 782, IK6BFH): tabella di «Stazioni che mi ricevono» (widgets/nbm_heard_table.hpp): ordine
// numerico per colonna, dati mancanti in fondo nei due versi, ordine, selezione e scorrimento conservati agli aggiornamenti.
#include <QtTest>
#include "widgets/nbm_heard_table.hpp"
#include "widgets/nbm_heard_lines.hpp"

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

  // voce 808 (IU1DOF, IK6BFH): le colonne del riquadro «Chi mi riceve»
  void linesColumnsByWidth ()
  {
    int const need[LineColumns] = {63, 21, 56, 28, 21};   // 189 px piu' quattro spazi da 7
    auto const shown = [&need] (int room) {
        auto const p = planLines (need, room, 7);
        QString s;
        for (int c = 0; c < LineColumns; ++c) if (p.shown[c]) s += QString::number (c);
        return s;
      };
    QCOMPARE (shown (400), QStringLiteral ("01234"));
    QCOMPARE (shown (217), QStringLiteral ("01234"));
    QCOMPARE (shown (216), QStringLiteral ("0123"));    // prima i minuti
    QCOMPARE (shown (188), QStringLiteral ("012"));     // poi l'azimut
    QCOMPARE (shown (153), QStringLiteral ("01"));      // poi la distanza
    QCOMPARE (shown (90), QStringLiteral ("0"));
    QCOMPARE (shown (10), QStringLiteral ("0"));        // il nominativo mai
    for (int room = 63; room < 600; ++room)
      {
        auto const p = planLines (need, room, 7);
        int end = -7;
        for (int c = 0; c < LineColumns; ++c)
          if (p.shown[c])
            {
              QVERIFY (p.x[c] >= end + 7);   // mai una sull'altra
              QCOMPARE (p.w[c], need[c]);
              end = p.x[c] + p.w[c];
            }
        QVERIFY (end <= room);
      }
  }

  void linesMissingLocator ()
  {
    auto const width = [] (QString const& s) {return 7 * s.size ();};
    auto a = mk ("ZL2005SWL", "20m", 14074000, -13, 18785, 7, "", 1140).e;
    auto b = mk ("EA8XYZ", "20m", 14074000, 4, -1, -1, "", 60).e;
    b.hasSnr = false;
    auto const la = lineOf (a, now, false, {}), lb = lineOf (b, now, false, "Canary Islands");
    QCOMPARE (la.cell[LineCall], QStringLiteral ("ZL2005SWL"));
    QCOMPARE (la.cell[LineDistance], QStringLiteral ("18785 km"));
    QCOMPARE (la.cell[LineAzimuth], QStringLiteral ("7") + QChar {0x00b0});
    QCOMPARE (la.cell[LineAge], QStringLiteral ("19'"));
    QVERIFY (la.country.isEmpty ());
    QVERIFY (lb.cell[LineSnr].isEmpty () && lb.cell[LineDistance].isEmpty () && lb.cell[LineAzimuth].isEmpty ());
    QCOMPARE (lb.country, QStringLiteral ("Canary Islands"));
    QCOMPARE (lineOf (a, now, true, {}).cell[LineDistance], QStringLiteral ("11672 mi"));
    auto const p = planLines ({la, lb}, width, 300, 7);
    QCOMPARE (p.w[LineCall], 63);   // largo quanto il nominativo piu' lungo
    // nessuna distanza: niente azimut, ma il paese ha il suo posto
    auto const q = planLines ({lb}, width, 300, 7);
    QVERIFY (!q.shown[LineAzimuth] && !q.shown[LineSnr] && q.w[LineDistance] > 0);
  }

  void linesAreAlignedOnScreen ()
  {
    LinesLabel l;
    QFont mono {"Courier New", 9};   // come nel programma
    mono.setStyleHint (QFont::Monospace);
    l.setFont (mono);
    QPalette pal;
    pal.setColor (QPalette::Window, Qt::white);
    pal.setColor (QPalette::WindowText, Qt::black);
    l.setPalette (pal);
    l.setAlignment (Qt::AlignLeft | Qt::AlignTop);
    l.setText ("riga\nriga\nriga");
    auto const size = l.sizeHint ();
    QVector<Line> v {lineOf (mk ("K1A", "20m", 1, -9, 900, 9, "", 60).e, now, false, {}),
                     lineOf (mk ("ZL2005SWL", "20m", 1, -13, 18785, 219, "", 1140).e, now, false, {}),
                     lineOf (mk ("EA8XYZ", "20m", 1, 4, -1, -1, "", 60).e, now, false, "Canary Islands")};
    l.setLines (v);
    QCOMPARE (l.sizeHint (), size);   // le misure per il layout non cambiano
    l.resize (400, size.height ());
    auto const img = l.grab ().toImage ().convertToFormat (QImage::Format_RGB32);
    if (qEnvironmentVariableIsSet ("NBM_HEARD_GRAB")) img.save (qEnvironmentVariable ("NBM_HEARD_GRAB"));
    QFontMetrics const fm {l.font ()};
    auto const p = planLines (v, [&fm] (QString const& s) {return s.isEmpty () ? 0 : fm.horizontalAdvance (s);}, 400, fm.horizontalAdvance ('0'));
    // ultimo pixel scritto della colonna, riga per riga: sotto i minuti e la distanza finisce nello stesso punto
    auto const last = [&] (int row, int c) {
        int x = -1;
        for (int y = row * fm.lineSpacing (); y < std::min (img.height (), (row + 1) * fm.lineSpacing ()); ++y)
          for (int i = p.x[c]; i < p.x[c] + p.w[c]; ++i) if (qGray (img.pixel (i, y)) < 160) x = std::max (x, i);
        return x;
      };
    QVERIFY (last (0, LineAge) > 0);
    QVERIFY (std::abs (last (0, LineAge) - last (1, LineAge)) <= 1);
    QVERIFY (std::abs (last (0, LineDistance) - last (1, LineDistance)) <= 1);
    QVERIFY (last (2, LineAzimuth) > 0);    // il paese usa anche il posto dell'azimut
    l.setLines ({});                        // messaggio: etichetta normale
    QVERIFY (!l.grab ().isNull ());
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
