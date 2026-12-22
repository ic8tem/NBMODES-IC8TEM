// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 660, IC8TEM: banda satellite RS-44 con la correzione Doppler): prove di NbmSgp4.hpp e
// NbmSatOrbit.hpp. I valori di confronto non vengono da questo codice:
//  - orbite: i vettori di «Revisiting Spacetrack Report #3» (Vallado, Crawford, Hujsak, Kelso, AIAA 2006-6753,
//    https://celestrak.org/publications/AIAA/2006-6753/), file SGP4-VER.TLE e tcppver.out, letti dalla copia pubblica
//    https://github.com/brandon-rhodes/python-sgp4/tree/master/sgp4
//  - azimut, elevazione, distanza e velocita' radiale: JPL Horizons (https://ssd.jpl.nasa.gov/api/horizons.api,
//    COMMAND='TLE', chiesti il 22/12/2026 con il TLE inventato qui sotto)
//  - tempo siderale, stazione e puntamento: T. S. Kelso, «Orbital Coordinate Systems» parti II e III,
//    https://celestrak.org/columns/v02n02/ e https://celestrak.org/columns/v02n03/
// Il TLE «tipo RS-44» e' inventato: quelli veri si scaricano, nel codice non ci stanno.

#include <QtTest>
#include <QDateTime>
#include <QStringList>
#include <QVector>
#include <algorithm>
#include <cmath>
#include <limits>

#include "NbmSatOrbit.hpp"

using namespace nbm::sat;
using nbm::sgp4::Elements;
using nbm::sgp4::Propagator;

namespace
{
  // satelliti della lista di Vallado con periodo sotto 225 minuti
  char const kLowOrbits[] =
    "#   TEME example (eccentricita' 0,186)\n"
    "1 00005U 58002B   00179.78495062  .00000023  00000-0  28098-4 0  4753\n"
    "2 00005  34.2682 348.7242 1859667 331.7664  19.3264 10.82419157413667\n"
    "#   DELTA 1 DEB, attrito medio\n"
    "1 06251U 62025E   06176.82412014  .00008885  00000-0  12808-3 0  3985\n"
    "2 06251  58.0579  54.0425 0030035 139.1568 221.1854 15.56387291  6774\n"
    "#   SL-6 R/B(2), ultimo TLE prima del rientro\n"
    "1 22312U 93002D   06094.46235912  .99999999  81888-5  49949-3 0  3953\n"
    "2 22312  62.1486  77.4698 0308723 267.9229  88.7392 15.95744531 98783\n"
    "#   CBERS 2, eccentricita' sotto 0,0001\n"
    "1 28057U 03049A   06177.78615833  .00000060  00000-0  35940-4 0  1836\n"
    "2 28057  98.4283 247.6961 0000884  88.1964 271.9322 14.35478080140550\n"
    "#   COSMOS 2405, perigeo a 127 km\n"
    "1 28350U 04020A   06167.21788666  .16154492  76267-5  18678-3 0  8894\n"
    "2 28350  64.9977 345.6130 0024870 260.7578  99.9590 16.47856722116490\n"
    "#   MINOTAUR R/B, perigeo sotto terra (-51 km), rientra in 50 minuti\n"
    "1 28872U 05037B   05333.02012661  .25992681  00000-0  24476-3 0  1534\n"
    "2 28872  96.4736 157.9986 0303955 244.0492 110.6523 16.46015938 10708\n"
    "#   SL-14 DEB, rientra dopo 420 minuti\n"
    "1 29141U 85108AA  06170.26783845  .99999999  00000-0  13519-0 0   718\n"
    "2 29141  82.4288 273.4882 0015848 277.2124  83.9133 15.93343074  6828\n"
    "#   SL-12 DEB, perigeo a 212 km (attrito in forma ridotta)\n"
    "1 29238U 06022G   06177.28732010  .00766286  10823-4  13334-2 0   101\n"
    "2 29238  51.5595 213.7903 0202579  95.2503 267.9010 15.73823839  1061\n"
    "#   prova originale di Spacetrack Report #3\n"
    "1 88888U          80275.98708465  .00073094  13844-3  66816-4 0    87\n"
    "2 88888  72.8435 115.9689 0086731  52.6988 110.5714 16.05824518  1058\n";

  // alcuni di quelli sopra i 225 minuti: servono SDP4, che qui non c'e'
  char const kHighOrbits[] =
    "1 04632U 70093B   04031.91070959 -.00000084  00000-0  10000-3 0  9955\n"
    "2 04632  11.4628 273.1101 1450506 207.6000 143.9350  1.20231981 44145\n"
    "1 08195U 75081A   06176.33215444  .00000099  00000-0  11873-3 0   813\n"
    "2 08195  64.1586 279.0717 6877146 264.7651  20.2257  2.00491383225656\n"
    "1 16925U 86065D   06151.67415771  .02550794 -30915-6  18784-3 0  4486\n"
    "2 16925  62.0906 295.0239 5596327 245.1593  47.9690  4.88511875148616\n"
    "1 24208U 96044A   06177.04061740 -.00000094  00000-0  10000-3 0  1600\n"
    "2 24208   3.8536  80.0121 0026640 311.0977  48.3000  1.00778054 36119\n"
    "1 28129U 03058A   06175.57071136 -.00000104  00000-0  10000-3 0   459\n"
    "2 28129  54.7298 324.8098 0048506 266.2640  93.1663  2.00562768 18443\n";

  // righe di tcppver.out: minuti dall'epoca, posizione TEME (km), velocita' (km/s)
  struct Row
  {
    int sat;
    double minutes;
    double r[3];
    double v[3];
  };
  Row const kRows[] =
    {
      {5, 0.0, {7022.46529266, -1400.08296755, 0.03995155}, {1.893841015, 6.405893759, 4.534807250}},
      {5, 360.0, {-7154.03120202, -3783.17682504, -3536.19412294}, {4.741887409, -4.151817765, -2.093935425}},
      {5, 1440.0, {-938.55923943, -6268.18748831, -4294.02924751}, {7.536105209, -0.427127707, 0.989878080}},
      {5, 2880.0, {-8650.73082219, -1914.93811525, -3007.03603443}, {3.067165127, -4.828384068, -2.515322836}},
      {5, 4320.0, {-9060.47373569, 4658.70952502, 813.68673153}, {-2.232832783, -4.110453490, -3.157345433}},
      {6251, 0.0, {3988.31022699, 5498.96657235, 0.90055879}, {-3.290032738, 2.357652820, 6.496623475}},
      {6251, 120.0, {-3935.69800083, 409.10980837, 5471.33577327}, {-3.374784183, -6.635211043, -1.942056221}},
      {6251, 1440.0, {-2777.14682335, -5663.16031708, -2462.54889123}, {4.915493146, 0.123328992, -5.896495091}},
      {6251, 2880.0, {1159.27802897, 5056.60175495, 4353.49418579}, {-5.968060341, -2.314790406, 4.230722669}},
      {22312, 54.2028672, {306.10478453, -5816.45655525, -2979.55846068}, {3.950663855, 3.415332543, -5.879974329}},
      {22312, 254.2028672, {3269.54341810, 3029.00081083, -4704.67969713}, {-0.526711345, 6.812157950, 3.929825087}},
      {22312, 474.2028672, {-3181.54698042, -3831.29976506, 4096.80242787}, {1.114159970, -6.104773578, -4.829967400}},
      {28057, 0.0, {-2715.28237486, -6619.26436889, -0.01341443}, {-1.008587273, 0.422782003, 7.385272942}},
      {28057, 120.0, {-1816.87920942, -1835.78762132, 6661.07926465}, {2.325140071, 6.655669329, 2.463394512}},
      {28057, 1440.0, {688.16056594, 4124.87618964, 5794.55994449}, {2.810973665, 5.479585563, -4.224866316}},
      {28057, 2880.0, {1788.42334580, 1990.50530957, -6640.59337725}, {-2.074169091, -6.683381288, -2.562777776}},
      {28350, 0.0, {6333.08123128, -1580.82852326, 90.69355720}, {0.714634423, 3.224246550, 7.083128132}},
      {28350, 120.0, {-3990.93845855, 3052.98341907, 4155.32700629}, {-5.909006188, -0.876307966, -5.039131404}},
      {28350, 1440.0, {-4527.90871828, -723.29199041, -4527.44608319}, {5.121674217, -3.909895427, -4.500218556}},
      {28872, 0.0, {-6131.82730456, 2446.52815528, -253.64211033}, {-0.144920228, 0.995100963, 7.658645067}},
      {28872, 5.0, {-5799.24256134, 2589.14811119, 2011.54515100}, {2.325207364, -0.047125672, 7.296234071}},
      {28872, 30.0, {2896.99663534, -440.04738594, 5954.92675486}, {6.211488246, -2.926949815, -3.433959806}},
      {28872, 50.0, {5548.43325922, -2480.16469245, -1979.24314527}, {-2.763269534, 0.199691915, -7.482796996}},
      {29141, 20.0, {931.80883587, -1017.17852239, 6529.19244527}, {-0.298847918, 7.613891977, 1.226399480}},
      {29141, 200.0, {916.34911813, -884.08649248, 6491.09810362}, {-0.302163049, 7.669887109, 1.084336909}},
      {29141, 420.0, {-852.93910071, 192.65232023, -6322.47054784}, {0.396006194, -7.882964919, -0.289331517}},
      {29238, 0.0, {-5566.59512819, -3789.75991159, 67.60382245}, {2.873759367, -3.825340523, 6.023253926}},
      {29238, 720.0, {-5776.81371622, -118.64155319, -3641.22052418}, {-2.539917207, -5.622701582, 4.403125405}},
      {29238, 1440.0, {-2629.55011449, 3400.98040158, -5344.38217129}, {-6.368548448, -3.998963509, 0.577253064}},
      {88888, 0.0, {2328.96975262, -5995.22051338, 1719.97297192}, {2.912073281, -0.983417956, -7.090816210}},
      {88888, 120.0, {1020.69234558, 2286.56260634, -6191.55565927}, {-3.746543902, 6.467532721, 1.827985678}},
      {88888, 1440.0, {2742.55398832, -6079.67009123, -326.39012649}, {1.948497651, 1.211072678, -7.356193131}},
    };

  // orbita tipo RS-44 (circa 1175 x 1510 km, 82,5 gradi, 12,8 giri al giorno): numeri inventati, anche quello di catalogo
  constexpr int kNorad = 99044;
  QString line1 () {return QStringLiteral ("1 99044U 26999A   26340.51234567  .00000031  00000-0  81234-4 0  9995");}
  QString line2 () {return QStringLiteral ("2 99044  82.5125 123.4567 0217500  71.2345 291.6789 12.79912345    12");}
  QString pair () {return line1 () + QLatin1Char ('\n') + line2 () + QLatin1Char ('\n');}

  // rimette la somma di controllo dopo una modifica (rifatta qui, per non fidarsi di quella da provare)
  QString signedLine (QString line)
  {
    line.truncate (68);
    int sum = 0;
    for (QChar const c : qAsConst (line)) sum += c == QLatin1Char ('-') ? 1 : c.isDigit () ? c.digitValue () : 0;
    return line + QString::number (sum % 10);
  }

  // riga con un pezzo cambiato a partire da una colonna (da 0), somma di controllo giusta
  QString changed (QString const& line, int pos, QString const& piece)
  {
    return signedLine (QString (line).replace (pos, piece.size (), piece));
  }

  Tle tleOf (QString const& text, int norad)
  {
    Tle t;
    return parseTle (text, norad, &t) ? t : Tle {};
  }

  Tle rsTle () {return tleOf (pair (), kNorad);}

  qint64 utc (int year, int month, int day, int hour, int minute, int second = 0)
  {
    return QDateTime (QDate (year, month, day), QTime (hour, minute, second), Qt::UTC).toMSecsSinceEpoch ();
  }

  bool within (double a, double b, double tolerance) {return std::fabs (a - b) <= tolerance;}   // falso anche con i NaN

  // differenza fra due azimut, fra -180 e 180
  double turn (double a, double b) {return std::remainder (a - b, 360.0);}

  // punto della Terra sotto il satellite, con i conti rifatti qui (WGS84, per approssimazioni)
  Observer subPoint (double const r[3], double theta)
  {
    double const e2 = 6.69437999014e-3;
    double const x = std::cos (theta) * r[0] + std::sin (theta) * r[1];
    double const y = std::cos (theta) * r[1] - std::sin (theta) * r[0];
    double const rho = std::hypot (x, y);
    double lat = std::atan2 (r[2], rho);
    double n = 6378.137;
    for (int i = 0; i < 20; ++i)
      {
        n = 6378.137 / std::sqrt (1.0 - e2 * std::sin (lat) * std::sin (lat));
        lat = std::atan2 (r[2] + e2 * n * std::sin (lat), rho);
      }
    Observer o;
    o.latDeg = lat * 180.0 / nbm::sgp4::kPi;
    o.lonDeg = std::atan2 (y, x) * 180.0 / nbm::sgp4::kPi;
    o.altM = (rho / std::cos (lat) - n) * 1000.0;       // quota del satellite
    return o;
  }

  // tutti i passaggi di fila fra due istanti
  QVector<Pass> chain (Propagator const& p, Observer const& o, qint64 from, qint64 to, double minEl = 0.0)
  {
    QVector<Pass> v;
    while (from < to && v.size () < 1000)
      {
        auto const k = nextPass (p, o, from, minEl, double (to - from) / 3600000.0);
        if (!k.ok) break;
        v.append (k);
        from = k.losMs + 1;
      }
    return v;
  }
}

class TestNbmSgp4
  : public QObject
{
  Q_OBJECT

private:
  // ---- SGP4 -------------------------------------------------------------------------------------------------------

  // le cifre pubblicate, entro 1 mm e 0,01 mm/s: 9 satelliti, da eccentricita' 0,186 a perigeo sotto terra
  Q_SLOT void published_vectors ()
  {
    Propagator p;
    int last = 0;
    int satellites = 0;
    double worstR = 0;
    double worstV = 0;
    for (auto const& row : kRows)
      {
        if (row.sat != last)
          {
            Tle t;
            QString why;
            QVERIFY2 (parseTle (QString::fromLatin1 (kLowOrbits), row.sat, &t, &why), qPrintable (why));
            QCOMPARE (t.el.norad, row.sat);
            p = Propagator (t.el);
            QVERIFY (p.valid ());
            last = row.sat;
            ++satellites;
          }
        double r[3];
        double v[3];
        QVERIFY (p.at (row.minutes, r, v));
        for (int i = 0; i < 3; ++i)
          {
            QVERIFY2 (within (r[i], row.r[i], 1.0e-6) && within (v[i], row.v[i], 1.0e-8),
                      qPrintable (QStringLiteral ("%1 a %2 minuti, asse %3: %4 km e %5 km/s invece di %6 e %7")
                                  .arg (row.sat).arg (row.minutes).arg (i).arg (r[i], 0, 'f', 8).arg (v[i], 0, 'f', 9)
                                  .arg (row.r[i], 0, 'f', 8).arg (row.v[i], 0, 'f', 9)));
            worstR = std::fmax (worstR, std::fabs (r[i] - row.r[i]));
            worstV = std::fmax (worstV, std::fabs (v[i] - row.v[i]));
          }
      }
    QCOMPARE (satellites, 9);
    qInfo ("%d vettori pubblicati, scarto massimo %.1e km e %.1e km/s", int (sizeof kRows / sizeof kRows[0]), worstR,
           worstV);
  }

  // i satelliti decaduti: tcppver.out si ferma qui con un errore SGP4 (eccentricita' o quota sotto terra)
  Q_SLOT void published_errors ()
  {
    struct {int sat; double lastGood; double error;} const cases[] =
      {{22312, 474.2028672, 494.2028672}, {28350, 1440.0, 1560.0}, {28872, 50.0, 55.0}, {29141, 420.0, 440.0}};
    for (auto const& c : cases)
      {
        Propagator const p (tleOf (QString::fromLatin1 (kLowOrbits), c.sat).el);
        double r[3] {1, 1, 1};
        double v[3] {1, 1, 1};
        QVERIFY (p.at (c.lastGood, r, v));
        QVERIFY2 (!p.at (c.error, r, v), qPrintable (QString::number (c.sat)));
        for (int i = 0; i < 3; ++i) QVERIFY (r[i] == 0.0 && v[i] == 0.0);
        QVERIFY (p.at (c.lastGood, r, v));              // l'errore non lascia traccia
      }
  }

  Q_SLOT void deep_space_is_not_valid ()
  {
    for (int sat : {4632, 8195, 16925, 24208, 28129})
      {
        Tle t;
        QString why;
        QVERIFY2 (parseTle (QString::fromLatin1 (kHighOrbits), sat, &t, &why), qPrintable (why));   // il TLE e' buono
        Propagator const p (t.el);
        double r[3];
        double v[3];
        QVERIFY (!p.valid ());
        QVERIFY (!p.at (0.0, r, v));
        QVERIFY (r[0] == 0.0 && v[2] == 0.0);
        QVERIFY (!look (p, Observer {}, t.epochMs).ok);
      }
    // il confine e' a 225 minuti
    auto e = rsTle ().el;
    e.ecco = 0.001;
    e.noKozai = nbm::sgp4::kTwoPi / 224.0;
    QVERIFY (Propagator (e).valid ());
    e.noKozai = nbm::sgp4::kTwoPi / 226.0;
    QVERIFY (!Propagator (e).valid ());
  }

  // dati insensati: non valido, niente eccezioni e niente NaN
  Q_SLOT void absurd_elements ()
  {
    double const nan = std::numeric_limits<double>::quiet_NaN ();
    double const inf = std::numeric_limits<double>::infinity ();
    auto const good = rsTle ().el;
    QVERIFY (Propagator (good).valid ());
    QCOMPARE (Propagator (good).elements ().norad, kNorad);
    QVERIFY (!Propagator ().valid ());
    QVERIFY (!Propagator (Elements {}).valid ());
    QVector<Elements> bad;
    auto const add = [&bad, &good] (double Elements::* field, double value) {
      auto e = good;
      e.*field = value;
      bad.append (e);
    };
    for (double x : {nan, inf, -inf})
      for (auto field : {&Elements::epochJd, &Elements::epochFrac, &Elements::bstar, &Elements::inclo, &Elements::nodeo,
                         &Elements::ecco, &Elements::argpo, &Elements::mo, &Elements::noKozai})
        add (field, x);
    for (double x : {-0.1, 1.0, 2.0}) add (&Elements::ecco, x);
    for (double x : {-0.1, 3.2}) add (&Elements::inclo, x);
    for (double x : {0.0, -0.05, 1.0, 1.0e6}) add (&Elements::noKozai, x);     // fermo, all'indietro, dentro la Terra
    for (int i = 0; i < bad.size (); ++i)
      {
        Propagator const p (bad.at (i));
        double r[3];
        double v[3];
        QVERIFY2 (!p.valid (), qPrintable (QString::number (i)));
        QVERIFY (!p.at (10.0, r, v));
        for (int k = 0; k < 3; ++k) QVERIFY (r[k] == 0.0 && v[k] == 0.0);
      }
    // un'orbita che va sotto terra: falso solo nel pezzo sotto terra, come nel codice di riferimento
    auto deep = good;
    deep.ecco = 0.5;
    Propagator const under (deep);
    int above = 0;
    int below = 0;
    for (int m = 0; m <= 113; ++m)
      {
        double r[3];
        double v[3];
        if (under.at (m, r, v))
          {
            ++above;
            QVERIFY (std::sqrt (r[0] * r[0] + r[1] * r[1] + r[2] * r[2]) >= nbm::sgp4::kRadiusKm - 1.0e-6);
          }
        else ++below;
      }
    QVERIFY2 (above > 20 && below > 20, qPrintable (QStringLiteral ("%1 %2").arg (above).arg (below)));
    // tempi impossibili: o falso o numeri finiti
    Propagator const p (good);
    for (double t : {nan, inf, -inf, 1.0e6, -1.0e6, 1.0e9, -1.0e9, 1.0e200, -1.0e200, 1.0e308})
      {
        double r[3];
        double v[3];
        bool const ok = p.at (t, r, v);
        for (int k = 0; k < 3; ++k) QVERIFY (std::isfinite (r[k]) && std::isfinite (v[k]));
        if (!std::isfinite (t)) QVERIFY (!ok);
      }
  }

  // l'orbita inventata e' quella voluta: quota fra 1175 e 1510 km circa, 112,5 minuti a giro
  Q_SLOT void rs44_like_orbit ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    double low = 1.0e9;
    double high = 0;
    for (int m = 0; m <= 1440; ++m)
      {
        double r[3];
        double v[3];
        QVERIFY (p.at (m, r, v));
        double const alt = std::sqrt (r[0] * r[0] + r[1] * r[1] + r[2] * r[2]) - 6378.137;
        low = std::fmin (low, alt);
        high = std::fmax (high, alt);
      }
    QVERIFY2 (within (low, 1175.0, 15.0) && within (high, 1510.0, 15.0),
              qPrintable (QStringLiteral ("%1 %2").arg (low).arg (high)));
  }

  // ---- lettura dei TLE ----------------------------------------------------------------------------------------------

  Q_SLOT void tle_two_and_three_lines ()
  {
    Tle t;
    QString why = QStringLiteral ("vecchio motivo");
    QVERIFY2 (parseTle (pair (), kNorad, &t, &why), qPrintable (why));
    QVERIFY (why.isEmpty ());
    QVERIFY (t.name.isEmpty ());
    QCOMPARE (t.line1, line1 ());
    QCOMPARE (t.line2, line2 ());
    QCOMPARE (t.el.norad, kNorad);
    // 26340,51234567: 6 dicembre 2026, 0,51234567 giorni = 44266,666 s
    QCOMPARE (t.epochMs, utc (2026, 12, 6, 12, 17, 46) + 666);
    QCOMPARE (t.el.epochJd, 2461380.5);
    QVERIFY (within (t.el.epochFrac, 0.51234567, 1.0e-12));
    double const rad = nbm::sgp4::kPi / 180.0;
    QVERIFY (within (t.el.bstar, 0.81234e-4, 1.0e-16));
    QVERIFY (within (t.el.inclo, 82.5125 * rad, 1.0e-14));
    QVERIFY (within (t.el.nodeo, 123.4567 * rad, 1.0e-14));
    QVERIFY (within (t.el.ecco, 0.02175, 1.0e-16));
    QVERIFY (within (t.el.argpo, 71.2345 * rad, 1.0e-14));
    QVERIFY (within (t.el.mo, 291.6789 * rad, 1.0e-14));
    QVERIFY (within (t.el.noKozai, 12.79912345 * 2.0 * nbm::sgp4::kPi / 1440.0, 1.0e-16));
    // tre righe, col nome di 24 caratteri riempito di spazi (CelesTrak) o con lo 0 davanti (Space-Track)
    QVERIFY (parseTle (QStringLiteral ("TIPO RS-44 & BREEZE     \r\n") + line1 () + QStringLiteral ("\r\n") + line2 ()
                       + QStringLiteral ("\r\n"), kNorad, &t));
    QCOMPARE (t.name, QStringLiteral ("TIPO RS-44 & BREEZE"));
    QVERIFY (parseTle (QStringLiteral ("0 TIPO RS-44\n") + pair (), kNorad, &t));
    QCOMPARE (t.name, QStringLiteral ("TIPO RS-44"));
    // solo controllo, senza uscita
    QVERIFY (parseTle (pair (), kNorad, nullptr));
    QVERIFY (!parseTle (pair (), 44909, nullptr));
  }

  // i numeri del satellite 5 letti da un altro programma (tests.py di python-sgp4, VANGUARD_ATTRS)
  Q_SLOT void tle_elements_as_python_sgp4 ()
  {
    auto const t = tleOf (QString::fromLatin1 (kLowOrbits), 5);
    QCOMPARE (t.el.epochJd, 2451722.5);
    QVERIFY (within (t.el.epochFrac, 0.78495062, 1.0e-12));
    QVERIFY (within (t.el.bstar, 2.8098e-05, 1.0e-18));
    QVERIFY (within (t.el.ecco, 0.1859667, 1.0e-15));
    QVERIFY (within (t.el.argpo, 5.790416027488515, 1.0e-14));
    QVERIFY (within (t.el.inclo, 0.5980929187319208, 1.0e-15));
    QVERIFY (within (t.el.mo, 0.3373093125574321, 1.0e-15));
    QVERIFY (within (t.el.noKozai, 0.04722944544077857, 1.0e-16));
    QVERIFY (within (t.el.nodeo, 6.08638547138321, 1.0e-14));
    QCOMPARE (t.epochMs, utc (2000, 6, 27, 18, 50, 19) + 734);        // 18:50:19,733568
  }

  // testo incollato a mano: spazi, righe vuote, CRLF, citazioni, spazi unificatori, meno tipografici, testo attorno
  Q_SLOT void tle_dirty_text ()
  {
    auto const check = [] (QString const& text, QString const& name) {
      Tle t;
      QString why;
      if (!parseTle (text, kNorad, &t, &why)) return why;
      if (t.line1 != line1 () || t.line2 != line2 ()) return QStringLiteral ("righe diverse");
      return t.name == name ? QString {} : QStringLiteral ("nome «%1»").arg (t.name);
    };
    auto const name = QStringLiteral ("TIPO RS-44");
    QString const nbsp {QChar (0x00a0)};
    QString const minus {QChar (0x2212)};
    QStringList texts;
    texts << QStringLiteral ("\r\n\r\n   TIPO RS-44  \r\n\r\n   ") + line1 () + QStringLiteral ("   \r\n\r\n\t") + line2 ()
      + QStringLiteral ("  \r\n\r\n");
    texts << QStringLiteral ("> TIPO RS-44\n> ") + line1 () + QStringLiteral ("\n> ") + line2 ();
    texts << QStringLiteral ("TIPO RS-44\r") + line1 () + QStringLiteral ("\r") + line2 ();          // solo CR
    texts << QString (name + QLatin1Char ('\n') + pair ()).replace (QLatin1Char (' '), nbsp);
    texts << name + QLatin1Char ('\n') + pair ().replace (QLatin1Char ('-'), minus);
    texts << QChar (0xfeff) + name + QLatin1Char ('\n') + pair ();                                  // file con il BOM
    texts << name + QStringLiteral ("\n10:15 ") + line1 () + QStringLiteral (" ciao\n<b>") + line2 ()
      + QStringLiteral ("</b>");
    for (int i = 0; i < texts.size (); ++i)
      {
        auto const why = check (texts.at (i), name);
        QVERIFY2 (why.isEmpty (), qPrintable (QStringLiteral ("testo %1: %2").arg (i).arg (why)));
      }
    // una frase sopra il TLE non e' il nome
    QCOMPARE (check (QStringLiteral ("Ecco il TLE che mi avevi chiesto ieri sera:\n") + pair (), QString {}), QString {});
  }

  // in un elenco si prende il satellite giusto, e fra piu' TLE dello stesso quello piu' recente
  Q_SLOT void tle_from_a_list ()
  {
    auto const newer = changed (line1 (), 18, QStringLiteral ("26345.50000000"));
    QString const before = QString::fromLatin1 (kLowOrbits) + QString::fromLatin1 (kHighOrbits);
    Tle t;
    QVERIFY (parseTle (before + QStringLiteral ("TIPO RS-44\n") + pair () + before, kNorad, &t));
    QCOMPARE (t.name, QStringLiteral ("TIPO RS-44"));
    QCOMPARE (t.line2, line2 ());
    QVERIFY (parseTle (before + pair () + before, 28350, &t));
    QCOMPARE (t.line1.mid (2, 5), QStringLiteral ("28350"));
    QVERIFY (parseTle (before, 5, &t));                 // scritto «00005»
    QCOMPARE (t.el.norad, 5);
    QString const newerPair = newer + QLatin1Char ('\n') + line2 () + QLatin1Char ('\n');
    for (QString const& text : QStringList {pair () + newerPair, newerPair + pair ()})
      {
        QVERIFY (parseTle (text, kNorad, &t));
        QCOMPARE (t.epochMs, utc (2026, 12, 11, 12, 0));
      }
    // un TLE rovinato non copre quello buono
    QVERIFY (parseTle (QString (newer).replace (68, 1, QStringLiteral ("x")) + QLatin1Char ('\n') + line2 ()
                       + QLatin1Char ('\n') + pair (), kNorad, &t));
    QCOMPARE (t.line1, line1 ());
  }

  // TLE rifiutati: falso, un motivo che si capisce, e l'uscita resta com'era
  Q_SLOT void tle_rejected ()
  {
    auto const nl = QStringLiteral ("\n");
    auto const l1 = line1 ();
    auto const l2 = line2 ();
    auto wrong1 = l1;
    wrong1.replace (68, 1, QStringLiteral ("4"));       // giusta: 5
    auto digit2 = l2;
    digit2.replace (10, 1, QStringLiteral ("3"));       // inclinazione 83 invece di 82, somma non aggiornata
    struct {QString text; char const * reason;} const cases[] =
      {
        {wrong1 + nl + l2, "riga 1: somma di controllo sbagliata (letta 4, calcolata 5)"},
        {l1 + nl + digit2, "riga 2: somma di controllo sbagliata"},
        {l2 + nl + l1, "righe scambiate"},
        {l1, "manca la riga 2"},
        {l1 + nl + QStringLiteral ("altro testo") + nl + l2, "manca la riga 2"},
        {l2, "manca la riga 1"},
        {l1 + nl + changed (l2, 2, QStringLiteral ("99045")), "numero di catalogo diverso nelle due righe: 99044 e 99045"},
        {l1.left (68) + nl + l2, "riga 1 corta: 68 caratteri"},
        {l1 + nl + l2.left (60), "riga 2 corta: 60 caratteri"},
        {l1 + QStringLiteral ("7") + nl + l2, "riga 1 lunga"},
        {QString (l1).replace (QStringLiteral ("   "), QStringLiteral (" ")) + nl + l2, "riga 1 corta"},  // spazi persi
        {signedLine (l1.left (17) + l1.mid (18) + QLatin1Char (' ')) + nl + l2, "riga 1: colonne fuori posto"},
        {l1 + nl + signedLine (l2.left (7) + l2.mid (8) + QLatin1Char (' ')), "riga 2: colonne fuori posto"},
        {changed (l1, 20, QStringLiteral ("000.51234567")) + nl + l2, "riga 1: epoca non valida"},
        {changed (l1, 20, QStringLiteral ("366.51234567")) + nl + l2, "riga 1: epoca non valida"},   // 2026: 365 giorni
        {changed (l1, 20, QStringLiteral ("34x")) + nl + l2, "riga 1: epoca non valida"},
        {changed (l1, 53, QStringLiteral (" 8x234-4")) + nl + l2, "riga 1: BSTAR non valido"},
        {l1 + nl + changed (l2, 26, QStringLiteral ("02x7500")), "riga 2: numeri non validi"},
        {l1 + nl + changed (l2, 26, QStringLiteral ("0.21750")), "riga 2: numeri non validi"},
        {l1 + nl + changed (l2, 52, QStringLiteral ("  .inf     ")), "riga 2: numeri non validi"},
        {l1 + nl + changed (l2, 8, QStringLiteral ("182.5125")), "riga 2: numeri fuori campo"},
        {l1 + nl + changed (l2, 17, QStringLiteral ("423.4567")), "riga 2: numeri fuori campo"},
        {l1 + nl + changed (l2, 52, QStringLiteral ("22")), "riga 2: numeri fuori campo"},
        {l1 + nl + changed (l2, 52, QStringLiteral (" 0.00000000")), "riga 2: numeri fuori campo"},
        {QString::fromLatin1 (kLowOrbits), "satellite 99044 non trovato"},
        {QStringLiteral ("No GP data found"), "satellite 99044 non trovato"},
        {QStringLiteral ("<html><body>403 Forbidden</body></html>"), "satellite 99044 non trovato"},
        {QString {}, "testo vuoto"},
        {QStringLiteral (" \r\n\t\r\n"), "testo vuoto"},
      };
    int i = 0;
    for (auto const& c : cases)
      {
        Tle t;
        t.name = QStringLiteral ("intatto");
        t.epochMs = 7;
        QString why;
        QVERIFY2 (!parseTle (c.text, kNorad, &t, &why), qPrintable (QStringLiteral ("caso %1 accettato").arg (i)));
        QVERIFY2 (why.contains (QString::fromLatin1 (c.reason)),
                  qPrintable (QStringLiteral ("caso %1: «%2» invece di «%3»")
                              .arg (i).arg (why, QString::fromLatin1 (c.reason))));
        QVERIFY (t.name == QStringLiteral ("intatto") && t.epochMs == 7 && t.el.norad == 0);
        QVERIFY (!parseTle (c.text, kNorad, nullptr));
        ++i;
      }
    // numeri di catalogo che in un TLE non ci stanno
    for (int norad : {0, -1, 100000, 799500766})
      {
        Tle t;
        QString why;
        QVERIFY (!parseTle (pair (), norad, &t, &why));
        QVERIFY (why.contains (QStringLiteral ("numero di catalogo")));
      }
  }

  // anno a due cifre: 57-99 = 1957-1999, 00-56 = 2000-2056
  Q_SLOT void tle_epoch_year ()
  {
    struct {char const * epoch; qint64 ms;} const cases[] =
      {
        {"57001.00000000", utc (1957, 1, 1, 0, 0)},
        {"69365.50000000", utc (1969, 12, 31, 12, 0)},
        {"99365.25000000", utc (1999, 12, 31, 6, 0)},
        {"00001.50000000", utc (2000, 1, 1, 12, 0)},
        {"00366.00000000", utc (2000, 12, 31, 0, 0)},   // bisestile
        {"28060.75000000", utc (2028, 2, 29, 18, 0)},
        {"56366.99999999", utc (2056, 12, 31, 23, 59, 59) + 999},
      };
    for (auto const& c : cases)
      {
        Tle t;
        QString why;
        QString const text = changed (line1 (), 18, QString::fromLatin1 (c.epoch)) + QLatin1Char ('\n') + line2 ();
        QVERIFY2 (parseTle (text, kNorad, &t, &why), qPrintable (why));
        QVERIFY2 (t.epochMs == c.ms,
                  qPrintable (QStringLiteral ("%1: %2").arg (QString::fromLatin1 (c.epoch)).arg (t.epochMs - c.ms)));
        // il giorno giuliano dice la stessa cosa, con la parte intera a meta' (…,5)
        QVERIFY (within ((t.el.epochJd - 2440587.5 + t.el.epochFrac) * 86400000.0, double (c.ms), 1.0));
        QVERIFY (t.el.epochJd == std::floor (t.el.epochJd) + 0.5 && t.el.epochFrac >= 0.0 && t.el.epochFrac < 1.0);
      }
  }

  // BSTAR con tutti i segni, come lo scrivono CelesTrak («00000+0») e AMSAT («00000-0»)
  Q_SLOT void tle_bstar ()
  {
    struct {char const * field; double value;} const cases[] =
      {{" 00000+0", 0.0}, {" 00000-0", 0.0}, {"-13525-3", -0.13525e-3}, {"+13525-3", 0.13525e-3}, {" 13519-0", 0.13519},
       {" 12956+1", 1.2956}, {"-30915-6", -0.30915e-6}};
    for (auto const& c : cases)
      {
        Tle t;
        QString const text = changed (line1 (), 53, QString::fromLatin1 (c.field)) + QLatin1Char ('\n') + line2 ();
        QVERIFY2 (parseTle (text, kNorad, &t), c.field);
        QVERIFY2 (within (t.el.bstar, c.value, 1.0e-15), c.field);
      }
  }

  // ---- stazione -------------------------------------------------------------------------------------------------------

  Q_SLOT void grid_to_position ()
  {
    struct {char const * grid; double lat; double lon;} const cases[] =
      {
        {"JN70", 40.5, 15.0},
        {"jn70", 40.5, 15.0},
        {" JN70 ", 40.5, 15.0},
        {"AA00", -89.5, -179.0},
        {"RR99", 89.5, 179.0},
        {"IO91WM", 51.0 + 12.5 / 24.0, -2.0 + 22.5 / 12.0},         // Londra
        {"io91wm", 51.0 + 12.5 / 24.0, -2.0 + 22.5 / 12.0},
        {"FN31pr", 41.0 + 17.5 / 24.0, -74.0 + 15.5 / 12.0},        // Newington, Connecticut
        {"FN31PR21", 41.0 + 17.0 / 24.0 + 1.5 / 240.0, -74.0 + 15.0 / 12.0 + 2.5 / 120.0},
        {"fn31pr21", 41.0 + 17.0 / 24.0 + 1.5 / 240.0, -74.0 + 15.0 / 12.0 + 2.5 / 120.0},
      };
    for (auto const& c : cases)
      {
        Observer o;
        o.altM = 99.0;
        QVERIFY2 (observerFromGrid (QString::fromLatin1 (c.grid), &o), c.grid);
        QVERIFY2 (within (o.latDeg, c.lat, 1.0e-9) && within (o.lonDeg, c.lon, 1.0e-9), c.grid);
        QCOMPARE (o.altM, 0.0);
      }
    for (char const * grid : {"", "JN", "JN7", "JN700", "JN70A", "JN70AAA", "JN70AA0", "JN70AA00A", "SN70", "JS70", "J070",
                              "JNA0", "JN7O", "70JN", "JN70Y0", "JN70YA", "JN70AY", "JN70AAA0", "JN70AA0A", "JN-0", "JN 70",
                              "JN70 A"})
      {
        Observer o {1.0, 2.0, 3.0};
        QVERIFY2 (!observerFromGrid (QString::fromLatin1 (grid), &o), grid);
        QVERIFY (o.latDeg == 1.0 && o.lonDeg == 2.0 && o.altM == 3.0);
      }
    QVERIFY (observerFromGrid (QStringLiteral ("JN70"), nullptr));
  }

  // esempi di Kelso: tempo siderale a Greenwich, posizione della stazione e puntamento della Mir da Minneapolis
  Q_SLOT void kelso_examples ()
  {
    double const deg = 180.0 / nbm::sgp4::kPi;
    double const theta = detail::gmst (utc (1995, 10, 1, 9, 0));
    QVERIFY (within (theta * deg, 144.627, 0.0006));
    detail::Site s;
    QVERIFY (detail::makeSite ({40.0, -75.0, 0.0}, &s));
    // la colonna usa l'ellissoide WGS72, 2 metri piu' piccolo
    QVERIFY (within (std::cos (theta) * s.pos[0] - std::sin (theta) * s.pos[1], 1703.295, 0.005));
    QVERIFY (within (std::sin (theta) * s.pos[0] + std::cos (theta) * s.pos[1], 4586.650, 0.005));
    QVERIFY (within (s.pos[2], 4077.984, 0.005));

    double const mir[3] {-4400.594, 1932.870, 4760.712};
    double const still[3] {0.0, 0.0, 0.0};
    double const then = detail::gmst (utc (1995, 11, 18, 12, 46));
    QVERIFY (detail::makeSite ({45.0, -93.0, 0.0}, &s));
    auto const k = detail::lookTeme (mir, still, then, s);
    QVERIFY (k.ok);
    QVERIFY2 (within (k.azDeg, 100.36, 0.03) && within (k.elDeg, 81.52, 0.006),
              qPrintable (QStringLiteral ("%1 %2").arg (k.azDeg).arg (k.elDeg)));
    // il punto sotto la Mir: 44,91 N, 92,31 W, quota 397,507 km; da li' sta allo zenit
    auto const below = subPoint (mir, then);
    QVERIFY (within (below.latDeg, 44.91, 0.005) && within (below.lonDeg, -92.31, 0.005));
    QVERIFY (within (below.altM, 397507.0, 5.0));
  }

  // ---- il satellite visto dalla stazione --------------------------------------------------------------------------

  // JPL Horizons sullo stesso TLE (epoca 6/12, passaggi dell'8/12): azimut ed elevazione apparenti senza rifrazione
  // (OBSERVER), distanza e velocita' radiale geometriche (VECTORS, VEC_CORR='NONE')
  Q_SLOT void look_as_jpl_horizons ()
  {
    Observer const north {45.0, 10.0, 100.0};
    Observer const south {-35.0, -60.0, 500.0};
    Observer const arctic {78.0, 15.0, 0.0};
    struct {Observer const * o; int hour; int minute; double az; double el; double range; double rate;} const rows[] =
      {
        {&north, 13, 35, 350.794204036, 0.743041994, 4041.816656461, -6.027046845},
        {&north, 13, 41, 354.207936021, 32.729070414, 1978.334682286, -4.974440402},
        {&north, 13, 44, 5.517706136, 72.703829423, 1325.421534865, -1.602536603},
        {&north, 13, 45, 108.728942512, 85.259597949, 1287.201808961, 0.356529037},
        {&north, 13, 50, 170.215105450, 24.945686315, 2398.818367652, 5.451578077},
        {&north, 13, 55, 172.151877872, 2.400784729, 4136.209641054, 5.921737113},
        {&south, 17, 47, 37.915605648, 4.065211699, 4075.831598480, -4.689921685},
        {&south, 17, 53, 71.309620087, 22.720481470, 2747.495819315, -2.127151498},
        {&south, 17, 57, 110.955408372, 25.550840656, 2638.909799174, 1.293772710},
        {&south, 18, 5, 157.114034194, 3.124598483, 4344.687099694, 4.838197350},
        {&arctic, 13, 27, 339.494971887, 5.914919009, 3470.468155369, -5.964676360},
        {&arctic, 13, 32, 321.518318534, 34.607396959, 1847.900196481, -4.262980986},
        {&arctic, 13, 35, 262.946570767, 55.700551884, 1421.935505779, 0.106374512},
        {&arctic, 13, 41, 191.240152199, 15.828517264, 2799.397952118, 5.644914774},
        {&arctic, 13, 45, 185.105266944, 0.350447485, 4209.655521361, 5.982969559},
      };
    Propagator const p (rsTle ().el);
    double worst[4] {0, 0, 0, 0};
    for (auto const& row : rows)
      {
        auto const k = look (p, *row.o, utc (2026, 12, 8, row.hour, row.minute));
        QVERIFY (k.ok);
        double const off[4]
          {
            turn (k.azDeg, row.az) * std::cos (row.el * nbm::sgp4::kPi / 180.0),       // angolo sul cielo
            k.elDeg - row.el,
            k.rangeKm - row.range,
            k.rangeRateKmS - row.rate
          };
        double const limit[4] {0.003, 0.003, 0.05, 1.0e-4};     // 1e-4 km/s = 0,15 Hz a 435 MHz
        for (int i = 0; i < 4; ++i)
          {
            QVERIFY2 (within (off[i], 0.0, limit[i]), qPrintable (QStringLiteral ("%1:%2 dato %3: %4")
                                                                   .arg (row.hour).arg (row.minute).arg (i).arg (off[i])));
            worst[i] = std::fmax (worst[i], std::fabs (off[i]));
          }
      }
    qInfo ("JPL Horizons: azimut %.4f e elevazione %.4f gradi, distanza %.3f km, velocita' %.1e km/s", worst[0], worst[1],
           worst[2], worst[3]);
  }

  // la velocita' radiale e' la derivata della distanza, e il segno e' quello giusto: prima si avvicina, poi si allontana
  Q_SLOT void range_rate_is_the_derivative ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    for (auto const& o : {Observer {45.0, 10.0, 100.0}, Observer {-35.0, -60.0, 500.0}, Observer {0.0, 100.0, 0.0}})
      {
        auto const pass = nextPass (p, o, t.epochMs);
        QVERIFY (pass.ok);
        double worst = 0;
        for (qint64 ms = pass.aosMs; ms <= pass.losMs; ms += 5000)
          {
            double const numeric = look (p, o, ms + 500).rangeKm - look (p, o, ms - 500).rangeKm;    // km in 1 s
            worst = std::fmax (worst, std::fabs (look (p, o, ms).rangeRateKmS - numeric));
          }
        QVERIFY2 (worst < 1.0e-4, qPrintable (QString::number (worst)));
        QVERIFY (look (p, o, pass.aosMs).rangeRateKmS < -3.0);
        QVERIFY (look (p, o, pass.losMs).rangeRateKmS > 3.0);
      }
  }

  // dal punto sotto il satellite si vede allo zenit, alla distanza della quota
  Q_SLOT void zenith ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    for (int m = 0; m < 1440; m += 37)
      {
        qint64 const ms = t.epochMs + m * 60000;
        double r[3];
        double v[3];
        QVERIFY (p.at (double (ms - t.epochMs) / 60000.0, r, v));
        auto o = subPoint (r, detail::gmst (ms));
        double const altKm = o.altM / 1000.0;
        o.altM = 0.0;
        auto const k = look (p, o, ms);
        QVERIFY (k.ok);
        QVERIFY2 (k.elDeg > 89.99 && within (k.rangeKm, altKm, 0.02),
                  qPrintable (QStringLiteral ("%1 %2 %3").arg (k.elDeg).arg (k.rangeKm).arg (altKm)));
        QVERIFY (std::fabs (k.rangeRateKmS) < 0.5);      // quasi niente: resta solo la salita o discesa dell'orbita
      }
  }

  // stazioni spostate attorno al punto sotto il satellite: azimut in tutti i quadranti, uguale alla rotta ortodromica
  Q_SLOT void azimuth_quadrants ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    double const rad = nbm::sgp4::kPi / 180.0;
    int quadrants[4] {0, 0, 0, 0};
    for (int m : {3, 20, 44, 71, 90})
      {
        qint64 const ms = t.epochMs + m * 60000;
        double r[3];
        double v[3];
        QVERIFY (p.at (m, r, v));
        auto const sub = subPoint (r, detail::gmst (ms));
        if (std::fabs (sub.latDeg) > 65.0) continue;
        for (int dLat : {-6, 0, 6})
          for (int dLon : {-6, 0, 6})
            {
              if (!dLat && !dLon) continue;
              Observer const o {sub.latDeg + dLat, sub.lonDeg + dLon, 0.0};
              auto const k = look (p, o, ms);
              QVERIFY (k.ok && k.azDeg >= 0.0 && k.azDeg < 360.0);
              double const y = std::sin (-dLon * rad) * std::cos (sub.latDeg * rad);
              double const x = std::cos (o.latDeg * rad) * std::sin (sub.latDeg * rad)
                - std::sin (o.latDeg * rad) * std::cos (sub.latDeg * rad) * std::cos (dLon * rad);
              QVERIFY2 (within (turn (k.azDeg, std::atan2 (y, x) / rad), 0.0, 0.3),
                        qPrintable (QStringLiteral ("%1 %2: %3").arg (dLat).arg (dLon).arg (k.azDeg)));
              if (dLat && dLon) ++quadrants[int (k.azDeg / 90.0)];
              // stazione a sud-ovest del satellite: lo vede a nord-est, e cosi' via
              if (dLat < 0 && dLon < 0) QVERIFY (k.azDeg > 0.0 && k.azDeg < 90.0);
              if (dLat > 0 && dLon < 0) QVERIFY (k.azDeg > 90.0 && k.azDeg < 180.0);
              if (dLat > 0 && dLon > 0) QVERIFY (k.azDeg > 180.0 && k.azDeg < 270.0);
              if (dLat < 0 && dLon > 0) QVERIFY (k.azDeg > 270.0 && k.azDeg < 360.0);
            }
      }
    for (int q : quadrants) QVERIFY (q >= 2);
  }

  Q_SLOT void look_refused ()
  {
    double const nan = std::numeric_limits<double>::quiet_NaN ();
    auto const t = rsTle ();
    Propagator const p (t.el);
    Observer const good {45.0, 10.0, 100.0};
    QVERIFY (look (p, good, t.epochMs).ok);
    QVERIFY (look (p, {45.0, 190.0, 0.0}, t.epochMs).ok);           // longitudine 190 = -170
    QCOMPARE (look (p, {45.0, 190.0, 0.0}, t.epochMs).rangeKm, look (p, {45.0, -170.0, 0.0}, t.epochMs).rangeKm);
    for (auto const& o : {Observer {90.1, 0, 0}, Observer {-91, 0, 0}, Observer {nan, 0, 0}, Observer {0, nan, 0},
                          Observer {0, 400, 0}, Observer {0, 0, nan}, Observer {0, 0, 1.0e6}})
      {
        QVERIFY (!look (p, o, t.epochMs).ok);
        QVERIFY (!nextPass (p, o, t.epochMs).ok);
      }
    QVERIFY (!look (Propagator (), good, t.epochMs).ok);
    // TLE vecchio di sei anni, o data senza senso
    for (qint64 ms : {t.epochMs + 6 * 366 * 86400000LL, qint64 (0), std::numeric_limits<qint64>::max () / 2})
      {
        auto const k = look (p, good, ms);
        QVERIFY (!k.ok && k.azDeg == 0.0 && k.elDeg == 0.0 && k.rangeKm == 0.0 && k.rangeRateKmS == 0.0);
      }
  }

  // ---- passaggi -------------------------------------------------------------------------------------------------------

  // elevazione giusta ad AOS e LOS, massimo davvero massimo (scansione al secondo), azimut uguali a look ()
  Q_SLOT void pass_edges_and_maximum ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    int count = 0;
    for (auto const& o : {Observer {45.0, 10.0, 100.0}, Observer {-35.0, -60.0, 500.0}, Observer {0.0, 100.0, 0.0}})
      for (double minEl : {0.0, 10.0, -1.0})
        for (auto const& k : chain (p, o, t.epochMs, t.epochMs + 86400000LL, minEl))
          {
            ++count;
            auto const aos = look (p, o, k.aosMs);
            auto const los = look (p, o, k.losMs);
            auto const top = look (p, o, k.maxMs);
            QVERIFY (k.aosMs <= k.maxMs && k.maxMs <= k.losMs);
            QVERIFY2 (within (aos.elDeg, minEl, 0.02) && within (los.elDeg, minEl, 0.02),
                      qPrintable (QStringLiteral ("%1 %2").arg (aos.elDeg).arg (los.elDeg)));
            QVERIFY (look (p, o, k.aosMs - 1000).elDeg < minEl && look (p, o, k.losMs + 1000).elDeg < minEl);
            QCOMPARE (k.aosAzDeg, aos.azDeg);
            QCOMPARE (k.losAzDeg, los.azDeg);
            QCOMPARE (k.maxAzDeg, top.azDeg);
            QCOMPARE (k.maxElDeg, top.elDeg);
            double highest = -90.0;
            for (qint64 ms = k.aosMs; ms <= k.losMs; ms += 1000)
              {
                double const el = look (p, o, ms).elDeg;
                QVERIFY (el >= minEl);
                highest = std::fmax (highest, el);
              }
            QVERIFY2 (k.maxElDeg >= highest && k.maxElDeg < highest + 0.3,     // allo zenit cambia di 0,3 gradi al secondo
                      qPrintable (QStringLiteral ("%1 %2").arg (k.maxElDeg).arg (highest)));
          }
    QVERIFY2 (count >= 40, qPrintable (QString::number (count)));
  }

  // nessun passaggio perso, neanche i piu' bassi: confronto con una scansione a passi di 10 s su tre giorni
  Q_SLOT void no_pass_is_lost ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    qint64 const end = t.epochMs + 3 * 86400000LL;
    int low = 0;
    for (auto const& o : {Observer {45.0, 10.0, 100.0}, Observer {-35.0, -60.0, 500.0}, Observer {0.0, 100.0, 0.0},
                          Observer {60.0, 170.0, 0.0}})
      {
        auto const passes = chain (p, o, t.epochMs, end);
        int seen = 0;
        bool up {false};
        for (qint64 ms = t.epochMs; ms <= end; ms += 10000)
          {
            bool const now = look (p, o, ms).elDeg >= 0.0;
            if (now && !up)
              {
                bool const known = std::any_of (passes.begin (), passes.end (),
                                                [ms] (Pass const& k) {return k.aosMs <= ms && ms <= k.losMs;});
                QVERIFY2 (known, qPrintable (QDateTime::fromMSecsSinceEpoch (ms, Qt::UTC).toString (Qt::ISODate)));
                ++seen;
              }
            up = now;
          }
        QVERIFY2 (seen >= 12 && passes.size () >= seen,
                  qPrintable (QStringLiteral ("%1 %2").arg (passes.size ()).arg (seen)));
        for (auto const& k : passes) if (k.maxElDeg < 2.0) ++low;
      }
    QVERIFY2 (low >= 3, qPrintable (QString::number (low)));      // la prova vale solo se ce ne sono di bassi
  }

  // passaggi cortissimi: con la soglia appena sotto il massimo il satellite resta sopra per pochi secondi
  Q_SLOT void grazing_pass ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    Observer const o {45.0, 10.0, 100.0};
    int count = 0;
    for (auto const& k : chain (p, o, t.epochMs, t.epochMs + 86400000LL))
      {
        if (k.maxElDeg > 60.0) continue;
        auto const g = nextPass (p, o, k.aosMs - 60000, k.maxElDeg - 1.0e-4);
        QVERIFY (g.ok);
        QVERIFY2 (qAbs (g.maxMs - k.maxMs) <= 100 && within (g.maxElDeg, k.maxElDeg, 1.0e-6),
                  qPrintable (QString::number (k.maxElDeg)));
        QVERIFY (g.losMs - g.aosMs < 15000 && g.aosMs >= k.aosMs && g.losMs <= k.losMs);
        QVERIFY (nextPass (p, o, k.aosMs - 60000, k.maxElDeg + 1.0e-4).maxMs != k.maxMs);      // appena sopra: non c'e'
        ++count;
      }
    QVERIFY (count >= 4);
  }

  // chi chiede a passaggio iniziato riceve quello in corso, con l'AOS nel passato
  Q_SLOT void pass_in_progress ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    Observer const o {45.0, 10.0, 100.0};
    auto const k = nextPass (p, o, t.epochMs);
    QVERIFY (k.ok && k.aosMs > t.epochMs);
    for (qint64 from : {k.aosMs, k.aosMs + 5000, (k.aosMs + k.losMs) / 2, k.losMs - 5000, k.losMs})
      {
        auto const again = nextPass (p, o, from);
        QVERIFY (again.ok);
        QVERIFY (qAbs (again.aosMs - k.aosMs) <= 1 && qAbs (again.losMs - k.losMs) <= 1);
        QVERIFY (qAbs (again.maxMs - k.maxMs) <= 100);
        QVERIFY (within (again.maxElDeg, k.maxElDeg, 1.0e-6));
        QVERIFY (nextPass (p, o, from, 0.0, 0.0).ok);              // zero ore: vale solo quello in corso
      }
    QVERIFY (nextPass (p, o, k.aosMs - 5000).aosMs == k.aosMs);
    QVERIFY (nextPass (p, o, k.losMs + 1000).aosMs > k.losMs);     // finito: il prossimo
    QVERIFY (!nextPass (p, o, k.losMs + 1000, 0.0, 0.0).ok);
  }

  // dai poli un'orbita a 82,5 gradi si vede a ogni giro; dall'equatore un satellite equatoriale passa sempre allo zenit
  Q_SLOT void polar_and_equatorial_stations ()
  {
    auto const t = rsTle ();
    Propagator const p (t.el);
    qint64 const day = t.epochMs + 86400000LL;
    for (auto const& o : {Observer {90.0, 0.0, 0.0}, Observer {-90.0, 0.0, 2800.0}})
      {
        auto const v = chain (p, o, t.epochMs, day);
        QVERIFY2 (v.size () >= 12 && v.size () <= 14, qPrintable (QString::number (v.size ())));
        for (auto const& k : v) QVERIFY2 (k.maxElDeg > 45.0 && k.maxElDeg < 75.0, qPrintable (QString::number (k.maxElDeg)));
      }
    auto e = t.el;
    e.inclo = 0.001;
    e.ecco = 0.001;
    e.noKozai = 15.0 * nbm::sgp4::kTwoPi / 1440.0;
    Propagator const flat (e);
    QVERIFY (flat.valid ());
    auto const v = chain (flat, {0.0, 0.0, 0.0}, t.epochMs, day);
    QVERIFY2 (v.size () >= 13 && v.size () <= 15, qPrintable (QString::number (v.size ())));
    for (auto const& k : v)
      {
        QVERIFY2 (k.maxElDeg > 88.0, qPrintable (QString::number (k.maxElDeg)));
        QVERIFY (within (k.aosAzDeg, 270.0, 1.0) && within (k.losAzDeg, 90.0, 1.0));      // da ovest a est
      }
    // lo stesso satellite da 80 gradi nord non si vede mai
    QVERIFY (!nextPass (flat, {80.0, 0.0, 0.0}, t.epochMs).ok);
    QVERIFY (!nextPass (flat, {-80.0, 0.0, 0.0}, t.epochMs, 0.0, 240.0).ok);
  }

  Q_SLOT void no_pass ()
  {
    double const nan = std::numeric_limits<double>::quiet_NaN ();
    auto const t = rsTle ();
    Propagator const p (t.el);
    Observer const o {45.0, 10.0, 100.0};
    auto const k = nextPass (p, o, t.epochMs);
    QVERIFY (k.ok);
    // entro hours ore: un minuto meno del necessario e uno in piu'
    double const wait = double (k.aosMs - t.epochMs) / 3600000.0;
    QVERIFY (wait > 0.1);
    QVERIFY (!nextPass (p, o, t.epochMs, 0.0, wait - 1.0 / 60.0).ok);
    QVERIFY (nextPass (p, o, t.epochMs, 0.0, wait + 1.0 / 60.0).ok);
    // argomenti senza senso
    QVERIFY (!nextPass (Propagator (), o, t.epochMs).ok);
    for (double minEl : {90.0, 200.0, -11.0, nan}) QVERIFY (!nextPass (p, o, t.epochMs, minEl).ok);
    for (double hours : {-1.0, nan}) QVERIFY (!nextPass (p, o, t.epochMs, 0.0, hours).ok);
    QVERIFY (!nextPass (p, o, 0).ok);                               // 1970: troppo lontano dall'epoca
    auto const none = nextPass (p, o, 0);
    QVERIFY (none.aosMs == 0 && none.losMs == 0 && none.maxMs == 0 && none.maxElDeg == 0.0);
    QVERIFY (nextPass (p, o, t.epochMs, 0.0, 1.0e9).ok);            // finestra enorme: si ferma da solo
    QVERIFY (nextPass (p, o, t.epochMs, 0.0, std::numeric_limits<double>::infinity ()).ok);
  }

  // satelliti che cadono: dopo la caduta le formule possono tornare a dare numeri (il 28872 a ogni giro, quando l'orbita
  // esce da terra; il 29141 per tre minuti, 16 ore dopo), ma passaggi non ce ne sono piu'
  Q_SLOT void decaying_satellite ()
  {
    struct {int sat; int down;} const cases[] = {{28872, 55}, {29141, 440}};    // minuti: errore in tcppver.out
    for (auto const& c : cases)
      {
        auto const t = tleOf (QString::fromLatin1 (kLowOrbits), c.sat);
        Propagator const p (t.el);
        QVERIFY (p.valid ());
        qint64 const down = t.epochMs + c.down * 60000LL;
        int count = 0;
        for (double lat : {-60.0, 0.0, 45.0, 80.0})
          for (auto const& k : chain (p, {lat, 30.0, 0.0}, t.epochMs, t.epochMs + 2 * 86400000LL))
            {
              QVERIFY2 (k.losMs < down && k.losMs > k.aosMs, qPrintable (QString::number (c.sat)));
              ++count;
            }
        QVERIFY (count >= 1);
        QVERIFY (!nextPass (p, {80.0, 30.0, 0.0}, down).ok);
      }
    auto const t = tleOf (QString::fromLatin1 (kLowOrbits), 29141);
    Propagator const p (t.el);
    for (int m = 440; m < 3 * 1440; ++m)
      QVERIFY2 (!look (p, {}, t.epochMs + m * 60000LL).ok, qPrintable (QString::number (m)));
  }
};

QTEST_GUILESS_MAIN (TestNbmSgp4);

#include "test_nbm_sgp4.moc"
