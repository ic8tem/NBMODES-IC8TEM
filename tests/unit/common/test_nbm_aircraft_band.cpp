// IC8TEM-Claude (22/12, voce 603): il calcolo degli aerei lavora solo dai 2 metri in su e mai su QO-100
#include <QtTest>

#include "models/Bands.hpp"
#include "widgets/NbmAircraftBand.hpp"

using namespace nbm;

class TestNbmAircraftBand : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void bordi ()
  {
    QCOMPARE (aircraftBand (0), AircraftBand::Below2m);              // frequenza non ancora nota
    QCOMPARE (aircraftBand (14074000), AircraftBand::Below2m);
    QCOMPARE (aircraftBand (50313000), AircraftBand::Below2m);       // prima della 603 qui si calcolava
    QCOMPARE (aircraftBand (70154000), AircraftBand::Below2m);
    QCOMPARE (aircraftBand (143999999), AircraftBand::Below2m);
    QCOMPARE (aircraftBand (144000000), AircraftBand::Ok);
    QCOMPARE (aircraftBand (144174000), AircraftBand::Ok);
    QCOMPARE (aircraftBand (432174000), AircraftBand::Ok);
    QCOMPARE (aircraftBand (1296174000), AircraftBand::Ok);
    QCOMPARE (aircraftBand (2320174000LL), AircraftBand::Ok);        // 13 cm terrestre
    QCOMPARE (aircraftBand (10368174000LL), AircraftBand::Ok);       // 3 cm terrestre
    QCOMPARE (aircraftBand (24048174000LL), AircraftBand::Ok);
  }

  void qo100 ()
  {
    QCOMPARE (aircraftBand (10489540000LL), AircraftBand::Qo100);    // discesa
    QCOMPARE (aircraftBand (10489500000LL), AircraftBand::Qo100);
    QCOMPARE (aircraftBand (10490000000LL), AircraftBand::Qo100);
    QCOMPARE (aircraftBand (10489499999LL), AircraftBand::Ok);
    QCOMPARE (aircraftBand (10490000001LL), AircraftBand::Ok);
    QCOMPARE (aircraftBand (2400040000LL), AircraftBand::Qo100);     // salita
    QCOMPARE (aircraftBand (2400500001LL), AircraftBand::Ok);
    QCOMPARE (aircraftBand (739540000), AircraftBand::Qo100);        // uscita dell'LNB di serie
  }

  void coppie ()
  {
    for (auto const& p : crossband::builtIn ())
      {
        QVERIFY (crossband::engaged (p, p.rxDial));
        auto const atteso = p.id.startsWith (QLatin1String {"qo100-"}) ? AircraftBand::Qo100
          : p.id == QLatin1String {"rs44"} ? AircraftBand::Ok : AircraftBand::Below2m;   // 160 m Asia
        QCOMPARE (aircraftBand (p.rxDial, &p), atteso);
      }
    // coppia personale sulla media frequenza: conta il nome del satellite, scritto in qualunque modo
    for (auto const * nome : {"QO-100", "qo100", "QO 100"})
      {
        auto const p = crossband::custom (crossband::Kind::Offset, 432540000, 1967500000, 0, 0, QString::fromLatin1 (nome));
        QCOMPARE (aircraftBand (432540000, &p), AircraftBand::Qo100);
      }
    QCOMPARE (aircraftBand (432540000), AircraftBand::Ok);           // la stessa frequenza senza la coppia
    auto const altro = crossband::custom (crossband::Kind::Offset, 145900000, 290000000, 0, 0, QStringLiteral ("AO-7"));
    QCOMPARE (aircraftBand (145900000, &altro), AircraftBand::Ok);
  }

  // IC8TEM-Claude (22/12, voce 660): 435,610-435,670 e' la banda RS-44 solo quando RS-44 e' accesa; per gli altri resta 70cm
  void bandaRs44 ()
  {
    Bands const bande;
    for (quint64 const hz : {435609999ull, 435610000ull, 435612000ull, 435670000ull, 435670001ull, 432174000ull})
      {
        QCOMPARE (bande.find (Bands::Frequency (hz)), QStringLiteral ("70cm"));
        Bands::rs44 (true);
        QCOMPARE (bande.find (Bands::Frequency (hz)),
                  hz >= 435610000 && hz <= 435670000 ? QStringLiteral ("RS-44") : QStringLiteral ("70cm"));
        Bands::rs44 (false);
      }
    QCOMPARE (Bands::adif (QStringLiteral ("RS-44")), QStringLiteral ("70cm"));   // nel log mai un nome che non e' ADIF
    QCOMPARE (Bands::adif (QStringLiteral ("QO-100")), QStringLiteral ("3cm"));
    QCOMPARE (Bands::adif (QStringLiteral ("2m")), QStringLiteral ("2m"));
  }

  // stesso confine della tabella delle bande del programma, banda per banda
  void tabellaDelleBande ()
  {
    Bands const bande;
    int ok = 0;
    for (qint64 const hz : {1840000LL, 3573000LL, 7074000LL, 14074000LL, 21074000LL, 28074000LL, 40680000LL, 50313000LL,
                            70154000LL, 144174000LL, 222065000LL, 432174000LL, 902065000LL, 1296174000LL, 2320174000LL,
                            3400065000LL, 5760065000LL, 10368174000LL, 10489540000LL, 24048174000LL, 47088174000LL})
      {
        auto const banda = bande.find (Bands::Frequency (hz));
        QVERIFY2 (!banda.isEmpty (), qPrintable (QString::number (hz)));
        bool const atteso = bande.find (banda) >= bande.find (QStringLiteral ("2m")) && banda != QLatin1String {"QO-100"};
        QVERIFY2 ((aircraftBand (hz) == AircraftBand::Ok) == atteso, qPrintable (banda));
        ok += atteso;
      }
    QCOMPARE (ok, 11);
  }
};

QTEST_GUILESS_MAIN (TestNbmAircraftBand)
#include "test_nbm_aircraft_band.moc"
