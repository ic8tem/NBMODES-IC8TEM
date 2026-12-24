// IC8TEM-Claude (11/12, voce 193 = proposta Q1 di studi/PROPOSTE-Q65.md): preimpostazioni Q65 per uso e avvisi
// (solo logica, widgets/NbmQ65Presets.hpp).
#include <QTest>

#include "widgets/NbmQ65Presets.hpp"
#include "widgets/NbmTrPeriodRoute.hpp"

class TestNbmQ65Presets : public QObject
{
  Q_OBJECT

private slots:
  // IC8TEM-Claude (22/12, voce 558): sottomodo massimo per periodo, e ogni preimpostazione ci sta dentro
  void max_submode ()
  {
    using namespace nbm::q65preset;
    QCOMPARE (maxSubmode (15), 2);
    QCOMPARE (maxSubmode (30), 3);
    QCOMPARE (maxSubmode (60), 4);
    QCOMPARE (maxSubmode (120), 5);
    QCOMPARE (maxSubmode (300), 4);
    for (auto const& p : all ()) QVERIFY2 (p.submode <= maxSubmode (p.period), p.id);
  }

  // voce 558: periodo T/R con RX e TX del TCI separate
  void period_route ()
  {
    using nbm::trperiod::route;
    QVERIFY (route (false, false).modulator && route (false, false).detector && !route (false, false).tci);
    QVERIFY (route (true, false).modulator && !route (true, false).detector && route (true, false).tci);
    QVERIFY (!route (false, true).modulator && route (false, true).detector && route (false, true).tci);
    QVERIFY (!route (true, true).modulator && !route (true, true).detector && route (true, true).tci);
  }

  void presets_are_valid ()
  {
    using namespace nbm::q65preset;
    QVERIFY (all ().size () >= 10);
    for (auto const& p : all ())
      {
        QVERIFY2 (bandwidthHz (p.period, p.submode) > 0., p.id);
        QVERIFY2 (p.submode >= 0 && p.submode <= 4, p.id);
        QVERIFY2 (p.maxDrift == 0 || p.maxDrift == 50, p.id);
        QVERIFY2 (find (QLatin1String (p.id)) == &p, p.id);
        // nessuna preimpostazione deve far scattare da sola un avviso (a 144 MHz, PC veloce)
        State s;
        s.dialHz = 144.3e6; s.period = p.period; s.submode = p.submode; s.txHz = p.txHz;
        s.ftol = p.ftol; s.maxDrift = p.maxDrift; s.emeDelay = p.emeDelay;
        QVERIFY2 (nbm::q65preset::warnings (s).isEmpty (), p.id);
      }
    QVERIFY (!find ("nessuna"));
    auto const * air = find ("air");
    QVERIFY (air);
    QCOMPARE (air->period, 15);
    QCOMPARE (air->submode, 1);
    QCOMPARE (air->maxDrift, 50);
    QCOMPARE (air->ftol, 200);
    QCOMPARE (air->txHz, 1000);
    QVERIFY (!air->emeDelay);
    QVERIFY (find ("eme6")->emeDelay);
  }

  void bandwidth ()
  {
    using nbm::q65preset::bandwidthHz;
    QCOMPARE (bandwidthHz (60, 0), 108.);
    QCOMPARE (bandwidthHz (60, 4), 108. * 16);
    QCOMPARE (bandwidthHz (15, 2), 433. * 4);
    QCOMPARE (bandwidthHz (45, 0), 0.);
  }

  // IC8TEM-Claude (24/12, voce 776): deriva degli aerei e Max Drift
  void aircraft_drift ()
  {
    using namespace nbm::q65preset;
    QVERIFY (qAbs (shiftHz (0.4, 15) - 5.1) < 0.01);        // 0,4 Hz/s in 12,75 s
    QVERIFY (qAbs (shiftHz (-2.5, 15) + 31.875) < 0.01);    // il segno resta
    QVERIFY (qAbs (shiftHz (0.4, 60) - 20.4) < 0.01);
    QCOMPARE (shiftHz (1., 7), 0.);                         // periodo che il Q65 non ha
    // Q65-15: 144 MHz a 0, 432 e oltre a 50 quando l'aereo e' vicino
    QCOMPARE (maxDriftFor (0., 15), 0);
    QCOMPARE (maxDriftFor (0.8, 15), 0);
    QCOMPARE (maxDriftFor (-0.8, 15), 0);
    QCOMPARE (maxDriftFor (1.3, 15), 50);
    QCOMPARE (maxDriftFor (-5., 15), 50);
    // periodi piu' lunghi: la stessa deriva pesa di piu'
    QCOMPARE (maxDriftFor (0.2, 30), 0);
    QCOMPARE (maxDriftFor (0.4, 30), 50);
    QCOMPARE (maxDriftFor (0.1, 60), 50);
  }

  void warning_cases ()
  {
    using namespace nbm::q65preset;
    State s;
    s.period = 60; s.submode = 4; s.txHz = 1500;           // 60E da 1500 Hz: 3228 Hz, fuori dal filtro
    QCOMPARE (nbm::q65preset::warnings (s).size (), 1);
    s.txHz = 700;
    QVERIFY (nbm::q65preset::warnings (s).isEmpty ());
    State a;
    a.dialHz = 10368.1e6; a.period = 15; a.submode = 1; a.maxDrift = 0;   // aircraft a 10 GHz senza Max Drift
    QCOMPARE (nbm::q65preset::warnings (a).size (), 1);
    a.maxDrift = 50;
    QVERIFY (nbm::q65preset::warnings (a).isEmpty ());
    a.dialHz = 144.3e6; a.maxDrift = 0;                   // a 2 m nessun avviso sul drift
    QVERIFY (nbm::q65preset::warnings (a).isEmpty ());
    State e;
    e.period = 15; e.submode = 0; e.emeDelay = true;       // 15 s in EME
    QCOMPARE (nbm::q65preset::warnings (e).size (), 1);
    State f;
    f.ftol = 500; f.slowPc = true;                         // F Tol larga su PC a 2 core
    QCOMPARE (nbm::q65preset::warnings (f).size (), 1);
    f.slowPc = false;
    QVERIFY (nbm::q65preset::warnings (f).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmQ65Presets)
#include "test_nbm_q65_presets.moc"
