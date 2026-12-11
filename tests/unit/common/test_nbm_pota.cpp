// IC8TEM-Claude (10/12, voce 154): spot POTA nella finestra del cluster. Lettura del JSON di api.pota.app/spot/activator
// da un file finto salvato nei test (pota-activator-finto.json, nominativi inventati): niente rete.
#include <QtTest>

#include <QFile>

#include "widgets/NbmPota.hpp"

class TestNbmPota : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void parseSample ()
  {
    QFile f {QStringLiteral (POTA_SAMPLE)};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QString error {"x"};
    auto const list = nbm::pota::parse (f.readAll (), &error);
    QVERIFY (error.isEmpty ());
    QStringList calls;
    for (auto const& s : list) calls << s.spot.dx;
    // fuori: «invalid», scaduto, senza attivatore, frequenza non numerica, attivatore con spazi e HTML, non oggetto
    QCOMPARE (calls, (QStringList {"K1ABC", "W2XYZ", "IZ8XXX/P", "DL9ZZZ", "G4QQQ"}));

    auto const& a = list[0];
    QCOMPARE (a.spot.kHz, 7254.0);
    QCOMPARE (a.spot.band (), QString {"40m"});
    QCOMPARE (a.spot.utc, QDateTime (QDate {2026, 12, 10}, QTime {21, 56, 56}, Qt::UTC));
    QCOMPARE (a.spot.grid, QString {"EM18bc"});
    QCOMPARE (a.spot.spotter, QString {"K1ABC"});
    QCOMPARE (a.reference, QString {"US-2351"});
    QCOMPARE (a.mode, QString {"SSB"});
    QCOMPARE (a.spot.comment, QString {"US-2351 SSB Parco di Prova Uno (US-KS) · qrt - grazie a tutti"});
    QCOMPARE (nbm::pota::modeKey (a.mode), QString {"CW/SSB"});

    QCOMPARE (list[1].spot.kHz, 14046.5);
    QCOMPARE (list[1].spot.band (), QString {"20m"});
    QCOMPARE (list[1].spot.spotter, QString {"N0CALL-#"});

    QCOMPARE (list[2].spot.band (), QString {"6m"});
    QCOMPARE (list[2].spot.grid, QString {"JN70"});                    // grid6 vuoto: grid4
    QCOMPARE (nbm::pota::modeKey (list[2].mode), QString {"FT8"});
    QCOMPARE (list[2].spot.comment, QString {"IT-0123 FT8 Parco Nazionale Finto (IT-CM)"});

    QCOMPARE (list[3].spot.kHz, 144174.0);                              // frequenza come numero
    QCOMPARE (list[3].spot.band (), QString {"2m"});
    QCOMPARE (list[3].spot.utc, QDateTime (QDate {2026, 12, 10}, QTime {22, 10, 0}, Qt::UTC));   // con la «Z»
    QCOMPARE (list[3].spot.grid, QString {"JN58td"});
    QCOMPARE (list[3].park, QString {"Wald"});                         // «name» vuoto: «parkName»
    QCOMPARE (nbm::pota::modeKey (list[3].mode), QString {"FT8"});     // FT4 col filtro FT8

    QCOMPARE (list[4].spot.band (), QString {"70cm"});
    QCOMPARE (list[4].spot.grid, QString {"IO91"});
    QCOMPARE (nbm::pota::modeKey (list[4].mode), QString {"CW/SSB"});  // modo vuoto
    QCOMPARE (list[4].spot.comment, QString {"GB-0001 Parco Inglese (GB-ENG)"});
  }

  void badInput ()
  {
    QString error;
    QVERIFY (nbm::pota::parse ("<html>errore 502</html>", &error).isEmpty ());
    QVERIFY (!error.isEmpty ());
    QVERIFY (nbm::pota::parse ("{\"message\": \"x\"}", &error).isEmpty ());
    QVERIFY (!error.isEmpty ());
    QVERIFY (nbm::pota::parse ("[]", &error).isEmpty ());
    QVERIFY (error.isEmpty ());
    // tetto: al massimo 300 spot anche se l'elenco ne avesse di piu'
    QByteArray big {"["};
    for (int i = 0; i < 400; ++i)
      big += QByteArray {i ? "," : ""} + "{\"activator\":\"K1A" + QByteArray::number (i)
             + "\",\"frequency\":\"7074\",\"mode\":\"FT8\",\"spotTime\":\"2026-12-10T22:00:00\",\"expire\":100}";
    big += "]";
    QCOMPARE (nbm::pota::parse (big, &error).size (), 300);
  }

  void bandsAndModes ()
  {
    for (auto const b : {"160m", "80m", "60m", "40m", "30m", "20m", "17m", "15m", "12m", "10m"}) QVERIFY (nbm::pota::isHf (b));
    for (auto const b : {"6m", "4m", "2m", "70cm", "23cm", ""}) QVERIFY (!nbm::pota::isHf (b));
    QCOMPARE (nbm::pota::modeKey ("ft8"), QString {"FT8"});
    QCOMPARE (nbm::pota::modeKey ("MSK144"), QString {"MSK144"});
    QCOMPARE (nbm::pota::modeKey ("Q65"), QString {"Q65"});
    QCOMPARE (nbm::pota::modeKey ("FM"), QString {"CW/SSB"});
    QCOMPARE (nbm::pota::modeKey ("DATA"), QString {"CW/SSB"});
  }
};

QTEST_MAIN (TestNbmPota)
#include "test_nbm_pota.moc"
