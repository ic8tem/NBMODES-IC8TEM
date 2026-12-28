// IC8TEM-Claude (28/12, voce 802, DK5EW): la rotella sulla frequenza non deve mai tornare indietro. La radio finta conferma
// dopo un ritardo e puo' mandare letture vecchie; la frequenza la tiene la vera OperatingFrequency del programma.
// OldWheel e' la regola di prima (mainwindow.cpp fino alla 1.16.0): con la radio lenta deve saltare indietro.
#include <QtTest>
#include "OperatingFrequency.hpp"
#include "widgets/NbmWheelDial.hpp"

namespace
{
  using Owner = OperatingFrequency;
  using Path = RigFrequency::Path;
  using nbm::WheelDial;
  constexpr long long start = 144138000;

  struct Wheel
  {
    virtual ~Wheel () = default;
    virtual void step (int steps, long long weight, Owner&, long long now) = 0;
    virtual void tick (Owner&, Owner::Dispatch const&, long long now) = 0;
    virtual long long shown (Owner const& o) const {return qint64 (o.correctedRx ());}
  };

  struct OldWheel final : Wheel
  {
    long long target = 0, due = -1, label = 0;
    void step (int steps, long long weight, Owner& o, long long now) override
    {
      target = (target ? target : qint64 (o.correctedRx ())) + steps * weight;
      label = target;
      due = now + 150;
    }
    void tick (Owner& o, Owner::Dispatch const& send, long long now) override
    {
      if (due < 0 || now < due) return;
      due = -1;
      auto const nominal = target - qint64 (o.correctedRx () - o.rx ());
      target = 0;
      o.requestNominal (Radio::Frequency (nominal), send);
    }
    long long shown (Owner const& o) const override {return target ? label : qint64 (o.correctedRx ());}
  };

  struct NewWheel final : Wheel
  {
    WheelDial dial;
    long long due = -1;
    void step (int steps, long long weight, Owner& o, long long now) override
    {
      dial.turn (steps, weight, qint64 (o.rx ()), qint64 (o.correctedRx ()) - qint64 (o.rx ()), now);
      due = now + WheelDial::kSendMs;
    }
    void tick (Owner& o, Owner::Dispatch const& send, long long now) override
    {
      if (due < 0 || now < due) return;
      due = -1;
      switch (dial.tick (o.awaitingNominal (), qint64 (o.rx ()), now))
        {
        case WheelDial::Do::Send:
          dial.sent (o.requestNominal (Radio::Frequency (dial.target ()), send), now);
          if (dial.active ()) due = now + WheelDial::kRetryMs;
          break;
        case WheelDial::Do::Wait: due = now + WheelDial::kRetryMs; break;
        default: break;
        }
    }
    long long shown (Owner const& o) const override {return dial.active () ? dial.shown () : Wheel::shown (o);}
  };

  // radio e finestra, a passi di 10 ms
  struct Scene
  {
    int latency = 800;           // conferma dopo tanti ms
    bool stale = false;          // 300 ms dopo ogni conferma una lettura col valore di prima
    bool doppler = false;        // correzione che cambia di 3 Hz al secondo
    long long knobAt = -1, knobHz = 0;   // manopola della radio

    Owner owner;
    QVector<RigFrequency::Request> sent;
    QVector<long long> shown;    // ogni valore diverso mostrato
    int nominalSent = 0;
    long long lastNominal = 0;

    void run (Wheel& w, QMap<long long, int> const& steps, long long weight, long long until)
    {
      Owner::Context const context {true, true, true, false, false};
      owner.setConnectionGeneration (1);
      owner.reconcile ({false, false, false, 0, 0}, {true, false, false, Radio::Frequency (start), 0}, context,
                       [] (RigFrequency::Request const&) {return true;});
      quint64 serial = 0;
      long long rig = start, before = start, confirmAt = -1, staleAt = -1;
      long long correction = 0;
      auto const dispatch = [&] (RigFrequency::Request const& r) {
        sent.append (r);
        return true;
      };
      auto const observe = [&] (long long hz) {
        owner.observe ({1, ++serial, Path::Rx, Radio::Frequency (hz), RigFrequency::Basis::Readback, {}}, context);
      };
      int handled = 0;
      shown = {w.shown (owner)};
      for (long long now = 1000; now < until; now += 10)
        {
          if (steps.contains (now)) w.step (steps[now], weight, owner, now);
          auto const nominalBefore = owner.rx ();
          w.tick (owner, dispatch, now);
          if (owner.rx () != nominalBefore) {++nominalSent; lastNominal = qint64 (owner.rx ());}
          if (doppler && now % 1000 == 0)
            {
              correction -= 3;
              owner.setDesiredCorrection (correction, 0);
              owner.applyCorrection (Path::Rx, {}, true, dispatch);
            }
          if (handled < sent.size () && confirmAt < 0) confirmAt = now + latency;
          if (confirmAt >= 0 && now >= confirmAt)
            {
              auto const r = sent[handled++];
              confirmAt = -1;
              before = rig;
              rig = qint64 (r.target);
              owner.handleResult ({r, RigFrequency::Outcome::Established, RigFrequency::Basis::Readback, r.target});
              if (stale) staleAt = now + 300;
            }
          if (staleAt >= 0 && now >= staleAt) {staleAt = -1; observe (before);}
          if (now == knobAt) rig = knobHz;
          if (now % 1000 == 500) observe (rig);         // lettura periodica
          auto const s = w.shown (owner);
          if (s != shown.last ()) shown.append (s);
        }
    }

    int backwards (int direction) const
    {
      int n = 0;
      for (int i = 1; i < shown.size (); ++i) if ((shown[i] - shown[i - 1]) * direction < 0) ++n;
      return n;
    }
  };

  // uno scatto ogni gapMs: chi cerca la frequenza esatta gira piano, con pause piu' lunghe dei 150 ms
  QMap<long long, int> slowTurn (int count, int gapMs, int steps = 1)
  {
    QMap<long long, int> m;
    for (int i = 0; i < count; ++i) m[1200 + i * gapMs] = steps;
    return m;
  }
}

class TestNbmWheelDial : public QObject
{
  Q_OBJECT

private slots:
  // il difetto di DK5EW: con la regola di prima gli scatti si perdono e la cifra torna indietro
  void oldRuleJumpsBack ()
  {
    Scene s;
    OldWheel w;
    s.run (w, slowTurn (6, 300), 1000, 12000);
    QVERIFY (s.backwards (1) > 0);
    QVERIFY (s.shown.last () != start + 6000);
  }

  void neverBackwards_data ()
  {
    QTest::addColumn<int> ("latency");
    QTest::addColumn<int> ("gap");
    QTest::addColumn<bool> ("stale");
    QTest::addColumn<int> ("direction");
    for (int latency : {50, 500, 800, 2000})
      for (int gap : {40, 200, 300, 900})
        for (bool stale : {false, true})
          for (int direction : {1, -1})
            QTest::newRow (qPrintable (QString {"%1-%2-%3-%4"}.arg (latency).arg (gap).arg (stale).arg (direction)))
              << latency << gap << stale << direction;
  }

  void neverBackwards ()
  {
    QFETCH (int, latency);
    QFETCH (int, gap);
    QFETCH (bool, stale);
    QFETCH (int, direction);
    Scene s;
    s.latency = latency;
    s.stale = stale;
    NewWheel w;
    s.run (w, slowTurn (8, gap, direction), 1000, 25000);
    QCOMPARE (s.backwards (direction), 0);
    QCOMPARE (s.shown.last (), start + direction * 8000);
    QCOMPARE (qint64 (s.owner.rx ()), qint64 (start + direction * 8000));
    QVERIFY (!w.dial.active ());
  }

  void oneRequestPerTurn ()
  {
    Scene s;
    NewWheel w;
    s.run (w, slowTurn (10, 60), 100, 8000);
    QCOMPARE (s.sent.size (), 1);
    QCOMPARE (s.lastNominal, start + 1000);
  }

  void changeOfDirection ()
  {
    Scene s;
    s.latency = 1500;
    s.stale = true;
    NewWheel w;
    auto steps = slowTurn (5, 300);
    for (int i = 0; i < 3; ++i) steps[2700 + i * 300] = -1;
    s.run (w, steps, 1000, 15000);
    QCOMPARE (s.shown, (QVector<long long> {start, start + 1000, start + 2000, start + 3000, start + 4000, start + 5000,
                                           start + 4000, start + 3000, start + 2000}));
  }

  // la correzione della Luna si muove da sola: mentre si gira la cifra resta ferma, la nominale e' esatta
  void dopplerRunning ()
  {
    Scene s;
    s.doppler = true;
    NewWheel w;
    s.run (w, slowTurn (8, 300), 1000, 5000);
    for (int i = 1; i < s.shown.size (); ++i)
      QVERIFY2 (s.shown[i] - s.shown[i - 1] >= -10, qPrintable (QString::number (s.shown[i] - s.shown[i - 1])));
    QCOMPARE (qint64 (s.owner.rx ()), qint64 (start + 8000));
  }

  // manopola girata sulla radio dopo la rotella: si vede il valore vero entro poco
  void rigKnobWins ()
  {
    Scene s;
    s.knobAt = 3000;
    s.knobHz = start + 25000;
    NewWheel w;
    s.run (w, slowTurn (2, 100), 1000, 7000);
    QCOMPARE (s.shown.last (), start + 25000);
    QVERIFY (!w.dial.active ());
  }

  void refusedOrSilentRadio ()
  {
    WheelDial d;
    d.turn (1, 1000, start, 0, 1000);
    QCOMPARE (d.shown (), start + 1000);
    QVERIFY (d.tick (false, start, 1150) == WheelDial::Do::Send);
    d.sent (false, 1150);
    QVERIFY (!d.active ());

    d.turn (1, 1000, start, 0, 2000);
    QVERIFY (d.tick (true, start, 2150) == WheelDial::Do::Wait);
    QVERIFY (d.active ());
    QVERIFY (d.tick (true, start, 12000) == WheelDial::Do::Release);
    QVERIFY (!d.active ());
    QVERIFY (d.tick (false, start, 12100) == WheelDial::Do::Nothing);
  }

  void fractionsOfNotch ()
  {
    WheelDial d;
    int n = 0;
    for (int i = 0; i < 16; ++i) n += d.notches (15, 1000 + i * 10);
    QCOMPARE (n, 2);
    // 90 in su e poi giu': il resto non mangia lo scatto nell'altro verso
    QCOMPARE (d.notches (90, 1300), 0);
    QCOMPARE (d.notches (-120, 1310), -1);
    // il resto di prima di una pausa non conta
    QCOMPARE (d.notches (90, 1400), 0);
    QCOMPARE (d.notches (40, 3000), 0);
    QCOMPARE (d.notches (240, 3010), 2);
  }

  void digitHeldWhileMouseIsStill ()
  {
    WheelDial d;
    QCOMPARE (d.weight (100, 1000, 1000), 1000LL);
    QCOMPARE (d.weight (100, 100, 1200), 1000LL);     // il testo si e' spostato, il mouse no
    QCOMPARE (d.weight (103, 0, 1400), 1000LL);
    QCOMPARE (d.weight (112, 100, 1600), 100LL);      // cifra accanto
    QCOMPARE (d.weight (112, 10, 4000), 10LL);        // dopo una pausa si rilegge
    QCOMPARE (d.weight (200, 0, 4100), 1000LL);       // fuori dalle cifre
  }

  void neverBelowZero ()
  {
    WheelDial d;
    d.turn (-1, 100000000, 14074000, 0, 1000);
    QCOMPARE (d.shown (), 14074000LL);
  }
};

QTEST_GUILESS_MAIN (TestNbmWheelDial)
#include "test_nbm_wheel_dial.moc"
