// IC8TEM-Claude (17/12, voce 485, decisione di IC8TEM: il secondo NBMODES sulla stessa radio «Avvisa e parte senza
// CAT»): chiave della radio per il blocco fra istanze e scelta per la sessione (Transceiver/NbmRigShare.hpp).

#include <QtTest>
#include <QLockFile>
#include <QProcess>
#include <QTemporaryDir>
#include "Transceiver/NbmRigShare.hpp"

namespace rs = nbm::rigshare;

class TestNbmRigShare : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void serial_port_key_ignores_case_and_prefix ()
  {
    QCOMPARE (rs::key ("Yaesu FTDX-10", false, {}, true, "COM4"), QString {"cat-com4"});
    QCOMPARE (rs::key ("Yaesu FTDX-10", false, {}, true, "com4"), QString {"cat-com4"});
    QCOMPARE (rs::key ("Yaesu FTDX-10", false, {}, true, "\\\\.\\COM14"), QString {"cat-com14"});
    QCOMPARE (rs::key ("Icom IC-7300", false, {}, true, "/dev/ttyUSB0"), QString {"cat-dev-ttyusb0"});
    QVERIFY (rs::key ("Yaesu FTDX-10", false, {}, true, "").isEmpty ());
    QVERIFY (rs::key ("Yaesu FTDX-10", false, {}, true, "None").isEmpty ());
  }

  Q_SLOT void shared_rig_kinds_are_never_locked ()
  {
    QVERIFY (rs::key ("None", false, {}, false, {}).isEmpty ());
    QVERIFY (rs::key ("Hamlib NET rigctl", false, {}, false, "127.0.0.1:4532").isEmpty ());   // rigctld: piu' client
    QVERIFY (rs::key ("OmniRig Rig 1", false, {}, false, {}).isEmpty ());
  }

  Q_SLOT void tci_key_by_host_port_and_receiver ()
  {
    QCOMPARE (rs::key ("TCI-client1", true, "localhost:30002", false, {}), QString {"tci-localhost-30002-rx1"});
    QCOMPARE (rs::key ("TCI-client1", true, "127.0.0.1:30002", false, {}), QString {"tci-localhost-30002-rx1"});
    QCOMPARE (rs::key ("TCI-client1", true, "LOCALHOST:30002", false, {}), QString {"tci-localhost-30002-rx1"});
    QCOMPARE (rs::key ("TCI-client1", true, "ws://localhost:30002", false, {}), QString {"tci-localhost-30002-rx1"});
    QCOMPARE (rs::key ("TCI-client1", true, "", false, {}), QString {"tci-localhost-40001-rx1"});
    QCOMPARE (rs::key ("TCI-client1", true, "localhost", false, {}), QString {"tci-localhost-40001-rx1"});
    QCOMPARE (rs::key ("TCI-client1", true, "192.168.1.20:40001", false, {}), QString {"tci-192-168-1-20-40001-rx1"});
  }

  Q_SLOT void tci_two_receivers_of_the_same_sdr_are_different_radios ()
  {
    auto const rx1 = rs::key ("TCI-client1", true, "localhost:40001", false, {});
    auto const rx2 = rs::key ("TCI-client2", true, "localhost:40001", false, {});
    QVERIFY (rx1 != rx2);
    QCOMPARE (rx2, QString {"tci-localhost-40001-rx2"});
    QCOMPARE (rs::key ("TCI-client1", true, "localhost:40001#2", false, {}), rx2);   // #N sceglie il ricevitore
    QCOMPARE (rs::key ("TCI-client2", true, "localhost:40001#1", false, {}), rx1);
  }

  Q_SLOT void lock_file_name ()
  {
    QCOMPARE (rs::lockFileName ("cat-com4"), QString {"NBMODES-radio-cat-com4.lock"});
    QVERIFY (rs::lockFileName ({}).isEmpty ());
  }

  Q_SLOT void session_listen_only_is_sticky_for_that_radio ()
  {
    rs::Session s;
    QCOMPARE (s.before ({}), rs::Session::Step::Free);
    QCOMPARE (s.before ("cat-com4"), rs::Session::Step::TryLock);
    s.locked ("cat-com4", false);                         // un altro NBMODES ha la COM4
    QVERIFY (s.listenOnly ("cat-com4"));
    QCOMPARE (s.before ("cat-com4"), rs::Session::Step::ListenOnly);   // anche alle riconnessioni: tutta la sessione
    // l'operatore sceglie un'altra radio: si prova quella
    QCOMPARE (s.before ("cat-com7"), rs::Session::Step::TryLock);
    s.locked ("cat-com7", true);
    QVERIFY (!s.listenOnly ("cat-com7"));
    QCOMPARE (s.before ("cat-com7"), rs::Session::Step::Keep);
    QCOMPARE (s.held (), QString {"cat-com7"});
  }

  // decisione della generale (17/12): lo stesso avvio senza una seconda istanza deve dare lo stesso comportamento di
  // oggi. Blocco preso -> Keep (radio aperta come sempre), anche alle riaperture; blocco illeggibile -> Free (avvio di
  // sempre, si riprova alla prossima apertura); mai ListenOnly senza un altro NBMODES che tiene la radio.
  Q_SLOT void normal_start_without_a_second_copy_is_unchanged ()
  {
    rs::Session s;
    QString const k {"cat-com4"};
    QCOMPARE (s.before (k), rs::Session::Step::TryLock);
    QCOMPARE (s.after (k, rs::Session::Lock::Taken), rs::Session::Step::Keep);
    QVERIFY (!s.listenOnly (k));
    QCOMPARE (s.before (k), rs::Session::Step::Keep);     // riconnessione: nessun nuovo tentativo, niente cambia
    QVERIFY (!s.listenOnly (k));

    rs::Session e;
    QCOMPARE (e.after (k, rs::Session::Lock::Error), rs::Session::Step::Free);
    QVERIFY (!e.listenOnly (k));
    QVERIFY (e.held ().isEmpty ());
    QCOMPARE (e.before (k), rs::Session::Step::TryLock);  // si riprova alla prossima apertura

    rs::Session b;
    QCOMPARE (b.after (k, rs::Session::Lock::Busy), rs::Session::Step::ListenOnly);
    QVERIFY (b.listenOnly (k));
  }

  // un blocco orfano (PID non vivo) non ferma l'avvio: lo toglie QLockFile come per il blocco dell'istanza (479)
  Q_SLOT void orphan_lock_of_a_dead_process_is_removed ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath (rs::lockFileName ("cat-com4"));
    // IC8TEM-Claude (18/12, build x64 di GitHub della 1.11.0): prima il PID era un numero inventato (2147483644). Windows
    // riusa i PID e un numero fisso non e' sicuramente libero. Ora il PID e' quello vero di un processo appena finito
    // (questa prova lanciata con -help); e il nome del PC e' scritto come lo legge QLockFile (sotto)
    qint64 deadPid = 0;
    {
      QProcess child;
      child.start (QCoreApplication::applicationFilePath (), {QStringLiteral ("-help")});
      QVERIFY (child.waitForStarted (10000));
      deadPid = child.processId ();
      QVERIFY (child.waitForFinished (10000));
    }
    QVERIFY (deadPid > 0);
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      // il nome del PC come lo scrive QLockFile di Qt 5 su Windows: la variabile COMPUTERNAME (la shell MSYS2 di
      // GitHub non la passa: QSysInfo::machineHostName dava «IC8TEM» contro «» e il blocco non sembrava di questo PC)
#ifdef Q_OS_WIN
      QByteArray const host = qgetenv ("COMPUTERNAME");
#else
      QByteArray const host = QSysInfo::machineHostName ().toUtf8 ();
#endif
      f.write (QByteArray::number (deadPid) + '\n' + QCoreApplication::applicationName ().toUtf8 () + '\n' + host + '\n');
    }
    QLockFile lock {path};
    lock.setStaleLockTime (0);
    QVERIFY (lock.tryLock (0));
  }

  // revisione: un blocco rovinato (file vuoto) o di un PID riusato non lascia in solo ascolto per sempre: su Windows
  // il file non tenuto da nessuno si cancella e si prende
  Q_SLOT void broken_lock_file_is_taken ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath (rs::lockFileName ("cat-com5"));
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
    }
    QLockFile lock {path};
    lock.setStaleLockTime (0);
    qint64 pid {0};
    QString app;
#ifdef Q_OS_WIN
    QCOMPARE (rs::take (lock, path, &pid, &app), rs::Session::Lock::Taken);
#else
    QCOMPARE (rs::take (lock, path, &pid, &app), rs::Session::Lock::Error);   // illeggibile: avvio normale
#endif
  }

  Q_SLOT void another_radio_taken_clears_the_denied_one ()
  {
    rs::Session s;
    s.locked ("cat-com4", false);
    s.locked ("cat-com7", true);
    QCOMPARE (s.before ("cat-com4"), rs::Session::Step::TryLock);   // tornando alla COM4 si riprova
  }

  // il blocco vero: una seconda copia non lo prende finche' la prima lo tiene; un blocco orfano (processo morto) lo
  // toglie QLockFile da solo (qui: tolto il primo, il secondo lo prende)
  Q_SLOT void lock_file_between_two_holders ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath (rs::lockFileName ("tci-localhost-40001-rx1"));
    QLockFile first {path};
    first.setStaleLockTime (0);
    QVERIFY (first.tryLock (0));
    QLockFile second {path};
    second.setStaleLockTime (0);
    QVERIFY (!second.tryLock (0));
    QCOMPARE (second.error (), QLockFile::LockFailedError);
    // revisione: il ramo «di un altro NBMODES» legge chi lo tiene mentre lo tiene
    qint64 pid {0};
    QString host, app;
    QVERIFY (second.getLockInfo (&pid, &host, &app));
    QCOMPARE (pid, QCoreApplication::applicationPid ());
    QCOMPARE (rs::take (second, path, &pid, &app), rs::Session::Lock::Busy);   // il file tenuto non si cancella
    QVERIFY (QFile::exists (path));
    first.unlock ();
    QVERIFY (second.tryLock (0));
  }

  // IC8TEM-Claude (18/12, voce 491): Test CAT nella copia in solo ascolto, mai verde con la «None»
  Q_SLOT void test_cat_is_never_green_in_listen_only ()
  {
    QVERIFY (rs::testCatGreen (true, false));    // radio vera in linea: verde come sempre
    QVERIFY (!rs::testCatGreen (true, true));    // «None» del solo ascolto: «Radio gia' in uso»
    QVERIFY (!rs::testCatGreen (false, false));  // fuori linea: niente verde
  }

  // IC8TEM-Claude (18/12, voce 491): Test CAT su un'altra porta libera: TX, Tune e CQ restano fermi fino all'OK
  Q_SLOT void test_cat_on_a_free_port_waits_for_ok ()
  {
    using Step = rs::Session::Step;
    // avvio senza Impostazioni aperte: come prima
    auto a = rs::afterOpen (false, true, false);   // radio di un altro NBMODES
    QVERIFY (a.listenOnly);
    QVERIFY (!a.pendingOff);
    a = rs::afterOpen (false, false, false);        // avvio normale
    QVERIFY (!a.listenOnly);
    QVERIFY (!a.pendingOff);
    // in solo ascolto, Test CAT su una porta libera con le Impostazioni aperte: TX ancora ferma, ritorno in sospeso
    a = rs::afterOpen (true, false, true);
    QVERIFY (a.listenOnly);
    QVERIFY (a.pendingOff);
    // poi Test CAT di nuovo sulla radio negata: niente piu' sospeso
    a = rs::afterOpen (true, true, true);
    QVERIFY (a.listenOnly);
    QVERIFY (!a.pendingOff);
    // OK: la TX torna solo se la radio confermata e' nostra o senza porta da bloccare
    QVERIFY (rs::okReleasesListenOnly (true, Step::Keep));
    QVERIFY (rs::okReleasesListenOnly (true, Step::Free));
    QVERIFY (!rs::okReleasesListenOnly (true, Step::ListenOnly));   // OK con la radio negata di prima
    QVERIFY (!rs::okReleasesListenOnly (true, Step::TryLock));      // radio confermata mai aperta
    QVERIFY (!rs::okReleasesListenOnly (false, Step::Keep));        // niente in sospeso: niente da fare
    // sessione: Test CAT su COM7 libera dopo COM4 negata, poi OK con la COM7
    rs::Session s;
    s.after ("cat-com4", rs::Session::Lock::Busy);
    QCOMPARE (s.after ("cat-com7", rs::Session::Lock::Taken), Step::Keep);
    QVERIFY (rs::okReleasesListenOnly (true, s.before ("cat-com7")));
    QVERIFY (!rs::okReleasesListenOnly (true, s.before ("cat-com4")));   // OK tornando alla COM4: resta in solo ascolto
    // revisione avversaria: copia NORMALE con la COM4, Test CAT sulla COM5 di un altro NBMODES (solo ascolto), poi
    // Annulla: riaperta la COM4 (nostra) il ritorno e' in sospeso e la chiusura delle Impostazioni lo conferma
    rs::Session n;
    QCOMPARE (n.after ("cat-com4", rs::Session::Lock::Taken), Step::Keep);
    n.released ();                                                          // radio cambiata: blocco lasciato
    QCOMPARE (n.after ("cat-com5", rs::Session::Lock::Busy), Step::ListenOnly);
    a = rs::afterOpen (false, true, true);
    QVERIFY (a.listenOnly);
    QCOMPARE (n.after ("cat-com4", rs::Session::Lock::Taken), Step::Keep);   // Annulla riapre la COM4
    a = rs::afterOpen (a.listenOnly, false, true);
    QVERIFY (a.pendingOff);
    QVERIFY (rs::okReleasesListenOnly (a.pendingOff, n.before ("cat-com4")));   // la TX torna
    // senza Impostazioni aperte (avvio, riconnessione) una radio libera toglie il solo ascolto come prima
    a = rs::afterOpen (true, false, false);
    QVERIFY (!a.listenOnly);
    QVERIFY (!a.pendingOff);
  }
};

QTEST_GUILESS_MAIN (TestNbmRigShare)
#include "test_nbm_rig_share.moc"
