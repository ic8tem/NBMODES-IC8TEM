// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 19): il prefiltro di nbm::aircraft::windows() deve dare esattamente le stesse
// finestre del calcolo completo (solo dati finti: aerei a caso con seme fisso, nessuna rete).
#include <QtTest>
#include <QRandomGenerator>
#include <cmath>

#include "widgets/NbmAircraft.hpp"

using namespace nbm;

namespace
{
  bool sameWindows (QList<AsWindow> const& a, QList<AsWindow> const& b)
  {
    if (a.size () != b.size ()) return false;
    for (int i = 0; i < a.size (); ++i)
      if (a[i].ac.flight != b[i].ac.flight || a[i].start != b[i].start || a[i].durationS != b[i].durationS
          || a[i].doppler144 != b[i].doppler144 || a[i].elevation != b[i].elevation || a[i].azimuth != b[i].azimuth)
        return false;
    return true;
  }

  QList<Aircraft> fakePlanes (quint32 seed, int n, double lat0, double dLat, double lon0, double dLon)
  {
    QRandomGenerator rng {seed};
    QList<Aircraft> planes;
    for (int i = 0; i < n; ++i)
      {
        Aircraft a;
        a.flight = QString {"FAKE%1"}.arg (i);
        a.type = "A320";
        a.lat = lat0 + rng.bounded (dLat);
        a.lon = lon0 + rng.bounded (dLon);
        a.altFt = 3000 + rng.bounded (38000);
        a.gsKt = 40 + rng.bounded (520);
        a.trackDeg = rng.bounded (360.0);
        planes << a;
      }
    return planes;
  }
}

class TestNbmAircraftPrefilter : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cleanup () {aircraft::setPrefilter (false);}

  void offByDefault ()
  {
    if (qEnvironmentVariableIntValue ("NBM_AS_PREFILTER") == 1) QSKIP ("NBM_AS_PREFILTER=1 nell'ambiente");
    QVERIFY (!aircraft::prefilter ());
  }

  void farPlaneIsSkipped ()
  {
    auto const me = GeoPoint::fromLocator ("JN70CN"), dx = GeoPoint::fromLocator ("JN54");
    Aircraft a;
    a.lat = 60.0; a.lon = 25.0; a.altFt = 37000; a.gsKt = 450;   // sopra la Finlandia
    QVERIFY (!aircraft::mayGiveWindow (me, dx, a, 900, 25.0, aircraft::radioHorizonKm (a.altFt)));
    // a meta' del cammino, in quota: non va scartato
    auto const mid = aircraft::destination (me, aircraft::bearingDeg (me, dx), aircraft::distanceKm (me, dx) / 2);
    a.lat = mid.lat; a.lon = mid.lon;
    QVERIFY (aircraft::mayGiveWindow (me, dx, a, 900, 25.0, aircraft::radioHorizonKm (a.altFt)));
  }

  // la cache delle righe KST: stesse finestre del calcolo diretto, un calcolo per locatore e per generazione
  void gridCache ()
  {
    auto const me = GeoPoint::fromLocator ("JN70CN");
    auto const dx = GeoPoint::fromLocator ("JN54");
    auto const mid = aircraft::destination (me, aircraft::bearingDeg (me, dx), aircraft::distanceKm (me, dx) / 2);
    auto const planes = fakePlanes (190, 60, mid.lat - 2.0, 4.0, mid.lon - 3.0, 6.0);
    auto const now = QDateTime {QDate {2026, 12, 9}, QTime {4, 0}, Qt::UTC};
    aircraft::GridWindowsCache cache;
    QStringList const grids {"JN54", "JN45", "jn54", "JN61", "JN54", " JN45 "};
    for (auto const& g : grids)
      QVERIFY (sameWindows (cache.windows (me, g, planes, 1, now, 25.0),
                            aircraft::windows (me, GeoPoint::fromLocator (g), planes, now, 900, 25.0)));
    QCOMPARE (cache.computed (), 3);   // JN54, JN45, JN61
    QVERIFY (!cache.windows (me, "JN54", planes, 1, now, 25.0).isEmpty ());
    QCOMPARE (cache.computed (), 3);
    cache.windows (me, "JN54", planes, 2, now, 25.0);   // aerei nuovi
    QCOMPARE (cache.computed (), 4);
    QCOMPARE (cache.size (), 1);
    cache.windows (me, "JN54", planes, 2, now, 40.0);   // corridoio cambiato
    QCOMPARE (cache.computed (), 5);
    cache.windows (GeoPoint::fromLocator ("JN71"), "JN54", planes, 2, now, 40.0);   // mio locatore cambiato
    QCOMPARE (cache.computed (), 6);
    QVERIFY (cache.windows (me, "XX", planes, 2, now, 40.0).isEmpty ());   // locatore non valido
  }

  void sameWindowsAsFullCalc_data ()
  {
    QTest::addColumn<QString> ("dxGrid");
    QTest::addColumn<bool> ("terrain");
    for (auto const g : {"JN54", "JN45", "JN61", "JM78", "IN52", "JN33", "KN04", "JO62"})
      {
        QTest::newRow (qPrintable (QString {"%1 liscia"}.arg (g))) << QString {g} << false;
        QTest::newRow (qPrintable (QString {"%1 terreno"}.arg (g))) << QString {g} << true;
      }
  }

  void sameWindowsAsFullCalc ()
  {
    QFETCH (QString, dxGrid);
    QFETCH (bool, terrain);
    auto const me = GeoPoint::fromLocator ("JN70CN"), dx = GeoPoint::fromLocator (dxGrid);
    // sparsi su mezza Europa + fitti attorno al cammino (per avere finestre vere e casi al bordo)
    auto planes = fakePlanes (19, 80, 36.0, 16.0, 0.0, 24.0);
    auto const mid = aircraft::destination (me, aircraft::bearingDeg (me, dx), aircraft::distanceKm (me, dx) / 2);
    planes << fakePlanes (190, 60, mid.lat - 2.0, 4.0, mid.lon - 3.0, 6.0);
    auto const now = QDateTime {QDate {2026, 12, 9}, QTime {4, 0}, Qt::UTC};
    AsEnvironment env;
    env.k = 1.6;
    env.elevM = [] (double la, double lo) {return 200.0 * (1.0 + std::sin (la * 7.0) * std::cos (lo * 5.0));};
    AsEnvironment const* e = terrain ? &env : nullptr;
    aircraft::setPrefilter (false);
    auto const full = aircraft::windows (me, dx, planes, now, 900, 25.0, e);
    aircraft::setPrefilter (true);
    auto const fast = aircraft::windows (me, dx, planes, now, 900, 25.0, e);
    qInfo ("%s: %d finestre", qPrintable (dxGrid), int (full.size ()));
    QVERIFY2 (sameWindows (full, fast), qPrintable (QString {"%1 finestre senza prefiltro, %2 con"}.arg (full.size ()).arg (fast.size ())));
  }

  // IC8TEM-Claude (24/12, revisione): k diverso per stazione (profili GFS). Con l'orizzonte piu' vicino dei due il
  // prefiltro scarterebbe aerei che danno finestre: serve il piu' lontano
  void sameWindowsWithTwoK ()
  {
    auto const me = GeoPoint::fromLocator ("JN70CN"), dx = GeoPoint::fromLocator ("JN45");
    auto const now = QDateTime {QDate {2026, 12, 9}, QTime {4, 0}, Qt::UTC};
    auto const mid = aircraft::destination (me, aircraft::bearingDeg (me, dx), aircraft::distanceKm (me, dx) / 2);
    auto const planes = fakePlanes (190, 300, mid.lat - 2.0, 4.0, mid.lon - 3.0, 6.0);
    int total = 0;
    for (bool const swap : {false, true})
      {
        AsEnvironment env;
        env.kFor = [me, swap] (GeoPoint const& s, double, double) {return ((s.lat == me.lat && s.lon == me.lon) != swap) ? 1.1 : 2.6;};
        aircraft::setPrefilter (false);
        auto const full = aircraft::windows (me, dx, planes, now, 900, 25.0, &env);
        aircraft::setPrefilter (true);
        auto const fast = aircraft::windows (me, dx, planes, now, 900, 25.0, &env);
        QVERIFY2 (sameWindows (full, fast), qPrintable (QString {"%1 senza prefiltro, %2 con"}.arg (full.size ()).arg (fast.size ())));
        total += full.size ();
      }
    QVERIFY (total > 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmAircraftPrefilter)
#include "test_nbm_aircraft_prefilter.moc"
