// IC8TEM-Claude (22/12, voce 556, IZ1KGY: «un pò lento il collegamento al "Test CAT"»): durata dei passaggi dell'apertura
#include <QtTest>
#include "Transceiver/NbmCatTiming.hpp"

using nbm::cat::OpenTiming;
using Step = nbm::cat::OpenTiming::Step;

class TestNbmCatTiming : public QObject
{
  Q_OBJECT
private:
  static qint64 ms (OpenTiming::Report const& r, Step s)
  {
    for (auto const& e : r.steps) if (e.step == s) return e.ms;
    return -1;
  }

private Q_SLOTS:
  void nothingOutsideAnOpening ()
  {
    OpenTiming t;
    t.started (1);
    t.enter (Step::Port);
    t.closed (5);
    Step s {Step::Deliver};   // valore di partenza diverso da quelli attesi (e GCC: maybe-uninitialized)
    qint64 e {-1};
    QVERIFY (!t.progress (&s, &e));
    QVERIFY (!t.finish (false).valid);
    QVERIFY (!t.finish (true).valid);
  }

  void stepsAddUpToTheTotal ()
  {
    OpenTiming t;
    t.begin ();
    QTest::qSleep (20);
    t.queued (7);
    t.closed (33);
    QTest::qSleep (30);
    t.started (7);
    t.enter (Step::Port);
    QTest::qSleep (120);
    t.enter (Step::Vfo);
    t.enter (Step::Port);      // passaggio ripetuto: si somma, non si sdoppia
    QTest::qSleep (20);
    t.enter (Step::Deliver);
    auto const r = t.finish (true);
    QVERIFY (r.valid);
    QCOMPARE (r.closing, qint64 (33));
    QCOMPARE (r.steps.size (), 6);
    qint64 sum {0};
    for (auto const& e : r.steps) sum += e.ms;
    QCOMPARE (sum, r.total);
    QVERIFY (ms (r, Step::Queue) >= 25);
    QVERIFY (ms (r, Step::Port) >= 130);
    QCOMPARE (int (r.longest ().step), int (Step::Port));
    QCOMPARE (int (r.last), int (Step::Deliver));
    QVERIFY (r.text ().contains (QStringLiteral ("(chiusura della radio di prima 33)")));
    QVERIFY (!t.finish (true).valid);    // una riga sola per apertura
  }

  // la radio di prima, ancora in avvio nel suo thread, e la radio del solo PTT (numero 0) non toccano i passaggi
  void otherRigsAreIgnored ()
  {
    OpenTiming t;
    t.begin ();
    t.queued (8);
    t.started (7);
    t.enter (Step::Port);
    t.started (0);
    t.enter (Step::Vfo);
    Step s {Step::Deliver};   // valore di partenza diverso da quelli attesi (e GCC: maybe-uninitialized)
    qint64 e {-1};
    QVERIFY (t.progress (&s, &e));
    QCOMPARE (int (s), int (Step::Queue));
    t.started (8);
    t.closed (99);                       // chiusura arrivata dopo l'avvio: non e' della radio di prima
    t.enter (Step::Server);
    t.started (0);                       // PTT su un'altra porta: l'apertura resta la nostra
    t.enter (Step::Port);
    auto const r = t.finish (false);
    QCOMPARE (r.closing, qint64 (-1));
    QCOMPARE (int (r.last), int (Step::Port));   // un guasto dice dove si e' fermata
    QCOMPARE (ms (r, Step::Vfo), qint64 (-1));
  }

  void aNewOpeningForgetsTheOldOne ()
  {
    OpenTiming t;
    t.begin ();
    t.queued (1);
    t.started (1);
    t.enter (Step::Port);
    QTest::qSleep (30);
    t.begin ();
    t.enter (Step::Vfo);                 // la radio vecchia non ha ancora finito
    auto const r = t.finish (false);
    QCOMPARE (r.steps.size (), 1);
    QCOMPARE (int (r.last), int (Step::Prepare));
  }

  // TCI: una radio che si dice in linea a meta' apertura non chiude la misura; un guasto si', col passaggio giusto
  void onlineHalfwayDoesNotCloseTheMeasure ()
  {
    OpenTiming t;
    Step s {Step::Deliver};   // valore di partenza diverso da quelli attesi (e GCC: maybe-uninitialized)
    qint64 e {-1};
    t.begin ();
    QVERIFY (!t.finish (true).valid);
    t.queued (3);
    t.started (3);
    QVERIFY (t.progress (&s, &e));
    QCOMPARE (int (s), int (Step::Start));
    t.enter (Step::Server);
    QVERIFY (!t.finish (true).valid);
    QVERIFY (t.progress (&s, &e));
    t.enter (Step::Deliver);
    t.enter (Step::Audio);               // la radio vecchia finisce dopo: non riapre la nostra
    auto const ok = t.finish (true);
    QVERIFY (ok.valid);
    QCOMPARE (int (ok.last), int (Step::Deliver));

    t.begin ();
    t.queued (4);
    t.started (4);
    t.enter (Step::Server);
    QVERIFY (!t.finish (true).valid);
    auto const failed = t.finish (false);
    QVERIFY (failed.valid);
    QCOMPARE (int (failed.last), int (Step::Server));
  }

  void everyStepHasAName ()
  {
    for (int i = 0; i <= int (Step::Deliver); ++i)
      QVERIFY (QByteArray {OpenTiming::name (Step (i))} != "?");
  }
};

QTEST_APPLESS_MAIN (TestNbmCatTiming)
#include "test_nbm_cat_timing.moc"
