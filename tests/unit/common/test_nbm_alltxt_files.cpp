// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Un file al mese»): ALL.TXT diviso a inizio mese (widgets/NbmAllTxtFiles.hpp):
// nome del file vecchio, rinomina una sola volta anche con due NBMODES, nessun file sovrascritto, lettori della storia.
#include <QTest>
#include <QFile>
#include <QLockFile>
#include <QTemporaryDir>

#include "widgets/NbmAllTxtFiles.hpp"

using namespace nbm::alltxt;

namespace
{
  QDateTime utc (int y, int mo, int d, int h = 12, int mi = 0, int s = 0)
  {
    return QDateTime {QDate {y, mo, d}, QTime {h, mi, s}, Qt::UTC};
  }

  void write (QDir const& dir, QString const& name, QByteArray const& text, QDateTime const& mtime = {})
  {
    QFile f {dir.absoluteFilePath (name)};
    QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Append));
    f.write (text);
    if (mtime.isValid ()) QVERIFY (f.setFileTime (mtime, QFileDevice::FileModificationTime));
    f.close ();
  }

  QByteArray read (QDir const& dir, QString const& name)
  {
    QFile f {dir.absoluteFilePath (name)};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
  }
}

class TestNbmAllTxtFiles : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void names ()
  {
    QCOMPARE (monthlyName (2026, 11), QStringLiteral ("ALL-2026-11.TXT"));
    QCOMPARE (monthlyName (2027, 1, 2), QStringLiteral ("ALL-2027-01-2.TXT"));
  }

  Q_SLOT void monthChange ()
  {
    QVERIFY (!needsRotation (utc (2026, 12, 1, 0, 0, 5), utc (2026, 12, 31, 23, 59, 59)));   // stesso mese
    QVERIFY (needsRotation (utc (2026, 11, 30, 23, 59, 45), utc (2026, 12, 1, 0, 0, 0)));     // mezzanotte di fine mese
    QVERIFY (needsRotation (utc (2026, 12, 31, 23, 59, 59), utc (2027, 1, 1, 0, 0, 1)));      // fine anno
    QVERIFY (!needsRotation (utc (2027, 1, 5), utc (2026, 12, 31)));                          // orologio indietro: niente
    QVERIFY (!needsRotation ({}, utc (2026, 12, 1)));
    // in UTC, non nell'ora del PC: le 00:30 del 1/12 in Italia sono ancora il 30/11 in UTC
    QDateTime const local {QDate {2026, 12, 1}, QTime {0, 30}, Qt::OffsetFromUTC, 3600};
    QVERIFY (!needsRotation (utc (2026, 11, 30, 20), local));
  }

  Q_SLOT void rotateOnce ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    write (dir, "ALL.TXT", "261130_235945 riga di novembre\n", utc (2026, 11, 30, 23, 59, 59));
    auto r = rotate (dir, utc (2026, 12, 1, 0, 0, 1));
    QCOMPARE (r.result, Rotation::Result::Done);
    QCOMPARE (r.target, QStringLiteral ("ALL-2026-11.TXT"));
    QVERIFY (!dir.exists ("ALL.TXT"));
    QCOMPARE (read (dir, "ALL-2026-11.TXT"), QByteArray {"261130_235945 riga di novembre\n"});
    // la prima riga di dicembre crea un ALL.TXT nuovo; un secondo NBMODES che controlla dopo non lo tocca
    write (dir, "ALL.TXT", "261201_000000 riga di dicembre\n");
    r = rotate (dir, utc (2026, 12, 1, 0, 0, 20));
    QCOMPARE (r.result, Rotation::Result::NotNeeded);
    QVERIFY (dir.exists ("ALL.TXT"));
    QVERIFY (!dir.exists ("ALL-2026-11-2.TXT"));
  }

  Q_SLOT void neverOverwrite ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    write (dir, "ALL-2026-11.TXT", "gia' qui\n");
    write (dir, "ALL.TXT", "vecchio\n", utc (2026, 11, 20));
    auto const r = rotate (dir, utc (2026, 12, 2));
    QCOMPARE (r.result, Rotation::Result::Done);
    QCOMPARE (r.target, QStringLiteral ("ALL-2026-11-2.TXT"));
    QCOMPARE (read (dir, "ALL-2026-11.TXT"), QByteArray {"gia' qui\n"});
    QCOMPARE (read (dir, "ALL-2026-11-2.TXT"), QByteArray {"vecchio\n"});
  }

  Q_SLOT void noFileNothing ()
  {
    QTemporaryDir tmp;
    QCOMPARE (rotate (QDir {tmp.path ()}, utc (2026, 12, 1)).result, Rotation::Result::NotNeeded);
  }

  Q_SLOT void otherInstanceHoldsLock ()
  {
    // un altro NBMODES sta rinominando (ha il lucchetto): si lascia stare e si riprova dopo
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    write (dir, "ALL.TXT", "vecchio\n", utc (2026, 11, 20));
    QLockFile other {dir.absoluteFilePath ("ALL.TXT.lock")};
    QVERIFY (other.lock ());
    QCOMPARE (rotate (dir, utc (2026, 12, 1)).result, Rotation::Result::Busy);
    QVERIFY (dir.exists ("ALL.TXT"));
    other.unlock ();
    QCOMPARE (rotate (dir, utc (2026, 12, 1)).result, Rotation::Result::Done);
  }

  // revisione: rinomina rifiutata a mezzanotte (l'altro NBMODES o l'antivirus teneva il file aperto); intanto le righe
  // del mese nuovo hanno portato la data del file a dicembre. La prima riga e' di novembre: si divide lo stesso
  Q_SLOT void refusedThenLater ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    write (dir, "ALL.TXT", "261130_235945 riga di novembre\n261201_000015 riga di dicembre\n", utc (2026, 12, 1, 0, 1));
    auto const r = rotate (dir, utc (2026, 12, 1, 0, 2));
    QCOMPARE (r.result, Rotation::Result::Done);
    QCOMPARE (r.target, QStringLiteral ("ALL-2026-11.TXT"));
  }

  // ALL.TXT aperto da un altro programma (QFile su Windows non concede la cancellazione/rinomina): niente rinomina,
  // niente copia lasciata in giro, il file resta dov'e'; chiuso, la rinomina riesce
  Q_SLOT void openElsewhereNoCopy ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    write (dir, "ALL.TXT", "261130_235945 riga\n", utc (2026, 11, 30));
    {
      QFile other {dir.absoluteFilePath ("ALL.TXT")};
      QVERIFY (other.open (QIODevice::ReadOnly));
      auto const r = rotate (dir, utc (2026, 12, 1));
#if defined (Q_OS_WIN)
      QCOMPARE (r.result, Rotation::Result::Busy);
      QVERIFY (!dir.exists ("ALL-2026-11.TXT"));
      QVERIFY (dir.exists ("ALL.TXT"));
#else
      QCOMPARE (r.result, Rotation::Result::Done);
#endif
    }
    if (dir.exists ("ALL.TXT")) QCOMPARE (rotate (dir, utc (2026, 12, 1)).result, Rotation::Result::Done);
    QCOMPARE (read (dir, "ALL-2026-11.TXT"), QByteArray {"261130_235945 riga\n"});
  }

  Q_SLOT void firstLine ()
  {
    QCOMPARE (firstLineDate ("261130_235945  14.074 Rx FT8"), (QDate {2026, 11, 30}));
    QVERIFY (!firstLineDate ("").isValid ());
    QVERIFY (!firstLineDate ("2026-11-30 riga d'altro tipo").isValid ());
    // file cominciato due mesi fa ma scritto adesso: non e' il caso della rinomina rifiutata (che dura minuti)
    QVERIFY (!monthToClose (utc (2026, 12, 10), QDate {2026, 10, 3}, utc (2026, 12, 10, 13)).isValid ());
    QCOMPARE (monthToClose (utc (2026, 11, 30), QDate {2026, 11, 1}, utc (2026, 12, 1)), (QDate {2026, 11, 30}));
    QVERIFY (!monthToClose (utc (2026, 12, 1, 0, 1), QDate {2026, 12, 1}, utc (2026, 12, 1, 0, 2)).isValid ());
  }

  Q_SLOT void historyInTimeOrder ()
  {
    QTemporaryDir tmp;
    QDir const dir {tmp.path ()};
    for (auto n : {"ALL.TXT", "ALL-2026-11.TXT", "ALL-2026-10.TXT", "2025-ALL.TXT", "2026-12-ALL.TXT",
                   "ALL-2026-11-2.TXT", "ALL_WSPR.TXT", "all_echo.txt", "ALLCALL7.TXT", "NOTE.TXT"})
      write (dir, n, "x\n");
    QStringList names;
    for (auto const& p : historyFiles (dir)) names << QFileInfo {p}.fileName ();
    QCOMPARE (names, (QStringList {"2025-ALL.TXT", "ALL-2026-10.TXT", "ALL-2026-11.TXT", "ALL-2026-11-2.TXT",
                                   "2026-12-ALL.TXT", "ALL.TXT"}));
  }
};

QTEST_GUILESS_MAIN (TestNbmAllTxtFiles)
#include "test_nbm_alltxt_files.moc"
