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
    QCOMPARE (afterWait (o), LockVerdict::Hung);          // dopo l'attesa: «chiudi la copia bloccata»
    QCOMPARE (afterWait (owner (false, 0, false)), LockVerdict::Orphan);   // si e' chiuso da solo nell'attesa
  }

  // revisione: doppio clic sull'icona su un PC lento, la prima copia non ha ancora finestre: mai «bloccata»
  void youngCopyIsNeverStuck ()
  {
    auto o = owner (true, 0, false);
    o.ageMs = 5000;
    QCOMPARE (judge (o), LockVerdict::Running);
    QCOMPARE (afterWait (o), LockVerdict::Running);
    o.ageMs = kYoungMs;
    QCOMPARE (judge (o), LockVerdict::Closing);
    o.ageMs = 3 * 3600 * 1000;   // IK0LYL: ore di funzionamento
    QCOMPARE (afterWait (o), LockVerdict::Hung);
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
    QCOMPARE (afterWait (owner (true, 1, true)), LockVerdict::Running);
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
