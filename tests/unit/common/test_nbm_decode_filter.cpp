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

  // IC8TEM-Claude (8/12, osservazione O5): rapporti e 73 non hanno un locatore; il DX in corso passa sempre
  void senderAndGridCleaned ()
  {
    QString call {"<NY0V>"}, grid {"R-10"};
    nbm::filterSenderAndGrid (call, grid);
    QCOMPARE (call, QString {"NY0V"});
    QVERIFY (grid.isEmpty ());
    for (auto const& g : {"73", "RR73", "RRR", "-15"})
      {
        QString c {"NY0V"}, gg {QString::fromLatin1 (g)};
        nbm::filterSenderAndGrid (c, gg);
        QVERIFY2 (gg.isEmpty (), g);
      }
    QString c2 {"NY0V"}, g2 {"EN34"};
    nbm::filterSenderAndGrid (c2, g2);
    QCOMPARE (g2, QString {"EN34"});
    QString c3 {"..."}, g3;
    nbm::filterSenderAndGrid (c3, g3);
    QVERIFY (c3.isEmpty ());
  }

  void currentDxAlwaysPasses ()
  {
    auto const base = [] (QString const& c) {return c.section ('/', 0, 0);};
    QStringList const dx {"NY0V", QString {}};
    QVERIFY (nbm::involvesCurrentDx ("IK1XYZ NY0V RR73", dx, +base));
    QVERIFY (nbm::involvesCurrentDx ("CQ NY0V/P EN34", dx, +base));
    QVERIFY (nbm::involvesCurrentDx ("<NY0V> K1ABC -12", dx, +base));
    QVERIFY (!nbm::involvesCurrentDx ("IK1XYZ NY0VA RR73", dx, +base));
    QVERIFY (!nbm::involvesCurrentDx ("CQ K1ABC FN31", QStringList {QString {}, QString {}}, +base));
  }

};

QTEST_GUILESS_MAIN (TestNbmDecodeFilter)
#include "test_nbm_decode_filter.moc"
