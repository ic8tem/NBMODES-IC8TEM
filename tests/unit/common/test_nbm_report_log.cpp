// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 543, IK0LYL su macOS: «Righe del registro dettagliato: 0»): cosa prende «Segnala problema»
// dal registro verboso (ora UTC, non locale), la fine della sessione precedente e i rapporti di crash
// (widgets/NbmReportLog.hpp).
#include <QtTest>
#include <QTemporaryDir>
#include "widgets/NbmReportLog.hpp"

namespace rl = nbm::reportlog;

class TestNbmReportLog : public QObject
{
  Q_OBJECT

  static void write (QString const& path, QByteArray const& text, QDateTime const& when = {})
  {
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write (text);
    f.close ();
    if (when.isValid ())
      {
        QVERIFY (f.open (QIODevice::ReadWrite));
        QVERIFY (f.setFileTime (when, QFileDevice::FileModificationTime));
      }
  }

  static QByteArray line (QDateTime const& utc, QByteArray const& msg)
  {
    return "[SYSLOG][" + utc.toString ("yyyy-MM-dd hh:mm:ss").toLatin1 () + ".123456][info] " + msg + "\n";
  }

private slots:
  void parsesUtc ()
  {
    auto const t = rl::lineTimeUtc ("[RIGCTRL][2026-12-19 12:15:00.161558][debug] x\n");
    QVERIFY (t.isValid ());
    QCOMPARE (t.timeSpec (), Qt::UTC);
    QCOMPARE (t, QDateTime (QDate (2026, 12, 19), QTime (12, 15, 0), Qt::UTC));
    QVERIFY (!rl::lineTimeUtc ("continuazione senza data\n").isValid ());
    QVERIFY (!rl::lineTimeUtc ("[SYSLOG][2026-13-45 99:00:00.0][info] x\n").isValid ());
    QVERIFY (!rl::lineTimeUtc ("[").isValid ());
  }

  // il caso di IK0LYL: ora locale avanti rispetto all'UTC; prima tutte le righe sembravano piu' vecchie del limite
  void recentLinesInUtc ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    auto const now = QDateTime::currentDateTimeUtc ();
    QByteArray log;
    log += line (now.addSecs (-3600), "vecchia");
    log += line (now.addSecs (-600), "recente 1");
    log += "seconda riga dello stesso messaggio\n";
    log += line (now.addSecs (-60), "recente 2");
    write (data.filePath ("NBMODES-verbose.log"), log);
    auto const cutoff = QDateTime::currentDateTime ().addSecs (-15 * 60);   // ora locale, come in nbmReportProblem
    auto const e = rl::extract (rl::verboseSources (data, cutoff), cutoff.toUTC ());
    QCOMPARE (e.recentLines, qint64 (3));
    QVERIFY (e.recent.contains ("recente 1"));
    QVERIFY (e.recent.contains ("seconda riga"));
    QVERIFY (!e.recent.contains ("vecchia"));
    QCOMPARE (e.previousTailLines, qint64 (0));   // nessun «Log Start»
  }

  // chiusura improvvisa: la sessione prima dell'ultimo «Log Start» non ha «Log Finish»
  void previousSessionTail ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    auto const now = QDateTime::currentDateTimeUtc ();
    QByteArray log;
    log += line (now.addSecs (-7200), "Log Start - NBMODES-IC8TEM 1.11.0 (WSJT-X 3.3.0-beta8 base)");
    log += line (now.addSecs (-7100), "TX avviata");
    log += line (now.addSecs (-3600), "ultima riga prima del crash");
    log += line (now.addSecs (-300), "Log Start - NBMODES-IC8TEM 1.11.0 (WSJT-X 3.3.0-beta8 base)");
    log += line (now.addSecs (-200), "dopo il riavvio");
    write (data.filePath ("NBMODES-verbose.log"), log);
    auto const cutoff = now.addSecs (-900);
    auto e = rl::extract (rl::verboseSources (data, cutoff), cutoff);
    QCOMPARE (e.recentLines, qint64 (2));
    QCOMPARE (e.previousTailLines, qint64 (3));
    QVERIFY (!e.previousEndedClean);
    QVERIFY (!e.previousInRecent);
    QVERIFY (e.previousTail.contains ("ultima riga prima del crash"));
    QVERIFY (!e.previousTail.contains ("dopo il riavvio"));
    // coda limitata
    e = rl::extract (rl::verboseSources (data, cutoff), cutoff, 2);
    QCOMPARE (e.previousTailLines, qint64 (2));
    QVERIFY (!e.previousTail.contains ("Log Start"));
    QVERIFY (e.previousTail.contains ("TX avviata") && e.previousTail.contains ("ultima riga prima del crash"));

    // chiusura normale
    log.clear ();
    log += line (now.addSecs (-7200), "Log Start - NBMODES-IC8TEM 1.11.0 (WSJT-X 3.3.0-beta8 base)");
    log += line (now.addSecs (-3600), "Log Finish");
    log += line (now.addSecs (-60), "Log Start - NBMODES-IC8TEM 1.11.0 (WSJT-X 3.3.0-beta8 base)");
    write (data.filePath ("NBMODES-verbose.log"), log);
    e = rl::extract (rl::verboseSources (data, cutoff), cutoff);
    QVERIFY (e.previousEndedClean);
    QCOMPARE (e.previousTailLines, qint64 (2));
  }

  // copie di verbose-archive (nome nuovo) toccate dopo il limite, prima del file in uso
  void archiveSources ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QVERIFY (data.mkpath ("verbose-archive"));
    auto const now = QDateTime::currentDateTime ();
    write (data.filePath ("verbose-archive/NBMODES-verbose-2026-12-01.log"), "x\n", now.addDays (-10));
    write (data.filePath ("verbose-archive/NBMODES-verbose-2026-12-18.log"), "y\n", now.addSecs (-60));
    write (data.filePath ("NBMODES-verbose.log"), "z\n");
    auto const s = rl::verboseSources (data, now.addSecs (-900));
    QCOMPARE (s.size (), 2);
    QVERIFY (s.at (0).endsWith ("NBMODES-verbose-2026-12-18.log"));
    QVERIFY (s.at (1).endsWith ("NBMODES-verbose.log"));
  }

  // rapporti di crash: i nostri sempre, quelli di macOS solo se sono di NBMODES (su Mac il programma si chiama wsjtx)
  void crashReports ()
  {
    QTemporaryDir tmp;
    QDir const root {tmp.path ()};
    QVERIFY (root.mkpath ("CrashReports") && root.mkpath ("DiagnosticReports"));
    QDir const ours {root.filePath ("CrashReports")};
    QDir const diag {root.filePath ("DiagnosticReports")};
    auto const now = QDateTime::currentDateTime ();
    write (ours.filePath ("crash-20261219-121500.txt"), "NBMODES-IC8TEM 1.11.0 - rapporto di crash\n", now.addSecs (-3600));
    write (ours.filePath ("crash-20261101-121500.txt"), "vecchio\n", now.addDays (-40));
    write (diag.filePath ("wsjtx_2026-12-19-121500_Mac.crash"),
           "Process: wsjtx [123]\nPath: /Applications/NBMODES-IC8TEM.app/Contents/MacOS/wsjtx\nIdentifier: it.ic8tem.nbmodes\n",
           now.addSecs (-3600));
    write (diag.filePath ("wsjtx_2026-12-18-101500_Mac.crash"),
           "Process: wsjtx [99]\nPath: /Applications/wsjtx.app/Contents/MacOS/wsjtx\nIdentifier: org.k1jt.wsjtx\n",
           now.addSecs (-7200));
    write (diag.filePath ("Safari_2026-12-19-121500_Mac.crash"), "NBMODES", now.addSecs (-60));
    auto const l = rl::crashReports (ours, diag, now.addDays (-3));
    QStringList names;
    for (auto const& fi : l) names << fi.fileName ();
    QCOMPARE (names, (QStringList {"crash-20261219-121500.txt", "wsjtx_2026-12-19-121500_Mac.crash"}));
  }
};

QTEST_GUILESS_MAIN (TestNbmReportLog)
#include "test_nbm_report_log.moc"
