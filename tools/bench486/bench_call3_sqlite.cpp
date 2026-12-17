// IC8TEM-Claude (17/12, voce 486, IC8TEM: «se pensi che passare i database in sqlite sia meglio [...] dammi prima delle
// informazioni»): banco di misura per lo studio docs/studio-486-sqlite.md. NON fa parte del programma.
// Confronta, su una COPIA di CALL3.TXT (mai sul file dell'operatore):
//   txt      <call3.txt>                          indice di oggi (Call3Index::load: righe -> hash 64 bit, 16 byte a voce)
//   txtfast  <call3.txt>                          stesso indice e stesso .txt, ma letto sui byte (niente QString per riga)
//   flush    <call3.txt> <n>                     salvataggio di oggi ogni 10 minuti: legge tutto, scrive tutto (QSaveFile)
//   import   <call3.txt> <db>                     prima conversione del .txt in SQLite (tabella WITHOUT ROWID)
//   sql      <db> <journal> <sync>                apertura + prima ricerca + 1000 ricerche + inserimenti, con i pragma dati
//   qtsql    <db>                                 le stesse ricerche con Qt Sql (driver QSQLITE, quello del programma)
//   binsave  <call3.txt> <bin>                    indice binario ordinato accanto al .txt
//   binload  <bin>                                indice binario letto tutto in memoria
//   mmap     <bin>                                indice binario mappato in memoria (si leggono solo le pagine toccate)
//   rawread  <file> <random|seq>                  lettura senza cache di Windows: velocita' del disco (sequenziale o 4 kB a caso)
// Compilazione (MSYS2 UCRT64): vedi tools/bench486/compila.sh
#include <QCoreApplication>
#include <QDateTime>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <sqlite3.h>
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

namespace
{
  char const * const kManual  = "// [LIVETROPOVHF-MANUALI]";
  char const * const kCluster = "// [LIVETROPOVHF-CLUSTER]";
  char const * const kBody    = "// [LIVETROPOVHF-FONTI]";

  // copiate da widgets/NbmG7.cpp, cosi' il costo per riga e' quello vero
  bool valid_grid (QString const& g)
  {
    static QRegularExpression const re {"^[A-R]{2}[0-9]{2}([A-X]{2})?$"};
    return re.match (g).hasMatch ();
  }
  bool split_line (QString const& raw, QString& call, QString& grid)
  {
    auto const line = raw.trimmed ();
    if (line.isEmpty () || line.startsWith ("//") || line.startsWith ("ZZZZ")) return false;
    auto const p = line.split (',');
    if (p.size () < 2) return false;
    call = p[0].trimmed ().toUpper ();
    grid = p[1].trimmed ().toUpper ();
    return !call.isEmpty () && valid_grid (grid);
  }

  struct Entry { quint64 key; char grid[6]; quint8 len; quint8 pinned; };
  static_assert (sizeof (Entry) == 16, "16 byte a voce");

  quint64 hash (QString const& call)
  {
    quint64 h = 1469598103934665603ULL;
    for (auto ch : call) {h ^= quint64 (ch.toUpper ().unicode ()); h *= 1099511628211ULL;}
    return h;
  }

  void mem (char const * tag)
  {
    PROCESS_MEMORY_COUNTERS_EX p {};
    GetProcessMemoryInfo (GetCurrentProcess (), reinterpret_cast<PROCESS_MEMORY_COUNTERS *> (&p), sizeof p);
    std::printf ("MEM %-34s in uso %7.1f MB  impegnata %7.1f MB  picco in uso %7.1f MB\n", tag,
                 p.WorkingSetSize / 1048576.0, p.PrivateUsage / 1048576.0, p.PeakWorkingSetSize / 1048576.0);
  }

  double ms (QElapsedTimer const& t) {return t.nsecsElapsed () / 1e6;}

  // nominativi di prova: 700 presi dal file (sparsi) e 300 inventati (assenti), sempre gli stessi
  QStringList probes (QString const& path)
  {
    QStringList all;
    QFile f {path};
    if (f.open (QIODevice::ReadOnly))
      {
        QString c, g;
        int i = 0;
        while (!f.atEnd ())
          {
            auto const raw = QString::fromLatin1 (f.readLine ());
            if (++i % 1800 == 0 && split_line (raw, c, g)) all << c;
          }
      }
    std::mt19937 rng {486};
    std::shuffle (all.begin (), all.end (), rng);
    while (all.size () > 700) all.removeLast ();
    for (int i = 0; i < 300; ++i) all << QString {"ZX%1QQ"}.arg (i);
    std::shuffle (all.begin (), all.end (), rng);
    return all;
  }

  // ---------------- indice di oggi ----------------
  std::vector<Entry> load_txt (QString const& path, QSet<QString> * placeholders)
  {
    std::vector<Entry> v;
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return v;
    v.reserve (std::max<qint64> (1100000, f.size () / 15));
    QHash<QString, int> counts;
    bool pinned = false;
    QString call, grid;
    while (!f.atEnd ())
      {
        auto const raw = QString::fromLatin1 (f.readLine ());
        auto const t = raw.trimmed ();
        if (t == kManual || t == kCluster) {pinned = true; continue;}
        if (t == kBody) {pinned = false; continue;}
        if (!split_line (raw, call, grid)) continue;
        if (grid.size () == 6) ++counts[grid];
        Entry e {hash (call), {}, quint8 (grid.size ()), quint8 (pinned)};
        std::memcpy (e.grid, grid.toLatin1 ().constData (), std::min<int> (6, grid.size ()));
        v.push_back (e);
      }
    std::stable_sort (v.begin (), v.end (), [] (Entry const& a, Entry const& b) {return a.key < b.key;});
    v.erase (std::unique (v.begin (), v.end (), [] (Entry const& a, Entry const& b) {return a.key == b.key;}), v.end ());
    v.shrink_to_fit ();
    if (placeholders)
      for (auto it = counts.cbegin (); it != counts.cend (); ++it)
        if (it.value () >= 50) placeholders->insert (it.key ());
    return v;
  }

  int lookup (Entry const * b, Entry const * e, QString const& call, QString * grid)
  {
    auto const k = hash (call);
    auto it = std::lower_bound (b, e, k, [] (Entry const& x, quint64 key) {return x.key < key;});
    if (it == e || it->key != k) return 0;
    if (grid) *grid = QString::fromLatin1 (it->grid, it->len);
    return it->len;
  }

  int run_txt (QString const& path)
  {
    auto const pr = probes (path);
    mem ("prima");
    QElapsedTimer t;
    t.start ();
    QSet<QString> ph;
    auto v = load_txt (path, &ph);
    double const tl = ms (t);
    QString g;
    t.restart ();
    lookup (v.data (), v.data () + v.size (), pr[0], &g);
    double const t1 = ms (t);
    t.restart ();
    int hit = 0;
    for (auto const& c : pr) hit += lookup (v.data (), v.data () + v.size (), c, &g) > 0;
    double const tk = ms (t);
    std::printf ("TXT caricamento %.0f ms, %zu voci, %d segnaposto; prima ricerca %.3f ms; 1000 ricerche %.2f ms (%d trovate)\n",
                 tl, v.size (), int (ph.size ()), t1, tk, hit);
    mem ("dopo l'indice");
    return 0;
  }

  // ---------------- stesso .txt, lettura sui byte (niente QString ne' espressione regolare per riga) ----------------
  // Le righe con byte oltre 0x7F passano dalla via di oggi (split_line), cosi' il risultato resta lo stesso.
  bool grid_ok (char const * g, int n)
  {
    if (n != 4 && n != 6) return false;
    if (g[0] < 'A' || g[0] > 'R' || g[1] < 'A' || g[1] > 'R' || g[2] < '0' || g[2] > '9' || g[3] < '0' || g[3] > '9') return false;
    return n == 4 || (g[4] >= 'A' && g[4] <= 'X' && g[5] >= 'A' && g[5] <= 'X');
  }

  std::vector<Entry> load_fast (QString const& path, int * nph)
  {
    std::vector<Entry> v;
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return v;
    QByteArray const all = f.readAll ();   // 21 MB per un momento, poi liberati
    v.reserve (std::max<qint64> (1100000, all.size () / 15));
    std::vector<quint64> grids6;           // locatori a 6 caratteri, per i segnaposto (>= 50 nominativi)
    grids6.reserve (all.size () / 30);
    bool pinned = false;
    char const * p = all.constData ();
    char const * const end = p + all.size ();
    auto up = [] (char c) {return c >= 'a' && c <= 'z' ? char (c - 32) : c;};
    auto sp = [] (char c) {return static_cast<unsigned char> (c) <= ' ';};
    QString qc, qg;
    while (p < end)
      {
        char const * nl = static_cast<char const *> (std::memchr (p, '\n', size_t (end - p)));
        if (!nl) nl = end;
        char const * b = p;
        char const * e = nl;
        p = nl + 1;
        bool ascii = true;
        for (char const * q = b; q < e; ++q) if (static_cast<unsigned char> (*q) >= 0x80) {ascii = false; break;}
        if (!ascii)
          {
            auto const raw = QString::fromLatin1 (b, int (e - b));
            auto const t = raw.trimmed ();
            if (t == kManual || t == kCluster) {pinned = true; continue;}
            if (t == kBody) {pinned = false; continue;}
            if (!split_line (raw, qc, qg)) continue;
            Entry en {hash (qc), {}, quint8 (qg.size ()), quint8 (pinned)};
            std::memcpy (en.grid, qg.toLatin1 ().constData (), std::min<int> (6, qg.size ()));
            v.push_back (en);
            continue;
          }
        while (b < e && sp (*b)) ++b;
        while (e > b && sp (e[-1])) --e;
        if (b == e) continue;
        if (e - b >= 2 && b[0] == '/' && b[1] == '/')
          {
            QByteArray const t {b, int (e - b)};
            if (t == kManual || t == kCluster) pinned = true;
            else if (t == kBody) pinned = false;
            continue;
          }
        if (e - b >= 4 && !std::memcmp (b, "ZZZZ", 4)) continue;
        char const * c1 = static_cast<char const *> (std::memchr (b, ',', size_t (e - b)));
        if (!c1) continue;
        char const * c2 = static_cast<char const *> (std::memchr (c1 + 1, ',', size_t (e - c1 - 1)));
        if (!c2) c2 = e;
        char const * cb = b; char const * ce = c1;
        while (cb < ce && sp (*cb)) ++cb;
        while (ce > cb && sp (ce[-1])) --ce;
        char const * gb = c1 + 1; char const * ge = c2;
        while (gb < ge && sp (*gb)) ++gb;
        while (ge > gb && sp (ge[-1])) --ge;
        if (cb == ce) continue;
        char g[6];
        int const gn = int (ge - gb);
        if (gn != 4 && gn != 6) continue;
        for (int i = 0; i < gn; ++i) g[i] = up (gb[i]);
        if (!grid_ok (g, gn)) continue;
        quint64 h = 1469598103934665603ULL;
        for (char const * q = cb; q < ce; ++q) {h ^= quint64 (static_cast<unsigned char> (up (*q))); h *= 1099511628211ULL;}
        Entry en {h, {}, quint8 (gn), quint8 (pinned)};
        std::memcpy (en.grid, g, size_t (gn));
        v.push_back (en);
        if (gn == 6) {quint64 k = 0; std::memcpy (&k, g, 6); grids6.push_back (k);}
      }
    std::stable_sort (v.begin (), v.end (), [] (Entry const& a, Entry const& b) {return a.key < b.key;});
    v.erase (std::unique (v.begin (), v.end (), [] (Entry const& a, Entry const& b) {return a.key == b.key;}), v.end ());
    v.shrink_to_fit ();
    std::sort (grids6.begin (), grids6.end ());
    int ph = 0;
    for (size_t i = 0; i < grids6.size ();)
      {
        size_t j = i;
        while (j < grids6.size () && grids6[j] == grids6[i]) ++j;
        if (j - i >= 50) ++ph;
        i = j;
      }
    if (nph) *nph = ph;
    return v;
  }

  int run_txtfast (QString const& path)
  {
    auto const pr = probes (path);
    mem ("prima");
    QElapsedTimer t;
    t.start ();
    int ph = 0;
    auto v = load_fast (path, &ph);
    double const tl = ms (t);
    // stesso risultato della via di oggi?
    auto ref = load_txt (path, nullptr);
    bool const same = ref.size () == v.size ()
      && std::equal (v.begin (), v.end (), ref.begin (), [] (Entry const& a, Entry const& b) {return !std::memcmp (&a, &b, sizeof a);});
    QString g;
    t.restart ();
    int hit = 0;
    for (auto const& c : pr) hit += lookup (v.data (), v.data () + v.size (), c, &g) > 0;
    std::printf ("TXTFAST caricamento %.0f ms, %zu voci, %d segnaposto, uguale alla via di oggi: %s; 1000 ricerche %.2f ms (%d trovate)\n",
                 tl, v.size (), ph, same ? "SI" : "NO", ms (t), hit);
    ref = {};
    ref.shrink_to_fit ();
    mem ("dopo l'indice");
    return 0;
  }

  // ---------------- salvataggio di oggi (via veloce: legge tutto, copia, scrive tutto) ----------------
  int run_flush (QString const& path, int n)
  {
    mem ("prima");
    QElapsedTimer t;
    t.start ();
    QByteArray data;
    {
      QFile in {path};
      if (!in.open (QIODevice::ReadOnly)) return 1;
      data = in.readAll ();
    }
    double const tr = ms (t);
    QByteArray out;
    out.reserve (data.size () + n * 24 + 4096);
    out += data;
    for (int i = 0; i < n; ++i) out += QString {"ZY%1QQ,JN70\n"}.arg (i).toLatin1 ();
    mem ("file in memoria (x2)");
    t.restart ();
    QSaveFile sf {path};
    bool const ok = sf.open (QIODevice::WriteOnly) && sf.write (out) == out.size () && sf.commit ();
    double const tw = ms (t);
    std::printf ("FLUSH %s: lettura %.0f ms, scrittura %.0f ms (%.1f MB, %d voci nuove)\n", ok ? "ok" : "ERRORE",
                 tr, tw, out.size () / 1048576.0, n);
    return ok ? 0 : 1;
  }

  // ---------------- SQLite ----------------
  bool exec (sqlite3 * db, char const * sql)
  {
    char * err = nullptr;
    if (sqlite3_exec (db, sql, nullptr, nullptr, &err) != SQLITE_OK)
      {
        std::printf ("SQL ERRORE %s: %s\n", sql, err ? err : "?");
        sqlite3_free (err);
        return false;
      }
    return true;
  }

  int run_import (QString const& path, QString const& dbpath)
  {
    QFile::remove (dbpath);
    mem ("prima");
    QElapsedTimer t;
    t.start ();
    sqlite3 * db = nullptr;
    if (sqlite3_open (dbpath.toUtf8 ().constData (), &db) != SQLITE_OK) return 1;
    // importazione in un file nuovo: senza diario e senza sync (se si spegne il PC si rifa' da capo dal .txt)
    exec (db, "PRAGMA journal_mode=OFF; PRAGMA synchronous=OFF; PRAGMA cache_size=-16000;");
    exec (db, "CREATE TABLE call3 (call TEXT PRIMARY KEY, grid TEXT NOT NULL, pinned INTEGER NOT NULL) WITHOUT ROWID;"
              "CREATE TABLE segnaposto (grid TEXT PRIMARY KEY) WITHOUT ROWID;"
              "CREATE TABLE timbro (size INTEGER, mtime INTEGER);");
    exec (db, "BEGIN");
    sqlite3_stmt * ins = nullptr;
    sqlite3_prepare_v2 (db, "INSERT OR IGNORE INTO call3 VALUES (?1, ?2, ?3)", -1, &ins, nullptr);
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return 1;
    QHash<QString, int> counts;
    bool pinned = false;
    QString call, grid;
    int rows = 0;
    while (!f.atEnd ())
      {
        auto const raw = QString::fromLatin1 (f.readLine ());
        auto const tt = raw.trimmed ();
        if (tt == kManual || tt == kCluster) {pinned = true; continue;}
        if (tt == kBody) {pinned = false; continue;}
        if (!split_line (raw, call, grid)) continue;
        if (grid.size () == 6) ++counts[grid];
        auto const c = call.toLatin1 ();
        auto const g = grid.toLatin1 ();
        sqlite3_bind_text (ins, 1, c.constData (), c.size (), SQLITE_TRANSIENT);
        sqlite3_bind_text (ins, 2, g.constData (), g.size (), SQLITE_TRANSIENT);
        sqlite3_bind_int (ins, 3, pinned);
        sqlite3_step (ins);
        sqlite3_reset (ins);
        ++rows;
      }
    sqlite3_finalize (ins);
    sqlite3_prepare_v2 (db, "INSERT INTO segnaposto VALUES (?1)", -1, &ins, nullptr);
    for (auto it = counts.cbegin (); it != counts.cend (); ++it)
      if (it.value () >= 50)
        {
          auto const g = it.key ().toLatin1 ();
          sqlite3_bind_text (ins, 1, g.constData (), g.size (), SQLITE_TRANSIENT);
          sqlite3_step (ins);
          sqlite3_reset (ins);
        }
    sqlite3_finalize (ins);
    exec (db, "COMMIT");
    mem ("a fine importazione");
    sqlite3_close (db);
    double const ti = ms (t);
    std::printf ("IMPORT %d righe in %.0f ms, file %.1f MB\n", rows, ti, QFileInfo {dbpath}.size () / 1048576.0);
    return 0;
  }

  int run_sql (QString const& dbpath, QString const& call3, QString const& journal, QString const& sync)
  {
    auto const pr = probes (call3);
    mem ("prima");
    QElapsedTimer t;
    t.start ();
    sqlite3 * db = nullptr;
    if (sqlite3_open_v2 (dbpath.toUtf8 ().constData (), &db, SQLITE_OPEN_READWRITE, nullptr) != SQLITE_OK) return 1;
    exec (db, QString {"PRAGMA journal_mode=%1; PRAGMA synchronous=%2;"}.arg (journal, sync).toLatin1 ().constData ());
    sqlite3_stmt * q = nullptr;
    sqlite3_prepare_v2 (db, "SELECT grid, pinned FROM call3 WHERE call = ?1", -1, &q, nullptr);
    double const topen = ms (t);
    auto look = [&] (QString const& c, QString * g) {
      auto const k = c.toUpper ().toLatin1 ();
      sqlite3_bind_text (q, 1, k.constData (), k.size (), SQLITE_TRANSIENT);
      int r = 0;
      if (sqlite3_step (q) == SQLITE_ROW)
        {
          *g = QString::fromLatin1 (reinterpret_cast<char const *> (sqlite3_column_text (q, 0)), sqlite3_column_bytes (q, 0));
          r = g->size ();
        }
      sqlite3_reset (q);
      return r;
    };
    QString g;
    int cur = 0, hi = 0;
    t.restart ();
    look (pr[0], &g);
    double const t1 = ms (t);
    sqlite3_db_status (db, SQLITE_DBSTATUS_CACHE_MISS, &cur, &hi, 1);
    int const miss1 = cur;
    t.restart ();
    int hit = 0;
    for (auto const& c : pr) hit += look (c, &g) > 0;
    double const tk = ms (t);
    sqlite3_db_status (db, SQLITE_DBSTATUS_CACHE_MISS, &cur, &hi, 1);
    std::printf ("SQL[%s,%s] apertura %.2f ms; prima ricerca %.3f ms (%d pagine lette); 1000 ricerche %.2f ms (%d trovate, %d pagine lette)\n",
                 qPrintable (journal), qPrintable (sync), topen, t1, miss1, tk, hit, cur);
    mem ("dopo 1000 ricerche");
    // un inserimento da solo (una transazione) e poi 100 insieme, come il salvataggio dei locatori imparati
    sqlite3_stmt * up = nullptr;
    sqlite3_prepare_v2 (db, "INSERT INTO call3 VALUES (?1, ?2, 0) ON CONFLICT(call) DO UPDATE SET grid = excluded.grid WHERE pinned = 0",
                        -1, &up, nullptr);
    auto put = [&] (QString const& c, char const * grid) {
      auto const k = c.toLatin1 ();
      sqlite3_bind_text (up, 1, k.constData (), k.size (), SQLITE_TRANSIENT);
      sqlite3_bind_text (up, 2, grid, -1, SQLITE_STATIC);
      int const rc = sqlite3_step (up);
      sqlite3_reset (up);
      return rc == SQLITE_DONE;
    };
    std::vector<double> one;
    for (int i = 0; i < 5; ++i)
      {
        t.restart ();
        put (QString {"ZW%1%2Q"}.arg (i).arg (QCoreApplication::applicationPid ()), "JN70");
        one.push_back (ms (t));
      }
    std::sort (one.begin (), one.end ());
    t.restart ();
    exec (db, "BEGIN");
    for (int i = 0; i < 100; ++i) put (QString {"ZV%1P%2"}.arg (i).arg (QCoreApplication::applicationPid ()), "JN70FA");
    exec (db, "COMMIT");
    double const t100 = ms (t);
    std::printf ("SQL[%s,%s] 1 inserimento: mediana %.1f ms (min %.1f, max %.1f); 100 inserimenti in una transazione %.1f ms\n",
                 qPrintable (journal), qPrintable (sync), one[2], one[0], one[4], t100);
    sqlite3_finalize (up);
    sqlite3_finalize (q);
    t.restart ();
    sqlite3_close (db);   // in WAL chiude anche con il checkpoint
    std::printf ("SQL[%s,%s] chiusura %.1f ms\n", qPrintable (journal), qPrintable (sync), ms (t));
    mem ("a fine prova");
    return 0;
  }

  int run_qtsql (QString const& dbpath, QString const& call3)
  {
    auto const pr = probes (call3);
    mem ("prima");
    QElapsedTimer t;
    t.start ();
    auto db = QSqlDatabase::addDatabase ("QSQLITE", "bench486");
    db.setDatabaseName (dbpath);
    if (!db.open ()) {std::printf ("QSQLITE non apre il file\n"); return 1;}
    QSqlQuery q {db};
    q.prepare ("SELECT grid, pinned FROM call3 WHERE call = ?");
    double const topen = ms (t);
    auto look = [&] (QString const& c) {
      q.bindValue (0, c.toUpper ());
      q.exec ();
      return q.next () ? q.value (0).toString ().size () : 0;
    };
    t.restart ();
    look (pr[0]);
    double const t1 = ms (t);
    t.restart ();
    int hit = 0;
    for (auto const& c : pr) hit += look (c) > 0;
    double const tk = ms (t);
    std::printf ("QTSQL (driver %s) apertura %.2f ms; prima ricerca %.3f ms; 1000 ricerche %.2f ms (%d trovate)\n",
                 qPrintable (db.driverName ()), topen, t1, tk, hit);
    mem ("dopo 1000 ricerche");
    return 0;
  }

  // ---------------- indice binario accanto al .txt ----------------
  struct BinHead { char magic[8]; qint64 txtSize; qint64 txtMs; qint64 count; };

  int run_binsave (QString const& path, QString const& bin)
  {
    QElapsedTimer t;
    t.start ();
    auto v = load_txt (path, nullptr);
    double const tl = ms (t);
    t.restart ();
    QFileInfo const fi {path};
    BinHead h {{'N', 'B', 'M', 'C', 'A', 'L', 'L', '1'}, fi.size (), fi.lastModified ().toMSecsSinceEpoch (), qint64 (v.size ())};
    QSaveFile sf {bin};
    bool const ok = sf.open (QIODevice::WriteOnly) && sf.write (reinterpret_cast<char const *> (&h), sizeof h) == sizeof h
      && sf.write (reinterpret_cast<char const *> (v.data ()), qint64 (v.size () * sizeof (Entry))) == qint64 (v.size () * sizeof (Entry))
      && sf.commit ();
    std::printf ("BINSAVE %s: indice dal .txt %.0f ms, scrittura %.0f ms, %.1f MB\n", ok ? "ok" : "ERRORE", tl, ms (t),
                 QFileInfo {bin}.size () / 1048576.0);
    return ok ? 0 : 1;
  }

  int run_binload (QString const& bin, QString const& call3)
  {
    auto const pr = probes (call3);
    mem ("prima");
    QElapsedTimer t;
    t.start ();
    QFile f {bin};
    if (!f.open (QIODevice::ReadOnly)) return 1;
    BinHead h {};
    f.read (reinterpret_cast<char *> (&h), sizeof h);
    std::vector<Entry> v (size_t (h.count));
    f.read (reinterpret_cast<char *> (v.data ()), qint64 (v.size () * sizeof (Entry)));
    double const tl = ms (t);
    QString g;
    t.restart ();
    int hit = 0;
    for (auto const& c : pr) hit += lookup (v.data (), v.data () + v.size (), c, &g) > 0;
    std::printf ("BINLOAD caricamento %.0f ms, %zu voci; 1000 ricerche %.2f ms (%d trovate)\n", tl, v.size (), ms (t), hit);
    mem ("dopo l'indice");
    return 0;
  }

  int run_mmap (QString const& bin, QString const& call3)
  {
    auto const pr = probes (call3);
    mem ("prima");
    QElapsedTimer t;
    t.start ();
    QFile f {bin};
    if (!f.open (QIODevice::ReadOnly)) return 1;
    uchar * p = f.map (0, f.size ());   // MapViewOfFile: le pagine si leggono dal disco solo quando si toccano
    if (!p) return 1;
    auto const * h = reinterpret_cast<BinHead const *> (p);
    auto const * b = reinterpret_cast<Entry const *> (p + sizeof (BinHead));
    auto const * e = b + h->count;
    double const tl = ms (t);
    QString g;
    t.restart ();
    lookup (b, e, pr[0], &g);
    double const t1 = ms (t);
    t.restart ();
    int hit = 0;
    for (auto const& c : pr) hit += lookup (b, e, c, &g) > 0;
    std::printf ("MMAP apertura %.2f ms; prima ricerca %.3f ms; 1000 ricerche %.2f ms (%d trovate)\n", tl, t1, ms (t), hit);
    mem ("dopo 1000 ricerche");
    return 0;
  }

  // ---------------- velocita' del disco senza la cache di Windows ----------------
  int run_rawread (QString const& path, bool random)
  {
    HANDLE hf = CreateFileW (reinterpret_cast<wchar_t const *> (path.utf16 ()), GENERIC_READ, FILE_SHARE_READ, nullptr,
                             OPEN_EXISTING, FILE_FLAG_NO_BUFFERING, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return 1;
    LARGE_INTEGER sz;
    GetFileSizeEx (hf, &sz);
    size_t const blk = random ? 4096 : 1 << 20;
    void * buf = VirtualAlloc (nullptr, blk, MEM_COMMIT, PAGE_READWRITE);
    QElapsedTimer t;
    t.start ();
    qint64 total = 0;
    int n = 0;
    if (random)
      {
        std::mt19937_64 rng {486};
        qint64 const pages = sz.QuadPart / 4096;
        for (n = 0; n < 100; ++n)
          {
            LARGE_INTEGER off;
            off.QuadPart = qint64 (rng () % quint64 (pages)) * 4096;
            SetFilePointerEx (hf, off, nullptr, FILE_BEGIN);
            DWORD got = 0;
            ReadFile (hf, buf, DWORD (blk), &got, nullptr);
            total += got;
          }
        std::printf ("RAWREAD a caso: 100 letture da 4 kB in %.0f ms, %.1f ms ciascuna\n", ms (t), ms (t) / 100);
      }
    else
      {
        DWORD got = 0;
        while (ReadFile (hf, buf, DWORD (blk), &got, nullptr) && got) {total += got; ++n;}
        std::printf ("RAWREAD sequenziale: %.1f MB in %.0f ms, %.0f MB/s\n", total / 1048576.0, ms (t), total / 1048576.0 / (ms (t) / 1000));
      }
    VirtualFree (buf, 0, MEM_RELEASE);
    CloseHandle (hf);
    return 0;
  }
}

int main (int argc, char * argv[])
{
  QCoreApplication app {argc, argv};
  auto const a = app.arguments ();
  if (a.size () < 3) {std::printf ("uso: vedi la testa del sorgente\n"); return 2;}
  auto const& m = a[1];
  if (m == "txt") return run_txt (a[2]);
  if (m == "txtfast") return run_txtfast (a[2]);
  if (m == "flush" && a.size () > 3) return run_flush (a[2], a[3].toInt ());
  if (m == "import" && a.size () > 3) return run_import (a[2], a[3]);
  if (m == "sql" && a.size () > 5) return run_sql (a[2], a[3], a[4], a[5]);
  if (m == "qtsql" && a.size () > 3) return run_qtsql (a[2], a[3]);
  if (m == "binsave" && a.size () > 3) return run_binsave (a[2], a[3]);
  if (m == "binload" && a.size () > 3) return run_binload (a[2], a[3]);
  if (m == "mmap" && a.size () > 3) return run_mmap (a[2], a[3]);
  if (m == "rawread" && a.size () > 3) return run_rawread (a[2], a[3] == "random");
  std::printf ("modo sconosciuto\n");
  return 2;
}
