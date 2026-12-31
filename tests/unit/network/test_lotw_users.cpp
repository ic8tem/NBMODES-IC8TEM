#include <QtTest>

#include <atomic>
#include <QDate>
#include <QDateTime>
#include <QElapsedTimer>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRunnable>
#include <QSemaphore>
#include <QTemporaryDir>
#include <QThread>
#include <QThreadPool>
#include <QTimer>

#ifdef Q_OS_UNIX
#include <ctime>
#endif

#include "Network/LotWUsers.hpp"
#include "Network/NbmLotwCsv.hpp"

namespace
{
  bool write_csv (QString const& path, QByteArray const& data)
  {
    QFile file {path};
    return file.open (QIODevice::WriteOnly) && file.write (data) == data.size ();
  }

  QByteArray record (char const * call, QDate const& date)
  {
    return QByteArray {call} + ',' + date.toString (Qt::ISODate).toLatin1 () + ",12:00:00\n";
  }

  QDate utc_today ()
  {
    return QDateTime::currentDateTimeUtc ().date ();
  }

  class FailingReply final : public QNetworkReply
  {
  public:
    FailingReply (QNetworkAccessManager::Operation operation, QNetworkRequest const& request,
                  QObject * parent, bool automatic_failure)
      : QNetworkReply {parent}
    {
      setOperation (operation);
      setRequest (request);
      setUrl (request.url ());
      open (QIODevice::ReadOnly | QIODevice::Unbuffered);
      if (automatic_failure) QTimer::singleShot (0, this, &FailingReply::fail);
    }

    void fail ()
    {
      if (isFinished ()) return;
      setError (QNetworkReply::HostNotFoundError, "Simulated download failure");
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
      Q_EMIT errorOccurred (QNetworkReply::HostNotFoundError);
#else
      Q_EMIT error (QNetworkReply::HostNotFoundError);
#endif
      setFinished (true);
      Q_EMIT finished ();
    }

    void abort () override
    {
      if (isFinished ()) return;
      setError (QNetworkReply::OperationCanceledError, "Request aborted");
      setFinished (true);
      Q_EMIT finished ();
    }

  private:
    qint64 readData (char *, qint64) override { return -1; }
  };

  class FailingNetworkAccessManager final : public QNetworkAccessManager
  {
  public:
    bool automatic_failure {true};
    QPointer<FailingReply> reply;

  protected:
    QNetworkReply * createRequest (Operation operation, QNetworkRequest const& request,
                                   QIODevice * outgoing_data) override
    {
      Q_UNUSED (outgoing_data);
      reply = new FailingReply {operation, request, this, automatic_failure};
      return reply;
    }
  };

  class BlockedThreadPool final
  {
    class Blocker final : public QRunnable
    {
    public:
      Blocker (QSemaphore& entered, QSemaphore& released) : entered_ {entered}, released_ {released} {}
      void run () override
      {
        entered_.release ();
        released_.acquire ();
      }
    private:
      QSemaphore& entered_;
      QSemaphore& released_;
    };

  public:
    BlockedThreadPool () : previous_max_ {QThreadPool::globalInstance ()->maxThreadCount ()}
    {
      auto pool = QThreadPool::globalInstance ();
      pool->setMaxThreadCount (1);
      pool->start (new Blocker {entered_, released_});
    }

    ~BlockedThreadPool ()
    {
      released_.release ();
      QThreadPool::globalInstance ()->waitForDone ();
      QThreadPool::globalInstance ()->setMaxThreadCount (previous_max_);
    }

    bool wait_until_blocked () { return entered_.tryAcquire (1, 5000); }

  private:
    int previous_max_;
    QSemaphore entered_;
    QSemaphore released_;
  };

#ifdef Q_OS_UNIX
  class ScopedTimeZone final
  {
  public:
    explicit ScopedTimeZone (QByteArray const& value)
      : previous_ {qgetenv ("TZ")}
      , was_set_ {qEnvironmentVariableIsSet ("TZ")}
    {
      qputenv ("TZ", value);
      tzset ();
    }

    ~ScopedTimeZone ()
    {
      if (was_set_) qputenv ("TZ", previous_);
      else qunsetenv ("TZ");
      tzset ();
    }

  private:
    QByteArray previous_;
    bool was_set_;
  };
#endif
}

class TestLotWUsers final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // IC8TEM-Claude (22/12, voce 550): la lettura veloce accetta solo righe che la strada di prima leggeva allo stesso modo
  void fast_line_agrees_with_reference ()
  {
    auto const reference = [] (QString const& l, QString& call, QDate& date) {
      auto const pos = l.indexOf (',');
      if (pos <= 0) return false;
      auto const date_end = l.indexOf (',', pos + 1);
      auto const field = date_end < 0 ? l.mid (pos + 1) : l.mid (pos + 1, date_end - pos - 1);
      call = l.left (pos).trimmed ();
      date = QDate::fromString (field.trimmed (), "yyyy-MM-dd");
      return !call.isEmpty () && date.isValid ();
    };
    // righe normali: le deve prendere la strada veloce
    for (QByteArray const& l : {QByteArray {"IC8TEM,2026-12-20,18:03:11"}, QByteArray {"IA5/IC8TEM/P,2024-02-29"}, QByteArray {"9A1A,1999-01-01,"}})
      {
        int n {0};
        QDate d;
        QVERIFY2 (nbm::lotwFastLine (l.constData (), l.size (), n, d), l.constData ());
      }
    // righe qualunque: se la strada veloce accetta, nominativo e data sono quelli di prima
    QList<QByteArray> lines {"", ",", "A,", ",2026-12-20", "A,2026-12-2", "A,2026-12-200", "A,2026-13-01", "A,2023-02-29", "A,0000-01-01",
        "ic8tem,2026-12-20", " IC8TEM,2026-12-20", "IC8TEM ,2026-12-20", "IC8TEM, 2026-12-20", "IC8TEM,2026-12-20 ,x", "IC8TEM,2026/12/20",
        "IC8TEM,20 6-12-20", "IC8TEM,+026-12-20", "IC8TEM;2026-12-20", "IC\xc8TEM,2026-12-20", "IC8TEM,2026-12-20,18:03:11,X,Y"};
    quint32 seed {550};
    auto const rnd = [&seed] (int n) {seed = seed * 1664525u + 1013904223u; return int ((seed >> 8) % quint32 (n));};
    static char const alphabet[] = "ABCZ0129/,,-- a+";
    for (int i = 0; i < 200000; ++i)
      {
        QByteArray l {"K1ABC,2026-12-20,00:00:00"};
        for (int j = rnd (3); j >= 0; --j) l[rnd (l.size ())] = alphabet[rnd (int (sizeof alphabet) - 1)];
        lines << l.left (6 + rnd (20));
      }
    int accepted {0};
    for (auto const& l : lines)
      {
        int n {0};
        QDate d, dr;
        QString cr;
        if (!nbm::lotwFastLine (l.constData (), l.size (), n, d)) continue;
        ++accepted;
        QVERIFY2 (reference (QString::fromLocal8Bit (l), cr, dr), l.constData ());
        QCOMPARE (QString::fromLatin1 (l.constData (), n), cr);
        QCOMPARE (d, dr);
      }
    QVERIFY (accepted > 5000);
    // tempo su 50.000 righe normali (l'elenco vero ne ha circa 239.000)
    QByteArray const l {"IC8TEM,2026-12-20,18:03:11"};
    QElapsedTimer t;
    QDate d;
    QString c;
    int n {0}, ok {0};
    t.start ();
    for (int i = 0; i < 50000; ++i) ok += nbm::lotwFastLine (l.constData (), l.size (), n, d);
    double const fast = t.nsecsElapsed () / 1e6;
    t.restart ();
    for (int i = 0; i < 50000; ++i) ok += reference (QString::fromLocal8Bit (l), c, d);
    double const slow = t.nsecsElapsed () / 1e6;
    QCOMPARE (ok, 100000);
    qInfo ("MISURA voce 550, elenco LoTW, 50000 righe: prima %.1f ms, ora %.1f ms", slow, fast);
  }

  // un file misto (righe normali, minuscole, con spazi, CRLF, doppie) da' le stesse date di prima
  void mixed_file_loads_every_line ()
  {
    QTemporaryDir dir;
    auto const path = dir.filePath ("lotw.csv");
    auto const day = [] (int ago) {return QDateTime::currentDateTimeUtc ().date ().addDays (-ago).toString ("yyyy-MM-dd").toLatin1 ();};
    {
      QFile f {path};
      QVERIFY (f.open (QFile::WriteOnly));
      f.write ("K1ABC," + day (400) + ",00:00:00\r\n");
      f.write ("k2abc," + day (2) + ",00:00:00\n");
      f.write ("\n");
      f.write (" K3ABC , " + day (2) + " ,00:00:00\n");
      f.write ("K1ABC," + day (2) + ",00:00:00\n");   // doppia: vale l'ultima
      f.write ("K4ABC," + day (400) + "\n");
      f.write ("K5ABC," + day (2));                     // senza a capo finale
    }
    QNetworkAccessManager network;
    LotWUsers users {&network};
    users.set_age_constraint (30);
    QSignalSpy finished {&users, &LotWUsers::load_finished};
    users.set_local_file_path (path);
    users.load (QString {}, false);
    QTRY_VERIFY (finished.count () > 0);
    for (auto const * call : {"K1ABC", "K2ABC", "K3ABC", "K5ABC"}) QVERIFY2 (users.user (call), call);
    QVERIFY (!users.user ("K4ABC"));
    QVERIFY (!users.user ("K9ZZZ"));
  }

  // IC8TEM-Claude (29/12, voce 827, DD0VF): giorni, «oppure dal» e la data limite «fino al»
  void date_window_data ()
  {
    QTest::addColumn<bool> ("sinceOn");
    QTest::addColumn<QDate> ("since");
    QTest::addColumn<bool> ("untilOn");
    QTest::addColumn<QDate> ("until");
    QTest::addColumn<QString> ("counted");   // giorni fa dei caricamenti che contano, fra 0, 10, 100, 365, 366, 4000
    QDate const today {2026, 12, 29};
    QDate const none;
    QTest::newRow ("solo giorni") << false << none << false << none << "0 10 100 365";
    QTest::newRow ("dal, passata") << true << today.addDays (-100) << false << none << "0 10 100";
    QTest::newRow ("dal, oggi") << true << today << false << none << "0";
    QTest::newRow ("dal, futura: solo chi carica oggi, come prima") << true << QDate {2030, 1, 1} << false << none << "0";
    QTest::newRow ("dal, non valida: i giorni") << true << none << false << none << "0 10 100 365";
    QTest::newRow ("fino al spenta: i giorni") << false << none << false << QDate {2030, 1, 1} << "0 10 100 365";
    QTest::newRow ("fino al, futura: tutto l'elenco") << false << none << true << QDate {2030, 1, 1} << "0 10 100 365 366 4000";
    QTest::newRow ("fino al, oggi") << false << none << true << today << "0 10 100 365 366 4000";
    QTest::newRow ("fino al, passata") << false << none << true << today.addDays (-100) << "100 365 366 4000";
    QTest::newRow ("fino al, non valida: i giorni") << false << none << true << none << "0 10 100 365";
    QTest::newRow ("fino al, non valida: resta dal") << true << today.addDays (-10) << true << none << "0 10";
    QTest::newRow ("dal e fino al futura") << true << QDate {2025, 12, 1} << true << QDate {2030, 1, 1} << "0 10 100 365 366";
    QTest::newRow ("dal e fino al, estremi compresi") << true << today.addDays (-366) << true << today.addDays (-10) << "10 100 365 366";
    QTest::newRow ("dal e fino al scambiate") << true << today.addDays (-10) << true << today.addDays (-366) << "10 100 365 366";
    QTest::newRow ("dal futura e fino al futura: conta solo la fine") << true << QDate {2028, 1, 1} << true << QDate {2030, 1, 1} << "0 10 100 365 366 4000";
    QTest::newRow ("dal futura e fino al passata, scambiate") << true << QDate {2030, 1, 1} << true << today.addDays (-100) << "0 10 100";
    QTest::newRow ("dal spenta non conta") << false << today.addDays (-10) << true << today << "0 10 100 365 366 4000";
    QTest::newRow ("dal non valida con fino al") << true << none << true << today << "0 10 100 365 366 4000";
  }

  void date_window ()
  {
    QFETCH (bool, sinceOn);
    QFETCH (QDate, since);
    QFETCH (bool, untilOn);
    QFETCH (QDate, until);
    QFETCH (QString, counted);
    QDate const today {2026, 12, 29};
    auto const w = nbm::lotwWindow (365, sinceOn, since, untilOn, until, today);
    QStringList got;
    for (int ago : {0, 10, 100, 365, 366, 4000}) if (nbm::lotwCounts (today.addDays (-ago), today, w)) got << QString::number (ago);
    QCOMPARE (got.join (' '), counted);
    QVERIFY (!nbm::lotwCounts (today.addDays (1), today, w));   // un caricamento nel futuro non conta mai
    QVERIFY (!nbm::lotwCounts (QDate {}, today, w));
  }

  // la stessa regola nell'elenco vero, e il ritorno ai giorni
  void date_window_in_the_list ()
  {
    QTemporaryDir directory;
    QVERIFY (directory.isValid ());
    auto const path = directory.filePath ("users.csv");
    auto const day = utc_today ();
    QVERIFY (write_csv (path, record ("RECENT", day.addDays (-2)) + record ("OLD", day.addDays (-3000))));
    QNetworkAccessManager network;
    LotWUsers users {&network};
    QSignalSpy finished {&users, &LotWUsers::load_finished};
    users.set_local_file_path (path);
    users.load ({}, false);
    QTRY_COMPARE (finished.size (), 1);
    QVERIFY (users.user ("RECENT") && !users.user ("OLD"));   // di serie 365 giorni
    users.set_window (nbm::lotwWindow (365, false, {}, true, day.addYears (3), day));
    QVERIFY (users.user ("RECENT") && users.user ("OLD") && !users.user ("ABSENT"));
    users.set_window (nbm::lotwWindow (365, false, {}, true, day.addDays (-1000), day));
    QVERIFY (!users.user ("RECENT") && users.user ("OLD"));
    users.set_age_constraint (30);
    QVERIFY (users.user ("RECENT") && !users.user ("OLD"));
  }

  void upload_age_requires_valid_past_activity ()
  {
    for (int attempt = 0; attempt < 3; ++attempt)
      {
        QTemporaryDir directory;
        QVERIFY (directory.isValid ());
        auto const path = directory.filePath ("users.csv");
        auto const today = utc_today ();
        auto const date = today.toString (Qt::ISODate).toLatin1 ();
        QVERIFY (write_csv (path, record ("RECENT", today) + record ("BOUNDARY", today.addDays (-30))
                           + record ("STALE", today.addDays (-31)) + record ("FUTURE", today.addDays (1))
                           + record ("DUPLICATE", today.addDays (-60)) + record ("DUPLICATE", today)
                           + "TWO_FIELD," + date + '\n' + "PADDED, " + date + " ,12:00:00\n"
                           + "DUPLICATE,not-a-date,12:00:00\nINVALID,2025-02-30,12:00:00\nMALFORMED\n"
                           + record ("", today)));
        QNetworkAccessManager network;
        LotWUsers users {&network};
        QSignalSpy finished {&users, &LotWUsers::load_finished};
        users.set_age_constraint (30);
        users.set_local_file_path (path);
        users.load ({}, false);
        QTRY_COMPARE (finished.size (), 1);
        auto const recent = users.user ("RECENT");
        auto const boundary = users.user ("BOUNDARY");
        auto const stale = users.user ("STALE");
        auto const future = users.user ("FUTURE");
        auto const duplicate = users.user ("DUPLICATE");
        auto const two_field = users.user ("TWO_FIELD");
        auto const padded = users.user ("PADDED");
        auto const invalid = users.user ("INVALID");
        auto const malformed = users.user ("MALFORMED");
        auto const empty = users.user ("");
        auto const absent = users.user ("ABSENT");
        users.set_age_constraint (31);
        auto const stale_at_31 = users.user ("STALE");
        users.set_age_constraint (0);
        auto const recent_at_0 = users.user ("RECENT");
        auto const boundary_at_0 = users.user ("BOUNDARY");
        if (utc_today () != today) continue;
        QVERIFY (recent);
        QVERIFY (boundary);
        QVERIFY (!stale);
        QVERIFY (!future);
        QVERIFY (duplicate);
        QVERIFY (two_field);
        QVERIFY (padded);
        QVERIFY (!invalid);
        QVERIFY (!malformed);
        QVERIFY (!empty);
        QVERIFY (!absent);
        QVERIFY (stale_at_31);
        QVERIFY (recent_at_0);
        QVERIFY (!boundary_at_0);
        return;
      }
    QFAIL ("UTC date changed during each attempt");
  }

  void utc_upload_dates_do_not_use_local_day ()
  {
#ifdef Q_OS_UNIX
    ScopedTimeZone time_zone {"UTC+24"};
    auto const today = utc_today ();
    if (QDate::currentDate () != today.addDays (-1)) QSKIP ("Local time zone override is unavailable");
    QTemporaryDir directory;
    QVERIFY (directory.isValid ());
    auto const path = directory.filePath ("users.csv");
    QVERIFY (write_csv (path, record ("TODAY_UTC", today)));
    QNetworkAccessManager network;
    LotWUsers users {&network};
    QSignalSpy finished {&users, &LotWUsers::load_finished};
    users.set_age_constraint (0);
    users.set_local_file_path (path);
    users.load ({}, false);
    QTRY_COMPARE (finished.size (), 1);
    auto const uploaded_today = users.user ("TODAY_UTC");
    if (utc_today () != today) QSKIP ("UTC date changed during the test");
    QVERIFY (uploaded_today);
#else
    QSKIP ("Local time zone override requires a Unix platform");
#endif
  }

  void failed_fetch_preserves_in_flight_cache_load ()
  {
    QTemporaryDir directory;
    QVERIFY (directory.isValid ());
    auto const path = directory.filePath ("users.csv");
    QVERIFY (write_csv (path, record ("CACHED", utc_today ())));
    FailingNetworkAccessManager network;
    LotWUsers users {&network};
    QSignalSpy errors {&users, &LotWUsers::LotW_users_error};
    QSignalSpy finished {&users, &LotWUsers::load_finished};
    users.set_local_file_path (path);
    {
      BlockedThreadPool blocked;
      QVERIFY (blocked.wait_until_blocked ());
      users.load ({}, false);
      users.load ("https://example.invalid/lotw-user-activity.csv", true, true);
      QTRY_COMPARE (errors.size (), 1);
      QCOMPARE (finished.size (), 0);
    }
    QTRY_COMPARE (finished.size (), 1);
    QVERIFY (users.user ("CACHED"));
  }

  void failed_fetch_finishes_after_missing_cache_data ()
  {
    QTest::addColumn<bool> ("downloadFirst");
    QTest::newRow ("download finishes first") << true;
    QTest::newRow ("cache finishes first") << false;
  }

  void failed_fetch_finishes_after_missing_cache ()
  {
    QFETCH (bool, downloadFirst);
    QTemporaryDir directory;
    QVERIFY (directory.isValid ());
    auto const path = directory.filePath ("users.csv");
    QVERIFY (write_csv (path, record ("PUBLISHED", utc_today ())));
    FailingNetworkAccessManager network;
    network.automatic_failure = false;
    LotWUsers users {&network};
    QSignalSpy errors {&users, &LotWUsers::LotW_users_error};
    QSignalSpy finished {&users, &LotWUsers::load_finished};
    users.set_local_file_path (path);
    users.load ({}, false);
    QTRY_COMPARE (finished.size (), 1);
    QVERIFY (users.user ("PUBLISHED"));
    finished.clear ();
    {
      BlockedThreadPool blocked;
      QVERIFY (blocked.wait_until_blocked ());
      users.load ({}, false);
      QVERIFY (QFile::remove (path));
      users.load ("https://example.invalid/lotw-user-activity.csv", true, true);
      QVERIFY (network.reply);
      if (downloadFirst)
        {
          network.reply->fail ();
          QTRY_COMPARE (errors.size (), 1);
          QCOMPARE (finished.size (), 0);
        }
    }
    if (!downloadFirst)
      {
        QCoreApplication::processEvents ();
        QCOMPARE (finished.size (), 0);
        network.reply->fail ();
      }
    QTRY_COMPARE (errors.size (), 1);
    QTRY_COMPARE (finished.size (), 1);
    QCoreApplication::processEvents ();
    QCOMPARE (finished.size (), 1);
    QVERIFY (users.user ("PUBLISHED"));
  }

  void completion_publishes_once_on_owner_thread ()
  {
    QTemporaryDir directory;
    QVERIFY (directory.isValid ());
    auto const path = directory.filePath ("users.csv");
    QVERIFY (write_csv (path, record ("FIRST", utc_today ())
                       + record ("LAST", utc_today ())));
    QNetworkAccessManager network;
    LotWUsers users {&network};
    std::atomic<bool> wrong_thread {false};
    bool complete_snapshot {false};
    auto * owner_thread = users.thread ();
    connect (&users, &LotWUsers::load_finished, &users, [&] {
      if (QThread::currentThread () != owner_thread) wrong_thread.store (true);
      else complete_snapshot = users.user ("FIRST") && users.user ("LAST");
    }, Qt::DirectConnection);
    int completion_count {0};
    connect (&users, &LotWUsers::load_finished, &users, [&] {
      ++completion_count;
    }, Qt::QueuedConnection);
    users.set_local_file_path (path);
    users.load ({}, false);
    QTRY_VERIFY (completion_count > 0);
    QVERIFY (!wrong_thread.load ());
    QVERIFY (complete_snapshot);
    QCOMPARE (completion_count, 1);
    QVERIFY (users.user ("FIRST"));
    QVERIFY (!users.user ("ABSENT"));
    QCoreApplication::processEvents ();
    QCOMPARE (completion_count, 1);
  }

  void reload_replaces_snapshot_and_coalesces_pending_requests ()
  {
    QTemporaryDir directory;
    QVERIFY (directory.isValid ());
    auto const initial = directory.filePath ("initial.csv");
    auto const obsolete = directory.filePath ("obsolete.csv");
    auto const latest = directory.filePath ("latest.csv");
    QVERIFY (write_csv (initial, record ("INITIAL", utc_today ())));
    QVERIFY (write_csv (obsolete, record ("OBSOLETE", utc_today ())));
    QVERIFY (write_csv (latest, record ("LATEST", utc_today ())));
    QNetworkAccessManager network;
    LotWUsers users {&network};
    users.set_local_file_path (initial);
    users.load ({}, false);
    QTRY_VERIFY (users.user ("INITIAL"));
    QCoreApplication::processEvents ();
    int completion_count {0};
    connect (&users, &LotWUsers::load_finished, &users, [&] {
      ++completion_count;
    }, Qt::QueuedConnection);

    users.set_local_file_path (obsolete);
    users.load ({}, false);
    users.set_local_file_path (latest);
    users.load ({}, false);
    QVERIFY (users.user ("INITIAL"));
    QTRY_VERIFY (completion_count > 0);
    QVERIFY (users.user ("LATEST"));
    QVERIFY (!users.user ("INITIAL"));
    QVERIFY (!users.user ("OBSOLETE"));
    QCoreApplication::processEvents ();
    QCOMPARE (completion_count, 1);
  }

  void failed_reload_retains_previous_snapshot ()
  {
    QTemporaryDir directory;
    QVERIFY (directory.isValid ());
    auto const path = directory.filePath ("users.csv");
    QVERIFY (write_csv (path, record ("RETAINED", utc_today ())));
    QNetworkAccessManager network;
    LotWUsers users {&network};
    users.set_local_file_path (path);
    users.load ({}, false);
    QTRY_VERIFY (users.user ("RETAINED"));
    QCoreApplication::processEvents ();
    int error_count {0};
    connect (&users, &LotWUsers::LotW_users_error, &users, [&] {
      ++error_count;
    }, Qt::QueuedConnection);
    int completion_count {0};
    connect (&users, &LotWUsers::load_finished, &users, [&] {
      ++completion_count;
    }, Qt::QueuedConnection);
    users.set_local_file_path (directory.path ());
    users.load ({}, false);
    QTRY_COMPARE (error_count, 1);
    QTRY_COMPARE (completion_count, 1);
    QVERIFY (users.user ("RETAINED"));
  }
};

QTEST_GUILESS_MAIN (TestLotWUsers)

#include "test_lotw_users.moc"
