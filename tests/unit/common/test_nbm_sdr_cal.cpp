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

  // solo i canali sulla banda della radio vanno in pausa (revisione: l'SDR sull'HF ascolta mentre si trasmette in 2 m)
  void tx_pause_same_band_only ()
  {
    QVERIFY (sameBand (14074000.0, 14350000.0));
    QVERIFY (!sameBand (18100000.0, 14074000.0));
    QVERIFY (!sameBand (14074000.0, 144360000.0));
    QVERIFY (sameBand (144370000.0, 144360000.0));
    QVERIFY (!sameBand (24915000.0, 28074000.0));
    QVERIFY (sameBand (14074000.0, 0.0));            // frequenza della radio non nota: si ferma per prudenza
  }

  // FT8 a banda larga mentre la radio trasmette FT8 (TX da 0,4 s a 13 s del periodo, come arriva col controllo ogni
  // 500 ms): la sorgente manda zeri, i tempi restano giusti; il periodo della TX e' soprattutto muto e non si decodifica,
  // quello prima e quello dopo si', interi
  void tx_period_is_silent ()
  {
    QVector<short> buf;
    qint64 period = -1;
    QList<QPair<qint64, double>> periods;   // inizio, parte muta
    qint64 const t0 = 15000 * 1000;          // inizio di un periodo FT8
    qint64 const txOn = t0 + 15400, txOff = t0 + 28000;
    for (qint64 t = t0; t <= t0 + 45000; t += 50)   // l'ultimo blocco chiude il periodo prima
      {
        QVector<short> block (600);
        for (int i = 0; i < block.size (); ++i) block[i] = short ((i % 7) - 3 + (i % 2 ? 1 : 0) + 1);   // rumore senza zeri lunghi
        bool const tx = t >= txOn && t < txOff;
        if (txPaused (true, tx, t, tx ? 0 : txOff)) block.fill (0);
        nbm::wide::laneAdd (buf, period, "FT8", block, t, [&periods] (qint64 start, QVector<short> const& s) {
            periods << qMakePair (start, nbm::wide::digitalSilence (s));
          });
      }
    QCOMPARE (periods.size (), 3);
    QCOMPARE (periods[0].first, t0);
    QVERIFY (periods[0].second < 0.01);
    QCOMPARE (periods[1].first, t0 + 15000);
    QVERIFY (periods[1].second > 0.5);       // periodo della TX: non va al decoder
    QCOMPARE (periods[2].first, t0 + 30000);
    QVERIFY (periods[2].second < 0.01);
  }

  void digital_silence ()
  {
    QVector<short> x (12000, 5);
    QCOMPARE (nbm::wide::digitalSilence (x), 0.0);
    for (int i = 0; i < 100; ++i) x[i * 50] = 0;                      // zeri sparsi dell'audio vero: non contano
    QCOMPARE (nbm::wide::digitalSilence (x), 0.0);
    for (int i = 6000; i < 12000; ++i) x[i] = 0;                       // meta' muta
    QVERIFY (std::abs (nbm::wide::digitalSilence (x) - 0.5) < 0.01);
  }
};

QTEST_GUILESS_MAIN (TestNbmSdrCal)
#include "test_nbm_sdr_cal.moc"
