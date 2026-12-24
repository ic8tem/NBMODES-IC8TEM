// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmAircraft.hpp"

#include <algorithm>
#include <cmath>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

namespace nbm
{
  namespace
  {
    double constexpr kR = 6371.0;          // raggio terrestre medio, km
    double constexpr kReff = kR * 4.0 / 3.0;
    double constexpr kC = 299792458.0;
    double rad (double d) {return d * M_PI / 180.0;}
    double deg (double r) {return r * 180.0 / M_PI;}

    struct Vec {double x, y, z;};
    Vec ecef (double lat, double lon, double altKm)
    {
      double const r = kR + altKm;
      return {r * std::cos (rad (lat)) * std::cos (rad (lon)), r * std::cos (rad (lat)) * std::sin (rad (lon)),
              r * std::sin (rad (lat))};
    }
    double dist (Vec const& a, Vec const& b)
    {
      return std::sqrt ((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
    }
  }

  GeoPoint GeoPoint::fromLocator (QString const& locator)
  {
    GeoPoint p;
    auto const l = locator.trimmed ().toUpper ();
    if (l.size () < 4 || l.size () % 2) return p;
    if (l[0] < 'A' || l[0] > 'R' || l[1] < 'A' || l[1] > 'R' || !l[2].isDigit () || !l[3].isDigit ()) return p;
    double lon = (l[0].unicode () - 'A') * 20.0 - 180.0 + (l[2].unicode () - '0') * 2.0;
    double lat = (l[1].unicode () - 'A') * 10.0 - 90.0 + (l[3].unicode () - '0') * 1.0;
    double w = 2.0, h = 1.0;
    if (l.size () >= 6)
      {
        if (l[4] < 'A' || l[4] > 'X' || l[5] < 'A' || l[5] > 'X') return p;
        w /= 24.0; h /= 24.0;
        lon += (l[4].unicode () - 'A') * w;
        lat += (l[5].unicode () - 'A') * h;
      }
    if (l.size () >= 8)
      {
        if (!l[6].isDigit () || !l[7].isDigit ()) return p;
        w /= 10.0; h /= 10.0;
        lon += (l[6].unicode () - '0') * w;
        lat += (l[7].unicode () - '0') * h;
      }
    p.lon = lon + w / 2.0;
    p.lat = lat + h / 2.0;
    p.valid = true;
    return p;
  }

  QString Aircraft::sizeClass () const
  {
    static QSet<QString> const large {"A306", "A30B", "A310", "A332", "A333", "A338", "A339", "A342", "A343", "A345", "A346",
                                      "A359", "A35K", "A388", "B744", "B748", "B74F", "B762", "B763", "B764", "B772", "B773",
                                      "B77L", "B77W", "B778", "B779", "B788", "B789", "B78X", "IL96", "MD11", "A124", "C5M"};
    static QSet<QString> const small {"C172", "C152", "P28A", "SR22", "DA40", "DA42", "PC12", "C208", "BE20", "E50P", "C25A"};
    auto const t = type.toUpper ();
    if (large.contains (t)) return "large";
    if (small.contains (t)) return "small";
    return "medium";
  }

  QVector<double> const& AsTerrain::steps ()
  {
    // 250 m vicino alla stazione, poi piu' largo; il terreno oltre 200 km non puo' coprire un aereo in quota
    // mai distrutta: all'uscita un thread di lavoro puo' starla ancora leggendo
    static auto const * const s = new QVector<double> ([] {
        QVector<double> v;
        for (double x = 0.25; x < 200.0; x += (x < 20.0 ? 0.25 : x < 60.0 ? 0.5 : 1.0)) v << x;
        return v;
      } ());
    return *s;
  }

  void AsTerrain::clear ()
  {
    site_[0] = Site {};
    site_[1] = Site {};
  }

  AsTerrain::Site & AsTerrain::site (GeoPoint const& station, Elevation const& elevM)
  {
    for (int i = 0; i < 2; ++i)
      if (site_[i].at.valid && site_[i].at.lat == station.lat && site_[i].at.lon == station.lon)
        {
          recent_ = i;
          return site_[i];
        }
    recent_ = 1 - recent_;                     // via quella usata meno di recente: cambia il DX, la mia resta
    auto& s = site_[recent_];
    s = Site {};
    s.groundM = std::max (0.0, elevM (station.lat, station.lon));
    s.at = station;                            // per ultimo: se la lettura fallisce il posto resta libero
    s.at.valid = true;
    return s;
  }

  bool AsTerrain::clearPath (GeoPoint const& station, GeoPoint const& plane, double planeAltM, double antennaM, double k,
                             Elevation const& elevM)
  {
    double const d = aircraft::distanceKm (station, plane);
    if (!elevM || d < 0.5) return true;
    auto& s = site (station, elevM);
    auto const& xs = steps ();
    double const h1 = s.groundM + antennaM;                    // m
    double const slope = (planeAltM - h1) / d;                 // m per km, retta antenna-aereo
    double const curv = 1000.0 / (2.0 * kR * k);               // m per km^2, la terra equivalente si alza in mezzo
    auto ground = [&] (double brg, double x) {
        auto const p = aircraft::destination (station, brg, x);
        return std::max (0.0, elevM (p.lat, p.lon));
      };
    auto hides = [&] (double g, double x) {return g + curv * x * (d - x) > h1 + slope * x;};
    auto clearAt = [&] (int dir) {
        auto& g = s.dirs[dir];
        if (g.isEmpty ())
          {
            QVector<qint16> read;              // a parte: un'eccezione a meta' non lascia una direzione corta
            read.reserve (xs.size ());
            for (double x : xs) read << qint16 (std::lround (std::min (32767.0, ground (double (dir) / perDegree, x))));
            g = read;
          }
        for (int i = 0; i < xs.size () && xs[i] < d; ++i)
          if (hides (g[i], xs[i])) return false;
        return true;
      };
    double const brg = aircraft::bearingDeg (station, plane);
    int const left = int (brg * perDegree) % (360 * perDegree), right = (left + 1) % (360 * perDegree);
    bool const clear = clearAt (left);
    if (clear == clearAt (right)) return clear;
    // le due direzioni memorizzate ai lati non sono d'accordo: bordo di un monte, si legge la direzione vera
    ++exact_;
    for (double x : xs)
      {
        if (x >= d) break;
        if (hides (ground (brg, x), x)) return false;
      }
    return true;
  }

  namespace aircraft
  {
    QList<Aircraft> parseAdsbFi (QByteArray const& json)
    {
      QList<Aircraft> out;
      auto const doc = QJsonDocument::fromJson (json);
      for (auto const& v : doc.object ().value ("ac").toArray ())
        {
          auto const o = v.toObject ();
          if (!o.contains ("lat") || !o.contains ("lon")) continue;
          auto const alt = o.value ("alt_baro");
          if (!alt.isDouble ()) continue;   // "ground" o assente
          Aircraft a;
          a.hex = o.value ("hex").toString ();
          a.flight = o.value ("flight").toString ().trimmed ();
          a.type = o.value ("t").toString ();
          a.lat = o.value ("lat").toDouble ();
          a.lon = o.value ("lon").toDouble ();
          a.altFt = alt.toDouble ();
          a.gsKt = o.value ("gs").toDouble ();
          a.trackDeg = o.value ("track").toDouble ();
          if (a.flight.isEmpty ()) a.flight = a.hex.toUpper ();
          out << a;
        }
      return out;
    }

    QList<Aircraft> parseOpenSky (QByteArray const& json)
    {
      QList<Aircraft> out;
      auto const doc = QJsonDocument::fromJson (json);
      for (auto const& v : doc.object ().value ("states").toArray ())
        {
          auto const s = v.toArray ();
          if (s.size () < 11 || !s[5].isDouble () || !s[6].isDouble () || !s[7].isDouble () || s[8].toBool ()) continue;
          Aircraft a;
          a.hex = s[0].toString ();
          a.flight = s[1].toString ().trimmed ();
          a.lon = s[5].toDouble ();
          a.lat = s[6].toDouble ();
          a.altFt = s[7].toDouble () / 0.3048;
          a.gsKt = s[9].toDouble () * 3600.0 / 1852.0;
          a.trackDeg = s[10].toDouble ();
          if (a.flight.isEmpty ()) a.flight = a.hex.toUpper ();
          out << a;
        }
      return out;
    }

    QList<Aircraft> parseVrs (QByteArray const& json, bool geoAlt)
    {
      QList<Aircraft> out;
      auto const doc = QJsonDocument::fromJson (json);
      for (auto const& v : doc.object ().value ("acList").toArray ())
        {
          auto const o = v.toObject ();
          if (!o.value ("Lat").isDouble () || !o.value ("Long").isDouble () || o.value ("Gnd").toBool ()) continue;
          auto const alt = geoAlt && o.value ("GAlt").isDouble () ? o.value ("GAlt") : o.value ("Alt");
          if (!alt.isDouble ()) continue;
          Aircraft a;
          a.hex = o.value ("Icao").toString ().toLower ();
          a.flight = o.value ("Call").toString ().trimmed ();
          a.type = o.value ("Type").toString ();
          a.lat = o.value ("Lat").toDouble ();
          a.lon = o.value ("Long").toDouble ();
          a.altFt = alt.toDouble ();
          a.gsKt = o.value ("Spd").toDouble ();
          a.trackDeg = o.value ("Trak").toDouble ();
          if (a.flight.isEmpty ()) a.flight = a.hex.toUpper ();
          out << a;
        }
      return out;
    }

    double distanceKm (GeoPoint const& a, GeoPoint const& b)
    {
      double const dlat = rad (b.lat - a.lat), dlon = rad (b.lon - a.lon);
      double const h = std::sin (dlat / 2) * std::sin (dlat / 2)
        + std::cos (rad (a.lat)) * std::cos (rad (b.lat)) * std::sin (dlon / 2) * std::sin (dlon / 2);
      return 2 * kR * std::asin (std::min (1.0, std::sqrt (h)));
    }

    double bearingDeg (GeoPoint const& a, GeoPoint const& b)
    {
      double const y = std::sin (rad (b.lon - a.lon)) * std::cos (rad (b.lat));
      double const x = std::cos (rad (a.lat)) * std::sin (rad (b.lat))
        - std::sin (rad (a.lat)) * std::cos (rad (b.lat)) * std::cos (rad (b.lon - a.lon));
      return std::fmod (deg (std::atan2 (y, x)) + 360.0, 360.0);
    }

    GeoPoint destination (GeoPoint const& a, double brg, double km)
    {
      double const d = km / kR, t = rad (brg), la = rad (a.lat), lo = rad (a.lon);
      double const lat2 = std::asin (std::sin (la) * std::cos (d) + std::cos (la) * std::sin (d) * std::cos (t));
      double const lon2 = lo + std::atan2 (std::sin (t) * std::sin (d) * std::cos (la), std::cos (d) - std::sin (la) * std::sin (lat2));
      GeoPoint p;
      p.lat = deg (lat2);
      p.lon = std::fmod (deg (lon2) + 540.0, 360.0) - 180.0;
      p.valid = true;
      return p;
    }

    double crossTrackKm (GeoPoint const& a, GeoPoint const& b, GeoPoint const& p)
    {
      double const d13 = distanceKm (a, p) / kR;
      double const t13 = rad (bearingDeg (a, p)), t12 = rad (bearingDeg (a, b));
      return std::asin (std::sin (d13) * std::sin (t13 - t12)) * kR;
    }

    double alongTrackKm (GeoPoint const& a, GeoPoint const& b, GeoPoint const& p)
    {
      double const d13 = distanceKm (a, p) / kR;
      double const xt = crossTrackKm (a, b, p) / kR;
      double const at = std::acos (std::max (-1.0, std::min (1.0, std::cos (d13) / std::cos (xt)))) * kR;
      // segno: dietro di me se l'angolo tra le direzioni supera 90 gradi
      double diff = std::fabs (std::fmod (bearingDeg (a, p) - bearingDeg (a, b) + 540.0, 360.0) - 180.0);
      return diff > 90.0 ? -at : at;
    }

    double radioHorizonKm (double altFt)
    {
      double const h = std::max (0.0, altFt * 0.3048 / 1000.0);
      return std::sqrt (2.0 * kReff * h);
    }

    double antennaAslM (GeoPoint const& station, AsEnvironment const& env)
    {
      return (env.elevM ? std::max (0.0, env.elevM (station.lat, station.lon)) : 0.0) + env.antennaM;
    }

    // IC8TEM-Claude (24/12, IC8TEM: "Si', correggi K"): il k dipende dalla stazione e dalla quota dell'aereo
    double effectiveK (GeoPoint const& station, double planeAltM, AsEnvironment const& env)
    {
      if (!env.kFor) return env.k;
      double const k = env.kFor (station, antennaAslM (station, env), planeAltM);
      return std::isnan (k) ? env.k : k;
    }

    bool lineOfSight (GeoPoint const& station, GeoPoint const& plane, double planeAltM, AsEnvironment const& env)
    {
      if (!env.elevM) return true;
      AsTerrain once;
      return (env.terrain ? *env.terrain : once)
        .clearPath (station, plane, planeAltM, env.antennaM, effectiveK (station, planeAltM, env), env.elevM);
    }

    namespace
    {
      bool & prefilterFlag ()
      {
        static bool on = qEnvironmentVariableIntValue ("NBM_AS_PREFILTER") == 1;
        return on;
      }
    }

    bool alertDue (AsWindow const& w, QDateTime const& computedAt, QDateTime const& now, int leadS)
    {
      auto const in = now.secsTo (w.start);
      if (in >= 0) return in <= leadS;
      return w.start >= computedAt && now < w.start.addSecs (w.durationS);
    }

    void setPrefilter (bool on) {prefilterFlag () = on;}
    bool prefilter () {return prefilterFlag ();}

    bool mayGiveWindow (GeoPoint const& me, GeoPoint const& dx, Aircraft const& a, int horizonS, double corridorKm,
                        double horizonKm)
    {
      double const reach = a.gsKt * 1.852 / 3600.0 * horizonS + 1.0;   // km, +1 km per gli arrotondamenti
      GeoPoint const p {a.lat, a.lon, true};
      if (distanceKm (me, p) - reach >= horizonKm) return false;
      if (distanceKm (dx, p) - reach >= horizonKm) return false;
      if (std::fabs (crossTrackKm (me, dx, p)) - reach >= corridorKm) return false;
      return true;
    }

    void GridWindowsCache::clear ()
    {
      byGrid_.clear ();
      generation_ = ~quint64 (0);
      corridorKm_ = -1.0;
      me_ = GeoPoint {};
    }

    bool GridWindowsCache::matches (GeoPoint const& me, quint64 generation, double corridorKm) const
    {
      return generation == generation_ && corridorKm == corridorKm_ && me.valid == me_.valid
        && me.lat == me_.lat && me.lon == me_.lon;
    }

    void GridWindowsCache::reset (GeoPoint const& me, quint64 generation, double corridorKm)
    {
      if (matches (me, generation, corridorKm)) return;
      byGrid_.clear ();
      generation_ = generation;
      corridorKm_ = corridorKm;
      me_ = me;
    }

    QList<AsWindow> GridWindowsCache::windows (GeoPoint const& me, QString const& grid, QList<Aircraft> const& planes,
                                               quint64 generation, QDateTime const& now, double corridorKm)
    {
      reset (me, generation, corridorKm);
      auto const k = key (grid);
      auto const it = byGrid_.constFind (k);
      if (it != byGrid_.constEnd ()) return it.value ();
      ++computed_;
      auto const w = aircraft::windows (me, GeoPoint::fromLocator (k), planes, now, 900, corridorKm);
      byGrid_.insert (k, w);
      return w;
    }

    bool GridWindowsCache::lookup (GeoPoint const& me, QString const& grid, quint64 generation, double corridorKm,
                                   QList<AsWindow> * out)
    {
      reset (me, generation, corridorKm);
      auto const it = byGrid_.constFind (key (grid));
      if (it == byGrid_.constEnd ()) return false;
      if (out) *out = it.value ();
      return true;
    }

    bool GridWindowsCache::insert (GeoPoint const& me, quint64 generation, double corridorKm,
                                   QHash<QString, QList<AsWindow>> const& byGrid)
    {
      if (!matches (me, generation, corridorKm)) return false;   // lotto di un giro vecchio: scartato
      for (auto it = byGrid.constBegin (); it != byGrid.constEnd (); ++it) byGrid_.insert (it.key (), it.value ());
      computed_ += byGrid.size ();
      return true;
    }

    QHash<QString, QList<AsWindow>> gridWindowsBatch (GeoPoint const& me, QStringList const& grids,
                                                      QList<Aircraft> const& planes, QDateTime const& now,
                                                      double corridorKm, std::atomic_bool const* cancel)
    {
      QHash<QString, QList<AsWindow>> out;
      for (auto const& g : grids)
        {
          if (cancel && cancel->load (std::memory_order_relaxed)) break;
          out.insert (g, aircraft::windows (me, GeoPoint::fromLocator (g), planes, now, 900, corridorKm));
        }
      return out;
    }

    QList<AsWindow> windows (GeoPoint const& me, GeoPoint const& dx, QList<Aircraft> const& planes,
                             QDateTime const& now, int horizonS, double corridorKm, AsEnvironment const* env)
    {
      bool const pre = prefilter ();
      AsEnvironment const flat;
      AsEnvironment const& e = env ? *env : flat;
      QList<AsWindow> out;
      if (!me.valid || !dx.valid) return out;
      double const path = distanceKm (me, dx);
      if (path < 50.0) return out;
      AsTerrain once;
      auto& terrain = e.terrain ? *e.terrain : once;
      auto const meV = ecef (me.lat, me.lon, 0.0);
      auto const dxV = ecef (dx.lat, dx.lon, 0.0);
      for (auto const& a : planes)
        {
          if (e.cancel && e.cancel->load ()) return {};
          if (a.altFt < 5000.0 || a.gsKt < 60.0) continue;   // solo aerei in volo di crociera o in salita
          double const kmPerS = a.gsKt * 1.852 / 3600.0;
          // un orizzonte per stazione: il raggio si piega soprattutto negli strati bassi vicino a ciascuna antenna
          double const acAltM = a.altFt * 0.3048;
          double const kMe = effectiveK (me, acAltM, e), kDx = effectiveK (dx, acAltM, e);
          double const reffMe = kR * kMe, reffDx = kR * kDx;
          double const horMe = std::sqrt (2.0 * reffMe * std::max (0.0, acAltM / 1000.0));
          double const horDx = std::sqrt (2.0 * reffDx * std::max (0.0, acAltM / 1000.0));
          // voce 19: al prefiltro va l'orizzonte piu' lontano dei due, cosi' non scarta mai un aereo che darebbe finestre
          if (pre && !mayGiveWindow (me, dx, a, horizonS, corridorKm, std::max (horMe, horDx))) continue;
          GeoPoint const start {a.lat, a.lon, true};
          int inside = -1;
          int losAt = -1;
          bool losOk = true;
          auto close = [&] (int t0, int t1) {
              AsWindow w;
              w.ac = a;
              w.start = now.addSecs (t0);
              w.durationS = std::max (1, t1 - t0);
              double const mid = (t0 + t1) / 2.0;
              // Doppler all'inizio della finestra (quello su cui ci si sintonizza); il puntamento a meta'
              double const altKm = a.altFt * 0.3048 / 1000.0;
              auto path1s = [&] (double t) {   // di quanto si allunga in 1 s il percorso io - aereo - DX (m/s)
                  auto const p = destination (start, a.trackDeg, kmPerS * t);
                  auto const p2 = destination (start, a.trackDeg, kmPerS * (t + 1.0));
                  auto const v1 = ecef (p.lat, p.lon, altKm), v2 = ecef (p2.lat, p2.lon, altKm);
                  return ((dist (v2, meV) + dist (v2, dxV)) - (dist (v1, meV) + dist (v1, dxV))) * 1000.0;
                };
              double const rate = path1s (t0);
              w.doppler144 = -rate * 144.2e6 / kC;
              w.doppler432 = -rate * 432.2e6 / kC;
              // voce 776: la deriva e' massima vicino a una stazione o dove l'aereo taglia il percorso; si guarda ogni
              // 5 s, e nelle finestre lunghe in 24 punti
              double const every = std::max (5.0, (t1 - t0) / 24.0);
              for (double t = t0; t <= t1; t += every)
                {
                  double const drift = -(path1s (t + 0.5) - path1s (t - 0.5)) * 144.2e6 / kC;
                  if (std::fabs (drift) > std::fabs (w.drift144)) w.drift144 = drift;
                }
              auto const pm = destination (start, a.trackDeg, kmPerS * mid);
              w.azimuth = bearingDeg (me, pm);
              double const d = distanceKm (me, pm);
              w.elevation = deg (std::atan2 (altKm - d * d / (2.0 * reffMe), d));
              out << w;
            };
          for (int t = 0; t <= horizonS; ++t)
            {
              auto const p = destination (start, a.trackDeg, kmPerS * t);
              double const d1 = distanceKm (me, p), d2 = distanceKm (dx, p);
              double const xt = std::fabs (crossTrackKm (me, dx, p));
              double const at = alongTrackKm (me, dx, p);
              bool ok = d1 < horMe && d2 < horDx && xt < corridorKm && at > 0.0 && at < path;
              if (ok && e.elevM)
                {
                  // terreno: si ricontrolla ogni 10 s (l'aereo fa 2-3 km), in mezzo vale l'ultimo esito
                  if (t - losAt >= 10 || losAt < 0)
                    {
                      losOk = terrain.clearPath (me, p, acAltM, e.antennaM, kMe, e.elevM)
                        && terrain.clearPath (dx, p, acAltM, e.antennaM, kDx, e.elevM);
                      losAt = t;
                    }
                  ok = losOk;
                }
              if (ok && inside < 0) inside = t;
              if (!ok && inside >= 0) {close (inside, t); inside = -1;}
            }
          if (inside >= 0) close (inside, horizonS);
        }
      std::sort (out.begin (), out.end (), [] (AsWindow const& x, AsWindow const& y) {return x.start < y.start;});
      return out;
    }

    QString kstMessage (QString const& dxCall, QList<AsWindow> const& ws, double dialMHz, QString const& mode,
                        bool firstPeriod, QString const& myCall, int maxWindows)
    {
      QStringList times;
      for (auto const& w : ws)
        {
          if (times.size () >= maxWindows) break;
          times << QString {"%1(%2s)"}.arg (w.start.toUTC ().toString ("hh:mm:ss")).arg (w.durationS);
        }
      return QString {"/CQ %1 AS %2 %3 %4 %5 de %6"}.arg (dxCall, times.join (' '), QString::number (dialMHz, 'f', 3), mode,
                                                           firstPeriod ? "1st" : "2nd", myCall);
    }
  }
}
