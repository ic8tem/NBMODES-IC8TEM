// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 487): pulizie all'avvio. Registri verbosi oltre 30 giorni (verbose-archive dal nome,
// verbose-logs dalla data), mai il file in uso; avanzo della 484 (%TEMP%\NBMODES-tardiva): solo i .wav fermi, la
// cartella solo se vuota, niente collegamenti ne' giunzioni, niente rimozioni ricorsive.
#include <QtTest>
#include <QTemporaryDir>
#include <QProcess>
#include "widgets/NbmHousekeeping.hpp"

namespace hk = nbm::housekeeping;

namespace
{
  void touch (QString const& path, QByteArray const& data = "x", QDateTime const& when = {})
  {
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write (data);
    f.close ();
    if (when.isValid ())
      {
        QFile g {path};
        QVERIFY (g.open (QIODevice::ReadWrite));
        QVERIFY (g.setFileTime (when, QFileDevice::FileModificationTime));
      }
  }
}

class TestNbmHousekeeping : public QObject
{
  Q_OBJECT
private slots:
  void dateEScadenze ()
  {
    QDate const today {2026, 12, 17};
    QVERIFY (!hk::expired ({2026, 11, 17}, today, 30));   // esattamente 30 giorni: resta
    QVERIFY (hk::expired ({2026, 11, 16}, today, 30));
    QVERIFY (!hk::expired ({2026, 12, 17}, today, 30));
    QVERIFY (!hk::expired ({2020, 1, 1}, today, 0));      // 0 = mai
    QVERIFY (!hk::expired ({}, today, 30));               // data non valida: mai
    QCOMPARE (hk::copyDay ("NBMODES-verbose-2026-11-01.log", {}, true), QDate (2026, 11, 1));
    QVERIFY (!hk::copyDay ("NBMODES-verbose-xx.log", {}, true).isValid ());
    QVERIFY (!hk::copyDay ("altro-2026-11-01.log", {}, true).isValid ());
    QDateTime const mod {QDate {2026, 10, 1}, QTime {12, 0}};
    QCOMPARE (hk::copyDay ("NBMODES-verbose.1.log", mod, false), QDate (2026, 10, 1));
    QVERIFY (hk::dueToday ({}, today));
    QVERIFY (hk::dueToday ({2026, 12, 16}, today));
    QVERIFY (!hk::dueToday (today, today));
    QVERIFY (hk::dueToday ({2026, 12, 18}, today));      // orologio tornato indietro: si rifa' una volta
    QDateTime const now {today, QTime {12, 0}};
    QVERIFY (hk::oldEnough (now.addSecs (-600), now, 600));
    QVERIFY (!hk::oldEnough (now.addSecs (-599), now, 600));
    QVERIFY (!hk::oldEnough ({}, now, 600));
  }

  void registriVecchi ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QVERIFY (data.mkpath ("verbose-archive") && data.mkpath ("verbose-logs"));
    QDate const today = QDate::currentDate ();
    auto const day = [] (QDate d) {return QStringLiteral ("verbose-archive/NBMODES-verbose-%1.log").arg (d.toString (Qt::ISODate));};
    touch (data.absoluteFilePath (day (today.addDays (-40))), QByteArray (1024 * 1024, 'a'));
    touch (data.absoluteFilePath (day (today.addDays (-31))));
    touch (data.absoluteFilePath (day (today.addDays (-30))));
    touch (data.absoluteFilePath (day (today.addDays (-1))));
    touch (data.absoluteFilePath ("verbose-archive/altro.log"));                       // non e' una copia: resta
    QDateTime const old {today.addDays (-45), QTime {10, 0}};
    touch (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.1.log"), "y", old);
    touch (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.2.log"), "z");          // recente: resta
    touch (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.log"), "in uso", old);  // mai il nome del file in uso
    touch (data.absoluteFilePath ("NBMODES-verbose.log"), "in uso", old);                // il file in uso: mai
    auto const r = hk::pruneVerboseCopies (data, 30, today);
    QCOMPARE (r.files, 3);
    QCOMPARE (r.failed, 0);
    QVERIFY (r.bytes >= 1024 * 1024 + 2);
    QVERIFY (!QFile::exists (data.absoluteFilePath (day (today.addDays (-40)))));
    QVERIFY (!QFile::exists (data.absoluteFilePath (day (today.addDays (-31)))));
    QVERIFY (QFile::exists (data.absoluteFilePath (day (today.addDays (-30)))));
    QVERIFY (QFile::exists (data.absoluteFilePath (day (today.addDays (-1)))));
    QVERIFY (QFile::exists (data.absoluteFilePath ("verbose-archive/altro.log")));
    QVERIFY (!QFile::exists (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.1.log")));
    QVERIFY (QFile::exists (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.2.log")));
    QVERIFY (QFile::exists (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.log")));
    QVERIFY (QFile::exists (data.absoluteFilePath ("NBMODES-verbose.log")));
    QCOMPARE (hk::pruneVerboseCopies (data, 0, today).files, 0);   // 0 = mai
  }

  void unaVoltaAlGiorno ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QVERIFY (data.mkpath ("verbose-archive"));
    QDateTime const now = QDateTime::currentDateTime ();
    auto const name = QStringLiteral ("verbose-archive/NBMODES-verbose-%1.log");
    touch (data.absoluteFilePath (name.arg (now.date ().addDays (-60).toString (Qt::ISODate))));
    auto lines = hk::runAtStart (data, tmp.path () + "/nessuna", now);
    QCOMPARE (lines.size (), 1);
    QVERIFY (lines.first ().contains ("1 file tolti"));
    // stesso giorno: non si rifa'
    touch (data.absoluteFilePath (name.arg (now.date ().addDays (-61).toString (Qt::ISODate))));
    QVERIFY (hk::runAtStart (data, tmp.path () + "/nessuna", now).isEmpty ());
    QVERIFY (QFile::exists (data.absoluteFilePath (name.arg (now.date ().addDays (-61).toString (Qt::ISODate)))));
    // il giorno dopo si'
    QCOMPARE (hk::runAtStart (data, tmp.path () + "/nessuna", now.addDays (1)).size (), 1);
  }

  void cartellaTardivaDiPrima ()
  {
    QTemporaryDir tmp;
    QDir const root {tmp.path ()};
    QVERIFY (root.mkpath ("NBMODES-tardiva/sotto"));
    QString const folder = root.absoluteFilePath ("NBMODES-tardiva");
    QDateTime const now = QDateTime::currentDateTime ();
    touch (folder + "/261217_120000.wav", QByteArray (2048, 'w'), now.addSecs (-3600));
    touch (folder + "/261217_120015.wav", "w", now.addSecs (-30));        // recente: forse in uso, resta
    touch (folder + "/nota.txt", "t", now.addSecs (-3600));               // non e' un WAV: resta
    touch (folder + "/sotto/dentro.wav", "w", now.addSecs (-3600));       // sottocartella: mai (niente ricorsione)
    auto r = hk::cleanOldLateFolder (folder, now);
    QCOMPARE (r.files, 1);
    QCOMPARE (r.bytes, qint64 {2048});
    QVERIFY (!QFile::exists (folder + "/261217_120000.wav"));
    QVERIFY (QFile::exists (folder + "/261217_120015.wav"));
    QVERIFY (QFile::exists (folder + "/nota.txt"));
    QVERIFY (QFile::exists (folder + "/sotto/dentro.wav"));
    QVERIFY (QFileInfo::exists (folder));                                 // non vuota: resta
    // vuota dopo la pulizia: la cartella se ne va
    QVERIFY (QFile::remove (folder + "/nota.txt") && QFile::remove (folder + "/sotto/dentro.wav") && root.rmdir ("NBMODES-tardiva/sotto"));
    touch (folder + "/261217_120015.wav", "w", now.addSecs (-3600));
    r = hk::cleanOldLateFolder (folder, now);
    QCOMPARE (r.files, 1);
    QVERIFY (!QFileInfo::exists (folder));
    QCOMPARE (hk::cleanOldLateFolder (folder, now).files, 0);             // non c'e': niente
  }

  // revisione: la versione di prima lasciava anche decoded.txt, timer.out e decodium/: tolti i WAV, il lavoro e' fatto
  // (una volta sola, niente riga nel registro a ogni avvio); con un WAV recente si riprova
  void unaVoltaSolaAncheConAltriFile ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QVERIFY (data.mkpath ("NBMODES-tardiva/decodium"));
    QString const folder = data.absoluteFilePath ("NBMODES-tardiva");
    QDateTime const now = QDateTime::currentDateTime ();
    touch (folder + "/261217_120000.wav", "w", now.addSecs (-3600));
    touch (folder + "/261217_121500.wav", "w", now.addSecs (-20));       // recente: la volta dopo
    touch (folder + "/decoded.txt", "d", now.addSecs (-3600));
    touch (folder + "/timer.out", "t", now.addSecs (-3600));
    auto lines = hk::runAtStart (data, folder, now);
    QVERIFY (lines.join ('\n').contains ("1 WAV tolti"));
    QVERIFY (lines.join ('\n').contains ("si riprova"));
    lines = hk::runAtStart (data, folder, now.addSecs (3600));          // il giorno e' lo stesso: solo la tardiva
    QVERIFY (lines.join ('\n').contains ("1 WAV tolti"));
    QVERIFY (lines.join ('\n').contains ("restano altri file"));
    QVERIFY (QFile::exists (folder + "/decoded.txt") && QFile::exists (folder + "/timer.out") && QFileInfo::exists (folder + "/decodium"));
    QVERIFY (hk::runAtStart (data, folder, now.addSecs (7200)).isEmpty ());   // fatto: niente piu'
  }

  // una giunzione (o un collegamento) al posto della cartella: non si segue, i file dall'altra parte restano
  void giunzioniNonSeguite ()
  {
#ifdef Q_OS_WIN
    QTemporaryDir tmp;
    QDir const root {tmp.path ()};
    QVERIFY (root.mkpath ("vera"));
    QString const target = root.absoluteFilePath ("vera");
    touch (target + "/importante.wav", "w", QDateTime::currentDateTime ().addSecs (-3600));
    QString const link = root.absoluteFilePath ("NBMODES-tardiva");
    int const rc = QProcess::execute ("cmd", {"/c", "mklink", "/J", QDir::toNativeSeparators (link), QDir::toNativeSeparators (target)});
    if (rc != 0 || !QFileInfo {link}.isJunction ()) QSKIP ("giunzione non creata qui");
    auto const r = hk::cleanOldLateFolder (link, QDateTime::currentDateTime ());
    QCOMPARE (r.files, 0);
    QVERIFY (QFile::exists (target + "/importante.wav"));
    // registri: verbose-logs come giunzione non si segue
    QDir const data {root.absoluteFilePath ("dati")};
    QVERIFY (root.mkpath ("dati"));
    QVERIFY (root.mkpath ("altrove"));
    touch (root.absoluteFilePath ("altrove/NBMODES-verbose.9.log"), "v", QDateTime::currentDateTime ().addDays (-90));
    QCOMPARE (QProcess::execute ("cmd", {"/c", "mklink", "/J", QDir::toNativeSeparators (data.absoluteFilePath ("verbose-logs")),
                                          QDir::toNativeSeparators (root.absoluteFilePath ("altrove"))}), 0);
    QCOMPARE (hk::pruneVerboseCopies (data, 30, QDate::currentDate ()).files, 0);
    QVERIFY (QFile::exists (root.absoluteFilePath ("altrove/NBMODES-verbose.9.log")));
    // le giunzioni si tolgono senza toccare il contenuto (rmdir)
    QVERIFY (QDir {}.rmdir (link));
    QVERIFY (QDir {}.rmdir (data.absoluteFilePath ("verbose-logs")));
#else
    QSKIP ("giunzioni solo su Windows");
#endif
  }
};

QTEST_GUILESS_MAIN (TestNbmHousekeeping)
#include "test_nbm_housekeeping.moc"
