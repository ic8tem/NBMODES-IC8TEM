// IC8TEM-Claude (28/12, voce 810): quando il paracadute della radio scatta e quando no (widgets/NbmRadioGuard.hpp). La sequenza
// e' quella vera di IK0NHT del 28/12, 22:23-22:31 UTC: millisecondi, comando (c) o lettura (r), frequenza.
#include <QtTest>
#include "widgets/NbmRadioGuard.hpp"

namespace
{
  using Guard = nbm::RadioGuard;
  using Kind = Guard::Kind;
  struct Step {qint64 ms; char what; qint64 hz;};
  Step const ik0nht[] = {
    {5, 'c', 3573000}, {23, 'r', 3573000}, {1366, 'r', 3543000}, {2412, 'c', 3573000}, {2429, 'r', 3573000}, {5360, 'c', 7074000},
    {5375, 'r', 7074000}, {8349, 'r', 7044000}, {8556, 'c', 5357000}, {8572, 'r', 5357000}, {10036, 'c', 7074000}, {10051, 'r', 7074000},
    {12150, 'c', 10136000}, {12164, 'r', 10136000}, {13347, 'r', 10106000}, {14936, 'c', 14074000}, {14951, 'r', 14074000},
    {16362, 'r', 10076000}, {17872, 'r', 10046000}, {19245, 'c', 18100000}, {19262, 'r', 18100000}, {20357, 'r', 10046000},
    {21869, 'r', 18070000}, {23352, 'r', 10016000}, {24882, 'r', 18040000}, {26349, 'r', 9986000}, {27872, 'r', 18010000},
    {29357, 'r', 9956000}, {30872, 'r', 17980000}, {32350, 'r', 9926000}, {33350, 'r', 17950000}, {34863, 'r', 9896000},
    {35870, 'r', 9866000}, {58242, 'c', 7074000}, {58257, 'r', 7074000}, {59349, 'r', 9866000}, {59662, 'c', 7074000}, {59677, 'r', 7074000},
    {61369, 'c', 14074000}, {61383, 'r', 7074000}, {61384, 'r', 14074000}, {62858, 'r', 7044000}, {63069, 'c', 14074000},
    {63085, 'r', 14074000}, {99071, 'c', 10136000}, {99095, 'r', 10136000}, {100366, 'r', 14044000}, {102859, 'r', 14014000},
    {103231, 'c', 10136000}, {103257, 'r', 10136000}, {104356, 'r', 14014000}, {105848, 'r', 10106000}, {107348, 'r', 13984000},
    {108355, 'r', 10076000}, {109859, 'r', 10046000}, {115760, 'c', 7074000}, {115776, 'r', 7074000}, {118859, 'r', 7044000},
    {120131, 'c', 7074000}, {120155, 'r', 7074000}, {123868, 'c', 10136000}, {123892, 'r', 10136000}, {126363, 'r', 10106000},
    {127198, 'c', 10136000}, {127214, 'r', 10136000}, {143695, 'c', 14074000}, {143718, 'r', 14074000}, {145848, 'r', 14044000},
    {150947, 'c', 14074000}, {150970, 'r', 14074000}, {154143, 'c', 7074000}, {154168, 'r', 7074000}, {156849, 'r', 7044000},
    {158966, 'c', 7074000}, {158991, 'r', 7074000}, {163181, 'c', 10136000}, {163203, 'r', 10136000}, {165851, 'r', 10106000},
    {168606, 'c', 10136000}, {168630, 'r', 10136000}, {171412, 'c', 28074000}, {171436, 'r', 28074000}, {173854, 'r', 28044000},
    {176351, 'c', 28074000}, {176367, 'r', 28074000}, {209957, 'c', 21074000}, {209982, 'r', 21074000}, {211350, 'r', 28044000},
    {212852, 'r', 28014000}, {215201, 'c', 21074000}, {215226, 'r', 21074000}, {217854, 'r', 21044000}, {219128, 'c', 21074000},
    {219153, 'r', 21074000}, {236850, 'c', 14074000}, {236874, 'r', 14074000}, {238357, 'r', 14044000}, {240186, 'c', 14074000},
    {240212, 'r', 14074000}, {244710, 'c', 10136000}, {244736, 'r', 10136000}, {245845, 'r', 10106000}, {248278, 'c', 10136000},
    {248302, 'r', 10136000}, {252416, 'c', 7074000}, {252440, 'r', 7074000}, {253851, 'r', 10106000}, {254855, 'r', 10076000},
    {256766, 'c', 7074000}, {256782, 'r', 7074000}, {260353, 'r', 7044000}, {262498, 'c', 7074000}, {262521, 'r', 7074000},
    {438662, 'c', 3573000}, {438684, 'r', 3573000}, {439848, 'r', 7044000}, {440843, 'r', 7014000}, {445633, 'c', 3573000},
    {445659, 'r', 3573000}, {446859, 'r', 6984000}, {449356, 'r', 6954000}

  };
}

class TestNbmRadioGuard : public QObject
{
  Q_OBJECT

private slots:
  // col centro dell'SDR 30 kHz sotto ogni frequenza, come nel doppio ascolto: si ferma al primo spostamento
  void the_real_log_stops_at_the_first_move ()
  {
    Guard g;
    for (auto const& s : ik0nht)
      {
        if (s.what == 'c')
          {
            g.commanded (s.ms, s.hz);
            g.sdrAsked (s.ms, s.hz - 30000);
            continue;
          }
        auto const e = g.reading (s.ms, s.hz, false);
        if (s.hz != 3543000) {QVERIFY (!e); continue;}
        QCOMPARE (int (e.kind), int (Kind::SdrMoved));
        QCOMPARE (e.from, qint64 (3573000));
        return;
      }
    QFAIL ("mai scattato");
  }

  // senza sapere dell'SDR: la seconda regola la ferma lo stesso, dopo qualche salto uguale
  void the_real_log_is_caught_without_the_sdr ()
  {
    Guard g;
    for (auto const& s : ik0nht)
      {
        if (s.what == 'c') {g.commanded (s.ms, s.hz); continue;}
        if (auto const e = g.reading (s.ms, s.hz, false))
          {
            QCOMPARE (int (e.kind), int (Kind::Alone));
            QVERIFY2 (s.ms < 60000, qPrintable (QString::number (s.ms)));
            return;
          }
      }
    QFAIL ("mai scattato");
  }

  void band_changes_and_late_readings_are_quiet ()
  {
    Guard g;
    qint64 t = 0, before = 14074000;
    g.commanded (t, before);
    QVERIFY (!g.reading (t + 100, before, false));
    for (qint64 f : {7074000, 3573000, 21074000, 28074000, 14074000, 7074000, 3573000, 14074000})
      {
        t += 2000;
        g.commanded (t, f);
        g.sdrAsked (t, f - 30000);
        QVERIFY (!g.reading (t + 200, f, false));
        QVERIFY (!g.reading (t + 400, before, false));   // il CAT dice ancora quella di prima
        QVERIFY (!g.reading (t + 900, f, false));
        before = f;
      }
  }

  // manopola che passa proprio sul centro dell'SDR, a passi fini e a passi da 10 kHz
  void the_knob_is_free ()
  {
    for (qint64 step : {10, 500, 1000, 10000})
      {
        Guard g;
        g.commanded (0, 7074000);
        QVERIFY (!g.reading (100, 7074000, false));
        qint64 t = 20000, f = 7074000;
        g.sdrAsked (t, 7044000);
        while (f > 7000000) QVERIFY (!g.reading (t += 200, f -= step, false));
        while (f < 7100000) QVERIFY (!g.reading (t += 200, f += step, false));
      }
  }

  // tasti di banda della radio, VFO A/B avanti e indietro
  void the_radio_buttons_are_free ()
  {
    Guard g;
    g.commanded (0, 14074000);
    QVERIFY (!g.reading (100, 14074000, false));
    qint64 t = 60000;
    for (qint64 f : {7100000, 14200000, 7100000, 14200000, 7100000}) QVERIFY (!g.reading (t += 4000, f, false));
    for (qint64 f : {3600000, 7100000, 14200000, 21200000, 28400000, 50150000}) QVERIFY (!g.reading (t += 1000, f, false));
  }

  // chi cambia banda da NBMODES e poi si sposta con la manopola: mai tre volte dello stesso salto preciso
  void band_then_knob_is_free ()
  {
    Guard g;
    qint64 t = 0;
    int i = 0;
    for (qint64 f : {3573000, 7074000, 10136000, 14074000, 18100000, 21074000})
      {
        g.commanded (t += 10000, f);
        QVERIFY (!g.reading (t + 100, f, false));
        for (int k = 1; k < 9; ++k) QVERIFY (!g.reading (t + 1000 + k * 200, f + k * (900 + 37 * i), false));
        ++i;
      }
  }

  void split_and_doppler_are_quiet ()
  {
    Guard g;
    qint64 t = 0;
    for (int i = 0; i < 40; ++i)
      {
        qint64 const rx = 435640000 + i * 37, tx = 145965000 - i * 11;
        g.commandedTx (t, tx, rx);
        g.commanded (t, rx);
        QVERIFY (!g.reading (t + 50, tx, false));   // la radio dice l'altro VFO
        QVERIFY (!g.reading (t + 100, rx, false));
        QVERIFY (!g.reading (t + 300, tx, true));
        QVERIFY (!g.reading (t + 700, rx, false));
        t += 1000;
      }
  }

  // Fake It: in TX la radio sta sulla frequenza di TX, e dopo la dice ancora per un momento
  void fake_it_is_quiet ()
  {
    Guard g;
    qint64 t = 0;
    for (int i = 0; i < 12; ++i)
      {
        g.commanded (t, 14074000);
        QVERIFY (!g.reading (t + 100, 14074000, false));
        g.commandedTx (t += 15000, 14078000, 14074000);
        QVERIFY (!g.reading (t + 100, 14078000, true));
        QVERIFY (!g.reading (t + 12000, 14078000, false));
        QVERIFY (!g.reading (t + 12500, 14074000, false));
        t += 15000;
      }
  }

  // con lo split NBMODES manda la TX dietro a ogni lettura, anche a quella sbagliata
  void the_split_does_not_hide_the_move ()
  {
    Guard g;
    g.commanded (0, 3573000);
    QVERIFY (!g.reading (100, 3573000, false));
    g.sdrAsked (200, 3543000);
    g.commandedTx (1300, 3543000, 3543000);
    QCOMPARE (int (g.reading (1366, 3543000, false).kind), int (Kind::SdrMoved));
  }

  void a_reopened_radio_starts_again ()
  {
    Guard g;
    g.commanded (0, 7074000);
    QVERIFY (!g.reading (100, 7074000, false));
    g.sdrAsked (200, 7044000);
    g.offline ();
    QVERIFY (!g.reading (5000, 7044000, false));
  }

  void ping_pong_is_caught ()
  {
    Guard g;
    qint64 t = 100000;
    bool caught = false;
    for (int i = 0; i < 20 && !caught; ++i) caught = bool (g.reading (t += 1500, i % 2 ? 18070000 - i * 15000 : 10046000 - i * 15000, false));
    QVERIFY (caught);
  }
};

QTEST_APPLESS_MAIN (TestNbmRadioGuard)
#include "test_nbm_radio_guard.moc"
