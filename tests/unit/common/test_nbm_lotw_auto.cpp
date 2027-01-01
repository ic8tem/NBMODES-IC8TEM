// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 797): coda automatica di LoTW. TQSL vero non parte mai: questo stesso programma, chiamato con «-q»,
// fa da TQSL finto, esce col codice in NBM_FAKE_TQSL_CODE e tiene una copia del file ricevuto.
#include <QtTest>

#include <QTemporaryDir>

#include "widgets/NbmLotwAuto.hpp"

using namespace nbm;
using namespace nbm::lotwpolicy;

namespace
{
  QString record (QString const& call, QString const& station = "N0ME")
  {
    return QString {"<CALL:%1>%2 <STATION_CALLSIGN:%3>%4 <BAND:3>20m <MODE:3>FT8 <EOR>"}.arg (call.size ()).arg (call).arg (station.size ()).arg (station);
  }
  QByteArray slurp (QString const& path) {QFile f {path}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};}
}

class TestNbmLotwAuto : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void rules ()
  {
    QCOMPARE (outcome (0), Outcome::Done);
    QCOMPARE (outcome (8), Outcome::DoneSome);
    QCOMPARE (outcome (9), Outcome::DoneSome);
    QCOMPARE (outcome (11), Outcome::RetryLater);
    QCOMPARE (outcome (3), Outcome::RetryLater);
    for (int c : {-2, -1, 1, 2, 4, 5, 6, 7, 10}) QCOMPARE (outcome (c), Outcome::Stop);
    State s;
    QCOMPARE (waitMs (s, 0, 0), qint64 (-1));                 // coda vuota: nessun timer
    s.firstMs = 1000;
    QCOMPARE (waitMs (s, 1, 1000), kCollectMs);
    QCOMPARE (waitMs (s, 1, 1000 + kCollectMs), qint64 (0));
    apply (s, Outcome::Done, 5000);
    QCOMPARE (waitMs (s, 1, 5000), kGapMs);                   // non piu' di uno ogni 30 minuti
    apply (s, Outcome::RetryLater, 0);
    apply (s, Outcome::RetryLater, 0);
    QCOMPARE (waitMs (s, 1, 0), 2 * kGapMs);
    apply (s, Outcome::Stop, 0);
    QCOMPARE (waitMs (s, 1, 0), qint64 (-1));
  }

  void sendsTogetherAndEmptiesTheQueue ()
  {
    QTemporaryDir dir;
    auto const queue = dir.filePath ("lotw.adi"), seen = dir.filePath ("visto.adi");
    qputenv ("NBM_FAKE_TQSL_COPY", seen.toLocal8Bit ());
    qputenv ("NBM_FAKE_TQSL_CODE", "0");
    LotwAuto a {queue};
    QSignalSpy result {&a, &LotwAuto::result}, failed {&a, &LotwAuto::failed};
    a.submit (record ("N0AAA"), "N0ME");
    QCOMPARE (a.queued (), 0);                                // spento di serie
    a.setup (true, QCoreApplication::applicationFilePath (), "Casa mia", "N0ME");
    a.submit (record ("N0AAA"), "N0ME");
    a.submit (record ("N0BBB"), "N0ME");
    QCOMPARE (a.queued (), 2);
    a.submit (record ("N0CCC", "N0ME/P"), "N0ME");            // altro nominativo: non si firma con questa posizione
    QCOMPARE (a.queued (), 2);
    QCOMPARE (result.size (), 1);
    QVERIFY (!result[0][0].toBool ());
    QVERIFY (QFile::exists (queue));
    a.sendNow ();
    QTRY_COMPARE_WITH_TIMEOUT (result.size (), 2, 15000);
    QVERIFY (result[1][0].toBool ());
    QCOMPARE (failed.size (), 0);
    QCOMPARE (a.queued (), 0);
    QVERIFY (!QFile::exists (queue));
    auto const sent = slurp (seen);
    QVERIFY (sent.contains ("-l|Casa mia|-a|compliant|-u|-d|-x"));
    QVERIFY (sent.contains ("<EOH>") && sent.contains ("N0AAA") && sent.contains ("N0BBB") && !sent.contains ("N0CCC"));
  }

  void neverDuringTxOrDecoding ()
  {
    QTemporaryDir dir;
    qputenv ("NBM_FAKE_TQSL_CODE", "0");
    LotwAuto a {dir.filePath ("lotw.adi")};
    bool busy = true;
    int asked = 0;
    a.setBusyCheck ([&] {++asked; return busy;});
    a.setup (true, QCoreApplication::applicationFilePath (), "Casa", "N0ME");
    a.submit (record ("N0AAA"), "N0ME");
    a.sendNow ();
    QTRY_VERIFY_WITH_TIMEOUT (asked >= 2, 5000);
    QCOMPARE (a.queued (), 1);
    busy = false;
    QTRY_COMPARE_WITH_TIMEOUT (a.queued (), 0, 15000);
  }

  void failuresKeepTheQueue ()
  {
    QTemporaryDir dir;
    auto const queue = dir.filePath ("lotw.adi");
    {
      LotwAuto a {queue};
      QSignalSpy failed {&a, &LotwAuto::failed};
      qputenv ("NBM_FAKE_TQSL_CODE", "11");
      a.setup (true, QCoreApplication::applicationFilePath (), "Casa", "N0ME");
      a.submit (record ("N0AAA"), "N0ME");
      a.sendNow ();
      QTRY_COMPARE_WITH_TIMEOUT (failed.size (), 1, 15000);
      QVERIFY (!a.stopped ());                                // rete assente: riprova da solo
      QCOMPARE (a.queued (), 1);
      qputenv ("NBM_FAKE_TQSL_CODE", "2");
      a.sendNow ();
      QTRY_COMPARE_WITH_TIMEOUT (failed.size (), 2, 15000);
      QVERIFY (a.stopped ());
      QCOMPARE (a.queued (), 1);
    }
    LotwAuto b {queue};                                       // al riavvio il QSO c'e' ancora
    QCOMPARE (b.queued (), 1);
    QSignalSpy failed {&b, &LotwAuto::failed};
    b.setup (true, dir.filePath ("non-esiste.exe"), "Casa", "N0ME");
    b.sendNow ();
    QTRY_COMPARE_WITH_TIMEOUT (failed.size (), 1, 5000);
    QCOMPARE (b.queued (), 1);
  }

  // stesso codice di TQSL per «gia' mandati» e «fuori dalle date»: i QSO restano in lotw-saltati.adi
  void skippedAreKept ()
  {
    QVERIFY (outsideDates ("QSO outside the date range of your certificate"));
    QVERIFY (!outsideDates ("All QSOs are already uploaded"));
    QTemporaryDir dir;
    qputenv ("NBM_FAKE_TQSL_CODE", "8");
    LotwAuto a {dir.filePath ("lotw.adi")};
    a.setup (true, QCoreApplication::applicationFilePath (), "Casa", "N0ME");
    a.submit (record ("N0AAA"), "N0ME");
    a.sendNow ();
    QTRY_COMPARE_WITH_TIMEOUT (a.queued (), 0, 15000);
    QVERIFY (slurp (dir.filePath ("lotw-saltati.adi")).contains ("N0AAA"));
    // voce 941: rimandato e accettato, esce dall'elenco
    qputenv ("NBM_FAKE_TQSL_CODE", "0");
    a.submit (record ("N0AAA"), "N0ME");
    QVERIFY (a.held ().contains (qsofix::key (record ("N0AAA"))));
    a.sendNow ();
    QTRY_COMPARE_WITH_TIMEOUT (a.queued (), 0, 15000);
    QVERIFY (!QFile::exists (dir.filePath ("lotw-saltati.adi")));
  }

  // posizione svuotata nelle Impostazioni: si avvisa, e al riavvio il QSO c'e' ancora
  void withoutLocation ()
  {
    QTemporaryDir dir;
    auto const queue = dir.filePath ("lotw.adi");
    qputenv ("NBM_FAKE_TQSL_CODE", "0");
    {
      LotwAuto a {queue};
      QSignalSpy failed {&a, &LotwAuto::failed};
      a.setup (true, QCoreApplication::applicationFilePath (), "", "N0ME");
      a.submit (record ("N0AAA"), "N0ME");
      a.sendNow ();
      QTRY_COMPARE_WITH_TIMEOUT (failed.size (), 1, 5000);
    }
    LotwAuto b {queue};
    QCOMPARE (b.queued (), 1);
    b.setup (true, QCoreApplication::applicationFilePath (), "Casa", "N0ME");
    b.sendNow ();
    QTRY_COMPARE_WITH_TIMEOUT (b.queued (), 0, 15000);
  }
};

int main (int argc, char * argv[])
{
  if (argc > 1 && QByteArray {argv[1]} == "-q")
    {
      QFile out {QString::fromLocal8Bit (qgetenv ("NBM_FAKE_TQSL_COPY"))};
      if (!out.fileName ().isEmpty () && out.open (QIODevice::WriteOnly))
        {
          for (int i = 1; i < argc - 1; ++i) out.write (QByteArray {argv[i]} + '|');
          out.write ("\n" + slurp (QString::fromLocal8Bit (argv[argc - 1])));
        }
      return qgetenv ("NBM_FAKE_TQSL_CODE").toInt ();
    }
  QCoreApplication app {argc, argv};
  TestNbmLotwAuto t;
  return QTest::qExec (&t, argc, argv);
}
#include "test_nbm_lotw_auto.moc"
