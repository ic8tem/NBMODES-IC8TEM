// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 487): pulizie all'avvio. Registri verbosi oltre 30 giorni (verbose-archive dal nome,
// verbose-logs dalla data), mai il file in uso; avanzo della 484 (%TEMP%\NBMODES-tardiva): solo i .wav fermi, la
// cartella solo se vuota, niente collegamenti ne' giunzioni, niente rimozioni ricorsive.
#include <QtTest>
#include <QTemporaryDir>
#include <QProcess>
#include "NbmVerboseRest.hpp"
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

  // IC8TEM-Claude (18/12, voce 494, IC8TEM: «al massimo 200 MB»): la scelta pura, dalla copia piu' vecchia
  void tettoScelta ()
  {
    QDateTime const t0 {QDate {2026, 12, 1}, QTime {10, 0}};
    QVector<hk::LogCopy> c {
      {"b", QDate {2026, 12, 3}, t0.addDays (2), 50},
      {"a", QDate {2026, 12, 1}, t0, 40},
      {"c", QDate {}, t0.addDays (5), 30},                       // senza data nel nome: conta l'ultima modifica (6/12)
      {"d", QDate {2026, 12, 3}, t0.addDays (2).addSecs (-60), 20},
    };
    QVERIFY (hk::overCap (c, 10, 200).isEmpty ());                // 150 in tutto: niente
    QVERIFY (hk::overCap (c, 60, 200).isEmpty ());                // 200 esatti: niente
    QCOMPARE (hk::overCap (c, 61, 200), (QVector<int> {1}));      // 201: la piu' vecchia (1/12)
    QCOMPARE (hk::overCap (c, 101, 200), (QVector<int> {1, 3}));  // poi a pari giorno quella modificata prima
    QCOMPARE (hk::overCap (c, 151, 200), (QVector<int> {1, 3, 0}));
    // il file in uso da solo oltre il tetto: via tutte tranne la piu' recente (c, 6/12); lui mai
    QCOMPARE (hk::overCap (c, 500, 200), (QVector<int> {1, 3, 0}));
    QVERIFY (hk::overCap (c, 500, 0).isEmpty ());                 // 0 = nessun limite
    QVERIFY (hk::overCap ({}, 500, 200).isEmpty ());
    QVERIFY (hk::overCap ({c[0]}, 500, 200).isEmpty ());          // una copia sola: e' la piu' recente, resta
    QCOMPARE (hk::kVerboseCapBytes, qint64 {200} * 1024 * 1024);
  }

  // IC8TEM-Claude (18/12, voce 494 punto 3, IC8TEM: «cancella i wav più vecchi e mantiene quelli a 1 giorno»): sotto la
  // soglia di spazio libero, i WAV oltre 24 ore dal piu' vecchio, solo finche' si torna alla soglia
  void discoPienoScelta ()
  {
    QDateTime const now {QDate {2026, 12, 18}, QTime {12, 0}};
    QVector<hk::WavFile> f {
      {"a.wav", now.addDays (-3), 100},
      {"b.wav", now.addDays (-2), 100},
      {"c.wav", now.addSecs (-25 * 3600), 100},
      {"d.wav", now.addSecs (-23 * 3600), 100},     // ultimo giorno: resta sempre
      {"e.wav", now.addSecs (-24 * 3600), 100},     // esattamente 24 ore: resta
      {"f.wav", now.addDays (-5), 100},             // il file in scrittura: mai (anche se fosse vecchio)
      {"g.wav", QDateTime {}, 100},                 // data non letta: mai
    };
    QCOMPARE (hk::kMinFreeBytes, qint64 {500} * 1024 * 1024);
    QVERIFY (hk::lowDiskWavVictims (f, 1000, 1000, now, "f.wav").isEmpty ());              // alla soglia: niente
    QCOMPARE (hk::lowDiskWavVictims (f, 999, 1000, now, "f.wav"), (QVector<int> {0}));    // basta il piu' vecchio
    QCOMPARE (hk::lowDiskWavVictims (f, 850, 1000, now, "f.wav"), (QVector<int> {0, 1}));
    QCOMPARE (hk::lowDiskWavVictims (f, 0, 1000, now, "f.wav"), (QVector<int> {0, 1, 2}));   // non basta: solo i vecchi
    QCOMPARE (hk::lowDiskWavVictims (f, 0, 1000, now), (QVector<int> {5, 0, 1, 2}));        // senza file in uso
    QVERIFY (hk::lowDiskWavVictims (f, -1, 1000, now).isEmpty ());                          // spazio non letto
    QVERIFY (hk::lowDiskWavVictims (f, 0, 0, now).isEmpty ());
    QVERIFY (hk::lowDiskWavVictims (f, 0, 1000, {}).isEmpty ());
    QVERIFY (hk::savedWavName ("251218_104500.wav") && hk::savedWavName ("251218_1045.WAV") && hk::savedWavName ("251218_104500_S.wav"));
    QVERIFY (!hk::savedWavName ("mio.wav") && !hk::savedWavName ("251218-104500.wav") && !hk::savedWavName ("251218_104500.txt"));
    // revisione 18/12: un WAV dell'operatore col nome che comincia come i nostri non si tocca
    QVERIFY (!hk::savedWavName ("251218_1045 IK0ABC.wav") && !hk::savedWavName ("251218_104500 prova.wav") && hk::savedWavName ("251218_104500_12.3s.wav"));
  }

  void discoPienoSuDisco ()
  {
    QTemporaryDir tmp;
    QDir const root {tmp.path ()};
    QVERIFY (root.mkpath ("save/sotto"));
    QString const save = root.absoluteFilePath ("save");
    QDateTime const now = QDateTime::currentDateTime ();
    touch (save + "/251210_120000.wav", QByteArray (100, 'w'), now.addDays (-4));
    touch (save + "/251211_120000_S.wav", QByteArray (100, 'w'), now.addDays (-3));
    touch (save + "/251218_0800.wav", QByteArray (100, 'w'), now.addSecs (-2 * 3600));
    touch (save + "/nota.txt", "t", now.addDays (-9));                       // non e' un WAV
    touch (save + "/mio_qso.wav", "w", now.addDays (-9));       // nome non di NBMODES: mai
    touch (save + "/251201.wav", "w", now.addDays (-9));                   // nome corto: mai
    touch (save + "/sotto/251201_120000.wav", "w", now.addDays (-9));               // sottocartella: mai
    touch (root.absoluteFilePath ("251201_120000.wav"), "w", now.addDays (-9));      // fuori da save: mai
    // spazio sopra la soglia: niente
    auto d = hk::freeDiskFromWavs (save, 1000, now, {}, 1000);
    QVERIFY (!d.low);
    QCOMPARE (d.removed.files, 0);
    // sotto di 50 byte: via solo il piu' vecchio
    d = hk::freeDiskFromWavs (save, 950, now, save + "/251218_0800.wav", 1000);
    QVERIFY (d.low);
    QCOMPARE (d.removed.files, 1);
    QCOMPARE (d.removed.bytes, qint64 {100});
    QCOMPARE (d.recentKept, 1);
    QVERIFY (!QFile::exists (save + "/251210_120000.wav"));
    QVERIFY (QFile::exists (save + "/251211_120000_S.wav"));
    // molto sotto: via tutti i vecchi, l'ultimo giorno resta, il resto non si tocca
    d = hk::freeDiskFromWavs (save, 0, now, {}, 1000);
    QCOMPARE (d.removed.files, 1);
    QVERIFY (!QFile::exists (save + "/251211_120000_S.wav"));
    QVERIFY (QFile::exists (save + "/251218_0800.wav"));
    QVERIFY (QFile::exists (save + "/nota.txt"));
    QVERIFY (QFile::exists (save + "/mio_qso.wav"));
    QVERIFY (QFile::exists (save + "/251201.wav"));
    QVERIFY (QFile::exists (save + "/sotto/251201_120000.wav"));
    QVERIFY (QFile::exists (root.absoluteFilePath ("251201_120000.wav")));
    QCOMPARE (hk::freeDiskFromWavs (root.absoluteFilePath ("nessuna"), 0, now, {}, 1000).removed.files, 0);
  }

  // su disco: oltre 200 MB si tolgono le copie piu' vecchie delle due cartelle, mai il file in uso (che conta nel
  // totale), mai un file che non e' una copia, e la copia piu' recente resta sempre
  void tettoSuDisco ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QVERIFY (data.mkpath ("verbose-archive") && data.mkpath ("verbose-logs"));
    qint64 const mb = 1024 * 1024;
    qint64 const kb = 1024;   // prima parte in KB con un tetto di 200 KB: poco disco; runAtStart col tetto vero
    auto const big = [] (QString const& path, qint64 size, QDateTime const& when) {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      QVERIFY (f.resize (size));
      f.close ();
      QFile g {path};
      QVERIFY (g.open (QIODevice::ReadWrite));
      QVERIFY (g.setFileTime (when, QFileDevice::FileModificationTime));
    };
    QDate const today = QDate::currentDate ();
    QDateTime const now {today, QTime {12, 0}};
    auto const day = [] (QDate d) {return QStringLiteral ("verbose-archive/NBMODES-verbose-%1.log").arg (d.toString (Qt::ISODate));};
    big (data.absoluteFilePath (day (today.addDays (-5))), 60 * kb, now);           // nome del 5 giorni fa: la piu' vecchia
    big (data.absoluteFilePath (day (today.addDays (-2))), 60 * kb, now);
    big (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.3.log"), 60 * kb, now.addDays (-3));
    big (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.log"), 60 * kb, now.addDays (-9));   // nome del file in uso: mai
    big (data.absoluteFilePath ("verbose-archive/altro.log"), 60 * kb, now.addDays (-9));          // non e' una copia
    big (data.absoluteFilePath ("NBMODES-verbose.log"), 50 * kb, now.addDays (-9));               // in uso: conta, resta
    // 50 + 60 + 60 + 60 = 230 KB (tetto 200 KB): via la copia di 5 giorni fa (170), basta
    qint64 total = 0;
    auto r = hk::capVerboseCopies (data, 200 * kb, &total);
    QCOMPARE (total, 230 * kb);
    QCOMPARE (r.files, 1);
    QCOMPARE (r.bytes, 60 * kb);
    QVERIFY (!QFile::exists (data.absoluteFilePath (day (today.addDays (-5)))));
    QVERIFY (QFile::exists (data.absoluteFilePath (day (today.addDays (-2)))));
    QVERIFY (QFile::exists (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.3.log")));
    QVERIFY (QFile::exists (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.log")));
    QVERIFY (QFile::exists (data.absoluteFilePath ("verbose-archive/altro.log")));
    QVERIFY (QFile::exists (data.absoluteFilePath ("NBMODES-verbose.log")));
    // il file in uso cresce a 190 KB: 310 KB, via quella di 3 giorni fa in verbose-logs (250 KB); quella di 2 giorni fa
    // e' la piu' recente e resta anche se si e' ancora oltre (revisione avversaria: mai senza il giorno prima)
    big (data.absoluteFilePath ("NBMODES-verbose.log"), 190 * kb, now);
    qint64 after = 0;
    r = hk::capVerboseCopies (data, 200 * kb, nullptr, &after);
    QCOMPARE (r.files, 1);
    QCOMPARE (after, 250 * kb);
    QVERIFY (!QFile::exists (data.absoluteFilePath ("verbose-logs/NBMODES-verbose.3.log")));
    QVERIFY (QFile::exists (data.absoluteFilePath (day (today.addDays (-2)))));
    QVERIFY (QFile::exists (data.absoluteFilePath ("NBMODES-verbose.log")));
    QCOMPARE (hk::capVerboseCopies (data, 200 * kb).files, 0);
    // runAtStart lo fa a ogni avvio (anche nello stesso giorno) col tetto vero e lo scrive nel registro (QFile::resize:
    // su NTFS lo spazio si riserva davvero, ~212 MB per un attimo in %TEMP%, ma non si scrivono zeri)
    big (data.absoluteFilePath ("NBMODES-verbose.log"), 190 * mb, now);
    big (data.absoluteFilePath (day (today.addDays (-3))), 20 * mb, now);
    big (data.absoluteFilePath (day (today.addDays (-1))), 1 * mb, now);
    // 190 MB + 60 KB + 20 MB + 1 MB: via quella di 3 giorni fa e basta
    auto lines = hk::runAtStart (data, tmp.path () + "/nessuna", now);
    QVERIFY2 (lines.join ('\n').contains ("1 copie piu' vecchie tolte"), qPrintable (lines.join ('\n')));
    QVERIFY (!lines.join ('\n').contains ("ancora"));
    QVERIFY (!QFile::exists (data.absoluteFilePath (day (today.addDays (-3)))));
    big (data.absoluteFilePath (day (today.addDays (-4))), 20 * mb, now);
    lines = hk::runAtStart (data, tmp.path () + "/nessuna", now.addSecs (60));
    QVERIFY2 (lines.join ('\n').contains ("1 copie piu' vecchie tolte"), qPrintable (lines.join ('\n')));
    // il file in uso da solo oltre il tetto: via la copia di 2 giorni fa, resta quella di ieri e il registro lo dice
    big (data.absoluteFilePath ("NBMODES-verbose.log"), 205 * mb, now);
    lines = hk::runAtStart (data, tmp.path () + "/nessuna", now.addSecs (120));
    QVERIFY2 (lines.join ('\n').contains ("1 copie piu' vecchie tolte") && lines.join ('\n').contains ("ancora"),
              qPrintable (lines.join ('\n')));
    QVERIFY (QFile::exists (data.absoluteFilePath (day (today.addDays (-1)))));
    QVERIFY (QFile::exists (data.absoluteFilePath ("NBMODES-verbose.log")));
  }

  // voce 549: registro mai archiviato, sette sere da 60 MB (qui in KB). All'avvio se ne leggono 64, il resto entra in
  // archivio intero; col tetto dei 200 restano gli ultimi 200, senza buchi, e la copia accorciata tiene la sua ora
  void registroEnorme ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    auto const read = [&data] (QString const& name) {
        QFile f {data.absoluteFilePath (name)};
        return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {"(manca)"};
      };
    QByteArray text;
    for (int day = 10; day < 17; ++day)
      for (int i = 0; i < 600; ++i)
        text += "[SYSLOG][2026-12-" + QByteArray::number (day) + " 20:00:00.000000][info] " + QByteArray::number (i).rightJustified (49, '.') + '\n';
    QDateTime const written {QDate {2026, 12, 16}, QTime {23, 0}, Qt::UTC};
    QFile log {data.absoluteFilePath ("NBMODES-verbose.log")};
    QVERIFY (log.open (QIODevice::WriteOnly));
    QCOMPARE (log.write (text), qint64 (text.size ()));
    QVERIFY (log.flush () && log.setFileTime (written, QFileDevice::FileModificationTime));
    log.close ();
    nbm::restVerboseLog (data, {}, {QDate {2026, 12, 17}, QTime {12, 0}, Qt::UTC}, 64 * 1024);
    // un accorciamento interrotto si butta se la copia c'e' ancora; le copie dell'operatore e i pezzi in attesa no
    QString const other {data.absoluteFilePath ("verbose-archive/NBMODES-verbose-2026-12-15.log.")};
    for (char const * end : {"accorciata", "backup", "0.part"}) touch (other + end);
    QVERIFY (data.mkpath ("verbose-logs"));
    QString const oldCopy {data.absoluteFilePath ("verbose-logs/NBMODES-verbose_1.log")};
    touch (oldCopy, "", written);
    touch (hk::shortened (oldCopy));
    qint64 const cap = 200 * 1024;
    qint64 before = 0, after = 0;
    auto const r = hk::capVerboseCopies (data, cap, &before, &after);
    QCOMPARE (before, qint64 (text.size ()));   // l'archiviazione non perde niente
    QCOMPARE (r.files, 1);
    QCOMPARE (r.failed, 0);
    QVERIFY (!QFile::exists (other + "accorciata") && !QFile::exists (hk::shortened (oldCopy)));
    QVERIFY (QFile::exists (other + "backup") && QFile::exists (other + "0.part"));
    QString const whole {"verbose-archive/NBMODES-verbose-2026-12-15-2.log"};
    auto const all = read (whole) + read ("verbose-archive/NBMODES-verbose-2026-12-15.log") + read ("NBMODES-verbose.log");
    QCOMPARE (after, qint64 (all.size ()));
    // un ottavo di margine: al prossimo avvio, con poche righe in piu', non si riscrive niente
    QVERIFY2 (all.size () <= cap - cap / 8 && all.size () > cap - cap / 8 - 200, qPrintable (QString::number (all.size ())));
    QVERIFY (text.endsWith (all));
    QVERIFY (all.startsWith ("[SYSLOG]"));
    QCOMPARE (QFileInfo {data.absoluteFilePath (whole)}.lastModified ().toUTC (), written);
    QCOMPARE (hk::capVerboseCopies (data, cap).files, 0);
    // chiuso a forza fra la cancellazione della copia e la rinomina: quella accorciata e' completa
    auto const kept = read (whole);
    QVERIFY (QFile::rename (data.absoluteFilePath (whole), hk::shortened (data.absoluteFilePath (whole))));
    QCOMPARE (hk::capVerboseCopies (data, cap).files, 0);
    QCOMPARE (read (whole), kept);
#ifdef Q_OS_WIN
    // la cartella cambia ora se dentro nasce un file, anche quando poi si toglie
    auto const folderTime = [&data] {return QFileInfo {data.absoluteFilePath ("verbose-archive")}.lastModified ();};
    // un altro programma la tiene aperta: la rinomina aspetta l'avvio dopo, mai una copia a pezzi col nome buono
    QVERIFY (QFile::rename (data.absoluteFilePath (whole), hk::shortened (data.absoluteFilePath (whole))));
    {
      QFile busy {hk::shortened (data.absoluteFilePath (whole))};
      QVERIFY (busy.open (QIODevice::ReadOnly));
      auto const changed = folderTime ();
      QTest::qSleep (50);
      hk::capVerboseCopies (data, cap);
      QCOMPARE (folderTime (), changed);
      QVERIFY (!QFile::exists (data.absoluteFilePath (whole)));
    }
    hk::capVerboseCopies (data, cap);
    QCOMPARE (read (whole), kept);
    // di sola lettura non si toglie, e non si riscrive nemmeno: la cartella resta com'era
    QFile fixed {data.absoluteFilePath (whole)};
    QVERIFY (fixed.setPermissions (QFile::ReadOwner | QFile::ReadUser));
    auto const changed = folderTime ();
    QTest::qSleep (50);
    auto const skipped = hk::capVerboseCopies (data, cap / 2);
    QCOMPARE (skipped.failed, 1);
    QCOMPARE (folderTime (), changed);
    QCOMPARE (read (whole), kept);
    QVERIFY (fixed.setPermissions (QFile::ReadOwner | QFile::ReadUser | QFile::WriteOwner | QFile::WriteUser));
#endif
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
