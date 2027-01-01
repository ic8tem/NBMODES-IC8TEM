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

  // voce 930: rovinata anche .lastgood, si rimette la copia del giorno piu' recente fra quelle buone
  void theNewestGoodDayComesBackWhenTheCopyIsRuinedToo ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM - radio [2].ini");
    QDate const today {2027, 1, 1};
    write (dailyPath (ini, today), QByteArray (300, '\0'));                      // oggi: rovinata
    write (dailyPath (ini, today.addDays (-1)), kGood.left (45));                // ieri: tagliata
    write (dailyPath (ini, today.addDays (-3)), kGood);                          // la prima buona
    write (dailyPath (ini, today.addDays (-4)), QByteArray {kGood}.replace ("COM4", "COM9"));
    write (backupPath (ini), "rotta");
    write (ini, QByteArray {});
    QDateTime const now {today, QTime {9, 0, 0}};
    // c'e' la copia di prima dell'aggiornamento: quelle dei giorni non si usano
    auto r = checkAtStartup (ini, now, false);
    QVERIFY (!r.restored && !r.day.isValid ());
    QCOMPARE (read (ini), QByteArray {});
    r = checkAtStartup (ini, now);
    QVERIFY (r.restored);
    QCOMPARE (r.found, Health::Empty);
    QCOMPARE (r.backup, Health::CutMidLine);
    QCOMPARE (r.day, today.addDays (-3));
    QCOMPARE (read (ini), kGood);
    QVERIFY (r.keptAs.endsWith (QStringLiteral (".rovinato-20270101-090000")));
    QCOMPARE (read (r.keptAs), QByteArray {});
    QCOMPARE (dailyDays (ini).size (), 4);                                       // le copie restano tutte
    QVERIFY (!checkAtStartup (ini, now).restored);                               // ora e' sano
  }

  void theLastGoodCopyStillComesFirst ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("a.ini");
    write (dailyPath (ini, QDate {2027, 1, 1}), QByteArray {kGood}.replace ("COM4", "COM9"));
    write (backupPath (ini), kGood);
    write (ini, "rotta");
    auto const r = checkAtStartup (ini, QDateTime {QDate {2027, 1, 1}, QTime {9, 0, 0}});
    QVERIFY (r.restored && !r.day.isValid ());
    QCOMPARE (read (ini), kGood);
  }

  void noGoodDayOrMissingIniChangesNothing ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("a.ini");
    QDate const today {2027, 1, 1};
    QDateTime const now {today, QTime {9, 0, 0}};
    write (dailyPath (ini, today), "rotta");
    write (ini, "rotta anche questa");
    auto r = checkAtStartup (ini, now);
    QVERIFY (!r.restored && !r.day.isValid () && r.keptAs.isEmpty ());
    QCOMPARE (read (ini), QByteArray ("rotta anche questa"));
    // .ini assente: tolto apposta (voce 499), nemmeno la copia di un giorno
    write (dailyPath (ini, today), kGood);
    QVERIFY (QFile::remove (ini));
    r = checkAtStartup (ini, now);
    QVERIFY (!r.restored && !QFile::exists (ini));
  }

  // revisione: i QSO in attesa di un profilo non in uso non si perdono; .lastgood che non si apre (qui e' una cartella)
  void theDayCopyKeepsTheHeldQsos ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("a.ini");
    QDate const today {2027, 1, 1};
    write (dailyPath (ini, today), kGood + "[NBM]\r\nHeld\\wavelog=in attesa\r\nWavKeepDays=7\r\n");
    write (ini, "rotta");
    QVERIFY (QDir {}.mkdir (backupPath (ini)));
    auto const r = checkAtStartup (ini, QDateTime {today, QTime {9, 0, 0}});
    QCOMPARE (r.backup, Health::Unreadable);
    QVERIFY (r.restored);
    QCOMPARE (r.day, today);
    QSettings s {ini, QSettings::IniFormat};
    QCOMPARE (s.value ("NBM/Held/wavelog").toString (), QStringLiteral ("in attesa"));
    QCOMPARE (s.value ("NBM/WavKeepDays").toInt (), 7);
    QCOMPARE (s.value ("Configuration/CATSerialPort").toString (), QStringLiteral ("COM4"));
  }

  // orologio tornato indietro di anni: le copie vere sembrano del futuro, ma si usano
  void aWrongClockStillFindsTheCopies ()
  {
    QDate const d {2026, 12, 20};
    QVector<QDate> const all {d, d.addDays (-1), d.addDays (-2)};
    QCOMPARE (daysToTry (all, d.addDays (-1)), (QVector<QDate> {d.addDays (-1), d.addDays (-2), d}));
    QCOMPARE (daysToTry (all, QDate {2009, 1, 1}), all);
    QCOMPARE (daysToTry (all, d), all);
  }

  // voce 739, IC8TEM: «Sì, ultimi 7 giorni»
  void oneCopyADayAndSevenKept ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM - radio [2].ini");   // «[» nel nome dell'istanza
    write (ini, kGood);
    QDate const first {2026, 12, 1};
    QVERIFY (keepDaily (ini, first));
    write (ini, kGood + "x=1\n");
    QVERIFY (!keepDaily (ini, first));                    // la prima del giorno resta
    QCOMPARE (read (dailyPath (ini, first)), kGood);
    write (ini, "rotta");
    QVERIFY (!keepDaily (ini, first.addDays (1)));        // mai la copia di un file rovinato
    write (ini, kGood);
    write (dir.filePath ("NBMODES-IC8TEM - radio [2].ini.giorno-mio"), "x");   // non e' nostro
    for (int d = 5; d < 14; ++d) QVERIFY (keepDaily (ini, first.addDays (d)));   // dopo 4 giorni a programma spento
    auto const days = dailyDays (ini);
    QCOMPARE (days.size (), 7);
    QCOMPARE (days.first (), first.addDays (13));
    QCOMPARE (days.last (), first.addDays (7));
    QVERIFY (QFile::exists (dir.filePath ("NBMODES-IC8TEM - radio [2].ini.giorno-mio")));
  }

  // batteria dell'orologio scarica: con la data sbagliata le copie vere non spariscono
  void wrongClockKeepsTheRealCopies ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("a.ini");
    write (ini, kGood);
    QDate const day {2026, 12, 10};
    for (int d = 0; d < 7; ++d) QVERIFY (keepDaily (ini, day.addDays (d)));
    QVERIFY (keepDaily (ini, QDate {2009, 1, 1}));
    QCOMPARE (dailyDays (ini).size (), 8);
    QVERIFY (keepDaily (ini, day.addDays (7)));            // orologio di nuovo giusto
    QCOMPARE (dailyDays (ini).size (), 7);
    QCOMPARE (dailyDays (ini).last (), day.addDays (1));
  }

  void theChosenDayComesBackAtTheNextStart ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("a.ini");
    QDate const day {2026, 12, 20};
    write (ini, kGood + "[NBM]\r\nHeld\\wavelog=vecchio\r\n");
    QVERIFY (keepDaily (ini, day));
    QByteArray const now = QByteArray {kGood}.replace ("COM4", "COM9") + "[NBM]\r\nHeld\\uploads=nuovo\r\n";
    write (ini, now);
    QVERIFY (!applyRestore (ini).asked);                   // nessuna richiesta: non si tocca niente
    QCOMPARE (read (ini), now);
    QVERIFY (requestRestore (ini, dailyPath (ini, day)));
    QCOMPARE (read (ini), now);                            // a programma aperto resta com'e'
    auto const r = applyRestore (ini);
    QVERIFY (r.asked && r.restored);
    QVERIFY (!restorePending (ini));
    QCOMPARE (read (beforeRestorePath (ini)), now);
    {
      QSettings s {ini, QSettings::IniFormat};
      QCOMPARE (s.value ("Configuration/CATSerialPort").toString (), QStringLiteral ("COM4"));
      QVERIFY (!s.contains ("NBM/Held/wavelog"));          // QSO gia' mandato: non due volte
      QCOMPARE (s.value ("NBM/Held/uploads").toString (), QStringLiteral ("nuovo"));   // questi aspettano ancora
    }
    // e si torna a quelle di prima
    QVERIFY (requestRestore (ini, beforeRestorePath (ini)));
    QVERIFY (applyRestore (ini).restored);
    QCOMPARE (QSettings (ini, QSettings::IniFormat).value ("Configuration/CATSerialPort").toString (), QStringLiteral ("COM9"));
  }

  void aBadCopyIsNeverPutBack ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("a.ini"), copy = dir.filePath ("copia");
    write (ini, kGood);
    write (copy, kGood.left (45));
    QVERIFY (!requestRestore (ini, copy));
    QVERIFY (!requestRestore (ini, dir.filePath ("non-c-e")));
    QVERIFY (!restorePending (ini));
    write (pendingPath (ini), "rotta");
    auto const r = applyRestore (ini);
    QVERIFY (r.asked && !r.restored);
    QCOMPARE (read (ini), kGood);
    QVERIFY (!restorePending (ini));                       // non si riprova all'infinito
    QVERIFY (requestRestore (ini, ini) && cancelRestore (ini));
    QVERIFY (!applyRestore (ini).asked);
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
