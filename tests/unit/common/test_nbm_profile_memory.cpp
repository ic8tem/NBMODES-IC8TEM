#include <QtTest>
#include "widgets/NbmProfileMemory.hpp"

class TestNbmProfileMemory : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void keepsEverythingWhenFewPeriods ()
  {
    QStringList b {"151900 -9 CQ A", "151915 -5 CQ B", "151930 Tx X"};
    QCOMPARE (nbm::prof::firstKept (b), 0);
  }
  void keepsLastFourPeriods ()
  {
    QStringList b {"151800 a", "151800 b", "151815 c", "151830 d", "151830 e", "151845 f", "151900 g", "151915 h"};
    // periodi piu' recenti: 151915, 151900, 151845, 151830 -> si butta da 151815 in giu'
    QCOMPARE (nbm::prof::firstKept (b), 3);   // tiene da «151830 d»
  }
  void separatorsFollowTheirPeriod ()
  {
    QStringList b {"151800 a", "151815 b", "151830 c", "------ 2026-12-12 ------", "151845 d", "151900 e", "151915 f"};
    QCOMPARE (nbm::prof::firstKept (b), 2);   // tiene 151830, separatore, 151845, 151900, 151915
  }
  void emptyAndNoStamps ()
  {
    QCOMPARE (nbm::prof::firstKept (QStringList {}), 0);
    QCOMPARE (nbm::prof::firstKept (QStringList {"abc", "def"}), 0);
  }
};

QTEST_APPLESS_MAIN (TestNbmProfileMemory)
#include "test_nbm_profile_memory.moc"
