// IC8TEM-Claude (12/12, voce 392, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA): prove dei conti puri della
// sorgente SDR (Audio/NbmSdrCal.hpp): correzione in ppm del quarzo, calibrazione da un segnale noto, pausa in TX
// (con le corsie della banda larga di widgets/NbmWideModes.hpp: il periodo coperto dalla TX non va al decoder).
#include <QtTest>
#include "Audio/NbmSdrCal.hpp"
#include "widgets/NbmWideModes.hpp"

using namespace nbm::sdrcal;

class TestNbmSdrCal : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void ppm_zero_changes_nothing ()
  {
    QCOMPARE (correctIf (28074000.0, 0.0), 28074000.0);
  }

  // quarzo veloce di 10 ppm: un segnale vero a 28,074 MHz compare 280 Hz piu' in basso; il canale va li'
  void ppm_moves_the_channel ()
  {
    double const f = correctIf (28074000.0, 10.0);
    QVERIFY (std::abs ((28074000.0 - f) - 280.74) < 0.5);
  }

  // calibrazione: con ppm 0 la stazione vera a 1500 Hz si vede a 1220 Hz (SDR veloce di 10 ppm a 28 MHz);
  // il ppm calcolato riporta la nota mostrata su quella vera
  void calibration_from_a_known_signal ()
  {
    double const dial = 28074000.0, eps = 10e-6;
    double const real = dial + 1500.0;
    // con la correzione ppm0 il canale e' a dial/(1+ppm0); il segnale vero compare a real/(1+eps); nota mostrata:
    auto const shownAudio = [&] (double ppm0) {
        return (real / (1.0 + eps)) * (1.0 + ppm0 * 1e-6) - dial;   // riportata in RF con la stessa correzione
      };
    double const shown0 = shownAudio (0.0);
    QVERIFY (std::abs (shown0 - (1500.0 - 280.75)) < 1.0);
    double const ppm1 = calibratePpm (0.0, dial, shown0, 1500.0);
    QVERIFY (std::abs (ppm1 - 10.0) < 0.01);
    QVERIFY (std::abs (shownAudio (ppm1) - 1500.0) < 0.5);
    // una seconda calibrazione col ppm giusto non cambia nulla
    QVERIFY (std::abs (calibratePpm (ppm1, dial, 1500.0, 1500.0) - ppm1) < 1e-9);
    // dati senza senso: resta il ppm di prima
    QCOMPARE (calibratePpm (3.0, 0.0, 1500.0, 1500.0), 3.0);
  }

  void tx_pause_window ()
  {
    QVERIFY (!txPaused (false, true, 1000, 0));      // spenta: mai
    QVERIFY (txPaused (true, true, 1000, 0));        // in TX
    QVERIFY (txPaused (true, false, 10200, 10000));  // coda di mezzo secondo
    QVERIFY (!txPaused (true, false, 10600, 10000));
    QVERIFY (!txPaused (true, false, 5000, 0));      // mai trasmesso
  }

  // FT8 a banda larga mentre la radio trasmette FT8 (12,6 s dal secondo 0): con la pausa il periodo della TX resta
  // corto e non va al decoder; quello dopo si', intero
  void tx_period_is_not_decoded ()
  {
    QVector<short> buf;
    qint64 period = -1;
    QList<qint64> decoded;
    QVector<short> const block (600, 1);   // 50 ms a 12 kHz
    qint64 const t0 = 15000 * 1000;        // inizio di un periodo FT8
    for (qint64 t = t0; t <= t0 + 45000; t += 50)   // l'ultimo blocco apre il periodo dopo e chiude quello prima
      {
        bool const tx = t >= t0 + 15000 && t < t0 + 15000 + 12600;
        if (txPaused (true, tx, t, tx ? 0 : t0 + 15000 + 12600)) continue;
        nbm::wide::laneAdd (buf, period, "FT8", block, t, [&decoded] (qint64 start, QVector<short> const&) {decoded << start;});
      }
    QCOMPARE (decoded.size (), 2);
    QCOMPARE (decoded[0], t0);              // periodo prima della TX
    QCOMPARE (decoded[1], t0 + 30000);      // periodo dopo la TX (il 2.4 s finale dopo la coda e' poco: scartato)
  }
};

QTEST_GUILESS_MAIN (TestNbmSdrCal)
#include "test_nbm_sdr_cal.moc"
