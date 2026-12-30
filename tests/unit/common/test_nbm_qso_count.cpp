// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 818): contatore dei QSO e dei quadrati. Conti (logbook/NbmQsoCount.hpp) e scritta nello spazio
// vuoto (widgets/NbmQsoCounter.hpp): mai sopra un pulsante, mai una finestra piu' larga.
#include <QtTest>

#include <QCheckBox>
#include <QDateTimeEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QRadioButton>
#include <QStatusBar>

#include "logbook/NbmQsoCount.hpp"
#include "widgets/NbmQsoCounter.hpp"

using namespace nbm::qsocount;

namespace
{
  Contact qso (QString const& call, QString const& mode, QString const& date, QString const& time, QString const& grid,
               QString const& submode = {}, QString const& band = QStringLiteral ("20m"))
  {
    return {call, band, mode, submode, date, time, grid};
  }
  Count n (int qsos, int grids) {return {qsos, grids};}
  quint32 at (int day, int hour, int minute = 0, int second = 0)
  {
    return startSeconds (QDateTime {QDate {2026, 12, day}, QTime {hour, minute, second}, Qt::UTC});
  }

  // finestra con barra dei menu, una riga come la legenda e la barra di stato della vista JTDX
  struct Window818
    : QMainWindow
  {
    QWidget * row {new QWidget};
    QPushButton * left {new QPushButton {QStringLiteral ("Sinistra")}};
    QPushButton * right {new QPushButton {QStringLiteral ("Destra")}};
    QLabel * state {new QLabel {QStringLiteral ("Ricezione")}};
    Counter counter;

    Window818 ()
    {
      auto * l = new QHBoxLayout {row};
      l->addWidget (left);
      l->addStretch (1);
      l->addWidget (right);
      setCentralWidget (row);
      menuBar ()->setNativeMenuBar (false);
      menuBar ()->addMenu (QStringLiteral ("File"));
      menuBar ()->addMenu (QStringLiteral ("Aiuto"));
      statusBar ()->addWidget (state);
      statusBar ()->hide ();
      counter.addPlace (statusBar ());
      counter.addPlace (row);
      counter.addPlace (menuBar ());
    }
    QList<Label *> seen () const
    {
      QList<Label *> r;
      for (auto * l : findChildren<Label *> ()) if (l->isVisible ()) r << l;
      return r;
    }
  };
}

class TestNbmQsoCount final
  : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void locators_data ()
  {
    QTest::addColumn<QString> ("text");
    QTest::addColumn<bool> ("valid");
    for (char const * good : {"JO32", "jo32", " JO32cg ", "JO32CG15", "JO32cg15ab", "AA00", "RR99", "IR73"}) QTest::newRow (good) << good << true;
    for (char const * bad : {"", "JO", "JO3", "JO32c", "SO32", "JS32", "J032", "JOA2", "JO32yz", "JO32cgAA", "JO32cg15abcd", "RR73", "73", "R-10", "????"})
      QTest::newRow (*bad ? bad : "vuoto") << bad << false;
  }
  Q_SLOT void locators ()
  {
    QFETCH (QString, text);
    QFETCH (bool, valid);
    QCOMPARE (gridCode (text) != kNoGrid, valid);
    if (valid) QCOMPARE (gridCode (text), gridCode (text.trimmed ().left (4)));
  }
  Q_SLOT void everyGridHasItsNumber ()
  {
    QSet<quint16> all;
    for (char a = 'A'; a <= 'R'; ++a)
      for (char b = 'A'; b <= 'R'; ++b)
        for (int d = 0; d < 100; ++d)
          {
            auto const c = gridCode (QString {"%1%2%3"}.arg (QChar {a}).arg (QChar {b}).arg (d, 2, 10, QLatin1Char ('0')));
            if (c != kNoGrid) all << c;
          }
    QCOMPARE (all.size (), kGrids - 1);   // manca solo RR73
    for (auto c : all) QVERIFY (c < kGrids);
  }

  Q_SLOT void modes_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<QString> ("submode");
    QTest::addColumn<QString> ("name");
    QTest::newRow ("ft8") << "ft8" << "" << "FT8";
    for (char const * s : {"FT4", "FT2", "Q65", "FST4", "JTTY", "FST4W"}) QTest::newRow (s) << "MFSK" << s << s;
    QTest::newRow ("solo sottomodo") << "" << "FT4" << "FT4";
    QTest::newRow ("FT4 come modo") << "FT4" << "" << "FT4";
    QTest::newRow ("JT65B") << "JT65" << "JT65B" << "JT65";
    QTest::newRow ("solo JT65B") << "" << "JT65B2" << "JT65";
    QTest::newRow ("JT9H") << "JT9" << "JT9H FAST" << "JT9";
    QTest::newRow ("Q65-30B") << "MFSK" << "Q65-30B" << "Q65";
    QTest::newRow ("JT4F") << "JT4F" << "" << "JT4";
    QTest::newRow ("JT44") << "JT44" << "" << "JT44";
    QTest::newRow ("ISCAT-A") << "ISCAT" << "ISCAT-A" << "ISCAT";
    QTest::newRow ("MFSK16") << "MFSK" << "MFSK16" << "MFSK16";
    QTest::newRow ("MFSK") << "MFSK" << "" << "MFSK";
    QTest::newRow ("SSB") << "SSB" << "USB" << "SSB";
    QTest::newRow ("niente") << "" << "" << "?";
  }
  Q_SLOT void modes ()
  {
    QFETCH (QString, mode);
    QFETCH (QString, submode);
    QFETCH (QString, name);
    QCOMPARE (modeName (mode, submode), name);
  }

  Q_SLOT void dates ()
  {
    QCOMPARE (seconds ("19700102", "000001"), 86401u);
    QCOMPARE (seconds ("20261229", "103015"), at (29, 10, 30) + 15);
    QCOMPARE (seconds ("20261229", "1030"), at (29, 10, 30));
    QCOMPARE (seconds ("20261229", ""), at (29, 0));
    QCOMPARE (seconds ("20261229", "9999"), at (29, 0));   // ora impossibile
    for (char const * bad : {"", "20261332", "29/12/26", "19600101"}) QCOMPARE (seconds (bad, "1200"), 0u);
    QCOMPARE (startSeconds (QDateTime {}), 0u);
    QCOMPARE (at (29, 10, 30, 59), at (29, 10, 30));       // al minuto
  }

  Q_SLOT void emptyLog ()
  {
    Log log;
    QCOMPARE (log.count ("FT8"), n (0, 0));
    log.settle (0);
    QCOMPARE (log.count ("FT8"), n (0, 0));
    QCOMPARE (log.total (), n (0, 0));
    log.setStart (at (29, 0));
    QCOMPARE (log.total (), n (0, 0));
    QVERIFY (log.add (qso ("K1ABC", "FT8", "20261229", "1200", "FN42")));
    QCOMPARE (log.total (), n (1, 1));
  }

  Q_SLOT void startIsIncluded ()
  {
    Log log;
    log.push (qso ("K1AAA", "FT8", "20261229", "100015", "JO32"));
    log.push (qso ("K1BBB", "FT8", "20261229", "095959", "JO33"));
    log.push (qso ("K1CCC", "FT8", "20261228", "235959", "JO34"));
    log.push (qso ("K1DDD", "FT8", "", "", "JO35"));                 // senza data
    log.settle (0);
    QCOMPARE (log.count ("FT8"), n (4, 4));
    log.setStart (at (29, 10));
    QCOMPARE (log.count ("FT8"), n (1, 1));
    log.setStart (at (29, 0));
    QCOMPARE (log.count ("FT8"), n (2, 2));
    // uno vecchio, importato dopo: non conta finche' la partenza e' quella
    QVERIFY (log.add (qso ("K1EEE", "FT8", "20260101", "1200", "JO36")));
    QCOMPARE (log.count ("FT8"), n (2, 2));
    log.setStart (0);
    QCOMPARE (log.count ("FT8"), n (5, 5));
  }

  Q_SLOT void modesAndTotal ()
  {
    Log log;
    log.push (qso ("K1AAA", "FT8", "20261229", "1000", "JO32cg"));
    log.push (qso ("K1BBB", "FT8", "20261229", "1001", "JO32"));
    log.push (qso ("K1CCC", "MFSK", "20261229", "1002", "JO32", "FT4"));
    log.push (qso ("K1DDD", "MFSK", "20261229", "1003", "RR73", "FT4"));   // il QSO conta, il quadrato no
    log.push (qso ("K1EEE", "CW", "20261229", "1004", ""));
    log.settle (0);
    QCOMPARE (log.count ("FT8"), n (2, 1));
    QCOMPARE (log.count ("FT4"), n (2, 1));
    QCOMPARE (log.count ("Q65"), n (0, 0));
    QCOMPARE (log.total (), n (5, 1));   // lo stesso quadrato in due modi e' uno
  }

  Q_SLOT void repeats ()
  {
    Log log;
    log.push (qso ("K1AAA", "FT8", "20261229", "100015", ""));
    log.push (qso ("k1aaa", "FT8", "20261229", "1000", "JO32", {}, "20M"));      // lo stesso, scritto da un altro programma
    log.push (qso ("K1AAA", "FT8", "20261229", "1000", "JO32", {}, "40m"));      // altra banda
    log.push (qso ("K1AAA", "MFSK", "20261229", "1000", "JO32", "FT4"));         // altro modo
    log.push (qso ("K1AAA", "FT8", "20261229", "1130", "JO32"));                 // piu' tardi
    log.push (qso ("K1BBB", "FT8", "", "", ""));
    log.push (qso ("K1BBB", "FT8", "", "", ""));                                 // senza data non si puo' dire
    log.settle (0);
    QCOMPARE (log.count ("FT8"), n (5, 1));
    QVERIFY (!log.add (qso ("K1AAA", "FT8", "20261229", "100040", "JO32")));
    QVERIFY (log.add (qso ("K1CCC", "FT8", "20261229", "1200", "")));
    QCOMPARE (log.count ("FT8"), n (6, 1));
    QVERIFY (!log.add (qso ("K1CCC", "FT8", "20261229", "1200", "JN70")));       // arriva il quadrato
    QCOMPARE (log.count ("FT8"), n (6, 2));
    QCOMPARE (log.total (), n (7, 2));
  }

  // aggiungere uno alla volta, unire e rileggere tutto danno gli stessi conti
  Q_SLOT void liveEqualsReload ()
  {
    Log live, whole, tail;
    live.setStart (at (10, 0));
    char const * const mode[] {"FT8", "FT4", "Q65"};
    for (int i = 0; i < 3000; ++i)
      {
        int const k = i * 7919 % 2500;   // fuori ordine e con dei doppioni
        auto const c = qso ("K" + QString::number (k), k % 3 ? "MFSK" : "FT8", QString::number (20261201 + k % 28),
                            QString {"%1%2"}.arg (k % 24, 2, 10, QLatin1Char ('0')).arg (k % 60, 2, 10, QLatin1Char ('0')),
                            QString {"J%1%2"}.arg (QChar {'A' + k % 18}).arg (k % 97, 2, 10, QLatin1Char ('0')), mode[k % 3]);
        whole.push (c);
        if (i < 2000) live.add (c); else tail.push (c);
      }
    live.merge (tail);
    whole.settle (at (10, 0));
    QCOMPARE (live.size (), 2500);
    QCOMPARE (live.size (), whole.size ());
    for (char const * m : mode) QCOMPARE (live.count (m), whole.count (m));
    QCOMPARE (live.total (), whole.total ());
    QVERIFY (whole.total ().qsos < 2500);
  }

  Q_SLOT void gaps ()
  {
    using P = QPair<int, int>;
    QCOMPARE (widestGap (100, {}), (P {0, 100}));
    QCOMPARE (widestGap (100, {{60, 100}, {0, 20}}), (P {20, 60}));
    QCOMPARE (widestGap (100, {{0, 50}, {10, 20}, {90, 95}}), (P {50, 90}));   // uno dentro l'altro
    QCOMPARE (widestGap (100, {{0, 120}}), (P {0, 0}));
    QCOMPARE (widestGap (100, {{-10, 30}, {200, 300}}), (P {30, 100}));
  }

  // da larga a stretta: intera, corta, niente. Mai sopra un pulsante o un menu, e la finestra non chiede piu' posto
  Q_SLOT void neverOverAButton ()
  {
    Window818 w;
    w.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w));
    auto const least = w.minimumSizeHint ();
    QString const full {"FT8: 36 QSO · 21 quadrati"}, brief {"36 · 21"};
    w.counter.present (full, brief, "tip");
    int whole {0}, cut {0};
    for (int width = 900; width >= least.width (); width -= 7)
      {
        w.resize (width, 200);
        QCoreApplication::sendPostedEvents ();
        QCoreApplication::processEvents ();
        QCOMPARE (w.width (), width);
        auto const seen = w.seen ();
        QVERIFY (seen.size () <= 1);
        if (seen.isEmpty ()) continue;
        auto * l = seen.first ();
        (l->text () == full ? whole : cut) += 1;
        QVERIFY (l->fontMetrics ().horizontalAdvance (l->text ()) <= l->width ());
        QVERIFY (l->parentWidget ()->rect ().contains (l->geometry ()));
        if (l->parentWidget () == w.row)
          {
            QVERIFY (!l->geometry ().intersects (w.left->geometry ()));
            QVERIFY (!l->geometry ().intersects (w.right->geometry ()));
          }
        else for (auto * a : w.menuBar ()->actions ()) QVERIFY (!l->geometry ().intersects (w.menuBar ()->actionGeometry (a)));
      }
    QVERIFY (whole > 0);
    QVERIFY (cut > 0);
    QCOMPARE (w.minimumSizeHint (), least);
    w.right->setText (QString (400, 'M'));   // tutto pieno
    w.menuBar ()->hide ();
    QTRY_VERIFY (w.seen ().isEmpty ());
    w.menuBar ()->show ();
    QTRY_COMPARE (w.seen ().size (), 1);
  }

  // un pulsante che compare dove c'era la scritta
  Q_SLOT void aNewButtonPushesItAway ()
  {
    Window818 w;
    w.resize (600, 200);
    w.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w));
    w.counter.present ("FT8: 36 QSO · 21 quadrati", "36 · 21", {});
    QTRY_COMPARE (w.seen ().size (), 1);
    QCOMPARE (w.seen ().first ()->parentWidget (), w.row);
    auto * extra = new QPushButton {"Nuovo pulsante"};
    qobject_cast<QHBoxLayout *> (w.row->layout ())->insertWidget (2, extra);
    QTRY_VERIFY (extra->isVisible () && extra->width () > 20);
    QTRY_VERIFY (!w.seen ().isEmpty () && !w.seen ().first ()->geometry ().intersects (extra->geometry ()));
  }

  // voce 819: il pezzo accanto si allarga da solo, senza che la riga riceva ridimensionamenti o richieste
  Q_SLOT void aNeighbourThatMovesPushesItAway ()
  {
    QWidget bar;
    bar.resize (400, 30);
    QWidget side {&bar};
    side.setGeometry (0, 0, 60, 30);
    Counter counter;
    counter.addPlace (&bar);
    bar.show ();
    counter.present (QStringLiteral ("FT8: 36 QSO"), QStringLiteral ("36"), {});
    auto * label = bar.findChild<Label *> ();
    QTRY_VERIFY (label->isVisible ());
    side.setGeometry (150, 0, 250, 30);
    QTRY_VERIFY (!label->isVisible () || !label->geometry ().intersects (side.geometry ()));
    QWidget late {&bar};   // uno nato dopo
    late.setGeometry (0, 0, 10, 30);
    late.show ();
    QTest::qWait (20);
    late.setGeometry (0, 0, 150, 30);
    QTRY_VERIFY (!label->isVisible ());
  }

  Q_SLOT void statusBarMessage ()
  {
    Window818 w;
    w.resize (700, 200);
    w.statusBar ()->show ();   // vista JTDX
    w.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w));
    w.counter.present ("FT8: 36 QSO · 21 quadrati", "36 · 21", {});
    QTRY_COMPARE (w.seen ().size (), 1);
    QCOMPARE (w.seen ().first ()->parentWidget (), static_cast<QWidget *> (w.statusBar ()));
    QVERIFY (!w.seen ().first ()->geometry ().intersects (w.state->geometry ()));
    w.statusBar ()->showMessage ("QSO con K1ABC registrato");
    QTRY_VERIFY (w.seen ().isEmpty ());
    w.statusBar ()->clearMessage ();
    QTRY_COMPARE (w.seen ().size (), 1);
    w.counter.present ({}, {}, {});   // spento
    QVERIFY (w.seen ().isEmpty ());
  }

  Q_SLOT void clickAndHide ()
  {
    Window818 w;
    w.resize (700, 200);
    w.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w));
    w.counter.present ("FT8: 1 QSO · 1 quadrato", "1 · 1", "tip");
    QTRY_COMPARE (w.seen ().size (), 1);
    QCOMPARE (w.seen ().first ()->toolTip (), QString {"tip"});
    QSignalSpy clicked {&w.counter, &Counter::clicked};
    // la pressione si ferma qui: la finestra principale, con la frequenza selezionata, sposterebbe la radio
    for (auto button : {Qt::LeftButton, Qt::RightButton})
      {
        QMouseEvent press {QEvent::MouseButtonPress, QPointF {3, 3}, button, button, Qt::NoModifier};
        press.ignore ();
        QCoreApplication::sendEvent (w.seen ().first (), &press);
        QVERIFY (press.isAccepted ());
      }
    QTest::mouseClick (w.seen ().first (), Qt::LeftButton);
    QCOMPARE (clicked.count (), 1);
  }

  Q_SLOT void window ()
  {
    QDateTime const now {QDate {2026, 12, 29}, QTime {10, 30, 45}, Qt::UTC};
    {
      nbm::qsocount::Window d {{true, {}}, now, nullptr, "FT8: 36 QSO"};
      QCOMPARE (d.findChild<QLabel *> ("nbmQsoCountNumbers")->text (), QString {"FT8: 36 QSO"});
      QVERIFY (d.choice ().on);
      QVERIFY (!d.choice ().from.isValid ());   // tutto il log
      d.findChild<QCheckBox *> ()->setChecked (false);
      QVERIFY (!d.choice ().on);
      auto const before = QDateTime::currentDateTimeUtc ().addSecs (-60);
      d.findChild<QPushButton *> ("nbmQsoCountNow")->click ();
      auto const c = d.choice ();
      QVERIFY (c.from.isValid ());
      QCOMPARE (c.from.timeSpec (), Qt::UTC);
      QCOMPARE (c.from.time ().second (), 0);
      QVERIFY (c.from >= before && c.from <= QDateTime::currentDateTimeUtc ());
    }
    {
      QDateTime const from {QDate {2026, 10, 25}, QTime {0, 30}, Qt::UTC};   // ora che in Italia esiste due volte
      nbm::qsocount::Window d {{true, from}, now, nullptr};
      QCOMPARE (d.choice ().from, from);
      d.findChild<QDateTimeEdit *> ()->setDateTime (from.addSecs (3600));
      QCOMPARE (d.choice ().from, from.addSecs (3600));
    }
  }
};

QTEST_MAIN (TestNbmQsoCount)

#include "test_nbm_qso_count.moc"
