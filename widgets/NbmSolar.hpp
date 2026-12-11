// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - sole ai due capi di una tratta: altezza del sole, alba e tramonto, parte del giorno.
// IC8TEM-Claude (10/12, voci 200 e 202, IC8TEM: «Sì, apri e compila»): funzioni pure (niente rete, niente
// orologio: il chiamante passa l'ora UTC), provate in tests/unit/common/test_nbm_rxhop.cpp.
// Idee da due progetti GitHub, codice riscritto da zero:
//  - sq5wbw/BANDHOPPER (SQ5WBW): bande scelte per giorno, notte e linea grigia dall'alba e dal tramonto
//    calcolati sul proprio locatore (algoritmo NOAA) invece che da orari UTC fissi;
//  - F4NJU/FT8-Autopilot (GPL-3): spareggio dei CQ con la tratta piu' probabile (ora, banda, distanza).
// Formule: posizione del sole semplificata dell'Astronomical Almanac (errore < 0,1 gradi fra il 1950 e il
// 2050), alba e tramonto all'altezza -0,833 gradi (rifrazione e raggio del disco), come NOAA.
#ifndef NBM_SOLAR_HPP
#define NBM_SOLAR_HPP

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QTime>
#include <QtGlobal>
#include <cmath>

namespace nbm
{
  namespace solar
  {
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kDeg = kPi / 180.0;
    constexpr double kHorizonDeg = -0.833;   // alba e tramonto (NOAA)

    // centro del quadrato (4 caratteri) o del sottoquadrato (6) di un locatore; false se non valido
    inline bool gridToLatLon (QString const& grid, double& lat, double& lon)
    {
      auto const g = grid.trimmed ().toUpper ();
      if (g.size () < 4) return false;
      if (g[0] < 'A' || g[0] > 'R' || g[1] < 'A' || g[1] > 'R' || !g[2].isDigit () || !g[3].isDigit ()) return false;
      lon = (g[0].unicode () - 'A') * 20.0 - 180.0 + (g[2].unicode () - '0') * 2.0;
      lat = (g[1].unicode () - 'A') * 10.0 - 90.0 + (g[3].unicode () - '0') * 1.0;
      if (g.size () >= 6 && g[4] >= 'A' && g[4] <= 'X' && g[5] >= 'A' && g[5] <= 'X')
        {
          lon += (g[4].unicode () - 'A' + 0.5) * (2.0 / 24.0);
          lat += (g[5].unicode () - 'A' + 0.5) * (1.0 / 24.0);
        }
      else
        {
          lon += 1.0;
          lat += 0.5;
        }
      return true;
    }

    // declinazione del sole e equazione del tempo (minuti) per un istante UTC (ms dall'epoca Unix)
    inline void sunCoordinates (qint64 utcMs, double& declinationDeg, double& equationOfTimeMin, double& rightAscDeg,
                                double& gmstDeg)
    {
      double const d = utcMs / 86400000.0 + 2440587.5 - 2451545.0;   // giorni dal J2000
      double const g = std::fmod (357.529 + 0.98560028 * d, 360.0) * kDeg;
      double const q = std::fmod (280.459 + 0.98564736 * d, 360.0);
      double const L = (q + 1.915 * std::sin (g) + 0.020 * std::sin (2.0 * g)) * kDeg;
      double const e = (23.439 - 0.00000036 * d) * kDeg;
      double ra = std::atan2 (std::cos (e) * std::sin (L), std::cos (L)) / kDeg;
      if (ra < 0) ra += 360.0;
      declinationDeg = std::asin (std::sin (e) * std::sin (L)) / kDeg;
      double eot = q - ra;
      eot = std::fmod (eot + 540.0, 360.0) - 180.0;   // in (-180, 180]
      equationOfTimeMin = 4.0 * eot;
      rightAscDeg = ra;
      gmstDeg = std::fmod (280.46061837 + 360.98564736629 * d, 360.0);
      if (gmstDeg < 0) gmstDeg += 360.0;
    }

    // altezza del sole sull'orizzonte (gradi) in un punto, a un istante UTC
    inline double sunElevationDeg (qint64 utcMs, double lat, double lon)
    {
      double dec {0.0}, eot {0.0}, ra {0.0}, gmst {0.0};
      sunCoordinates (utcMs, dec, eot, ra, gmst);
      double const ha = (gmst + lon - ra) * kDeg;
      double const s = std::sin (lat * kDeg) * std::sin (dec * kDeg) + std::cos (lat * kDeg) * std::cos (dec * kDeg) * std::cos (ha);
      return std::asin (qBound (-1.0, s, 1.0)) / kDeg;
    }

    // alba e tramonto di un giorno UTC, in minuti dalla mezzanotte UTC (0-1439, circolari)
    struct SunTimes
    {
      bool polarDay {false};     // il sole non tramonta
      bool polarNight {false};   // il sole non sorge
      int sunriseMin {-1};
      int sunsetMin {-1};
    };

    inline SunTimes sunTimes (QDate const& dateUtc, double lat, double lon)
    {
      SunTimes t;
      // coordinate del sole a mezzogiorno UTC del giorno (abbastanza per alba e tramonto entro ~1 minuto)
      qint64 const noonMs = QDateTime {dateUtc, QTime {12, 0}, Qt::UTC}.toMSecsSinceEpoch ();
      double dec {0.0}, eot {0.0}, ra {0.0}, gmst {0.0};
      sunCoordinates (noonMs, dec, eot, ra, gmst);
      double const c = (std::sin (kHorizonDeg * kDeg) - std::sin (lat * kDeg) * std::sin (dec * kDeg))
        / (std::cos (lat * kDeg) * std::cos (dec * kDeg));
      if (c <= -1.0) {t.polarDay = true; return t;}
      if (c >= 1.0) {t.polarNight = true; return t;}
      double const h0 = std::acos (c) / kDeg;          // angolo orario dell'alba, gradi
      double const noonMin = 720.0 - 4.0 * lon - eot;  // mezzogiorno vero, minuti UTC
      auto wrap = [] (double m) {
          int x = int (std::lround (m)) % 1440;
          return x < 0 ? x + 1440 : x;
        };
      t.sunriseMin = wrap (noonMin - 4.0 * h0);
      t.sunsetMin = wrap (noonMin + 4.0 * h0);
      return t;
    }

    // distanza circolare in minuti fra due ore del giorno
    inline int minutesApart (int a, int b)
    {
      int d = std::abs (a - b) % 1440;
      return d > 720 ? 1440 - d : d;
    }

    // parte del giorno nel proprio locatore: linea grigia all'alba e al tramonto (finestra di greyMinutes
    // minuti centrata sull'evento, come «GrayLineDuration» del band hopping WSPR), altrimenti giorno o notte
    enum class DayPart {Night = 0, Sunrise = 1, Day = 2, Sunset = 3};

    inline DayPart dayPart (qint64 utcMs, double lat, double lon, int greyMinutes)
    {
      auto const dt = QDateTime::fromMSecsSinceEpoch (utcMs, Qt::UTC);
      int const nowMin = dt.time ().hour () * 60 + dt.time ().minute ();
      auto const t = sunTimes (dt.date (), lat, lon);
      if (!t.polarDay && !t.polarNight && greyMinutes > 0)
        {
          int const half = greyMinutes / 2;
          if (minutesApart (nowMin, t.sunriseMin) <= half) return DayPart::Sunrise;
          if (minutesApart (nowMin, t.sunsetMin) <= half) return DayPart::Sunset;
        }
      return sunElevationDeg (utcMs, lat, lon) > kHorizonDeg ? DayPart::Day : DayPart::Night;
    }

    inline char const * dayPartName (DayPart p)
    {
      switch (p)
        {
        case DayPart::Sunrise: return "alba";
        case DayPart::Day: return "giorno";
        case DayPart::Sunset: return "tramonto";
        case DayPart::Night: break;
        }
      return "notte";
    }
  }
}

#endif
