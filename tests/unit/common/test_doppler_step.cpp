// NBMODES-IC8TEM voce 107 (voce 79): Echo con CFOM, correzioni RX/TX date
// alla radio arrotondate al passo della radio in modo coerente e senza
// oscillazioni fra un aggiornamento e l'altro (widgets/nbm_doppler_step.hpp).
//
// CFOM come in Astro::dopplerCorrection: RX = dop00 / 2 (divisione intera),
// TX = -RX + Tx Shift. dop00 arriva da astrosub gia' arrotondato all'Hz (nint).

#include <QtTest>

#include <cmath>
#include <vector>

#include "widgets/nbm_doppler_step.hpp"
#include "widgets/nbm_echo_txshift.hpp"

using nbm::doppler::RxTxHold;
using nbm::doppler::StepHold;
using nbm::doppler::kReversalHz;
using nbm::doppler::roundToStep;
using nbm::doppler::nominalFromTyped;
using nbm::doppler::stepForResolution;

namespace
{
  struct Cfom
  {
    long long rx;
    long long tx;
  };

  Cfom cfom (long long dop00, long long shift)
  {
    long long const rx = dop00 / 2;
    return {rx, -rx + shift};
  }

  // quante volte cambia il valore dato alla radio in una sequenza
  int changes (std::vector<long long> const& v)
  {
    int n = 0;
    for (std::size_t i = 1; i < v.size (); ++i)
      if (v[i] != v[i - 1]) ++n;
    return n;
  }
}

class TestDopplerStep : public QObject
{
  Q_OBJECT

private slots:
  // voce 790 (IC8TEM: «È lo sked»)
  void typed_frequency_is_the_sked ()
  {
    QCOMPARE (nominalFromTyped (144125000, 412, false), 144125000LL);
    QCOMPARE (nominalFromTyped (144125000, -388, false), 144125000LL);
    QCOMPARE (nominalFromTyped (10489540000LL, 150, true), 10489539850LL);   // coppia: deriva dell'LNB
  }

  void step_from_resolution ();
  void round_is_symmetric ();
  void round_known_values ();
  void cfom_rx_tx_mirror_after_step_data ();
  void cfom_rx_tx_mirror_after_step ();
  void jitter_at_half_step_does_not_flip_data ();
  void jitter_at_half_step_does_not_flip ();
  void monotone_doppler_follows_without_lag ();
  void real_reversal_follows_within_margin ();
  void method_or_shift_change_jumps_at_once ();
  void echo_offset_stays_steady_with_cfom ();
};

void TestDopplerStep::step_from_resolution ()
{
  QCOMPARE (stepForResolution (0), 1);
  QCOMPARE (stepForResolution (1), 10);
  QCOMPARE (stepForResolution (-1), 10);
  QCOMPARE (stepForResolution (2), 20);
  QCOMPARE (stepForResolution (-2), 20);
  QCOMPARE (stepForResolution (3), 100);
  QCOMPARE (stepForResolution (-3), 100);
  QVERIFY (!nbm::doppler::truncatesForResolution (2));
  QVERIFY (nbm::doppler::truncatesForResolution (-2));
}

void TestDopplerStep::round_is_symmetric ()
{
  for (int step : {1, 10, 20, 100})
    for (long long x = -1000; x <= 1000; ++x)
      {
        long long const r = roundToStep (x, step, false);
        QCOMPARE (roundToStep (-x, step, false), -r);
        QVERIFY (std::llabs (x - r) <= step / 2);
        QCOMPARE (r % step, 0LL);
        long long const t = roundToStep (x, step, true);
        QCOMPARE (roundToStep (-x, step, true), -t);
        QVERIFY (std::llabs (t) <= std::llabs (x));        // troncata verso zero
      }
}

void TestDopplerStep::round_known_values ()
{
  QCOMPARE (roundToStep (-130, 100, false), -100LL);        // prima della voce 27: 0
  QCOMPARE (roundToStep (-150, 100, false), -200LL);
  QCOMPARE (roundToStep (150, 100, false), 200LL);
  QCOMPARE (roundToStep (-4972, 10, false), -4970LL);
  QCOMPARE (roundToStep (-2485, 10, false), -2490LL);
  QCOMPARE (roundToStep (2485, 10, false), 2490LL);
  QCOMPARE (roundToStep (-2489, 10, true), -2480LL);
  QCOMPARE (roundToStep (-2873, 1, false), -2873LL);
  QCOMPARE (roundToStep (-2873, 0, false), -2873LL);
}

void TestDopplerStep::cfom_rx_tx_mirror_after_step_data ()
{
  QTest::addColumn<int> ("res");
  QTest::addColumn<long long> ("shift");
  for (int res : {0, 1, 2, 3})
    for (long long shift : {0LL, 2000000LL, -600000000LL})
      QTest::newRow (qPrintable (QString ("res %1 shift %2").arg (res).arg (shift))) << res << shift;
}

void TestDopplerStep::cfom_rx_tx_mirror_after_step ()
{
  QFETCH (int, res);
  QFETCH (long long, shift);
  // con CFOM TX = -RX + shift anche dopo il passo: le due stazioni restano
  // alla stessa frequenza "sulla Luna"
  for (long long dop00 = -30000; dop00 <= 30000; dop00 += 7)
    {
      RxTxHold hold;
      auto const c = cfom (dop00, shift);
      auto const s = hold.update (c.rx, c.tx, res, 2, shift);
      QCOMPARE (s.rx + s.tx, shift);
    }
}

void TestDopplerStep::jitter_at_half_step_does_not_flip_data ()
{
  QTest::addColumn<int> ("res");
  QTest::addColumn<long long> ("dopA");
  QTest::addColumn<long long> ("dopB");
  QTest::addColumn<int> ("oldChanges");
  // dop00 che va avanti e indietro di 1 Hz (nint vicino al mezzo Hz) per 60 aggiornamenti:
  // con l'arrotondamento semplice la radio riceveva 59 cambi
  QTest::newRow ("1 Hz, rx -2485/-2486") << 0 << -4971LL << -4972LL << 59;
  QTest::newRow ("10 Hz, rx -2474/-2475") << 1 << -4949LL << -4950LL << 59;
  QTest::newRow ("20 Hz, rx -2489/-2490") << 2 << -4979LL << -4980LL << 59;
  QTest::newRow ("100 Hz, rx -2449/-2450") << 3 << -4899LL << -4900LL << 59;
  QTest::newRow ("100 Hz, rx +2449/+2450") << 3 << 4899LL << 4900LL << 59;
}

void TestDopplerStep::jitter_at_half_step_does_not_flip ()
{
  QFETCH (int, res);
  QFETCH (long long, dopA);
  QFETCH (long long, dopB);
  QFETCH (int, oldChanges);
  int const step = stepForResolution (res);
  bool const trunc = nbm::doppler::truncatesForResolution (res);
  long long const shift = 2000000;
  RxTxHold hold;
  std::vector<long long> oldRx, newRx, newTx;
  for (int i = 0; i < 60; ++i)
    {
      auto const c = cfom (i % 2 ? dopB : dopA, shift);
      oldRx.push_back (roundToStep (c.rx, step, trunc));
      auto const s = hold.update (c.rx, c.tx, res, 2, shift);
      newRx.push_back (s.rx);
      newTx.push_back (s.tx);
      QVERIFY (std::llabs (s.rx - c.rx) <= step / 2 + kReversalHz);
      QCOMPARE (s.rx + s.tx, shift);
    }
  QCOMPARE (changes (oldRx), oldChanges);
  QVERIFY (changes (newRx) <= 1);     // al piu' il primo passo, poi fermo
  QVERIFY (changes (newTx) <= 1);
  // e dopo il primo passo non torna mai indietro
  for (std::size_t i = 3; i < newRx.size (); ++i) QCOMPARE (newRx[i], newRx[2]);
}

void TestDopplerStep::monotone_doppler_follows_without_lag ()
{
  // Doppler che scende di 1 Hz a giro (e poi sale): il valore dato alla radio
  // e' sempre l'arrotondamento al passo, senza ritardo
  for (int res : {0, 1, 2, 3})
    {
      int const step = stepForResolution (res);
      StepHold down;
      for (long long raw = -2000; raw >= -3000; --raw)
        QCOMPARE (down.update (raw, step, false), roundToStep (raw, step, false));
      StepHold up;
      for (long long raw = 2000; raw <= 3000; ++raw)
        QCOMPARE (up.update (raw, step, false), roundToStep (raw, step, false));
      StepHold upTrunc;
      for (long long raw = -500; raw <= 500; ++raw)
        QCOMPARE (upTrunc.update (raw, step, true), roundToStep (raw, step, true));
    }
}

void TestDopplerStep::real_reversal_follows_within_margin ()
{
  // la Doppler scende fino a -2500 e poi risale (passaggio al meridiano):
  // a 1 Hz il valore dato resta entro kReversalHz e torna esatto
  StepHold h;
  std::vector<long long> sent;
  for (long long raw = -2400; raw >= -2500; --raw) sent.push_back (h.update (raw, 1, false));
  QCOMPARE (sent.back (), -2500LL);
  for (long long raw = -2499; raw <= -2400; ++raw)
    {
      long long const s = h.update (raw, 1, false);
      QVERIFY (std::llabs (s - raw) <= kReversalHz);
      sent.push_back (s);
    }
  QVERIFY (std::llabs (sent.back () - (-2400)) <= kReversalHz);
  // un solo cambio di direzione in tutto
  int turns = 0, dir = 0;
  for (std::size_t i = 1; i < sent.size (); ++i)
    {
      if (sent[i] == sent[i - 1]) continue;
      int const d = sent[i] > sent[i - 1] ? 1 : -1;
      if (dir && d != dir) ++turns;
      dir = d;
    }
  QCOMPARE (turns, 1);
  // a 10 Hz: risale di un passo appena il grezzo supera la meta' di oltre il margine
  StepHold h10;
  for (long long raw = -2400; raw >= -2500; --raw) h10.update (raw, 10, false);
  QCOMPARE (h10.sent (), -2500LL);
  QCOMPARE (h10.update (-2495, 10, false), -2500LL);   // -2495 -> -2500: nessun cambio
  QCOMPARE (h10.update (-2494, 10, false), -2500LL);   // un Hz oltre la meta': fermo
  QCOMPARE (h10.update (-2493, 10, false), -2500LL);
  QCOMPARE (h10.update (-2492, 10, false), -2490LL);   // oltre il margine: segue
}

void TestDopplerStep::method_or_shift_change_jumps_at_once ()
{
  RxTxHold hold;
  auto s = hold.update (-2485, 2485, 1, 2, 0);
  QCOMPARE (s.rx, -2490LL);
  QCOMPARE (s.tx, 2490LL);
  // accendere il Tx Shift: la TX salta subito, senza margine
  s = hold.update (-2484, 2484 + 2000000, 1, 2, 2000000);
  QCOMPARE (s.tx, 2002480LL);
  QCOMPARE (s.rx, -2480LL);
  // cambiare metodo (Own Echo: RX = dop00, TX = shift): salto subito
  s = hold.update (-4969, 2000000, 1, 3, 2000000);
  QCOMPARE (s.rx, -4970LL);
  QCOMPARE (s.tx, 2000000LL);
  // reset (correzione spenta): la prima volta si prende il valore com'e'
  hold.reset ();
  s = hold.update (-4964, 2000000, 1, 3, 2000000);
  QCOMPARE (s.rx, -4960LL);
}

void TestDopplerStep::echo_offset_stays_steady_with_cfom ()
{
  // 10 minuti di aggiornamenti (1 s), Doppler propria che scende lenta da
  // -4950,4 Hz con un rumore di calcolo di +/-0,2 Hz: dop00 = nint(...) come in
  // astro0.f90. Radio a 10 Hz, Tx Shift 2 MHz. Lo scarto dell'eco in audio
  // (Astro::echoAudioOffset sulle correzioni date) resta vicino a zero e la
  // radio non riceve cambi avanti e indietro.
  long long const shift = 2000000;
  for (int res : {0, 1, 3})
    {
      int const step = stepForResolution (res);
      RxTxHold hold;
      std::vector<long long> rxOld, rxNew;
      int backAndForthOld = 0, backAndForthNew = 0;
      for (int t = 0; t < 600; ++t)
        {
          double const exact = -4950.4 - 0.01 * t + 0.2 * std::sin (t * 2.3);
          long long const dop00 = std::llround (exact);
          auto const c = cfom (dop00, shift);
          rxOld.push_back (roundToStep (c.rx, step, false));
          auto const s = hold.update (c.rx, c.tx, res, 2, shift);
          rxNew.push_back (s.rx);
          long long const off = nbm::echo::echoAudioOffset (double (dop00), s.rx, s.tx, shift);
          QVERIFY2 (std::llabs (off) <= step + 2 * kReversalHz + 1,
                    qPrintable (QString ("t %1 scarto %2").arg (t).arg (off)));
        }
      auto count = [] (std::vector<long long> const& v) {
        int n = 0;
        for (std::size_t i = 2; i < v.size (); ++i)
          if (v[i] != v[i - 1] && v[i - 1] != v[i - 2]
              && ((v[i] > v[i - 1]) != (v[i - 1] > v[i - 2]))) ++n;
        return n;
      };
      backAndForthOld = count (rxOld);
      backAndForthNew = count (rxNew);
      qInfo ("passo %d Hz: avanti e indietro %d prima, %d ora; cambi %d prima, %d ora",
             step, backAndForthOld, backAndForthNew, changes (rxOld), changes (rxNew));
      QCOMPARE (backAndForthNew, 0);
      QVERIFY (changes (rxNew) <= changes (rxOld));
    }
}

QTEST_GUILESS_MAIN (TestDopplerStep)
#include "test_doppler_step.moc"
