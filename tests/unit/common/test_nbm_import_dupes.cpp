// IC8TEM-Claude (7/12): importazione QSO che si somma al log senza doppioni (chiave come MSHV-IC8TEM)
#include <QtTest>
#include <QTemporaryDir>
#include <QFile>
#include "widgets/NbmImport.hpp"

class TestNbmImportDupes : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void key ()
  {
    QCOMPARE (nbm::qsoKey ("<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>180512 <BAND:2>2m <MODE:3>FT8"),
              QStringLiteral ("I0ABC|2m|FT8|20261202|1805"));
    QCOMPARE (nbm::qsoKey ("<call:5>i0abc <qso_date:8>20261202 <time_on:4>1805 <band:2>2M <mode:4>MFSK <submode:3>FT4"),
              QStringLiteral ("I0ABC|2m|FT4|20261202|1805"));
    QCOMPARE (nbm::qsoKey ("<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:4>1805 <FREQ:10>144.174000 <MODE:3>FT8"),
              QStringLiteral ("I0ABC|144.2|FT8|20261202|1805"));
    QVERIFY (nbm::qsoKey ("<CALL:5>I0ABC <MODE:3>FT8").isEmpty ());
  }
  void sumsWithoutDuplicates ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const log = dir.filePath ("wsjtx_log.adi");
    auto const src = dir.filePath ("other.adi");
    {
      QFile f {log};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("NBMODES\n<EOH>\n<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>180500 <BAND:2>2m <MODE:3>FT8 <EOR>\n");
    }
    {
      QFile f {src};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("export<EOH>\n"
               "<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>180530 <BAND:2>2m <MODE:3>FT8 <EOR>\n"   // gia' nel log
               "<CALL:5>I1XYZ <QSO_DATE:8>20261202 <TIME_ON:6>181000 <BAND:2>2m <MODE:3>FT8 <EOR>\n"
               "<CALL:5>I1XYZ <QSO_DATE:8>20261202 <TIME_ON:6>181000 <BAND:2>2m <MODE:3>FT8 <EOR>\n"   // ripetuto
               "<CALL:5>I1XYZ <QSO_DATE:8>20261202 <TIME_ON:6>181000 <BAND:4>70cm <MODE:3>FT8 <EOR>\n");
    }
    auto const r = nbm::importQsos (nbm::ImportKind::Adif, src, log);
    QVERIFY2 (r.error.isEmpty (), qPrintable (r.error));
    QCOMPARE (r.read, 4);
    QCOMPARE (r.duplicates, 2);
    QCOMPARE (r.written, 2);
    QFile f {log};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (f.readAll ());
    QCOMPARE (text.count ("<EOR>", Qt::CaseInsensitive), 3);   // somma: 1 di prima + 2 nuovi
    // seconda importazione dello stesso file: niente di nuovo
    auto const again = nbm::importQsos (nbm::ImportKind::Adif, src, log);
    QCOMPARE (again.written, 0);
    QCOMPARE (again.duplicates, 4);
  }
};

QTEST_GUILESS_MAIN (TestNbmImportDupes)
#include "test_nbm_import_dupes.moc"
