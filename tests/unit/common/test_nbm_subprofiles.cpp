#include <QtTest>
#include "widgets/NbmSubProfiles.hpp"

using namespace nbm::subprof;

class TestNbmSubProfiles : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void calls ()
  {
    QVERIFY (validCall ("IC8TEM"));
    QVERIFY (validCall ("ic8tem/p"));
    QVERIFY (validCall ("9K2GR"));
    QVERIFY (!validCall (""));
    QVERIFY (!validCall ("ABC"));
    QVERIFY (!validCall ("123"));
    QVERIFY (!validCall ("IC8 TEM"));
    QVERIFY (!validCall ("IC8TEM/"));
  }
  void grids ()
  {
    QVERIFY (validGrid ("JN35"));
    QVERIFY (validGrid ("jn35ab"));
    QVERIFY (!validGrid (""));
    QVERIFY (!validGrid ("JN3"));
    QVERIFY (!validGrid ("ZZ35"));
    QVERIFY (!validGrid ("JN35a"));
  }
  void normalize ()
  {
    auto const p = normalized ({" Casa ", " ic8tem ", "jn35AB"});
    QCOMPARE (p.name, QString {"Casa"});
    QCOMPARE (p.call, QString {"IC8TEM"});
    QCOMPARE (p.grid, QString {"JN35ab"});
  }
  void problems ()
  {
    QList<Profile> all {{"Casa", "IC8TEM", "JN35"}, {"Portatile", "IC8TEM/P", "JN35"}};
    QCOMPARE (problem ({"Nuovo", "IU1TKT", "JN35"}, all), QString {});
    QCOMPARE (problem ({" ", "IU1TKT", "JN35"}, all), QString {"name"});
    QCOMPARE (problem ({"casa", "IU1TKT", "JN35"}, all), QString {"name-used"});
    QCOMPARE (problem ({"Casa", "IU1TKT", "JN35"}, all, 0), QString {});   // modifico me stesso
    QCOMPARE (problem ({"Nuovo", "XX", "JN35"}, all), QString {"call"});
    QCOMPARE (problem ({"Nuovo", "IU1TKT", "XX"}, all), QString {"grid"});
  }
  void removal ()
  {
    QCOMPARE (activeAfterRemove (1, 0), -1);
    QCOMPARE (activeAfterRemove (3, 0), 0);
    QCOMPARE (activeAfterRemove (3, 2), 1);
    QCOMPARE (activeAfterRemove (3, 1), 1);
  }
};

QTEST_APPLESS_MAIN (TestNbmSubProfiles)
#include "test_nbm_subprofiles.moc"
