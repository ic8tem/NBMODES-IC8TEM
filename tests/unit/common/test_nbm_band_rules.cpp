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
};

QTEST_GUILESS_MAIN (TestNbmBandRules)
#include "test_nbm_band_rules.moc"
