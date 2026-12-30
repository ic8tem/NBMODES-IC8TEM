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
  // voce 845, DK5EW: due profili leggeri coi nomi delle radio e lo stesso nominativo
  void labels ()
  {
    QList<Profile> const radios {{"IC-9700", "DK5EW", "JN48MB"}, {"FTDX10", "DK5EW", "JN48mb"}};
    QCOMPARE (label (radios, 0, 1), QString {"IC-9700"});          // un solo profilo completo: come prima
    QCOMPARE (label (radios, 1, 2), QString {"DK5EW"});            // il nome della radio lo dice il completo
    QList<Profile> const places {{"Casa", "IC8TEM", "JN70"}, {"Monte", "ic8tem", "JN71"}, {"Club", "IQ8XX", "JN70"}};
    QCOMPARE (label (places, 1, 2), QString {"Monte"});            // stesso nominativo, altro locatore: serve il nome
    QCOMPARE (label (places, 2, 2), QString {"IQ8XX"});
    QCOMPARE (label ({{"Senza", "", ""}}, 0, 3), QString {"Senza"});
    QCOMPARE (label (places, 7, 2), QString {});
  }
  void turnedIntoFull ()
  {
    QList<Profile> list {{"IC-9700", "DK5EW", "JN48MB"}, {"FTDX10", "DK5EW", "JN48MB"}, {"Club", "DL0XX", "JN48"}};
    QCOMPARE (movedToFull (list, 0), 0);
    QCOMPARE (list, (QList<Profile> {{"FTDX10", "DK5EW", "JN48MB"}, {"Club", "DL0XX", "JN48"}}));
    // l'ultimo con quel nominativo resta: lo usano ancora gli altri profili
    QCOMPARE (movedToFull (list, 0), 0);
    QCOMPARE (list, (QList<Profile> {{"DK5EW", "DK5EW", "JN48MB"}, {"Club", "DL0XX", "JN48"}}));
    QCOMPARE (movedToFull (list, 5), 5);
    QCOMPARE (list.size (), 2);
    list = {{"DL0XX", "IQ8XX", "JN70"}, {"Club", "DL0XX", "JN48"}};
    QCOMPARE (movedToFull (list, 1), 1);
    QCOMPARE (list[1].name, QString {"DL0XX (2)"});                // il nome e' gia' di un altro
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
  // ---- voce 650: un elenco solo per tutti i profili completi ----
  // .ini di una versione di prima con due Configurazioni, ognuna col suo elenco: si uniscono, senza doppioni e senza perderne
  void oneListForAll ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QSettings s {dir.filePath ("p.ini"), QSettings::IniFormat};
    auto const other = QStringLiteral ("MultiSettings/QO-100/NBM/SubProfiles");
    QList<Profile> const here {{"Casa", "IC8TEM", "JN35"}, {"Club", "IU1TKT", "JN45"}};
    saveListAt (&s, kGroup, here);
    s.setValue ("NBM/SubProfiles/Active", 1);
    saveListAt (&s, other, {{"casa mia", "ic8tem", "jn35"}, {"Club", "IC8TEM/P", "JN44"}, {"Vuoto", "", ""}});
    QVERIFY (!sharedReady (&s));
    QCOMPARE (loadList (&s), here);                     // prima di unirli: come nella versione di prima
    QVERIFY (shareLists (&s, {"QO-100"}));
    QVERIFY (sharedReady (&s));
    QList<Profile> const all {{"Casa", "IC8TEM", "JN35"}, {"Club", "IU1TKT", "JN45"}, {"Club (2)", "IC8TEM/P", "JN44"}};
    QCOMPARE (loadList (&s), all);
    QCOMPARE (loadActive (&s, all.size ()), 1);         // l'attivo resta lui
    QCOMPARE (loadListAt (&s, kGroup), here);           // quelli di prima restano per chi torna a una versione vecchia
    QCOMPARE (loadListAt (&s, other).size (), 3);
    QVERIFY (!shareLists (&s, {"QO-100"}));             // al giro dopo niente di nuovo
    QCOMPARE (loadList (&s), all);

    // uno tolto non torna fuori dall'elenco dell'altro profilo
    saveAll (&s, all.mid (0, 2), 0);
    QVERIFY (!shareLists (&s, {"QO-100"}));
    QCOMPARE (loadList (&s), all.mid (0, 2));
    // uno aggiunto con una versione vecchia, che scrive solo in NBM/SubProfiles, entra
    saveListAt (&s, kGroup, {{"Casa", "IC8TEM", "JN35"}, {"Club", "IU1TKT", "JN45"}, {"Nuovo", "IK1XYZ", "JN44"}});
    QVERIFY (shareLists (&s, {"QO-100"}));
    QCOMPARE (loadList (&s).size (), 3);
    QCOMPARE (loadList (&s).last ().call, QString {"IK1XYZ"});
  }
  // profilo copiato in un'istanza nuova (--config con --rig-name): arriva gia' segnato come unito, ma qui l'elenco comune non c'e'
  void listOfACopiedProfile ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QSettings s {dir.filePath ("p.ini"), QSettings::IniFormat};
    QList<Profile> const mine {{"Casa", "IC8TEM", "JN35"}, {"Portatile", "IC8TEM/P", "JN44"}};
    saveListAt (&s, kGroup, mine);
    s.setValue ("NBM/SubProfiles/Active", 1);
    s.setValue ("NBM/SubProfiles/Shared", textOf (mine));
    QVERIFY (shareLists (&s, {}));
    QVERIFY (sharedReady (&s));
    QCOMPARE (loadList (&s), mine);
    QCOMPARE (loadActive (&s, 2), 1);
  }
  void firstList ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QSettings s {dir.filePath ("p.ini"), QSettings::IniFormat};
    QVERIFY (!shareLists (&s, {}));                     // primo avvio: niente da unire e niente da scrivere
    QVERIFY (!sharedReady (&s));
    // un profilo senza nominativo e' il primo di chi non ha ancora scritto il suo: resta
    saveListAt (&s, kGroup, {{"Profilo 1", "", ""}});
    QVERIFY (shareLists (&s, {}));
    QCOMPARE (loadList (&s).size (), 1);
    // quello che si salva dopo va in tutti e due i posti
    saveAll (&s, {{"Casa", "IC8TEM", "JN35"}}, 0);
    QCOMPARE (loadListAt (&s, kGroup), loadListAt (&s, kShared));
    QVERIFY (!shareLists (&s, {}));
  }
  void findAndName ()
  {
    QList<Profile> const all {{"Casa", "IC8TEM", "JN35"}, {"Bis", "IC8TEM", "JN35"}, {"Club", "IU1TKT", "JN45"}};
    QCOMPARE (find (all, "ic8tem", "jn35"), 0);
    QCOMPARE (find (all, "IC8TEM", "JN35", 1), 1);      // due uguali: resta quello in uso
    QCOMPARE (find (all, "IU1TKT", "JN45", 0), 2);
    QCOMPARE (find (all, "IU1TKT", "JN46"), -1);        // altro locatore: e' un altro profilo
    QCOMPARE (find (all, "IU1TKT", "JN45", 7), 2);
    QCOMPARE (freeName (all, "Nuovo"), QString {"Nuovo"});
    QCOMPARE (freeName (all, "casa"), QString {"casa (2)"});
    QCOMPARE (freeName ({{"Casa", "", ""}, {"casa (2)", "", ""}}, "Casa"), QString {"Casa (3)"});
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
