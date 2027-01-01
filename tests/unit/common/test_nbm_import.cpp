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

  // Crea un database con questi comandi, lo importa e rende il testo del log di NBMODES (vuoto se qualcosa non va)
  static QString importSqlite (QTemporaryDir const& dir, nbm::ImportKind kind, QStringList const& commands)
  {
    auto const dbPath = dir.filePath ("source.sqlite");
    bool ok = true;
    {
      auto db = QSqlDatabase::addDatabase ("QSQLITE", "source");
      db.setDatabaseName (dbPath);
      ok = db.open ();
      QSqlQuery q {db};
      for (auto const& c : commands) ok = ok && q.exec (c);
      q.finish ();
      db.close ();
    }
    QSqlDatabase::removeDatabase ("source");
    auto const logPath = dir.filePath ("nbmodes_log.adi");
    if (!ok || !nbm::importQsos (kind, dbPath, logPath).error.isEmpty ()) return {};
    QFile f {logPath};
    return f.open (QIODevice::ReadOnly) ? QString::fromUtf8 (f.readAll ()) : QString {};
  }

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

  // IC8TEM-Claude (30/12, voce 846): Log4OM 2 salva la frequenza in kHz e l'ora «2026-12-30 12:00:15Z»
  void importsLog4omKilohertz ()
  {
    QTemporaryDir dir;
    auto const text = importSqlite (dir, nbm::ImportKind::Log4OM, {
        "CREATE TABLE Log (qsoid VARCHAR (17), callsign VARCHAR (50), band VARCHAR (10), mode VARCHAR (30), qsodate DATETIME,"
        " freq DECIMAL (18, 3), gridsquare VARCHAR (10), rstsent VARCHAR (10), rstrcvd VARCHAR (10))",
        "INSERT INTO Log VALUES"
        " ('20261230120015000','K1ABC','20m','FT8','2026-12-30 12:00:15Z',14074,'FN42','-10','-12'),"
        " ('20261230120115000','DL1ABC','2m','FT8','2026-12-30 12:01:15Z',144174.5,'JO62','-10','-12')"});
    QVERIFY (text.contains ("<CALL:5>K1ABC<QSO_DATE:8>20261230<TIME_ON:6>120015"));
    QVERIFY (text.contains ("<FREQ:9>14.074000"));
    QVERIFY (text.contains ("<FREQ:10>144.174500"));
  }

  // IC8TEM-Claude (30/12, voce 846): CQRLOG 4 (SQLite) ha data e ora in due colonne, l'ora con i due punti. Anche con un fuso a est di
  // Greenwich il giorno resta quello
  void importsCqrlogTimeWithColon ()
  {
    auto const zone = qgetenv ("TZ");
    bool const hadZone = qEnvironmentVariableIsSet ("TZ");
    qputenv ("TZ", "CET-1");
    QTemporaryDir dir;
    auto const text = importSqlite (dir, nbm::ImportKind::SqliteOther, {
        "CREATE TABLE cqrlog_main (id_cqrlog_main INTEGER PRIMARY KEY, qsodate DATE, time_on VARCHAR(5), callsign VARCHAR(20),"
        " freq NUMERIC(10,4), mode VARCHAR(12), band VARCHAR(6))",
        "INSERT INTO cqrlog_main (qsodate,time_on,callsign,freq,mode,band) VALUES"
        " ('2026-12-30','12:34','K1ABC',14.074,'FT8','20M'),"
        " ('2026-12-30','00:05','DL1ABC',7.074,'FT8','40M')"});
    if (hadZone) qputenv ("TZ", zone); else qunsetenv ("TZ");
    QVERIFY (text.contains ("<CALL:5>K1ABC<QSO_DATE:8>20261230<TIME_ON:6>123400"));
    QVERIFY (text.contains ("<CALL:6>DL1ABC<QSO_DATE:8>20261230<TIME_ON:6>000500"));
    QVERIFY (text.contains ("<FREQ:9>14.074000"));
  }

  // IC8TEM-Claude (30/12, voce 846, revisione): in un file vero di CQRLOG 4 la tabella «qslmgr» ha il nominativo e viene prima
  void cqrlogSkipsQslManagers ()
  {
    QStringList const commands {
        "CREATE TABLE qslmgr (id_qslmgr INTEGER PRIMARY KEY, callsign VARCHAR(20), qsl_via VARCHAR(20), fromdate DATE)",
        "INSERT INTO qslmgr (callsign,qsl_via) VALUES ('XX9XX','K1ABC')",
        "CREATE TABLE %1 (qsodate DATE, time_on VARCHAR(5), callsign VARCHAR(20), freq NUMERIC(10,4), mode VARCHAR(12), band VARCHAR(6))",
        "INSERT INTO %1 VALUES ('2026-12-30','12:34','DL1ABC',14.074,'FT8','20M')"};
    for (auto const& table : {"cqrlog_main", "altro_nome"})   // col suo nome, o trovata dalla data
      {
        QTemporaryDir one;
        auto mine = commands;
        for (auto& c : mine) c.replace ("%1", table);
        auto const text = importSqlite (one, nbm::ImportKind::SqliteOther, mine);
        QVERIFY2 (text.contains ("<CALL:6>DL1ABC<QSO_DATE:8>20261230<TIME_ON:6>123400"), table);
        QVERIFY (!text.contains ("XX9XX"));
      }
  }

  // voce 846, revisione: Log4OM 1 ha data e ora in due colonne («QSODate», «TimeOn»)
  void importsLog4om1Time ()
  {
    QTemporaryDir dir;
    auto const text = importSqlite (dir, nbm::ImportKind::Log4OM, {
        "CREATE TABLE Log (Call TEXT, QSODate TEXT, TimeOn TEXT, Band TEXT, Mode TEXT, Freq TEXT)",
        "INSERT INTO Log VALUES ('K1ABC','20261230','123456','20m','SSB','14250')"});
    QVERIFY (text.contains ("<CALL:5>K1ABC<QSO_DATE:8>20261230<TIME_ON:6>123456"));
    QVERIFY (text.contains ("<FREQ:9>14.250000"));
  }

  // voce 846, revisione: unita' della frequenza in un database di Log4OM, aperto con la sua voce o come «altro SQLite»
  void log4omFrequencyUnits_data ()
  {
    QTest::addColumn<QString> ("band");
    QTest::addColumn<QString> ("freq");
    QTest::addColumn<QString> ("mhz");
    QTest::newRow ("kHz") << "20m" << "14074" << "14.074000";
    QTest::newRow ("kHz, 630 m") << "630m" << "474.2" << "0.474200";
    QTest::newRow ("kHz, 2200 m") << "2190m" << "136" << "0.136000";
    QTest::newRow ("kHz, 10 GHz") << "3cm" << "10368200" << "10368.200000";
    QTest::newRow ("kHz, 122 GHz") << "2.5mm" << "122250000" << "122250.000000";
    QTest::newRow ("kHz, 60 m") << "60m" << "5357" << "5.357000";
    QTest::newRow ("MHz") << "20M" << "14.074" << "14.074000";
    QTest::newRow ("Hz") << "2m" << "144174000" << "144.174000";
    QTest::newRow ("senza banda") << "" << "14074" << "14.074000";
    QTest::newRow ("banda che non c'entra") << "20m" << "7074" << "7.074000";   // si tengono tutte e due come sono
    QTest::newRow ("senza banda, MHz") << "" << "14.074" << "14.074000";
    QTest::newRow ("senza banda, Hz") << "" << "144174000" << "144.174000";
    QTest::newRow ("senza banda, Hz, 30 m") << "" << "10136000" << "10.136000";
    QTest::newRow ("senza banda, kHz, 10 GHz") << "" << "10368200" << "10368.200000";
    QTest::newRow ("zero") << "20m" << "0" << "";
  }

  // IC8TEM-Claude (31/12, voce 881): senza banda la banda viene dalla frequenza; senza frequenza il QSO si salta e si conta
  void log4omWithoutBand ()
  {
    QTemporaryDir dir;
    QStringList const db {
        "CREATE TABLE Log (qsoid VARCHAR (17), callsign VARCHAR (50), band VARCHAR (10), mode VARCHAR (30), qsodate DATETIME, freq DECIMAL (18, 3))",
        "INSERT INTO Log VALUES ('1','K1ABC','','FT8','2026-12-30 12:00:15Z',14074),"
        " ('2','DL1ABC',NULL,'FT8','2026-12-30 12:01:15Z',10489540),"
        " ('3','F1ABC','','FT8','2026-12-30 12:02:15Z',0),"
        " ('4','G1ABC',NULL,'FT8','2026-12-30 12:03:15Z',NULL),"
        " ('5','I1ABC','40m','FT8','2026-12-30 12:04:15Z',NULL),"
        " ('6','S51AA','','FT8','2026-12-30 12:05:15Z',15500)"};
    auto const text = importSqlite (dir, nbm::ImportKind::Log4OM, db);
    QVERIFY2 (text.contains ("<TIME_ON:6>120015<BAND:3>20m<MODE:3>FT8<FREQ:9>14.074000<EOR>"), qPrintable (text));
    QVERIFY2 (text.contains ("<TIME_ON:6>120115<BAND:3>3cm<MODE:3>FT8<FREQ:12>10489.540000<EOR>"), qPrintable (text));
    QVERIFY (!text.contains ("F1ABC") && !text.contains ("G1ABC"));
    QVERIFY (text.contains ("I1ABC"));   // la banda c'e': resta
    QVERIFY (text.contains ("S51AA") && text.contains ("<FREQ:9>15.500000"));   // fuori banda: resta la frequenza
    auto const again = nbm::importQsos (nbm::ImportKind::Log4OM, dir.filePath ("source.sqlite"), dir.filePath ("nbmodes_log.adi"));
    QCOMPARE (again.read, 6);
    QCOMPARE (again.noBand, 2);
    QCOMPARE (again.skipped, 0);
    QCOMPARE (again.duplicates, 4);
    QCOMPARE (again.written, 0);
  }

  // voce 881: chi ha gia' importato con la 1.18 ha nel log i QSO senza banda; reimportando non si raddoppiano
  void log4omWithoutBandAgainNoDuplicates ()
  {
    QTemporaryDir dir;
    {
      QFile f {dir.filePath ("nbmodes_log.adi")};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("NBMODES\n<EOH>\n<CALL:5>K1ABC<QSO_DATE:8>20261230<TIME_ON:6>120015<MODE:3>FT8<FREQ:9>14.074000<EOR>\n");
    }
    auto const text = importSqlite (dir, nbm::ImportKind::Log4OM, {
        "CREATE TABLE Log (qsoid VARCHAR (17), callsign VARCHAR (50), band VARCHAR (10), mode VARCHAR (30), qsodate DATETIME, freq DECIMAL (18, 3))",
        "INSERT INTO Log VALUES ('1','K1ABC','','FT8','2026-12-30 12:00:15Z',14074)"});
    QCOMPARE (text.count ("K1ABC"), 1);
  }
  void log4omFrequencyUnits ()
  {
    QFETCH (QString, band);
    QFETCH (QString, freq);
    QFETCH (QString, mhz);
    for (auto const kind : {nbm::ImportKind::Log4OM, nbm::ImportKind::SqliteOther})
      {
        QTemporaryDir dir;
        auto const text = importSqlite (dir, kind, {
            "CREATE TABLE Log (qsoid VARCHAR (17), callsign VARCHAR (50), band VARCHAR (10), mode VARCHAR (30), qsodate DATETIME, freq DECIMAL (18, 3))",
            QString {"INSERT INTO Log VALUES ('1','K1ABC','%1','FT8','2026-12-30 12:00:15Z',%2)"}.arg (band, freq)});
        QVERIFY (text.contains ("K1ABC"));
        if (mhz.isEmpty ()) QVERIFY (!text.contains ("<FREQ:"));
        else QVERIFY2 (text.contains (QString {"<FREQ:%1>%2<EOR>"}.arg (mhz.size ()).arg (mhz)), qPrintable (text));
      }
  }

  // voce 846, revisione: modi di scrivere l'ora in una colonna a parte
  void separateTime_data ()
  {
    QTest::addColumn<QString> ("value");
    QTest::addColumn<QString> ("time");
    QTest::newRow ("1:05") << "'1:05'" << "010500";
    QTest::newRow ("12:3") << "'12:3'" << "120300";
    QTest::newRow ("12:34:56") << "'12:34:56'" << "123456";
    QTest::newRow ("12:34:56.789") << "'12:34:56.789'" << "123456";
    QTest::newRow ("0105") << "'0105'" << "010500";
    QTest::newRow ("010500") << "'010500'" << "010500";
    QTest::newRow ("105 numero") << "105" << "010500";
    QTest::newRow ("10500 numero") << "10500" << "010500";
    QTest::newRow ("vuota") << "''" << "000000";
    QTest::newRow ("NULL") << "NULL" << "000000";
  }
  void separateTime ()
  {
    QFETCH (QString, value);
    QFETCH (QString, time);
    QTemporaryDir dir;
    auto const text = importSqlite (dir, nbm::ImportKind::SqliteOther, {
        "CREATE TABLE q (call TEXT, qso_date TEXT, time_on, freq REAL, band TEXT, mode TEXT)",
        QString {"INSERT INTO q VALUES ('K1ABC','20261230',%1,14.074,'20m','FT8')"}.arg (value)});
    QVERIFY2 (text.contains ("<QSO_DATE:8>20261230<TIME_ON:6>" + time), qPrintable (text));
    QVERIFY (text.contains ("<FREQ:9>14.074000"));
  }

  // voce 846: data e ora in una colonna sola. Senza fuso e' UTC, col fuso si rispetta; col computer all'ora di Roma, d'inverno,
  // d'estate e nei due giorni di cambio (29/3 e 25/10/2026)
  void whenIsUtc_data ()
  {
    QTest::addColumn<QString> ("value");
    QTest::addColumn<QString> ("date");
    QTest::addColumn<QString> ("time");
    for (auto const& day : {"2026-12-30", "2026-07-15", "2026-03-29", "2026-10-25"})
      for (auto const& hour : {"00", "01", "02", "03", "23"})
        for (auto const& form : {"%1 %2:34", "%1T%2:34", "%1 %2:34:56", "%1T%2:34:56", "%1 %2:34:56.789", "%1T%2:34:56.7", "%1 %2:34:56Z", "%1T%2:34:56.000Z", "%1 %2:34:56+00:00"})
          {
            QString const value = QString {form}.arg (day, hour);
            QTest::newRow (qPrintable (value)) << value << QString {day}.remove ('-') << QString {hour} + "34" + (value.contains (":56") ? "56" : "00");
          }
    QTest::newRow ("+01:00") << "2026-12-30T00:34:56+01:00" << "20261229" << "233456";
    QTest::newRow ("+02:00") << "2026-07-15 12:34+02:00" << "20260715" << "103400";
    QTest::newRow ("-0530") << "2026-12-30 23:34:56 -0530" << "20261231" << "050456";
    QTest::newRow ("compatta") << "20260329 023456" << "20260329" << "023456";
    QTest::newRow ("compatta unita") << "20260329023456" << "20260329" << "023456";
    QTest::newRow ("barre") << "2026/03/29 02:34" << "20260329" << "023400";
    QTest::newRow ("solo data") << "2026-03-29" << "20260329" << "000000";
    QTest::newRow ("solo data, barre") << "2026/07/15" << "20260715" << "000000";
    QTest::newRow ("sbagliata") << "2026-13-30 12:34" << "" << "";
    QTest::newRow ("ora sbagliata") << "2026-12-30 25:34" << "" << "";
  }
  void whenIsUtc ()
  {
    QFETCH (QString, value);
    QFETCH (QString, date);
    QFETCH (QString, time);
    // su Linux e Mac il fuso si sceglie; Windows non capisce la regola europea in TZ: li' vale quello del computer
    auto const zone = qgetenv ("TZ");
    bool const hadZone = qEnvironmentVariableIsSet ("TZ");
#ifndef Q_OS_WIN
    qputenv ("TZ", "Europe/Rome");
#endif
    QTemporaryDir dir;
    auto const text = importSqlite (dir, nbm::ImportKind::KLog, {
        "CREATE TABLE log (call TEXT, qso_date DATETIME, freq REAL, band TEXT, mode TEXT)",
        QString {"INSERT INTO log VALUES ('K1ABC','%1',14.074,'20m','FT8')"}.arg (value)});
    if (hadZone) qputenv ("TZ", zone); else qunsetenv ("TZ");
    if (date.isEmpty ()) QVERIFY (!text.contains ("K1ABC"));
    else QVERIFY2 (text.contains (QString {"<QSO_DATE:8>%1<TIME_ON:6>%2<"}.arg (date, time)), qPrintable (text));
  }

  // voce 846: un Log4OM importato con la 1.17 (frequenza sbagliata) e reimportato adesso non lascia doppioni
  void log4omAgainNoDuplicates ()
  {
    QTemporaryDir dir;
    {
      QFile f {dir.filePath ("nbmodes_log.adi")};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("NBMODES\n<EOH>\n<CALL:5>K1ABC<QSO_DATE:8>20261230<TIME_ON:6>120015<BAND:3>20m<MODE:3>FT8<FREQ:12>14074.000000<EOR>\n");
    }
    auto const text = importSqlite (dir, nbm::ImportKind::Log4OM, {
        "CREATE TABLE Log (qsoid VARCHAR (17), callsign VARCHAR (50), band VARCHAR (10), mode VARCHAR (30), qsodate DATETIME, freq DECIMAL (18, 3))",
        "INSERT INTO Log VALUES ('1','K1ABC','20m','FT8','2026-12-30 12:00:15Z',14074)"});
    QCOMPARE (text.count ("K1ABC"), 1);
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
