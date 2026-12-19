// NBMODES-IC8TEM, voce 403 (13/12/2026): punti HOT A/B del meteor scatter per il rotore (widgets/NbmHotSpot.hpp).
#include <QTest>

#include "widgets/NbmHotSpot.hpp"

using namespace nbm::hot;

namespace
{
  // ora UTC che da' l'ora solare locale voluta nel punto medio di longitudine midLon
  double utcFor (double localHours, double midLon) {return std::fmod (localHours - midLon / 15.0 + 48.0, 24.0);}
  bool near (double a, double b, double tol) {return angleDiff (a, b) <= tol;}
  Side other (Side s) {return s == Side::A ? Side::B : Side::A;}
}

class TestNbmHotSpot : public QObject
{
  Q_OBJECT

private slots:
  void ams_table ()
  {
    QCOMPARE (amsOffsetDeg (500.), 21.);
    QCOMPARE (amsOffsetDeg (1000.), 13.);
    QCOMPARE (amsOffsetDeg (1200.), 11.);
    QCOMPARE (amsOffsetDeg (1500.), 10.);
    QCOMPARE (amsOffsetDeg (2000.), 10.);
    QCOMPARE (amsOffsetDeg (2500.), 8.);
    QCOMPARE (amsOffsetDeg (550.), 19.5);
    QCOMPARE (amsOffsetDeg (2100.), 9.);    // daztab di azdist.f90: 2000 km 10, 2100-2300 9, 2400-2500 8
    QCOMPARE (amsOffsetDeg (2400.), 8.);
    QCOMPARE (amsOffsetDeg (1300.), 10.7);
    QCOMPARE (amsOffsetDeg (3000.), 8.);
    QCOMPARE (amsOffsetDeg (0.), 21.);
  }

  void short_path_does_not_depend_on_previous_call ()
  {
    // in azdist.f90 sotto 500 km lo scarto restava quello della tratta calcolata prima
    Options o;
    auto const a = compute (40.55, 14.2, 43.9, 12.4, 0., o);   // circa 400 km
    QVERIFY (a.valid && a.distKm < 500.);
    compute (40.55, 14.2, 47.0, 20.0, 0., o);                  // un'altra tratta in mezzo
    auto const b = compute (40.55, 14.2, 43.9, 12.4, 0., o);
    QCOMPARE (a.offsetDeg, 21.);
    QCOMPARE (b.offsetDeg, a.offsetDeg);
    QCOMPARE (b.azA, a.azA);
  }

  void east_west ()
  {
    // Capri -> Spagna, verso ovest: A a sinistra = lato sud
    Options o;
    double const midLon = 5.6;
    auto const night = compute (40.55, 14.2, 40.5, -3.0, utcFor (3., midLon), o);
    QVERIFY (night.valid);
    QVERIFY (night.azA > 180. && night.azA < night.directAz);   // a sud della direzione diretta (275 gradi circa)
    QCOMPARE (night.bestGeo, 'N');                              // 00-12: lato nord
    QCOMPARE (night.best, Side::B);
    auto const afternoon = compute (40.55, 14.2, 40.5, -3.0, utcFor (15., midLon), o);
    QCOMPARE (afternoon.bestGeo, 'S');
    QCOMPARE (afternoon.best, Side::A);
  }

  void west_east ()
  {
    // Capri -> Grecia, verso est: A a sinistra = lato nord
    Options o;
    double const midLon = 19.;
    auto const night = compute (40.55, 14.2, 38., 24., utcFor (3., midLon), o);
    QVERIFY (night.azA < night.directAz && night.azA > 60.);
    QCOMPARE (night.bestGeo, 'N');
    QCOMPARE (night.best, Side::A);
    auto const afternoon = compute (40.55, 14.2, 38., 24., utcFor (15., midLon), o);
    QCOMPARE (afternoon.bestGeo, 'S');
    QCOMPARE (afternoon.best, Side::B);
  }

  void north_south_same_longitude ()
  {
    // stessa longitudine: con azdist.f90 le due stazioni ricevevano punti opposti
    Options o;
    auto const me = compute (40.5, 14.5, 52.5, 14.5, utcFor (10., 14.5), o);
    auto const dx = compute (52.5, 14.5, 40.5, 14.5, utcFor (10., 14.5), o);
    QVERIFY (me.valid && dx.valid);
    QVERIFY (me.azA > 270.);                 // guardo a nord: A a sinistra = ovest
    QCOMPARE (me.bestGeo, 'E');              // 06-18: lato est
    QCOMPARE (me.best, Side::B);
    QCOMPARE (dx.bestGeo, 'E');
    QCOMPARE (dx.best, other (me.best));     // stesso punto: lettera opposta per il corrispondente
    auto const night = compute (40.5, 14.5, 52.5, 14.5, utcFor (22., 14.5), o);
    QCOMPARE (night.bestGeo, 'W');
    QCOMPARE (night.best, Side::A);
  }

  void north_north_west_from_the_south ()
  {
    // Italia -> Germania: azdist.f90 consigliava l'ovest dalle 06 alle 18
    Options o;
    auto const me = compute (40.55, 14.2, 52.5, 9.5, utcFor (9., 12.), o);
    QCOMPARE (me.bestGeo, 'E');
    QCOMPARE (me.best, Side::B);
    auto const dx = compute (52.5, 9.5, 40.55, 14.2, utcFor (9., 12.), o);
    QCOMPARE (dx.best, Side::A);
  }

  void same_point_for_both_stations ()
  {
    // con la distanza scritta a mano la mia A e la B del corrispondente sono lo stesso punto: dal mio azimut A,
    // percorrendo la distanza verso il punto, si arriva dove arriva lui col suo azimut B
    Options o;
    o.method = Method::SideKm;
    o.sideKm = 150.;
    struct P {double la1, lo1, la2, lo2;};
    for (auto const& p : {P {40.5, 14.5, 52.5, 14.5}, P {40.55, 14.2, 40.5, -3.0}, P {40.55, 14.2, 52.5, 9.5},
                          P {-34., 151., -34.5, 139.}, P {40.5, 14.2, 51., 14.0}})
      {
        auto const me = compute (p.la1, p.lo1, p.la2, p.lo2, 0., o);
        auto const dx = compute (p.la2, p.lo2, p.la1, p.lo1, 0., o);
        double mla, mlo;
        destination (p.la1, p.lo1, me.directAz, me.distKm / 2., &mla, &mlo);
        double const bMid = bearingDeg (mla, mlo, p.la2, p.lo2);
        double hla, hlo;
        destination (mla, mlo, bMid - 90., 150., &hla, &hlo);        // HOT A visto da me
        QVERIFY (near (bearingDeg (p.la1, p.lo1, hla, hlo), me.azA, 0.01));
        QVERIFY (near (bearingDeg (p.la2, p.lo2, hla, hlo), dx.azB, 0.05));
      }
  }

  void side_km_geometry ()
  {
    Options o;
    o.method = Method::SideKm;
    o.sideKm = 150.;
    auto const r = compute (45., 0., 45., 12.7, 0., o);   // circa 1000 km verso est
    QVERIFY (r.distKm > 980. && r.distKm < 1020.);
    QVERIFY (r.offsetDeg > 16. && r.offsetDeg < 17.5);   // atan (150 / 500) circa 16,7 gradi
    QVERIFY (near (r.azA, r.directAz - r.offsetDeg, 0.5));
    QVERIFY (r.elDeg > 4. && r.elDeg < 10.);
  }

  void southern_hemisphere ()
  {
    // Australia, verso ovest: A a sinistra = sud. Di notte (00-12) a sud dell'equatore il lato buono e' il sud.
    Options o;
    auto const r = compute (-34., 151., -34.5, 139., utcFor (3., 145.), o);
    QCOMPARE (r.bestGeo, 'S');
    QCOMPARE (r.best, Side::A);
  }

  void wrap_around_north ()
  {
    Options o;
    auto const r = compute (40.5, 14.2, 51., 14.0, 0., o);   // diretto circa 359 gradi
    QVERIFY (r.directAz > 358.);
    QVERIFY (r.azB < 20.);                                   // passa per lo 0
    QVERIFY (r.azA > 340. && r.azA < 360.);
    for (double a : {359.6, 360., -0.2, 720.4})
      QCOMPARE (azInt (a), 0);
    QCOMPARE (azInt (-1.), 359);
  }

  void chosen_side ()
  {
    Options o;
    o.side = Side::A;
    auto const a = compute (40.55, 14.2, 40.5, -3.0, 0., o);
    QCOMPARE (a.chosen, Side::A);
    QCOMPARE (a.chosenAz, a.azA);
    o.side = Side::B;
    auto const b = compute (40.55, 14.2, 40.5, -3.0, 0., o);
    QCOMPARE (b.chosenAz, b.azB);
  }

  void rotor_only_in_ms_modes ()
  {
    Options o;
    o.side = Side::A;
    auto const r = compute (40.55, 14.2, 40.5, -3.0, 0., o);
    int const direct = azInt (r.directAz);
    QCOMPARE (rotorAzimuth (direct, false, "MSK144", r), direct);    // casella spenta
    QCOMPARE (rotorAzimuth (direct, true, "FT8", r), direct);        // altri modi: sempre il diretto
    QCOMPARE (rotorAzimuth (direct, true, "Q65", r), direct);
    for (auto const* m : {"MSK144", "FSK441", "JT6M", "JTMS", "ISCAT"})
      QCOMPARE (rotorAzimuth (direct, true, m, r), azInt (r.azA));
    QCOMPARE (rotorAzimuth (direct, true, "MSK144", Result {}), direct);   // tratta non valida
  }

  void chosen_geo ()
  {
    // lato sul terreno del punto scelto (per il file di stato): il migliore o il suo opposto
    Options o;
    auto const r = compute (40.55, 14.2, 40.5, -3.0, utcFor (15., 5.6), o);   // pomeriggio, verso ovest: migliore S = A
    QCOMPARE (chosenGeo (r), 'S');
    o.side = Side::B;
    auto const b = compute (40.55, 14.2, 40.5, -3.0, utcFor (15., 5.6), o);
    QCOMPARE (b.chosen, Side::B);
    QCOMPARE (chosenGeo (b), 'N');
  }

  void sked_side_fixed_at_start ()
  {
    // IC8TEM 17/12: «No, solo a inizio sked». Tratta verso ovest: al mattino il migliore e' il nord, al pomeriggio il sud
    Options o;
    auto const morning = compute (40.55, 14.2, 40.5, -3.0, utcFor (10., 5.6), o);
    auto const afternoon = compute (40.55, 14.2, 40.5, -3.0, utcFor (14., 5.6), o);
    QCOMPARE (morning.bestGeo, 'N');
    QCOMPARE (afternoon.bestGeo, 'S');
    QVERIFY (morning.best != afternoon.best);

    SkedLatch l;
    auto const k = skedKey ("ea4abc", "IN80");
    QCOMPARE (skedSide (l, k, Side::Auto, morning.best), morning.best);     // inizio dello sked: il migliore adesso
    QCOMPARE (skedSide (l, k, Side::Auto, afternoon.best), morning.best);   // a meta' sked passa mezzogiorno: resta
    QCOMPARE (skedSide (l, skedKey (" EA4ABC", "in80do"), Side::Auto, afternoon.best), morning.best);   // locatore piu' preciso

    auto const r = withChosen (afternoon, l.side);   // azimut e lato sul terreno del lato fissato, con i numeri di adesso
    QCOMPARE (r.chosen, morning.best);
    QCOMPARE (r.chosenAz, morning.best == Side::A ? afternoon.azA : afternoon.azB);
    QCOMPARE (chosenGeo (r), 'N');
    QCOMPARE (rotorAzimuth (azInt (r.directAz), true, "MSK144", r), azInt (r.chosenAz));

    // DX nuovo: si sceglie di nuovo
    QCOMPARE (skedSide (l, skedKey ("F5XYZ", "IN80"), Side::Auto, afternoon.best), afternoon.best);
    QCOMPARE (skedSide (l, skedKey ("F5XYZ", "JN03"), Side::Auto, morning.best), morning.best);   // altro quadrato
    // A o B scelti a mano passano sempre e lo sked fissato si scorda
    QCOMPARE (skedSide (l, k, Side::B, Side::A), Side::B);
    QVERIFY (l.key.isEmpty ());
    QCOMPARE (skedSide (l, k, Side::Auto, afternoon.best), afternoon.best);
    QCOMPARE (withChosen (afternoon, Side::Auto).chosen, afternoon.best);
  }

  void invalid_paths ()
  {
    Options o;
    QVERIFY (!compute (40.5, 14.5, 40.5, 14.5, 0., o).valid);       // stesso quadrato
    QVERIFY (!compute (40., 14., -40., -166., 0., o).valid);        // antipodi
  }
};

QTEST_GUILESS_MAIN (TestNbmHotSpot)
#include "test_nbm_hot_spot.moc"
