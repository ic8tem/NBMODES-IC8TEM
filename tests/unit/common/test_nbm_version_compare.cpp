// IC8TEM-Claude (6/12, V2 in REQUISITI: «versioni in ordine anche con rc o collaudo (rc1 < rc2 < finale,
// 1.0.3 < 1.0.4 < 1.0.10)»): prova dell'ordine delle versioni usato dagli aggiornamenti silenziosi.
#include <QtTest>
#include "widgets/NbmVersionCompare.hpp"

using nbm::version::compare;
using nbm::version::suffixOf;

class TestNbmVersionCompare : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void ordered_data ()
  {
    QTest::addColumn<QString> ("older");
    QTest::addColumn<QString> ("newer");
    QTest::newRow ("rc1<rc2") << "1.0.4-rc1" << "1.0.4-rc2";
    QTest::newRow ("rc2<finale") << "1.0.4-rc2" << "1.0.4";
    QTest::newRow ("rc9<rc10") << "1.0.4-rc9" << "1.0.4-rc10";
    QTest::newRow ("rc5d<rc5e") << "1.0.4-rc5d" << "1.0.4-rc5e";
    QTest::newRow ("rc5<rc5a") << "1.0.4-rc5" << "1.0.4-rc5a";
    QTest::newRow ("rc5z<rc5aa") << "1.0.4-rc5z" << "1.0.4-rc5aa";
    QTest::newRow ("1.0.3<1.0.4") << "1.0.3" << "1.0.4";
    QTest::newRow ("1.0.4<1.0.10") << "1.0.4" << "1.0.10";
    QTest::newRow ("1.3.9<1.3.10") << "1.3.9" << "1.3.10";
    QTest::newRow ("1.3.31<1.3.32") << "1.3.31" << "1.3.32";
    QTest::newRow ("1.2.3<1.3.0") << "1.2.3" << "1.3.0";
    QTest::newRow ("finale<rc-successiva") << "1.0.3" << "1.0.4-rc1";
    QTest::newRow ("1.3<1.3.1") << "1.3" << "1.3.1";
    QTest::newRow ("v-prefisso") << "v1.3.31" << "1.3.32";
    QTest::newRow ("rc-maiuscolo") << "1.0.4-RC1" << "1.0.4-rc2";
  }

  void ordered ()
  {
    QFETCH (QString, older);
    QFETCH (QString, newer);
    QVERIFY2 (compare (older, newer) < 0, qPrintable (older + " < " + newer));
    QVERIFY2 (compare (newer, older) > 0, qPrintable (newer + " > " + older));
    QCOMPARE (compare (older, older), 0);
  }

  void equal_versions ()
  {
    QCOMPARE (compare ("v1.3.32", "1.3.32"), 0);
    QCOMPARE (compare ("1.3.0", "1.3"), 0);
    // il suffisso non conta nell'ordine: lo filtra a parte suffixOf
    QCOMPARE (compare ("1.3.32-local", "1.3.32"), 0);
    QCOMPARE (compare ("1.0.4-rc1-h5", "1.0.4-rc1"), 0);
  }

  void suffixes ()
  {
    QCOMPARE (suffixOf ("1.0.4"), QString {});
    QCOMPARE (suffixOf ("1.0.4-rc1"), QString {});
    QCOMPARE (suffixOf ("1.0.4-rc1-h5"), QString {"-h5"});
    QCOMPARE (suffixOf ("1.3.32-local"), QString {"-local"});
    QCOMPARE (suffixOf ("v1.3.3-collaudo"), QString {"-collaudo"});
  }
};

QTEST_GUILESS_MAIN (TestNbmVersionCompare)
#include "test_nbm_version_compare.moc"
