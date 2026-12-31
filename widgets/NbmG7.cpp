#include "NbmG7.hpp"
#include "widgets/NbmSafeResult.hpp"   // IC8TEM-Claude (20/12, voce 551)
#include "NbmCall3Pending.hpp"   // voce 492
#include "NbmCall3Files.hpp"     // voce 673
#include "Logger.hpp"
#include "NbmNetLearn.hpp"
#include "NbmLogTally.hpp"
#include "NbmResources.hpp"   // voce 522: nbm::MemoryStep

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QElapsedTimer>   // IC8TEM-Claude (4/12, T1 misura)
#include <QThread>         // voce 487: attesa della scrittura di chiusura
#include <cmath>
#include <string>          // IC8TEM-Claude (4/12, T1 misura)
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>   // voce 492: agganci delle prove (--test-mode)
#include <QTimer>
#include <QMutex>        // voce 487: un salvataggio di CALL3-imparati.txt alla volta
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <cstring>

namespace
{
  char const * const kManual  = "// [LIVETROPOVHF-MANUALI]";
  char const * const kCluster = "// [LIVETROPOVHF-CLUSTER]";
  char const * const kBody    = "// [LIVETROPOVHF-FONTI]";
  char const * const kFixed   = "// [NBMODES-FISSI]";   // voce 492 (seguito): blocco dei locatori fissi (NbmCall3.cpp)
  char const * const kApi    = "https://api.g7vrd.co.uk/v1/locators/by-callsign/";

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

  // IC8TEM-Claude (18/12, voce 492 seguito, sessione generale: «correggilo»; trovato nella prova in --test-mode della 492):
  // segnaposto dei blocchi di CALL3.TXT nella riga gia' senza spazi ai lati. Il CALL3.TXT di serie e quello riscritto
  // dall'aggiornamento quotidiano hanno una spiegazione dopo il segnaposto («// [LIVETROPOVHF-MANUALI] voci inserite a
  // mano: ...») e il blocco // [NBMODES-FISSI]: il confronto esatto non li riconosceva, tutto il file finiva in testa e
  // in fondo si aggiungevano tre blocchi vuoti con le voci imparate (sotto le voci di prima: la prima vince, quindi le
  // stazioni spostate restavano col locatore vecchio). Stessa regola di Call3Updater::merge (startsWith).
  // 0 = riga qualsiasi, 1 a mano, 2 fissi, 3 cluster, 4 fonti
  int block_marker (QString const& t)
  {
    if (!t.startsWith (QLatin1String {"// ["})) return 0;
    if (t.startsWith (kManual)) return 1;
    if (t.startsWith (kFixed)) return 2;
    if (t.startsWith (kCluster)) return 3;
    if (t.startsWith (kBody)) return 4;
    return 0;
  }

  // voce 492 seguito (revisione avversaria): riga del blocco FONTI senza locatore valido ma con un nominativo pulito,
  // come le 56.737 del CALL3.TXT di serie con 8 o 10 caratteri («2E0AJS,IO91WM57,,,»). Call3Index le conta come
  // nominativi conosciuti (fase tardiva, voce 486): si tengono com'erano, al loro posto in ordine; se si impara un
  // locatore per quel nominativo, la riga nuova la sostituisce
  bool bare_line (QString const& t, QString * call)
  {
    if (t.startsWith (QLatin1String {"//"}) || t.startsWith (QLatin1String {"ZZZZ"})) return false;
    int const comma = t.indexOf (',');
    if (comma < 3) return false;
    for (int i = 0; i < comma; ++i)
      {
        auto const ch = t[i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '/')) return false;
      }
    *call = t.left (comma);
    return true;
  }

  // IC8TEM-Claude (17/12, voce 486, IC8TEM: «stanotte»): lettura veloce di CALL3.TXT per Call3Index::load. Il caricamento
  // costava 7 s di CPU col CALL3 di serie (4,2 s nel registro di IK0LYL), quasi tutti in QString, split ed espressione
  // regolare per ognuna delle 1,32 milioni di righe. Qui le righe solo ASCII si guardano sui byte con le stesse regole
  // di split_line (spazi ai lati come QString::trimmed, maiuscole, locatore come valid_grid); quelle con byte oltre 0x7F
  // passano dalla via di prima. Banco tools/bench486: stesso indice voce per voce in 0,4 s
  bool qt_space (char c) {return c == ' ' || (c >= '\t' && c <= '\r');}   // QString::isSpace sui caratteri ASCII
  char ascii_upper (char c) {return c >= 'a' && c <= 'z' ? char (c - 'a' + 'A') : c;}
  // locatore gia' in maiuscolo, regole di valid_grid
  bool grid_bytes_ok (char const * g, int n)
  {
    if (n != 4 && n != 6) return false;
    if (g[0] < 'A' || g[0] > 'R' || g[1] < 'A' || g[1] > 'R' || g[2] < '0' || g[2] > '9' || g[3] < '0' || g[3] > '9') return false;
    return n == 4 || (g[4] >= 'A' && g[4] <= 'X' && g[5] >= 'A' && g[5] <= 'X');
  }
  // come Call3Index::hash sul nominativo in maiuscolo (solo ASCII)
  quint64 call_hash_bytes (char const * b, char const * e)
  {
    quint64 h = 1469598103934665603ULL;
    for (char const * p = b; p < e; ++p) {h ^= quint64 (static_cast<unsigned char> (ascii_upper (*p))); h *= 1099511628211ULL;}
    return h;
  }
  constexpr size_t kPatchRoom = 8192;   // voce 834: 96 kB
  quint64 pack_grid6 (char const * g) {quint64 k = 0; std::memcpy (&k, g, 6); return k;}

  QString pick_value (QJsonValue const& v)
  {
    if (v.isString ())
      {
        auto const s = v.toString ().trimmed ().toUpper ();
        return s.size () == 6 && valid_grid (s) && !s.endsWith ("LL") && !s.endsWith ("MM") ? s : QString {};
      }
    if (v.isArray ())
      {
        for (auto const& e : v.toArray ()) {auto r = pick_value (e); if (!r.isEmpty ()) return r;}
        return {};
      }
    if (v.isObject ())
      {
        auto const o = v.toObject ();
        for (auto const name : {"locator", "grid", "maidenhead", "value"})
          if (o.contains (name)) {auto r = pick_value (o.value (name)); if (!r.isEmpty ()) return r;}
        for (auto it = o.begin (); it != o.end (); ++it) {auto r = pick_value (it.value ()); if (!r.isEmpty ()) return r;}
      }
    return {};
  }

  // IC8TEM-Claude T1 (4/12): ogni 10 minuti applyLearned caricava tutto CALL3.TXT (296k righe) in una QString,
  // una split() e una QMap (picco di 60-90 MB) e poi flush() rileggeva tutto il file per l'indice (altri 17,6 MB
  // riservati mentre il vecchio indice era ancora vivo). Ora, se CALL3.TXT e' gia' nella forma che applyLearned
  // scrive (sempre, dopo la prima scrittura o dopo l'aggiornamento quotidiano), si copia riga per riga inserendo
  // o cambiando solo le voci imparate: il file scritto e' identico byte per byte a quello della via vecchia,
  // il picco scende a circa due volte la dimensione del file (2 x 4,8 MB) e l'indice si aggiorna solo nelle voci
  // cambiate. Se il file non e' in quella forma si usa la via vecchia, invariata.
  struct FlushResult
  {
    int n {-1};                                         // come applyLearned: -1 errore, 0 niente, >0 voci entrate
    bool patchable {false};                             // vero: basta Call3Index::patch, niente rilettura
    std::vector<std::pair<QString, QString>> changes;   // nominativo e locatore, come li leggerebbe Call3Index::load
    QHash<QString, int> gridCounts;                     // locatori a 6 caratteri toccati -> nuovo conteggio
    // IC8TEM-Claude (4/12, T1 misura): per la riga "T1 CALL3" del log verboso
    bool t1Fast {false};                                // via veloce (riga per riga) o via completa (vecchia)
    int t1Lines {0};                                    // righe di CALL3.TXT lette
    qint64 t1Bytes {0};                                 // dimensione del file letto
    qint64 t1Ms {0};                                    // durata di lettura, modifica e scrittura
    QString t1Why;                                      // perche' la via completa (motivo del -2)
    QString t1IndexWhy;                                 // perche' l'indice si rilegge da capo
    // IC8TEM-Claude (16/12, voce 419): dimensione e ora del file letto (pre) e di quello appena scritto, prese nel
    // thread. La correzione sul posto vale solo se l'indice era fatto proprio dal file letto (pre uguale al suo
    // timbro: niente modifiche a mano o di «Aggiungi» in mezzo); allora l'indice prende il timbro del file scritto
    qint64 preSize {-2};
    qint64 preMs {-2};
    qint64 stampSize {-2};
    qint64 stampMs {-2};
  };

  bool save_call3 (QString const& path, QByteArray const& out)
  {
    QFile::setPermissions (path, QFile::permissions (path) | QFileDevice::WriteOwner);
    QSaveFile sf {path};
    return sf.open (QIODevice::WriteOnly) && sf.write (out) == out.size () && sf.commit ();
  }

  // IC8TEM-Claude (30/12, voce 834, IC8TEM: «ottimizzazione cpu gpu ram»): il file nuovo e' fatto dei tratti del file letto
  // rimasti uguali piu' le poche righe nuove. Non si tiene una seconda copia da 20 MB: si scrivono i tratti
  struct Pieces
  {
    struct Run {qint64 off; qint64 len; bool added;};
    std::vector<Run> runs;
    QByteArray added;                      // righe nuove, una dopo l'altra
    // tratto [off, off + len) del file letto, uguale nel file nuovo
    void keep (qint64 off, qint64 len)
    {
      if (len <= 0) return;
      if (!runs.empty () && !runs.back ().added && runs.back ().off + runs.back ().len == off) runs.back ().len += len;
      else runs.push_back ({off, len, false});
    }
    void put (QString const& s)
    {
      auto const from = added.size ();
      added += s.toLatin1 ();
      added += '\n';
      runs.push_back ({from, added.size () - from, true});
    }
  };

  bool save_pieces (QString const& path, QByteArray const& data, Pieces const& out)
  {
    QFile::setPermissions (path, QFile::permissions (path) | QFileDevice::WriteOwner);
    QSaveFile sf {path};
    if (!sf.open (QIODevice::WriteOnly)) return false;
    for (auto const& r : out.runs)
      if (sf.write ((r.added ? out.added : data).constData () + r.off, r.len) != r.len) return false;   // senza commit resta il file di prima
    return sf.commit ();
  }

  // voce 834: riga del blocco FONTI che si riconosce dai byte, senza QString: «NOMINATIVO,LOCATORE,,,» gia' pulita, oppure
  // bare_line con un secondo campo lungo ne' 4 ne' 6. Lunghezza del nominativo, o 0: decide la via di prima
  int plain_line (char const * b, char const * e)
  {
    auto const n = e - b;
    if (n < 4 || (b[0] == '/' && b[1] == '/') || !std::memcmp (b, "ZZZZ", 4)) return 0;
    char const * p = b;
    while (p < e && ((*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '/')) ++p;
    if (p == b || p == e || *p != ',') return 0;
    int const len = int (p - b);
    char const * const g = ++p;
    while (p < e && *p != ',') if (*p <= ' ' || *p++ >= 0x7F) return 0;   // char con segno: oltre 0x7F e' negativo
    int const gn = int (p - g);
    if (gn == 4 || gn == 6) return e - p == 3 && p[1] == ',' && p[2] == ',' && grid_bytes_ok (g, gn) ? len : 0;
    if (len < 3) return 0;
    for (; p < e; ++p) if (*p <= ' ' || *p >= 0x7F) return 0;
    return len;
  }

  int compare_calls (char const * a, int na, char const * b, int nb)
  {
    int const c = std::memcmp (a, b, size_t (std::min (na, nb)));
    return c ? c : na - nb;
  }

  // IC8TEM-Claude T1 (4/12): via veloce. Restituisce -2 se 'data' non e' esattamente quello che la via vecchia
  // riscriverebbe senza voci imparate (testa, marcatori in ordine e una volta sola: voce 492 seguito, righe gia' pulite, blocco FONTI in ordine di QMap
  // senza doppioni ne' nominativi a mano/cluster, nessun \r, ultima riga chiusa da \n): solo allora l'uscita della
  // via vecchia e' il file stesso con le voci imparate inserite o cambiate al loro posto, ed e' quello che si scrive qui.
  int apply_fast (QByteArray const& data, QHash<QString, QString> const& learned, Pieces& out, FlushResult& fr)
  {
    // IC8TEM-Claude (4/12, T1 misura): -2 con il motivo, per la riga "T1 CALL3" del log verboso
    auto slow = [&fr] (char const * why) {fr.t1Why = QString::fromLatin1 (why); return -2;};
    if (data.isEmpty () || !data.endsWith ('\n') || data.contains ('\r')) return slow ("CR, file vuoto o ultima riga senza a capo");
    QStringList keys = learned.keys ();
    std::sort (keys.begin (), keys.end ());        // stesso ordine della QMap della via vecchia
    int ki = 0;
    int n = 0;
    bool patchable = true;
    QSet<QString> pinned;
    std::vector<std::pair<QString, QString>> changes;
    QHash<QString, int> delta;                     // variazione del conteggio dei locatori a 6 caratteri
    // voce 834: quasi tutte le righe del blocco FONTI non cambiano: si riconoscono dai byte e restano dove sono. Prima ognuna
    // delle 1,27 milioni passava da QString, split ed espressione regolare: 2,5-3,1 s sull'i7 ogni ora
    std::vector<QByteArray> keyBytes;              // come keys
    std::vector<QByteArray> pinnedBytes;           // come pinned, in ordine (dal segnaposto FONTI in poi e' completo)
    bool plain = true;
    for (auto const& k : keys)
      {
        for (auto const ch : k) if (ch.unicode () >= 0x80) plain = false;   // l'ordine dei byte non varrebbe: via di prima
        keyBytes.push_back (k.toLatin1 ());
      }
    size_t pi = 0;
    int prevAt = 0, prevLen = 0;                   // ultimo nominativo del blocco FONTI visto dai byte
    // voce del blocco FONTI che entra o cambia: stessa riga della via vecchia, annotata per l'indice
    auto change = [&] (QString const& key, QString const& oldGrid, QString const& value) {
        QString const text = key + ',' + value + ",,,";
        out.put (text);
        ++n;
        QString c, g;
        if (!split_line (text, c, g) || c != key) {patchable = false; fr.t1IndexWhy = "voce imparata non rileggibile"; return;}
        changes.emplace_back (c, g);
        if (oldGrid.size () == 6) --delta[oldGrid];
        if (g.size () == 6) ++delta[g];
      };
    // nominativi imparati assenti dal blocco FONTI e che vengono prima di 'upTo' (tutti se nullptr): entrano
    auto insertBefore = [&] (QString const * upTo) {
        for (; ki < keys.size () && (!upTo || keys[ki] < *upTo); ++ki)
          {
            QString const& k = keys[ki];
            if (pinned.contains (k)) continue;
            QString const v = learned.value (k);
            change (k, QString {}, v.startsWith ('!') ? v.mid (1) : v);
          }
      };
    // voce 492 seguito: 0 testa, 1 a mano, 2 fissi (facoltativo, come lo scrive l'aggiornamento quotidiano), 3 cluster,
    // 4 fonti; i segnaposto con la spiegazione dopo valgono e restano come sono
    int where = 0;
    QString prev, call, grid;
    int pos = 0;
    while (pos < data.size ())
      {
        int const nl = data.indexOf ('\n', pos);   // c'e' sempre: il file finisce con \n
        int const at = pos;
        auto const same = [&] {out.keep (at, nl + 1 - at);};
        if (where == 4 && plain)
          if (int const len = plain_line (data.constData () + at, data.constData () + nl))
            {
              char const * const c = data.constData () + at;
              while (pi < pinnedBytes.size () && compare_calls (pinnedBytes[pi].constData (), pinnedBytes[pi].size (), c, len) < 0) ++pi;
              // in ordine, non fissato e prima del prossimo nominativo imparato: la riga resta com'e'
              if ((!prevLen || compare_calls (data.constData () + prevAt, prevLen, c, len) < 0)
                  && (pi == pinnedBytes.size () || compare_calls (pinnedBytes[pi].constData (), pinnedBytes[pi].size (), c, len))
                  && (ki == keys.size () || compare_calls (c, len, keyBytes[size_t (ki)].constData (), keyBytes[size_t (ki)].size ()) < 0))
                {
                  prevAt = at;
                  prevLen = len;
                  same ();
                  pos = nl + 1;
                  continue;
                }
            }
        // via di prima, riga per riga: il nominativo precedente puo' averlo visto la via dei byte
        if (prevLen) {prev = QString::fromLatin1 (data.constData () + prevAt, prevLen); prevLen = 0;}
        QString const raw = QString::fromLatin1 (data.constData () + pos, nl - pos);
        pos = nl + 1;
        QString const t = raw.trimmed ();
        int const m = block_marker (t);
        if (m)
          {
            // ognuno una volta sola e in ordine (un blocco doppio in fondo, file di prima della correzione: via completa)
            if (!(m == where + 1 || (m == 3 && where == 1)) || raw != t) return slow ("marcatori fuori ordine, doppi o con spazi");
            where = m;
            if (m == 4)
              {
                for (auto const& c : pinned)
                  if (std::all_of (c.cbegin (), c.cend (), [] (QChar ch) {return ch.unicode () < 0x80;})) pinnedBytes.push_back (c.toLatin1 ());
                std::sort (pinnedBytes.begin (), pinnedBytes.end (), [] (QByteArray const& a, QByteArray const& b) {
                    return compare_calls (a.constData (), a.size (), b.constData (), b.size ()) < 0;});
              }
            same ();
            continue;
          }
        if (t.isEmpty ()) return slow ("riga vuota");   // la via vecchia toglie le righe vuote
        if (where == 0)
          {
            // una riga valida in testa entra nell'indice di load: allora si rilegge tutto, come prima
            if (split_line (raw, call, grid)) {patchable = false; fr.t1IndexWhy = "riga valida prima dei marcatori";}   // IC8TEM-Claude (4/12, T1 misura): motivo
            same ();
            continue;
          }
        if (!split_line (raw, call, grid))
          {
            // voce 492 seguito: riga del blocco FONTI senza locatore valido (bare_line), tenuta come la via completa
            if (where != 4 || raw != t || !bare_line (t, &call)) return slow ("riga non valida dopo i marcatori");
            if (pinned.contains (call) || (!prev.isEmpty () && !(prev < call))) return slow ("blocco FONTI non ordinato o doppione");
            prev = call; prevAt = at; prevLen = call.size ();   // voce 834: la riga comincia col nominativo
            insertBefore (&call);
            if (ki < keys.size () && keys[ki] == call)
              {
                QString const v = learned.value (keys[ki++]);
                change (call, QString {}, v.startsWith ('!') ? v.mid (1) : v);   // locatore imparato al posto della riga
              }
            else same ();
            continue;
          }
        if (where != 4)
          {
            if (raw != t) return slow ("riga a mano o cluster con spazi");
            pinned << call;
            same ();
            continue;
          }
        if (pinned.contains (call) || (!prev.isEmpty () && !(prev < call)) || raw != call + ',' + grid + ",,,") return slow ("blocco FONTI non ordinato, doppione o riga non pulita");
        prev = call; prevAt = at; prevLen = call.size ();   // voce 834: la riga comincia col nominativo
        insertBefore (&call);
        if (ki < keys.size () && keys[ki] == call)
          {
            QString const v = learned.value (keys[ki++]);
            if (v.startsWith ('!')) change (call, grid, v.mid (1));   // stazione spostata: si sostituisce
            else if (grid.size () == 4 && v.startsWith (grid)) change (call, grid, v);
            else same ();
          }
        else same ();
      }
    if (where != 4) return slow ("manca il blocco FONTI");
    insertBefore (nullptr);
    fr.patchable = patchable;
    fr.changes = std::move (changes);
    fr.gridCounts = delta;
    return n;
  }

  // IC8TEM-Claude T1 (4/12): somma a 'counts' (che contiene la variazione) quante righe del vecchio file hanno
  // quel locatore, contate come Call3Index::load (split_line su ogni riga): il risultato e' il conteggio nel file nuovo
  void count_grids (QByteArray const& data, QHash<QString, int>& counts)
  {
    QString call, grid;
    // voce 834: il locatore si guarda prima sui byte; passa dalla QString solo chi e' fra quelli cercati (pochi)
    QSet<quint64> wanted;
    for (auto it = counts.cbegin (); it != counts.cend (); ++it) wanted.insert (pack_grid6 (it.key ().toLatin1 ().constData ()));
    char const * const d = data.constData ();
    int pos = 0;
    while (pos < data.size ())
      {
        auto const find = [d] (char ch, int from, int to) {
            auto const p = static_cast<char const *> (std::memchr (d + from, ch, size_t (to - from)));
            return p ? int (p - d) : -1;
          };
        int nl = find ('\n', pos, data.size ());
        if (nl < 0) nl = data.size ();
        int const c = find (',', pos, nl);
        if (c >= 0)
          {
            int e = find (',', c + 1, nl);
            if (e < 0) e = nl;
            char const * gb = d + c + 1;
            char const * ge = d + e;
            if (std::all_of (gb, ge, [] (char ch) {return static_cast<unsigned char> (ch) < 0x80;}))
              {
                while (gb < ge && qt_space (*gb)) ++gb;
                while (ge > gb && qt_space (ge[-1])) --ge;
                char g[6];
                if (ge - gb == 6) for (int i = 0; i < 6; ++i) g[i] = ascii_upper (gb[i]);
                if (ge - gb != 6 || !wanted.contains (pack_grid6 (g))) {pos = nl + 1; continue;}
              }
            auto const f = QString::fromLatin1 (data.constData () + c + 1, e - c - 1).trimmed ().toUpper ();
            auto const it = counts.find (f);
            if (it != counts.end () && split_line (QString::fromLatin1 (data.constData () + pos, nl - pos), call, grid)
                && grid == f)
              ++it.value ();
          }
        pos = nl + 1;
      }
  }

  // IC8TEM-Claude T1 (4/12): corpo di G7Locator::applyLearned; con 'r' riempie anche cosa serve a Call3Index::patch
  int apply_learned (QString const& path, QHash<QString, QString> const& learned, FlushResult * r)
  {
    QByteArray data;
    qint64 preSize {-2}, preMs {-2};   // IC8TEM-Claude (16/12, voce 419)
    {
      QFile in {path};
      if (!in.open (QIODevice::ReadOnly)) return -1;
      nbm::Call3Index::fileStamp (path, &preSize, &preMs);
      data = in.readAll ();
      if (data.size () < in.size ()) return -1;   // voce 673: letto solo in parte, non si riscrive
    }
    {
      FlushResult fr;
      Pieces out;
      int const n = apply_fast (data, learned, out, fr);
      if (r)
        {
          // IC8TEM-Claude (4/12, T1 misura): dati per la riga "T1 CALL3" (una passata sul file, ogni 10 minuti)
          fr.t1Fast = n >= 0;
          fr.t1Lines = data.count ('\n');
          fr.t1Bytes = data.size ();
          if (n <= 0)
            {
              r->t1Fast = fr.t1Fast;
              r->t1Lines = fr.t1Lines;
              r->t1Bytes = fr.t1Bytes;
              r->t1Why = fr.t1Why;
            }
        }
      if (n == 0) return 0;
      if (n > 0)
        {
          if (!save_pieces (path, data, out)) return -1;
          if (r)
            {
              if (fr.patchable && !fr.gridCounts.isEmpty ()) count_grids (data, fr.gridCounts);
              fr.n = n;
              *r = std::move (fr);
              r->preSize = preSize;   // IC8TEM-Claude (16/12, voce 419)
              r->preMs = preMs;
              nbm::Call3Index::fileStamp (path, &r->stampSize, &r->stampMs);
            }
          return n;
        }
    }
    // via vecchia (file non nella forma attesa); dal 18/12 legge i segnaposto come Call3Updater::merge (voce 492 seguito)
    nbm::MemoryStep memory {"via completa di CALL3"};   // IC8TEM-Claude (22/12, voce 522, log di IW2DNI del 19/12: +245 MB)
    int rows = 0;
    auto const text = QString::fromLatin1 (data);
    data = QByteArray {};
    // voce 492 seguito: blocchi riconosciuti anche col testo dopo il segnaposto (block_marker), blocco dei locatori fissi
    // tenuto al suo posto, segnaposto riscritti come erano. Un file gia' sporcato dalla via di prima (tutto in testa e in
    // fondo i tre segnaposto nudi con le voci imparate) si ripulisce: i blocchi doppi spariscono e le voci del blocco FONTI
    // ripetuto, che sono i locatori imparati scritti allora, valgono sopra quelle di prima (le voci fisse, a mano e del
    // cluster restano sopra tutto, come sempre). Nessun nominativo si perde
    QStringList head, manual, fixed, cluster;
    QMap<QString, QString> body;          // ordinato come in LIVETROPOVHF
    QMap<QString, QString> bare;          // voce 492 seguito: nominativo -> riga senza locatore valido (bare_line)
    QSet<QString> pinned;
    bool const marked = text.contains (kManual) || text.contains (kBody);
    enum {Head, Manual, Fixed, Cluster, Body} where = marked ? Head : Body;
    QString mark[5] {QString {}, kManual, QString {}, kCluster, kBody};   // segnaposto come erano nel file
    bool seen[5] {};
    bool bodyAgain = false;               // blocco FONTI ripetuto: file sporcato dalla via di prima
    QString call, grid;
    for (auto raw : text.split ('\n'))
      {
        if (!(++rows & 0xffff)) memory.sample ();   // ogni 65536 righe: il testo diviso in righe sparisce a fine ciclo
        if (raw.endsWith ('\r')) raw.chop (1);
        auto const t = raw.trimmed ();
        if (int const m = block_marker (t))
          {
            if (!seen[m]) {seen[m] = true; mark[m] = t;}
            else if (m == Body) bodyAgain = true;
            where = static_cast<decltype (where)> (m);
            continue;
          }
        if (where == Head) {if (!t.isEmpty ()) head << raw; continue;}
        if (!split_line (raw, call, grid))
          {
            // voce 492 seguito (revisione avversaria): riga del blocco FONTI senza locatore valido, tenuta (bare_line)
            if (where == Body && bare_line (t, &call) && !pinned.contains (call) && (bodyAgain || !bare.contains (call)))
              bare.insert (call, t);
            continue;
          }
        if (where == Manual) {manual << t; pinned << call;}
        else if (where == Fixed) {fixed << t; pinned << call;}
        else if (where == Cluster) {cluster << t; pinned << call;}
        else if (!pinned.contains (call) && (bodyAgain || !body.contains (call))) body.insert (call, grid);
      }
    // voce 492 seguito (revisione avversaria): un nominativo fissato (a mano, fisso, cluster) non resta anche fra le fonti,
    // neanche se il suo blocco veniva dopo (blocco aggiunto in fondo): come Call3Updater::merge
    for (auto const& c : pinned) {body.remove (c); bare.remove (c);}
    if (!marked)
      head = QStringList {"// CALL3.TXT di NBMODES-IC8TEM (stesso formato e stesse regole di LIVETROPOVHF)", "//"};
    // un file sporcato si ripulisce alla prima scrittura con qualcosa di nuovo (o all'aggiornamento quotidiano, che lo
    // rilegge con le stesse regole): con 0 voci cambiate il file resta com'e', come sempre
    int n = 0;
    for (auto it = learned.cbegin (); it != learned.cend (); ++it)
      {
        if (pinned.contains (it.key ())) continue;
        if (it.value ().startsWith ('!'))   // 1/12: stazione spostata, confermata in aria: si sostituisce
          {
            body.insert (it.key (), it.value ().mid (1));
            ++n;
            continue;
          }
        auto b = body.find (it.key ());
        if (b == body.end ()) {body.insert (it.key (), it.value ()); ++n;}
        else if (b.value ().size () == 4 && it.value ().startsWith (b.value ())) {b.value () = it.value (); ++n;}
      }
    if (!n) return 0;
    QByteArray out;
    out.reserve (body.size () * 16 + 4096);
    auto line = [&out] (QString const& s) {out += s.toLatin1 (); out += '\n';};
    for (auto const& h : head) line (h);
    line (mark[Manual]);
    for (auto const& l : manual) line (l);
    if (seen[Fixed])   // voce 492 seguito: solo se il file l'aveva (come lo scrive l'aggiornamento quotidiano)
      {
        line (mark[Fixed]);
        for (auto const& l : fixed) line (l);
      }
    line (mark[Cluster]);
    for (auto const& l : cluster) line (l);
    line (mark[Body]);
    // voce 492 seguito: voci e righe senza locatore valido insieme, in ordine di nominativo; la voce vince sulla riga
    auto b = bare.cbegin ();
    for (auto it = body.cbegin (); it != body.cend (); ++it)
      {
        for (; b != bare.cend () && b.key () < it.key (); ++b) line (b.value ());
        if (b != bare.cend () && b.key () == it.key ()) ++b;
        line (it.key () + ',' + it.value () + ",,,");
      }
    for (; b != bare.cend (); ++b) line (b.value ());
    memory.sample ();
    if (!save_call3 (path, out)) return -1;
    return n;
  }
}

namespace nbm
{
  // IC8TEM-Claude (5/12, C15): pesi a mano del 1/12 (punto di partenza e richiamo) e limiti di ogni peso.
  // Provati sui registri veri del 2-5/12 (282 casi, 217 cambi; 87 cambi confermati dalle decodifiche dopo,
  // nessuno smentito con certezza): i pesi a mano reggono; l'addestramento in linea simulato sugli stessi casi
  // resta vicino ai pesi a mano e non aggiunge cambi sbagliati. In observe() i pesi imparati possono solo
  // rendere la decisione piu' severa (deve dire si' anche il neurone a mano). I limiti sono asimmetrici:
  // le incerte non possono mai pesare meno di -2.5, la soglia (primo peso) non scende sotto -3.3.
  double const LocatorNeuron::prior[LocatorNeuron::kN] {-3.5, 1.1, 0.8, -2.5, 1.5, 0.4};
  namespace
  {
    double const kLo[LocatorNeuron::kN] {-5.0, 0.8, 0.5, -5.0, 0.5, 0.0};
    // IC8TEM-Claude (5/12, C15, revisione): col peso piu' corrivo 2 periodi in 2 minuti restano sotto 0.85
    // (-3.3 + 2*1.25 + 2*0.95 + 0.6 = 1.7 < logit 0.85 = 1.73) e in observe() servono comunque 3 periodi
    // (2 se in CALL3 c'e' un segnaposto) come coi pesi a mano
    double const kHi[LocatorNeuron::kN] {-3.3, 1.25, 0.95, -2.5, 2.0, 0.6};
    char const * const kNeuronHead = "// NBMODES-IC8TEM C15: neurone dei locatori cambiati addestrato sugli esiti veri (non modificare a mano)";
  }

  LocatorNeuron::LocatorNeuron ()
  {
    std::copy (prior, prior + kN, w_);
  }

  void LocatorNeuron::features (int periods, int minutes, int low, bool placeholder, bool snrGood, float x[kN])
  {
    x[0] = 1.f;
    x[1] = float (std::min (6, periods));
    x[2] = float (std::min (4, minutes));
    x[3] = float (std::min (3, low));
    x[4] = placeholder ? 1.f : 0.f;
    x[5] = snrGood ? 1.f : 0.f;
  }

  double LocatorNeuron::prob (double const w[kN], float const x[kN])
  {
    double z = 0.;
    for (int i = 0; i < kN; ++i) z += w[i] * x[i];
    return 1.0 / (1.0 + std::exp (-z));
  }

  // un esito vero: y = 1 il locatore nuovo era giusto, y = 0 andava tenuto quello di CALL3
  void LocatorNeuron::learn (float const x[kN], int y)
  {
    double const lr = 0.02, lambda = 0.01;
    double const g = (y - prob (w_, x)) * (y ? 1.0 : 4.0);
    for (int i = 0; i < kN; ++i)
      {
        double const v = w_[i] + lr * (g * x[i] - lambda * (w_[i] - prior[i]));
        w_[i] = std::isfinite (v) ? std::min (kHi[i], std::max (kLo[i], v)) : prior[i];
      }
    if (y) ++nPos_; else ++nNeg_;
    dirty = true;
  }

  QString LocatorNeuron::weightsText () const
  {
    QStringList l;
    for (int i = 0; i < kN; ++i) l << QString::number (w_[i], 'f', 3);
    return l.join (' ');
  }

  QString LocatorNeuron::countsText () const
  {
    return QString {"%1 esiti (cambi giusti %2, sbagliati %3, mancati %4, prove scartate giustamente %5)"}
      .arg (nPos_ + nNeg_).arg (nOk_).arg (nWrong_).arg (nMissed_).arg (nRejectedOk_);
  }

  void LocatorNeuron::expire (qint64 now)
  {
    for (auto it = watch.begin (); it != watch.end ();)
      {
        if (now - it->t > 30 * 24 * 3600 || it->t > now + 24 * 3600) {it = watch.erase (it); dirty = true;}
        else ++it;
      }
    if (watch.size () > kMaxAttesa)
      {
        // IC8TEM-Claude (5/12, C15, revisione): si tengono i kMaxAttesa piu' recenti in un passaggio solo
        std::vector<qint64> ts;
        ts.reserve (watch.size ());
        for (auto const& w : watch) ts.push_back (w.t);
        auto const nth = ts.end () - kMaxAttesa;
        std::nth_element (ts.begin (), nth, ts.end ());
        qint64 const keepFrom = *nth;
        for (auto it = watch.begin (); it != watch.end ();)
          {
            if (it->t < keepFrom) it = watch.erase (it);
            else ++it;
          }
        dirty = true;
      }
  }

  // formato: righe «pesi,...», «esiti,...», «attesa,NOMINATIVO,vecchio4,nuovo4,periodo,t,cambiato,x1..x5»
  // (cambiato: 0 prove scartate, 1 cambio fatto, 2 cambio gia' confermato e ancora sorvegliato);
  // una riga rovinata si salta, i pesi fuori dai limiti tornano dentro
  void LocatorNeuron::load (QString const& file)
  {
    QFile f {file};
    if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return;
    if (f.size () > 1024 * 1024) return;
    static QRegularExpression const grid4 {"^[A-R]{2}[0-9]{2}$"};
    for (auto const& raw : QString::fromLatin1 (f.readAll ()).split ('\n'))
      {
        auto const p = raw.trimmed ().split (',');
        bool ok = true;
        if (p.size () == kN + 1 && p[0] == QLatin1String ("pesi"))
          {
            double w[kN];
            for (int i = 0; i < kN && ok; ++i) {w[i] = p[i + 1].toDouble (&ok); ok = ok && std::isfinite (w[i]);}
            if (ok) for (int i = 0; i < kN; ++i) w_[i] = std::min (kHi[i], std::max (kLo[i], w[i]));
          }
        else if (p.size () == 7 && p[0] == QLatin1String ("esiti"))
          {
            int n[6];
            for (int i = 0; i < 6 && ok; ++i) {n[i] = p[i + 1].toInt (&ok); ok = ok && n[i] >= 0;}
            if (ok) {nPos_ = n[0]; nNeg_ = n[1]; nOk_ = n[2]; nWrong_ = n[3]; nMissed_ = n[4]; nRejectedOk_ = n[5];}
          }
        else if (p.size () == 7 + kN - 1 && p[0] == QLatin1String ("attesa"))
          {
            Watch w;
            w.old4 = p[2]; w.new4 = p[3]; w.period = p[4];
            w.t = p[5].toLongLong (&ok);
            w.changed = p[6] == QLatin1String ("1") || p[6] == QLatin1String ("2");
            w.confirmed = p[6] == QLatin1String ("2");
            w.x[0] = 1.f;
            for (int i = 1; i < kN && ok; ++i) {w.x[i] = p[6 + i].toFloat (&ok); ok = ok && std::isfinite (w.x[i]) && w.x[i] >= 0.f && w.x[i] <= 6.f;}
            if (ok && p[1].size () >= 3 && grid4.match (w.old4).hasMatch () && grid4.match (w.new4).hasMatch ())
              watch.insert (p[1], w);
          }
      }
    expire (QDateTime::currentSecsSinceEpoch ());
    dirty = false;
  }

  bool LocatorNeuron::save (QString const& file)
  {
    expire (QDateTime::currentSecsSinceEpoch ());
    QStringList lines {kNeuronHead};
    QStringList w {"pesi"};
    for (int i = 0; i < kN; ++i) w << QString::number (w_[i], 'g', 9);
    lines << w.join (',');
    lines << QString {"esiti,%1,%2,%3,%4,%5,%6"}.arg (nPos_).arg (nNeg_).arg (nOk_).arg (nWrong_).arg (nMissed_).arg (nRejectedOk_);
    for (auto it = watch.cbegin (); it != watch.cend (); ++it)
      {
        QStringList l {"attesa", it.key (), it->old4, it->new4, it->period, QString::number (it->t), it->confirmed ? "2" : it->changed ? "1" : "0"};
        for (int i = 1; i < kN; ++i) l << QString::number (it->x[i]);
        lines << l.join (',');
      }
    QSaveFile sf {file};
    if (!sf.open (QIODevice::WriteOnly | QIODevice::Text)) return false;
    sf.write ((lines.join ('\n') + '\n').toLatin1 ());
    if (!sf.commit ()) return false;
    dirty = false;
    return true;
  }

  Call3Index::Entry::Entry (quint64 k, char const * g, int n, bool pinned)
    : key {k}
  {
    quint32 v = quint32 (((g[0] - 'A') * 18 + g[1] - 'A') * 100 + (g[2] - '0') * 10 + g[3] - '0') * 576u;
    if (n == 6) v += quint32 ((g[4] - 'A') * 24 + g[5] - 'A');
    info = v << 2 | (pinned ? 2u : 0u) | (n == 6 ? 1u : 0u);
  }

  QString Call3Index::Entry::grid () const
  {
    quint32 const v = info >> 2;
    quint32 const field = v / 57600, square = v / 576 % 100, sub = v % 576;
    char const g[6] {char ('A' + field / 18), char ('A' + field % 18), char ('0' + square / 10), char ('0' + square % 10)
                     , char ('A' + sub / 24), char ('A' + sub % 24)};
    return QString::fromLatin1 (g, len ());
  }

  quint64 Call3Index::hash (QString const& call)
  {
    // FNV-1a a 64 bit sul nominativo in maiuscolo
    quint64 h = 1469598103934665603ULL;
    for (auto ch : call) {h ^= quint64 (ch.toUpper ().unicode ()); h *= 1099511628211ULL;}
    return h;
  }

  // IC8TEM-Claude (16/12, voce 419): QFileInfo nuovo a ogni chiamata, quindi senza dati in cache
  void Call3Index::fileStamp (QString const& path, qint64 * size, qint64 * mtimeMs)
  {
    QFileInfo const fi {path};
    bool const ok = fi.exists ();
    if (size) *size = ok ? fi.size () : -1;
    if (mtimeMs) *mtimeMs = ok ? fi.lastModified ().toMSecsSinceEpoch () : -1;
  }

  int Call3Index::scan (QString const& path, QString const& call0, QString * grid)
  {
    if (grid) grid->clear ();
    auto const call = call0.trimmed ().toUpper ();
    auto const want = call.toLatin1 ();
    if (want.isEmpty ()) return 0;
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return 0;
    QString c, g;
    // riga in un buffer fisso (nessuna allocazione per riga: 1,27 milioni di righe nel thread della finestra); una riga
    // piu' lunga del buffer (mai in un CALL3 vero) si legge intera e decide direttamente split_line, come in load
    char buf[512];
    for (;;)
      {
        qint64 const n = f.readLine (buf, sizeof buf);
        if (n <= 0) break;
        if (buf[n - 1] != '\n' && !f.atEnd ())
          {
            QByteArray line {buf, int (n)};
            while (!f.atEnd ())
              {
                qint64 const m = f.readLine (buf, sizeof buf);
                if (m <= 0) break;
                line.append (buf, int (m));
                if (buf[m - 1] == '\n') break;
              }
            if (!split_line (QString::fromLatin1 (line), c, g) || c != call) continue;
            if (grid) *grid = g;
            return g.size ();
          }
        // filtro veloce sui byte (niente QString per le righe che non c'entrano): primo campo, spazi tolti, stessa
        // lunghezza e stesse lettere senza badare a maiuscole e minuscole; la decisione resta a split_line come in load.
        // Con byte oltre 0x7F (spazi non ASCII, lettere accentate) decide direttamente split_line
        char const * const comma = static_cast<char const *> (std::memchr (buf, ',', size_t (n)));
        if (!comma) continue;
        char const * b = buf;
        char const * e = comma;
        bool ascii = true;
        for (char const * p = buf; p < comma; ++p) if (static_cast<unsigned char> (*p) >= 0x80) {ascii = false; break;}
        if (ascii)
          {
            while (b < e && static_cast<unsigned char> (*b) <= ' ') ++b;
            while (e > b && static_cast<unsigned char> (e[-1]) <= ' ') --e;
            if (e - b != want.size () || qstrnicmp (b, want.constData (), uint (want.size ()))) continue;
          }
        QByteArray const line {buf, int (n)};
        if (!split_line (QString::fromLatin1 (line), c, g) || c != call) continue;
        if (grid) *grid = g;
        return g.size ();
      }
    return 0;
  }

  std::shared_ptr<Call3Index> Call3Index::load (QString const& path)
  {
    auto idx = std::make_shared<Call3Index> ();
    // IC8TEM-Claude (16/12, voce 419): prima di leggere, cosi' una scrittura durante la lettura si vede come file cambiato
    fileStamp (path, &idx->stampSize, &idx->stampMs);
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly))
      {
        // file presente ma non leggibile (antivirus, sostituzione in corso): timbro che non coincide mai, cosi'
        // «Ricerca» legge il file e l'indice si rilegge al clic dopo, invece di dire «assente» a ogni nominativo
        if (idx->stampSize >= 0) idx->stampSize = idx->stampMs = -2;
        return idx;
      }
    // IC8TEM-Claude (16/12, voce 419): misura dal file (circa 16 byte a riga nel CALL3.TXT di IC8TEM, 1,27 milioni
    // di righe): prima 1.100.000 fisso e oltre si raddoppiava il vettore (35 MB per un momento invece di 20)
    idx->entries_.reserve (std::max<qint64> (1100000, f.size () / 15));
    // IC8TEM-Claude (17/12, voce 486): locatori a 6 caratteri contati sui byte (niente QString per voce)
    QHash<quint64, int> counts;
    bool pinned = false;
    QString call, grid;
    auto add = [&] (quint64 key, char const * g, int n) {
      if (n == 6) ++counts[pack_grid6 (g)];
      idx->entries_.emplace_back (key, g, n, pinned);
    };
    // IC8TEM-Claude (17/12, voce 486): nominativo di una riga senza locatore valido, regola di nbm::late::callOfLine
    // (riga non vuota e non commento, parte prima della prima virgola), almeno 3 caratteri
    auto noGrid = [&] (QString const& c) {
      auto const k = c.trimmed ().toUpper ();
      if (k.size () >= 3) idx->noGrid_.push_back (hash (k));
    };
    // via di prima, per le righe con byte oltre 0x7F
    auto slow = [&] (char const * b, char const * e) {
      auto const raw = QString::fromLatin1 (b, int (e - b));
      auto const t = raw.trimmed ();
      // IC8TEM-Claude (18/12, voce 492 seguito, IC8TEM: «niente download in prova», punto deciso dalla generale):
      // segnaposto riconosciuti come in apply_learned e Call3Updater::merge (block_marker: anche con la spiegazione
      // dopo, come nel CALL3.TXT di serie, e il blocco FISSI). Prima, sul file di serie, a mano, fisse e cluster non
      // risultavano fissate: observe e G7VRD potevano mostrare un locatore nuovo che apply_learned poi non scriveva
      if (int const m = block_marker (t)) {pinned = m != 4; return;}
      if (split_line (raw, call, grid))
        {
          auto const g = grid.toLatin1 ();
          add (hash (call), g.constData (), g.size ());
          return;
        }
      if (t.isEmpty () || t.startsWith ("//") || t.startsWith ("ZZZZ")) return;
      noGrid (t.left (t.indexOf (',')));   // senza virgola: tutta la riga, come callOfLine
    };
    // una riga senza '\n'; la via di prima riceveva la riga con '\n' (e '\r'), che trimmed toglie comunque
    auto line = [&] (char const * b, char const * e) {
      // la via di prima (QString::fromLatin1 di un QByteArray) si fermava al primo byte zero
      if (auto const z = static_cast<char const *> (std::memchr (b, 0, size_t (e - b)))) e = z;
      for (char const * p = b; p < e; ++p)
        if (static_cast<unsigned char> (*p) >= 0x80) {slow (b, e); return;}
      while (b < e && qt_space (*b)) ++b;
      while (e > b && qt_space (e[-1])) --e;
      int const n = int (e - b);
      if (!n) return;
      // voce 492 seguito: segnaposto con block_marker, come nella via lenta (solo le righe «// [», poche)
      if (n >= 4 && !std::memcmp (b, "// [", 4))
        if (int const m = block_marker (QString::fromLatin1 (b, n))) {pinned = m != 4; return;}
      if ((n >= 2 && b[0] == '/' && b[1] == '/') || (n >= 4 && !std::memcmp (b, "ZZZZ", 4))) return;
      char const * c1 = static_cast<char const *> (std::memchr (b, ',', size_t (n)));
      char const * const ce0 = c1 ? c1 : e;
      char const * cb = b;
      char const * ce = ce0;
      while (cb < ce && qt_space (*cb)) ++cb;
      while (ce > cb && qt_space (ce[-1])) --ce;
      if (c1 && cb < ce)
        {
          char const * c2 = static_cast<char const *> (std::memchr (c1 + 1, ',', size_t (e - c1 - 1)));
          char const * gb = c1 + 1;
          char const * ge = c2 ? c2 : e;
          while (gb < ge && qt_space (*gb)) ++gb;
          while (ge > gb && qt_space (ge[-1])) --ge;
          int const gn = int (ge - gb);
          char g[6];
          if (gn == 4 || gn == 6)
            {
              for (int i = 0; i < gn; ++i) g[i] = ascii_upper (gb[i]);
              if (grid_bytes_ok (g, gn)) {add (call_hash_bytes (cb, ce), g, gn); return;}
            }
        }
      if (ce - cb >= 3) idx->noGrid_.push_back (call_hash_bytes (cb, ce));
    };
    // a blocchi da 1 MB: niente file intero in memoria (21 MB) e niente QByteArray per riga
    QByteArray carry;
    for (;;)
      {
        QByteArray chunk = f.read (1 << 20);
        if (chunk.isEmpty ()) break;
        if (!carry.isEmpty ()) {chunk.prepend (carry); carry.clear ();}
        char const * p = chunk.constData ();
        char const * const end = p + chunk.size ();
        while (p < end)
          {
            char const * nl = static_cast<char const *> (std::memchr (p, '\n', size_t (end - p)));
            if (!nl) {carry = QByteArray {p, int (end - p)}; break;}
            line (p, nl);
            p = nl + 1;
          }
      }
    if (!carry.isEmpty ()) line (carry.constData (), carry.constData () + carry.size ());
    std::stable_sort (idx->entries_.begin (), idx->entries_.end (),
                      [] (Entry const& a, Entry const& b) {return a.key < b.key;});
    // a parità di nominativo vale la prima voce (blocchi a mano e cluster sono in cima)
    idx->entries_.erase (std::unique (idx->entries_.begin (), idx->entries_.end (),
                                      [] (Entry const& a, Entry const& b) {return a.key == b.key;}),
                         idx->entries_.end ());
    // voce 834: margine per le voci nuove di ogni ora (patch): senza, ogni volta si copiava tutto l'indice nel thread della finestra
    {
      std::vector<Entry> fit;
      fit.reserve (idx->entries_.size () + kPatchRoom);
      fit.insert (fit.end (), idx->entries_.cbegin (), idx->entries_.cend ());
      idx->entries_.swap (fit);
    }
    for (auto it = counts.cbegin (); it != counts.cend (); ++it)
      if (it.value () >= 50)
        {
          quint64 const k = it.key ();
          idx->placeholders_.insert (QString::fromLatin1 (reinterpret_cast<char const *> (&k), 6));
        }
    // voce 486: senza locatore, tolti i doppioni e i nominativi che un locatore ce l'hanno in un'altra riga
    auto& ng = idx->noGrid_;
    std::sort (ng.begin (), ng.end ());
    ng.erase (std::unique (ng.begin (), ng.end ()), ng.end ());
    auto const& es = idx->entries_;
    ng.erase (std::remove_if (ng.begin (), ng.end (), [&es] (quint64 k) {
        auto const it = std::lower_bound (es.begin (), es.end (), k, [] (Entry const& x, quint64 key) {return x.key < key;});
        return it != es.end () && it->key == k;
      }), ng.end ());
    ng.shrink_to_fit ();
    return idx;
  }

  bool Call3Index::known (QString const& call) const
  {
    return lookup (call) || std::binary_search (noGrid_.begin (), noGrid_.end (), hash (call));
  }

  int Call3Index::lookup (QString const& call, QString * grid, bool * pinned) const
  {
    auto const k = hash (call);
    auto it = std::lower_bound (entries_.begin (), entries_.end (), k,
                                [] (Entry const& e, quint64 key) {return e.key < key;});
    if (it == entries_.end () || it->key != k) return 0;
    if (grid) *grid = it->grid ();
    if (pinned) *pinned = it->pinned ();
    return it->len ();
  }

  // IC8TEM-Claude T1 (4/12): stesso risultato di load sul file appena scritto, senza rileggerlo. Le voci a mano,
  // fisse e del cluster (pinned) vengono prima nel file e load tiene la prima: non si toccano. Le nuove si fondono dal fondo,
  // con una sola reserve (niente raddoppio della capacita' e niente buffer temporaneo), quasi mai: load lascia un margine.
  void Call3Index::patch (std::vector<std::pair<QString, QString>> const& changes, QHash<QString, int> const& gridCounts)
  {
    auto const byKey = [] (Entry const& a, Entry const& b) {return a.key < b.key;};
    std::vector<Entry> fresh;
    for (auto const& c : changes)
      {
        Entry const e {hash (c.first), c.second.toLatin1 ().constData (), c.second.size (), false};
        auto it = std::lower_bound (entries_.begin (), entries_.end (), e, byKey);
        if (it != entries_.end () && it->key == e.key) {if (!it->pinned ()) *it = e;}
        else fresh.push_back (e);
      }
    if (!fresh.empty ())
      {
        std::stable_sort (fresh.begin (), fresh.end (), byKey);
        fresh.erase (std::unique (fresh.begin (), fresh.end (), [] (Entry const& a, Entry const& b) {return a.key == b.key;}),
                     fresh.end ());
        std::ptrdiff_t i = std::ptrdiff_t (entries_.size ()) - 1;
        std::ptrdiff_t j = std::ptrdiff_t (fresh.size ()) - 1;
        if (entries_.capacity () < entries_.size () + fresh.size ())
          entries_.reserve (entries_.size () + fresh.size () + kPatchRoom);
        entries_.resize (entries_.size () + fresh.size ());
        std::ptrdiff_t k = std::ptrdiff_t (entries_.size ()) - 1;
        while (j >= 0)
          {
            if (i >= 0 && entries_[i].key > fresh[j].key) entries_[k--] = entries_[i--];
            else entries_[k--] = fresh[j--];
          }
      }
    for (auto it = gridCounts.cbegin (); it != gridCounts.cend (); ++it)
      {
        if (it.value () >= 50) placeholders_.insert (it.key ());
        else placeholders_.remove (it.key ());
      }
  }

  QString G7Locator::pick (QString const& text)
  {
    auto const doc = QJsonDocument::fromJson (("[" + text + "]").toUtf8 ());
    return doc.isArray () ? pick_value (doc.array ().at (0)) : QString {};
  }

  G7Locator::G7Locator (QNetworkAccessManager * nam, QString const& call3_path, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , path_ {call3_path}
    , tick_ {new QTimer {this}}
    , flushTimer_ {new QTimer {this}}
  {
    waitCloseWrite (30000);   // voce 487: cambio di configurazione, la finestra di prima puo' star scrivendo CALL3.TXT
    connect (&loader_, &QFutureWatcher<std::shared_ptr<Call3Index>>::finished, this, [this] {
        // IC8TEM-Claude (20/12, voce 551): se il caricamento e' caduto (memoria) resta l'indice di prima, niente abort
        auto keep = index_;
        if (!keep)
          {
            // primo caricamento caduto: indice vuoto col timbro «da rileggere», call3RetryIfFailed ci riprova dopo 60 s
            keep = std::make_shared<Call3Index> ();
            keep->stampSize = keep->stampMs = -2;
          }
        index_ = nbm::safeResult (loader_, keep, "Indice di CALL3.TXT", &loadFailed_);
        // voce 447 A6 (revisione): indice nuovo, la risposta dall'indice di prima finisce qui (e nessun confronto con
        // l'indirizzo di un indice gia' liberato)
        flushIndex_ = nullptr;
        ownSize_ = ownMs_ = -2;
        Q_EMIT indexBuilding (false);   // IC8TEM-Claude (18/12, voce 486, per la riga della 487 nella barra di stato)
        // voce 492: indice pronto (all'avvio o dopo l'aggiornamento quotidiano): i locatori ripresi possono entrare
        if (leftovers_) applyLeftovers ();
      });
    connect (tick_, &QTimer::timeout, this, &G7Locator::tick);
    tick_->start (60 * 1000);
    connect (flushTimer_, &QTimer::timeout, this, &G7Locator::flush);
    flushTimer_->start (10 * 60 * 1000);
    call3Saved_.start ();   // IC8TEM-Claude (18/12, voce 486): la prima scrittura di CALL3.TXT dopo un'ora
    // IC8TEM-Claude (18/12, voce 492, IC8TEM: «File a parte»): locatori che la chiusura di prima non ha fatto in tempo a
    // scrivere in CALL3.TXT (o una chiusura interrotta). Valgono subito (overlay_) e stanno in learned_ come quelli
    // imparati in questa sessione: entrano in CALL3.TXT appena l'indice e' pronto (applyLeftovers), in sottofondo, e il
    // file si cancella dopo la scrittura riuscita. Se non fanno in tempo neanche stavolta, la chiusura li rimette nel file
    {
      auto const left = loadPending (path_);
      for (auto it = left.cbegin (); it != left.cend (); ++it)
        {
          learned_.insert (it.key (), it.value ());
          overlay_.insert (it.key (), it.value ().startsWith ('!') ? it.value ().mid (1) : it.value ());
        }
      leftovers_ = !left.isEmpty ();
      resumed_ = left;
      if (leftovers_)
        LOG_INFO ("CALL3: " << left.size () << " locatori dalla chiusura di prima in " << call3pending::fileName ().toStdString ()
                  << ", entrano in CALL3.TXT in sottofondo appena l'indice e' pronto");
      else
        settlePending (path_, {});   // file senza righe valide (spegnimento di colpo): si toglie; se manca, niente
      // voce 492, solo nelle prove (--test-mode): locatori «imparati» finti, NBM_TEST_CALL3_LEARN=CALL,LOC6;CALL,LOC6
      // (come dal cluster), per provare chiusura e ripresa senza radio ne' rete
      if (QStandardPaths::isTestModeEnabled ())
        for (auto const& p : qEnvironmentVariable ("NBM_TEST_CALL3_LEARN").split (';', Qt::SkipEmptyParts))
          {
            auto const f = p.split (',');
            if (f.size () == 2) clusterCorrection (f[0], f[1]);
          }
    }
    reloadIndex ();
    // IC8TEM-Claude (5/12, C15): il neurone riprende pesi, conteggi e casi in attesa dalla sessione prima
    neuron_.load (neuronFile ());
    LOG_INFO ("LOCATORI rete: pesi " << neuron_.weightsText ().toStdString () << ", " << neuron_.countsText ().toStdString ()
              << ", " << neuron_.watch.size () << " casi in attesa; in uso i pesi "
              << (neuron_.inUse () ? "imparati" : "a mano (servono almeno 40 esiti)"));
  }

  G7Locator::~G7Locator ()
  {
    writeLearnedFile ();   // IC8TEM-Claude (17/12, voce 487): righe di CALL3-imparati.txt ancora in attesa
    if (neuron_.dirty) neuron_.save (neuronFile ());
  }

  // IC8TEM-Claude (11/12, voce 11, IC8TEM: «il file appreso sta nella cartella dati e si puo' azzerare»)
  void G7Locator::resetNeuron ()
  {
    neuron_ = LocatorNeuron {};
    QFile::remove (neuronFile ());
    LOG_INFO ("LOCATORI rete: apprendimento azzerato, si riparte dai pesi a mano");
  }

  QString G7Locator::neuronFile () const
  {
    return QFileInfo {path_}.absolutePath () + "/C15-rete-locatori.txt";
  }

  // IC8TEM-Claude (5/12, C15): una decodifica sicura di un nominativo con un caso in attesa ne da' l'esito.
  // Torna il locatore che c'era in CALL3 (in un altro periodo): il cambio era sbagliato, o le prove scartate
  // erano giuste. Torna il locatore nuovo in un altro giorno UTC (e almeno 20 ore dopo l'ultima prova): il
  // cambio era giusto, o e' un cambio mancato. Un terzo locatore dopo un cambio: stazione che si sposta, il
  // cambio conta come sbagliato. Gli errori contano subito, le conferme solo il giorno dopo (revisione: un
  // portatile che resta qualche ora non deve contare come cambio giusto). Un cambio confermato resta
  // sorvegliato fino a 30 giorni dal cambio: se poi torna il locatore di prima, la conferma diventa un errore.
  void G7Locator::outcome (QString const& call, QString const& grid4, QString const& period)
  {
    auto it = neuron_.watch.find (call);
    if (it == neuron_.watch.end ()) return;
    auto const now = QDateTime::currentSecsSinceEpoch ();
    if (period == it->period && now - it->t < 3600) return;   // stessa decodifica o seconda passata dello stesso periodo
    bool const otherDay = QDateTime::fromSecsSinceEpoch (it->t, Qt::UTC).date ()
                          != QDateTime::fromSecsSinceEpoch (now, Qt::UTC).date ();
    int y = -1;
    bool learnIt = true;
    char const * what = "";
    if (it->confirmed)
      {
        if (grid4 == it->new4) return;   // ancora li': niente di nuovo
        // la conferma era sbagliata: si toglie il giusto contato e si impara l'errore
        if (neuron_.nOk_ > 0) --neuron_.nOk_;
        ++neuron_.nWrong_;
        y = 0;
        what = "cambio sbagliato dopo la conferma (la stazione e' tornata indietro o si sposta)";
      }
    else if (grid4 == it->old4)
      {
        y = 0;
        if (it->changed) {++neuron_.nWrong_; what = "cambio sbagliato (e' tornato il locatore di prima)";}
        else {++neuron_.nRejectedOk_; what = "prove scartate giustamente (e' tornato il locatore di CALL3)";}
      }
    else if (grid4 != it->new4)
      {
        // terzo locatore: dopo un cambio e' una stazione che si sposta (il cambio conta come sbagliato);
        // senza cambio nessun esito, le prove ripartono dal locatore nuovo
        if (!it->changed) {neuron_.watch.erase (it); neuron_.dirty = true; return;}
        y = 0; ++neuron_.nWrong_; what = "cambio sbagliato (stazione sentita con un terzo locatore)";
      }
    else if (otherDay && now - it->t >= 20 * 3600)
      {
        y = 1;
        if (it->changed) {++neuron_.nOk_; what = "cambio giusto (locatore nuovo sentito di nuovo un altro giorno)";}
        else
          {
            ++neuron_.nMissed_;
            // revisione: un cambio mancato insegna solo se le prove erano gia' almeno 2 periodi in 2 minuti,
            // altrimenti spingerebbe la rete a cambiare con una decodifica sola
            learnIt = it->x[1] >= 2.f && it->x[2] >= 2.f;
            what = learnIt ? "cambio mancato (locatore nuovo sentito di nuovo un altro giorno)"
                           : "cambio mancato con prove troppo deboli (contato, non insegna)";
          }
      }
    if (y < 0) return;
    auto const& w = *it;
    double const pBefore = LocatorNeuron::prob (LocatorNeuron::prior, w.x);
    if (learnIt) neuron_.learn (w.x, y);
    else neuron_.dirty = true;
    LOG_INFO ("LOCATORI rete: esito " << call.toStdString () << " " << w.old4.toStdString () << " -> " << w.new4.toStdString ()
              << " sentito " << grid4.toStdString () << ": " << what << "; probabilita' a mano " << int (100 * pBefore + 0.5)
              << "%, coi pesi imparati ora " << int (100 * neuron_.probLearned (w.x) + 0.5) << "%");
    LOG_INFO ("LOCATORI rete: pesi " << neuron_.weightsText ().toStdString () << ", " << neuron_.countsText ().toStdString ()
              << "; in uso i pesi " << (neuron_.inUse () ? "imparati" : "a mano"));
    if (y == 1 && it->changed) it->confirmed = true;   // resta sorvegliato fino a 30 giorni dal cambio
    else neuron_.watch.erase (it);
  }

  void G7Locator::reloadIndex ()
  {
    if (loader_.isRunning ()) return;
    Q_EMIT indexBuilding (true);   // IC8TEM-Claude (18/12, voce 486): la rilettura da capo parte (false al finished)
    auto const path = path_;
    loader_.setFuture (QtConcurrent::run ([path] {
        // IC8TEM-Claude (4/12, T1 misura): durata della rilettura completa, per confrontarla con la via veloce
        QElapsedTimer t;
        t.start ();
        auto idx = Call3Index::load (path);
        LOG_INFO ("T1 CALL3: indice riletto da capo in " << t.elapsed () << " ms, " << idx->size () << " voci");
        return idx;
      }));
  }

  void G7Locator::request (QString const& raw)
  {
    if (!enabled_ || !index_) return;
    auto const call = raw.trimmed ().toUpper ();
    if (call.size () < 3 || call.contains ('/') || call.contains ('-') || call.contains ('<')) return;
    if (overlay_.contains (call)) return;
    // voce 492 seguito (revisione avversaria): neanche le voci fisse a 4 caratteri (I0AMW,JN61): la risposta si scartava
    bool pinned = false;
    if (index_->lookup (call, nullptr, &pinned) == 6 || pinned) return;
    auto const now = QDateTime::currentDateTimeUtc ();
    auto const a = asked_.constFind (call);
    if (a != asked_.cend () && a.value ().secsTo (now) < 24 * 3600) return;
    asked_.insert (call, now);
    queue_ << call;
  }

  QString G7Locator::known (QString const& call) const
  {
    auto const c = call.trimmed ().toUpper ();
    auto const o = overlay_.constFind (c);
    if (o != overlay_.cend ()) return o.value ().startsWith ('!') ? o.value ().mid (1) : o.value ();
    QString g;
    if (index_ && index_->lookup (c, &g)) return g;
    return heard_.value (c);
  }

  // IC8TEM-Claude (18/12, voce 486): vedi NbmG7.hpp
  bool G7Locator::call3Known (QString const& call)
  {
    if (!index_) return false;
    call3RetryIfFailed ();
    return index_->known (call);
  }

  void G7Locator::call3RetryIfFailed ()
  {
    if (index_ && index_->stampSize == -2 && !writing_ && !loader_.isRunning () && (!canWrite || canWrite ())
        && (!call3Retry_.isValid () || call3Retry_.elapsed () >= 60000))
      {
        call3Retry_.start ();
        reloadIndex ();
      }
  }

  bool G7Locator::call3Grid (QString const& call, QString * grid)
  {
    if (grid) grid->clear ();
    if (!index_) return false;
    qint64 size, ms;
    Call3Index::fileStamp (path_, &size, &ms);
    if (size != index_->stampSize || ms != index_->stampMs)
      {
        // mentre il thread di flush scrive non si rilegge (arriva la correzione sul posto o la rilettura dopo la
        // scrittura): una rilettura qui terrebbe aperto il file proprio quando va sostituito
        if (!writing_) reloadIndex ();
        // IC8TEM-Claude (16/12, voce 447 A6, IC8TEM: «Sì, tutte e sei»): se il file e' quello appena scritto dalla via
        // veloce del salvataggio di G7 (ogni 10 minuti), partita proprio dal file di questo indice, e la rilettura in
        // sottofondo non e' ancora pronta, il salvataggio ha toccato solo le righe dei suoi nominativi: per tutti gli
        // altri l'indice di prima vale come il file, e si risponde da li' invece di far leggere tutto CALL3.TXT (40 MB,
        // 0,3-1 s) nel thread grafico. Si legge il file come prima (false) per i nominativi del salvataggio, durante la
        // scrittura, dopo la via vecchia (riordina i blocchi), per un file cambiato da fuori (Aggiungi, scaricamento, a
        // mano, cancellato) e se l'indice non e' piu' quello (revisione: rilettura finita male = indice vuoto)
        bool const sameIndex = index_.get () == flushIndex_ && index_->stampSize >= 0;
        bool const ours = sameIndex && !writing_ && size >= 0 && size == ownSize_ && ms == ownMs_;
        auto const c = call.trimmed ().toUpper ();
        if (!ours || flushKeys_.contains (c)) return false;
        index_->lookup (c, grid);
        return true;
      }
    index_->lookup (call.trimmed ().toUpper (), grid);
    return true;
  }

  void G7Locator::observe (QString const& raw, QString const& rawGrid, QString const& period, int snr, bool lowConfidence)
  {
    if (!index_) return;
    auto const call = raw.trimmed ().toUpper ();
    auto const grid = rawGrid.trimmed ().toUpper ();
    if (call.size () < 3 || call.contains ('<') || (grid.size () != 4 && grid.size () != 6) || grid == QLatin1String ("RR73")) return;
    if (!valid_grid (grid.left (4)) || (grid.size () == 6 && !valid_grid (grid))) return;
    // IC8TEM-Claude (5/12, C15): prima di tutto l'esito dei casi in attesa (solo da decodifiche sicure)
    if (!lowConfidence && !call.contains (',')) outcome (call, grid.left (4), period);
    QString have;
    bool pinned = false;
    {
      auto const o = overlay_.constFind (call);
      if (o != overlay_.cend ()) have = o.value ().startsWith ('!') ? o.value ().mid (1) : o.value ();
      else index_->lookup (call, &have, &pinned);
    }
    if (pinned) return;
    if (have.isEmpty ())
      {
        // nominativo che CALL3.TXT non conosce: il locatore decodificato vale per i colori di questa sessione;
        // nel file entra solo dalle fonti di LIVETROPOVHF (e da G7VRD, se la ricerca e' accesa)
        if (!lowConfidence) heard_.insert (call, grid);
        return;
      }
    if (have.left (4) == grid.left (4)) {moved_.remove (call); return;}
    // locatore diverso: si accumulano le prove
    auto& m = moved_[call];
    if (m.grid.left (4) != grid.left (4)) m = Moved {grid, {}, {}, 0, 0};
    if (grid.size () == 6) m.grid = grid;
    m.periods.insert (period);
    m.minutes.insert (period.left (4));
    m.snrSum += snr;
    if (lowConfidence) ++m.low;
    LOG_INFO ("LOCATORI " << call.toStdString () << ": in CALL3 " << have.toStdString () << ", in aria " << grid.toStdString ()
              << " (" << m.periods.size () << " periodi, " << m.minutes.size () << " minuti, incerte " << m.low << ")");
    // C15 (1/12, «rete neurale che impara i locatori cambiati»): un neurone (regressione logistica) che pesa
    // le prove invece della soglia fissa. Pesi fissati a mano sui casi del registro del 1/12: 3 periodi in
    // 2 minuti con SNR buono bastano (come prima); se il locatore in CALL3 e' un segnaposto ne bastano 2;
    // con decodifiche incerte o SNR al limite ne servono di piu'. Ogni stima va nel registro.
    double const snrMean = double (m.snrSum) / qMax (1, int (m.periods.size ()));
    bool const placeholder = index_->placeholder (have);
    // IC8TEM-Claude (5/12, C15): stesso neurone, ora coi pesi che si addestrano sugli esiti veri (LocatorNeuron);
    // finche' gli esiti sono meno di 40 decide coi pesi a mano e nel registro mette accanto cosa direbbero gli imparati
    // IC8TEM-Claude (11/12, voce 11): C15 sotto il tetto comune di CPU delle reti; spenta, nessun locatore cambia (le
    // prove restano e si riprende quando si riaccende)
    float x[LocatorNeuron::kN];
    double p = 0;
    {
      nbm::NetBudget::Scope c15Cpu {nbm::Net::C15};
      if (!c15Cpu.on ()) return;
      LocatorNeuron::features (m.periods.size (), m.minutes.size (), m.low, placeholder, snrMean > -20.0, x);
      p = neuron_.probInUse (x);
    }
    LOG_INFO ("LOCATORI " << call.toStdString () << ": probabilita' di cambio " << int (100 * p + 0.5) << "%"
              << (placeholder ? " (in CALL3 un segnaposto)" : "")
              << (neuron_.inUse () ? std::string {" (pesi imparati)"}
                  : " (pesi a mano; gli imparati direbbero " + std::to_string (int (100 * neuron_.probLearned (x) + 0.5)) + "%)"));
    // IC8TEM-Claude (5/12, C15, revisione): pavimento uguale ai pesi a mano (3 periodi in 2 minuti diversi,
    // 2 periodi se in CALL3 c'e' un segnaposto) e il neurone coi pesi a mano deve dire si' anche lui: i pesi
    // imparati possono solo rendere la decisione piu' severa (un locatore sovrascritto a torto e' peggio di uno
    // mancato), mai cambiare un locatore che coi pesi a mano non si cambierebbe
    bool const floorOk = (m.periods.size () >= 3 || (placeholder && m.periods.size () >= 2)) && m.minutes.size () >= 2;
    bool const take = p >= 0.85 && floorOk && LocatorNeuron::prob (LocatorNeuron::prior, x) >= 0.85;
    // IC8TEM-Claude (5/12, C15): il caso resta in attesa di esito (si aggiorna a ogni prova nuova). Un cambio
    // fatto e non ancora giudicato non si sostituisce con prove nuove (revisione: si perderebbe l'esito)
    auto const old = neuron_.watch.constFind (call);
    bool const keepOld = old != neuron_.watch.cend () && old->changed && !take;
    if (!call.contains (',') && !keepOld)
      {
        LocatorNeuron::Watch w;
        w.old4 = have.left (4); w.new4 = grid.left (4); w.period = period;
        std::copy (x, x + LocatorNeuron::kN, w.x);
        w.t = QDateTime::currentSecsSinceEpoch ();
        w.changed = take;
        // revisione: il file si riscrive solo se il caso e' nuovo o le prove sono cambiate davvero
        if (old == neuron_.watch.cend () || old->changed != take || old->x[1] != x[1] || old->x[2] != x[2]
            || old->t / 3600 != w.t / 3600) neuron_.dirty = true;
        neuron_.watch.insert (call, w);
      }
    if (take)
      {
        // 1.0.5: copia prima di togliere la voce da moved_ (m e' un riferimento dentro moved_: la 1.0.3 lo
        // usava dopo remove() e il programma si chiudeva da solo al primo locatore cambiato, registro del 2/12 07:12)
        QString const newGrid = m.grid;
        int const snrAvg = m.snrSum / qMax (1, int (m.periods.size ()));
        learned_.insert (call, QLatin1Char ('!') + newGrid);
        overlay_.insert (call, newGrid);
        LOG_INFO ("LOCATORI cambiato in CALL3: " << call.toStdString () << " " << have.toStdString () << " -> " << newGrid.toStdString ()
                  << " (SNR medio " << snrAvg << " dB)");
        moved_.remove (call);
        rememberLearned (call, newGrid);
      }
  }

  // C15: i locatori cambiati confermati in aria restano anche quando CALL3.TXT viene riscritto dalle fonti
  // (prima la riscrittura rimetteva il locatore vecchio delle fonti): CALL3-imparati.txt accanto a CALL3.TXT
  // IC8TEM-Claude (17/12, voce 487 parte 3, IC8TEM: «poi a ruota studia le ottimizzazioni di cpu-gpu-ram»): prima ogni
  // locatore (soprattutto dagli spot DM4X del cluster, ~1440 in 16 ore nel registro di IC8TEM del 16-17/12, a raffiche
  // all'avvio) leggeva, divideva in righe e riscriveva tutto CALL3-imparati.txt (10.300 righe, 257 KB) nel thread della
  // finestra: misurato su copia 18-58 ms a chiamata sull'i7, punte di 2,35 s (QSaveFile e antivirus), ~370 MB scritti
  // su disco per sessione. Ora le righe si raccolgono e si scrivono insieme in sottofondo 20 s dopo la prima, e alla
  // chiusura. Stesso file, stesse righe (una per nominativo, l'ultima vince).
  void G7Locator::rememberLearned (QString const& call, QString const& grid)
  {
    learnedFile_.insert (call, call + ',' + grid + ',' + QDateTime::currentDateTimeUtc ().toString ("yyyy-MM-dd"));
    if (!learnedTimer_)
      {
        learnedTimer_ = new QTimer {this};
        learnedTimer_->setSingleShot (true);
        connect (learnedTimer_, &QTimer::timeout, this, &G7Locator::writeLearnedFile);
      }
    if (!learnedTimer_->isActive ()) learnedTimer_->start (20000);
  }

  void G7Locator::writeLearnedFile ()
  {
    if (learnedTimer_) learnedTimer_->stop ();
    if (learnedFile_.isEmpty ()) return;
    QString const file = QFileInfo {path_}.absolutePath () + "/CALL3-imparati.txt";
    auto const batch = learnedFile_;
    learnedFile_.clear ();
    QtConcurrent::run ([file, batch] {
        // un salvataggio alla volta: due scritture insieme perderebbero le righe della prima
        static QMutex mutex;
        QMutexLocker lock {&mutex};
        // voce 673: se il file c'e' ma non si legge non si riscrive; le righe restano qui per il salvataggio dopo
        static QHash<QString, QString> kept;
        for (auto it = batch.cbegin (); it != batch.cend (); ++it) kept.insert (it.key (), it.value ());
        if (call3files::addLearned (file, kept)) kept.clear ();
        else LOG_WARN ("CALL3-imparati.txt non si legge o non si scrive (lo tiene un altro programma?): resta com'era, "
                       << kept.size () << " locatori aspettano il prossimo salvataggio");
      });
  }

  bool G7Locator::clusterCorrection (QString const& call0, QString const& grid0)
  {
    auto const call = call0.trimmed ().toUpper ();
    auto const grid = grid0.trimmed ().toUpper ();
    static QRegularExpression const g6 {"^[A-R]{2}[0-9]{2}[A-X]{2}$"};
    if (call.size () < 3 || !g6.match (grid).hasMatch ()) return false;
    if (grid.endsWith ("LL") || grid.endsWith ("MM")) return false;   // centro del quadrato messo per riempire
    // IC8TEM-Claude (18/12, voce 492 seguito, revisione avversaria): una voce a mano, fissa o del cluster vale sopra
    // tutto e apply_learned non la riscrive: lo spot non deve cambiarla nemmeno in memoria (overlay_), se no colori e
    // distanze mostravano per tutta la sessione un locatore che CALL3.TXT non avra' mai
    if (index_)
      {
        bool pinned = false;
        if (index_->lookup (call, nullptr, &pinned) && pinned) return false;
      }
    auto const have = known (call);
    if (have == grid) return false;
    learned_.insert (call, QLatin1Char ('!') + grid);
    overlay_.insert (call, grid);
    // IC8TEM-Claude (12/12, log di IZ7NLJ, IC8TEM: «tutte»): 2992 righe in due sessioni, una per locatore. Ora le prime
    // 5, poi un riepilogo ogni 5 minuti con l'ultimo cambio (nbm::LogTally)
    static nbm::LogTally tally;
    switch (tally.note (QDateTime::currentMSecsSinceEpoch ()))
      {
      case nbm::LogTally::Say::Full:
        LOG_INFO ("LOCATORI dal cluster DM4X: " << call.toStdString () << " " << (have.isEmpty () ? "assente" : have.toStdString ())
                  << " -> " << grid.toStdString ());
        break;
      case nbm::LogTally::Say::Summary:
        LOG_INFO ("LOCATORI dal cluster DM4X: " << tally.take () << " locatori nuovi o cambiati dalle "
                  << QDateTime::fromMSecsSinceEpoch (tally.sinceMs (), Qt::UTC).toString ("hh:mm").toStdString ()
                  << " UTC (ultimo " << call.toStdString () << " "
                  << (have.isEmpty () ? "assente" : have.toStdString ()) << " -> " << grid.toStdString () << ")");
        break;
      case nbm::LogTally::Say::Quiet:
        break;
      }
    rememberLearned (call, grid);
    return true;
  }

  void G7Locator::tick ()
  {
    // IC8TEM-Claude (22/12, voce 551, seconda revisione): primo caricamento di CALL3.TXT caduto. Il nuovo tentativo dopo
    // 60 s lo chiedeva solo la fase tardiva: con quella spenta l'indice restava vuoto. Terza revisione: solo se e' caduto
    // per la memoria; un file che c'e' ma non si legge si riprova come prima, a richiesta
    if (loadFailed_) call3RetryIfFailed ();
    if (!enabled_ || busy_ || queue_.isEmpty ()) return;
    QStringList batch;
    while (batch.size () < 40 && !queue_.isEmpty ()) batch << queue_.takeFirst ();
    QStringList enc;
    for (auto const& c : batch) enc << QString::fromLatin1 (QUrl::toPercentEncoding (c));
    QNetworkRequest req {QUrl {QString {kApi} + enc.join (',')}};
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM (+https://github.com/ic8tem/NBMODES-IC8TEM)");
    busy_ = true;
    auto * reply = nam_->get (req);
    auto * timer = new QTimer {reply};
    timer->setSingleShot (true);
    connect (timer, &QTimer::timeout, reply, &QNetworkReply::abort);
    timer->start (30000);
    int const asked = batch.size ();
    connect (reply, &QNetworkReply::finished, this, [this, reply, asked] {
        busy_ = false;
        reply->deleteLater ();
        if (reply->error () != QNetworkReply::NoError)
          {
            status_ = "G7VRD: " + reply->errorString ();
            Q_EMIT statusChanged (status_);
            return;
          }
        auto const doc = QJsonDocument::fromJson (reply->readAll ());
        int n = 0;
        if (doc.isObject ())
          {
            auto const o = doc.object ();
            for (auto it = o.begin (); it != o.end (); ++it)
              {
                auto const loc = pick_value (it.value ());
                if (loc.isEmpty ()) continue;
                auto const call = it.key ().toUpper ();
                QString have; bool pinned = false;
                int const len = index_ ? index_->lookup (call, &have, &pinned) : 0;
                if (pinned || len == 6) continue;
                if (len == 4 && !loc.startsWith (have)) continue;
                learned_.insert (call, loc);
                overlay_.insert (call, loc);
                ++n;
              }
          }
        status_ = QString {"G7VRD: %1 chiesti, %2 locatori a 6 caratteri"}.arg (asked).arg (n);
        Q_EMIT statusChanged (status_);
      });
  }

  void G7Locator::flush ()
  {
    if (neuron_.dirty) neuron_.save (neuronFile ());   // IC8TEM-Claude (5/12, C15): ogni 10 minuti
    // voce 492: neanche mentre scrive ancora la chiusura della finestra di prima (cambio di configurazione oltre i 30 s)
    if (learned_.isEmpty () || writing_ || (canWrite && !canWrite ()) || !closeWrite ().isFinished ()) return;
    // IC8TEM-Claude (18/12, voce 486, IC8TEM: «Ogni ora e alla chiusura»): CALL3.TXT (20 MB) si rilegge e si riscrive
    // tutto a ogni salvataggio: prima ogni 10 minuti (0,4-1 s di disco meccanico e un picco di RAM ogni volta), ora al piu'
    // una volta l'ora; alla chiusura sempre (flushAtClose, voce 487). I locatori in attesa valgono subito lo stesso
    // (overlay_); se il PC si spegne di colpo si perde al piu' un'ora di locatori imparati, che tornano dalle decodifiche
    // (revisione: l'ora riparte solo da un salvataggio riuscito; se non riesce si riprova al giro dopo, 10 minuti)
    // voce 492: i locatori ripresi da CALL3-in-attesa.txt non aspettano l'ora
    if (!call3SaveDue (!learned_.isEmpty (), call3Saved_.elapsed (), leftovers_)) return;
    writing_ = true;
    // voce 447 A6: indice e nominativi di questo salvataggio; il file scritto da un salvataggio prima non vale piu'
    ownSize_ = ownMs_ = -2;
    flushIndex_ = index_.get ();
    flushKeys_.clear ();
    for (auto it = learned_.cbegin (); it != learned_.cend (); ++it) flushKeys_.insert (it.key ().trimmed ().toUpper ());
    auto const path = path_;
    auto const batch = learned_;
    learned_.clear ();
    // IC8TEM-Claude T1 (4/12): il thread restituisce anche le voci cambiate; se il file era gia' nella forma
    // scritta da applyLearned l'indice si aggiorna solo li' (Call3Index::patch) invece di rileggere tutto CALL3.TXT.
    // Con 0 voci entrate il file non e' stato toccato e non si rilegge (prima si rileggeva lo stesso).
    auto * watcher = new QFutureWatcher<FlushResult> {this};
    connect (watcher, &QFutureWatcher<FlushResult>::finished, this, [this, watcher, batch] {
        auto const r = nbm::safeResult (*watcher, FlushResult {}, "Salvataggio dei locatori in CALL3.TXT");   // voce 551: n = -1
        watcher->deleteLater ();
        writing_ = false;
        flushBatch_.clear ();   // voce 486
        if (r.n >= 0) call3Saved_.restart ();   // voce 486 (revisione): l'ora conta dall'ultimo salvataggio riuscito
        // voce 492: i locatori ripresi all'avvio erano in questo lotto (stavano in learned_ dal costruttore, e un lotto
        // non riuscito torna tutto in learned_): ora sono in CALL3.TXT e il thread ha gia' tolto il file
        if (r.n >= 0 && leftovers_)
          {
            leftovers_ = false;
            // revisione avversaria: CALL3.TXT puo' aver gia' avuto di meglio (6 caratteri dall'aggiornamento quotidiano,
            // voce a mano) e allora apply_learned ha saltato il locatore ripreso: da qui risponde l'indice (corretto sul
            // posto o riletto), non overlay_ col locatore ripreso, se nel frattempo non e' cambiato
            for (auto it = resumed_.cbegin (); it != resumed_.cend (); ++it)
              {
                auto const o = overlay_.constFind (it.key ());
                if (o != overlay_.cend () && o.value () == (it.value ().startsWith ('!') ? it.value ().mid (1) : it.value ()))
                  overlay_.remove (it.key ());
              }
            resumed_.clear ();
            LOG_INFO ("CALL3: locatori della chiusura di prima scritti in CALL3.TXT, " << call3pending::fileName ().toStdString ()
                      << " tolto");
          }
        if (r.n < 0) {for (auto it = batch.cbegin (); it != batch.cend (); ++it) learned_.insert (it.key (), it.value ());}
        else if (r.n > 0)
          {
            // se un caricamento e' in corso si fa come prima (reloadIndex non fa nulla e vale il suo risultato)
            // IC8TEM-Claude T1 (4/12, revisione): si corregge solo se index_ e' gia' il risultato dell'ultimo
            // caricamento (caricamento finito ma segnale finished non ancora arrivato: si ricarica come prima)
            QString t1Index;   // IC8TEM-Claude (4/12, T1 misura): come si e' aggiornato l'indice
            // IC8TEM-Claude (16/12, voce 419): e solo se l'indice era fatto dal file che il thread ha letto
            if (r.patchable && index_ && !loader_.isRunning () && loader_.future ().isFinished ()
                && index_ == nbm::safeResult (loader_, std::shared_ptr<Call3Index> {}, "Indice di CALL3.TXT") && index_->stampSize == r.preSize && index_->stampMs == r.preMs)
              {
                QElapsedTimer t;
                t.start ();
                index_->patch (r.changes, r.gridCounts);
                index_->stampSize = r.stampSize;   // IC8TEM-Claude (16/12, voce 419)
                index_->stampMs = r.stampMs;
                t1Index = QString {"indice corretto sul posto in %1 ms"}.arg (t.elapsed ());
              }
            else
              {
                // voce 447 A6: file scritto da noi partendo dal file dell'indice: fino alla rilettura call3Grid risponde
                // dall'indice di prima (via veloce: stampSize >= 0; la via vecchia non lo imposta)
                if (r.stampSize >= 0 && index_ && index_->stampSize == r.preSize && index_->stampMs == r.preMs)
                  {
                    ownSize_ = r.stampSize;
                    ownMs_ = r.stampMs;
                  }
                reloadIndex ();
                t1Index = "indice riletto da capo (" + (!r.patchable ? (r.t1IndexWhy.isEmpty () ? QString {"via completa"} : r.t1IndexWhy)
                                                       : index_ && !loader_.isRunning () && index_ == nbm::safeResult (loader_, std::shared_ptr<Call3Index> {}, "Indice di CALL3.TXT")
                                                       ? QString {"file cambiato dopo il caricamento dell'indice"}
                                                       : QString {"caricamento dell'indice in corso"}) + ")";
              }
            LOG_INFO ("T1 CALL3: aggiornamento " << (r.t1Fast ? "via veloce" : "via completa") << " in " << r.t1Ms << " ms, "
                      << r.t1Lines << " righe (" << QString::number (r.t1Bytes / 1048576.0, 'f', 1).toStdString () << " MB), "
                      << r.n << " cambiate" << (r.t1Fast ? std::string {} : ", motivo: " + r.t1Why.toStdString ())
                      << "; " << t1Index.toStdString ());
          }
        else if (r.n == 0)   // IC8TEM-Claude (4/12, T1 misura): file non toccato
          LOG_INFO ("T1 CALL3: aggiornamento " << (r.t1Fast ? "via veloce" : "via completa") << " in " << r.t1Ms << " ms, "
                    << r.t1Lines << " righe, 0 cambiate, file e indice non toccati");
        else   // IC8TEM-Claude (4/12, T1 misura)
          LOG_INFO ("T1 CALL3: aggiornamento non riuscito in " << r.t1Ms << " ms (CALL3.TXT non leggibile o non scrivibile), si riprova");
      });
    flushBatch_ = batch;   // voce 486 (revisione): per flushAtClose
    auto const resumed = leftovers_ ? resumed_ : QHash<QString, QString> {};   // voce 492 (revisione)
    watcher->setFuture (QtConcurrent::run ([path, batch, resumed] {
        FlushResult r;
        QElapsedTimer t;   // IC8TEM-Claude (4/12, T1 misura)
        t.start ();
        r.n = apply_learned (path, batch, &r);
        r.t1Ms = t.elapsed ();
        // voce 492: scritti: se c'e' CALL3-in-attesa.txt, i suoi nominativi di questo lotto non servono piu'
        if (r.n >= 0) settlePending (path, batch, resumed);
        return r;
      }));
    flushFuture_ = QFuture<void> {watcher->future ()};
  }

  // IC8TEM-Claude (17/12, voce 487, IC8TEM: «cerca prima eventuali fonti di blocco del programma e prova a correggerle»,
  // registro di IC8TEM del 17/12, ore UTC): ogni chiusura restava ferma 3,4-5,1 s nel thread della finestra fra
  // «RETI: apprendimento salvato» e decoder.shutdown (06:44:35.98 -> 06:44:41.09; uguale alle 06:52 e il 16/12 alle
  // 22:47). Era flushNow: riscrive CALL3.TXT (20 MB, 1,27 milioni di righe; «via veloce in 2516-3149 ms» sull'i7) e su un
  // PC vecchio con disco lento puo' durare molto di piu', con la finestra bianca e chi chiude da Gestione attivita'.
  // Qui la scrittura va nel thread di sottofondo: la finestra si chiude subito e il processo aspetta la fine della
  // scrittura in ~QCoreApplication (che attende il pool globale dei thread). Il file si scrive con QSaveFile: se il
  // processo venisse ucciso a meta', CALL3.TXT resta quello di prima. Il lambda non tocca this (apply_learned e' libera).
  void G7Locator::flushAtClose (QFuture<void> update)
  {
    if (neuron_.dirty) neuron_.save (neuronFile ());   // piccolo: resta qui
    writeLearnedFile ();   // parte 3: CALL3-imparati.txt, anche lui in sottofondo
    // IC8TEM-Claude (18/12, voce 486, revisione avversaria): col salvataggio ogni ora i locatori in attesa possono
    // essere un'ora di lavoro. Se un salvataggio orario e' in corso la chiusura non si salta piu' (prima la finestra
    // non chiamava flushAtClose): il thread di chiusura aspetta quello orario e ripete anche il suo lotto (se e' gia'
    // scritto non cambia niente; se non e' riuscito, va scritto ora: il G7Locator che lo rimetteva in coda non c'e' piu')
    auto batch = learned_;
    if (writing_)
      for (auto it = flushBatch_.cbegin (); it != flushBatch_.cend (); ++it)
        if (!batch.contains (it.key ())) batch.insert (it.key (), it.value ());
    if (batch.isEmpty ()) return;
    auto const path = path_;
    learned_.clear ();
    leftovers_ = false;   // voce 492: se c'erano, sono nel lotto e quindi anche in CALL3-in-attesa.txt
    // IC8TEM-Claude (18/12, voce 492, IC8TEM: «File a parte»): prima di tutto il lotto va in CALL3-in-attesa.txt, qui e
    // subito (pochi kB: 4-7 ms misurati in --test-mode sull'i7), non nel thread: sui PC con 2 core il pool dei thread puo' essere
    // occupato dal salvataggio orario e dall'aggiornamento quotidiano, e il thread di chiusura partirebbe troppo tardi.
    // Se poi la scrittura in CALL3.TXT non finisce entro i 30 s di main.cpp, i locatori entrano al prossimo avvio
    {
      QElapsedTimer t;
      t.start ();
      bool const ok = savePending (path, batch);
      LOG_INFO ("CALL3: " << batch.size () << " locatori da scrivere alla chiusura, "
                << (ok ? "messi intanto in " : "NON messi in ") << call3pending::fileName ().toStdString ()
                << " in " << t.elapsed () << " ms");
    }
    // voce 486 (sessione generale): anche l'aggiornamento quotidiano in corso ('update'); il limite resta quello della
    // 487 (main.cpp aspetta closeWrite al massimo 30 s). Voce 492: e la chiusura della finestra di prima, se scrive
    // ancora (cambio di configurazione), cosi' le due non si incrociano su CALL3.TXT
    closeWrite () = writeAfter (path, batch, {writing_ ? flushFuture_ : QFuture<void> {}, update, closeWrite ()});
  }

  QFuture<void> G7Locator::writeAfter (QString const& path, QHash<QString, QString> const& learned,
                                       QList<QFuture<void>> const& waitFor)
  {
    // voce 492, solo nelle prove (--test-mode): PC lento simulato, la scrittura di chiusura tarda di tanti ms
    int const slowMs = QStandardPaths::isTestModeEnabled () ? qEnvironmentVariableIntValue ("NBM_TEST_CALL3_CLOSE_DELAY_MS") : 0;
    return QtConcurrent::run ([path, learned, waits = waitFor, slowMs] () mutable {
        // un QFuture vuoto risulta gia' finito. Voce 551: la scrittura si fa anche se il lavoro prima e' caduto
        for (auto& f : waits) nbm::safeWait (f, "CALL3.TXT");
        if (slowMs > 0) QThread::msleep (static_cast<unsigned long> (slowMs));
        // voce 492: scritti in CALL3.TXT (anche 0 cambiati: c'erano gia'): via dal file in attesa
        if (apply_learned (path, learned, nullptr) >= 0) settlePending (path, learned);
      });
  }

  // IC8TEM-Claude (18/12, voce 492, IC8TEM: «File a parte»): CALL3-in-attesa.txt. Lo toccano il thread della finestra
  // (avvio e chiusura) e i thread dei salvataggi: uno alla volta, cosi' una scrittura non cancella le righe dell'altra
  namespace
  {
    QMutex& pending_mutex () {static QMutex m; return m;}
    QString pending_path (QString const& call3Path) {return QFileInfo {call3Path}.absolutePath () + '/' + call3pending::fileName ();}
    // false = c'e' ma non si legge (antivirus): chi chiama non deve sovrascriverlo ne' cancellarlo alla cieca
    bool read_pending (QString const& file, QHash<QString, QString> * out)
    {
      out->clear ();
      QFile f {file};
      if (!f.exists ()) return true;
      if (!f.open (QIODevice::ReadOnly)) return false;
      *out = call3pending::parse (f.readAll ());
      return true;
    }
    bool write_pending (QString const& file, QHash<QString, QString> const& entries)
    {
      if (entries.isEmpty ()) return !QFile::exists (file) || QFile::remove (file);
      auto const bytes = call3pending::text (entries);
      QSaveFile sf {file};
      return sf.open (QIODevice::WriteOnly) && sf.write (bytes) == bytes.size () && sf.commit ();
    }
  }

  bool G7Locator::savePending (QString const& call3Path, QHash<QString, QString> const& batch)
  {
    QMutexLocker lock {&pending_mutex ()};
    auto const file = pending_path (call3Path);
    QHash<QString, QString> have;
    read_pending (file, &have);   // se non si legge si scrive almeno il lotto: e' quello che si perderebbe adesso
    return write_pending (file, call3pending::merge (have, batch));
  }

  void G7Locator::settlePending (QString const& call3Path, QHash<QString, QString> const& written,
                                 QHash<QString, QString> const& resumed)
  {
    QMutexLocker lock {&pending_mutex ()};
    auto const file = pending_path (call3Path);
    if (!QFile::exists (file)) return;   // il caso di sempre: niente da fare
    QHash<QString, QString> have;
    if (!read_pending (file, &have)) return;
    auto const rest = call3pending::remainder (have, written, resumed);
    if (rest.isEmpty () || rest != have) write_pending (file, rest);   // stesso contenuto: non si riscrive
  }

  QHash<QString, QString> G7Locator::loadPending (QString const& call3Path)
  {
    QMutexLocker lock {&pending_mutex ()};
    QHash<QString, QString> have;
    read_pending (pending_path (call3Path), &have);
    return have;
  }

  // IC8TEM-Claude (18/12, voce 492): i locatori ripresi all'avvio entrano con un salvataggio normale (flush: stesso
  // thread, stessa correzione dell'indice sul posto, stesso T1 nel registro) appena call3pending::startStep lo permette;
  // intanto si riprova quando l'indice e' pronto (anche dopo l'aggiornamento quotidiano) e ogni 15 s
  void G7Locator::applyLeftovers ()
  {
    if (leftoversTimer_) leftoversTimer_->stop ();
    // con un salvataggio in corso (writing_) i locatori ripresi sono nel suo lotto: si aspetta il suo esito (riuscito:
    // leftovers_ diventa falso; non riuscito: tornano in learned_ e si riprova)
    switch (call3pending::startStep (leftovers_, call3Ready () && !loader_.isRunning (), writing_,
                                     canWrite && !canWrite (), !closeWrite ().isFinished ()))
      {
      case call3pending::Step::Nothing:
        return;
      case call3pending::Step::Wait:
        if (!leftoversTimer_)
          {
            leftoversTimer_ = new QTimer {this};
            leftoversTimer_->setSingleShot (true);
            connect (leftoversTimer_, &QTimer::timeout, this, &G7Locator::applyLeftovers);
          }
        leftoversTimer_->start (call3pending::kRetryMs);
        return;
      case call3pending::Step::Write:
        // revisione avversaria: dopo un cambio di configurazione oltre i 30 s la chiusura della finestra di prima puo'
        // aver scritto lei questi locatori e tolto il file: niente rilettura di 20 MB per 0 cambi, restano in learned_
        // per il salvataggio orario
        if (loadPending (path_).isEmpty ()) {leftovers_ = false; resumed_.clear (); return;}
        flush ();
        return;
      }
  }

  // IC8TEM-Claude (17/12, voce 487, revisione avversaria): la scrittura di chiusura non deve incrociarsi con un'altra
  // istanza appena avviata (il blocco dell'istanza si toglieva prima), con la finestra nuova del cambio di
  // configurazione (stesso processo) ne' essere tagliata dall'uscita forzata della voce 479 (TerminateProcess)
  QFuture<void>& G7Locator::closeWrite ()
  {
    static QFuture<void> f;
    return f;
  }

  bool G7Locator::waitCloseWrite (int ms)
  {
    auto& f = closeWrite ();
    if (f.isFinished ()) return true;
    QElapsedTimer t;
    t.start ();
    while (!f.isFinished () && t.elapsed () < ms) QThread::msleep (20);
    if (f.isFinished ()) return true;
    // IC8TEM-Claude (17/12, voce 487, IC8TEM: «Fino a 30 s»): QSaveFile sostituisce CALL3.TXT solo a scrittura
    // completa; chi chiama decide se uscire (main.cpp) o andare avanti (cambio di configurazione: la scrittura arriva)
    LOG_WARN ("CALL3.TXT: salvataggio di chiusura non finito dopo " << ms / 1000 << " s (voce 492: i locatori restano in "
              << call3pending::fileName ().toStdString () << " ed entrano al prossimo avvio)");
    return false;
  }

  // IC8TEM-Claude T1 (4/12): il corpo e' passato in apply_learned (sopra): via veloce riga per riga quando il file
  // e' gia' nella forma scritta qui, altrimenti la via vecchia identica. Vale anche per flushNow alla chiusura.
  int G7Locator::applyLearned (QString const& path, QHash<QString, QString> const& learned)
  {
    return apply_learned (path, learned, nullptr);
  }
}
