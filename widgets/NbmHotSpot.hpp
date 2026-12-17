// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 403 (richiesta di IC8TEM del 13/12/2026): punti HOT A e B del meteor scatter per il rotore.
//
// Solo calcolo, senza Qt Widgets: si prova in tests/unit/common/test_nbm_hot_spot.cpp.
//
// Regole decise da IC8TEM il 13/12/2026 (docs/REQUISITI-IC8TEM.md, voce 403):
//  - A = a SINISTRA, B = a DESTRA di chi guarda verso il corrispondente (come YA-MS e YA-ROT). Per guardare lo
//    stesso punto il corrispondente usa la lettera opposta: la mia A e' la sua B.
//  - Scarto di serie: tabella dell'AMS Bulletin n. 203 (la stessa di lib/azdist.f90, riportata da W8WN,
//    https://www.qsl.net/w8wn/hscw/papers/ms_az_el.html): 21 gradi a 500 km ... 8 gradi a 2500 km, a passi di 100 km.
//    In alternativa la distanza del punto caldo dalla congiungente scritta a mano (W8WN: da 50 a 150 km).
//  - Lato migliore per le meteore sporadiche secondo l'ora solare del punto medio (OZ1RH, pagina di W8WN
//    https://www.qsl.net/w8wn/hscw/prop/spor-met.html): tratte nord-sud lato est dalle 06 alle 18, ovest dalle 18
//    alle 06; tratte est-ovest lato nord dalle 00 alle 12, sud dalle 12 alle 24; a sud dell'equatore nord e sud si
//    scambiano. Il lato si sceglie sul terreno e solo alla fine diventa A o B.
// Differenze volute da azdist.f90 (che resta com'e' per WSJT-X): li' A e' lo stesso punto per le due stazioni, a
// longitudine uguale le due stazioni ricevevano punti opposti, sulle tratte NNO-SSE il lato consigliato era quello
// sbagliato e sotto 500 km lo scarto dipendeva dalla tratta calcolata prima.
// Sfera di raggio medio: per un azimut d'antenna basta (l'ellissoide sposta di qualche decimo di grado).
#ifndef NBM_HOT_SPOT_HPP
#define NBM_HOT_SPOT_HPP

#include <QString>

#include <cmath>

namespace nbm
{
  namespace hot
  {
    enum class Method {AmsTable, SideKm};   // tabella AMS (di serie) oppure distanza dalla congiungente scritta a mano
    enum class Side {Auto, A, B};

    struct Options
    {
      Method method {Method::AmsTable};
      double sideKm {150.0};    // solo con Method::SideKm (proposta iniziale di IC8TEM)
      double layerKm {90.0};    // quota media delle scie, solo per l'elevazione mostrata (come YA-MS e YA-ROT)
      Side side {Side::Auto};
    };

    struct Result
    {
      bool valid {false};
      double distKm {0.0};
      double directAz {0.0};    // azimut diretto verso il corrispondente
      double offsetDeg {0.0};   // scarto dalla direzione diretta (positivo)
      double azA {0.0};         // HOT A: a sinistra
      double azB {0.0};         // HOT B: a destra
      double elDeg {0.0};       // elevazione del punto caldo alla quota delle scie
      Side best {Side::A};      // lato migliore per le sporadiche, gia' tradotto in A o B
      char bestGeo {'N'};       // lato migliore sul terreno: 'N', 'E', 'S', 'W'
      Side chosen {Side::A};    // A o B secondo Options::side (Auto = best)
      double chosenAz {0.0};
    };

    double constexpr kEarthKm = 6371.0088;
    double constexpr kPi = 3.14159265358979323846;
    inline double rad (double d) {return d * kPi / 180.0;}
    inline double deg (double r) {return r * 180.0 / kPi;}
    inline double norm360 (double a) {a = std::fmod (a, 360.0); return a < 0.0 ? a + 360.0 : a;}
    inline int azInt (double a) {return int (std::lround (norm360 (a))) % 360;}   // 359,6 -> 0, mai 360
    // differenza assoluta fra due direzioni, 0..180
    inline double angleDiff (double a, double b) {return std::fabs (norm360 (a - b + 180.0) - 180.0);}

    inline bool isMsMode (QString const& mode)
    {
      return mode == QLatin1String {"MSK144"} || mode == QLatin1String {"FSK441"} || mode == QLatin1String {"JT6M"}
        || mode == QLatin1String {"JTMS"} || mode == QLatin1String {"ISCAT"};
    }

    // Scarto in gradi dalla tabella AMS 203 (come daztab di lib/azdist.f90), interpolato a passi di 100 km.
    // Sotto 500 km resta 21 gradi, oltre 2600 km 8 gradi.
    inline double amsOffsetDeg (double km)
    {
      static double const tab[] = {21., 18., 16., 15., 14., 13., 12., 11., 10.7, 10.3, 10.,      // 500 .. 1500 km
                                   10., 10., 10., 10., 10., 9., 9., 9., 8., 8., 8.};             // 1600 .. 2600 km
      int const n = int (sizeof tab / sizeof tab[0]);
      if (!(km > 500.0)) return tab[0];
      double const x = (km - 500.0) / 100.0;
      int const i = int (x);
      if (i >= n - 1) return tab[n - 1];
      double const u = x - i;
      return tab[i] + u * (tab[i + 1] - tab[i]);
    }

    inline double distanceKm (double la1, double lo1, double la2, double lo2)
    {
      double const s1 = std::sin (rad (la2 - la1) / 2.0), s2 = std::sin (rad (lo2 - lo1) / 2.0);
      double const h = s1 * s1 + std::cos (rad (la1)) * std::cos (rad (la2)) * s2 * s2;
      return 2.0 * kEarthKm * std::asin (std::sqrt (std::fmin (1.0, h)));
    }

    inline double bearingDeg (double la1, double lo1, double la2, double lo2)
    {
      double const y = std::sin (rad (lo2 - lo1)) * std::cos (rad (la2));
      double const x = std::cos (rad (la1)) * std::sin (rad (la2)) - std::sin (rad (la1)) * std::cos (rad (la2)) * std::cos (rad (lo2 - lo1));
      return norm360 (deg (std::atan2 (y, x)));
    }

    inline void destination (double la, double lo, double az, double km, double * la2, double * lo2)
    {
      double const d = km / kEarthKm;
      double const p = std::asin (std::sin (rad (la)) * std::cos (d) + std::cos (rad (la)) * std::sin (d) * std::cos (rad (az)));
      double const l = rad (lo) + std::atan2 (std::sin (rad (az)) * std::sin (d) * std::cos (rad (la)),
                                              std::cos (d) - std::sin (rad (la)) * std::sin (p));
      *la2 = deg (p);
      *lo2 = norm360 (deg (l) + 180.0) - 180.0;
    }

    // elevazione (gradi) verso un punto a km di distanza a terra e layerKm di quota, stazione al livello del mare
    inline double elevationDeg (double km, double layerKm)
    {
      double const x = km / kEarthKm;
      return deg (std::atan2 (std::cos (x) - kEarthKm / (kEarthKm + layerKm), std::sin (x)));
    }

    // Calcolo completo. Latitudini e longitudini in gradi (est positivo), utcHours = ora UTC (0-24) per il lato migliore.
    inline Result compute (double myLat, double myLon, double dxLat, double dxLon, double utcHours, Options const& o)
    {
      Result r;
      r.distKm = distanceKm (myLat, myLon, dxLat, dxLon);
      if (!(r.distKm >= 1.0) || r.distKm > 19000.0) return r;    // stesso quadrato o quasi agli antipodi: nessuna tratta
      r.directAz = bearingDeg (myLat, myLon, dxLat, dxLon);
      double midLat = 0.0, midLon = 0.0;
      destination (myLat, myLon, r.directAz, r.distKm / 2.0, &midLat, &midLon);
      double const bMid = bearingDeg (midLat, midLon, dxLat, dxLon);   // direzione della tratta nel punto medio
      double side = 0.0;   // distanza dei punti caldi dalla congiungente (km)
      if (o.method == Method::SideKm)
        {
          side = std::fmax (1.0, o.sideKm);
          double laA, loA, laB, loB;
          destination (midLat, midLon, bMid - 90.0, side, &laA, &loA);
          destination (midLat, midLon, bMid + 90.0, side, &laB, &loB);
          r.azA = bearingDeg (myLat, myLon, laA, loA);
          r.azB = bearingDeg (myLat, myLon, laB, loB);
          r.offsetDeg = angleDiff (r.azA, r.directAz);
        }
      else
        {
          r.offsetDeg = amsOffsetDeg (r.distKm);
          r.azA = norm360 (r.directAz - r.offsetDeg);
          r.azB = norm360 (r.directAz + r.offsetDeg);
          side = r.distKm / 2.0 * std::tan (rad (r.offsetDeg));
        }
      {
        double la, lo;
        destination (midLat, midLon, bMid - 90.0, side, &la, &lo);
        r.elDeg = elevationDeg (distanceKm (myLat, myLon, la, lo), o.layerKm);
      }
      // lato migliore per le sporadiche: ora solare del punto medio e orientamento della tratta nel punto medio
      double const local = norm360 ((utcHours + midLon / 15.0) * 15.0) / 15.0;
      double const orient = std::fmod (bMid, 180.0);
      double want;
      if (orient >= 45.0 && orient < 135.0)     // tratta est-ovest
        {
          bool north = local < 12.0;
          if (midLat < 0.0) north = !north;     // emisfero australe
          want = north ? 0.0 : 180.0;
        }
      else                                      // tratta nord-sud
        want = local >= 6.0 && local < 18.0 ? 90.0 : 270.0;
      r.bestGeo = want == 0.0 ? 'N' : want == 90.0 ? 'E' : want == 180.0 ? 'S' : 'W';
      r.best = angleDiff (bMid - 90.0, want) <= 90.0 ? Side::A : Side::B;   // A = sinistra guardando verso il DX
      r.chosen = o.side == Side::Auto ? r.best : o.side;
      r.chosenAz = r.chosen == Side::A ? r.azA : r.azB;
      r.valid = true;
      return r;
    }

    // Azimut da mandare al rotore: HOT solo se la casella e' accesa, nei modi MS e con una tratta valida;
    // altrimenti l'azimut diretto. Il puntamento verso un aereo (aircraft scatter) non passa mai di qui.
    inline int rotorAzimuth (int directAz, bool hotOn, QString const& mode, Result const& r)
    {
      if (hotOn && isMsMode (mode) && r.valid) return azInt (r.chosenAz);
      return azInt (directAz);
    }

    inline QChar letter (Side s) {return s == Side::B ? QLatin1Char {'B'} : QLatin1Char {'A'};}

    // lato sul terreno del punto scelto: quello migliore o il suo opposto ('N', 'E', 'S', 'W')
    inline char chosenGeo (Result const& r)
    {
      if (r.chosen == r.best) return r.bestGeo;
      switch (r.bestGeo) {case 'N': return 'S'; case 'S': return 'N'; case 'E': return 'W'; default: return 'E';}
    }

    // IC8TEM 17/12 (verifica 451, punto R5-6): «No, solo a inizio sked». Con il lato Automatico il lato si sceglie
    // all'inizio dello sked e resta quello fino al cambio di DX: a meta' sked il rotore non gira da solo, anche se
    // l'ora del punto medio passa le 06, le 12 o le 18 e il lato migliore cambia.
    // Lo sked e' il nominativo del DX piu' il quadrato a 4 caratteri (JN70 che diventa JN70CN e' lo stesso sked).
    struct SkedLatch
    {
      QString key;
      Side side {Side::Auto};   // Auto = nessuno sked fissato
    };

    inline QString skedKey (QString const& call, QString const& grid)
    {
      return call.trimmed ().toUpper () + QLatin1Char {'|'} + grid.trimmed ().left (4).toUpper ();
    }

    // lato da usare: A o B scelti a mano passano sempre (e lo sked fissato si scorda); con Automatico resta il lato
    // migliore del primo calcolo dello sked
    inline Side skedSide (SkedLatch & latch, QString const& key, Side configured, Side bestNow)
    {
      if (configured != Side::Auto) {latch = SkedLatch {}; return configured;}
      if (latch.key != key || latch.side == Side::Auto) latch = SkedLatch {key, bestNow == Side::B ? Side::B : Side::A};
      return latch.side;
    }

    // lo stesso risultato con un altro lato scelto: azimut del punto e, con chosenGeo, il lato sul terreno
    inline Result withChosen (Result r, Side s)
    {
      r.chosen = s == Side::Auto ? r.best : s;
      r.chosenAz = r.chosen == Side::A ? r.azA : r.azB;
      return r;
    }
  }
}

#endif
