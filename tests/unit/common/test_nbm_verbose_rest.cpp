// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12): log verboso troncato a N giorni, righe vecchie a riposo per giorno, archivio sfoltito.
#include <QtTest>
#include <QTemporaryDir>
#include "NbmVerboseRest.hpp"

class TestNbmVerboseRest : public QObject
{
  Q_OBJECT
private slots:
  void restsOldDays ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QFile f {data.absoluteFilePath ("NBMODES-verbose.log")};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write ("[SYSLOG][2026-12-06 16:24:59.161558][info] vecchia 1\n");
    f.write ("terminal session=1 senza data\n");
    f.write ("[SYSLOG][2026-12-07 09:00:00.000000][info] vecchia 2\n");
    f.write ("[SYSLOG][2026-12-08 10:00:00.000000][info] nuova\n");
    f.close ();
    // archivio con un giorno troppo vecchio
    data.mkpath ("verbose-archive");
    QFile old {data.absoluteFilePath ("verbose-archive/NBMODES-verbose-2026-10-01.log")};
    QVERIFY (old.open (QIODevice::WriteOnly));
    old.close ();
    nbm::VerboseOptions o;   // 1 giorno, archivio 30 giorni
    auto const now = QDateTime::fromString ("2026-12-08 12:00:00", "yyyy-MM-dd HH:mm:ss");
    auto const s = nbm::restVerboseLog (data, o, now);
    QVERIFY (s.contains ("3 righe"));
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const kept = f.readAll ();
    QVERIFY (kept.contains ("nuova"));
    QVERIFY (!kept.contains ("vecchia"));
    QFile a6 {data.absoluteFilePath ("verbose-archive/NBMODES-verbose-2026-12-06.log")};
    QVERIFY (a6.open (QIODevice::ReadOnly));
    auto const t6 = a6.readAll ();
    QVERIFY (t6.contains ("vecchia 1") && t6.contains ("senza data"));
    QVERIFY (QFile::exists (data.absoluteFilePath ("verbose-archive/NBMODES-verbose-2026-12-07.log")));
    QVERIFY (!old.exists ());
    // seconda volta: niente da fare
    QVERIFY (!nbm::restVerboseLog (data, o, now).contains ("righe"));
  }
  void options ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    auto o = nbm::readVerboseOptions (data);
    QCOMPARE (o.keepDays, 1);
    QCOMPARE (o.archiveDays, 30);
    o.keepDays = 7; o.archiveDays = 0; o.rigDebug = true;
    nbm::writeVerboseOptions (data, o);
    auto const r = nbm::readVerboseOptions (data);
    QCOMPARE (r.keepDays, 7);
    QCOMPARE (r.archiveDays, 0);
    QVERIFY (r.rigDebug);
  }
};

QTEST_MAIN (TestNbmVerboseRest)
#include "test_nbm_verbose_rest.moc"
