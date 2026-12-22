// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 660, IC8TEM: banda satellite RS-44 con la correzione Doppler): il satellite visto dalla
// stazione. Lettura dei TLE da un testo qualsiasi, azimut, elevazione, distanza e velocita' radiale, prossimo passaggio.
// Solo calcoli (Qt Core): niente rete, radio o finestre. L'orbita la calcola NbmSgp4.hpp.
//
// Riferimenti: SGP4 lavora in TEME; alla Terra si passa con il tempo siderale medio IAU-82 (Vallado, AIAA 2006-6753,
// appendice C), con UT1 = UTC e senza moto polare: l'errore resta sotto qualche centinaio di metri, molto meno di quello
// di un TLE del giorno. La stazione sta sull'ellissoide WGS84. Elevazione geometrica, senza rifrazione.
// Prove: tests/unit/common/test_nbm_sgp4.cpp
#ifndef NBM_SAT_ORBIT_HPP
#define NBM_SAT_ORBIT_HPP

#include <QDate>
#include <QString>
#include <QStringList>
#include <QtGlobal>
#include <cmath>

#include "NbmSgp4.hpp"

namespace nbm
{
  namespace sat
  {
    struct Tle
    {
      QString name;           // riga sopra il TLE, vuota se manca
      QString line1, line2;   // 69 caratteri, ripulite
      sgp4::Elements el;
      qint64 epochMs {0};     // epoca, UTC
    };

    struct Observer
    {
      double latDeg {0}, lonDeg {0};   // nord ed est positivi
      double altM {0};
    };

    struct Look
    {
      bool ok {false};
      double azDeg {0}, elDeg {0};     // azimut 0-360 da nord verso est
      double rangeKm {0};
      double rangeRateKmS {0};         // > 0 = si allontana
    };

    struct Pass
    {
      bool ok {false};
      qint64 aosMs {0}, losMs {0}, maxMs {0};   // UTC
      double maxElDeg {0}, aosAzDeg {0}, maxAzDeg {0}, losAzDeg {0};
    };

    namespace detail
    {
      constexpr double kDegPerRad = 180.0 / sgp4::kPi;
      constexpr double kDayMs = 86400000.0;
      constexpr double kUnixJd = 2440587.5;             // giorno giuliano dell'1/1/1970, ore 0
      constexpr qint64 kJ2000Ms = 946728000000LL;       // 1/1/2000, ore 12
      constexpr double kEarthRate = 7.2921158553e-5;    // radianti/s: la derivata di gmst ()
      constexpr double kMaxAgeMinutes = 5 * 365.25 * 1440.0;   // oltre 5 anni dall'epoca il TLE non dice piu' niente
      constexpr int kTleLength = 69;

      // testo incollato -> righe senza quelle vuote: qualsiasi fine riga, tabulazioni e spazi unificatori come spazi,
      // trattini tipografici come meno, via i caratteri invisibili e il «>» delle citazioni
      inline QStringList cleanLines (QString const& text)
      {
        QStringList lines;
        QString line;
        auto const endLine = [&lines, &line] {
          int start = 0;
          while (start < line.size () && (line.at (start).isSpace () || line.at (start) == QLatin1Char ('>'))) ++start;
          auto const s = line.mid (start).trimmed ();
          if (!s.isEmpty ()) lines.append (s);
          line.resize (0);
        };
        for (QChar const c : text)
          {
            ushort const u = c.unicode ();
            if (u == '\n' || u == '\r' || u == 0x2028 || u == 0x2029) endLine ();
            else if (u == '\t' || u == 0x00a0 || u == 0x2007 || u == 0x202f) line.append (QLatin1Char (' '));
            else if ((u >= 0x2010 && u <= 0x2015) || u == 0x2212) line.append (QLatin1Char ('-'));
            else if ((u < 0x200b || u > 0x200f) && u != 0xfeff) line.append (c);
          }
        endLine ();
        return lines;
      }

      // numero di catalogo di una riga TLE («1 44909U ...» o «2 44909 ...»), anche dopo altro testo; 0 = non e' una riga
      // TLE. pos: dove comincia
      inline int tleNumber (QString const& line, char digit, int * pos)
      {
        for (int p = line.indexOf (QLatin1Char (digit)); p >= 0; p = line.indexOf (QLatin1Char (digit), p + 1))
          {
            if (p + 8 > line.size () || line.at (p + 1) != QLatin1Char (' ')) continue;
            if (p > 0 && line.at (p - 1).isLetterOrNumber ()) continue;
            bool ok {false};
            int const n = line.mid (p + 2, 5).trimmed ().toInt (&ok);
            if (!ok || n <= 0) continue;
            *pos = p;
            return n;
          }
        return 0;
      }

      // campo numerico: solo cifre, segno e punto (toDouble da solo prenderebbe anche «nan» e «1e5»). point: il punto e'
      // scritto; se no e' sottinteso e nel campo non ci deve stare
      inline bool tleField (QString const& line, int pos, int len, bool point, double * value)
      {
        auto const s = line.mid (pos, len).trimmed ();
        for (QChar const c : s)
          {
            ushort const u = c.unicode ();
            if (!(u >= '0' && u <= '9') && u != '+' && u != '-' && !(point && u == '.')) return false;
          }
        bool ok {false};
        *value = s.toDouble (&ok);
        return ok;
      }

      // somma di controllo: le cifre piu' 1 per ogni meno, modulo 10
      inline int tleChecksum (QString const& line)
      {
        int sum = 0;
        for (int i = 0; i < kTleLength - 1 && i < line.size (); ++i)
          {
            ushort const u = line.at (i).unicode ();
            if (u >= '0' && u <= '9') sum += u - '0';
            else if (u == '-') ++sum;
          }
        return sum % 10;
      }

      // lunghezza e somma di controllo di una riga; toglie quello che segue. Restituisce il motivo del rifiuto
      inline QString tleTrim (QString * line, int number)
      {
        if (line->size () < kTleLength)
          return QStringLiteral ("riga %1 corta: %2 caratteri invece di %3")
            .arg (number).arg (line->size ()).arg (kTleLength);
        if (line->size () > kTleLength && line->at (kTleLength).isLetterOrNumber ())
          return QStringLiteral ("riga %1 lunga: piu' di %2 caratteri").arg (number).arg (kTleLength);
        line->truncate (kTleLength);
        int const want = tleChecksum (*line);
        if (line->at (kTleLength - 1).unicode () != '0' + want)
          return QStringLiteral ("riga %1: somma di controllo sbagliata (letta %2, calcolata %3)")
            .arg (number).arg (line->at (kTleLength - 1)).arg (want);
        return {};
      }

      // controlla le due righe e riempie gli elementi. Restituisce il motivo del rifiuto, vuoto = tutto bene
      inline QString readTle (QString line1, QString line2, int norad, Tle * out)
      {
        auto bad = tleTrim (&line1, 1);
        if (bad.isEmpty ()) bad = tleTrim (&line2, 2);
        if (!bad.isEmpty ()) return bad;
        // i punti decimali al loro posto: le colonne non sono scivolate
        QChar const dot = QLatin1Char ('.');
        if (line1.at (23) != dot) return QStringLiteral ("riga 1: colonne fuori posto");
        for (int column : {11, 20, 37, 46, 54})
          if (line2.at (column) != dot) return QStringLiteral ("riga 2: colonne fuori posto");

        double year {0}, day {0};
        if (!tleField (line1, 18, 2, false, &year) || !(year >= 0.0) || !tleField (line1, 20, 12, true, &day))
          return QStringLiteral ("riga 1: epoca non valida");
        QDate const newYear (int (year) + (year < 57.0 ? 2000 : 1900), 1, 1);     // 57-99 = 1957-1999, 00-56 = 2000-2056
        if (!(day >= 1.0 && day < newYear.daysInYear () + 1.0)) return QStringLiteral ("riga 1: epoca non valida");

        double mantissa {0}, exponent {0};              // « 91409-4» = 0,91409e-4
        if (!tleField (line1, 53, 6, false, &mantissa) || !tleField (line1, 59, 2, false, &exponent))
          return QStringLiteral ("riga 1: BSTAR non valido");

        double incl {0}, node {0}, ecc {0}, argp {0}, anomaly {0}, motion {0};
        if (!tleField (line2, 8, 8, true, &incl) || !tleField (line2, 17, 8, true, &node)
            || !tleField (line2, 26, 7, false, &ecc) || !tleField (line2, 34, 8, true, &argp)
            || !tleField (line2, 43, 8, true, &anomaly) || !tleField (line2, 52, 11, true, &motion))
          return QStringLiteral ("riga 2: numeri non validi");
        auto const angle = [] (double deg) {return deg >= 0.0 && deg <= 360.0;};
        if (!(incl >= 0.0 && incl <= 180.0) || !angle (node) || !angle (argp) || !angle (anomaly)
            || !(ecc >= 0.0) || !(motion > 0.0 && motion < 20.0))
          return QStringLiteral ("riga 2: numeri fuori campo");

        Tle t;
        t.line1 = line1;
        t.line2 = line2;
        t.el.norad = norad;
        t.el.epochJd = double (newYear.toJulianDay ()) - 0.5 + std::floor (day) - 1.0;
        t.el.epochFrac = day - std::floor (day);
        t.epochMs = qRound64 ((t.el.epochJd - kUnixJd + t.el.epochFrac) * kDayMs);
        t.el.bstar = mantissa / 1.0e5 * std::pow (10.0, exponent);
        t.el.inclo = incl / kDegPerRad;
        t.el.nodeo = node / kDegPerRad;
        t.el.ecco = ecc / 1.0e7;                        // sette cifre, sempre sotto 1
        t.el.argpo = argp / kDegPerRad;
        t.el.mo = anomaly / kDegPerRad;
        t.el.noKozai = motion * sgp4::kTwoPi / 1440.0;  // giri al giorno -> radianti al minuto
        *out = t;
        return {};
      }

      // la stazione nel riferimento terrestre (X verso Greenwich, Z verso il polo nord), ellissoide WGS84
      struct Site
      {
        double pos[3] {0, 0, 0};       // km
        double east[3] {0, 0, 0}, north[3] {0, 0, 0}, up[3] {0, 0, 0};
        double radius {0};             // km dal centro della Terra
      };

      inline bool makeSite (Observer const& o, Site * s)
      {
        if (!(o.latDeg >= -90.0 && o.latDeg <= 90.0) || !(o.lonDeg >= -360.0 && o.lonDeg <= 360.0)
            || !(o.altM > -1000.0 && o.altM < 100000.0)) return false;
        double const a = 6378.137;
        double const f = 1.0 / 298.257223563;
        double const e2 = f * (2.0 - f);
        double const sinLat = std::sin (o.latDeg / kDegPerRad);
        double const cosLat = std::cos (o.latDeg / kDegPerRad);
        double const sinLon = std::sin (o.lonDeg / kDegPerRad);
        double const cosLon = std::cos (o.lonDeg / kDegPerRad);
        double const n = a / std::sqrt (1.0 - e2 * sinLat * sinLat);
        double const h = o.altM / 1000.0;
        s->pos[0] = (n + h) * cosLat * cosLon;
        s->pos[1] = (n + h) * cosLat * sinLon;
        s->pos[2] = (n * (1.0 - e2) + h) * sinLat;
        s->radius = std::sqrt (s->pos[0] * s->pos[0] + s->pos[1] * s->pos[1] + s->pos[2] * s->pos[2]);
        s->east[0] = -sinLon;
        s->east[1] = cosLon;
        s->east[2] = 0.0;
        s->north[0] = -sinLat * cosLon;
        s->north[1] = -sinLat * sinLon;
        s->north[2] = cosLat;
        s->up[0] = cosLat * cosLon;
        s->up[1] = cosLat * sinLon;
        s->up[2] = sinLat;
        return true;
      }

      // tempo siderale medio di Greenwich IAU-82, in radianti (0..2 pi); UT1 = UTC
      inline double gmst (qint64 utcMs)
      {
        double const d = double (utcMs - kJ2000Ms) / kDayMs;
        double const t = d / 36525.0;
        // 876600 h * 3600 * t sono 86400 s al giorno: contano solo le parti di giorno, cosi' non si perdono cifre
        double const s = 67310.54841 + 86400.0 * (d - std::floor (d)) + 8640184.812866 * t + (0.093104 - 6.2e-6 * t) * t * t;
        double const theta = std::fmod (s / 86400.0, 1.0) * sgp4::kTwoPi;
        return theta < 0.0 ? theta + sgp4::kTwoPi : theta;
      }

      // da posizione e velocita' TEME (km, km/s) a quello che vede la stazione; theta = gmst ()
      inline Look lookTeme (double const r[3], double const v[3], double theta, Site const& s)
      {
        double const cosT = std::cos (theta);
        double const sinT = std::sin (theta);
        double const x = cosT * r[0] + sinT * r[1];
        double const y = cosT * r[1] - sinT * r[0];
        // velocita' rispetto alla Terra che gira: v - omega x r
        double const w[3] {cosT * v[0] + sinT * v[1] + kEarthRate * y, cosT * v[1] - sinT * v[0] - kEarthRate * x, v[2]};
        double const d[3] {x - s.pos[0], y - s.pos[1], r[2] - s.pos[2]};
        auto const dot = [] (double const a[3], double const b[3]) {return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];};
        double const east = dot (d, s.east);
        double const north = dot (d, s.north);
        double const up = dot (d, s.up);
        Look k;
        k.rangeKm = std::sqrt (dot (d, d));
        if (!(k.rangeKm > 0.0)) return {};
        k.rangeRateKmS = dot (d, w) / k.rangeKm;
        k.elDeg = std::atan2 (up, std::hypot (east, north)) * kDegPerRad;
        k.azDeg = std::atan2 (east, north) * kDegPerRad;
        if (k.azDeg < 0.0) k.azDeg += 360.0;
        if (k.azDeg >= 360.0) k.azDeg = 0.0;              // -1e-15 + 360 = 360
        k.ok = true;
        return k;
      }

      inline Look lookFrom (sgp4::Propagator const& p, Site const& s, qint64 utcMs)
      {
        auto const& el = p.elements ();
        double const minutes = (double (utcMs) - (el.epochJd - kUnixJd) * kDayMs) / 60000.0 - el.epochFrac * 1440.0;
        double r[3] {0, 0, 0};
        double v[3] {0, 0, 0};
        if (!(std::fabs (minutes) <= kMaxAgeMinutes) || !p.at (minutes, r, v)) return {};
        return lookTeme (r, v, gmst (utcMs), s);
      }

      // quanto in fretta puo' cambiare l'elevazione sotto minElDeg (gradi/s, per eccesso): velocita' al perigeo piu' la
      // rotazione della Terra, divise per la distanza piu' corta a cui il satellite arriva a quell'elevazione
      inline double maxElevationRate (sgp4::Elements const& el, Site const& s, double minElDeg)
      {
        double const n = el.noKozai / 60.0;
        double const a = std::cbrt (sgp4::kMu / (n * n));
        double const perigee = a * (1.0 - el.ecco) - 30.0;
        double const apogee = a * (1.0 + el.ecco) + 30.0;
        double const speed = std::sqrt (std::fmax (0.0, sgp4::kMu * (2.0 / std::fmax (perigee, 6000.0) - 1.0 / a)))
          + kEarthRate * apogee;
        double const sinEl = std::sin (minElDeg / kDegPerRad);
        double const cosEl = std::cos (minElDeg / kDegPerRad);
        double const side = perigee * perigee - s.radius * s.radius * cosEl * cosEl;
        double const range = std::sqrt (std::fmax (0.0, side)) - s.radius * sinEl;
        return 1.1 * speed / std::fmax (range, 150.0) * kDegPerRad;
      }
    }

    // cerca in un testo qualsiasi (risposta CelesTrak, elenco AMSAT, testo incollato a mano) il TLE del satellite norad:
    // la riga 1 e subito dopo la riga 2, con il nome sopra o senza. Se ce n'e' piu' di uno vale l'epoca piu' recente.
    // why: motivo del rifiuto, per il registro. Con false out resta com'era
    inline bool parseTle (QString const& text, int norad, Tle * out, QString * why = nullptr)
    {
      if (norad < 1 || norad > 99999)                     // il TLE ha cinque cifre
        {
          if (why) *why = QStringLiteral ("numero di catalogo %1 impossibile in un TLE").arg (norad);
          return false;
        }
      auto const lines = detail::cleanLines (text);
      Tle best;
      bool found {false};
      bool onlySecond {false};
      QString reason;
      for (int i = 0; i < lines.size (); ++i)
        {
          int pos1 {0}, pos2 {0};
          if (detail::tleNumber (lines.at (i), '1', &pos1) != norad)
            {
              if (detail::tleNumber (lines.at (i), '2', &pos2) == norad) onlySecond = true;
              continue;
            }
          int const second = i + 1 < lines.size () ? detail::tleNumber (lines.at (i + 1), '2', &pos2) : 0;
          Tle t;
          QString bad;
          if (!second)
            bad = onlySecond ? QStringLiteral ("righe scambiate: la riga 2 viene prima della riga 1")
              : QStringLiteral ("manca la riga 2 dopo la riga 1");
          else if (second != norad)
            bad = QStringLiteral ("numero di catalogo diverso nelle due righe: %1 e %2").arg (norad).arg (second);
          else
            bad = detail::readTle (lines.at (i).mid (pos1), lines.at (i + 1).mid (pos2), norad, &t);
          if (bad.isEmpty ())
            {
              int skip {0};
              auto name = i > 0 ? lines.at (i - 1) : QString {};
              if (!detail::tleNumber (name, '1', &skip) && !detail::tleNumber (name, '2', &skip))
                {
                  if (name.startsWith (QLatin1String ("0 "))) name = name.mid (2).trimmed ();   // formato 3LE di Space-Track
                  if (name.size () <= 24) t.name = name;  // piu' lungo e' una frase, non un nome
                }
              if (!found || t.epochMs > best.epochMs) best = t;
              found = true;
            }
          else
            {
              reason = bad;
            }
          if (second == norad) ++i;                       // la riga 2 e' gia' letta
        }
      if (found)
        {
          if (out) *out = best;
          if (why) why->clear ();
          return true;
        }
      if (reason.isEmpty ())
        {
          if (lines.isEmpty ()) reason = QStringLiteral ("testo vuoto");
          else if (onlySecond) reason = QStringLiteral ("manca la riga 1 del satellite %1").arg (norad);
          else reason = QStringLiteral ("satellite %1 non trovato nel testo").arg (norad);
        }
      if (why) *why = reason;
      return false;
    }

    // locatore di 4, 6 o 8 caratteri: centro del quadrato, quota 0. Con false out resta com'era
    inline bool observerFromGrid (QString const& grid, Observer * out)
    {
      auto const g = grid.trimmed ().toUpper ();
      int const n = g.size ();
      if (n != 4 && n != 6 && n != 8) return false;
      double lon = -180.0;
      double lat = -90.0;
      double cell = 20.0;                                 // larghezza in gradi; l'altezza e' la meta'
      for (int i = 0; i < n; i += 2)
        {
          bool const letters = i % 4 == 0;
          int const base = letters ? 'A' : '0';
          int const count = i == 0 ? 18 : letters ? 24 : 10;
          if (i > 0) cell /= count;
          int const x = g.at (i).unicode () - base;
          int const y = g.at (i + 1).unicode () - base;
          if (x < 0 || x >= count || y < 0 || y >= count) return false;
          lon += x * cell;
          lat += y * cell / 2.0;
        }
      if (!out) return true;
      out->lonDeg = lon + cell / 2.0;
      out->latDeg = lat + cell / 4.0;
      out->altM = 0.0;
      return true;
    }

    // il satellite visto dalla stazione. ok = falso: propagatore non valido, errore SGP4, stazione impossibile o piu' di
    // 5 anni dall'epoca del TLE
    inline Look look (sgp4::Propagator const& p, Observer const& o, qint64 utcMs)
    {
      detail::Site s;
      if (!detail::makeSite (o, &s)) return {};
      return detail::lookFrom (p, s, utcMs);
    }

    // il passaggio in corso a fromMs (aosMs nel passato) o il prossimo che comincia entro hours ore (al massimo 60 giorni);
    // ok = falso se non ce n'e'. AOS e LOS sono il primo e l'ultimo millisecondo con elevazione >= minElDeg (da -10 a 90)
    inline Pass nextPass (sgp4::Propagator const& p, Observer const& o, qint64 fromMs, double minElDeg = 0.0,
                          double hours = 48.0)
    {
      detail::Site s;
      if (!p.valid () || !detail::makeSite (o, &s)) return {};
      if (!(minElDeg >= -10.0 && minElDeg < 90.0) || !(hours >= 0.0)) return {};

      double const gone = -1000.0;                        // il satellite non c'e' piu' (decaduto, o TLE troppo vecchio)
      auto const el = [&p, &s, gone] (qint64 ms) {
        auto const k = detail::lookFrom (p, s, ms);
        return k.ok ? k.elDeg : gone;
      };
      // confine fra un istante sotto e uno sopra minElDeg, in qualsiasi ordine: restituisce quello sopra
      auto const edge = [&el, minElDeg] (qint64 below, qint64 above) {
        while (qAbs (above - below) > 1)
          {
            qint64 const mid = below + (above - below) / 2;
            if (el (mid) >= minElDeg) above = mid;
            else below = mid;
          }
        return above;
      };
      // il massimo fra due istanti con una sola culminazione in mezzo
      auto const top = [&el] (qint64 a, qint64 b) {
        while (a < b)
          {
            qint64 const mid = a + (b - a) / 2;
            if (el (mid + 1) > el (mid)) a = mid + 1;
            else b = mid;
          }
        return a;
      };

      qint64 const insideStep = 30000;                    // passo dentro il passaggio
      qint64 const longest = 6 * 3600000LL;               // nessun passaggio di un'orbita bassa dura tanto
      Pass pass;
      double e = el (fromMs);
      if (e <= gone) return {};
      if (e >= minElDeg)                                  // passaggio in corso: indietro fino all'inizio
        {
          qint64 t = fromMs;
          do
            {
              t -= insideStep;
              if (fromMs - t > longest) return {};
            }
          while (el (t) >= minElDeg);
          pass.aosMs = edge (t, t + insideStep);
        }
      else
        {
          // Sotto l'orizzonte si salta quanto basta perche' il satellite, anche salendo al massimo della velocita', non
          // possa essere gia' passato: i passaggi bassi non si perdono e il passo e' largo quando e' lontano. Vicino a
          // minElDeg il passo e' di 10 s; se li' il satellite culmina appena sotto, si cerca il massimo vero, che puo'
          // superare minElDeg per pochi secondi fra un campione e l'altro
          double const rate = detail::maxElevationRate (p.elements (), s, minElDeg);
          double const nearDeg = rate * 10.0;
          qint64 const end = fromMs + qint64 (std::fmin (hours, 60.0 * 24.0) * 3600000.0);
          qint64 before = fromMs;
          double eBefore = -91.0;
          qint64 t = fromMs;
          for (;;)
            {
              if (t >= end) return {};
              qint64 const next = qMin (end, t + qMax (qint64 (10000), qint64 ((minElDeg - e) / rate * 1000.0)));
              double const eNext = el (next);
              if (eNext <= gone) return {};               // caduto: dopo non ci sono altri passaggi
              if (eNext >= minElDeg)
                {
                  pass.aosMs = edge (t, next);
                  break;
                }
              if (e > eBefore && e >= eNext && minElDeg - e < nearDeg)
                {
                  qint64 const high = top (before, next);
                  if (el (high) >= minElDeg)
                    {
                      pass.aosMs = edge (before, high);
                      break;
                    }
                }
              before = t;
              eBefore = e;
              t = next;
              e = eNext;
            }
        }

      // avanti fino al tramonto, tenendo il campione piu' alto; il massimo vero gli sta accanto
      qint64 high = pass.aosMs;
      double eHigh = el (high);
      qint64 t = pass.aosMs;
      for (;;)
        {
          t += insideStep;
          if (t - pass.aosMs > longest) return {};
          e = el (t);
          if (e < minElDeg) break;
          if (e > eHigh)
            {
              eHigh = e;
              high = t;
            }
        }
      pass.losMs = edge (t, t - insideStep);
      pass.maxMs = top (qMax (pass.aosMs, high - insideStep), qMin (pass.losMs, high + insideStep));

      auto const aos = detail::lookFrom (p, s, pass.aosMs);
      auto const max = detail::lookFrom (p, s, pass.maxMs);
      auto const los = detail::lookFrom (p, s, pass.losMs);
      if (!aos.ok || !max.ok || !los.ok) return {};
      pass.aosAzDeg = aos.azDeg;
      pass.maxAzDeg = max.azDeg;
      pass.maxElDeg = max.elDeg;
      pass.losAzDeg = los.azDeg;
      pass.ok = true;
      return pass;
    }
  }
}

#endif
