// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmTropoAlert.hpp"
#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace {constexpr qint64 kHour = 3600 * 1000;}

  int TropoAlert::thresholdKm (QString const& band)
  {
    auto const b = band.toUpper ();
    if (b == "2M" || b == "1.25M" || b == "70CM" || b == "23CM") return 800;
    if (b == "6M" || b == "4M") return 1500;
    return 0;
  }

  QVector<int> TropoAlert::edgesKm (QString const& band)
  {
    if (band.toUpper () == "6M" || band.toUpper () == "4M") return {500, 1000, 1500, 2300};
    return {300, 600, 800, 1000};
  }

  void TropoAlert::observe (QString const& band, QString const& call, QString const& grid, int km, int az, int snr, qint64 nowMs)
  {
    if (band.isEmpty () || call.isEmpty () || km <= 0 || !thresholdKm (band)) return;
    auto& h = heard_[band.toUpper ()][call];
    h.call = call; h.grid = grid; h.km = km; h.az = az; h.snr = snr; h.ms = nowMs;
    prune (band.toUpper (), nowMs);
  }

  void TropoAlert::prune (QString const& band, qint64 nowMs)
  {
    auto& m = heard_[band];
    for (auto it = m.begin (); it != m.end ();)
      if (nowMs - it->ms > kHour) it = m.erase (it); else ++it;
  }

  QVector<int> TropoAlert::histogram (QString const& band, qint64 nowMs) const
  {
    auto const edges = edgesKm (band);
    QVector<int> out (edges.size () + 1, 0);
    for (auto const& h : heard_.value (band.toUpper ()))
      {
        if (nowMs - h.ms > kHour) continue;
        int i = 0;
        while (i < edges.size () && h.km >= edges[i]) ++i;
        ++out[i];
      }
    return out;
  }

  TropoAlert::Alert TropoAlert::check (QString const& rawBand, qint64 nowMs)
  {
    Alert a;
    auto const band = rawBand.toUpper ();
    int thr = thresholdKm (band);
    if (!thr) return a;
    if (band == "2M") thr = threshold2m_;
    prune (band, nowMs);
    // stazioni oltre la soglia nell'ultima mezz'ora, raggruppate per settore di 30 gradi
    QHash<int, QVector<Heard>> bySector;
    for (auto const& h : heard_.value (band))
      if (h.km >= thr && nowMs - h.ms <= kHour / 2) bySector[((h.az % 360) + 360) % 360 / 30].append (h);
    int best = -1;
    for (auto it = bySector.cbegin (); it != bySector.cend (); ++it)
      if (it.value ().size () >= 2 && (best < 0 || it.value ().size () > bySector[best].size ())) best = it.key ();
    if (best < 0) return a;
    auto const last = lastAlert_.value (band, {-1, 0});
    if (last.first == best && nowMs - last.second < kHour / 2) return a;   // gia' segnalato
    lastAlert_[band] = {best, nowMs};
    a.band = band;
    a.kind = (band == "6M" || band == "4M") ? QStringLiteral ("Es") : QStringLiteral ("tropo");
    a.stations = bySector[best];
    std::sort (a.stations.begin (), a.stations.end (), [] (Heard const& x, Heard const& y) {return x.km > y.km;});
    double sx = 0, sy = 0;
    qint64 since = nowMs;
    for (auto const& h : a.stations)
      {
        sx += std::cos (h.az * M_PI / 180); sy += std::sin (h.az * M_PI / 180);
        since = std::min (since, h.ms);
      }
    a.az = (int (std::lround (std::atan2 (sy, sx) * 180 / M_PI)) + 360) % 360;
    a.since = since;
    return a;
  }
}
