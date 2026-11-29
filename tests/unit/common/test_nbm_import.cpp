// NBMODES-IC8TEM: importazione QSO da QLog (SQLite contacts) e da ADIF nel log di NBMODES
#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include "widgets/NbmImport.hpp"

#include "widgets/itoneAndicw.h"
// Simboli normalmente di MainWindow, richiesti dal trasmettitore TCI dentro wsjt_qt (link statico su Windows)
int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () {return 0;}

class TestNbmImport : public QObject
{
  Q_OBJECT
private slots:
  void importsQLogContactsReadOnly ()
  {
    QTemporaryDir dir;
    auto const dbPath = dir.filePath ("qlog.db");
    {
      auto db = QSqlDatabase::addDatabase ("QSQLITE", "make");
      db.setDatabaseName (dbPath);
      QVERIFY (db.open ());
      QSqlQuery q {db};
      QVERIFY (q.exec ("CREATE TABLE contacts (id INTEGER PRIMARY KEY, callsign TEXT, start_time TEXT, freq REAL,"
                       " band TEXT, mode TEXT, submode TEXT, gridsquare TEXT, rst_sent TEXT, rst_rcvd TEXT)"));
      QVERIFY (q.exec ("INSERT INTO contacts (callsign,start_time,freq,band,mode,submode,gridsquare,rst_sent,rst_rcvd) VALUES"
                       " ('dl1abc','2026-11-25T18:01:30.000Z',144.174,'2m','FT8','','JO62qm','-10','-12'),"
                       " ('IK0XYZ','2026-11-24 20:00:00',432.174,'70cm','MFSK','Q65','JN61','-20','-22'),"
                       " ('','2026-11-24 20:00:00',432.174,'70cm','FT8','','JN61','','')"));
      db.close ();
    }
    QSqlDatabase::removeDatabase ("make");
    auto const logPath = dir.filePath ("nbmodes_log.adi");
    auto const r = nbm::importQsos (nbm::ImportKind::QLog, dbPath, logPath);
    QVERIFY2 (r.error.isEmpty (), qPrintable (r.error));
    QCOMPARE (r.read, 3);
    QCOMPARE (r.written, 2);
    QCOMPARE (r.skipped, 1);
    QFile f {logPath};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (f.readAll ());
    QVERIFY (text.contains ("<EOH>"));
    QVERIFY (text.contains ("<CALL:6>DL1ABC<QSO_DATE:8>20261125<TIME_ON:6>180130<BAND:2>2m<MODE:3>FT8"));
    QVERIFY (text.contains ("<GRIDSQUARE:6>JO62QM"));
    QVERIFY (text.contains ("<CALL:6>IK0XYZ<QSO_DATE:8>20261124<TIME_ON:6>200000"));
    QVERIFY (text.contains ("<SUBMODE:3>Q65"));
  }

  void importsAdifRecords ()
  {
    QTemporaryDir dir;
    auto const src = dir.filePath ("in.adi");
    {
      QFile f {src};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("header<EOH>\n<CALL:5>K1ABC<QSO_DATE:8>20261101<EOR>\n<COMMENT:2>xx<EOR>\n");
    }
    auto const r = nbm::importQsos (nbm::ImportKind::Adif, src, dir.filePath ("log.adi"));
    QVERIFY (r.error.isEmpty ());
    QCOMPARE (r.read, 2);
    QCOMPARE (r.written, 1);
  }
};

QTEST_GUILESS_MAIN (TestNbmImport)
#include "test_nbm_import.moc"
