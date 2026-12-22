// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12): log verboso troncato a N giorni, righe vecchie a riposo per giorno, archivio sfoltito.
// IC8TEM-Claude (22/12, voce 549, IK0LYL, Mac: avvio fermo da 135 s nell'archiviazione): chiusura forzata ed errori del disco
// in ogni punto, registro enorme (se ne legge solo la fine), limite in UTC.
#include <QtTest>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QMutex>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>

#include <atomic>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <random>
#include <vector>

namespace
{
  // Ogni operazione sul disco dell'archiviazione passa da diskOp: la prova sceglie la numero «at» e la fa fallire (una volta,
  // o da li' in poi come un disco pieno), oppure ferma li' tutto come una chiusura forzata
  struct Killed {};
  struct Fault
  {
    enum Mode {None, Once, Forever, Kill, Exit};
    Mode mode {None};
    int at {0};
    int count {0};
  };
  thread_local Fault g_fault;   // le prove con guasto girano in piu' thread (inParallel)

  bool diskOp ()
  {
    int const n = g_fault.count++;
    if (n > 1000000) qFatal ("operazioni sul disco senza fine");
    if (Fault::Forever == g_fault.mode) return n < g_fault.at;
    if (Fault::None == g_fault.mode || n != g_fault.at) return true;
    if (Fault::Kill == g_fault.mode) throw Killed {};
    if (Fault::Exit == g_fault.mode) std::_Exit (77);
    return false;
  }
}
#define NBM_REST_DISK_OP() diskOp ()
#include "widgets/NbmResume.hpp"   // come nella finestra principale: nbm::resume non deve scontrarsi con l'archiviazione
#include "NbmVerboseRest.hpp"

namespace
{
  QString const kLog {"NBMODES-verbose.log"};
  QString const kArchive {"verbose-archive"};
  QString const kDay6 {"verbose-archive/NBMODES-verbose-2026-12-06.log"};

  QDateTime now8 () {return {QDate {2026, 12, 8}, QTime {12, 0}, Qt::UTC};}

  void write (QDir const& data, QString const& name, QByteArray const& text, QIODevice::OpenMode mode = QIODevice::Truncate)
  {
    data.mkpath (kArchive);
    QFile f {data.absoluteFilePath (name)};
    if (!f.open (QIODevice::WriteOnly | mode) || f.write (text) != text.size ()) qFatal ("%s non si scrive", qPrintable (name));
  }

  QByteArray read (QDir const& data, QString const& name)
  {
    QFile f {data.absoluteFilePath (name)};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {"(manca)"};
  }

  QStringList files (QDir const& data)
  {
    QStringList out;
    for (auto const& n : data.entryList (QDir::Files, QDir::Name)) out << n;
    for (auto const& n : QDir {data.absoluteFilePath (kArchive)}.entryList (QDir::Files, QDir::Name)) out << kArchive + '/' + n;
    return out;
  }

  // il registro di prova: due giorni da archiviare (del 6 l'archivio ha gia' qualcosa), righe senza data, righe da tenere
  QByteArrayList const kHad {"[SYSLOG][2026-12-06 08:00:00.000000][info] gia' in archivio\n"};
  QByteArrayList const kLines {
    "[SYSLOG][2026-12-06 16:24:59.161558][info] vecchia 1\n",
    "riga senza data dopo la 1\n",
    "[RIGCTRL][2026-12-07 09:00:00.000000][debug] vecchia 2\r\n",
    "[SYSLOG][2026-12-06 23:59:59.000000][info] vecchia 3, l'orologio e' tornato indietro\n",
    "[SYSLOG][2026-12-07 13:00:00.000000][info] da tenere 1\n",
    "riga senza data da tenere\n",
    "[SYSLOG][2026-12-08 10:00:00.000000][info] da tenere 2\n"};

  // da dove parte una prova: scrive i file e torna le righe che alla fine devono esserci tutte, una volta sola
  using Prepare = QByteArrayList (*) (QDir const&);
  QByteArrayList prepare (QDir const& data)
  {
    write (data, kDay6, kHad.join ());
    write (data, kLog, kLines.join ());
    return kHad + kLines;
  }

  // archivio vuoto: la parte grande e i pezzi vogliono lo stesso nome
  QByteArrayList prepareEmpty (QDir const& data)
  {
    write (data, kLog, kLines.join ());
    return kLines;
  }

  // come lo lascia una 1.12.0 chiusa a forza mentre archiviava: copia nuova incompleta, e in archivio una parte delle righe
  // che sono ancora nel registro
  QByteArrayList prepareStopped (QDir const& data)
  {
    auto const all = prepare (data);
    write (data, kDay6, kLines[0] + kLines[1] + kLines[3].left (30), QIODevice::Append);
    write (data, kLog + ".tmp", kLines[4].left (30));
    return all;
  }

  // 2,5 MB da aggiungere a un giorno che c'e' gia': l'aggiunta si puo' fermare in mezzo, anche a una riga
  QByteArrayList prepareLong (QDir const& data)
  {
    auto all = kHad;
    for (char c = 'a'; c < 'f'; ++c) all << "[SYSLOG][2026-12-06 16:00:00.000000][info] vecchia " + QByteArray (500000, c) + '\n';
    all << kLines.mid (4);
    write (data, kDay6, kHad.join ());
    write (data, kLog, all.mid (1).join ());
    return all;
  }

  // un avvio del programma: archiviazione (con il guasto scelto), poi, se non e' stato ucciso, la sessione scrive una riga
  // nel registro come fa Boost.Log (in coda, e lo crea se manca)
  void start (QDir const& data, Fault::Mode mode, int at, QByteArrayList& expected, qint64 limit)
  {
    static std::atomic<int> session {0};
    g_fault = {mode, at, 0};
    try {nbm::restVerboseLog (data, {}, now8 (), limit);}
    catch (Killed const&) {g_fault = {}; return;}
    g_fault = {};
    expected << "[SYSLOG][2026-12-08 11:00:00.000000][info] sessione " + QByteArray::number (++session) + '\n';
    write (data, kLog, expected.last (), QIODevice::Append);
  }

  // vuoto se ogni riga c'e' una volta sola, nell'ordine giusto dentro il suo file, e non resta nessun file di lavoro
  QString audit (QDir const& data, QByteArrayList const& expected, bool ordered = true)
  {
    QHash<QByteArray, int> index, seen;
    for (int i = 0; i < expected.size (); ++i) index.insert (expected[i], i);
    for (auto const& name : files (data))
      {
        if (!name.endsWith (".log")) return "resta " + name;
        int last = -1;
        auto const text = read (data, name);
        for (int pos = 0; pos < text.size ();)
          {
            int const next = text.indexOf ('\n', pos) + 1;
            auto const line = text.mid (pos, (next ? next : text.size ()) - pos);
            pos += line.size ();
            if (!index.contains (line)) return name + ": riga che non c'era: " + line.left (200);
            if (++seen[line] > 1) return name + ": doppia: " + line.left (200);
            if (ordered && index[line] < last) return name + ": fuori ordine: " + line.left (200);
            last = index[line];
          }
      }
    for (auto const& line : expected) if (!seen.contains (line)) return "persa: " + line.left (200);
    return {};
  }

  // vuoto se nessuna riga e' sparita da tutti i file, compresi quelli di lavoro: si guarda dopo ogni avvio, anche ucciso.
  // «once»: ognuna una volta sola, anche se e' attaccata a un pezzo di un'altra
  QString nothingLost (QDir const& data, QByteArrayList const& expected, bool once = false)
  {
    QByteArray all;
    for (auto const& name : files (data)) all += read (data, name);
    for (auto const& line : expected)
      {
        if (!all.contains (line)) return "sparita: " + line.left (200);
        if (once && all.count (line) > 1) return "doppia: " + line.left (200);
      }
    return {};
  }

  int operations (qint64 limit, Prepare from = prepare)   // quante operazioni sul disco fa un'archiviazione senza guasti
  {
    QTemporaryDir tmp;
    from (QDir {tmp.path ()});
    g_fault = {};
    nbm::restVerboseLog (QDir {tmp.path ()}, {}, now8 (), limit);
    return g_fault.count;
  }

  struct Step {Fault::Mode mode; int at;};

  // gli avvii con guasto, poi avvii normali finche' tutto e' a posto; vuoto se va bene
  QString faults (QVector<Step> const& steps, qint64 limit, Prepare from)
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    auto expected = from (data);
    for (auto const& s : steps)
      {
        start (data, s.mode, s.at, expected, limit);
        auto const lost = nothingLost (data, expected);
        if (!lost.isEmpty ()) return "dopo il guasto, " + lost;
      }
    for (int i = 0; i < 3; ++i) start (data, Fault::None, 0, expected, limit);
    auto const wrong = audit (data, expected);
    if (!wrong.isEmpty ()) return wrong;
    if (read (data, kLog).contains ("vecchia")) return "righe vecchie rimaste nel registro";
    return {};
  }

  // le prove con guasto sono indipendenti, ognuna nella sua cartella, e aspettano quasi solo il disco: quattro alla volta.
  // Torna il primo errore, vuoto se vanno tutte bene
  QString inParallel (int n, std::function<QString (int)> const& one)
  {
    std::atomic<int> next {0};
    QMutex mutex;
    QString wrong;
    std::vector<std::unique_ptr<QThread>> workers;
    for (int w = 0; w < 4; ++w)
      {
        workers.emplace_back (QThread::create ([&] {
            for (int i; (i = next++) < n;)
              {
                auto const what = one (i);
                if (what.isEmpty ()) continue;
                QMutexLocker lock {&mutex};
                if (wrong.isEmpty ()) wrong = what;
                next = n;
              }
          }));
        workers.back ()->start ();
      }
    for (auto const& w : workers) w->wait ();
    return wrong;
  }

  QString describe (QVector<Step> const& steps)
  {
    static char const * const names[] {"niente", "errore una volta", "errore da li' in poi", "chiusura forzata", "uscita"};
    QStringList l;
    for (auto const& s : steps) l << QStringLiteral ("%1 all'operazione %2").arg (names[s.mode]).arg (s.at);
    return l.join (" + ");
  }

  constexpr qint64 kNoLimit {1 << 30};
  constexpr qint64 kBig {300};   // kLines pesa di piu': le prime righe vanno in archivio intere

  struct Start {char const * name; qint64 limit; Prepare from;};
  Start const kStarts[] {
    {"diviso per giorni", kNoLimit, prepare},
    {"registro enorme", kBig, prepare},
    {"dopo una 1.12.0 chiusa a forza", kNoLimit, prepareStopped},
    {"aggiunta lunga", kNoLimit, prepareLong},
    {"registro enorme, archivio vuoto", kBig, prepareEmpty}};
}

class TestNbmVerboseRest : public QObject
{
  Q_OBJECT
private slots:
  void init () {g_fault = {};}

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

  // il limite e' in UTC come le righe del registro, non in ora locale
  void cutoffIsUtc ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    write (data, kLog, "[SYSLOG][2026-12-07 10:59:59.999999][info] vecchia\n[SYSLOG][2026-12-07 11:00:00.000000][info] nuova\n");
    QDateTime const now {QDate {2026, 12, 8}, QTime {13, 0}, Qt::OffsetFromUTC, 7200};   // 11:00 UTC
    QVERIFY (nbm::restVerboseLog (data, {}, now).contains ("1 righe a riposo"));
    QCOMPARE (read (data, kLog), QByteArray {"[SYSLOG][2026-12-07 11:00:00.000000][info] nuova\n"});
  }

  void stamps ()
  {
    auto const stamp = [] (QByteArray const& l) {
        auto const t = nbm::verboseLineStamp (l.constData (), l.size ());
        return t ? QByteArray {t, 19} : QByteArray {};
      };
    QCOMPARE (stamp ("[SYSLOG][2026-12-08 10:00:00.123456][info] x"), QByteArray {"2026-12-08 10:00:00"});
    QCOMPARE (stamp ("[RIGCTRL][2026-12-08 10:00:00.123456][debug] x"), QByteArray {"2026-12-08 10:00:00"});
    QCOMPARE (stamp ("[][2026-12-08 10:00:00.123456][info]"), QByteArray {"2026-12-08 10:00:00"});
    QVERIFY (stamp ("terminal session=1 senza data, ma lunga abbastanza").isEmpty ());
    QVERIFY (stamp ("[SYSLOG][2026-12-08 10:00:0").isEmpty ());
    QVERIFY (stamp ("[SYSLOG][2026/12/08 10:00:00.123456][info] x").isEmpty ());
    QVERIFY (stamp ("[un canale troppo lungo][2026-12-08 10:00:00.1][info]").isEmpty ());
    QVERIFY (stamp ("[SYSLOG senza la seconda parentesi, lunga]").isEmpty ());
    QVERIFY (stamp ("").isEmpty ());
  }

  // ogni operazione sul disco che fallisce, o il programma chiuso a forza li': nessuna riga persa, nessuna doppia
  void anyFault_data ()
  {
    QTest::addColumn<int> ("which");
    for (int i = 0; i < 5; ++i) QTest::newRow (kStarts[i].name) << i;
  }
  void anyFault ()
  {
    QFETCH (int, which);
    auto const& s = kStarts[which];
    int const n = operations (s.limit, s.from);
    QVERIFY (n >= 1);
    qInfo ("%d operazioni sul disco", n);
    Fault::Mode const modes[] {Fault::Once, Fault::Forever, Fault::Kill};
    auto const wrong = inParallel (3 * n, [&] (int i) {
        QVector<Step> const steps {{modes[i / n], i % n}};
        auto const w = faults (steps, s.limit, s.from);
        return w.isEmpty () ? w : describe (steps) + ": " + w;
      });
    QVERIFY2 (wrong.isEmpty (), qPrintable (wrong));
  }

  // due avvii andati male di fila: anche il recupero puo' essere interrotto. Tutte le coppie con NBM_REST_FULL=1
  void anyTwoFaults ()
  {
    bool const full = qEnvironmentVariableIsSet ("NBM_REST_FULL");
    struct Pair {Start from; QVector<Step> steps;};
    std::vector<Pair> pairs;
    int k = 0;
    for (auto const& s : {kStarts[0], kStarts[1], kStarts[2]})
      {
        int const n = operations (s.limit, s.from) + 6;   // il recupero puo' fare qualche operazione in piu'
        for (auto first : {Fault::Once, Fault::Forever, Fault::Kill})
          for (int i = 0; i < n; ++i)
            for (auto second : {Fault::Once, Fault::Forever, Fault::Kill})
              for (int j = 0; j < n; ++j)
                if (full || !(++k % 401)) pairs.push_back ({s, {{first, i}, {second, j}}});
      }
    // un pezzo rimasto fuori dal suo giorno, poi ogni chiusura forzata: intanto quel giorno non deve prenderlo la parte grande
    auto const& s = kStarts[4];
    int const n = operations (s.limit, s.from);
    int waiting = 0;
    for (int i = 0; i < n; ++i)
      {
        QTemporaryDir tmp;
        QDir const data {tmp.path ()};
        auto expected = s.from (data);
        start (data, Fault::Once, i, expected, s.limit);
        if (nbm::verboserest::parts (QDir {data.absoluteFilePath (kArchive)}).isEmpty ()) continue;
        ++waiting;
        for (int j = 0; j < n; ++j) pairs.push_back ({s, {{Fault::Once, i}, {Fault::Kill, j}}});
      }
    QVERIFY (waiting);
    auto const wrong = inParallel (int (pairs.size ()), [&] (int i) {
        auto const& p = pairs[std::size_t (i)];
        auto const w = faults (p.steps, p.from.limit, p.from.from);
        return w.isEmpty () ? w : QString {p.from.name} + ", " + describe (p.steps) + ": " + w;
      });
    QVERIFY2 (wrong.isEmpty (), qPrintable (wrong));
    qInfo ("%d coppie provate", int (pairs.size ()));
  }

  // lo stesso con un processo vero che sparisce senza chiudere niente; insieme, ognuno nella sua cartella
  void realKill ()
  {
    int const n = operations (kBig);
    std::deque<QTemporaryDir> dirs;
    std::deque<QProcess> kills;
    for (int at = 0; at < n; ++at)
      {
        dirs.emplace_back ();
        kills.emplace_back ();
        prepare (QDir {dirs.back ().path ()});
        kills.back ().start (QCoreApplication::applicationFilePath (), {"--rest-and-die", dirs.back ().path (), QString::number (at)});
      }
    for (int at = 0; at < n; ++at)
      {
        auto& p = kills[std::size_t (at)];
        QVERIFY (QProcess::NotRunning == p.state () || p.waitForFinished (60000));
        QCOMPARE (p.exitCode (), 77);
        QDir const data {dirs[std::size_t (at)].path ()};
        auto expected = kHad + kLines;
        for (int i = 0; i < 2; ++i) start (data, Fault::None, 0, expected, kBig);
        auto const wrong = audit (data, expected);
        QVERIFY2 (wrong.isEmpty (), qPrintable (QStringLiteral ("ucciso all'operazione %1: ").arg (at) + wrong));
      }
  }

  // dopo una chiusura forzata gira una versione vecchia, che non conosce i file di lavoro: scrive in un registro suo e
  // aggiunge righe allo stesso giorno d'archivio
  void oldVersionInBetween ()
  {
    for (auto const& s : {kStarts[0], kStarts[1], kStarts[3]})
      {
        auto const wrong = inParallel (operations (s.limit, s.from), [&] (int at) {
            QTemporaryDir tmp;
            QDir const data {tmp.path ()};
            auto expected = s.from (data);
            start (data, Fault::Kill, at, expected, s.limit);
            expected << "[SYSLOG][2026-12-06 23:59:59.500000][info] archiviata dalla versione vecchia\n";
            write (data, kDay6, expected.last (), QIODevice::Append);
            expected << "[SYSLOG][2026-12-08 10:30:00.000000][info] sessione della versione vecchia\n";
            write (data, kLog, expected.last (), QIODevice::Append);
            for (int i = 0; i < 2; ++i) start (data, Fault::None, 0, expected, s.limit);
            // dopo un'aggiunta fermata in mezzo a una riga, quella della versione vecchia resta attaccata al pezzo
            auto w = prepareLong == s.from ? nothingLost (data, expected, true) : audit (data, expected, false);
            if (!nbm::verboserest::parts (QDir {data.absoluteFilePath (kArchive)}).isEmpty ()) w = "resta un .part";
            return w.isEmpty () ? w : QStringLiteral ("%1, ucciso all'operazione %2: ").arg (s.name).arg (at) + w;
          });
        QVERIFY2 (wrong.isEmpty (), qPrintable (wrong));
      }
  }

  // un giorno d'archivio in sola lettura (rimesso da un CD, o fatto con sudo) non ferma l'archiviazione
  void readOnlyDay ()
  {
    for (bool permissions : {true, false})
      {
        QTemporaryDir tmp;
        QDir const data {tmp.path ()};
        QFile day {data.absoluteFilePath (kDay6)};
        QByteArrayList expected;
        if (permissions)
          {
            expected = prepare (data);
            QVERIFY (day.setPermissions (QFile::ReadOwner));
          }
        else   // non si apre per un altro motivo: qui una cartella con quel nome
          {
            expected = kLines;
            write (data, kLog, kLines.join ());
            QVERIFY (data.mkpath (kDay6));
          }
        start (data, Fault::None, 0, expected, kNoLimit);
        QVERIFY (!read (data, kLog).contains ("vecchia"));
        // il giorno dopo altre righe dello stesso giorno
        expected << "[SYSLOG][2026-12-06 17:00:00.000000][info] vecchia 4\n";
        auto const kept = read (data, kLog);
        write (data, kLog, expected.last () + kept);
        start (data, Fault::None, 0, expected, kNoLimit);
        if (permissions) QVERIFY (day.setPermissions (QFile::ReadOwner | QFile::WriteOwner));
        auto const wrong = audit (data, expected);
        QVERIFY2 (wrong.isEmpty (), qPrintable (wrong));
        QVERIFY (!read (data, kLog).contains ("vecchia"));
      }
  }

  // il .tmp di una versione vecchia chiusa a meta': con il registro e' una copia incompleta, senza e' lui il registro
  void leftoverOfOldVersion ()
  {
    for (bool logThere : {true, false})
      {
        QTemporaryDir tmp;
        QDir const data {tmp.path ()};
        if (logThere) prepareStopped (data);
        else
          {
            write (data, kDay6, kHad.join ());
            write (data, kLog + ".tmp", kLines.join ());
          }
        auto expected = kHad + kLines;
        start (data, Fault::None, 0, expected, kNoLimit);
        auto const wrong = audit (data, expected);
        QVERIFY2 (wrong.isEmpty (), qPrintable (wrong));
      }
  }

  // registro enorme: le ultime righe seguono la regola di sempre, le altre entrano in archivio con una rinomina
  void bigLogKeepsItsEnd ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    prepare (data);
    QDateTime const written {QDate {2026, 12, 8}, QTime {10, 0}, Qt::UTC};
    {
      QFile f {data.absoluteFilePath (kLog)};
      QVERIFY (f.open (QIODevice::ReadWrite) && f.setFileTime (written, QFileDevice::FileModificationTime));
    }
    auto const s = nbm::restVerboseLog (data, {}, now8 (), kBig);
    QVERIFY2 (s.contains ("registro grande"), qPrintable (s));
    QString const whole {kArchive + "/NBMODES-verbose-2026-12-06-2.log"};
    QCOMPARE (read (data, whole), kLines.mid (0, 2).join ());
    QCOMPARE (QFileInfo {data.absoluteFilePath (whole)}.lastModified ().toUTC (), written);
    QCOMPARE (read (data, kDay6), kHad[0] + kLines[3]);
    QCOMPARE (read (data, kArchive + "/NBMODES-verbose-2026-12-07.log"), kLines[2]);
    QCOMPARE (read (data, kLog), kLines.mid (4).join ());
    // e se e' tutto dentro il periodo da tenere non si tocca, per quanto grande
    QVERIFY (nbm::restVerboseLog (data, {}, now8 (), 10).isEmpty ());
    QCOMPARE (read (data, kLog), kLines.mid (4).join ());
  }

  // il limite vale per ogni giorno da tenere, al massimo per tre
  void bigLogKeepsAllTheDays ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    auto const log = "[SYSLOG][2026-11-20 10:00:00.000000][info] vecchia\n" + kLines.join ();
    nbm::VerboseOptions week;
    week.keepDays = 7;
    write (data, kLog, log);
    QVERIFY (nbm::restVerboseLog (data, week, now8 (), kBig).contains ("ultimi 7 giorni"));
    QCOMPARE (read (data, kLog), kLines.join ());
    write (data, kLog, log);
    QVERIFY (nbm::restVerboseLog (data, week, now8 (), kBig / 3).contains ("registro grande"));
    QVERIFY (kLines.join ().endsWith (read (data, kLog)));
  }

  // un registro enorme cominciato 40 giorni fa: la regola dei 30 giorni non toglie le righe di due giorni fa. Nemmeno se le
  // ultime prima del taglio hanno la data sbagliata (pila scarica); una data nel futuro non ne fa la copia piu' recente
  void bigLogIsNotPruned ()
  {
    for (char const * clock : {"", "2009-01-01", "2099-01-01"})
      {
        QTemporaryDir tmp;
        QDir const data {tmp.path ()};
        auto lines = QByteArrayList {"[SYSLOG][2026-10-29 10:00:00.000000][info] di 40 giorni fa\n"} + kLines.mid (0, 2);
        if (*clock) lines << QByteArray {"[SYSLOG]["} + clock + " 00:01:00.000000][info] orologio sbagliato\n";
        lines += kLines.mid (2);
        write (data, kLog, lines.join ());
        QVERIFY (nbm::restVerboseLog (data, {}, now8 (), kBig).contains ("registro grande"));
        auto const wrong = audit (data, lines);
        QVERIFY2 (wrong.isEmpty (), qPrintable (clock + (": " + wrong)));
        QVERIFY (!QFile::exists (data.absoluteFilePath (kArchive + "/NBMODES-verbose-2099-01-01.log")));
      }
  }

  // il punto dove una 1.12.0 aveva cominciato ad aggiungere: solo a inizio riga, anche a cavallo dei blocchi letti
  void whereTheOldVersionStarted ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    auto const path = data.absoluteFilePath (kDay6);
    QByteArray const line {"[SYSLOG][2026-12-06 16:24:59.161558][info] questa\n"};
    for (int size : {0, 10, (1 << 20) - 20, 1 << 20, (2 << 20) + 5})
      {
        auto const before = QByteArray (size, 'x') + "\ncoda uguale: " + line;
        write (data, kDay6, before + line + "altro\n");
        QCOMPARE (nbm::verboserest::weightBefore (path, line), qint64 (before.size ()));
        write (data, kDay6, before + "altro\n");
        QCOMPARE (nbm::verboserest::weightBefore (path, line), qint64 (before.size () + 6));
        write (data, kDay6, line + before);
        QCOMPARE (nbm::verboserest::weightBefore (path, line), qint64 (0));
      }
  }

  // inizio rovinato (due MB di zeri dopo un'interruzione di corrente): la prima data si cerca piu' avanti
  void garbageAtTheStart ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QByteArray const zeros = QByteArray (2 << 20, '\0') + '\n';
    write (data, kLog, zeros + kLines.join ());
    QVERIFY (nbm::restVerboseLog (data, {}, now8 ()).contains ("righe a riposo"));
    QVERIFY (read (data, kLog).startsWith (zeros));
    QVERIFY (read (data, kDay6).contains (kLines.first ()));
    QVERIFY (!read (data, kLog).contains (kLines.first ()));
  }

  // registri a caso (giorni in disordine, righe senza data, lunghissime, senza a capo in fondo, a cavallo dei blocchi):
  // stesso risultato di una versione semplice, riga per riga con QDateTime
  void sameAsSimpleVersion ()
  {
    std::mt19937 random {549};
    auto const pick = [&random] (int n) {return int (random () % unsigned (n));};
    auto const timeOf = [] (QByteArray const& line) {
        auto const at = line.startsWith ("[SYSLOG][") ? line.mid (9, 19) : QByteArray {};
        auto t = QDateTime::fromString (QString::fromLatin1 (at), "yyyy-MM-dd HH:mm:ss");
        t.setTimeSpec (Qt::UTC);
        return at.size () == 19 ? t : QDateTime {};
      };
    auto const linesOf = [] (QByteArray const& text) {
        QByteArrayList out;
        for (int pos = 0; pos < text.size (); pos += out.last ().size ())
          {
            int const nl = text.indexOf ('\n', pos);
            out << text.mid (pos, nl < 0 ? -1 : nl + 1 - pos);
          }
        return out;
      };
    auto const cutoff = now8 ().addDays (-1);
    int archived = 0, big = 0;
    for (int round = 0; round < 80; ++round)
      {
        QByteArray log;
        int const lines = round % 10 ? 1 + pick (60) : 12000;
        for (int i = 0; i < lines; ++i)
          {
            QByteArray line;
            if (pick (5))
              line = "[SYSLOG][2026-12-0" + QByteArray::number (4 + pick (5)) + (pick (50) ? " 1" : "x1") + QByteArray::number (pick (10))
                + ":0" + QByteArray::number (pick (10)) + ":00.000000][info] ";
            else if (!pick (20)) line = "[SYSLOG][2026-13-45 10:00:00.000000][info] ";
            line += QByteArray (pick (40), char ('a' + pick (26)));
            if (!pick (40)) line += QByteArray (pick (3000), 'z') + QByteArray (1, '\0');
            if (round % 20 == 1 && !pick (20)) line += QByteArray ((1 << 20) + pick (5000), 'w') + "[SYSLOG][2026-12-04 10:00:00.0]";
            log += line + (pick (30) ? "\n" : "\r\n");
          }
        if (pick (2)) log.chop (1);
        qint64 const limit = pick (2) ? kNoLimit : 1 + pick (log.size ());
        // versione semplice
        QHash<QString, QByteArray> want;
        QDateTime first;
        for (auto const& line : linesOf (log)) if (!first.isValid ()) first = timeOf (line);
        if (!first.isValid () || first >= cutoff) want[kLog] = log;
        else
          {
            ++archived;
            int head = 0;
            if (log.size () > limit)
              {
                ++big;
                head = log.size () - int (limit);
                head += log.mid (head, 1 << 20).indexOf ('\n') + 1;
              }
            want[kLog];
            QString dest = kLog;
            for (auto const& line : linesOf (log.mid (head)))
              {
                auto const t = timeOf (line);
                if (t.isValid ()) dest = t >= cutoff ? kLog : kArchive + "/NBMODES-verbose-" + t.date ().toString (Qt::ISODate) + ".log";
                want[dest] += line;
              }
            if (head)
              {
                QDateTime latest;
                for (auto const& line : linesOf (log.left (head).right (1 << 20)))
                  if (timeOf (line).isValid () && (!latest.isValid () || timeOf (line) > latest)) latest = timeOf (line);
                if (!latest.isValid ()) latest = QDateTime::currentDateTimeUtc ();
                auto name = kArchive + "/NBMODES-verbose-" + latest.date ().toString (Qt::ISODate);
                want[want.contains (name + ".log") ? name + "-2.log" : name + ".log"] = log.left (head);
              }
          }
        QTemporaryDir tmp;
        QDir const data {tmp.path ()};
        write (data, kLog, log);
        nbm::restVerboseLog (data, {}, now8 (), limit);
        QStringList names = want.keys (), got = files (data);
        names.sort ();
        got.sort ();
        QCOMPARE (got, names);
        for (auto const& name : names)
          QVERIFY2 (read (data, name) == want.value (name), qPrintable (QStringLiteral ("giro %1, %2").arg (round).arg (name)));
      }
    qInfo ("%d registri archiviati, %d enormi", archived, big);
    QVERIFY (archived > 30 && big > 10);
  }

  // chi aspetta l'altra istanza guarda i suoi file di lavoro, non quelli fatti dall'operatore
  void workingFiles ()
  {
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QString const log {data.absoluteFilePath (kLog)};
    for (char const * end : {"", ".zip", ".bak", ".1.zip", ".tmp"}) write (data, kLog + end, "x\n");
    QVERIFY (!nbm::verboserest::working (log));
    for (char const * end : {".nuovo", ".12.0.pronto", ".12.0.prima"})
      {
        write (data, kLog + end, "x\n");
        QVERIFY2 (nbm::verboserest::working (log), end);
        QVERIFY (QFile::remove (log + end));
      }
  }

  // 135 s di blocco all'avvio sul Mac: 200.000 righe devono costare meno di quanto costava leggere la data di 100.000
  void normalLogIsQuick ()
  {
    QElapsedTimer t;
    t.start ();
    int valid = 0;
    for (int i = 0; i < 20000; ++i)
      valid += QDateTime::fromString (QStringLiteral ("2026-12-01 10:00:%1").arg (10 + i % 50), QStringLiteral ("yyyy-MM-dd HH:mm:ss")).isValid ();
    QCOMPARE (valid, 20000);
    auto const before = t.nsecsElapsed ();
    QTemporaryDir tmp;
    QDir const data {tmp.path ()};
    QByteArray big;
    for (int i = 0; i < 200000; ++i)
      big += "[RIGCTRL][2026-12-0" + QByteArray::number (1 + i / 40000) + " 10:00:00.000000][debug] rig_get_freq called vfo=VFOA riga di prova\n";
    write (data, kLog, big + kLines.last ());
    t.restart ();
    QVERIFY (nbm::restVerboseLog (data, {}, now8 ()).contains ("200000 righe a riposo"));
    auto const now = t.nsecsElapsed ();
    qInfo ("200.000 righe, %d MB: %.0f ms; prima solo le date %.0f ms", int (big.size () >> 20), now / 1e6, before * 10 / 1e6);
    QVERIFY (now < before * 5);
    QCOMPARE (read (data, kLog), kLines.last ());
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

int main (int argc, char * argv[])
{
  QCoreApplication app {argc, argv};
  if (argc == 4 && !std::strcmp (argv[1], "--rest-and-die"))
    {
      g_fault = {Fault::Exit, std::atoi (argv[3]), 0};
      nbm::restVerboseLog (QDir {app.arguments ().at (2)}, {}, now8 (), kBig);
      return 0;
    }
  TestNbmVerboseRest test;
  return QTest::qExec (&test, argc, argv);
}
#include "test_nbm_verbose_rest.moc"
