// IC8TEM-Claude (23/12, voce 681): «Segnala problema» con un registro grande. La lettura veloce (widgets/NbmReportLog.hpp)
// deve dare gli stessi byte di quella di prima, tenuta qui sotto come riferimento, e costare molto meno
#include <QtTest>
#include <QElapsedTimer>
#include <QTemporaryDir>

#include <deque>
#include <random>

#include "widgets/NbmReportLog.hpp"

using nbm::reportlog::Extract;

namespace
{
  // legge i file in ordine (dal piu' vecchio al registro in uso) riga per riga, senza tenerli in memoria
  static Extract before (QStringList const& sources, QDateTime const& cutoffUtc, int tailLines = 300)
  {
    Extract e;
    std::deque<QByteArray> ring;     // ultime righe viste
    std::deque<QByteArray> lastTail; // copia del ring al momento dell'ultimo «Log Start»
    bool keep = false;
    bool sawStart = false;
    QDateTime ringFirst;      // ora della prima riga con data nel ring (le piu' vecchie sono gia' uscite)
    QDateTime lastTailFirst;  // la stessa per la coda della sessione precedente
    for (auto const& s : sources)
      {
        QFile f {s};
        if (!f.open (QIODevice::ReadOnly)) continue;
        while (!f.atEnd ())
          {
            auto const l = f.readLine ();
            auto const t = nbm::reportlog::lineTimeUtc (l);
            if (t.isValid ()) keep = t >= cutoffUtc;
            if (t.isValid () && l.contains ("] Log Start - "))
              {
                sawStart = true;
                lastTail = ring;
                lastTailFirst = ringFirst;
                ringFirst = QDateTime {};
                ring.clear ();
              }
            if (keep) {e.recent += l; ++e.recentLines;}
            ring.push_back (l);
            if (int (ring.size ()) > tailLines)
              {
                ring.pop_front ();
                ringFirst = QDateTime {};
                for (auto const& r : ring) {auto const rt = nbm::reportlog::lineTimeUtc (r); if (rt.isValid ()) {ringFirst = rt; break;}}
              }
            else if (!ringFirst.isValid () && t.isValid ()) ringFirst = t;
          }
      }
    if (sawStart && !lastTail.empty ())
      {
        e.previousEndedClean = false;
        for (auto it = lastTail.rbegin (); it != lastTail.rend () && it - lastTail.rbegin () < 8; ++it)
          if (it->contains ("] Log Finish")) {e.previousEndedClean = true; break;}
        for (auto const& l : lastTail) {e.previousTail += l; ++e.previousTailLines;}
        // la coda e' gia' tutta fra le righe recenti solo se la sua riga piu' vecchia lo e' (revisione: prima si guardava
        // l'ora del «Log Start» della sessione attuale, e dopo un riavvio recente la fine della sessione caduta mancava)
        e.previousInRecent = lastTailFirst.isValid () && lastTailFirst >= cutoffUtc;
      }
    return e;
  }

  QByteArray stamped (QDateTime const& t, QByteArray const& text)
  {
    return "[SYSLOG][" + t.toString ("yyyy-MM-dd hh:mm:ss").toLatin1 () + ".123456][info] " + text + "\n";
  }

  void put (QString const& path, QByteArray const& text)
  {
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write (text);
  }
}

class TestNbmReportLogBig : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;
  QDateTime const noon_ {QDate {2026, 12, 23}, QTime {12, 0}, Qt::UTC};

  static void same (QStringList const& files, QDateTime const& cutoff, int tail)
  {
    auto const a = before (files, cutoff, tail);
    auto const b = nbm::reportlog::extract (files, cutoff, tail);
    QCOMPARE (b.recentLines, a.recentLines);
    QVERIFY (b.recent == a.recent);
    QCOMPARE (b.previousTailLines, a.previousTailLines);
    QVERIFY (b.previousTail == a.previousTail);
    QCOMPARE (b.previousEndedClean, a.previousEndedClean);
    QCOMPARE (b.previousInRecent, a.previousInRecent);
  }

private Q_SLOTS:
  // registri a caso: riavvii, chiusure pulite o no, righe senza data o con una data rovinata, orologio che torna indietro,
  // righe piu' lunghe di un pezzo di lettura, file vuoti, ultima riga senza a capo
  void sameAsBefore ()
  {
    std::mt19937 rnd {681};
    auto const dice = [&rnd] (int n) {return int (rnd () % unsigned (n));};
    for (int round = 0; round < 40; ++round)
      {
        QStringList files;
        auto t = noon_.addSecs (-dice (4000));
        for (int file = 0; file < 1 + dice (3); ++file)
          {
            QByteArray text;
            int const lines = dice (6) ? dice (900) : 0;
            for (int i = 0; i < lines; ++i)
              {
                if (!dice (3)) t = t.addSecs (dice (12));
                if (!dice (200)) t = t.addSecs (-dice (3000));
                int const kind = dice (100);
                if (kind == 0) text += stamped (t, "Log Start - NBMODES");
                else if (kind == 1) text += stamped (t, "Log Finish");
                else if (kind == 2) text += "[SYSLOG][2026-13-45 99:00:00.000000][info] ] Log Start - rovinata\n";
                else if (kind == 3) text += "riga di continuazione ] Log Start - senza data\n";
                else if (kind == 4) text += dice (2) ? "\n" : "[\r\n";
                else if (kind == 5) text += "[UN CANALE TROPPO LUNGO][" + stamped (t, "x").mid (9);
                else if (kind == 6 && !dice (20)) text += stamped (t, QByteArray (300000, 'x'));
                else text += stamped (t, "riga " + QByteArray::number (i) + (dice (9) ? "" : "\r"));
              }
            if (!dice (3)) text.chop (1);
            files << dir_.filePath (QStringLiteral ("%1-%2.log").arg (round).arg (file));
            put (files.last (), text);
          }
        files << dir_.filePath ("non-esiste.log");
        same (files, noon_.addSecs (-900), dice (3) ? 300 : 1 + dice (20));
        if (QTest::currentTestFailed ()) return;
      }
  }

  // un pezzo di giornata da 4 MB: con la data interpretata a ogni riga il rapporto e' circa 1
  void bigLogIsFast ()
  {
    QByteArray text;
    text.reserve (5 * 1024 * 1024);
    text += stamped (noon_.addSecs (-72000), "Log Start - NBMODES");
    for (int i = 0; text.size () < 4 * 1024 * 1024; ++i)
      text += stamped (noon_.addSecs (-72000 + i / 3), "decodifica " + QByteArray (90, 'd'));
    QStringList const files {dir_.filePath ("grande.log")};
    put (files.first (), text);
    auto const cutoff = noon_.addSecs (-900);
    QElapsedTimer clock;
    clock.start ();
    auto const a = before (files, cutoff);
    auto const slow = clock.restart ();
    auto const b = nbm::reportlog::extract (files, cutoff);
    auto const fast = clock.elapsed ();
    qInfo ("4 MB: prima %lld ms, ora %lld ms", slow, fast);
    QVERIFY (a.recent == b.recent);
    QVERIFY2 (fast * 3 < slow, "la data si interpreta ancora a ogni riga");
  }

  // a mano, su una copia di un registro vero: NBM_REPORT_LOG=file
  void realLog ()
  {
    auto const path = qEnvironmentVariable ("NBM_REPORT_LOG");
    if (path.isEmpty ()) QSKIP ("solo con NBM_REPORT_LOG");
    QFile f {path};
    QVERIFY (f.open (QIODevice::ReadOnly));
    f.seek (std::max<qint64> (0, f.size () - 4096));
    QDateTime last;
    for (auto const& l : f.readAll ().split ('\n')) {auto const t = nbm::reportlog::lineTimeUtc (l); if (t.isValid ()) last = t;}
    for (int minutes : {15, 600}) same ({path}, last.addSecs (-60 * minutes), 300);
    QElapsedTimer clock;
    clock.start ();
    before ({path}, last.addSecs (-900));
    auto const slow = clock.restart ();
    nbm::reportlog::extract ({path}, last.addSecs (-900));
    qInfo ("%lld MB veri: prima %lld ms, ora %lld ms", f.size () >> 20, slow, clock.elapsed ());
  }
};

QTEST_GUILESS_MAIN (TestNbmReportLogBig)
#include "test_nbm_report_log_big.moc"
