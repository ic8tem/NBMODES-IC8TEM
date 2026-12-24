// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmLiveTropo.hpp"
#include <atomic>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <cmath>
#include <cstring>
#include <limits>

namespace
{
  quint32 const kQ16Magic = 0x36315154;   // "TQ16"
  int const kQ16Header = 64;
  int const kPLevels[] = {1000, 975, 950, 925, 900, 850, 800, 700, 600, 500};

  QString tileName (int lat, int lon)
  {
    return QString {"%1%2%3%4"}.arg (lat >= 0 ? "N" : "S").arg (std::abs (lat), 2, 10, QChar {'0'})
      .arg (lon >= 0 ? "E" : "W").arg (std::abs (lon), 3, 10, QChar {'0'});
  }

  // rifrattivita' N (ITU-R P.453) da pressione hPa, temperatura °C e umidita' relativa %
  double refractivity (double pHpa, double tC, double rh)
  {
    double const T = tC + 273.15;
    double const es = 6.1121 * std::exp (17.502 * tC / (tC + 240.97));
    double const e = es * rh / 100.0;
    return 77.6 / T * (pHpa + 4810.0 * e / T);
  }
}

namespace nbm
{
  struct LiveTropoData::Tile
  {
    QFile file;
    uchar * map {nullptr};
    int w {0}, h {0};
    double lon0 {0}, lat0 {0}, dx {0}, dy {0};
    bool ok {false};
  };

  QStringList LiveTropoData::candidateDirs ()
  {
    QStringList out;
#ifdef Q_OS_WIN
    out << "C:/LIVETROPOVHF/Dati" << "D:/LIVETROPOVHF/Dati";
    for (auto const& env : {"ProgramFiles", "ProgramFiles(x86)", "LOCALAPPDATA"})
      {
        auto const v = qEnvironmentVariable (env);
        if (!v.isEmpty ()) out << QDir::fromNativeSeparators (v) + "/LIVETROPOVHF/Dati" << QDir::fromNativeSeparators (v) + "/Programs/LIVETROPOVHF/Dati";
      }
#endif
    auto const home = QStandardPaths::writableLocation (QStandardPaths::HomeLocation);
    out << home + "/LIVETROPOVHF/Dati" << home + "/Applications/LIVETROPOVHF/Dati" << home + "/Desktop/LIVETROPOVHF/Dati"
        << "/opt/LIVETROPOVHF/Dati";
    return out;
  }

  QString LiveTropoData::findDir ()
  {
    for (auto const& d : candidateDirs ())
      if (QFileInfo::exists (d + "/COP30") || QFileInfo::exists (d + "/cache-gfs")) return d;
    return {};
  }

  LiveTropoData::Summary LiveTropoData::describe (QString const& dir)
  {
    Summary s;
    QDir cop {dir + "/COP30"};
    for (auto const& f : cop.entryList ({"*.q16"}, QDir::Files, QDir::Name))
      {
        ++s.tiles;
        s.tileNames << QFileInfo {f}.completeBaseName ();
      }
    QDir gfs {dir + "/cache-gfs"};
    for (auto const& d : gfs.entryList ({"v2-*"}, QDir::Dirs | QDir::NoDotAndDotDot))
      {
        auto const stamp = d.section ('-', -1);
        auto const run = QDateTime::fromString (stamp, "yyyyMMddHH");
        if (!run.isValid ()) continue;
        QDateTime utc {run.date (), run.time (), Qt::UTC};
        if (!s.gfsRun.isValid () || utc > s.gfsRun)
          {
            s.gfsRun = utc;
            s.gfsPoints = QDir {gfs.filePath (d)}.entryList ({"*.json"}, QDir::Files).size ();
          }
      }
    return s;
  }

  LiveTropoData::LiveTropoData (QString const& dir)
    : dir_ {dir}
    , tilesDate_ {QFileInfo {dir + "/COP30"}.lastModified ()}
    , serial_ {nextSerial ()}
  {
  }

  quint64 LiveTropoData::nextSerial ()
  {
    static std::atomic<quint64> n {0};          // oggetti creati nella finestra, refresh () nel thread di lavoro
    return ++n;
  }

  void LiveTropoData::refresh ()
  {
    auto const date = QFileInfo {dir_ + "/COP30"}.lastModified ();
    if (date == tilesDate_) return;
    tilesDate_ = date;
    last_ = nullptr;
    lastLat_ = lastLon_ = 1000;
    tiles_.clear ();
    lru_.clear ();
    serial_ = nextSerial ();
  }

  LiveTropoData::~LiveTropoData () = default;

  LiveTropoData::Tile * LiveTropoData::tile (int lat, int lon)
  {
    // l'ultimo riquadro e' in testa a lru_, quindi non puo' essere stato tolto
    if (lat == lastLat_ && lon == lastLon_) return last_;
    lastLat_ = lat;
    lastLon_ = lon;
    auto const name = tileName (lat, lon);
    auto it = tiles_.find (name);
    if (it != tiles_.end ())
      {
        lru_.removeOne (name);
        lru_.prepend (name);
        return last_ = it.value ()->ok ? it.value ().get () : nullptr;
      }
    auto t = std::make_shared<Tile> ();
    t->file.setFileName (dir_ + "/COP30/" + name + ".q16");
    if (t->file.open (QIODevice::ReadOnly) && t->file.size () > kQ16Header)
      {
        t->map = t->file.map (0, t->file.size ());
        if (t->map)
          {
            quint32 magic;
            std::memcpy (&magic, t->map, 4);
            std::memcpy (&t->w, t->map + 4, 4);
            std::memcpy (&t->h, t->map + 8, 4);
            std::memcpy (&t->lon0, t->map + 16, 8);
            std::memcpy (&t->lat0, t->map + 24, 8);
            std::memcpy (&t->dx, t->map + 32, 8);
            std::memcpy (&t->dy, t->map + 40, 8);
            t->ok = magic == kQ16Magic && t->w > 1 && t->h > 1 && t->dx != 0.0 && t->dy != 0.0
              && t->file.size () >= kQ16Header + 2LL * t->w * t->h;
          }
      }
    tiles_.insert (name, t);   // anche se manca: e' mare o non scaricato, non si riprova ogni volta
    lru_.prepend (name);
    while (lru_.size () > 16) tiles_.remove (lru_.takeLast ());   // al massimo 16 riquadri mappati
    return last_ = t->ok ? t.get () : nullptr;
  }

  double LiveTropoData::elevationM (double lat, double lon)
  {
    auto * t = tile (int (std::floor (lat)), int (std::floor (lon)));
    if (!t) return 0.0;
    // IC8TEM-Claude (24/12, IC8TEM: «Correggi l'errore»): le righe vanno da nord a sud, lat0 e' il bordo nord e dy
    // e' positivo. Con (lat - lat0) / dy la riga era negativa, la quota sempre 0 e il terreno non copriva mai un aereo.
    // Sul bordo sud ed est l'arrotondamento esce di un pixel: si usa l'ultimo, altrimenti resta un buco a quota 0.
    int col = int (std::lround ((lon - t->lon0) / t->dx));
    int row = int (std::lround ((t->lat0 - lat) / std::fabs (t->dy)));
    if (col == t->w) --col;
    if (row == t->h) --row;
    if (col < 0 || row < 0 || col >= t->w || row >= t->h) return 0.0;
    qint16 v;
    std::memcpy (&v, t->map + kQ16Header + 2LL * (qint64 (row) * t->w + col), 2);
    return v > 0 ? v : 0.0;
  }

  RefractivityProfile LiveTropoData::profile (double lat, double lon, QDateTime const& utc) const
  {
    RefractivityProfile out;
    auto const s = describe (dir_);
    if (!s.gfsRun.isValid ()) return out;
    QDir run {dir_ + "/cache-gfs"};
    QString runDir;
    for (auto const& d : run.entryList ({"v2-*"}, QDir::Dirs | QDir::NoDotAndDotDot))
      if (d.endsWith (s.gfsRun.toString ("yyyyMMddHH"))) runDir = run.filePath (d);
    if (runDir.isEmpty ()) return out;
    // punto della griglia piu' vicino (file <lat>_<lon>.json)
    QString best;
    double bestD = 1e9;
    for (auto const& f : QDir {runDir}.entryList ({"*.json"}, QDir::Files))
      {
        auto const base = QFileInfo {f}.completeBaseName ();
        bool a, b;
        double const la = base.section ('_', 0, 0).toDouble (&a), lo = base.section ('_', 1, 1).toDouble (&b);
        if (!a || !b) continue;
        double const d = std::hypot (la - lat, (lo - lon) * std::cos (lat * M_PI / 180.0));
        if (d < bestD) {bestD = d; best = runDir + "/" + f;}
      }
    // la griglia di LIVETROPOVHF ha un punto ogni 5 gradi: il piu' vicino dista fino a 3,5. Con 2 gradi un terzo
    // dell'Europa (Roma compresa) restava senza profilo
    if (best.isEmpty () || bestD > 3.6) return out;
    QFile f {best};
    if (!f.open (QIODevice::ReadOnly)) return out;
    auto const root = QJsonDocument::fromJson (f.readAll ()).object ();
    auto const h = root.value ("hourly").toObject ();
    auto const times = h.value ("time").toArray ();
    if (times.isEmpty ()) return out;
    int idx = 0;
    qint64 bestS = std::numeric_limits<qint64>::max ();
    for (int i = 0; i < times.size (); ++i)
      {
        auto t = QDateTime::fromString (times.at (i).toString (), Qt::ISODate);
        if (!t.isValid ()) continue;
        t.setTimeSpec (Qt::UTC);
        qint64 const ds = std::llabs (t.secsTo (utc));
        if (ds < bestS) {bestS = ds; idx = i;}
      }
    if (bestS > 6 * 3600) return out;          // corsa scaduta: meglio 4/3 che il tempo di giorni fa
    auto val = [&h, idx] (QString const& k) {
        auto const a = h.value (k).toArray ();
        return idx < a.size () && a.at (idx).isDouble () ? a.at (idx).toDouble () : std::numeric_limits<double>::quiet_NaN ();
      };
    double const ps = val ("surface_pressure"), t2 = val ("temperature_2m"), rh2 = val ("relative_humidity_2m");
    if (std::isnan (ps) || std::isnan (t2) || std::isnan (rh2)) return out;
    // quote ricavate dalla pressione e dalla temperatura (equazione ipsometrica), a partire dal suolo del modello
    double p0 = ps, t0 = t2, z = std::max (0.0, root.value ("elevation").toDouble ()) / 1000.0;
    out.hKm << z;
    out.n << refractivity (ps, t2, rh2);
    int top = 0;
    for (int p : kPLevels)
      {
        // sotto i 10 hPa (circa 80 m) dal suolo lo strato e' troppo sottile: il gradiente sarebbe rumore
        if (p > ps - 10.0) continue;
        double const t = val (QString {"temperature_%1hPa"}.arg (p)), rh = val (QString {"relative_humidity_%1hPa"}.arg (p));
        if (std::isnan (t) || std::isnan (rh)) continue;
        z += 0.0292715 * ((t + t0) / 2.0 + 273.15) * std::log (p0 / p);
        out.hKm << z;
        out.n << refractivity (p, t, rh);
        p0 = p;
        t0 = t;
        top = p;
      }
    out.detail = QString {"GFS %1 (%2), punto %3, %4 strati fino a %5 hPa"}
      .arg (s.gfsRun.toString ("ddMM HH'Z'"))
      .arg (times.at (idx).toString ())
      .arg (QFileInfo {best}.completeBaseName ())
      .arg (out.hKm.size () - 1).arg (top);
    return out;
  }

  double RefractivityProfile::kFor (double stationM, double planeM) const
  {
    double const nan = std::numeric_limits<double>::quiet_NaN ();
    if (!valid ()) return nan;
    double const h0 = std::max (stationM / 1000.0, 0.0), target = planeM / 1000.0;
    if (!(target > h0 + 0.5)) return nan;
    int const last = hKm.size () - 1;
    double constexpr scale = 7.35;             // km, atmosfera di riferimento ITU-R P.453 sopra l'ultimo livello
    // La stazione puo' stare sotto il suolo del modello (una pianura presa per collina): in basso si prolunga il
    // gradiente medio del primo chilometro, non quello del primo strato, che puo' essere un'inversione sottile
    int j = 1;
    while (j < last && hKm[j] < hKm[0] + 1.0) ++j;
    double const below = (n[j] - n[0]) / (hKm[j] - hKm[0]);
    // dN/dh (N/km) alla quota h; i indica lo strato e si sposta con il raggio
    auto grad = [this, last, below] (double h, int& i) {
        if (h < hKm[0]) return below;
        if (h >= hKm[last]) return -n[last] / scale * std::exp (-(h - hKm[last]) / scale);
        while (i > 0 && hKm[i] > h) --i;
        while (i < last - 1 && hKm[i + 1] <= h) ++i;
        return (n[i + 1] - n[i]) / (hKm[i + 1] - hKm[i]);
      };
    // Raggio che parte 0,3 gradi sopra l'orizzontale: tra gli angoli provati e' quello il cui k sbaglia meno anche
    // per le altre partenze. Se un condotto lo trattiene si alza di 0,1 gradi alla volta.
    double constexpr stepKm = 0.5;
    for (int tenths = 3; tenths <= 20; ++tenths)
      {
        double const start = tenths * 0.1 * M_PI / 180.0;
        double h = h0, angle = start, x = 0.0;
        int i = 0;
        while (x < 900.0 && h >= 0.0 && h < target)
          {
            double const curv = 1.0 / 6371.0 + grad (h, i) * 1e-6;
            h += angle * stepKm + curv * stepKm * stepKm / 2.0;
            angle += curv * stepKm;
            x += stepKm;
          }
        if (h < target) continue;
        x -= (h - target) / std::max (angle, 1e-4);
        double const c = (target - h0) / x - start;
        if (!(c > 0.0)) return 3.0;            // il raggio resta dritto sulla terra: stesso limite di prima
        return std::max (1.0, std::min (3.0, x / (2.0 * 6371.0 * c)));
      }
    return nan;
  }
}
