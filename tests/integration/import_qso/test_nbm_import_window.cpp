// NBMODES-IC8TEM - l'importazione QSO da Log4OM e da CQRLOG, dalla finestra di NBMODES vero (GPLv3)
// IC8TEM-Claude (30/12, voce 846): NBMODES parte offscreen in --test-mode (impostazioni, log e registri suoi); un plugin apre
// ☰ › Importa QSO e sceglie il file (nbm_import_driver.cpp). I database hanno le colonne dei programmi veri, nominativi finti.
// NBM_IMPORT_LOG: una COPIA di un log vero da cui partire (facoltativa); se manca il log di partenza ha un QSO solo
#include <QtTest>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTemporaryDir>

class TestNbmImportWindow final
  : public QObject
{
  Q_OBJECT

private:
  static bool create (QString const& path, QStringList const& commands)
  {
    bool ok {false};
    {
      auto db = QSqlDatabase::addDatabase ("QSQLITE", "crea");
      db.setDatabaseName (path);
      ok = db.open ();
      QSqlQuery q {db};
      for (auto const& c : commands)
        if (ok && !q.exec (c)) {qWarning () << q.lastError ().text () << c; ok = false;}
      q.finish ();
      db.close ();
    }
    QSqlDatabase::removeDatabase ("crea");
    return ok;
  }
  static QByteArray read (QString const& path)
  {
    QFile f {path};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
  }
  static bool write (QString const& path, QByteArray const& bytes)
  {
    QFile f {path};
    return f.open (QIODevice::WriteOnly) && f.write (bytes) == bytes.size ();
  }

private Q_SLOTS:
  void log4omAndCqrlog ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    // Log4OM 2: tabella Log, frequenza in kHz, ora con la «Z»
    auto const log4om = dir.filePath ("log4om.SQLite");
    QVERIFY (create (log4om, {
        "CREATE TABLE Informations (DBVersion INTEGER)", "INSERT INTO Informations VALUES (2)",
        "CREATE TABLE Log (qsoid VARCHAR (17) NOT NULL PRIMARY KEY, callsign VARCHAR (50) NOT NULL, band VARCHAR (10) NOT NULL,"
        " mode VARCHAR (30) NOT NULL, qsodate DATETIME NOT NULL, bandrx VARCHAR (10), country VARCHAR (50), freq DECIMAL (18, 3),"
        " freqrx DECIMAL (18, 3), gridsquare VARCHAR (10), qsoenddate DATETIME, rstrcvd VARCHAR (10), rstsent VARCHAR (10),"
        " qsoconfirmations TEXT, contactreferences TEXT)",
        "INSERT INTO Log (qsoid,callsign,band,mode,qsodate,freq,gridsquare,rstsent,rstrcvd) VALUES"
        " ('20261230120015000','K1ABC','20m','FT8','2026-12-30 12:00:15Z',14074,'FN42','-10','-12'),"
        " ('20261230235945000','DL1ABC','2m','FT8','2026-12-30 23:59:45Z',144174.5,'JO62','-01','+02'),"
        " ('20261231000015000','JA1ABC','3cm','Q65','2026-12-31 00:00:15Z',10368200,'PM95','-20','-21'),"
        " ('20261201080000000','G0ABC','630m','FT8','2026-12-01 08:00:00Z',474.2,'IO91','-15','-16')"}));
    // CQRLOG 4: SQLite in WAL, data e ora in due colonne, banda maiuscola, frequenza in MHz
    auto const cqrlog = dir.filePath ("casa.cqrlog");
    QVERIFY (create (cqrlog, {
        "PRAGMA journal_mode=WAL", "CREATE TABLE db_version (nr INTEGER)", "INSERT INTO db_version VALUES (21)",
        "CREATE TABLE qslmgr (id_qslmgr INTEGER PRIMARY KEY, callsign VARCHAR(20), qsl_via VARCHAR(20), fromdate DATE)",
        "INSERT INTO qslmgr (callsign,qsl_via) VALUES ('XX9XX','K1ABC')",
        "CREATE TABLE cqrlog_main (id_cqrlog_main INTEGER PRIMARY KEY AUTOINCREMENT, qsodate DATE NOT NULL, time_on VARCHAR(5) NOT NULL,"
        " time_off VARCHAR(5), callsign VARCHAR(20) NOT NULL, freq NUMERIC(10,4) NOT NULL, mode VARCHAR(12) NOT NULL,"
        " pwr VARCHAR(10), rst_s VARCHAR(20), rst_r VARCHAR(20), name VARCHAR(40), qth VARCHAR(60), loc VARCHAR(10),"
        " my_loc VARCHAR(10), band VARCHAR(6))",
        "INSERT INTO cqrlog_main (qsodate,time_on,time_off,callsign,freq,mode,rst_s,rst_r,loc,my_loc,band) VALUES"
        " ('2026-12-30','12:34','12:35','W1AW',14.074,'FT8','-10','-11','FN31','JN61','20M'),"
        " ('2026-12-30','00:05','00:06','F5ABC',7.074,'FT8','-03','-04','JN18','JN61','40M'),"
        " ('2026-12-30','23:59','00:01','OK2ABC',144.174,'FT8','+01','+02','JN99','JN61','2M')"}));
    auto const log4omBefore = read (log4om);

    auto const name = QStringLiteral ("CTEST-IMPORT-%1").arg (QCoreApplication::applicationPid ());
    auto const app = QStringLiteral ("%1 - %2 - test").arg (qEnvironmentVariable ("NBM_AUDIO_APP", "NBMODES-IC8TEM"), name);
    QDir {dir.path ()}.mkpath ("plugins/audio");
    QDir {dir.path ()}.mkpath ("plugins/generic");
    QFileInfo const audio {qEnvironmentVariable ("NBM_AUDIO_PLUGIN")}, driver {qEnvironmentVariable ("NBM_IMPORT_DRIVER")};
    QVERIFY (QFile::copy (audio.absoluteFilePath (), dir.filePath ("plugins/audio/" + audio.fileName ())));
    QVERIFY (QFile::copy (driver.absoluteFilePath (), dir.filePath ("plugins/generic/" + driver.fileName ())));

    QStandardPaths::setTestModeEnabled (true);   // come --test-mode: mai i file dell'operatore
    QCoreApplication::setApplicationName (app);
    auto const config = QStandardPaths::writableLocation (QStandardPaths::ConfigLocation);
    auto const data = QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation);
    QVERIFY (data.contains (name));
    QDir {}.mkpath (config);
    QDir {}.mkpath (data);
    auto const ini = QDir {config}.absoluteFilePath (app + ".ini");
    {
      QSettings s {ini, QSettings::IniFormat};
      s.setValue ("MultiSettings/CurrentName", "Prova");
      s.setValue ("MultiSettings/NbmNewsSeenForVersion", NBM_VERSION_STR);
      s.setValue ("Configuration/MyCall", "I0ABC");
      s.setValue ("Configuration/MyGrid", "JN61");
      s.setValue ("Configuration/Rig", "None");
      s.setValue ("Configuration/MonitorOFF", true);
      s.setValue ("Configuration/SoundInName", "NBM Prova");
      s.setValue ("Configuration/SoundOutName", "NBM Prova");
      s.setValue ("Common/Mode", "FT8");
      s.setValue ("NBM/FirstRunDone", true);
      s.setValue ("NBM/Defaults/Revision", 1000000);
      s.setValue ("NBM/SelfTestVersion", NBM_VERSION_STR);
      s.setValue ("NBM/OtherAdifAsked", true);
      s.sync ();
    }
    auto const adif = QDir {data}.filePath ("nbmodes_log.adi");
    auto before = read (qEnvironmentVariable ("NBM_IMPORT_LOG"));
    if (before.isEmpty ())
      before = "NBMODES\n<EOH>\n<CALL:5>I1XYZ <QSO_DATE:8>20261202 <TIME_ON:6>180500 <BAND:2>2m <MODE:3>FT8 <EOR>\n";
    QVERIFY (write (adif, before));

    QVERIFY (write (dir.filePath ("schede"), "in 0 NBM Prova\nout 0 NBM Prova\n"));
    QVERIFY (write (dir.filePath ("comandi"), ""));
    // 1 = Log4OM 2, 5 = altro log SQLite (per i file .cqrlog della 4.0). Ognuno due volte: la seconda non deve aggiungere niente
    QVERIFY (write (dir.filePath ("passi"), QString {"1|%1\n5|%2\n1|%1\n5|%2\n"}.arg (log4om, cqrlog).toUtf8 ()));

    auto env = QProcessEnvironment::systemEnvironment ();
    env.insert ("QT_QPA_PLATFORM", "offscreen");
    env.insert ("QT_PLUGIN_PATH", QDir::toNativeSeparators (dir.filePath ("plugins")));
    env.insert ("QT_QPA_GENERIC_PLUGINS", "nbmimporta");
    env.insert ("NBM_IMPORT_STEPS", dir.filePath ("passi"));
    env.insert ("NBM_IMPORT_OUT", dir.filePath ("esito"));
    env.insert ("NBM_TEST_GUI", "1");
    env.insert ("NBM_TEST_NO_TX", "1");
    env.insert ("NBM_GUI_WATCH_S", "0");
    env.insert ("NBM_FAKE_AUDIO", dir.filePath ("schede"));
    env.insert ("NBM_FAKE_CMD", dir.filePath ("comandi"));
    env.insert ("NBM_FAKE_LOG", dir.filePath ("registro"));
    env.insert ("WSJT_QMAP_SHARED_MEMORY_KEY", "mem_qmap-" + name);
    QProcess program;
    program.setProcessEnvironment (env);
    program.setStandardOutputFile (QProcess::nullDevice ());
    program.setStandardErrorFile (QProcess::nullDevice ());
    QFileInfo const exe {qEnvironmentVariable ("NBM_AUDIO_PROGRAM")};
    program.setWorkingDirectory (exe.absolutePath ());
    program.start (exe.absoluteFilePath (), {"--test-mode", "--rig-name", name, "--language", "en"});
    bool const ended = program.waitForStarted (30000) && program.waitForFinished (220000);
    if (!ended) {program.kill (); program.waitForFinished (10000);}
    auto const lines = QString::fromUtf8 (read (dir.filePath ("esito"))).split ('\n', Qt::SkipEmptyParts);
    auto const after = read (adif);
    for (int i = 0; i < 20 && QDir {data}.exists () && !QDir {data}.removeRecursively (); ++i) QTest::qSleep (250);
    QFile::remove (ini);
    qInfo ("%s", qPrintable (lines.join ('\n')));

    QVERIFY2 (ended, "NBMODES non si e' chiuso da solo");
    QVERIFY (lines.contains ("FINE"));
    auto const said = lines.filter ("MESSAGGIO ");
    QCOMPARE (said.size (), 4);
    QVERIFY (said.at (0).contains ("QSOs read: 4 imported into the NBMODES log: 4 "));
    QVERIFY (said.at (1).contains ("QSOs read: 3 imported into the NBMODES log: 3 "));
    QVERIFY (said.at (2).contains ("QSOs read: 4 imported into the NBMODES log: 0 "));
    QVERIFY (said.at (3).contains ("QSOs read: 3 imported into the NBMODES log: 0 "));

    QVERIFY (after.startsWith (before));   // il log di prima non cambia di un byte
    auto const added = after.mid (before.size ());
    qInfo ("%s", added.constData ());
    QCOMPARE (added.count ("<EOR>"), 7);
    for (auto const * want : {
           "<CALL:5>K1ABC<QSO_DATE:8>20261230<TIME_ON:6>120015<BAND:3>20m<MODE:3>FT8<GRIDSQUARE:4>FN42<FREQ:9>14.074000",
           "<CALL:6>DL1ABC<QSO_DATE:8>20261230<TIME_ON:6>235945<BAND:2>2m<MODE:3>FT8<GRIDSQUARE:4>JO62<FREQ:10>144.174500",
           "<CALL:6>JA1ABC<QSO_DATE:8>20261231<TIME_ON:6>000015<BAND:3>3cm<MODE:3>Q65<GRIDSQUARE:4>PM95<FREQ:12>10368.200000",
           "<CALL:5>G0ABC<QSO_DATE:8>20261201<TIME_ON:6>080000<BAND:4>630m<MODE:3>FT8<GRIDSQUARE:4>IO91<FREQ:8>0.474200",
           "<CALL:4>W1AW<QSO_DATE:8>20261230<TIME_ON:6>123400<BAND:3>20M<MODE:3>FT8<GRIDSQUARE:4>FN31<FREQ:9>14.074000",
           "<CALL:5>F5ABC<QSO_DATE:8>20261230<TIME_ON:6>000500<BAND:3>40M<MODE:3>FT8<GRIDSQUARE:4>JN18<FREQ:8>7.074000",
           "<CALL:6>OK2ABC<QSO_DATE:8>20261230<TIME_ON:6>235900<BAND:2>2M<MODE:3>FT8<GRIDSQUARE:4>JN99<FREQ:10>144.174000"})
      QVERIFY2 (added.contains (want), want);
    QCOMPARE (read (log4om), log4omBefore);   // la sorgente si legge e basta
  }
};

QTEST_GUILESS_MAIN (TestNbmImportWindow)
#include "test_nbm_import_window.moc"
