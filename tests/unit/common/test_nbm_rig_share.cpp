// IC8TEM-Claude (17/12, voce 485, decisione di IC8TEM: il secondo NBMODES sulla stessa radio «Avvisa e parte senza
// CAT»): chiave della radio per il blocco fra istanze e scelta per la sessione (Transceiver/NbmRigShare.hpp).

#include <QtTest>
#include <QLockFile>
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
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (QByteArray::number (2147483644) + '\n' + QCoreApplication::applicationName ().toUtf8 () + '\n'
               + QSysInfo::machineHostName ().toUtf8 () + '\n');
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
};

QTEST_GUILESS_MAIN (TestNbmRigShare)
#include "test_nbm_rig_share.moc"
