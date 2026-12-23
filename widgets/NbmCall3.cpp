#include "NbmCall3.hpp"
#include "NbmCall3Files.hpp"   // voce 673
#include "widgets/NbmSafeResult.hpp"   // IC8TEM-Claude (20/12, voce 551)

#include <QDataStream>
#include <QCoreApplication>
#include <QCryptographicHash>   // voce 566
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QMap>
#include <QSet>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTimer>
#include <QFutureWatcher>
#include <QPair>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <cstring>
#include <vector>

namespace
{
  char const * const kManual  = "// [LIVETROPOVHF-MANUALI]";
  char const * const kCluster = "// [LIVETROPOVHF-CLUSTER]";
  char const * const kBody    = "// [LIVETROPOVHF-FONTI]";
  // IC8TEM-Claude (8/12, IC8TEM: «estrai i locatori da qua ... metterai fissi nel database call3 questi»): locatori dai log
  // ADIF di IC8TEM, nel CALL3.TXT installato col programma; il blocco si rifa' da li' a ogni aggiornamento
  char const * const kFixed   = "// [NBMODES-FISSI]";

  bool valid_grid (QString const& g)
  {
    static QRegularExpression const re {"^[A-R]{2}[0-9]{2}([A-X]{2})?$"};
    return re.match (g).hasMatch ();
  }

  bool looks_like_call (QString const& c)
  {
    if (c.size () < 3 || c.size () > 16) return false;
    bool digit = false, letter = false;
    for (auto ch : c)
      {
        if (ch.isDigit ()) digit = true;
        else if (ch.isLetter ()) letter = true;
        else if (ch != '/') return false;
      }
    return digit && letter;
  }

  // IC8TEM-Claude (11/12, voce 180 = T1 #11, piano T1 secondo giro): le righe di un file una alla volta, come gli
  // elementi di QString::fromLatin1 (bytes).split ('\n') (anche l'ultimo pezzo, vuoto se il file finisce con a capo).
  // Prima l'aggiornamento giornaliero faceva per ogni file (CALL3.TXT ~21 MB, ~300.000 righe) una copia UTF-16
  // intera (~42 MB) e una QStringList con tutte le righe: picco grosso 30 s dopo l'avvio, insieme al logbook e
  // a LoTW. Ora resta in memoria una riga alla volta.
  template<typename F> void for_each_line (QByteArray const& bytes, F && f)
  {
    int const n = bytes.size ();
    int start = 0;
    for (;;)
      {
        int e = bytes.indexOf ('\n', start);
        if (e < 0) e = n;
        f (QString::fromLatin1 (bytes.constData () + start, e - start));
        if (e >= n) break;
        start = e + 1;
      }
  }

  // CALL3.TXT: CALL,LOCATORE,... con righe di commento //
  bool parse_line (QString const& raw, QString& call, QString& grid)
  {
    auto const line = raw.trimmed ();
    if (line.isEmpty () || line.startsWith ("//") || line.startsWith ("ZZZZ")) return false;
    auto const p = line.split (',');
    if (p.size () < 2) return false;
    call = p[0].trimmed ().toUpper ();
    grid = p[1].trimmed ().toUpper ();
    return looks_like_call (call) && valid_grid (grid);
  }

  // IC8TEM-Claude (20/12, voce 550): le voci valide una alla volta (f (call, grid)), nell'ordine del file; parse_call3 e
  // parse_grid_data (merge di prima) ne fanno la lista come prima
  template<typename F> void each_call3 (QByteArray const& bytes, F && f)
  {
    QString call, grid;
    for_each_line (bytes, [&] (QString const& raw) {if (parse_line (raw, call, grid)) f (call, grid);});
  }

  QList<QPair<QString, QString>> parse_call3 (QByteArray const& bytes)
  {
    QList<QPair<QString, QString>> r;
    each_call3 (bytes, [&] (QString const& c, QString const& g) {r << qMakePair (c, g);});
    return r;
  }

  // grid_data.bin di JTDX: qCompress di un QDataStream (quint32 righe, poi coppie di QString)
  template<typename F> void each_grid_data (QByteArray const& raw, F && f)
  {
    if (raw.size () <= 8 || static_cast<unsigned char> (raw[4]) != 0x78) return;
    auto const d = qUncompress (raw);
    if (d.isEmpty ()) return;
    QDataStream ds {d};
    ds.setByteOrder (QDataStream::BigEndian);
    quint32 rows = 0;
    ds >> rows;
    if (rows == 0 || rows > 2000000) return;
    for (quint32 i = 0; i < rows && !ds.atEnd (); ++i)
      {
        QString c, g;
        ds >> c >> g;
        if (ds.status () != QDataStream::Ok) break;
        c = c.trimmed ().toUpper ().remove ('<').remove ('>');
        g = g.trimmed ().toUpper ();
        if (looks_like_call (c) && valid_grid (g)) f (c, g);
      }
  }

  QList<QPair<QString, QString>> parse_grid_data (QByteArray const& raw)
  {
    QList<QPair<QString, QString>> r;
    each_grid_data (raw, [&] (QString const& c, QString const& g) {r << qMakePair (c, g);});
    return r;
  }

  // IC8TEM-Claude (20/12, voce 550, G1): una voce di CALL3 in 24 byte, senza allocazioni. Prima ogni voce era un nodo
  // di QHash o di QList con due QString (circa 130 byte in 3 allocazioni): con 1,3 milioni di nominativi in piu' copie
  // (file precedente, fonti, unione, chiavi ordinate) l'aggiornamento quotidiano portava la memoria impegnata della GUI
  // a +540 MB di picco (registri di IC8TEM del 15-17/12) e ne lasciava 20-40 MB, perche' l'heap di Windows non rende
  // i blocchi piccoli. I vettori grandi invece si rendono a Windows appena liberati.
  struct Call3Rec
  {
    char call[16];
    char grid[6];
    quint8 clen;
    quint8 glen;
  };

  // falso se il nominativo non sta nel Latin-1 (toUpper di qualche lettera accentata) o e' troppo lungo: allora si usa
  // la merge di prima, cosi' il testo resta lo stesso in ogni caso
  bool to_rec (QString const& c, QString const& g, Call3Rec& r)
  {
    if (c.size () > int (sizeof r.call) || g.size () > int (sizeof r.grid)) return false;
    std::memset (&r, 0, sizeof r);
    for (int i = 0; i < c.size (); ++i)
      {
        auto const u = c[i].unicode ();
        if (u > 0xFF) return false;
        r.call[i] = char (u);
      }
    for (int i = 0; i < g.size (); ++i)
      {
        auto const u = g[i].unicode ();
        if (u > 0xFF) return false;
        r.grid[i] = char (u);
      }
    r.clen = quint8 (c.size ());
    r.glen = quint8 (g.size ());
    return true;
  }

  // stesso ordine di QString::operator< sul Latin-1 (memcmp confronta byte senza segno; il piu' corto prima)
  bool rec_less (Call3Rec const& a, Call3Rec const& b)
  {
    int const c = std::memcmp (a.call, b.call, std::min (a.clen, b.clen));
    return c < 0 || (c == 0 && a.clen < b.clen);
  }

  bool rec_same (Call3Rec const& a, Call3Rec const& b)
  {
    return a.clen == b.clen && !std::memcmp (a.call, b.call, a.clen);
  }

  // ordina per nominativo tenendo una voce per nominativo: la prima del file (keepLast falso, come «if
  // (!merged.contains)») o l'ultima (vero, come QHash::insert)
  void sort_unique (std::vector<Call3Rec>& v, bool keepLast)
  {
    std::stable_sort (v.begin (), v.end (), rec_less);
    std::size_t w = 0;
    for (std::size_t i = 0; i < v.size (); )
      {
        std::size_t j = i + 1;
        while (j < v.size () && rec_same (v[i], v[j])) ++j;
        v[w++] = v[keepLast ? j - 1 : i];
        i = j;
      }
    v.resize (w);
  }

  QString num (int n) {return QLocale {QLocale::Italian}.toString (n);}
}

namespace nbm
{
  QList<Call3Source> Call3Updater::sources ()
  {
    return {
      {"WSJT-X Improved", "https://downloads.sourceforge.net/project/wsjt-x-improved/Additional%20Files/CALL3.TXT", false},
      {"W7GJ (EME)", "https://www.bigskyspaces.com/w7gj/CALL3.TXT", false},
      {"JTDX grid_data.bin", "https://downloads.sourceforge.net/project/jtdx/grid_data.bin", true},
    };
  }

  // IC8TEM-Claude (9/12, voce 87): il riepilogo (parts/summary) va nella barra di stato e nella finestra di fine
  // aggiornamento: testi in inglese con QCoreApplication::translate, prima restavano in italiano in ogni lingua
  Call3MergeResult Call3Updater::mergeReference (QList<Call3Source> const& srcs, QList<QByteArray> const& data,
                                                 QByteArray const& previous, QByteArray const& learned,
                                                 QByteArray const& fixed, QByteArray const& installed)
  {
    Call3MergeResult res;
    // file precedente: blocchi a mano e cluster tenuti così come sono, il resto come voci precedenti
    QStringList manual, cluster;
    QHash<QString, QString> prev;
    QSet<QString> pinned;     // nominativi dei blocchi a mano e cluster: compaiono una volta sola
    enum {Head, Manual, Fixed, Cluster, Body} where = Head;
    bool marked = previous.contains (kManual) || previous.contains (kBody);
    QString call, grid;
    for_each_line (previous, [&] (QString raw)   // IC8TEM-Claude (11/12, voce 180 = T1 #11): riga per riga
      {
        if (raw.endsWith ('\r')) raw.chop (1);
        auto const t = raw.trimmed ();
        // IC8TEM-Claude (8/12): i segnaposto di LIVETROPOVHF hanno una spiegazione dopo («// [LIVETROPOVHF-MANUALI] voci
        // inserite a mano...»): prima il confronto esatto non li riconosceva e il file precedente si perdeva
        if (t.startsWith (kManual)) {where = Manual; return;}
        if (t.startsWith (kFixed)) {where = Fixed; return;}   // si rifa' dal CALL3.TXT installato col programma
        if (t.startsWith (kCluster)) {where = Cluster; return;}
        if (t.startsWith (kBody)) {where = Body; return;}
        if (!parse_line (raw, call, grid)) return;
        if (marked && where == Manual) {manual << t; pinned << call;}
        else if (marked && where == Cluster) {cluster << t; pinned << call;}
        else if (!marked || where == Body) prev.insert (call, grid);
      });
    // locatori fissi: sotto le voci a mano, sopra cluster e fonti
    QMap<QString, QString> fixedMap;
    for (auto const& e : parse_call3 (fixed))
      if (!pinned.contains (e.first)) fixedMap.insert (e.first, e.second);
    if (!fixedMap.isEmpty ())
      {
        QStringList keep;
        for (auto const& l : cluster)
          if (parse_line (l, call, grid) && fixedMap.contains (call)) continue; else keep << l;
        cluster = keep;
        for (auto it = fixedMap.cbegin (); it != fixedMap.cend (); ++it) pinned << it.key ();
      }

    QHash<QString, QString> merged;
    merged.reserve (1100000);
    QStringList parts;
    for (int i = 0; i < srcs.size (); ++i)
      {
        auto const& s = srcs[i];
        auto const bytes = i < data.size () ? data[i] : QByteArray {};
        if (bytes.isEmpty ()) {parts << QCoreApplication::translate ("nbm::Call3Updater", "%1: download failed").arg (s.name); continue;}
        auto const list = s.binary ? parse_grid_data (bytes) : parse_call3 (bytes);
        if (list.size () < 300) {parts << QCoreApplication::translate ("nbm::Call3Updater", "%1: invalid file").arg (s.name); continue;}
        int added = 0;
        for (auto const& e : list)
          if (!merged.contains (e.first)) {merged.insert (e.first, e.second); ++added;}
        parts << QCoreApplication::translate ("nbm::Call3Updater", "%1: %2 (%3 new)").arg (s.name, num (list.size ()), num (added));
      }
    // IC8TEM-Claude (8/12, IC8TEM: «tutti i dati che ti sto mettendo adesso li traduci ed aggiorni il call3 che ti porti
    // nelle installazioni. non voglio altri files testuali. solo call3.txt»): il CALL3.TXT installato col programma (dentro
    // anche vhf.csv e il call3.txt di JTDX) viene dopo le fonti scaricate e prima del file precedente; basta anche senza rete
    if (!installed.isEmpty ())
      {
        int added = 0;
        auto const list = parse_call3 (installed);
        for (auto const& e : list)
          if (!merged.contains (e.first)) {merged.insert (e.first, e.second); ++added;}
        parts << QCoreApplication::translate ("nbm::Call3Updater", "NBMODES CALL3.TXT: %1 (%2 new)").arg (num (list.size ()), num (added));
      }
    if (merged.size () < 50000)
      {
        res.summary = QCoreApplication::translate ("nbm::Call3Updater", "sources unreachable or too small: ") + parts.join ("; ");
        return res;
      }
    int kept = 0, six = 0;
    for (auto it = prev.cbegin (); it != prev.cend (); ++it)
      {
        auto m = merged.find (it.key ());
        if (m == merged.end ()) {merged.insert (it.key (), it.value ()); ++kept;}
        else if (m.value ().size () == 4 && it.value ().size () == 6 && it.value ().startsWith (m.value ()))
          {m.value () = it.value (); ++six;}
      }
    parts << QCoreApplication::translate ("nbm::Call3Updater", "from the previous CALL3.TXT: %1 (+%2 with 6 characters)").arg (num (kept), num (six));

    // C15: locatori cambiati confermati in aria (CALL3-imparati.txt), sopra le fonti, per due anni
    {
      int applied = 0;
      auto const limit = QDate::currentDate ().addYears (-2);
      for (auto const& raw : QString::fromLatin1 (learned).split ('\n'))
        {
          auto const t = raw.trimmed ();
          if (t.isEmpty () || t.startsWith ("//")) continue;
          auto const p = t.split (',');
          if (p.size () < 2) continue;
          auto const c = p[0].trimmed ().toUpper (), g = p[1].trimmed ().toUpper ();
          if (!looks_like_call (c) || !valid_grid (g) || pinned.contains (c)) continue;
          auto const d = QDate::fromString (p.value (2).trimmed (), "yyyy-MM-dd");
          if (d.isValid () && d < limit) continue;
          merged.insert (c, g);
          ++applied;
        }
      if (applied) parts << QCoreApplication::translate ("nbm::Call3Updater", "locators learned on the air: %1").arg (num (applied));
    }
    for (auto const& c : pinned) merged.remove (c);

    QStringList keys = merged.keys ();
    std::sort (keys.begin (), keys.end ());
    auto const now = QDateTime::currentDateTimeUtc ();
    int const total = keys.size () + pinned.size ();
    QByteArray out;
    out.reserve (keys.size () * 16 + 4096);
    auto line = [&out] (QString const& s) {out += s.toLatin1 (); out += '\n';};
    line ("// CALL3.TXT di NBMODES-IC8TEM, riscritto il " + now.toString ("yyyy-MM-dd HH:mm") + " UTC (stesso formato e stesse regole di LIVETROPOVHF)");
    line ("// Version: NBMODES " + now.toString ("yyyy-MM-dd"));
    line ("// Fonti, in ordine di precedenza: voci a mano, locatori fissi di NBMODES (log di IC8TEM), correzioni dal cluster, WSJT-X Improved (DG2YCB), CALL3.TXT EME di W7GJ, grid_data.bin di JTDX; poi le voci del CALL3.TXT precedente e i locatori imparati");
    if (!fixedMap.isEmpty ()) parts << QCoreApplication::translate ("nbm::Call3Updater", "fixed locators: %1").arg (num (fixedMap.size ()));
    line ("// " + parts.join (" - "));
    line (QString {"// Contains %1 unique callsigns."}.arg (total));
    line ("//");
    line (kManual);
    for (auto const& l : manual) line (l);
    line (kFixed);
    for (auto it = fixedMap.cbegin (); it != fixedMap.cend (); ++it) line (it.key () + ',' + it.value () + ",,,");
    line (kCluster);
    for (auto const& l : cluster) line (l);
    line (kBody);
    for (auto const& k : keys) line (k + ',' + merged.value (k) + ",,,");
    res.ok = true;
    res.count = total;
    res.summary = parts.join (" - ");
    res.text = out;
    return res;
  }

  // IC8TEM-Claude (20/12, voce 550, G1): stesse regole e stesso testo di mergeReference (la merge di prima), con le voci
  // in vettori di Call3Rec ordinati per nominativo invece che in QHash e QList di QString. Precedenze come prima: fonti
  // nell'ordine (la prima voce vince), poi il CALL3.TXT installato, poi il file precedente (l'ultima voce del file vince;
  // aggiunge i mancanti e allunga a 6 caratteri un locatore di 4 che estende), poi i locatori imparati (vincono su tutto,
  // l'ultima riga vince), infine via i nominativi fissati. La prova test_nbm_call3_lookup confronta i due testi.
  Call3MergeResult Call3Updater::merge (QList<Call3Source> const& srcs, QList<QByteArray> const& data,
                                        QByteArray const& previous, QByteArray const& learned, QByteArray const& fixed,
                                        QByteArray const& installed)
  {
    bool exotic = false;
    auto rec = [&exotic] (QString const& c, QString const& g, Call3Rec& r) {
      if (to_rec (c, g, r)) return true;
      exotic = true;
      return false;
    };
    auto fallback = [&] {return mergeReference (srcs, data, previous, learned, fixed, installed);};

    Call3MergeResult res;
    // file precedente: blocchi a mano e cluster tenuti così come sono, il resto come voci precedenti
    QStringList manual, cluster;
    std::vector<Call3Rec> prev;
    QSet<QString> pinned;     // nominativi dei blocchi a mano e cluster: compaiono una volta sola
    enum {Head, Manual, Fixed, Cluster, Body} where = Head;
    bool marked = previous.contains (kManual) || previous.contains (kBody);
    QString call, grid;
    for_each_line (previous, [&] (QString raw)
      {
        if (raw.endsWith ('\r')) raw.chop (1);
        auto const t = raw.trimmed ();
        if (t.startsWith (kManual)) {where = Manual; return;}
        if (t.startsWith (kFixed)) {where = Fixed; return;}
        if (t.startsWith (kCluster)) {where = Cluster; return;}
        if (t.startsWith (kBody)) {where = Body; return;}
        if (!parse_line (raw, call, grid)) return;
        if (marked && where == Manual) {manual << t; pinned << call;}
        else if (marked && where == Cluster) {cluster << t; pinned << call;}
        else if (!marked || where == Body)
          {
            Call3Rec r;
            if (rec (call, grid, r)) prev.push_back (r);
          }
      });
    if (exotic) return fallback ();
    // locatori fissi: sotto le voci a mano, sopra cluster e fonti
    QMap<QString, QString> fixedMap;
    for (auto const& e : parse_call3 (fixed))
      if (!pinned.contains (e.first)) fixedMap.insert (e.first, e.second);
    if (!fixedMap.isEmpty ())
      {
        QStringList keep;
        for (auto const& l : cluster)
          if (parse_line (l, call, grid) && fixedMap.contains (call)) continue; else keep << l;
        cluster = keep;
        for (auto it = fixedMap.cbegin (); it != fixedMap.cend (); ++it) pinned << it.key ();
      }

    std::vector<Call3Rec> merged;   // ordinato per nominativo, una voce per nominativo
    // aggiunge le voci di una fonte (nell'ordine del file): vince la prima voce, e chi c'e' gia' in merged; da' i nuovi
    auto absorb = [&merged] (std::vector<Call3Rec>& list) {
      sort_unique (list, false);
      std::vector<Call3Rec> out;
      out.reserve (merged.size () + list.size ());
      int added = 0;
      auto a = merged.cbegin ();
      auto b = list.cbegin ();
      while (a != merged.cend () || b != list.cend ())
        {
          if (b == list.cend () || (a != merged.cend () && rec_less (*a, *b))) out.push_back (*a++);
          else if (a == merged.cend () || rec_less (*b, *a)) {out.push_back (*b++); ++added;}
          else {out.push_back (*a++); ++b;}
        }
      merged.swap (out);
      return added;
    };
    QStringList parts;
    for (int i = 0; i < srcs.size (); ++i)
      {
        auto const& s = srcs[i];
        auto const bytes = i < data.size () ? data[i] : QByteArray {};
        if (bytes.isEmpty ()) {parts << QCoreApplication::translate ("nbm::Call3Updater", "%1: download failed").arg (s.name); continue;}
        std::vector<Call3Rec> list;
        int n = 0;
        auto add = [&] (QString const& c, QString const& g) {
          ++n;
          Call3Rec r;
          if (rec (c, g, r)) list.push_back (r);
        };
        if (s.binary) each_grid_data (bytes, add); else each_call3 (bytes, add);
        if (exotic) return fallback ();
        if (n < 300) {parts << QCoreApplication::translate ("nbm::Call3Updater", "%1: invalid file").arg (s.name); continue;}
        int const added = absorb (list);
        parts << QCoreApplication::translate ("nbm::Call3Updater", "%1: %2 (%3 new)").arg (s.name, num (n), num (added));
      }
    // il CALL3.TXT installato col programma dopo le fonti scaricate e prima del file precedente (8/12)
    if (!installed.isEmpty ())
      {
        std::vector<Call3Rec> list;
        int n = 0;
        each_call3 (installed, [&] (QString const& c, QString const& g) {
            ++n;
            Call3Rec r;
            if (rec (c, g, r)) list.push_back (r);
          });
        if (exotic) return fallback ();
        int const added = absorb (list);
        parts << QCoreApplication::translate ("nbm::Call3Updater", "NBMODES CALL3.TXT: %1 (%2 new)").arg (num (n), num (added));
      }
    if (merged.size () < 50000)
      {
        res.summary = QCoreApplication::translate ("nbm::Call3Updater", "sources unreachable or too small: ") + parts.join ("; ");
        return res;
      }
    int kept = 0, six = 0;
    {
      sort_unique (prev, true);
      std::vector<Call3Rec> out;
      out.reserve (merged.size () + prev.size ());
      auto a = merged.cbegin ();
      auto b = prev.cbegin ();
      while (a != merged.cend () || b != prev.cend ())
        {
          if (b == prev.cend () || (a != merged.cend () && rec_less (*a, *b))) out.push_back (*a++);
          else if (a == merged.cend () || rec_less (*b, *a)) {out.push_back (*b++); ++kept;}
          else
            {
              auto m = *a++;
              if (m.glen == 4 && b->glen == 6 && !std::memcmp (b->grid, m.grid, 4))
                {
                  std::memcpy (m.grid, b->grid, sizeof m.grid);
                  m.glen = 6;
                  ++six;
                }
              out.push_back (m);
              ++b;
            }
        }
      merged.swap (out);
      std::vector<Call3Rec> {}.swap (prev);
    }
    parts << QCoreApplication::translate ("nbm::Call3Updater", "from the previous CALL3.TXT: %1 (+%2 with 6 characters)").arg (num (kept), num (six));

    // C15: locatori cambiati confermati in aria (CALL3-imparati.txt), sopra le fonti, per due anni
    {
      int applied = 0;
      QHash<QString, QString> learnedMap;   // pochi: l'ultima riga vince, come merged.insert di prima
      auto const limit = QDate::currentDate ().addYears (-2);
      for (auto const& raw : QString::fromLatin1 (learned).split ('\n'))
        {
          auto const t = raw.trimmed ();
          if (t.isEmpty () || t.startsWith ("//")) continue;
          auto const p = t.split (',');
          if (p.size () < 2) continue;
          auto const c = p[0].trimmed ().toUpper (), g = p[1].trimmed ().toUpper ();
          if (!looks_like_call (c) || !valid_grid (g) || pinned.contains (c)) continue;
          auto const d = QDate::fromString (p.value (2).trimmed (), "yyyy-MM-dd");
          if (d.isValid () && d < limit) continue;
          learnedMap.insert (c, g);
          ++applied;
        }
      if (applied) parts << QCoreApplication::translate ("nbm::Call3Updater", "locators learned on the air: %1").arg (num (applied));
      if (!learnedMap.isEmpty ())
        {
          std::vector<Call3Rec> list;
          for (auto it = learnedMap.cbegin (); it != learnedMap.cend (); ++it)
            {
              Call3Rec r;
              if (rec (it.key (), it.value (), r)) list.push_back (r);
            }
          if (exotic) return fallback ();
          sort_unique (list, true);
          std::vector<Call3Rec> out;
          out.reserve (merged.size () + list.size ());
          auto a = merged.cbegin ();
          auto b = list.cbegin ();
          while (a != merged.cend () || b != list.cend ())
            {
              if (b == list.cend () || (a != merged.cend () && rec_less (*a, *b))) out.push_back (*a++);
              else if (a == merged.cend () || rec_less (*b, *a)) out.push_back (*b++);
              else {out.push_back (*b++); ++a;}   // il locatore imparato vince
            }
          merged.swap (out);
        }
    }
    {
      std::vector<Call3Rec> pins;
      for (auto const& c : pinned)
        {
          Call3Rec r;
          if (rec (c, QString {}, r)) pins.push_back (r);
        }
      if (exotic) return fallback ();
      sort_unique (pins, false);
      std::size_t w = 0;
      auto b = pins.cbegin ();
      for (std::size_t i = 0; i < merged.size (); ++i)
        {
          while (b != pins.cend () && rec_less (*b, merged[i])) ++b;
          if (b != pins.cend () && rec_same (*b, merged[i])) continue;
          merged[w++] = merged[i];
        }
      merged.resize (w);
    }

    auto const now = QDateTime::currentDateTimeUtc ();
    int const total = int (merged.size ()) + pinned.size ();
    QByteArray out;
    out.reserve (int (merged.size ()) * 16 + 4096);
    auto line = [&out] (QString const& s) {out += s.toLatin1 (); out += '\n';};
    line ("// CALL3.TXT di NBMODES-IC8TEM, riscritto il " + now.toString ("yyyy-MM-dd HH:mm") + " UTC (stesso formato e stesse regole di LIVETROPOVHF)");
    line ("// Version: NBMODES " + now.toString ("yyyy-MM-dd"));
    line ("// Fonti, in ordine di precedenza: voci a mano, locatori fissi di NBMODES (log di IC8TEM), correzioni dal cluster, WSJT-X Improved (DG2YCB), CALL3.TXT EME di W7GJ, grid_data.bin di JTDX; poi le voci del CALL3.TXT precedente e i locatori imparati");
    if (!fixedMap.isEmpty ()) parts << QCoreApplication::translate ("nbm::Call3Updater", "fixed locators: %1").arg (num (fixedMap.size ()));
    line ("// " + parts.join (" - "));
    line (QString {"// Contains %1 unique callsigns."}.arg (total));
    line ("//");
    line (kManual);
    for (auto const& l : manual) line (l);
    line (kFixed);
    for (auto it = fixedMap.cbegin (); it != fixedMap.cend (); ++it) line (it.key () + ',' + it.value () + ",,,");
    line (kCluster);
    for (auto const& l : cluster) line (l);
    line (kBody);
    for (auto const& r : merged)
      {
        out.append (r.call, r.clen);
        out += ',';
        out.append (r.grid, r.glen);
        out += ",,,\n";
      }
    res.ok = true;
    res.count = total;
    res.summary = parts.join (" - ");
    res.text = out;
    return res;
  }

  Call3Updater::Call3Updater (QNetworkAccessManager * nam, QString const& call3_path, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , path_ {call3_path}
  {
  }

  void Call3Updater::stopDownloads ()
  {
    stopped_ = true;
    if (reply_) reply_->abort ();   // finished arriva subito: si ferma li' (busy_ falso), senza riscrittura
  }

  void Call3Updater::start ()
  {
    if (busy_ || stopped_) return;
    busy_ = true;
    index_ = 0;
    data_.clear ();
    next ();
  }

  void Call3Updater::next ()
  {
    auto const srcs = sources ();
    if (index_ >= srcs.size ()) {done (); return;}
    QNetworkRequest req {QUrl {srcs[index_].url}};
    req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM (+https://github.com/ic8tem/NBMODES-IC8TEM)");
    auto * reply = nam_->get (req);
    reply_ = reply;
    auto * timer = new QTimer {reply};
    timer->setSingleShot (true);
    connect (timer, &QTimer::timeout, reply, &QNetworkReply::abort);
    timer->start (300000);   // IC8TEM-Claude (8/12, «allunga i tempi di timeout»): 5 minuti per fonte, come LIVETROPOVHF
    connect (reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater ();
        if (stopped_) {data_.clear (); busy_ = false; return;}   // voce 486: chiusura
        data_ << (reply->error () == QNetworkReply::NoError ? reply->readAll () : QByteArray {});
        ++index_;
        next ();
      });
  }

  QString Call3Updater::sourcesKey (QList<QByteArray> const& data, QString const& installed)
  {
    if (data.size () != sources ().size ()) return {};
    QCryptographicHash hash {QCryptographicHash::Sha1};
    for (auto const& d : data)
      {
        if (d.isEmpty ()) return {};   // una fonte non scaricata: si fonde come sempre
        hash.addData (QByteArray::number (d.size ()) + '|');
        hash.addData (d);
      }
    QFileInfo const fi {installed};
    return QStringLiteral ("1|%1|%2|%3|%4").arg (fixedRevision ()).arg (fi.exists () ? fi.size () : -1)
      .arg (fi.exists () ? fi.lastModified ().toMSecsSinceEpoch () : -1).arg (QString::fromLatin1 (hash.result ().toHex ()));
  }

  QString Call3Updater::mergeKey (QString const& sources, QByteArray const& call3)
  {
    if (sources.isEmpty ()) return {};
    return sources + '|' + QString::fromLatin1 (call3.left (qMax (0, call3.indexOf ('\n'))).trimmed ());
  }

  bool Call3Updater::writeEmeList (QString const& path, QList<QByteArray> const& data)
  {
    int constexpr eme = 1;   // W7GJ in sources ()
    if (data.size () <= eme) return false;
    QByteArray out {"// NBMODES-IC8TEM: nominativi EME (CALL3.TXT di W7GJ) per la deep search JT65, rifatto dall'aggiornamento di CALL3.TXT\n"};
    QSet<QString> seen;
    each_call3 (data[eme], [&] (QString const& c, QString const& g) {
        if (seen.contains (c)) return;
        seen.insert (c);
        out += (c + ',' + g + ",,,\n").toLatin1 ();
      });
    if (seen.size () < 300) return false;   // stessa soglia della fusione: «invalid file»
    auto const file = QFileInfo {path}.absolutePath () + "/CALL3-EME.txt";
    QByteArray old;
    if (call3files::readWhole (file, &old) && old == out) return false;
    QSaveFile f {file};
    return f.open (QIODevice::WriteOnly) && f.write (out) == out.size () && f.commit ();
  }

  auto Call3Updater::mergeFiles (QString const& path, QString const& installed, QList<QByteArray> const& data,
                                 QString const& lastKey, qint64 lastSize) -> Outcome
  {
    // voce 676: prima del confronto qui sotto, cosi' nasce anche quando CALL3.TXT non e' da rifare
    writeEmeList (path, data);
    auto const key = sourcesKey (data, installed);
    {
      QFile f {path};
      QByteArray first;
      if (f.open (QIODevice::ReadOnly)) first = f.read (1000);
      auto const now = mergeKey (key, first);
      if (sameAsLast (now, lastKey, f.size (), lastSize)) return Outcome {true, {}, true, now, lastSize};
    }
    // IC8TEM-Claude (22/12, voce 673): un file che c'e' ma adesso non si legge non e' un file vuoto. Senza le sue righe la
    // fusione cancellerebbe i nominativi messi a mano: ci si ferma qui e si riprova la volta dopo
    auto const unreadable = [] (QString const& file) {
      return Outcome {false, QCoreApplication::translate ("nbm::Call3Updater", "%1 cannot be read now, perhaps another program is using it. Nothing was changed: it will be tried again later.")
                      .arg (QDir::toNativeSeparators (file))};
    };
    QByteArray previous, learned;
    if (!call3files::readWhole (path, &previous)) return unreadable (path);
    auto const learnedPath = QFileInfo {path}.absolutePath () + "/CALL3-imparati.txt";
    if (!call3files::readWhole (learnedPath, &learned)) return unreadable (learnedPath);
    // CALL3.TXT installato col programma: il suo blocco // [NBMODES-FISSI] e' la fonte dei locatori fissi
    QByteArray installedBytes, fixed;
    if (!installed.isEmpty () && QFileInfo {installed} != QFileInfo {path})
      {
        if (!call3files::readWhole (installed, &installedBytes)) return unreadable (installed);
        bool in = false;
        // IC8TEM-Claude (11/12, voce 180 = T1 #11): riga per riga, senza la lista di tutte le righe (split)
        for (int start = 0, n = installedBytes.size (); start <= n; )
          {
            int e = installedBytes.indexOf ('\n', start);
            if (e < 0) e = n;
            auto const t = QByteArray::fromRawData (installedBytes.constData () + start, e - start).trimmed ();
            start = e + 1;
            if (t.startsWith (kFixed)) {in = true; continue;}
            if (t.startsWith ("// [")) in = false;
            if (in) {fixed += t; fixed += '\n';}
          }
      }
    auto const r = merge (sources (), data, previous, learned, fixed, installedBytes);
    if (!r.ok) return Outcome {false, r.summary};
    if (!previous.isEmpty ())
      {
        QFileInfo fi {path};
        auto const bak = fi.absolutePath () + '/' + fi.completeBaseName () + ".bak";
        QFile::remove (bak);
        QFile::copy (path, bak);
      }
    QFile::setPermissions (path, QFile::permissions (path) | QFileDevice::WriteOwner);
    QSaveFile out {path};
    if (!out.open (QIODevice::WriteOnly) || out.write (r.text) != r.text.size () || !out.commit ())
      return Outcome {false, QCoreApplication::translate ("nbm::Call3Updater", "writing CALL3.TXT failed")};
    return Outcome {true, QCoreApplication::translate ("nbm::Call3Updater", "%1 callsigns — %2. The previous one is in CALL3.bak.").arg (num (r.count), r.summary),
                    false, mergeKey (key, r.text.left (1000)), r.text.size ()};
  }

  void Call3Updater::done ()
  {
    // unione e scrittura in un thread a parte: con un milione di nominativi servono alcuni secondi
    auto const path = path_;
    auto const installed = installed_;
    auto const data = data_;
    auto const lastKey = lastKey_;
    auto const lastSize = lastSize_;
    data_.clear ();
    auto * watcher = new QFutureWatcher<Outcome> {this};
    connect (watcher, &QFutureWatcher<Outcome>::finished, this, [this, watcher] {
        // IC8TEM-Claude (20/12, voce 551): la fusione tiene centinaia di MB per qualche secondo; se la memoria manca
        // l'aggiornamento non riesce (si riprova dopo 24 ore, MainWindow::nbmDailyUpdates) invece di chiudere il programma
        auto const r = nbm::safeResult (*watcher, Outcome {false, nbm::noMemoryText ()},
                                        "Aggiornamento quotidiano di CALL3.TXT", &outOfMemory_);
        watcher->deleteLater ();
        busy_ = false;
        write_ = {};
        unchanged_ = r.unchanged;
        mergedKey_ = r.key;
        mergedSize_ = r.size;
        Q_EMIT finished (r.ok, r.text);
      });
    watcher->setFuture (QtConcurrent::run ([path, installed, data, lastKey, lastSize] {
        return mergeFiles (path, installed, data, lastKey, lastSize);
      }));
    write_ = QFuture<void> {watcher->future ()};   // voce 486: per la chiusura (G7Locator::flushAtClose)
  }
}
