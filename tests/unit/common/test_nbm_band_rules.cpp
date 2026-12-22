// IC8TEM-Claude (7/12, voce 16): modi per regolamento ed estratto ADIF della serata FT8 Activity
#include <QtTest>
#include "widgets/NbmBandRules.hpp"

class TestNbmBandRules : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void bandKey ()
  {
    QCOMPARE (nbm::ruleBandKey (144.174), QStringLiteral ("144"));
    QCOMPARE (nbm::ruleBandKey (432.174), QStringLiteral ("432"));
    QCOMPARE (nbm::ruleBandKey (1296.174), QStringLiteral ("1296"));
    QVERIFY (nbm::ruleBandKey (50.313).isEmpty ());
    QVERIFY (nbm::ruleBandKey (14.074).isEmpty ());
  }
  void allows ()
  {
    QVERIFY (nbm::ruleAllows ("FT8,FT4", "FT8"));
    QVERIFY (nbm::ruleAllows ("FT8, FT4", "ft4"));
    QVERIFY (!nbm::ruleAllows ("FT8,FT4", "MSK144"));
    QVERIFY (!nbm::ruleAllows ("FT8,FT4", "FT"));
    QVERIFY (nbm::ruleAllows ("", "Q65"));       // 1296: libero
  }
  void extract ()
  {
    QString const adif = QStringLiteral (
      "WSJT-X ADIF Export<eoh>\n"
      "<call:5>I0ABC <qso_date:8>20261202 <time_on:6>180500 <band:2>2m <mode:3>FT8 <eor>\n"
      "<call:5>I1XYZ <qso_date:8>20261202 <time_on:4>2030 <band:2>2m <mode:3>FT8 <eor>\n"     // dopo la fine
      "<call:6>IK0NHT <qso_date:8>20261201 <time_on:6>183000 <band:2>2m <mode:3>FT8 <eor>\n"  // martedi'
      "<CALL:5>I7AAA <QSO_DATE:8:D>20261202 <TIME_ON:6>195959 <eor>\n"
      "<call:5>I8BAD <qso_date:3>xyz <eor>\n");
    QDateTime const from {QDate {2026, 12, 2}, QTime {18, 0}, Qt::UTC};
    QDateTime const to {QDate {2026, 12, 2}, QTime {20, 0}, Qt::UTC};
    int n = -1;
    auto const out = nbm::adifExtract (adif, from, to, &n);
    QCOMPARE (n, 2);
    QVERIFY (out.contains ("I0ABC"));
    QVERIFY (out.contains ("I7AAA"));
    QVERIFY (!out.contains ("I1XYZ"));
    QVERIFY (!out.contains ("IK0NHT"));
    QVERIFY (!out.contains ("I8BAD"));
    QVERIFY (out.contains ("<eoh>"));
    QCOMPARE (out.count ("<eor>"), 2);
    QCOMPARE (nbm::adifField ("<call:5>I0ABC <mode:3>FT8", "MODE"), QStringLiteral ("FT8"));
  }
  // IC8TEM-Claude (22/12, voce 595): log diviso della Multi Answer, i QSO della serata stanno in piu' file, ognuno con la
  // sua intestazione; lo stesso QSO (per esempio importato poi nel log di sempre) deve uscire una volta sola
  void extractFromSeveralFiles ()
  {
    QString const log = QStringLiteral (
      "WSJT-X ADIF Export<eoh>\n"
      "<call:5>I0ABC <qso_date:8>20261202 <time_on:6>180500 <band:2>2m <mode:3>FT8 <eor>\n"
      "<call:5>I7AAA <qso_date:8>20261202 <time_on:4>1930 <band:2>2M <mode:4>MFSK <submode:3>FT4 <comment:4>mano <eor>\n");
    QString const ma1 = QStringLiteral (
      "ADIF Export\n<adif_ver:5>3.1.8\n<programid:6>WSJT-X\n<eoh>\n"
      "<call:5>I7AAA <gridsquare:4>JN81 <mode:3>FT4 <qso_date:8>20261202 <time_on:6>193012 <band:2>2m <eor>\n"
      "<call:5>I1MAA <mode:3>FT8 <qso_date:8>20261202 <time_on:6>181000 <band:2>2m <eor>\n");
    QString const ma2 = QStringLiteral (
      "ADIF Export\n<programid:6>WSJT-X\n<EOH>\n"
      "<call:5>I2MAB <mode:3>FT8 <qso_date:8>20261202 <time_on:6>180000 <band:2>2m <eor>\n"
      "<call:5>I0ABC <mode:3>FT8 <qso_date:8>20261202 <time_on:6>180500 <band:4>70cm <eor>\n"      // altra banda: un altro QSO
      "<call:5>I1MAA <mode:3>FT8 <qso_date:8>20261202 <time_on:6>181100 <band:2>2m <eor>\n"        // altro minuto: un altro QSO
      "<call:5>I3OLD <mode:3>FT8 <qso_date:8>20261202 <time_on:6>200100 <band:2>2m <eor>\n");      // dopo la fine
    QDateTime const from {QDate {2026, 12, 2}, QTime {18, 0}, Qt::UTC};
    QDateTime const to {QDate {2026, 12, 2}, QTime {20, 0}, Qt::UTC};
    int n = -1;
    auto const out = nbm::adifExtract (QStringList {log, ma1, ma2}, from, to, &n);
    QCOMPARE (n, 6);
    QCOMPARE (out.count ("<eor>"), 6);
    QCOMPARE (out.count ("<eoh>", Qt::CaseInsensitive), 1);     // una sola intestazione, niente di quelle dei file letti
    QVERIFY (!out.contains ("ADIF Export"));
    QVERIFY (!out.contains ("WSJT-X"));
    QCOMPARE (out.count ("I7AAA"), 1);
    QVERIFY (out.contains ("mano"));                             // resta la copia del log di sempre
    QVERIFY (!out.contains ("I3OLD"));
    QVERIFY (out.indexOf ("I2MAB") < out.indexOf ("I0ABC"));     // in ordine di ora
    QVERIFY (out.indexOf ("I0ABC") < out.indexOf ("I1MAA"));
    QVERIFY (out.indexOf ("I1MAA") < out.indexOf ("I7AAA"));
    // serata tutta in Multi Answer: niente log di sempre, i QSO escono lo stesso
    nbm::adifExtract (QStringList {ma1}, from, to, &n);
    QCOMPARE (n, 2);
    nbm::adifExtract (QStringList {}, from, to, &n);
    QCOMPARE (n, 0);
    // file della Multi Answer accodato a mano al log, con la sua intestazione: niente doppi e niente intestazioni in mezzo
    auto const joined = nbm::adifExtract (QStringList {log + ma1, ma1}, from, to, &n);
    QCOMPARE (n, 4);                                             // I0ABC, I1MAA e le due registrazioni diverse di I7AAA
    QCOMPARE (joined.count ("<eoh>", Qt::CaseInsensitive), 1);
    QVERIFY (!joined.contains ("ADIF Export"));
    // lo stesso QSO registrato due volte nel log con dati diversi (una correzione): restano tutti e due, come prima
    QString const fixed = QStringLiteral (
      "<call:5>I0ABC <gridsquare:4>JN00 <qso_date:8>20261202 <time_on:6>180500 <band:2>2m <mode:3>FT8 <eor>\n"
      "<call:5>I0ABC <gridsquare:4>JN61 <qso_date:8>20261202 <time_on:6>180500 <band:2>2m <mode:3>FT8 <eor>\n"
      "<call:5>I0ABC <gridsquare:4>JN61 <qso_date:8>20261202 <time_on:6>180500 <band:2>2m <mode:3>FT8 <eor>\n");   // identico
    auto const both = nbm::adifExtract (fixed, from, to, &n);
    QCOMPARE (n, 2);
    QVERIFY (both.contains ("JN00") && both.contains ("JN61"));
  }
};

QTEST_GUILESS_MAIN (TestNbmBandRules)
#include "test_nbm_band_rules.moc"
