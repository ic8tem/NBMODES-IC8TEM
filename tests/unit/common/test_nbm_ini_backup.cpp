// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Copia di sicurezza»): copia dell'ultimo .ini buono e ripristino all'avvio
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include "widgets/NbmIniBackup.hpp"

using namespace nbm::inibackup;

namespace
{
  QByteArray const kGood = "[MultiSettings]\r\nCurrentName=Default\r\n\r\n[Configuration]\r\nMyCall=IC8TEM\r\n"
                           "Rig=Yaesu FT-991\r\nCATSerialPort=COM4\r\n\r\n[MainWindow]\r\ngeometry=@ByteArray(\\x1\\xd9)\r\n";

  void write (QString const& path, QByteArray const& data)
  {
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Truncate));
    QCOMPARE (f.write (data), data.size ());
  }

  QByteArray read (QString const& path)
  {
    QFile f {path};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
  }
}

class TestNbmIniBackup : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void healthOfTheContent ()
  {
    QCOMPARE (checkBytes (kGood), Health::Good);
    QCOMPARE (checkBytes ("[A]\nx=1\n"), Health::Good);            // a capo solo LF (Linux)
    QCOMPARE (checkBytes (QByteArray {}), Health::Empty);
    QCOMPARE (checkBytes ("\r\n  \r\n"), Health::Empty);
    QByteArray nul = kGood;
    nul.replace (30, 40, QByteArray (40, '\0'));                    // corrente staccata: blocchi di zeri
    QCOMPARE (checkBytes (nul), Health::NulBytes);
    QCOMPARE (checkBytes (QByteArray (4096, '\0')), Health::NulBytes);
    QCOMPARE (checkBytes (kGood.left (kGood.size () - 7)), Health::CutMidLine);
    QCOMPARE (checkBytes ("x=1\ny=2\n"), Health::NoSections);
    QCOMPARE (checkBytes ("[A]\nx=1\nfrase senza uguale\n"), Health::Garbled);
    // ritoccato a mano con Blocco note: BOM all'inizio, ultima riga senza a capo
    QCOMPARE (checkBytes ("\xEF\xBB\xBF" + kGood), Health::Good);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\ny=2"), Health::Good);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\n[B]"), Health::Good);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\ny=\"due parole\""), Health::Good);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\ny=\"due par"), Health::CutMidLine);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\n[Mai"), Health::CutMidLine);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\nMyCa"), Health::CutMidLine);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\nRR73="), Health::CutMidLine);
    // tagliato nella prova vera del 18/12 (20000 byte di un .ini di 46 kB): virgoletta «\"» dentro il valore
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\nF=\"@String(@Variant(\\0\\x7f\\\"JT65\\0\\"), Health::CutMidLine);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\nF=\"@String(@Variant(\\0\\x7f\\\"JT65\\0)\""), Health::Good);
    QCOMPARE (checkBytes ("[A]\r\nx=1\r\nF=\"a\\\""), Health::CutMidLine);
  }

  // un .ini vero scritto da QSettings (valori con virgole, spazi, a capo, byte) e' sano
  void realQSettingsFileIsGood ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    {
      QSettings s {ini, QSettings::IniFormat};
      s.setValue ("MultiSettings/CurrentName", "Default");
      s.setValue ("Configuration/MyCall", "IC8TEM");
      s.setValue ("Configuration/Macros", QStringList {"TNX 73 GL", "a, b = c"});
      s.setValue ("Configuration/Note", "riga uno\nriga due");
      s.setValue ("MainWindow/geometry", QByteArray ("\x01\x00\xff=[]", 6));
      s.setValue ("MultiSettings/Contest/Configuration/MyCall", "IC8TEM/P");   // configurazioni multiple
      s.sync ();
      QCOMPARE (s.status (), QSettings::NoError);
    }
    QCOMPARE (checkFile (ini), Health::Good);
  }

  void keepWritesOnlyGoodFiles ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM - laytest.ini");   // istanza con --rig-name
    QCOMPARE (checkFile (ini), Health::Missing);
    QVERIFY (!keep (ini));
    write (ini, kGood);
    Health h;
    QVERIFY (keep (ini, &h));
    QCOMPARE (h, Health::Good);
    QCOMPARE (read (backupPath (ini)), kGood);
    QVERIFY (!keep (ini));                       // uguale: niente da scrivere
    // rovinato durante la sessione: la copia buona resta
    write (ini, QByteArray (512, '\0'));
    QVERIFY (!keep (ini, &h));
    QCOMPARE (h, Health::NulBytes);
    QCOMPARE (read (backupPath (ini)), kGood);
  }

  void startupPutsBackTheGoodCopy ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kGood);
    QVERIFY (keep (ini));
    write (ini, kGood.left (45));                // troncato a meta' riga («[Con»)
    auto const r = checkAtStartup (ini, QDateTime {QDate {2026, 12, 18}, QTime {10, 0, 0}});
    QCOMPARE (r.found, Health::CutMidLine);
    QVERIFY (r.restored);
    QCOMPARE (read (ini), kGood);
    QVERIFY (r.keptAs.endsWith (QStringLiteral (".rovinato-20261218-100000")));
    QCOMPARE (read (r.keptAs), kGood.left (45));
    // e QSettings lo legge
    QSettings s {ini, QSettings::IniFormat};
    QCOMPARE (s.value ("Configuration/CATSerialPort").toString (), QStringLiteral ("COM4"));
  }

  void startupLeavesAloneGoodOrMissingFiles ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kGood);
    QVERIFY (keep (ini));
    write (ini, "[MultiSettings]\nCurrentName=Default\n");   // diverso dalla copia ma sano (configurazione azzerata)
    auto r = checkAtStartup (ini);
    QCOMPARE (r.found, Health::Good);
    QVERIFY (!r.restored);
    QCOMPARE (read (ini), QByteArray ("[MultiSettings]\nCurrentName=Default\n"));
    QVERIFY (QFile::remove (ini));               // tolto apposta per ripartire da capo: non si rimette
    r = checkAtStartup (ini);
    QCOMPARE (r.found, Health::Missing);
    QVERIFY (!r.restored);
    QVERIFY (!QFile::exists (ini));
  }

  void startupWithoutAGoodCopyChangesNothing ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, QByteArray {});
    auto r = checkAtStartup (ini);
    QCOMPARE (r.found, Health::Empty);
    QCOMPARE (r.backup, Health::Missing);
    QVERIFY (!r.restored);
    write (backupPath (ini), "rotta");           // anche la copia rovinata: niente
    r = checkAtStartup (ini);
    QVERIFY (!r.restored);
    QCOMPARE (read (ini), QByteArray {});
  }

  void watchSeesChanges ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("a.ini");
    Watch w;
    QVERIFY (!w.changed (ini));
    write (ini, kGood);
    QVERIFY (w.changed (ini));
    QVERIFY (!w.changed (ini));
    write (ini, kGood + "x=1\n");
    QVERIFY (w.changed (ini));
    w.forget ();
    QVERIFY (w.changed (ini));
  }
};

QTEST_GUILESS_MAIN (TestNbmIniBackup);

#include "test_nbm_ini_backup.moc"
