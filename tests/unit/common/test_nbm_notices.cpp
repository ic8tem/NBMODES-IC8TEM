// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 581 (dai registri di IK0NHT): gli avvisi della barra di stato nascosta coprono una scritta che c'e' gia'.
#include <QtTest>
#include <QScrollBar>

#include <QHBoxLayout>
#include <QListWidget>
#include <QMainWindow>
#include <QProgressBar>
#include <QSignalSpy>
#include <QStatusBar>
#include <QToolButton>
#include <QVBoxLayout>

#include "widgets/NbmNotices.hpp"

using namespace nbm::notices;

namespace
{
  struct Window581 final
    : public QMainWindow
  {
    QWidget * foot {new QWidget};
    QWidget * legend {new QWidget};
    QProgressBar * bar {new QProgressBar};
    QToolButton * report {new QToolButton};
    QLabel * words {new QLabel {"Legenda: ● utente LoTW"}};
    Board * board {nullptr};
    QDateTime now {QDate {2026, 12, 22}, QTime {19, 8, 13}, Qt::UTC};

    Window581 ()
    {
      auto * page = new QWidget;
      auto * v = new QVBoxLayout {page};
      bar->setRange (0, 1000);
      v->addWidget (bar);
      v->addWidget (foot);
      foot->setMinimumHeight (20);
      auto * h = new QHBoxLayout {legend};
      h->addWidget (words);
      h->addStretch (1);
      report->setObjectName ("nbmReportButton");
      report->setText ("Segnala problema");
      h->addWidget (report);
      v->addWidget (legend);
      setCentralWidget (page);
      resize (1500, 300);   // i caratteri delle prove senza finestre sono larghi
      statusBar ()->hide ();
      board = new Board {statusBar (), this};
      board->setClock ([this] {return now;});
      board->addPlace (foot);
      board->addPlace (legend, {}, {"nbmReportButton"});
      board->addPlace (bar);
      foot->hide ();
    }

    Strip * strip (QWidget * host) const {return host->findChild<Strip *> ("nbmNotice");}
    int shown () const
    {
      int n = 0;
      for (auto * h : {foot, legend, static_cast<QWidget *> (bar)}) n += strip (h)->isVisible ();
      return n;
    }
  };
}

class TestNbmNotices final
  : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void coversTheLegendAndGivesItBack ()
  {
    Window581 w;
    w.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w));
    auto const words = w.words->geometry (), report = w.report->geometry ();
    w.statusBar ()->showMessage ("QSO con K1ABC registrato (20m FT8)", 300);
    auto * s = w.strip (w.legend);
    QVERIFY (s->isVisible ());
    QCOMPARE (w.shown (), 1);
    QCOMPARE (s->text (), QString {"19:08:13  QSO con K1ABC registrato (20m FT8)"});
    QVERIFY (s->geometry ().contains (w.words->geometry ()));
    QVERIFY (s->geometry ().right () < w.report->geometry ().left ());   // «Segnala problema» resta
    QCOMPARE (w.words->geometry (), words);                              // niente si sposta
    QCOMPARE (w.report->geometry (), report);
    QTRY_VERIFY (!s->isVisible ());                                      // alla scadenza della barra
    QCOMPARE (w.board->history ().size (), 1);
  }

  Q_SLOT void oneCoverInTheFirstPlaceThatShows ()
  {
    Window581 w;
    w.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w));
    w.statusBar ()->showMessage ("uno", 60000);
    QVERIFY (w.strip (w.legend)->isVisible ());
    w.legend->hide ();   // vista MSHV
    QTRY_VERIFY (w.strip (w.bar)->isVisible ());
    QCOMPARE (w.shown (), 1);
    w.foot->show ();     // vista compatta
    QTRY_VERIFY (w.strip (w.foot)->isVisible ());
    QCOMPARE (w.shown (), 1);
    w.statusBar ()->show ();   // vista JTDX: com'era
    QTRY_COMPARE (w.shown (), 0);
    w.statusBar ()->hide ();
    QTRY_COMPARE (w.shown (), 1);
  }

  Q_SLOT void thePeriodBarGoesOnWithoutItsText ()
  {
    Window581 w;
    w.legend->hide ();
    w.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w));
    w.bar->setFormat ("19:15:39 UTC");
    w.bar->setProperty ("nbmBarText", "19:15:39 UTC");
    w.statusBar ()->showMessage ("QSO con K1ABC registrato (2m MSK144)", 60000);
    QVERIFY (w.bar->property ("nbmNoticeOn").toBool ());
    QVERIFY (w.bar->format ().isEmpty ());
    QCOMPARE (w.strip (w.bar)->geometry (), w.bar->rect ());
    w.statusBar ()->clearMessage ();
    QCOMPARE (w.shown (), 0);
    QVERIFY (!w.bar->property ("nbmNoticeOn").toBool ());
    QVERIFY (w.bar->property ("nbmBarText").toString ().isEmpty ());   // il giro della barra la riscrive subito
  }

  Q_SLOT void refusalsAreRedAndOnlyThem ()
  {
    Window581 w;
    w.show ();
    auto * s = w.strip (w.legend);
    showRed (w.statusBar (), "Doppio clic su A93MO: Abilita TX non attivata", 60000);
    QCOMPARE (w.statusBar ()->currentMessage (), QString {"Doppio clic su A93MO: Abilita TX non attivata"});
    QVERIFY (s->styleSheet ().contains ("#ff6666"));
    QVERIFY (w.board->history ().first ().red);
    w.statusBar ()->showMessage ("La radio risponde di nuovo.", 60000);
    QVERIFY (!s->styleSheet ().contains ("#ff6666"));
    QVERIFY (!w.board->history ().first ().red);
    // lo stesso rifiuto ripetuto mentre si vede non lascia il rosso al prossimo avviso
    showRed (w.statusBar (), "no", 60000);
    showRed (w.statusBar (), "no", 60000);
    w.statusBar ()->showMessage ("si'", 60000);
    QVERIFY (!w.board->history ().first ().red);
  }

  Q_SLOT void theSameRefusalAgain ()
  {
    Window581 w;
    w.show ();
    auto * s = w.strip (w.legend);
    showRed (w.statusBar (), "no", 60000);
    w.now = w.now.addSecs (3);
    showRed (w.statusBar (), "no", 60000);   // mentre si vede: una riga, ora nuova
    QCOMPARE (w.board->history ().size (), 1);
    QCOMPARE (s->text (), QString {"19:08:16  no"});
    showRed (w.statusBar (), "no", 100);
    QTRY_VERIFY (!s->isVisible ());
    showRed (w.statusBar (), "no");           // dopo: di nuovo un avviso, rosso
    QVERIFY (s->isVisible ());
    QCOMPARE (w.board->history ().size (), 2);
    QVERIFY (w.board->history ().first ().red);
  }

  // il mouse sui menu e su Best S+P manda un suggerimento alla barra di stato: non e' un avviso e non lo cancella
  Q_SLOT void mouseTipsAreNotNotices ()
  {
    Window581 w;
    w.show ();
    w.statusBar ()->showMessage ("uno", 60000);
    for (char const * tip : {"", "Best S+P canceled.", ""})
      {
        QStatusTipEvent e {tip};
        QCoreApplication::sendEvent (w.report, &e);
        QVERIFY (w.strip (w.legend)->isVisible ());
      }
    QCOMPARE (w.board->history ().size (), 1);
    w.statusBar ()->show ();   // vista JTDX: il suggerimento si legge come prima
    QStatusTipEvent e {"Best S+P canceled."};
    QCoreApplication::sendEvent (w.report, &e);
    QCOMPARE (w.statusBar ()->currentMessage (), QString {"Best S+P canceled."});
    QCOMPARE (w.board->history ().size (), 1);
  }

  // la riga di stato della compatta nasce dopo: il primo posto e' suo
  Q_SLOT void aPlaceAddedLaterCanBeTheFirst ()
  {
    Window581 w;
    w.show ();
    auto * late = new QWidget;
    late->setMinimumHeight (20);
    w.centralWidget ()->layout ()->addWidget (late);
    w.board->addPlace (late, {}, {}, true);
    w.statusBar ()->showMessage ("uno", 60000);
    QTRY_VERIFY (w.strip (late)->isVisible ());
    QCOMPARE (w.shown (), 0);
  }

  // TCI caduto: lo stesso avviso ogni 5 s, coi secondi nuovi, e' una riga sola; l'elenco aperto non torna in cima
  Q_SLOT void repeatedEveryFiveSeconds ()
  {
    Window581 w;
    for (int i = 0; i < 19; ++i) w.statusBar ()->showMessage (QString {"avviso %1x"}.arg (i));
    Window list {w.board, nullptr};
    list.resize (300, 160);
    list.show ();
    auto * bar = list.findChild<QListWidget *> ()->verticalScrollBar ();
    showRed (w.statusBar (), "TCI: 5 s", 6000);
    QVERIFY (bar->maximum () > 0);
    bar->setValue (bar->maximum ());
    int const at = bar->value ();
    for (int s = 10; s <= 60; s += 5)
      {
        w.now = w.now.addSecs (5);
        showRed (w.statusBar (), QString {"TCI: %1 s"}.arg (s), 6000);
      }
    QCOMPARE (w.board->history ().size (), 20);
    QCOMPARE (w.board->history ().first ().text, QString {"TCI: 60 s"});
    QCOMPARE (w.board->history ().at (1).text, QString {"avviso 18x"});
    QCOMPARE (bar->value (), at);
  }

  Q_SLOT void lastTwentyAndCountdownsOnce ()
  {
    Window581 w;
    for (int i = 0; i < 30; ++i) w.statusBar ()->showMessage (QString {"avviso %1x"}.arg (i));
    QCOMPARE (w.board->history ().size (), kKept);
    QCOMPARE (w.board->history ().first ().text, QString {"avviso 29x"});
    for (int i = 20; i > 0; --i)
      {
        w.now = w.now.addSecs (1);
        w.statusBar ()->showMessage (QString {"Misura: %1 s"}.arg (i));
      }
    QCOMPARE (w.board->history ().first ().text, QString {"Misura: 1 s"});
    QCOMPARE (w.board->history ().at (1).text, QString {"avviso 29x"});
    QVERIFY (!sameButNumbers ("QSO con K1ABC registrato", "QSO con K2ABC registrato"));
    QVERIFY (sameButNumbers ("Tx 1500 Hz", "Tx 900 Hz"));
  }

  Q_SLOT void clickOpensTheList ()
  {
    Window581 w;
    w.show ();
    QSignalSpy clicked {w.board, &Board::clicked};
    w.statusBar ()->showMessage ("<b>uno</b>", 60000);
    QTest::mouseClick (w.strip (w.legend), Qt::LeftButton);
    QCOMPARE (clicked.size (), 1);
    Window list {w.board, &w};
    auto * rows = list.findChild<QListWidget *> ();
    QCOMPARE (rows->count (), 1);
    QCOMPARE (rows->item (0)->text (), QString {"19:08:13  <b>uno</b>"});
    showRed (w.statusBar (), "due");   // aperta, si aggiorna
    QCOMPARE (rows->count (), 2);
    QCOMPARE (rows->item (0)->background ().color (), QColor (0xff, 0x66, 0x66));
  }

  // lo stesso messaggio lunghissimo si accorcia con i puntini, intero nel fumetto
  Q_SLOT void longNoticesAreElided ()
  {
    Window581 w;
    w.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w));
    QString const text = QString {"parola "}.repeated (80).trimmed ();
    w.statusBar ()->showMessage (text, 60000);
    auto * s = w.strip (w.legend);
    // IC8TEM-Claude (23/12): senza il segno «…» nel carattere, Qt accorcia con tre punti
    QVERIFY2 (s->text ().endsWith (QChar {0x2026}) || s->text ().endsWith (QStringLiteral ("...")), qPrintable (s->text ()));
    QVERIFY (s->toolTip ().startsWith (text));
    QVERIFY (s->sizeHint ().width () <= s->width ());
  }
};

QTEST_MAIN (TestNbmNotices)

#include "test_nbm_notices.moc"
