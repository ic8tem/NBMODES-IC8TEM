// NBMODES-IC8TEM voce 80 (IC8TEM 8/12: «Come MSHV»): Own Echo col Tx Shift.
//
// Valori attesi scritti a mano dalla formula di MSHV-IC8TEM,
// HvAstroDataW::ComputeDoppler, metodo Own Echo: RX = sked + eco propria,
// TX = sked + 0, poi + Tx Shift sulla sola TX (la stessa formula sta in
// test_astro, mshv_correction). Casi: shift 0, positivo, negativo, con e
// senza Doppler; e lo scarto dell'eco in audio, che con Own Echo resta 0
// qualunque sia lo shift.

#include <QtTest>

#include "widgets/nbm_echo_txshift.hpp"

class TestEchoTxShift : public QObject
{
  Q_OBJECT

private slots:
  void own_echo_matches_mshv_data ();
  void own_echo_matches_mshv ();
  void echo_falls_on_tone ();
  void rig_step_residual_stays_in_audio ();
  void tx_shift_from_spinbox ();
};

void TestEchoTxShift::own_echo_matches_mshv_data ()
{
  QTest::addColumn<qlonglong> ("dop00");
  QTest::addColumn<qlonglong> ("shift");
  QTest::addColumn<qlonglong> ("mshv_rx");
  QTest::addColumn<qlonglong> ("mshv_tx");

  // senza Doppler
  QTest::newRow ("shift 0, Doppler 0")              << 0LL << 0LL << 0LL << 0LL;
  QTest::newRow ("shift +2 MHz, Doppler 0")         << 0LL << 2000000LL << 0LL << 2000000LL;
  QTest::newRow ("shift -600 MHz, Doppler 0")       << 0LL << -600000000LL << 0LL << -600000000LL;
  // con Doppler (eco propria tipica a 1296 e 10368 MHz, di entrambi i segni)
  QTest::newRow ("shift 0, eco -2873 Hz")           << -2873LL << 0LL << -2873LL << 0LL;
  QTest::newRow ("shift +2 MHz, eco -2873 Hz")      << -2873LL << 2000000LL << -2873LL << 2000000LL;
  QTest::newRow ("shift -600 MHz, eco +27845 Hz")   << 27845LL << -600000000LL << 27845LL << -600000000LL;
  QTest::newRow ("shift +999,999 MHz, eco -27845")  << -27845LL << 999999000LL << -27845LL << 999999000LL;
  QTest::newRow ("shift -999,999 MHz, eco +9945")   << 9945LL << -999999000LL << 9945LL << -999999000LL;
}

void TestEchoTxShift::own_echo_matches_mshv ()
{
  QFETCH (qlonglong, dop00);
  QFETCH (qlonglong, shift);
  QFETCH (qlonglong, mshv_rx);
  QFETCH (qlonglong, mshv_tx);
  auto const c = nbm::echo::ownEchoCorrection (dop00, shift);
  QCOMPARE (qlonglong (c.rx), mshv_rx);
  QCOMPARE (qlonglong (c.tx), mshv_tx);
}

void TestEchoTxShift::echo_falls_on_tone ()
{
  // l'eco torna a TX + dop00 = sked + shift + dop00; in aria lo shift lo toglie
  // il transverter, la RX ascolta a sked + dop00: in audio l'eco cade sul tono
  for (long long dop00 : {0LL, -2873LL, 27845LL, -27845LL})
    for (long long shift : {0LL, 2000000LL, -600000000LL, 999999000LL})
      {
        auto const c = nbm::echo::ownEchoCorrection (dop00, shift);
        QCOMPARE (nbm::echo::echoAudioOffset (double (dop00), c.rx, c.tx, shift), 0LL);
      }
  // se lo shift non si togliesse (il difetto dello shift copiato prima di leggerlo)
  // l'eco si cercherebbe a milioni di Hz
  auto const c = nbm::echo::ownEchoCorrection (-2873, 2000000);
  QCOMPARE (nbm::echo::echoAudioOffset (-2873., c.rx, c.tx, 0), 2000000LL);
}

void TestEchoTxShift::rig_step_residual_stays_in_audio ()
{
  // radio a passi di 100 Hz: RX -2873 diventa -2900; l'eco cade 27 Hz sopra il tono
  long long const dop00 = -2873, shift = 2000000;
  auto const c = nbm::echo::ownEchoCorrection (dop00, shift);
  QCOMPARE (nbm::echo::echoAudioOffset (double (dop00), -2900, c.tx, shift), 27LL);
}

void TestEchoTxShift::tx_shift_from_spinbox ()
{
  using nbm::echo::txShiftHz;
  QCOMPARE (txShiftHz (false, 2.0), 0LL);
  QCOMPARE (txShiftHz (true, 0.0), 0LL);
  QCOMPARE (txShiftHz (true, 2.0), 2000000LL);
  QCOMPARE (txShiftHz (true, -600.0), -600000000LL);
  QCOMPARE (txShiftHz (true, 999.999), 999999000LL);
  QCOMPARE (txShiftHz (true, -999.999), -999999000LL);
  QCOMPARE (txShiftHz (true, 1.0000004), 1000000LL);   // al piu' vicino, come qRound
  QCOMPARE (txShiftHz (true, -1.0000006), -1000001LL);
}

QTEST_GUILESS_MAIN (TestEchoTxShift)
#include "test_echo_txshift.moc"
