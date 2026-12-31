// IC8TEM-Claude (31/12, voce 865, IC8TEM: «avvisi 10min 3min 1min»): fine della finestra comune della Luna in Q65 EME
#include <QtTest>

#include "widgets/NbmMoonEnd.hpp"

class TestNbmMoonEnd final : public QObject
{
  Q_OBJECT

private slots:
  void secondsLeft ()
  {
    using nbm::moonend::secondsLeft;
    auto const endsIn = [] (int end) {return [end] (int s) {return s < end;};};
    for (int const s : {1, 59, 60, 61, 180, 333, 599, 600}) QCOMPARE (secondsLeft (endsIn (s)), s);
    QCOMPARE (secondsLeft (endsIn (601)), -1);   // piu' di dieci minuti
    QCOMPARE (secondsLeft (endsIn (0)), -1);     // gia' finita, o mai cominciata
  }

  // tre avvisi in tutto, ognuno una volta sola, col controllo ogni 10 s
  void threeWarnings ()
  {
    nbm::moonend::Warner w;
    QList<QPair<int, int>> got;
    for (int left = 1200; left > -30; left -= 10)
      if (int const n = w.step ("W7GJ DN27", left > 600 || left <= 0 ? -1 : left)) got << qMakePair (n, left);
    QCOMPARE (got, (QList<QPair<int, int>> {{10, 600}, {3, 180}, {1, 60}}));
    QCOMPARE (w.step ("W7GJ DN27", 600), 10);   // il giorno dopo
  }

  void newDxStartsAgain ()
  {
    nbm::moonend::Warner w;
    QCOMPARE (w.step ("W7GJ DN27", 120), 3);
    QCOMPARE (w.step ("W7GJ DN27", 110), 0);
    QCOMPARE (w.step ("KL7X BP51", 110), 3);
    QCOMPARE (w.step ("KL7X BP51", 30), 1);
    QCOMPARE (w.step ("KL7X BP51", 20), 0);
  }
};

QTEST_APPLESS_MAIN (TestNbmMoonEnd)
#include "test_nbm_moon_end.moc"
