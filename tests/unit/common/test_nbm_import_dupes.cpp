// IC8TEM-Claude (7/12): importazione QSO che si somma al log senza doppioni (chiave come MSHV-IC8TEM)
#include <QtTest>
#include <QTemporaryDir>
#include <QFile>
#include <QLockFile>
#include <atomic>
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
              QStringLiteral ("I0ABC|2m|FT8|20261202|1805"));   // voce 881: senza banda, quella della frequenza
    QCOMPARE (nbm::qsoKey ("<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:4>1805 <FREQ:9>15.500000 <MODE:3>FT8"),
              QStringLiteral ("I0ABC|15.5|FT8|20261202|1805"));   // fuori da ogni banda: la frequenza a 100 kHz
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

  // IC8TEM-Claude (22/12, voce 517): un QSO registrato in aria mentre l'importazione legge (adesso gira in un thread a
  // parte) resta nel log una volta sola e non si perde; se e' anche nella sorgente conta come gia' nel log
  void qsoLoggedDuringImport ()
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
               "<CALL:5>I2AAA <QSO_DATE:8>20261222 <TIME_ON:6>081500 <BAND:2>2m <MODE:3>FT8 <EOR>\n"   // registrato intanto
               "<CALL:5>I3BBB <QSO_DATE:8>20261202 <TIME_ON:6>181000 <BAND:2>2m <MODE:3>FT8 <EOR>\n");
    }
    int calls = 0;
    auto const r = nbm::importQsos (nbm::ImportKind::Adif, src, log, nullptr, [&log, &calls] {
        ++calls;   // come WorkedBefore::add: lucchetto, aggiunta in fondo
        QLockFile lock {log + ".lock"};
        QVERIFY (lock.tryLock (2000));   // l'importazione non tiene il lucchetto mentre legge
        QFile f {log};
        QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Append));
        f.write ("<call:5>I2AAA <mode:3>FT8 <qso_date:8>20261222 <time_on:6>081530 <band:2>2m <eor>\n"
                 "<call:5>I4CCC <mode:3>FT8 <qso_date:8>20261222 <time_on:6>081600 <band:2>2m <eor>\n");
      });
    QVERIFY2 (r.error.isEmpty (), qPrintable (r.error));
    QCOMPARE (calls, 1);
    QCOMPARE (r.written, 1);      // solo I3BBB
    QCOMPARE (r.duplicates, 1);   // I2AAA: gia' registrato in aria a meta' importazione
    QFile f {log};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (f.readAll ());
    QCOMPARE (text.count ("<EOR>", Qt::CaseInsensitive), 4);   // I0ABC, I2AAA e I4CCC (in aria), I3BBB
    QCOMPARE (text.count ("I2AAA"), 1);
    QVERIFY (text.contains ("I4CCC"));
    QVERIFY (text.indexOf ("I4CCC") < text.indexOf ("I3BBB"));   // in fondo, senza scrivere sopra
  }

  // voce 517: il programma si chiude a meta' importazione: niente scritto, niente file a meta'
  void stopLeavesLogUntouched ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const log = dir.filePath ("wsjtx_log.adi");
    auto const src = dir.filePath ("other.adi");
    QByteArray const before {"NBMODES\n<EOH>\n<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>180500 <BAND:2>2m <MODE:3>FT8 <EOR>\n"};
    {
      QFile f {log};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (before);
    }
    {
      QFile f {src};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("<CALL:5>I3BBB <QSO_DATE:8>20261202 <TIME_ON:6>181000 <BAND:2>2m <MODE:3>FT8 <EOR>\n");
    }
    std::atomic_bool stop {false};
    auto const r = nbm::importQsos (nbm::ImportKind::Adif, src, log, &stop, [&stop] {stop = true;});
    QVERIFY (r.stopped);
    QVERIFY (!r.error.isEmpty ());
    QCOMPARE (r.written, 0);
    QFile f {log};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QCOMPARE (f.readAll (), before);
    std::atomic_bool already {true};   // chiusura chiesta prima di cominciare: non legge nemmeno
    auto const r2 = nbm::importQsos (nbm::ImportKind::Adif, src, log, &already);
    QVERIFY (r2.stopped);
    QCOMPARE (r2.read, 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmImportDupes)
#include "test_nbm_import_dupes.moc"
