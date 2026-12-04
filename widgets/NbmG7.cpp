#include "NbmG7.hpp"
#include "Logger.hpp"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QElapsedTimer>   // IC8TEM-Claude (4/12, T1 misura)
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
#include <QTimer>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <cstring>

namespace
{
  char const * const kManual  = "// [LIVETROPOVHF-MANUALI]";
  char const * const kCluster = "// [LIVETROPOVHF-CLUSTER]";
  char const * const kBody    = "// [LIVETROPOVHF-FONTI]";
  char const * const kApi     = "https://api.g7vrd.co.uk/v1/locators/by-callsign/";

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
  };

  bool save_call3 (QString const& path, QByteArray const& out)
  {
    QFile::setPermissions (path, QFile::permissions (path) | QFileDevice::WriteOwner);
    QSaveFile sf {path};
    return sf.open (QIODevice::WriteOnly) && sf.write (out) == out.size () && sf.commit ();
  }

  // IC8TEM-Claude T1 (4/12): via veloce. Restituisce -2 se 'data' non e' esattamente quello che la via vecchia
  // riscriverebbe senza voci imparate (testa, marcatori esatti, righe gia' pulite, blocco FONTI in ordine di QMap
  // senza doppioni ne' nominativi a mano/cluster, nessun \r, ultima riga chiusa da \n): solo allora l'uscita della
  // via vecchia e' il file stesso con le voci imparate inserite o cambiate al loro posto, ed e' quello che si scrive qui.
  int apply_fast (QByteArray const& data, QHash<QString, QString> const& learned, QByteArray& out, FlushResult& fr)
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
    out.reserve (data.size () + learned.size () * 24 + 4096);
    auto put = [&out] (QString const& s) {out += s.toLatin1 (); out += '\n';};
    // voce del blocco FONTI che entra o cambia: stessa riga della via vecchia, annotata per l'indice
    auto change = [&] (QString const& key, QString const& oldGrid, QString const& value) {
        QString const text = key + ',' + value + ",,,";
        put (text);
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
    int where = 0;                                 // 0 testa, 1 a mano, 2 cluster, 3 fonti
    QString prev, call, grid;
    int pos = 0;
    while (pos < data.size ())
      {
        int const nl = data.indexOf ('\n', pos);   // c'e' sempre: il file finisce con \n
        QString const raw = QString::fromLatin1 (data.constData () + pos, nl - pos);
        pos = nl + 1;
        QString const t = raw.trimmed ();
        int const m = t == kManual ? 1 : t == kCluster ? 2 : t == kBody ? 3 : 0;
        if (m)
          {
            if (m != where + 1 || raw != t) return slow ("marcatori fuori ordine o con spazi");
            where = m;
            put (raw);
            continue;
          }
        if (t.isEmpty ()) return slow ("riga vuota");   // la via vecchia toglie le righe vuote
        if (where == 0)
          {
            // una riga valida in testa entra nell'indice di load: allora si rilegge tutto, come prima
            if (split_line (raw, call, grid)) {patchable = false; fr.t1IndexWhy = "riga valida prima dei marcatori";}   // IC8TEM-Claude (4/12, T1 misura): motivo
            put (raw);
            continue;
          }
        if (!split_line (raw, call, grid)) return slow ("riga non valida dopo i marcatori");
        if (where != 3)
          {
            if (raw != t) return slow ("riga a mano o cluster con spazi");
            pinned << call;
            put (raw);
            continue;
          }
        if (pinned.contains (call) || (!prev.isEmpty () && !(prev < call)) || raw != call + ',' + grid + ",,,") return slow ("blocco FONTI non ordinato, doppione o riga non pulita");
        prev = call;
        insertBefore (&call);
        if (ki < keys.size () && keys[ki] == call)
          {
            QString const v = learned.value (keys[ki++]);
            if (v.startsWith ('!')) change (call, grid, v.mid (1));   // stazione spostata: si sostituisce
            else if (grid.size () == 4 && v.startsWith (grid)) change (call, grid, v);
            else put (raw);
          }
        else put (raw);
      }
    if (where != 3) return slow ("manca il blocco FONTI");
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
    int pos = 0;
    while (pos < data.size ())
      {
        int nl = data.indexOf ('\n', pos);
        if (nl < 0) nl = data.size ();
        int const c = data.indexOf (',', pos);
        if (c >= 0 && c < nl)
          {
            int e = data.indexOf (',', c + 1);
            if (e < 0 || e > nl) e = nl;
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
    {
      QFile in {path};
      if (!in.open (QIODevice::ReadOnly)) return -1;
      data = in.readAll ();
    }
    {
      FlushResult fr;
      QByteArray out;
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
          if (!save_call3 (path, out)) return -1;
          if (r)
            {
              out = QByteArray {};
              if (fr.patchable && !fr.gridCounts.isEmpty ()) count_grids (data, fr.gridCounts);
              fr.n = n;
              *r = std::move (fr);
            }
          return n;
        }
    }
    // via vecchia (file non nella forma attesa), invariata
    auto const text = QString::fromLatin1 (data);
    data = QByteArray {};
    QStringList head, manual, cluster;
    QMap<QString, QString> body;          // ordinato come in LIVETROPOVHF
    QSet<QString> pinned;
    bool const marked = text.contains (kManual) || text.contains (kBody);
    enum {Head, Manual, Cluster, Body} where = marked ? Head : Body;
    QString call, grid;
    for (auto raw : text.split ('\n'))
      {
        if (raw.endsWith ('\r')) raw.chop (1);
        auto const t = raw.trimmed ();
        if (t == kManual) {where = Manual; continue;}
        if (t == kCluster) {where = Cluster; continue;}
        if (t == kBody) {where = Body; continue;}
        if (where == Head) {if (!t.isEmpty ()) head << raw; continue;}
        if (!split_line (raw, call, grid)) continue;
        if (where == Manual) {manual << t; pinned << call;}
        else if (where == Cluster) {cluster << t; pinned << call;}
        else if (!body.contains (call) && !pinned.contains (call)) body.insert (call, grid);
      }
    if (!marked)
      head = QStringList {"// CALL3.TXT di NBMODES-IC8TEM (stesso formato e stesse regole di LIVETROPOVHF)", "//"};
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
    line (kManual);
    for (auto const& l : manual) line (l);
    line (kCluster);
    for (auto const& l : cluster) line (l);
    line (kBody);
    for (auto it = body.cbegin (); it != body.cend (); ++it) line (it.key () + ',' + it.value () + ",,,");
    if (!save_call3 (path, out)) return -1;
    return n;
  }
}

namespace nbm
{
  quint64 Call3Index::hash (QString const& call)
  {
    // FNV-1a a 64 bit sul nominativo in maiuscolo
    quint64 h = 1469598103934665603ULL;
    for (auto ch : call) {h ^= quint64 (ch.toUpper ().unicode ()); h *= 1099511628211ULL;}
    return h;
  }

  std::shared_ptr<Call3Index> Call3Index::load (QString const& path)
  {
    auto idx = std::make_shared<Call3Index> ();
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return idx;
    idx->entries_.reserve (1100000);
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
        idx->entries_.push_back (e);
      }
    std::stable_sort (idx->entries_.begin (), idx->entries_.end (),
                      [] (Entry const& a, Entry const& b) {return a.key < b.key;});
    // a parità di nominativo vale la prima voce (blocchi a mano e cluster sono in cima)
    idx->entries_.erase (std::unique (idx->entries_.begin (), idx->entries_.end (),
                                      [] (Entry const& a, Entry const& b) {return a.key == b.key;}),
                         idx->entries_.end ());
    idx->entries_.shrink_to_fit ();
    for (auto it = counts.cbegin (); it != counts.cend (); ++it)
      if (it.value () >= 50) idx->placeholders_.insert (it.key ());
    return idx;
  }

  int Call3Index::lookup (QString const& call, QString * grid, bool * pinned) const
  {
    auto const k = hash (call);
    auto it = std::lower_bound (entries_.begin (), entries_.end (), k,
                                [] (Entry const& e, quint64 key) {return e.key < key;});
    if (it == entries_.end () || it->key != k) return 0;
    if (grid) *grid = QString::fromLatin1 (it->grid, it->len);
    if (pinned) *pinned = it->pinned;
    return it->len;
  }

  // IC8TEM-Claude T1 (4/12): stesso risultato di load sul file appena scritto, senza rileggerlo. Le voci a mano e
  // del cluster (pinned) vengono prima nel file e load tiene la prima: non si toccano. Le nuove si fondono dal fondo,
  // con una sola reserve esatta (niente raddoppio della capacita' e niente buffer temporaneo).
  void Call3Index::patch (std::vector<std::pair<QString, QString>> const& changes, QHash<QString, int> const& gridCounts)
  {
    auto const byKey = [] (Entry const& a, Entry const& b) {return a.key < b.key;};
    std::vector<Entry> fresh;
    for (auto const& c : changes)
      {
        Entry e {hash (c.first), {}, quint8 (c.second.size ()), 0};
        std::memcpy (e.grid, c.second.toLatin1 ().constData (), std::min<int> (6, c.second.size ()));
        auto it = std::lower_bound (entries_.begin (), entries_.end (), e, byKey);
        if (it != entries_.end () && it->key == e.key) {if (!it->pinned) *it = e;}
        else fresh.push_back (e);
      }
    if (!fresh.empty ())
      {
        std::stable_sort (fresh.begin (), fresh.end (), byKey);
        fresh.erase (std::unique (fresh.begin (), fresh.end (), [] (Entry const& a, Entry const& b) {return a.key == b.key;}),
                     fresh.end ());
        std::ptrdiff_t i = std::ptrdiff_t (entries_.size ()) - 1;
        std::ptrdiff_t j = std::ptrdiff_t (fresh.size ()) - 1;
        entries_.reserve (entries_.size () + fresh.size ());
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
    connect (&loader_, &QFutureWatcher<std::shared_ptr<Call3Index>>::finished, this, [this] {
        index_ = loader_.result ();
      });
    connect (tick_, &QTimer::timeout, this, &G7Locator::tick);
    tick_->start (60 * 1000);
    connect (flushTimer_, &QTimer::timeout, this, &G7Locator::flush);
    flushTimer_->start (10 * 60 * 1000);
    reloadIndex ();
  }

  void G7Locator::reloadIndex ()
  {
    if (loader_.isRunning ()) return;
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
    if (index_->lookup (call) == 6) return;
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

  void G7Locator::observe (QString const& raw, QString const& rawGrid, QString const& period, int snr, bool lowConfidence)
  {
    if (!index_) return;
    auto const call = raw.trimmed ().toUpper ();
    auto const grid = rawGrid.trimmed ().toUpper ();
    if (call.size () < 3 || call.contains ('<') || (grid.size () != 4 && grid.size () != 6) || grid == QLatin1String ("RR73")) return;
    if (!valid_grid (grid.left (4)) || (grid.size () == 6 && !valid_grid (grid))) return;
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
    double const z = -3.5 + 1.1 * std::min<int> (6, m.periods.size ()) + 0.8 * std::min<int> (4, m.minutes.size ())
                     - 2.5 * m.low + 1.5 * (placeholder ? 1 : 0) + 0.4 * (snrMean > -20.0 ? 1 : 0);
    double const p = 1.0 / (1.0 + std::exp (-z));
    LOG_INFO ("LOCATORI " << call.toStdString () << ": probabilita' di cambio " << int (100 * p + 0.5) << "%"
              << (placeholder ? " (in CALL3 un segnaposto)" : ""));
    if (p >= 0.85 && m.periods.size () >= 2)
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
  void G7Locator::rememberLearned (QString const& call, QString const& grid)
  {
    QFileInfo const fi {path_};
    QString const file = fi.absolutePath () + "/CALL3-imparati.txt";
    QStringList lines;
    {
      QFile f {file};
      if (f.open (QIODevice::ReadOnly | QIODevice::Text))
        for (auto const& l : QString::fromLatin1 (f.readAll ()).split ('\n'))
          if (!l.trimmed ().isEmpty () && !l.startsWith (call + ',')) lines << l.trimmed ();
    }
    if (lines.isEmpty () || !lines.first ().startsWith ("//"))
      lines.prepend ("// Locatori cambiati imparati in aria da NBMODES-IC8TEM (nominativo,locatore,data UTC): valgono sopra le fonti");
    lines << call + ',' + grid + ',' + QDateTime::currentDateTimeUtc ().toString ("yyyy-MM-dd");
    QSaveFile sf {file};
    if (sf.open (QIODevice::WriteOnly | QIODevice::Text))
      {
        sf.write ((lines.join ('\n') + '\n').toLatin1 ());
        sf.commit ();
      }
  }

  void G7Locator::tick ()
  {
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
    if (learned_.isEmpty () || writing_ || (canWrite && !canWrite ())) return;
    writing_ = true;
    auto const path = path_;
    auto const batch = learned_;
    learned_.clear ();
    // IC8TEM-Claude T1 (4/12): il thread restituisce anche le voci cambiate; se il file era gia' nella forma
    // scritta da applyLearned l'indice si aggiorna solo li' (Call3Index::patch) invece di rileggere tutto CALL3.TXT.
    // Con 0 voci entrate il file non e' stato toccato e non si rilegge (prima si rileggeva lo stesso).
    auto * watcher = new QFutureWatcher<FlushResult> {this};
    connect (watcher, &QFutureWatcher<FlushResult>::finished, this, [this, watcher, batch] {
        auto const r = watcher->result ();
        watcher->deleteLater ();
        writing_ = false;
        if (r.n < 0) {for (auto it = batch.cbegin (); it != batch.cend (); ++it) learned_.insert (it.key (), it.value ());}
        else if (r.n > 0)
          {
            // se un caricamento e' in corso si fa come prima (reloadIndex non fa nulla e vale il suo risultato)
            // IC8TEM-Claude T1 (4/12, revisione): si corregge solo se index_ e' gia' il risultato dell'ultimo
            // caricamento (caricamento finito ma segnale finished non ancora arrivato: si ricarica come prima)
            QString t1Index;   // IC8TEM-Claude (4/12, T1 misura): come si e' aggiornato l'indice
            if (r.patchable && index_ && !loader_.isRunning () && loader_.future ().isFinished ()
                && index_ == loader_.result ())
              {
                QElapsedTimer t;
                t.start ();
                index_->patch (r.changes, r.gridCounts);
                t1Index = QString {"indice corretto sul posto in %1 ms"}.arg (t.elapsed ());
              }
            else
              {
                reloadIndex ();
                t1Index = "indice riletto da capo (" + (!r.patchable ? (r.t1IndexWhy.isEmpty () ? QString {"via completa"} : r.t1IndexWhy)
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
    watcher->setFuture (QtConcurrent::run ([path, batch] {
        FlushResult r;
        QElapsedTimer t;   // IC8TEM-Claude (4/12, T1 misura)
        t.start ();
        r.n = apply_learned (path, batch, &r);
        r.t1Ms = t.elapsed ();
        return r;
      }));
  }

  void G7Locator::flushNow ()
  {
    if (learned_.isEmpty ()) return;
    if (applyLearned (path_, learned_) >= 0) learned_.clear ();
  }

  // IC8TEM-Claude T1 (4/12): il corpo e' passato in apply_learned (sopra): via veloce riga per riga quando il file
  // e' gia' nella forma scritta qui, altrimenti la via vecchia identica. Vale anche per flushNow alla chiusura.
  int G7Locator::applyLearned (QString const& path, QHash<QString, QString> const& learned)
  {
    return apply_learned (path, learned, nullptr);
  }
}
