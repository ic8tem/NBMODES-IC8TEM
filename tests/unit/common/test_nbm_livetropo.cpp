// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, IC8TEM: «Correggi l'errore», «Sì, correggi K»): lettura delle quote *.q16 di LIVETROPOVHF e
// fattore k dal raggio seguito strato per strato.
// Riquadro finto con le righe da nord a sud, come i file veri: lat0 e' il bordo nord e dy e' positivo.
#include <QtTest>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <cmath>
#include <cstring>

#include "widgets/NbmAircraft.hpp"
#include "widgets/NbmLiveTropo.hpp"

class TestNbmLiveTropo : public QObject
{
  Q_OBJECT

  // riquadro n x n: quota = 1000 + 100 * riga + colonna (riga 0 = nord)
  static bool writeTile (QString const& dir, QString const& name, double lon0, double lat0, double dy, int n = 10)
  {
    if (!QDir {}.mkpath (dir + "/COP30")) return false;
    QByteArray b (64, '\0');
    quint32 const magic = 0x36315154;
    double const dx = 1.0 / n;
    std::memcpy (b.data (), &magic, 4);
    std::memcpy (b.data () + 4, &n, 4);
    std::memcpy (b.data () + 8, &n, 4);
    std::memcpy (b.data () + 16, &lon0, 8);
    std::memcpy (b.data () + 24, &lat0, 8);
    std::memcpy (b.data () + 32, &dx, 8);
    std::memcpy (b.data () + 40, &dy, 8);
    for (int r = 0; r < n; ++r)
      for (int c = 0; c < n; ++c)
        {
          qint16 const v = qint16 (1000 + 100 * r + c);
          b.append (reinterpret_cast<char const *> (&v), 2);
        }
    QFile f {dir + "/COP30/" + name + ".q16"};
    return f.open (QIODevice::WriteOnly) && f.write (b) == b.size ();
  }

  // N = 315 al suolo; nel primo chilometro scende di lowGrad per km, poi come l'atmosfera di riferimento
  static nbm::RefractivityProfile layered (double lowGrad)
  {
    nbm::RefractivityProfile p;
    for (double h : {0.0, 0.25, 0.5, 1.0, 1.5, 2.0, 3.0, 4.2, 5.6})
      {
        p.hKm << h;
        p.n << (h <= 1.0 ? 315.0 - lowGrad * h : (315.0 - lowGrad) * std::exp (-(h - 1.0) / 7.35));
      }
    return p;
  }
  static double firstKmK (double lowGrad) {return 1.0 / (1.0 - 6371.0e-6 * lowGrad);}

private slots:
  // gradiente uguale a tutte le quote: il raggio a strati deve ridare il k della formula, a ogni quota d'aereo
  void kConstantGradient ()
  {
    nbm::RefractivityProfile p;
    for (double h = 0.0; h <= 13.0; h += 1.0) {p.hKm << h; p.n << 600.0 - 39.24 * h;}
    for (double alt : {4000.0, 8000.0, 11000.0, 12500.0})
      QVERIFY2 (std::fabs (p.kFor (10.0, alt) - 4.0 / 3.0) < 0.005, qPrintable (QString::number (p.kFor (10.0, alt))));
  }

  // aria molto rifrangente solo in basso: il k verso l'aereo resta ben sotto quello del primo chilometro
  void kStrongLowLayer ()
  {
    double const k = layered (80.0).kFor (70.0, 11000.0);
    QVERIFY (firstKmK (80.0) > 2.0);
    QVERIFY2 (k > 1.35 && k < 1.75, qPrintable (QString::number (k)));
    QVERIFY (layered (80.0).kFor (70.0, 11000.0) > layered (40.0).kFor (70.0, 11000.0));
    // in alto l'aria piega meno: l'aereo alto ha un k piu' piccolo
    QVERIFY (layered (80.0).kFor (70.0, 12000.0) < layered (80.0).kFor (70.0, 4000.0));
  }

  // in montagna lo strato basso resta sotto l'antenna
  void kMountainStation ()
  {
    QVERIFY (layered (80.0).kFor (1500.0, 11000.0) < layered (80.0).kFor (20.0, 11000.0));
  }

  // pianura che il modello crede a 650 m: si prolunga l'aria in basso, il k non resta quello di una collina
  void kStationBelowModelGround ()
  {
    nbm::RefractivityProfile all;
    for (double h = 0.0; h <= 13.0; h += 0.5) {all.hKm << h; all.n << (h <= 2.0 ? 600.0 - 60.0 * h : 480.0 - 30.0 * (h - 2.0));}
    auto high = all;
    high.hKm.remove (0, 2);
    high.n.remove (0, 2);
    QVERIFY (std::fabs (high.kFor (10.0, 11000.0) - all.kFor (10.0, 11000.0)) < 0.002);
    QVERIFY (all.kFor (10.0, 11000.0) - all.kFor (1000.0, 11000.0) > 0.01);
  }

  // mare piatto, aereo a 10 km di quota e 440 km di distanza: con k 1,6 si vede, con 4/3 no
  void lineOfSightUsesK ()
  {
    nbm::GeoPoint const me {41.0, 10.0, true};
    auto const plane = nbm::aircraft::destination (me, 90.0, 440.0);
    nbm::AsEnvironment env;
    env.elevM = [] (double, double) {return 0.0;};
    QVERIFY (!nbm::aircraft::lineOfSight (me, plane, 10000.0, env));
    double antenna = -1.0;
    env.kFor = [&antenna] (nbm::GeoPoint const&, double stM, double) {antenna = stM; return 1.6;};
    QVERIFY (nbm::aircraft::lineOfSight (me, plane, 10000.0, env));
    QCOMPARE (antenna, 10.0);
  }

  // un monte vicino a una sola delle due stazioni basta a togliere la finestra
  void mountainHidesPlane ()
  {
    nbm::GeoPoint const me {41.0, 10.0, true}, dx {41.0, 17.0, true};
    nbm::Aircraft a;
    a.altFt = 36000.0;
    a.gsKt = 430.0;
    a.lat = 40.6;
    a.lon = 13.5;
    auto const now = QDateTime {QDate {2026, 12, 24}, QTime {9, 0}, Qt::UTC};
    nbm::AsEnvironment env;
    auto count = [&] (double lon0, double lon1) {
        env.elevM = [lon0, lon1] (double, double lo) {return lo > lon0 && lo < lon1 ? 2500.0 : 0.0;};
        return nbm::aircraft::windows (me, dx, {a}, now, 900, 25.0, &env).size ();
      };
    QCOMPARE (count (0.0, 0.0), 1);
    QCOMPARE (count (10.1, 10.2), 0);     // monte davanti a me
    QCOMPARE (count (16.8, 16.9), 0);     // monte davanti al corrispondente
  }

  // un'eccezione a meta' lettura non lascia una direzione corta (il giro dopo leggerebbe oltre la fine)
  void brokenReadIsRetried ()
  {
    nbm::GeoPoint const me {41.0, 10.0, true};
    auto const p = nbm::aircraft::destination (me, 33.1, 250.0);
    int left = 100;
    nbm::AsTerrain t;
    nbm::AsTerrain::Elevation const broken = [&left] (double, double) {if (--left == 0) throw std::bad_alloc {}; return 0.0;};
    QVERIFY_EXCEPTION_THROWN (t.clearPath (me, p, 10000.0, 10.0, 4.0 / 3.0, broken), std::bad_alloc);
    int reads = 0;
    QVERIFY (t.clearPath (me, p, 10000.0, 10.0, 4.0 / 3.0, [&reads] (double, double) {++reads; return 0.0;}));
    QVERIFY (reads > 500);
  }

  // l'avviso vale anche per la finestra cominciata durante il calcolo, non per quelle gia' vecchie o finite
  void alertAfterSlowCalc ()
  {
    auto const t0 = QDateTime {QDate {2026, 12, 24}, QTime {9, 0}, Qt::UTC};
    nbm::AsWindow w;
    w.durationS = 60;
    auto due = [&] (int startS, int nowS) {w.start = t0.addSecs (startS); return nbm::aircraft::alertDue (w, t0, t0.addSecs (nowS), 60);};
    QVERIFY (due (0, 0));
    QVERIFY (due (0, 4));                      // aereo gia' sul percorso, calcolo di 4 s
    QVERIFY (due (3, 4));
    QVERIFY (due (64, 4));
    QVERIFY (!due (65, 4));
    QVERIFY (!due (-10, 4));
    QVERIFY (!due (0, 60));                    // gia' finita
  }

  // annullato: ci si ferma
  void cancelStops ()
  {
    nbm::GeoPoint const me {41.0, 10.0, true}, dx {41.0, 17.0, true};
    nbm::Aircraft a;
    a.altFt = 36000.0;
    a.gsKt = 430.0;
    a.lat = 40.6;
    a.lon = 13.5;
    auto const now = QDateTime {QDate {2026, 12, 24}, QTime {9, 0}, Qt::UTC};
    std::atomic_bool stop {false};
    nbm::AsEnvironment env;
    env.cancel = &stop;
    QCOMPARE (nbm::aircraft::windows (me, dx, {a}, now, 900, 25.0, &env).size (), 1);
    stop = true;
    QCOMPARE (nbm::aircraft::windows (me, dx, {a}, now, 900, 25.0, &env).size (), 0);
  }

  // il terreno si legge una volta: al secondo giro niente letture, e cambiando DX resta il mio
  void terrainIsReused ()
  {
    nbm::GeoPoint const me {41.0, 10.0, true}, dx1 {41.0, 17.0, true}, dx2 {45.0, 12.0, true}, dx3 {38.0, 12.0, true};
    int reads = 0;
    nbm::AsTerrain::Elevation const flat = [&reads] (double, double) {++reads; return 0.0;};
    nbm::AsTerrain t;
    auto look = [&] (nbm::GeoPoint const& from) {
        reads = 0;
        auto const p = nbm::aircraft::destination (from, 33.1, 250.0);
        return t.clearPath (from, p, 10000.0, 10.0, 4.0 / 3.0, flat) ? reads : -1;
      };
    QVERIFY (look (me) > 500);                // due direzioni ai lati, 300 quote ciascuna
    QCOMPARE (look (me), 0);
    for (auto const& dx : {dx1, dx2, dx3})
      {
        QVERIFY (look (dx) > 500);
        QCOMPARE (look (dx), 0);
        QCOMPARE (look (me), 0);
      }
    t.clear ();
    QVERIFY (look (me) > 500);
  }

  // bordo di un monte tra due direzioni memorizzate: decide la direzione vera
  void terrainEdgeIsExact ()
  {
    nbm::GeoPoint const me {0.0, 10.0, true};
    nbm::AsTerrain::Elevation const ridge = [me] (double la, double lo) {
        nbm::GeoPoint const p {la, lo, true};
        double const d = nbm::aircraft::distanceKm (me, p);
        return d > 30.0 && d < 40.0 && nbm::aircraft::bearingDeg (me, p) > 90.10 ? 4000.0 : 0.0;
      };
    nbm::AsTerrain t;
    auto sees = [&] (double brg) {
        return t.clearPath (me, nbm::aircraft::destination (me, brg, 250.0), 10000.0, 10.0, 4.0 / 3.0, ridge);
      };
    QVERIFY (sees (90.05));                   // tra 90,00 (libero) e 90,25 (coperto)
    QVERIFY (!sees (90.15));
    QCOMPARE (t.exactChecks (), 2);
    QVERIFY (!sees (90.30));
    QVERIFY (!sees (359.9));                  // giro completo: tra 359,75 (coperto) e 0 (libero)
    QCOMPARE (t.exactChecks (), 3);
    QVERIFY (sees (0.1));
  }

  // riquadri diversi letti di seguito e poi di nuovo: la scorciatoia dell'ultimo riquadro non li confonde
  void tilesAlternate ()
  {
    QTemporaryDir d;
    QVERIFY (writeTile (d.path (), "N40E014", 14.0, 41.0, 0.1));
    QVERIFY (writeTile (d.path (), "N41E014", 14.0, 42.0, 0.1));
    nbm::LiveTropoData lt {d.path ()}, other {d.path ()};
    QVERIFY (lt.serial () != other.serial ());
    for (int i = 0; i < 3; ++i)
      {
        QCOMPARE (lt.elevationM (40.9, 14.2), 1102.0);
        QCOMPARE (lt.elevationM (40.9, 14.3), 1103.0);   // due volte di fila lo stesso riquadro
        QCOMPARE (lt.elevationM (41.3, 14.5), 1705.0);
        QCOMPARE (lt.elevationM (41.3, 15.5), 0.0);      // stessa latitudine, riquadro mancante
        QCOMPARE (lt.elevationM (41.3, 14.6), 1706.0);
        QCOMPARE (lt.elevationM (10.0 + i, 50.0), 0.0);
        QCOMPARE (lt.elevationM (10.0 + i, 50.5), 0.0);
      }
    for (int i = 0; i < 40; ++i) lt.elevationM (-60.5 + i, 100.5);   // oltre i 16 riquadri mappati
    QCOMPARE (lt.elevationM (40.9, 14.2), 1102.0);
  }

  // riquadro scaricato a programma aperto: dopo refresh () si legge e il numero di serie cambia
  void newTileIsSeen ()
  {
    QTemporaryDir d;
    QVERIFY (writeTile (d.path (), "N40E014", 14.0, 41.0, 0.1));
    nbm::LiveTropoData lt {d.path ()};
    QCOMPARE (lt.elevationM (41.3, 14.5), 0.0);
    auto const before = lt.serial ();
    lt.refresh ();
    QCOMPARE (lt.serial (), before);
    QTest::qWait (30);                        // la data della cartella deve cambiare
    QVERIFY (writeTile (d.path (), "N41E014", 14.0, 42.0, 0.1));
    lt.refresh ();
    QVERIFY (lt.serial () != before);
    QCOMPARE (lt.elevationM (41.3, 14.5), 1705.0);
    QCOMPARE (lt.elevationM (40.9, 14.2), 1102.0);
  }

  // contano l'antenna, il suolo della stazione e solo i monti davanti all'aereo
  void terrainHeights ()
  {
    nbm::GeoPoint const me {41.0, 10.0, true};
    auto wall = [me] (double base, double from, double to, double top) {
        return nbm::AsTerrain::Elevation {[=] (double la, double lo) {
            double const x = nbm::aircraft::distanceKm (me, {la, lo, true});
            return x > from && x < to ? top : base;
          }};
      };
    auto sees = [me] (double km, double antenna, nbm::AsTerrain::Elevation const& e) {
        nbm::AsTerrain t;
        return t.clearPath (me, nbm::aircraft::destination (me, 90.0, km), 10000.0, antenna, 4.0 / 3.0, e);
      };
    auto const hedge = wall (0.0, 0.9, 1.1, 60.0);
    QVERIFY (!sees (250.0, 10.0, hedge));
    QVERIFY (sees (250.0, 50.0, hedge));      // antenna piu' alta
    auto const hill = [me] (double la, double lo) {   // stazione su un colle di 100 m, stesso ostacolo
        double const x = nbm::aircraft::distanceKm (me, {la, lo, true});
        return x < 0.1 ? 100.0 : x > 0.9 && x < 1.1 ? 60.0 : 0.0;
      };
    QVERIFY (sees (250.0, 10.0, hill));
    auto const behind = wall (0.0, 120.0, 130.0, 30000.0);
    QVERIFY (sees (100.0, 10.0, behind));     // monte dietro l'aereo
    QVERIFY (!sees (150.0, 10.0, behind));
    nbm::AsTerrain t;                         // clear () svuota tutti e due i posti
    auto const flat = wall (0.0, 0.0, 0.0, 0.0);
    for (double lon : {10.0, 12.0})
      t.clearPath ({41.0, lon, true}, {41.0, lon + 2.0, true}, 10000.0, 10.0, 4.0 / 3.0, flat);
    QCOMPARE (t.directions (), 4);
    t.clear ();
    QCOMPARE (t.directions (), 0);
  }

  // l'angolo di arrivo e' quello visto da me: usa il mio k, non quello del corrispondente
  void elevationUsesMyK ()
  {
    nbm::GeoPoint const me {41.0, 10.0, true}, dx {41.0, 17.0, true};
    nbm::Aircraft a;
    a.altFt = 36000.0;
    a.gsKt = 430.0;
    a.lat = 40.6;
    a.lon = 13.5;
    nbm::AsEnvironment env;
    env.kFor = [me] (nbm::GeoPoint const& s, double, double) {return s.lon == me.lon ? 1.2 : 2.0;};
    auto const w = nbm::aircraft::windows (me, dx, {a}, QDateTime::currentDateTimeUtc (), 900, 25.0, &env);
    QCOMPARE (w.size (), 1);
    double const alt = 36000.0 * 0.0003048, d = nbm::aircraft::distanceKm (me, {41.0, 13.5, true});
    double const want = std::atan2 (alt - d * d / (2.0 * 6371.0 * 1.2), d) * 180.0 / M_PI;
    QVERIFY2 (std::fabs (w.first ().elevation - want) < 0.03, qPrintable (QString {"%1 / %2"}.arg (w.first ().elevation).arg (want)));
  }

  void kLimits ()
  {
    double const duct = layered (250.0).kFor (20.0, 11000.0);   // condotto: resta tra 1 e 3 e non si blocca
    QVERIFY2 (duct >= 1.0 && duct <= 3.0, qPrintable (QString::number (duct)));
    QVERIFY (std::isnan (nbm::RefractivityProfile {}.kFor (10.0, 11000.0)));
    QVERIFY (std::isnan (layered (40.0).kFor (3000.0, 3100.0)));
  }

  // file del GFS come quelli di LIVETROPOVHF: punto e ora piu' vicini, livelli sotto il suolo ignorati
  void gfsProfile ()
  {
    QTemporaryDir d;
    QString const run {d.path () + "/cache-gfs/v2-gfs-2026122300"};
    QVERIFY (QDir {}.mkpath (run));
    QByteArray j {"{\"elevation\":120,\"hourly\":{\"time\":[\"2026-12-23T18:00\",\"2026-12-23T21:00\"],"
                  "\"surface_pressure\":[1000,1000],\"temperature_2m\":[30,12],\"relative_humidity_2m\":[90,70]"};
    int t = 12;
    for (int p : {1000, 975, 950, 925, 900, 850, 800, 700, 600, 500})
      {
        j += QString {",\"temperature_%1hPa\":[30,%2],\"relative_humidity_%1hPa\":[90,50]"}.arg (p).arg (t).toLatin1 ();
        t -= 4;
      }
    j += "}}";
    QFile f {run + "/40_15.json"};
    QVERIFY (f.open (QIODevice::WriteOnly) && f.write (j) == j.size ());
    f.close ();
    nbm::LiveTropoData lt {d.path ()};
    auto const p = lt.profile (40.6, 14.2, QDateTime {QDate {2026, 12, 23}, QTime {22, 0}, Qt::UTC});
    QVERIFY (p.valid ());
    QCOMPARE (p.hKm.size (), 10);                 // suolo + 975...500 hPa: il livello 1000 e' al suolo
    QCOMPARE (p.hKm.first (), 0.12);
    QVERIFY2 (p.hKm.last () > 5.2 && p.hKm.last () < 5.9, qPrintable (QString::number (p.hKm.last ())));
    QVERIFY (p.n.first () > 310.0 && p.n.first () < 335.0);   // ora delle 21, non delle 18 (oltre 400)
    double const k = p.kFor (130.0, 11000.0);
    QVERIFY2 (k > 1.1 && k < 1.6, qPrintable (QString::number (k)));
    auto const at21 = QDateTime {QDate {2026, 12, 23}, QTime {21, 0}, Qt::UTC};
    QVERIFY (lt.profile (41.9, 12.6, at21).valid ());                // Roma: a oltre 2 gradi dal punto 40_15
    QVERIFY (!lt.profile (50.0, 0.0, at21).valid ());                // punto troppo lontano
    QVERIFY (!lt.profile (40.6, 14.2, at21.addSecs (7 * 3600)).valid ());   // corsa scaduta
  }

  // ogni stazione usa il suo k: se il corrispondente vede meno lontano, la finestra sparisce
  void windowsPerStation ()
  {
    nbm::GeoPoint const me {41.0, 10.0, true}, dx {41.0, 19.0, true};      // circa 755 km
    nbm::Aircraft a;
    a.flight = "TEST";
    a.altFt = 36000.0;
    a.gsKt = 430.0;
    a.trackDeg = 0.0;
    a.lat = 40.6;
    a.lon = 14.5;
    auto const now = QDateTime {QDate {2026, 12, 24}, QTime {9, 0}, Qt::UTC};
    nbm::AsEnvironment env;
    QCOMPARE (nbm::aircraft::windows (me, dx, {a}, now, 900, 25.0, &env).size (), 1);
    env.kFor = [me] (nbm::GeoPoint const& s, double, double) {return s.lon == me.lon ? 4.0 / 3.0 : 1.0;};
    QCOMPARE (nbm::aircraft::windows (me, dx, {a}, now, 900, 25.0, &env).size (), 0);
    env.kFor = [] (nbm::GeoPoint const&, double, double) {return std::nan ("");};   // GFS assente: 4/3
    QCOMPARE (nbm::aircraft::windows (me, dx, {a}, now, 900, 25.0, &env).size (), 1);
  }

  void northToSouth_data ()
  {
    QTest::addColumn<double> ("dy");
    QTest::newRow ("dy positivo (file di oggi)") << 0.1;
    QTest::newRow ("dy negativo") << -0.1;
  }

  void northToSouth ()
  {
    QFETCH (double, dy);
    QTemporaryDir d;
    QVERIFY (writeTile (d.path (), "N40E014", 14.0, 41.0, dy));
    nbm::LiveTropoData lt {d.path ()};
    QCOMPARE (lt.elevationM (40.9, 14.2), 1102.0);   // vicino al bordo nord
    QCOMPARE (lt.elevationM (40.3, 14.5), 1705.0);   // verso sud
  }

  // il bordo sud e quello est non devono dare quota 0 (un buco nel terreno)
  void edges ()
  {
    QTemporaryDir d;
    QVERIFY (writeTile (d.path (), "N40E014", 14.0, 41.0, 0.1));
    nbm::LiveTropoData lt {d.path ()};
    QCOMPARE (lt.elevationM (40.0, 14.0), 1900.0);
    QCOMPARE (lt.elevationM (40.5, 14.99), 1509.0);
  }

  void southWest ()
  {
    QTemporaryDir d;
    QVERIFY (writeTile (d.path (), "S01W001", -1.0, 0.0, 0.1));
    nbm::LiveTropoData lt {d.path ()};
    QCOMPARE (lt.elevationM (-0.3, -0.6), 1304.0);
  }

  void missingTileIsSea ()
  {
    QTemporaryDir d;
    nbm::LiveTropoData lt {d.path ()};
    QCOMPARE (lt.elevationM (40.5, 14.5), 0.0);
  }
};

QTEST_GUILESS_MAIN (TestNbmLiveTropo)
#include "test_nbm_livetropo.moc"
