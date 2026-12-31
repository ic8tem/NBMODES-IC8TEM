// IC8TEM-Claude (22/12, voce 566, punti 2 e 8): la pulizia dei WAV vecchi in sottofondo toglie gli stessi file di prima,
// non ferma il thread della finestra e si interrompe subito; il primo aggiornamento quotidiano aspetta i caricamenti
#include <QtTest/QtTest>
#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QTemporaryDir>

#include "widgets/NbmDailyStart.hpp"
#include "widgets/NbmWavPrune.hpp"

using namespace nbm::savedfiles;

namespace
{
  QDateTime const now {QDate {2026, 12, 22}, QTime {12, 0}};

  void put (QDir const& dir, QString const& name, int daysAgo, int bytes = 1000)
  {
    QFile f {dir.absoluteFilePath (name)};
    QVERIFY2 (f.open (QIODevice::WriteOnly), qPrintable (name));
    QCOMPARE (f.write (QByteArray (bytes, 'x')), qint64 (bytes));
    f.flush ();
    QVERIFY (f.setFileTime (now.addDays (-daysAgo), QFileDevice::FileModificationTime));
  }

  QString name (int i)
  {
    return now.addSecs (-15 * i).toString (QStringLiteral ("yyMMdd_hhmmss")) + QStringLiteral (".wav");
  }

  // la regola di prima della voce 566, riscritta com'era in MainWindow::nbmPruneSavedWav
  QStringList expectedLeft (QDir dir, int days)
  {
    QStringList left;
    auto const limit = now.addDays (-days);
    dir.setSorting (QDir::Unsorted);
    QSet<QString> gone;
    for (auto const& fi : dir.entryInfoList ({"*.wav", "*.c2"}, QDir::Files | QDir::Writable | QDir::NoSymLinks))
      {
        auto const modified = fi.lastModified ();
        if (!modified.isValid () || !(modified < limit)) continue;
        if (!removableAutomatic (fi.fileName (), modified, now, days)) continue;
        gone.insert (fi.fileName ());
      }
    for (auto const& n : dir.entryList (QDir::Files | QDir::Hidden, QDir::Name)) if (!gone.contains (n)) left << n;
    return left;
  }
}

class TestNbmWavPrune : public QObject
{
  Q_OBJECT

private:
  // voce 932: tetto allo spazio. File da 1000 byte, tetto in byte
  Q_SLOT void capRemovesTheOldestOnly ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    for (int i = 1; i <= 10; ++i) put (dir, name (i), i);            // name (10) = il piu' vecchio
    put (dir, "registrazione.wav", 400, 50000);                      // dell'operatore: non si conta e non si tocca
    put (dir, "241217_123000 IK0NHT.wav", 400, 50000);
    put (dir, "241217_1230.c2", 400);
    QVERIFY (dir.mkdir ("vecchi"));
    put (QDir {dir.absoluteFilePath ("vecchi")}, name (50), 400, 50000);
    Cap cap;
    cap.bytes = 7000;
    // non ancora avvisato: si misura soltanto
    auto r = Pruner {}.start (tmp.path (), 0, now, 10, cap).result ();
    QCOMPARE (r.capTotal, qint64 (10000));
    QVERIFY (r.capOver);
    QCOMPARE (r.capRemoved, 0);
    QCOMPARE (dir.entryList (QDir::Files).size (), 13);
    // il WAV in uso resta anche se e' il piu' vecchio
    cap.mayDelete = true;
    cap.inUse = name (10);
    r = Pruner {}.start (tmp.path (), 0, now, 10, cap).result ();
    QCOMPARE (r.capRemoved, 3);
    QCOMPARE (r.capFreed, qint64 (3000));
    for (int i = 1; i <= 10; ++i) QCOMPARE (dir.exists (name (i)), i <= 6 || i == 10);
    for (auto const * n : {"registrazione.wav", "241217_123000 IK0NHT.wav", "241217_1230.c2"}) QVERIFY (dir.exists (n));
    QVERIFY (QDir {dir.absoluteFilePath ("vecchi")}.exists (name (50)));
    // entro il tetto: niente; senza limite: nemmeno la misura
    r = Pruner {}.start (tmp.path (), 0, now, 10, cap).result ();
    QVERIFY (!r.capOver && !r.capRemoved);
    QCOMPARE (Pruner {}.start (tmp.path (), 0, now, 10, Cap {}).result ().capTotal, qint64 (0));
    // prima i giorni, poi lo spazio: i vecchi li toglie la pulizia dei giorni e il tetto non serve piu'
    cap.bytes = 5000;
    cap.inUse.clear ();
    r = Pruner {}.start (tmp.path (), 5, now, 10, cap).result ();
    QCOMPARE (r.removed, 3);                                         // name (6), name (10) e il .c2
    QVERIFY (!r.capOver && !r.capRemoved);
  }

  Q_SLOT void capStopsAtOnce ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    for (int i = 1; i <= 5; ++i) put (dir, name (i), i);
    Cap cap;
    cap.bytes = 1000;
    cap.mayDelete = true;
    Pruned r;
    capSaved (r, tmp.path (), cap, now, std::make_shared<std::atomic<bool>> (true));
    QVERIFY (r.stopped);
    QCOMPARE (dir.entryList (QDir::Files).size (), 5);
  }

  Q_SLOT void sameFilesAsBefore ()
  {
    QTemporaryDir tmp;
    QVERIFY (tmp.isValid ());
    QDir const dir {tmp.path ()};
    for (int i = 0; i < 60; ++i) put (dir, name (i), 10);            // vecchi del programma
    for (int i = 100; i < 110; ++i) put (dir, name (i), 1);          // nuovi
    put (dir, "241217_123000_07.5s.wav", 10);                        // spezzone di un ping
    put (dir, "241217_1230.c2", 10);
    put (dir, "241217_123015.WAV", 10);
    put (dir, "registrazione.wav", 400);                             // dell'operatore
    put (dir, "241217_123000_IK0NHT_MSK144.wav", 400);               // Display MS
    put (dir, "note.txt", 400);
    put (dir, "241217_200000.wav", 10);
    QVERIFY (QFile::setPermissions (dir.absoluteFilePath ("241217_200000.wav"), QFile::ReadOwner | QFile::ReadUser));   // sola lettura
    QVERIFY (dir.mkdir ("241210_000000.wav"));                       // cartella col nome di un WAV
    auto const expected = expectedLeft (dir, 7);
    // da root (contenitori Linux) anche un file in sola lettura risulta scrivibile, e si toglie come prima
    int const locked = QFileInfo {dir.absoluteFilePath ("241217_200000.wav")}.isWritable () ? 1 : 0;
    QVERIFY (expected.size () < 20);
    auto const r = pruneSaved (tmp.path (), 7, now, {}, 25, 1);
    QCOMPARE (dir.entryList (QDir::Files | QDir::Hidden, QDir::Name), expected);
    QCOMPARE (r.removed, 63 + locked);
    QCOMPARE (r.kept, 2);
    QCOMPARE (r.bytes, qint64 (63000 + 1000 * locked));
    QVERIFY (!r.stopped);
    QVERIFY (QFileInfo {dir.absoluteFilePath ("241210_000000.wav")}.isDir ());
    QFile::setPermissions (dir.absoluteFilePath ("241217_200000.wav"), QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser);
  }

  Q_SLOT void nothingToDo ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    put (dir, name (1), 400);
    QCOMPARE (pruneSaved (tmp.path (), 0, now).removed, 0);          // «Per sempre»
    QCOMPARE (pruneSaved (QString {}, 7, now).removed, 0);           // mai la cartella corrente
    QCOMPARE (pruneSaved (tmp.filePath ("non-esiste"), 7, now).removed, 0);
    QVERIFY (dir.exists (name (1)));
  }

  // 1.500 file vecchi e 50 nuovi: il thread della finestra continua a girare
  Q_SLOT void windowThreadKeepsRunning ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    for (int i = 0; i < 1500; ++i) put (dir, name (i), 10, 10);
    for (int i = 5000; i < 5050; ++i) put (dir, name (i), 1, 10);
    Pruner pruner;
    QFutureWatcher<Pruned> watch;
    QSignalSpy done {&watch, &QFutureWatcher<Pruned>::finished};
    qint64 worst = 0;
    QElapsedTimer beat, call;
    QTimer tick;
    connect (&tick, &QTimer::timeout, [&] {worst = qMax (worst, beat.restart ());});
    call.start ();
    watch.setFuture (pruner.start (tmp.path (), 7, now));
    auto const startMs = call.elapsed ();
    beat.start ();
    tick.start (5);
    QVERIFY (done.wait (100000));
    qInfo ("1500 file: %lld ms in sottofondo, avvio %lld ms, sosta piu' lunga del thread della finestra %lld ms",
           call.elapsed (), startMs, worst);
    QCOMPARE (watch.result ().removed, 1500);
    QCOMPARE (dir.entryList (QDir::Files).size (), 50);
    QVERIFY2 (worst < call.elapsed () / 2, "la finestra e' rimasta ferma durante la pulizia");
  }

  // chiusura del programma a meta': si aspetta al massimo il file in corso e una pausa
  Q_SLOT void stopsHalfWay ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    for (int i = 0; i < 400; ++i) put (dir, name (i), 10, 10);
    QFuture<Pruned> future;
    QElapsedTimer closing;
    {
      Pruner pruner;
      future = pruner.start (tmp.path (), 7, now, 2);   // una pausa ogni 2 file: almeno 4 s, c'e' tempo di chiudere
      QTRY_VERIFY_WITH_TIMEOUT (dir.entryList (QDir::Files).size () < 400, 60000);
      closing.start ();
    }
    qInfo ("chiusura a meta': %lld ms", closing.elapsed ());
    QVERIFY (future.isFinished ());
    auto const r = future.result ();
    QVERIFY (r.stopped);
    QVERIFY (r.removed > 0 && r.removed < 400);
    QCOMPARE (dir.entryList (QDir::Files).size (), 400 - r.removed);
    // la volta dopo finisce il lavoro
    QCOMPARE (pruneSaved (tmp.path (), 7, now, {}, 0).removed, 400 - r.removed);
  }

  // scelta nuova nel menu: la prima pulizia si ferma, la seconda no
  Q_SLOT void newChoiceStopsTheOldOne ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    for (int i = 0; i < 300; ++i) put (dir, name (i), 10, 10);
    Pruner pruner;
    auto first = pruner.start (tmp.path (), 7, now);
    auto second = pruner.start (tmp.path (), 3, now);
    second.waitForFinished ();
    QVERIFY (first.isFinished ());
    QVERIFY (first.result ().stopped);
    QVERIFY (!second.result ().stopped);
    QCOMPARE (first.result ().removed + second.result ().removed, 300);
  }

  Q_SLOT void firstDailyUpdate ()
  {
    using nbm::dailystart::due;
    constexpr qint64 minute = 60000;
    QVERIFY (!due (20000, true, true));            // com'era prima: 20 s
    QVERIFY (!due (3 * minute - 1, true, true));
    QVERIFY (due (3 * minute, true, true));
    QVERIFY (!due (5 * minute, false, true));      // log ADIF ancora in lettura
    QVERIFY (!due (5 * minute, true, false));      // LoTW ancora in lettura
    QVERIFY (!due (10 * minute - 1, false, false));
    QVERIFY (due (10 * minute, false, false));     // tetto
  }
};

QTEST_GUILESS_MAIN (TestNbmWavPrune)
#include "test_nbm_wav_prune.moc"
