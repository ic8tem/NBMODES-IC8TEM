#include <QtTest>
#include <QTemporaryDir>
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
    QVERIFY (validGrid ("JN35ab12"));
    QVERIFY (validGrid ("JN35ab12cd"));
    QVERIFY (!validGrid ("JN35ab12c"));
    QCOMPARE (normalized ({"x", "IC8TEM", "jn35ab12CD"}).grid, QString {"JN35ab12cd"});
    QCOMPARE (normalized ({"x", "IC8TEM", "jn35ab12"}).grid, QString {"JN35ab12"});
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
  void saveAndReload ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const file = dir.filePath ("p.ini");
    QList<Profile> const list {{"Casa", "IC8TEM", "JN35"}, {"Portatile & co", "IC8TEM/P", "JN35ab"}, {"Club", "IU1TKT", "JN45"}};
    {
      QSettings s {file, QSettings::IniFormat};
      saveAll (&s, list, 1);
    }
    QSettings s {file, QSettings::IniFormat};
    QCOMPARE (loadList (&s), list);
    QCOMPARE (loadActive (&s, 3), 1);
    // si riscrive con meno profili: i vecchi non restano
    saveAll (&s, list.mid (0, 2), 5);
    QCOMPARE (loadList (&s).size (), 2);
    QCOMPARE (loadActive (&s, 2), 0);   // indice fuori elenco: il primo
    QCOMPARE (loadActive (&s, 0), 0);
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
