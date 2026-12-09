// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 97: ricezione in un solo periodo in MSK144 e FSK441 (nbm::rxperiod).
#include <QtTest>

#include "widgets/NbmRxPeriod.hpp"

using namespace nbm::rxperiod;

class TestNbmRxPeriod : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void periodParity ()
  {
    QVERIFY (isFirstPeriod (120500, 30.0));     // 12:05:00
    QVERIFY (!isFirstPeriod (120530, 30.0));    // 12:05:30
    QVERIFY (isFirstPeriod (120800, 30.0));
    QVERIFY (isFirstPeriod (0, 30.0));
    QVERIFY (!isFirstPeriod (235930, 30.0));
    QVERIFY (isFirstPeriod (120515, 30.0));     // secondi dentro il periodo
    QVERIFY (!isFirstPeriod (120559, 30.0));
    // MSK144 a 15 s
    QVERIFY (isFirstPeriod (120500, 15.0));
    QVERIFY (!isFirstPeriod (120515, 15.0));
    QVERIFY (isFirstPeriod (120530, 15.0));
    QVERIFY (!isFirstPeriod (120545, 15.0));
    QVERIFY (!isFirstPeriod (120530, 0.0));     // periodo non valido = 30 s
    QVERIFY (isFirstPeriod (120500, -1.0));
  }

  void choiceFromSettings ()
  {
    QCOMPARE (fromInt (0), Both);
    QCOMPARE (fromInt (1), FirstOnly);
    QCOMPARE (fromInt (2), SecondOnly);
    QCOMPARE (fromInt (7), Both);
    QCOMPARE (fromInt (-1), Both);
  }

  void decide_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<int> ("choice");
    QTest::addColumn<bool> ("first");
    QTest::addColumn<bool> ("txOn");
    QTest::addColumn<bool> ("txFirst");
    QTest::addColumn<bool> ("manual");
    QTest::addColumn<bool> ("decode");
    // di serie: entrambi, nulla cambia
    QTest::newRow ("MSK144 entrambi 1o") << "MSK144" << 0 << true << false << false << false << true;
    QTest::newRow ("MSK144 entrambi 2o") << "MSK144" << 0 << false << false << false << false << true;
    // TX spento: si riceve solo il periodo scelto
    QTest::newRow ("MSK144 solo 1o, periodo 1o") << "MSK144" << 1 << true << false << false << false << true;
    QTest::newRow ("MSK144 solo 1o, periodo 2o") << "MSK144" << 1 << false << false << false << false << false;
    QTest::newRow ("MSK144 solo 2o, periodo 1o") << "MSK144" << 2 << true << false << true << false << false;
    QTest::newRow ("MSK144 solo 2o, periodo 2o") << "MSK144" << 2 << false << false << true << false << true;
    QTest::newRow ("FSK441 solo 1o, periodo 2o") << "FSK441" << 1 << false << false << false << false << false;
    QTest::newRow ("FSK441 solo 2o, periodo 2o") << "FSK441" << 2 << false << false << false << false << true;
    // clic manuale sul display MS: decodifica sempre
    QTest::newRow ("clic su periodo escluso") << "MSK144" << 1 << false << false << false << true << true;
    QTest::newRow ("clic FSK441 escluso") << "FSK441" << 2 << true << false << false << true << true;
    // TX acceso: la scelta non blocca il periodo del corrispondente (prevale la TX)
    QTest::newRow ("TX 1o, solo 1o, periodo 2o del DX") << "MSK144" << 1 << false << true << true << false << true;
    QTest::newRow ("TX 2o, solo 2o, periodo 1o del DX") << "MSK144" << 2 << true << true << false << false << true;
    QTest::newRow ("TX 1o, solo 2o, periodo 2o del DX") << "MSK144" << 2 << false << true << true << false << true;
    QTest::newRow ("FSK441 TX 2o, solo 2o, periodo 1o") << "FSK441" << 2 << true << true << false << false << true;
    // altri modi: la scelta non vale
    QTest::newRow ("FT8 con scelta salvata") << "FT8" << 1 << false << false << false << false << true;
    QTest::newRow ("JTMS con scelta salvata") << "JTMS" << 2 << true << false << false << false << true;
    QTest::newRow ("Q65") << "Q65" << 2 << true << false << false << false << true;
  }

  void decide ()
  {
    QFETCH (QString, mode);
    QFETCH (int, choice);
    QFETCH (bool, first);
    QFETCH (bool, txOn);
    QFETCH (bool, txFirst);
    QFETCH (bool, manual);
    QFETCH (bool, decode);
    QCOMPARE (shouldDecode (mode, fromInt (choice), first, txOn, txFirst, manual), decode);
  }

  // un'intera ora con «solo 1o»: si decodifica esattamente un periodo su due, mai due esclusi di fila
  void halfOfTheHour ()
  {
    int on = 0, off = 0;
    bool prev = true;
    for (int s = 0; s < 3600; s += 30)
      {
        int const hhmmss = 120000 + (s / 60) * 100 + s % 60;
        bool const d = shouldDecode ("MSK144", FirstOnly, isFirstPeriod (hhmmss, 30.0), false, false, false);
        (d ? on : off)++;
        QVERIFY (d || prev);
        prev = d;
      }
    QCOMPARE (on, 60);
    QCOMPARE (off, 60);
  }
};

QTEST_GUILESS_MAIN (TestNbmRxPeriod)
#include "test_nbm_rx_period.moc"
