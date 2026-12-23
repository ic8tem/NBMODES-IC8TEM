// IC8TEM-Claude (23/12, voce 685): nomi dei paesi scritti a mano nella finestra Filtri (logbook/NbmTerritory.hpp)

#include <QtTest>

#include "logbook/NbmTerritory.hpp"

class TestNbmTerritory final
  : public QObject
{
  Q_OBJECT

  Q_SLOT void territories_data ()
  {
    QTest::addColumn<QString> ("written");
    QTest::addColumn<QString> ("shortName");
    QTest::addColumn<QString> ("fullName");
    QTest::addColumn<bool> ("matches");
    auto row = [] (char const * w, char const * s, char const * f, bool m) {QTest::addRow ("%s / %s", w, f) << w << s << f << m;};
    row ("U.S.A.", "U.S.A.", "United States", true);
    row ("United States", "U.S.A.", "United States", true);
    row ("italy", "Italy", "Italy", true);
    row ("EU Russia", "EU Russia", "European Russia", true);
    row ("european russia", "EU Russia", "European Russia", true);
    row ("russia", "AS Russia", "Asiatic Russia", true);
    row ("Russ", "EU Russia", "European Russia", true);      // un pezzo con le stesse maiuscole: come prima
    row ("Guinea ", "Guinea", "Guinea", true);
    row ("Oman", "Romania", "Romania", false);
    row ("oman", "Romania", "Romania", false);
    row ("mali", "Somalia", "Somalia", false);
    row ("United States", "EU Russia", "European Russia", false);
    row ("", "Italy", "Italy", false);
    row (" ", "S. Africa", "South Africa", false);
    row ("Italy", "", "", false);
  }

  Q_SLOT void territories ()
  {
    QFETCH (QString, written);
    QFETCH (QString, shortName);
    QFETCH (QString, fullName);
    QTEST (nbm::territoryMatches (written, shortName, fullName), "matches");
  }

  Q_SLOT void countryLists ()
  {
    QStringList const known {"EU RUSSIA", "SAN MARINO", "PAPUA NEW GUINEA", "GUINEA", "ITALY"};
    auto const parse = [&] (char const * text) {
        return nbm::parseCountryList (text, [&] (QString const& n) {return known.contains (n, Qt::CaseInsensitive);}).join ('|');
      };
    QCOMPARE (parse ("Italy, OH, SP"), QString {"ITALY|OH|SP"});
    QCOMPARE (parse ("EU Russia; Papua New Guinea"), QString {"EU RUSSIA|PAPUA NEW GUINEA"});
    QCOMPARE (parse ("DL OK HB9"), QString {"DL|OK|HB9"});                       // gli elenchi gia' scritti con gli spazi
    QCOMPARE (parse ("DL  San   Marino OK\nItaly"), QString {"DL|SAN MARINO|OK|ITALY"});
    QCOMPARE (parse (" , ;"), QString {});
    QCOMPARE (nbm::parseCountryList ("EU Russia", {}), (QStringList {"EU", "RUSSIA"}));   // cty.dat non ancora letto
  }
};

QTEST_MAIN (TestNbmTerritory)
#include "test_nbm_territory.moc"
