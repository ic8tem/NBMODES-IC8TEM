// IC8TEM-Claude (28/12, voce 805, IZ8ESX: «Lo legge solamente o ci scrive? Quando apro jtdx trovo i qso di nbmodes?»): QSO nuovi
// in fondo all'ADIF di un altro programma (logbook/NbmOtherAdifAppend.hpp). Solo file inventati in una cartella temporanea.
// In ogni prova i byte che c'erano gia' devono restare identici.
#include <QtTest>
#include <QTemporaryDir>
#include <QtConcurrent/QtConcurrentRun>

#include "logbook/NbmOtherAdifAppend.hpp"

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <unistd.h>
#endif

using namespace nbm::otheradif;

namespace
{
  QByteArray const kHead {"JTDX ADIF Export<eoh>\r\n"};

  QByteArray qso (QByteArray const& call, QByteArray const& time = "101500", QByteArray const& more = {})
  {
    return "<call:" + QByteArray::number (call.size ()) + '>' + call + " <gridsquare:4>JN70 <mode:3>FT8 <rst_sent:3>-10 <rst_rcvd:3>-12"
      " <qso_date:8>20261228 <time_on:6>" + time + " <band:3>20m <freq:9>14.075500" + more;
  }

  QByteArray const kOld {kHead + qso ("K1ABC") + " <eor>\r\n" + qso ("W1XYZ", "101600") + " <eor>\r\n"};
}

class TestNbmOtherAdifAppend final : public QObject
{
  Q_OBJECT

  QScopedPointer<QTemporaryDir> dir_;
  Job job_;

  static bool put (QString const& path, QByteArray const& bytes)
  {
    QFile f {path};
    return f.open (QIODevice::ReadWrite | QIODevice::Truncate) && f.write (bytes) == bytes.size ();
  }
  static QByteArray get (QString const& path)
  {
    QFile f {path};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {"<non si legge>"};
  }
  bool add (QByteArray const& record) {return enqueue (job_.queue, {job_.target, record});}
  QStringList copies () const {return QDir {job_.copies}.entryList (QDir::Files, QDir::Name);}

private slots:
  void init ()
  {
    dir_.reset (new QTemporaryDir);
    QVERIFY (dir_->isValid ());
    job_ = {dir_->filePath ("coda"), dir_->filePath ("wsjtx_log.adi"), dir_->filePath ("nbmodes_log.adi"), dir_->filePath ("copie"),
            QDate {2026, 12, 28}};
    QVERIFY (put (job_.target, kOld));
    QVERIFY (put (job_.ownLog, "NBMODES<eoh>\r\n"));
  }

  void consentIsForOneCallAndOneFile ()
  {
    State s;
    s.on = true;
    s.path = job_.target;
    QVERIFY (appendTarget (s, {}, "IZ8ESX").isEmpty ());                     // di serie: spento
    auto c = setAppend ({}, "iz8esx", job_.target, true);
    QCOMPARE (appendTarget (s, c, "IZ8ESX"), job_.target);
    QVERIFY (appendTarget (s, c, "II8ABC").isEmpty ());                      // altro nominativo
    QVERIFY (appendTarget (s, c, "").isEmpty ());
    s.path = dir_->filePath ("altro.adi");
    QVERIFY (appendTarget (s, c, "IZ8ESX").isEmpty ());                      // altro file
    s.path = job_.target;
    s.on = false;
    QVERIFY (appendTarget (s, c, "IZ8ESX").isEmpty ());                      // file non piu' usato
    s.on = true;
    c = setAppend (c, "II8ABC", dir_->filePath ("altro.adi"), true);
    QCOMPARE (c.size (), 2);                                                // ogni nominativo ha il suo
    QCOMPARE (appendTarget (s, c, "IZ8ESX"), job_.target);
    c = setAppend (c, "IZ8ESX", job_.target, false);
    QVERIFY (appendTarget (s, c, "IZ8ESX").isEmpty ());
    QCOMPARE (c.size (), 1);
  }

  void normalAppend ()
  {
    QVERIFY (add (qso ("IK0AAA")));
    auto const r = flush (job_);
    QCOMPARE (int (r.outcome), int (Outcome::Written));
    QCOMPARE (r.written, 1);
    QCOMPARE (get (job_.target), kOld + qso ("IK0AAA") + " <eor>\r\n");
    QVERIFY (pending (job_.queue).isEmpty ());
    QVERIFY (!QFile::exists (job_.queue));
    QCOMPARE (copies ().size (), 1);
    QCOMPARE (get (r.copy), kOld);                                          // la copia e' il file di prima
    QCOMPARE (get (job_.ownLog), QByteArray {"NBMODES<eoh>\r\n"});
    QVERIFY (!QFile::exists (job_.target + ".lock"));                       // niente file nostri accanto al suo log
    QCOMPARE (int (flush (job_).outcome), int (Outcome::Nothing));
  }

  void onlyWhatIsInTheQueue ()                                              // mai i QSO vecchi, e mai quelli di un altro file
  {
    QVERIFY (put (job_.ownLog, "NBMODES<eoh>\r\n" + qso ("N1OLD") + " <eor>\r\n"));
    QVERIFY (enqueue (job_.queue, {dir_->filePath ("altro.adi"), qso ("N2ALT")}));
    QCOMPARE (int (flush (job_).outcome), int (Outcome::Nothing));
    QCOMPARE (get (job_.target), kOld);
    QVERIFY (add (qso ("IK0AAA")));
    QCOMPARE (flush (job_).written, 1);
    auto const text = get (job_.target);
    QVERIFY (text.startsWith (kOld) && !text.contains ("N1OLD") && !text.contains ("N2ALT"));
    QCOMPARE (pending (job_.queue).size (), 1);                             // quello dell'altro file aspetta ancora
  }

  void sameStyleOfTheFile_data ()
  {
    QTest::addColumn<QByteArray> ("before");
    QTest::addColumn<QByteArray> ("added");
    auto const r = qso ("IK0AAA");
#ifdef Q_OS_WIN
    QByteArray const nl {"\r\n"};
#else
    QByteArray const nl {"\n"};
#endif
    QTest::newRow ("senza a capo in fondo") << kOld.left (kOld.size () - 2) << "\r\n" + r + " <eor>\r\n";
    QTest::newRow ("a capo Unix") << QByteArray {"x<eoh>\n" + qso ("K1ABC") + " <eor>\n"} << r + " <eor>\n";
    QTest::newRow ("EOR maiuscolo") << QByteArray {"x<EOH>\r\n" + qso ("K1ABC") + "<EOR>\r\n"} << r + " <EOR>\r\n";
    QTest::newRow ("righe vuote in fondo") << kOld + "\r\n\r\n" << r + " <eor>\r\n";
    QTest::newRow ("solo intestazione") << kHead << r + " <eor>\r\n";
    QTest::newRow ("una riga sola") << QByteArray {"x<eoh>" + qso ("K1ABC") + "<eor>"} << nl + r + " <eor>" + nl;
    QTest::newRow ("senza intestazione") << QByteArray {qso ("K1ABC") + " <eor>\r\n"} << r + " <eor>\r\n";
  }

  void sameStyleOfTheFile ()
  {
    QFETCH (QByteArray, before);
    QFETCH (QByteArray, added);
    QVERIFY (put (job_.target, before));
    QVERIFY (add (qso ("IK0AAA")));
    QCOMPARE (int (flush (job_).outcome), int (Outcome::Written));
    QCOMPARE (get (job_.target), before + added);
  }

  void damagedIsNotTouched_data ()
  {
    QTest::addColumn<QByteArray> ("before");
    QTest::newRow ("record tronco") << kOld + "<call:5>W2HAL <mode:3>FT";
    QTest::newRow ("record senza eor") << kOld + qso ("W2HAL");
    QTest::newRow ("vuoto") << QByteArray {};
    QTest::newRow ("testo qualsiasi") << QByteArray {"ciao\r\n"};
    QTest::newRow ("eor senza QSO") << QByteArray {"non e' un log <eor>\r\n"};
    QTest::newRow ("zeri in fondo") << kOld + QByteArray (64, '\0');
    QTest::newRow ("database") << QByteArray {"SQLite format 3\0", 16} + QByteArray (4096, 'x');
  }

  void damagedIsNotTouched ()
  {
    QFETCH (QByteArray, before);
    QVERIFY (put (job_.target, before));
    QVERIFY (add (qso ("IK0AAA")));
    auto const r = flush (job_);
    QCOMPARE (int (r.outcome), int (Outcome::Damaged));
    QCOMPARE (get (job_.target), before);
    QCOMPARE (r.left, 1);
    QCOMPARE (pending (job_.queue).size (), 1);
    // l'altro programma finisce il suo QSO: il nostro va dopo
    QVERIFY (put (job_.target, kOld));
    QCOMPARE (flush (job_).written, 1);
    QCOMPARE (get (job_.target), kOld + qso ("IK0AAA") + " <eor>\r\n");
  }

  void lockedThenFree ()
  {
#ifdef Q_OS_WIN
    auto const native = QDir::toNativeSeparators (job_.target);
    HANDLE const h = CreateFileW (reinterpret_cast<wchar_t const *> (native.utf16 ()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    QVERIFY (h != INVALID_HANDLE_VALUE);
    QVERIFY (add (qso ("IK0AAA")));
    QVERIFY (add (qso ("IK0BBB")));
    auto const r = flush (job_);
    CloseHandle (h);
    QCOMPARE (int (r.outcome), int (Outcome::Unwritable));
    QCOMPARE (r.left, 2);
    QCOMPARE (get (job_.target), kOld);
    QCOMPARE (flush (job_).written, 2);
    QCOMPARE (get (job_.target), kOld + qso ("IK0AAA") + " <eor>\r\n" + qso ("IK0BBB") + " <eor>\r\n");
    // aperto da un altro programma come fa Qt (JTDX, WSJT-X): si scrive lo stesso
    QFile open {job_.target};
    QVERIFY (open.open (QIODevice::ReadWrite));
    QVERIFY (add (qso ("IK0CCC")));
    QCOMPARE (flush (job_).written, 1);
#else
    QSKIP ("i blocchi dei file sono di Windows");
#endif
  }

  void readOnlyOrGone ()
  {
    QVERIFY (add (qso ("IK0AAA")));
    QVERIFY (QFile::setPermissions (job_.target, QFile::ReadOwner | QFile::ReadUser));
#ifndef Q_OS_WIN
    if (!geteuid ()) QSKIP ("root scrive anche in sola lettura");
#endif
    QCOMPARE (int (flush (job_).outcome), int (Outcome::Unwritable));
    QCOMPARE (get (job_.target), kOld);
    QVERIFY (QFile::setPermissions (job_.target, QFile::ReadOwner | QFile::ReadUser | QFile::WriteOwner | QFile::WriteUser));
    QVERIFY (QFile::rename (job_.target, dir_->filePath ("via.adi")));       // disco staccato
    QCOMPARE (int (flush (job_).outcome), int (Outcome::Unwritable));
    QVERIFY (!QFile::exists (job_.target));                                 // non se ne crea uno nuovo
    QVERIFY (QFile::rename (dir_->filePath ("via.adi"), job_.target));
    QCOMPARE (flush (job_).written, 1);
  }

  void duplicatesAreNotRepeated ()
  {
    QVERIFY (add (qso ("K1ABC", "101530")));                                // c'e' gia', con altri secondi
    QVERIFY (add (qso ("IK0AAA")));
    QVERIFY (add (qso ("IK0AAA")));
    auto r = flush (job_);
    QCOMPARE (r.written, 1);
    QCOMPARE (r.already, 2);
    QCOMPARE (get (job_.target), kOld + qso ("IK0AAA") + " <eor>\r\n");
    // l'altro programma aggiunge il QSO prima di noi: si legge solo il pezzo nuovo e lo si trova
    QFile f {job_.target};
    QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Append));
    f.write (qso ("IK0BBB").toUpper () + " <EOR>\r\n");
    f.close ();
    auto const before = get (job_.target);
    QVERIFY (add (qso ("IK0BBB")));
    r = flush (job_);
    QCOMPARE (r.already, 1);
    QCOMPARE (r.written, 0);
    QCOMPARE (get (job_.target), before);
    // riscritto dall'altro programma, piu' corto: l'indice si rifa'
    QVERIFY (put (job_.target, kOld));
    QVERIFY (add (qso ("IK0BBB")));
    QCOMPARE (flush (job_).written, 1);
  }

  void keyLikeWorkedBefore ()
  {
    QVERIFY (qsoKey (qso ("K1ABC")) != 0);
    QCOMPARE (qsoKey (qso ("K1ABC", "101500")), qsoKey (qso ("K1ABC", "101559").toUpper ()));
    QVERIFY (qsoKey (qso ("K1ABC", "101500")) != qsoKey (qso ("K1ABC", "101600")));
    QCOMPARE (qsoKey ("<call:5>K1ABC <mode:4>MFSK <submode:3>FT4 <band:3>20m <qso_date:8>20261228 <time_on:4>1015"),
              qsoKey ("<BAND:3>20M<CALL:5>K1ABC<MODE:3>FT4<QSO_DATE:8>20261228<TIME_ON:6>101500"));
    // un commento con dentro qualcosa che sembra un campo non inganna
    QCOMPARE (qsoKey (qso ("K1ABC")), qsoKey ("<comment:14><call:5>W9ZZZ  " + qso ("K1ABC")));
    QCOMPARE (qsoKey ("<call:5>K1ABC"), quint64 (0));
  }

  void ownLogIsNeverWritten ()
  {
    auto const own = "NBMODES<eoh>\r\n" + qso ("IK0AAA") + " <eor>\r\n";
    QVERIFY (put (job_.ownLog, own));
    auto check = [&] (QString const& target) {
        job_.target = target;
        if (!add (qso ("IK0BBB"))) return false;
        auto const r = flush (job_);
        return Outcome::OwnLog == r.outcome && !r.written && get (job_.ownLog) == own && pending (job_.queue).isEmpty ();
      };
    QVERIFY (check (job_.ownLog));
    QVERIFY (check (dir_->path () + "/copie/../nbmodes_log.adi"));
    auto const link = dir_->filePath ("collegamento.adi");
#ifdef Q_OS_WIN
    QVERIFY (check (QDir::toNativeSeparators (job_.ownLog).toUpper ()));
    QVERIFY (CreateHardLinkW (reinterpret_cast<wchar_t const *> (link.utf16 ()), reinterpret_cast<wchar_t const *> (job_.ownLog.utf16 ()), nullptr));
#else
    QVERIFY (!::link (QFile::encodeName (job_.ownLog).constData (), QFile::encodeName (link).constData ()));
#endif
    QVERIFY (check (link));
    QVERIFY (!QDir {job_.copies}.exists ());
  }

  void oneCopyADayAndFewKept ()
  {
    for (int d = 0; d < 8; ++d)
      {
        job_.today = QDate {2026, 12, 1 + d};
        for (int k = 0; k < 2; ++k)
          {
            QVERIFY (add (qso ("IK" + QByteArray::number (d) + (k ? "BBB" : "AAA"))));
            auto const r = flush (job_);
            QCOMPARE (r.written, 1);
            QCOMPARE (r.copy.isEmpty (), k == 1);                          // la seconda volta nel giorno c'e' gia'
          }
      }
    QCOMPARE (copies ().size (), kKeptCopies);
    QVERIFY (copies ().last ().endsWith (".20261208.adi"));
    QVERIFY (put (job_.copies + "/mio.adi", "x"));                         // un file che non e' nostro resta
    job_.today = QDate {2026, 12, 9};
    QVERIFY (add (qso ("IK9AAA")));
    QCOMPARE (flush (job_).written, 1);
    QCOMPARE (copies ().size (), kKeptCopies + 1);
    QVERIFY (QFile::exists (job_.copies + "/mio.adi"));
  }

  void withoutACopyNothingIsWritten ()
  {
    QVERIFY (put (job_.copies, "un file al posto della cartella"));
    QVERIFY (add (qso ("IK0AAA")));
    auto const r = flush (job_);
    QCOMPARE (int (r.outcome), int (Outcome::CopyFailed));
    QCOMPARE (get (job_.target), kOld);
    QCOMPARE (pending (job_.queue).size (), 1);
    QVERIFY (QFile::remove (job_.copies));
    QCOMPARE (flush (job_).written, 1);
  }

  void restartWithAFullQueue ()
  {
    QByteArray expected {kOld};
    for (int i = 0; i < 500; ++i)
      {
        auto const r = qso ("IK" + QByteArray::number (i % 10) + QByteArray::number (1000 + i), "111100", " <name:7>A  B  C");
        QVERIFY (add (r));
        expected += r + " <eor>\r\n";                                       // gli spazi doppi dentro un campo restano
      }
    // crash mentre si aggiungeva alla coda: la riga tagliata si salta e la successiva non si perde
    QFile f {job_.queue};
    QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Append));
    f.write ("{\"adif\":\"<call:6>IK");
    f.close ();
    QVERIFY (add (qso ("IK0ZZZ")));
    expected += qso ("IK0ZZZ") + " <eor>\r\n";
    auto const saved = get (job_.queue);
    QCOMPARE (flush (job_).written, 501);
    QCOMPARE (get (job_.target), expected);
    // crash dopo la scrittura e prima di svuotare la coda: al riavvio non si ripete niente
    QVERIFY (put (job_.queue, saved));
    auto const r = flush (job_);
    QCOMPARE (r.already, 501);
    QCOMPARE (r.written, 0);
    QCOMPARE (get (job_.target), expected);
    QVERIFY (pending (job_.queue).isEmpty ());
  }

  void addedWhileWriting ()                                                 // la finestra aggiunge mentre il thread scrive
  {
    auto writer = QtConcurrent::run ([this] {for (int i = 0; i < 300; ++i) flush (job_);});
    for (int i = 0; i < 200; ++i) QVERIFY (add (qso ("IK0" + QByteArray::number (1000 + i))));
    writer.waitForFinished ();
    flush (job_);
    auto const text = get (job_.target);
    QVERIFY (text.startsWith (kOld));
    QCOMPARE (text.count ("<eor>"), 202);
    for (int i = 0; i < 200; ++i) QCOMPARE (text.count ("IK0" + QByteArray::number (1000 + i)), 1);
    QVERIFY (pending (job_.queue).isEmpty ());
  }

  void bigLogIsReadOnce ()
  {
    QByteArray big {kHead};
    for (int i = 0; i < 100000; ++i) big += qso ("K" + QByteArray::number (i % 10) + "A" + QByteArray::number (i), "120000") + " <eor>\r\n";
    QVERIFY (put (job_.target, big));
    QElapsedTimer t;
    QVERIFY (add (qso ("IK0AAA")));
    t.start ();
    QCOMPARE (flush (job_).written, 1);
    auto const first = t.restart ();
    for (int i = 0; i < 20; ++i)
      {
        QVERIFY (add (qso ("IK0" + QByteArray::number (100 + i))));
        QCOMPARE (flush (job_).written, 1);
      }
    qInfo () << "log di" << big.size () / 1048576 << "MB: primo QSO" << first << "ms, i venti dopo" << t.elapsed () << "ms";
    QVERIFY (get (job_.target).startsWith (big));
  }
};

QTEST_GUILESS_MAIN (TestNbmOtherAdifAppend)
#include "test_nbm_other_adif_append.moc"
