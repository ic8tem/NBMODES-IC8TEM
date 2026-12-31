// IC8TEM-Claude (30/12, voce 904): avviso «MSK144 lento, stringi F Tol»
#include <QtTest>
#include "widgets/NbmMskSlow.hpp"

class TestNbmMskSlow : public QObject
{
  Q_OBJECT
  static int run (nbm::MskSlow & s, double ms, int ftol, int blocks)
  {
    int told = 0;
    for (int i = 0; i < blocks; ++i) told += s.observe (ms, ftol);
    return told;
  }
private Q_SLOTS:
  void fast_pc_never_told ()
  {
    nbm::MskSlow s;
    QCOMPARE (run (s, 40, 500, 2000), 0);
  }
  void slow_pc_told_once ()
  {
    nbm::MskSlow s;
    QCOMPARE (run (s, 220, 500, nbm::MskSlow::kBlocks - 1), 0);
    QVERIFY (s.observe (220, 500));
    QCOMPARE (s.meanMs (), 220);
    QCOMPARE (run (s, 220, 500, 2000), 0);
  }
  void narrower_and_still_slow_told_again_but_not_below_100 ()
  {
    nbm::MskSlow s;
    QCOMPARE (run (s, 280, 500, 200), 1);
    QCOMPARE (run (s, 200, 200, 200), 1);
    QCOMPARE (run (s, 280, 500, 200), 0);     // di nuovo largo: lo sa gia'
    QCOMPARE (run (s, 200, 100, 200), 0);
    QCOMPARE (run (s, 200, 50, 200), 0);
  }
  void short_bursts_do_not_count ()
  {
    nbm::MskSlow s;
    int told = 0;
    for (int i = 0; i < 2000; ++i) told += s.observe (i % 4 ? 60 : 280, 500);
    QCOMPARE (told, 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmMskSlow)
#include "test_nbm_msk_slow.moc"
