// IC8TEM-Claude (6/12, COMMIT-MANCANTI voce 37, JTDX-2 «nascondi il proprio continente»): prove del filtro
// delle decodifiche (logbook/NbmFilters.hpp) con il continente del mio nominativo.
#include <QtTest>
#include "logbook/NbmFilters.hpp"

class TestNbmDecodeFilter : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void hidesMyContinentOnly ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("EU");
    QVERIFY (!f.accept ("JN70", "EU", "Italy", "I", true));
    QVERIFY (!f.accept ({}, "eu", "Germany", "DL", true));            // maiuscole e minuscole
    QVERIFY (f.accept ("PM95", "AS", "Japan", "JA", true));
    QVERIFY (f.accept ("FN31", "NA", "United States", "K", true));
    QVERIFY (f.accept ({}, {}, {}, {}, true));                        // continente sconosciuto: si mostra
  }

  void offOrUnknownDoesNotHide ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.myContinent = QStringLiteral ("EU");
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", true));            // casella spenta
    f.hideMyContinent = true;
    f.myContinent.clear ();
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", true));            // mio continente non noto
    f.myContinent = QStringLiteral ("EU");
    f.enabled = false;
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", true));            // filtri spenti
  }

  void combinesWithContinentPills ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("EU");
    f.continents = {QStringLiteral ("EU"), QStringLiteral ("AS")};
    QVERIFY (!f.accept ("JN70", "EU", "Italy", "I", true));           // la pillola EU accesa non basta
    QVERIFY (f.accept ("PM95", "AS", "Japan", "JA", true));
    QVERIFY (!f.accept ("FN31", "NA", "United States", "K", true));   // NA non ammesso dalle pillole
  }
};

QTEST_GUILESS_MAIN (TestNbmDecodeFilter)
#include "test_nbm_decode_filter.moc"
