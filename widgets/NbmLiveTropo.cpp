// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmLiveTropo.hpp"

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

  // quota (m) della pressione p in atmosfera standard
  double stdHeightM (double pHpa) {return 44330.8 * (1.0 - std::pow (pHpa / 1013.25, 0.190263));}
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

  LiveTropoData::LiveTropoData (QString const& dir) : dir_ {dir} {}
  LiveTropoData::~LiveTropoData () = default;

  LiveTropoData::Tile * LiveTropoData::tile (int lat, int lon)
  {
    auto const name = tileName (lat, lon);
    auto it = tiles_.find (name);
    if (it != tiles_.end ())
      {
        lru_.removeOne (name);
        lru_.prepend (name);
        return it.value ()->ok ? it.value ().get () : nullptr;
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
    return t->ok ? t.get () : nullptr;
  }

  double LiveTropoData::elevationM (double lat, double lon)
  {
    auto * t = tile (int (std::floor (lat)), int (std::floor (lon)));
    if (!t) return 0.0;
    int const col = int (std::lround ((lon - t->lon0) / t->dx));
    int const row = int (std::lround ((lat - t->lat0) / t->dy));
    if (col < 0 || row < 0 || col >= t->w || row >= t->h) return 0.0;
    qint16 v;
    std::memcpy (&v, t->map + kQ16Header + 2LL * (qint64 (row) * t->w + col), 2);
    return v > 0 ? v : 0.0;
  }

  double LiveTropoData::kFactor (double lat, double lon, QDateTime const& utc, QString * detail) const
  {
    double const nan = std::numeric_limits<double>::quiet_NaN ();
    auto const s = describe (dir_);
    if (!s.gfsRun.isValid ()) return nan;
    QDir run {dir_ + "/cache-gfs"};
    QString runDir;
    for (auto const& d : run.entryList ({"v2-*"}, QDir::Dirs | QDir::NoDotAndDotDot))
      if (d.endsWith (s.gfsRun.toString ("yyyyMMddHH"))) runDir = run.filePath (d);
    if (runDir.isEmpty ()) return nan;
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
    if (best.isEmpty () || bestD > 2.0) return nan;
    QFile f {best};
    if (!f.open (QIODevice::ReadOnly)) return nan;
    auto const root = QJsonDocument::fromJson (f.readAll ()).object ();
    auto const h = root.value ("hourly").toObject ();
    auto const times = h.value ("time").toArray ();
    if (times.isEmpty ()) return nan;
    int idx = 0;
    qint64 bestS = std::numeric_limits<qint64>::max ();
    for (int i = 0; i < times.size (); ++i)
      {
        auto t = QDateTime::fromString (times.at (i).toString (), Qt::ISODate);
        t.setTimeSpec (Qt::UTC);
        qint64 const ds = std::llabs (t.secsTo (utc));
        if (ds < bestS) {bestS = ds; idx = i;}
      }
    auto val = [&h, idx] (QString const& k) {
        auto const a = h.value (k).toArray ();
        return idx < a.size () && a.at (idx).isDouble () ? a.at (idx).toDouble () : std::numeric_limits<double>::quiet_NaN ();
      };
    double const ps = val ("surface_pressure"), t2 = val ("temperature_2m"), rh2 = val ("relative_humidity_2m");
    if (std::isnan (ps) || std::isnan (t2) || std::isnan (rh2)) return nan;
    double const n0 = refractivity (ps, t2, rh2);
    double const z0 = stdHeightM (ps);
    // primo livello almeno 800 m sopra il suolo: gradiente del primo chilometro (ITU-R P.453, ΔN)
    for (int p : kPLevels)
      {
        if (p >= ps) continue;
        double const dz = stdHeightM (p) - z0;
        if (dz < 800.0) continue;
        double const t = val (QString {"temperature_%1hPa"}.arg (p)), rh = val (QString {"relative_humidity_%1hPa"}.arg (p));
        if (std::isnan (t) || std::isnan (rh)) continue;
        double const grad = (refractivity (p, t, rh) - n0) / (dz / 1000.0);   // N/km
        double k = 1.0 / (1.0 + 6371.0e-6 * grad);
        if (!(k > 0.0) || k > 3.0) k = 3.0;   // condotto o super-rifrazione: si ferma a k = 3
        k = std::max (1.0, k);
        if (detail)
          *detail = QString {"GFS %1 (%2), punto %3, N0 %4, ΔN %5 N/km fino a %6 hPa → k %7"}
            .arg (s.gfsRun.toString ("ddMM HH'Z'"))
            .arg (times.at (idx).toString ())
            .arg (QFileInfo {best}.completeBaseName ())
            .arg (n0, 0, 'f', 0).arg (grad, 0, 'f', 1).arg (p).arg (k, 0, 'f', 2);
        return k;
      }
    return nan;
  }
}
