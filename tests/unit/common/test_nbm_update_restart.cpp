// IC8TEM-Claude (20/12, voce 546, tester IU1DOF, IC8TEM: «inserisci commit che appena si aggiorna lui si riavvia e
// recupera le impostazioni»): riavvio dopo l'aggiornamento senza seconda istanza, impostazioni di prima rimesse se il
// primo avvio dopo l'aggiornamento le trova vuote, script che riavvia anche quando rinuncia a copiare.
// Caso vero (registro di IU1DOF, 20/12 UTC): 09:26:20 «riavvio per passare dalla 1.10.0 alla 1.11.0», crash in chiusura,
// 09:30:15 «AGGIORNAMENTO non riuscito ... ERRORE 32 ... libhamlib-4.dll», finestra della seconda copia a ogni tentativo.
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include "widgets/NbmUpdateRestart.hpp"

using namespace nbm::updrestart;

namespace
{
  QByteArray const kMine = "[MultiSettings]\r\nCurrentName=Default\r\n\r\n[Configuration]\r\nMyCall=IU1DOF\r\nMyGrid=JN34RH\r\n"
                           "Rig=Icom IC-7610\r\nCATSerialPort=COM4\r\n\r\n[NBM]\r\nUpdate\\Pending=1.11.0\r\n";
  // .ini di serie, come dopo un primo avvio: c'e', e' sano, ma senza nominativo
  QByteArray const kDefault = "[Configuration]\r\nMyCall=\r\nRig=None\r\n\r\n[Common]\r\nMode=FT8\r\n";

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

  QDateTime const kNow {QDate {2026, 12, 20}, QTime {10, 30, 14}};
}

class TestNbmUpdateRestart : public QObject
{
  Q_OBJECT

private slots:
  // il riavvio fatto dallo script si riconosce solo dal segno; un avvio a mano no
  void restartSeenOnlyWithMarker ()
  {
    QProcessEnvironment env;
    QVERIFY (!fromEnvironment (env).active);
    QVERIFY (offerSecondInstance (fromEnvironment (env)));
    env.insert ("NBM_UPD_FROM", "1.12.0");   // variabili senza il segno (vecchio script): non e' il riavvio
    QVERIFY (!fromEnvironment (env).active);
    env.insert ("NBM_UPD_RESTART", "1");
    env.insert ("NBM_UPD_TO", "1.12.1");
    env.insert ("NBM_UPD_LOG", "C:\\Temp\\NBMODES-IC8TEM-update\\apply.log");
    auto const r = fromEnvironment (env);
    QVERIFY (r.active);
    QCOMPARE (r.from, QStringLiteral ("1.12.0"));
    QCOMPARE (r.to, QStringLiteral ("1.12.1"));
    QVERIFY (!offerSecondInstance (r));   // IU1DOF: mai la finestra della seconda copia dopo l'aggiornamento
  }

  // voce 631: MAP65 e QMAP aperti da questa cartella fermano l'aggiornamento, quelli di WSJT-X no
  void programsHoldingTheFolder ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QVERIFY (QDir {dir.path ()}.mkpath ("bin") && QDir {dir.path ()}.mkpath ("altro/bin"));
    auto const bin = dir.filePath ("bin");
    auto const at = [] (QString const& folder, QString const& exe) {return QDir::toNativeSeparators (folder + '/' + exe);};
    QVERIFY (programsHoldingFolder ({}, bin).isEmpty ());
    QVERIFY (programsHoldingFolder ({{"map65.exe", at (dir.filePath ("altro/bin"), "map65.exe")}}, bin).isEmpty ());
    QVERIFY (programsHoldingFolder ({{"nbmodes.exe", at (bin, "nbmodes.exe")}, {"jt9.exe", at (bin, "jt9.exe")}}, bin).isEmpty ());
    QCOMPARE (programsHoldingFolder ({{"QMAP.EXE", at (bin.toUpper (), "QMAP.EXE")}, {"map65.exe", at (bin, "map65.exe")},
                                      {"map65.exe", at (bin, "map65.exe")}}, bin + '/'), (QStringList {"MAP65", "QMAP"}));
    QCOMPARE (programsHoldingFolder ({{"qmap.exe", {}}}, bin), QStringList {"QMAP"});   // percorso non leggibile: si aspetta
  }

  // l'attesa viene prima dello script e del conto dei tentativi
  void waitingIsNotAFailedTry ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/NbmUpdater.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (f.readAll ());
    int const from = text.indexOf (QStringLiteral ("bool Updater::applyAndRestart"));
    int const wait = text.indexOf (QStringLiteral ("programsInUse (QCoreApplication::applicationDirPath ())"), from);
    int const tries = text.indexOf (QStringLiteral ("PendingTries\""), from);
    int const script = text.indexOf (QStringLiteral ("NBM_UPD_FROM"), from);
    QVERIFY (from > 0 && wait > from);
    QVERIFY (script > wait);
    QVERIFY (tries > wait);
    // voce 671: ogni attesa dice anche qual e', se no la finestra principale parla solo della prima
    for (auto const& w : {qMakePair (QStringLiteral ("until the other NBMODES windows are closed"), QStringLiteral ("Wait::OtherWindows")),
                          qMakePair (QStringLiteral ("until MAP65 and QMAP are closed"), QStringLiteral ("Wait::Programs"))})
      {
        int const said = text.indexOf (w.first, from), reason = text.indexOf (w.second, from);
        QVERIFY2 (said > 0 && reason > said && reason < text.indexOf (QStringLiteral ("return false;"), said), qPrintable (w.second));
      }
    int const reset = text.indexOf (QStringLiteral ("waiting_ = Wait::None;"), from);
    QVERIFY (reset > from && reset < wait);
  }

  // le variabili non restano ai processi figli
  void environmentCleared ()
  {
    qputenv ("NBM_UPD_RESTART", "1");
    qputenv ("NBM_UPD_ARGS", " \"-r\" \"IC9700\"");
    clearEnvironment ();
    for (auto const& n : envNames ()) QVERIFY2 (!qEnvironmentVariableIsSet (n.toLatin1 ().constData ()), qPrintable (n));
    QVERIFY (envNames ().contains ("NBM_UPD_RESTART"));
  }

  void noteGoesToApplyLog ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    Restart r;
    QVERIFY (!noteInApplyLog (r, "niente log"));   // senza percorso non si scrive
    r.active = true;
    r.log = dir.filePath ("apply.log");
    write (r.log, "20/12/2026 10:26:20 NBMODES 1.12.0 verso 1.12.1: attendo la chiusura (PID 7400)\r\n");
    QVERIFY (noteInApplyLog (r, "riavvio dopo l'aggiornamento: NBMODES gia' aperto (PID 9056)", kNow));
    auto const text = read (r.log);
    QVERIFY (text.startsWith ("20/12/2026 10:26:20"));   // la riga dello script resta
    QVERIFY (text.contains ("20/12/2026 10:30:14 riavvio dopo l'aggiornamento: NBMODES gia' aperto (PID 9056)"));
  }

  // avvio normale: nessuna copia, niente da fare (e niente file creati)
  void noBackupNothingDone ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kDefault);
    auto const r = recoverAfterUpdate (ini, kNow);
    QCOMPARE (r.what, Recover::NoBackup);
    QCOMPARE (read (ini), kDefault);
    QCOMPARE (QDir {dir.path ()}.entryList (QDir::Files).size (), 1);
  }

  void saveOnlyHealthyIni ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    QVERIFY (!saveBeforeUpdate (ini));   // manca
    write (ini, QByteArray (64, '\0'));
    QVERIFY (!saveBeforeUpdate (ini));   // rovinato: non diventa la copia
    QVERIFY (!QFileInfo::exists (settingsBackupPath (ini)));
    write (ini, kMine);
    QVERIFY (saveBeforeUpdate (ini));
    QCOMPARE (read (settingsBackupPath (ini)), kMine);
    QCOMPARE (settingsBackupPath (ini), ini + ".nbm-update");
  }

  // il caso di IU1DOF dopo la correzione: .ini vero intatto -> resta com'e'
  void goodIniKept ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kMine);
    QVERIFY (saveBeforeUpdate (ini));
    QByteArray changed = kMine;
    changed.replace ("MyGrid=JN34RH", "MyGrid=JN34RI");   // cambiato dopo la copia (chiusura): si tiene il nuovo
    write (ini, changed);
    auto const r = recoverAfterUpdate (ini, kNow);
    QCOMPARE (r.what, Recover::IniGood);
    QCOMPARE (read (ini), changed);
  }

  // .ini di serie (senza nominativo) mentre la copia ce l'ha: si rimette, quello trovato resta accanto
  void defaultIniRestored ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kMine);
    QVERIFY (saveBeforeUpdate (ini));
    write (ini, kDefault);
    auto const r = recoverAfterUpdate (ini, kNow);
    QCOMPARE (r.what, Recover::Restored);
    QVERIFY (r.noCall);
    QCOMPARE (read (ini), kMine);
    QCOMPARE (r.keptAs, ini + ".dopo-aggiornamento-20261220-103014");
    QCOMPARE (read (r.keptAs), kDefault);
    QCOMPARE (callsignIn (ini), QStringLiteral ("IU1DOF"));
    QCOMPARE (QSettings (ini, QSettings::IniFormat).value ("NBM/Update/Pending").toString (), QStringLiteral ("1.11.0"));
  }

  // IC8TEM-Claude (22/12, voce 650): profilo in uso senza nominativo, ma un altro ce l'ha: non sono impostazioni di serie
  void anotherProfileHasTheCall ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kMine);
    QVERIFY (saveBeforeUpdate (ini));
    {
      QFile::remove (ini);
      QSettings s {ini, QSettings::IniFormat};
      s.setValue ("Configuration/Rig", "None");
      s.setValue ("MultiSettings/CurrentName", "Prova");
      s.setValue ("MultiSettings/Casa/Configuration/MyCall", "K1ABC");
    }
    QCOMPARE (callsignIn (ini), QStringLiteral ("K1ABC"));
    auto const found = read (ini);
    QCOMPARE (recoverAfterUpdate (ini, kNow).what, Recover::IniGood);
    QCOMPARE (read (ini), found);
  }

  // .ini sparito (la voce 499 non lo rimette: puo' essere tolto apposta; qui c'e' un aggiornamento in corso)
  void missingIniRestored ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kMine);
    QVERIFY (saveBeforeUpdate (ini));
    QVERIFY (QFile::remove (ini));
    auto const r = recoverAfterUpdate (ini, kNow);
    QCOMPARE (r.what, Recover::Restored);
    QVERIFY (r.keptAs.isEmpty ());
    QCOMPARE (read (ini), kMine);
  }

  // .ini rovinato (scrittura interrotta) senza .lastgood buona: si rimette la copia
  void brokenIniRestored ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kMine);
    QVERIFY (saveBeforeUpdate (ini));
    write (ini, QByteArray (128, '\0'));
    auto const r = recoverAfterUpdate (ini, kNow);
    QCOMPARE (r.what, Recover::Restored);
    QCOMPARE (r.found, nbm::inibackup::Health::NulBytes);
    QCOMPARE (read (ini), kMine);
  }

  // copia rovinata o anch'essa senza nominativo: non si peggiora niente
  void badOrEmptyBackupNotUsed ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    write (ini, kDefault);
    write (settingsBackupPath (ini), kDefault);   // anche la copia era di serie: si tiene il .ini
    QCOMPARE (recoverAfterUpdate (ini, kNow).what, Recover::IniGood);
    QCOMPARE (read (ini), kDefault);
    write (settingsBackupPath (ini), QByteArray (32, '\0'));   // copia rovinata (scrittura interrotta)
    QVERIFY (QFile::remove (ini));
    QCOMPARE (recoverAfterUpdate (ini, kNow).what, Recover::BackupBad);
    QVERIFY (!QFileInfo::exists (ini));
  }

  void dropBackupAfterGoodStart ()
  {
    QTemporaryDir dir;
    QString const ini = dir.filePath ("NBMODES-IC8TEM.ini");
    QVERIFY (dropBackup (ini));   // niente da cancellare: va bene
    write (ini, kMine);
    QVERIFY (saveBeforeUpdate (ini));
    QVERIFY (dropBackup (ini));
    QVERIFY (!QFileInfo::exists (settingsBackupPath (ini)));
    QCOMPARE (recoverAfterUpdate (ini, kNow).what, Recover::NoBackup);
  }

  // lo script: ogni uscita riavvia NBMODES, anche quando rinuncia a copiare con la versione vecchia ancora viva
  void scriptRestartsOnEveryPath ()
  {
    auto const s = applyScript ("7400");
    QVERIFY (s.startsWith ("@echo off\r\n"));
    QVERIFY (s.contains ("PID eq 7400"));
    QVERIFY (s.contains ("if %n% GEQ 120 goto giveup"));
    QVERIFY (!s.contains ("GEQ 120 goto copy"));   // 1.10.0: copiava con la versione vecchia aperta (ERRORE 32)
    auto const blocks = s.split (QRegularExpression {"\r\n:(?=[a-z]+\r\n)"});
    int checked = 0;
    for (auto const& b : blocks)
      {
        auto const label = b.section ("\r\n", 0, 0);
        if (label == "copy" || label == "restore" || label == "restorefailed" || label == "nobackup" || label == "giveup")
          {
            QVERIFY2 (b.contains ("start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%"), qPrintable (label));
            ++checked;
          }
      }
    QCOMPARE (checked, 5);
    // giveup: niente robocopy, solo il riavvio della versione di prima
    auto const giveup = s.mid (s.indexOf ("\r\n:giveup\r\n"));
    QVERIFY (!giveup.contains ("robocopy"));
    QVERIFY (giveup.contains ("ancora aperto dopo 4 minuti"));
    // tutto ASCII: cmd legge lo script in OEM
    for (auto const c : s) QVERIFY (c.unicode () < 128);
  }
};

QTEST_GUILESS_MAIN (TestNbmUpdateRestart)
#include "test_nbm_update_restart.moc"
