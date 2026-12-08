// IC8TEM-Claude (6/12, V2 in REQUISITI: «versioni in ordine anche con rc o collaudo (rc1 < rc2 < finale,
// 1.0.3 < 1.0.4 < 1.0.10)»): prova dell'ordine delle versioni usato dagli aggiornamenti silenziosi.
#include <QtTest>
#include "widgets/NbmVersionCompare.hpp"

using nbm::version::compare;
using nbm::version::suffixOf;
using nbm::version::isDev;
using nbm::version::channelSuffix;
using nbm::version::channelAccepts;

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

  // voce 29 (V2, decisione IC8TEM 8/12: «canale sviluppo»): le build di sviluppo vedono solo le release -dev,
  // le altre build non le vedono mai; il suffisso (-local, -h5) resta separato come prima
  void dev_releases ()
  {
    QVERIFY (isDev ("1.5.1-dev"));
    QVERIFY (isDev ("v1.5.1-rc2-dev"));
    QVERIFY (isDev ("1.5.1-rc2-local-dev"));
    QVERIFY (isDev ("1.5.1-RC2-DEV"));
    QVERIFY (!isDev ("1.5.1"));
    QVERIFY (!isDev ("1.5.1-rc2"));
    QVERIFY (!isDev ("1.5.1-local"));
    QVERIFY (!isDev ("1.5.1-devel"));
    QCOMPARE (channelSuffix ("1.5.1-rc2-local-dev"), QString {"-local"});
    QCOMPARE (channelSuffix ("1.5.1-dev"), QString {});
    QCOMPARE (channelSuffix ("1.5.1-local"), QString {"-local"});
    // l'ordine non cambia con -dev
    QVERIFY (compare ("1.5.1-rc1-dev", "1.5.1-rc2-dev") < 0);
    QVERIFY (compare ("1.5.1-rc2-dev", "1.5.1-dev") < 0);
  }

  void channels_data ()
  {
    QTest::addColumn<QString> ("channel");
    QTest::addColumn<QString> ("current");
    QTest::addColumn<QString> ("tag");
    QTest::addColumn<bool> ("draft");
    QTest::addColumn<bool> ("pre");
    QTest::addColumn<bool> ("accepted");
    // stabile: solo pubbliche, mai -dev
    QTest::newRow ("stabile pubblica") << "stabile" << "1.5.0" << "1.5.1" << false << false << true;
    QTest::newRow ("stabile bozza") << "stabile" << "1.5.0" << "1.5.1-rc1" << true << false << false;
    QTest::newRow ("stabile pre") << "stabile" << "1.5.0" << "1.5.1-rc1" << false << true << false;
    QTest::newRow ("stabile dev") << "stabile" << "1.5.0" << "1.5.2-dev" << false << false << false;
    // collaudo: anche bozze e pre-release, mai -dev
    QTest::newRow ("collaudo bozza") << "collaudo" << "1.5.0" << "1.5.1-rc1" << true << false << true;
    QTest::newRow ("collaudo pubblica") << "collaudo" << "1.5.0" << "1.5.1" << false << false << true;
    QTest::newRow ("collaudo dev") << "collaudo" << "1.5.0" << "1.5.1-rc1-dev" << true << false << false;
    QTest::newRow ("collaudo local") << "collaudo" << "1.5.0-local" << "1.5.1-local" << true << false << true;
    QTest::newRow ("collaudo local dev") << "collaudo" << "1.5.0-local" << "1.5.1-local-dev" << true << false << false;
    QTest::newRow ("collaudo suffisso diverso") << "collaudo" << "1.5.0-local" << "1.5.1" << false << false << false;
    // sviluppo: solo -dev, bozze comprese, mai le altre
    QTest::newRow ("sviluppo dev") << "sviluppo" << "1.5.0" << "1.5.1-rc1-dev" << true << false << true;
    QTest::newRow ("sviluppo dev pubblica") << "sviluppo" << "1.5.0" << "1.5.1-dev" << false << false << true;
    QTest::newRow ("sviluppo pubblica") << "sviluppo" << "1.5.0" << "1.5.1" << false << false << false;
    QTest::newRow ("sviluppo collaudo") << "sviluppo" << "1.5.0" << "1.5.1-rc1" << true << false << false;
    QTest::newRow ("sviluppo local dev") << "sviluppo" << "1.5.0-local" << "1.5.1-rc1-local-dev" << true << false << true;
    QTest::newRow ("sviluppo local, dev senza local") << "sviluppo" << "1.5.0-local" << "1.5.1-dev" << false << false << false;
    QTest::newRow ("sviluppo da una dev") << "sviluppo" << "1.5.1-rc1-dev" << "1.5.1-rc2-dev" << true << false << true;
  }

  void channels ()
  {
    QFETCH (QString, channel);
    QFETCH (QString, current);
    QFETCH (QString, tag);
    QFETCH (bool, draft);
    QFETCH (bool, pre);
    QFETCH (bool, accepted);
    QCOMPARE (channelAccepts (channel, current, tag, draft, pre), accepted);
  }
};

QTEST_GUILESS_MAIN (TestNbmVersionCompare)
#include "test_nbm_version_compare.moc"
