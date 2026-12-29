// IC8TEM-Claude (17/12, voce 479, IK0LYL): blocco dell'istanza all'avvio. Copia rimasta viva dopo la X (senza finestre),
// copia appesa, blocco orfano, copia aperta davvero; e la seconda istanza che parte dalle impostazioni della principale.
#include <QtTest>
#include <QTemporaryDir>
#include "widgets/NbmInstanceLock.hpp"

using namespace nbm::instance;

class TestNbmInstanceLock : public QObject
{
  Q_OBJECT

  static LockOwner owner (bool alive, int windows, bool responds, bool sameProgram = true)
  {
    LockOwner o;
    o.infoKnown = true;
    o.sameHost = true;
    o.alive = alive;
    o.sameProgram = sameProgram;
    o.windows = windows;
    o.responds = responds;
    return o;
  }

private Q_SLOTS:
  void deadOwnerIsOrphan ()
  {
    QCOMPARE (judge (owner (false, -1, false)), LockVerdict::Orphan);
    QCOMPARE (judge (owner (false, 0, false)), LockVerdict::Orphan);
  }

  void reusedPidIsOrphan ()
  {
    // il PID ora e' di un altro programma: il blocco non e' di nessun NBMODES
    QCOMPARE (judge (owner (true, 3, true, false)), LockVerdict::Orphan);
  }

  // il caso di IK0LYL: chiuso con la X, nessuna finestra, processo ancora vivo
  void aliveWithoutWindowsIsClosingThenHung ()
  {
    auto const o = owner (true, 0, false);
    QCOMPARE (judge (o), LockVerdict::Closing);
    QCOMPARE (afterWait (o, false), LockVerdict::Hung);   // dopo l'attesa: «chiudi la copia bloccata»
    QCOMPARE (afterWait (owner (false, 0, false), false), LockVerdict::Orphan);   // si e' chiuso da solo nell'attesa
  }

  // voce 681: «Remove Lock File» su Mac e Linux toglieva il blocco anche a un NBMODES aperto
  void removeLockSparesTheLiveCopy ()
  {
    LockOwner o;
    QVERIFY (mayRemoveLock (o));          // file rovinato: non si sa di chi e', decide l'operatore
    o.infoKnown = true;
    o.alive = o.sameProgram = o.surelyOurs = true;
    for (int windows : {-1, 0, 1}) {o.windows = windows; QVERIFY (!mayRemoveLock (o));}
    o.saidClosing = true;
    QVERIFY (!mayRemoveLock (o));         // si sta chiudendo: sta ancora scrivendo
    o.saidClosing = false;
    o.alive = false;
    QVERIFY (mayRemoveLock (o));
    o.alive = true;
    o.surelyOurs = false;                 // PID riusato da un processo che non si puo' leggere: l'operatore non resta fuori
    QVERIFY (mayRemoveLock (o));
    o.sameProgram = false;                // o da un altro programma
    QVERIFY (mayRemoveLock (o));
    o.sameProgram = o.surelyOurs = true;
    o.sameHost = false;
    QVERIFY (mayRemoveLock (o));

    // main.cpp chiede il permesso prima di qualunque cancellazione
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/main.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (f.readAll ());
    int const from = text.indexOf ("LockFileRemovalResult remove_stale_lock_file (QLockFile& lock, QString const& path)\n  {");
    QVERIFY (from > 0);
    auto const body = text.mid (from, text.indexOf ("\n  }\n", from) - from);
    int const guard = body.indexOf ("mayRemoveLock (probe_lock_owner (");
    QVERIFY2 (guard > 0, "si cancella il blocco senza guardare chi lo tiene");
    QVERIFY (guard < body.indexOf ("removeStaleLockFile ()"));
    QVERIFY (guard < body.indexOf ("lock_file.remove ()"));
    QCOMPARE (text.count ("lock_file.remove ()"), 1);
  }

  // revisione: doppio clic sull'icona su un PC lento, la prima copia non ha ancora finestre: mai «bloccata»
  void youngCopyIsNeverStuck ()
  {
    auto o = owner (true, 0, false);
    o.ageMs = 5000;
    QCOMPARE (judge (o), LockVerdict::Running);
    QCOMPARE (afterWait (o, false), LockVerdict::Running);
    o.ageMs = kYoungMs;
    QCOMPARE (judge (o), LockVerdict::Closing);
    o.ageMs = 3 * 3600 * 1000;   // IK0LYL: ore di funzionamento
    QCOMPARE (afterWait (o, false), LockVerdict::Hung);
    o.alive = false;
    o.ageMs = 1000;              // morto resta orfano, anche se giovane
    QCOMPARE (judge (o), LockVerdict::Orphan);
  }

  void windowsNotRespondingIsHung ()
  {
    QCOMPARE (judge (owner (true, 2, false)), LockVerdict::Hung);
  }

  void respondingWindowIsRunning ()
  {
    QCOMPARE (judge (owner (true, 1, true)), LockVerdict::Running);
    QCOMPARE (afterWait (owner (true, 1, true), false), LockVerdict::Running);
  }

  void unknownStaysAsBefore ()
  {
    LockOwner o;                    // getLockInfo non riuscito
    QCOMPARE (judge (o), LockVerdict::Running);
    auto other = owner (true, 0, false);
    other.sameHost = false;         // blocco di un altro computer (cartella in rete)
    QCOMPARE (judge (other), LockVerdict::Running);
    QCOMPARE (judge (owner (true, -1, false)), LockVerdict::Running);   // finestre non note (fuori da Windows)
  }

  // voce 652: fuori da Windows non si vedono le finestre: chi si chiude lo scrive accanto al blocco
  void aCopyThatSaidItIsClosing ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const lock = dir.filePath (QStringLiteral ("NBMODES-IC8TEM.lock"));
    QVERIFY (!saidClosing (lock, 4711));
    QVERIFY (noteClosing (lock, 4711));
    QVERIFY (saidClosing (lock, 4711));
    QVERIFY (!saidClosing (lock, 4712));       // il foglietto e' di una copia di prima
    QVERIFY (!saidClosing (lock, 0));
    QVERIFY (noteClosing (lock, 99));          // corto dopo lungo: niente cifre avanzate
    QVERIFY (saidClosing (lock, 99));
    // chiamata di nuovo (closeEvent, poi aboutToQuit) non lo riscrive: chi aspetta poteva trovarlo vuoto
    {
      QFile f {closingNotePath (lock)};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Truncate) && f.write ("99\n") == 3);
    }
    QVERIFY (noteClosing (lock, 99));
    QCOMPARE (QFileInfo {closingNotePath (lock)}.size (), qint64 (3));
    forgetClosing (lock);
    QVERIFY (!saidClosing (lock, 99));
    forgetClosing (lock);                      // due volte: niente

    auto o = owner (true, -1, false);          // Mac e Linux
    QCOMPARE (judge (o), LockVerdict::Running);
    o.saidClosing = true;
    QCOMPARE (judge (o), LockVerdict::Closing);
    QCOMPARE (afterWait (o, true), LockVerdict::Hung);   // «chiudi la copia bloccata e riparti normalmente»
    // chi l'ha scritto finisce da solo entro il limite della chiusura: lo si aspetta di piu' prima di proporre di ucciderlo
    QVERIFY (closingWaitMs (o) >= 60000);
    QCOMPARE (closingWaitMs (owner (true, 0, false)), kClosingWaitMs);   // versioni di prima: come prima
    o.alive = false;
    QCOMPARE (afterWait (o, true), LockVerdict::Orphan);

    auto w = owner (true, 0, false);           // Windows, aperto e chiuso nel primo minuto e mezzo
    w.ageMs = 20000;
    QCOMPARE (judge (w), LockVerdict::Running);
    w.saidClosing = true;
    QCOMPARE (judge (w), LockVerdict::Closing);
    w.windows = 1;                             // la finestra e' tornata (cambio di configurazione)
    w.responds = true;
    QCOMPARE (judge (w), LockVerdict::Running);
    w.sameHost = false;
    QCOMPARE (judge (w), LockVerdict::Running);
  }

  // voce 652, seconda revisione: il foglietto sparisce (cambio di configurazione) o compare mentre l'altra copia aspetta. Su
  // Windows si proponeva subito, come pulsante predefinito, di uccidere una copia sana
  void theNoteChangesMeanwhile ()
  {
    auto o = owner (true, 0, false);           // Windows, aperto da ore, finestra chiusa
    o.ageMs = 3 * 3600 * 1000;
    o.saidClosing = true;
    QCOMPARE (judge (o), LockVerdict::Closing);
    QCOMPARE (afterWait (o, true), LockVerdict::Hung);
    QCOMPARE (afterWait (o, false), LockVerdict::Closing);   // comparso nell'attesa, o col messaggio a video: la si aspetta
    o.saidClosing = false;                     // la finestra sta per tornare
    QCOMPARE (afterWait (o, true), LockVerdict::Running);
    QCOMPARE (afterWait (o, false), LockVerdict::Hung);      // mai avuto: come prima (IK0LYL)
    o.windows = 1;                             // appena mostrata e ancora occupata
    QCOMPARE (afterWait (o, true), LockVerdict::Running);
    QCOMPARE (afterWait (o, false), LockVerdict::Hung);
    o.alive = false;
    QCOMPARE (afterWait (o, true), LockVerdict::Orphan);

    auto left = owner (true, 1, false);        // una finestra secondaria rimasta a video durante la chiusura
    left.saidClosing = true;
    QCOMPARE (judge (left), LockVerdict::Closing);
    left.responds = true;
    QCOMPARE (judge (left), LockVerdict::Running);
  }

  // voce 652: chi ha aspettato la chiusura di un'altra copia e' partito da piu' di 90 s, ma si sta aprendo adesso: un altro
  // doppio clic lo dava per bloccato
  void theAgeStartsFromTheLock ()
  {
    QCOMPARE (openingAgeMs (95000, 4000), qint64 (4000));
    QCOMPARE (openingAgeMs (3 * 3600 * 1000, 3 * 3600 * 1000 - 900), qint64 (3 * 3600 * 1000 - 900));   // avvio di sempre
    QCOMPARE (openingAgeMs (5000, 60000), qint64 (5000));   // file piu' vecchio del processo: non puo' essere suo
    QCOMPARE (openingAgeMs (95000, -1), qint64 (95000));    // orologio spostato indietro
    QCOMPARE (openingAgeMs (-1, 4000), qint64 (-1));
    auto o = owner (true, 0, false);
    o.ageMs = 95000;
    QCOMPARE (judge (o), LockVerdict::Closing);
    o.ageMs = openingAgeMs (95000, 4000);
    QCOMPARE (judge (o), LockVerdict::Running);
  }

  // voce 652, seconda revisione: sul Mac il nome del computer cambia con la rete, e il blocco non sembrava piu' suo
  void theNameOfTheMacChanges ()
  {
    QVERIFY (sameComputer (QStringLiteral ("iMac.local"), QStringLiteral ("iMac.local"), false));
    QVERIFY (sameComputer (QString {}, QStringLiteral ("iMac.local"), false));
    QVERIFY (!sameComputer (QStringLiteral ("iMac.local"), QStringLiteral ("iMac.lan"), false));   // cartella in rete
    QVERIFY (sameComputer (QStringLiteral ("iMac.local"), QStringLiteral ("iMac.lan"), true));
#ifdef Q_OS_MACOS
    QVERIFY (kTempIsLocal);
#else
    QVERIFY (!kTempIsLocal);
#endif
  }

  // voce 652: il messaggio «gia' aperto» dice che cosa fare solo se puo' non esserci nessuna finestra
  void whoMayHaveNoWindow ()
  {
    QVERIFY (mayHaveNoWindow (owner (true, -1, false)));
    QVERIFY (mayHaveNoWindow (owner (true, 0, false)));
    QVERIFY (!mayHaveNoWindow (owner (true, 1, true)));
    QVERIFY (!mayHaveNoWindow (owner (false, -1, false)));
    QVERIFY (!mayHaveNoWindow (LockOwner {}));
    auto other = owner (true, -1, false);
    other.sameHost = false;
    QVERIFY (!mayHaveNoWindow (other));
  }

  void programNameIgnoresCaseAndFolder ()
  {
    QVERIFY (sameProgramName (QStringLiteral ("C:/Program Files/NBMODES-IC8TEM/bin/nbmodes.exe"),
                              QStringLiteral ("D:/altro/NBMODES.EXE")));
    QVERIFY (!sameProgramName (QStringLiteral ("C:/Windows/notepad.exe"), QStringLiteral ("C:/x/nbmodes.exe")));
    QVERIFY (!sameProgramName (QString {}, QStringLiteral ("nbmodes.exe")));
  }

  void secondInstanceStartsFromMainSettingsWithoutRadio ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const base = dir.filePath (QStringLiteral ("NBMODES-IC8TEM/NBMODES-IC8TEM.ini"));
    QVERIFY (QDir {}.mkpath (dir.filePath (QStringLiteral ("NBMODES-IC8TEM"))));
    // ogni istanza ha la sua cartella (ConfigLocation dipende dal nome): quella nuova non esiste ancora
    auto const mine = dir.filePath (QStringLiteral ("NBMODES-IC8TEM - IC9700/NBMODES-IC8TEM - IC9700.ini"));
    {
      QSettings s {base, QSettings::IniFormat};
      s.setValue (QStringLiteral ("Configuration/MyCall"), QStringLiteral ("IK0LYL"));
      s.setValue (QStringLiteral ("Configuration/MyGrid"), QStringLiteral ("JN61"));
      s.setValue (QStringLiteral ("Configuration/Rig"), QStringLiteral ("Yaesu FTDX-10"));
      s.setValue (QStringLiteral ("Configuration/CATSerialPort"), QStringLiteral ("COM5"));
      s.setValue (QStringLiteral ("Configuration/PTTMethod"), 2);
      s.setValue (QStringLiteral ("Configuration/PTTport"), QStringLiteral ("COM6"));
      // voce 565: lo stesso SDR aperto due volte, e i pacchetti di due copie mescolati sulle porte di MAP65 e QMAP
      for (auto const * k : {"NBM/Sdr/Enabled", "NBM/Sdr/IqOut", "NBM/Sdr/Ch2Enabled", "NBM/Sdr/SameFreq"}) s.setValue (k, true);
      s.setValue (QStringLiteral ("NBM/Sdr/IqOutCenterMHz"), 144.120);
      s.setValue (QStringLiteral ("NBM/Instance/Color"), QStringLiteral ("#d93025"));
      s.sync ();
    }
    QVERIFY (prepareSecondInstanceIni (base, mine));
    QSettings n {mine, QSettings::IniFormat};
    QCOMPARE (n.value (QStringLiteral ("Configuration/MyCall")).toString (), QStringLiteral ("IK0LYL"));
    QCOMPARE (n.value (QStringLiteral ("Configuration/MyGrid")).toString (), QStringLiteral ("JN61"));
    for (auto const& k : radioKeys ()) QVERIFY2 (!n.contains (k), qPrintable (k));
    for (auto const * k : {"NBM/Sdr/Enabled", "NBM/Sdr/IqOut", "NBM/Sdr/Ch2Enabled", "NBM/Sdr/SameFreq"}) QVERIFY2 (!n.contains (k), k);
    QCOMPARE (n.value (QStringLiteral ("NBM/Sdr/IqOutCenterMHz")).toDouble (), 144.120);
    QCOMPARE (n.value (QStringLiteral ("NBM/Instance/CopiedFrom")).toString (), QStringLiteral ("NBMODES-IC8TEM"));
    // la principale resta com'era
    QSettings b {base, QSettings::IniFormat};
    QCOMPARE (b.value (QStringLiteral ("Configuration/Rig")).toString (), QStringLiteral ("Yaesu FTDX-10"));
    // una seconda istanza gia' usata non si tocca
    n.setValue (QStringLiteral ("Configuration/Rig"), QStringLiteral ("Icom IC-9700"));
    n.sync ();
    QVERIFY (!prepareSecondInstanceIni (base, mine));
    QSettings again {mine, QSettings::IniFormat};
    QCOMPARE (again.value (QStringLiteral ("Configuration/Rig")).toString (), QStringLiteral ("Icom IC-9700"));
  }

  // voce 825 (DK5EW, IC-9700 e FTDX-10)
  void secondInstanceNames ()
  {
    for (auto const * good : {"IC9700", "IC-9700", "FTDX10", "FTDX-10", "FT DX 10", " ic9700 ", "IC9700 & FTDX10", "QO-100 (2)"})
      QVERIFY2 (secondInstanceNameProblem (QString::fromUtf8 (good)).isEmpty (), good);
    for (auto const * bad : {"IC9700/FTDX10", "IC9700\\1", "IC9700, FTDX10", "IC9700:1", "FTDX10?", "FT*", "<IC9700>", "a|b", "\"IC9700\"", "IC9700."})
      QCOMPARE (secondInstanceNameProblem (QString::fromUtf8 (bad)), QStringLiteral ("chars"));
    QCOMPARE (secondInstanceNameProblem (QStringLiteral ("  ")), QStringLiteral ("name"));
    QCOMPARE (secondInstanceNameProblem (QStringLiteral ("IC9700"), true), QStringLiteral ("used"));
  }

  // voce 825: i QSO che la principale deve ancora mandare a Wavelog, QRZ o Club Log restano solo suoi
  void secondInstanceDoesNotRepeatWaitingQsos ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const base = dir.filePath (QStringLiteral ("a.ini")), mine = dir.filePath (QStringLiteral ("b/b.ini"));
    QStringList const held {QStringLiteral ("NBM/Held/Wavelog"), QStringLiteral ("MultiSettings/FTDX-10/NBM/Held/Uploads")};
    {
      QSettings s {base, QSettings::IniFormat};
      for (auto const& k : held) s.setValue (k, QByteArray {"<CALL:6>IK0LYL<EOR>"});
      s.setValue (QStringLiteral ("MultiSettings/FTDX-10/Configuration/Rig"), QStringLiteral ("Yaesu FTDX-10"));
      s.sync ();
    }
    QVERIFY (prepareSecondInstanceIni (base, mine));
    QSettings const n {mine, QSettings::IniFormat}, b {base, QSettings::IniFormat};
    for (auto const& k : held)
      {
        QVERIFY2 (!n.contains (k), qPrintable (k));
        QVERIFY2 (b.contains (k), qPrintable (k));
      }
    QCOMPARE (n.value (QStringLiteral ("MultiSettings/FTDX-10/Configuration/Rig")).toString (), QStringLiteral ("Yaesu FTDX-10"));
  }

  void secondInstanceWithoutMainSettings ()
  {
    QTemporaryDir dir;
    QVERIFY (!prepareSecondInstanceIni (dir.filePath (QStringLiteral ("manca.ini")), dir.filePath (QStringLiteral ("b.ini"))));
    QVERIFY (!QFileInfo::exists (dir.filePath (QStringLiteral ("b.ini"))));
    QVERIFY (!prepareSecondInstanceIni (dir.filePath (QStringLiteral ("a.ini")), dir.filePath (QStringLiteral ("a.ini"))));
  }
};

QTEST_GUILESS_MAIN (TestNbmInstanceLock);

#include "test_nbm_instance_lock.moc"
