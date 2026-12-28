// IC8TEM-Claude (12/12, voce 392, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA): prove dei conti puri della
// sorgente SDR (Audio/NbmSdrCal.hpp): correzione in ppm del quarzo, calibrazione da un segnale noto, pausa in TX
// (con le corsie della banda larga di widgets/NbmWideModes.hpp: il periodo coperto dalla TX non va al decoder).
#include <QtTest>
#include "Audio/NbmRadioCenter.hpp"
#include "Audio/NbmSdrCal.hpp"
#include "widgets/NbmWideModes.hpp"
#include "widgets/NbmClockFix.hpp"   // revisione della sera punto 8: corsie sull'orologio corretto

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

  // IC8TEM-Claude (12/12, voce 392, revisione della sera 1.10.0 punto 8): MS a periodi alterni (TX vera 0-15 s e
  // 30-45 s) col PC avanti di 1,5 s e la correzione dell'orologio attiva. La sorgente SDR manda zeri durante la TX
  // (ora del PC, come in NbmSdrInput). Con le corsie sull'ora del PC (prima) l'ultimo 1,5 s di ogni periodo di RX
  // finiva nella corsia della TX seguente, scartata come muta: ping persi. Con clockfix::fromPc nessun campione di RX
  // finisce in una corsia scartata.
  void wide_lanes_follow_corrected_clock ()
  {
    auto lost = [] (bool corrected) {
      nbm::clockfix::setCorrectionSeconds (1.5);   // PC avanti di 1,5 s
      qint64 const t0 = 15000 * 1000;              // inizio vero di un periodo di TX
      QVector<short> buf;
      qint64 period = -1;
      QMap<qint64, double> silence;                // inizio corsia -> parte muta
      QList<QPair<qint64, bool>> blocks;           // corsia del blocco, blocco con audio di RX
      bool txBefore = false;
      qint64 txEndPc = 0;
      for (qint64 pc = t0 + 1500; pc <= t0 + 1500 + 75000; pc += 50)
        {
          qint64 const vero = nbm::clockfix::fromPc (pc) - t0;
          bool const tx = (vero >= 0 && vero < 15000) || (vero >= 30000 && vero < 45000);
          if (txBefore && !tx) txEndPc = pc;
          txBefore = tx;
          QVector<short> block (600);
          for (int i = 0; i < block.size (); ++i) block[i] = short ((i % 7) - 3 + (i % 2 ? 1 : 0) + 1);
          bool const muto = txPaused (true, tx, pc, txEndPc);
          if (muto) block.fill (0);
          qint64 const laneMs = corrected ? nbm::clockfix::fromPc (pc) : pc;
          blocks << qMakePair (laneMs / 15000 * 15000, !muto);
          nbm::wide::laneAdd (buf, period, "FT8", block, laneMs, [&silence] (qint64 start, QVector<short> const& s) {
              silence[start] = nbm::wide::digitalSilence (s);
            });
        }
      nbm::clockfix::setCorrectionSeconds (0.0);
      int n = 0;
      for (auto const& b : blocks)
        if (b.second && silence.value (b.first, 0.0) > 0.5) ++n;   // audio di RX in una corsia scartata
      return n;
    };
    QVERIFY (lost (false) >= 25);   // prima: circa 1,5 s (30 blocchi da 50 ms) persi per periodo di RX
    QCOMPARE (lost (true), 0);
    QCOMPARE (nbm::clockfix::fromPc (1234), qint64 (1234));   // correzione rimessa a 0
  }

  // IC8TEM-Claude (12/12, voce 392, revisione della sera 1.10.0 punto 9): lo stato di TX va alla sorgente SDR a ogni
  // cambio, una volta sola (la chiamata del timer da 500 ms con lo stesso stato non manda niente)
  void tx_notify_on_change ()
  {
    int sent = -1;
    QVERIFY (txNotifyNeeded (sent, false));    // primo giro: si manda anche la RX
    QCOMPARE (sent, 0);
    QVERIFY (!txNotifyNeeded (sent, false));   // timer: niente
    QVERIFY (txNotifyNeeded (sent, true));     // inizio TX: subito
    QCOMPARE (sent, 1);
    QVERIFY (!txNotifyNeeded (sent, true));    // il timer subito dopo non ripete
    QVERIFY (txNotifyNeeded (sent, false));    // stopTx: subito
    QVERIFY (!txNotifyNeeded (sent, false));
  }

  // voce 635: la propria TX da togliere dall'I/Q per MAP65 e QMAP
  void own_transmission_in_the_output_data ()
  {
    QTest::addColumn<double> ("lo");
    QTest::addColumn<double> ("shown");
    QTest::addColumn<double> ("radio");
    QTest::addColumn<bool> ("own");
    QTest::newRow ("senza transverter") << 0.0 << 144.120e6 << 144.120e6 << true;
    QTest::newRow ("transverter nelle Impostazioni") << 116.0e6 << 144.120e6 << 28.120e6 << true;
    QTest::newRow ("transverter solo nella finestra") << 116.0e6 << 28.120e6 << 28.120e6 << true;
    QTest::newRow ("FT8 sui 10 m, transverter fermo") << 116.0e6 << 28.074e6 << 28.074e6 << false;
    QTest::newRow ("TX sui 20 m") << 116.0e6 << 14.074e6 << 14.074e6 << false;
    QTest::newRow ("TX sui 6 m, SDR sui 2 m") << 0.0 << 50.313e6 << 50.313e6 << false;
  }
  void own_transmission_in_the_output ()
  {
    QFETCH (double, lo);
    QFETCH (double, shown);
    QFETCH (double, radio);
    QTEST (txInOutput (144.125e6, lo, shown, radio), "own");
  }

  // voci 633 e 638: clic su una stazione che QMAP sente a 144,130 MHz, con l'oscillatore del transverter scritto nella sua finestra
  void dial_for_a_qmap_station_data ()
  {
    QTest::addColumn<double> ("rf");
    QTest::addColumn<double> ("lo");
    QTest::addColumn<double> ("shown");
    QTest::addColumn<double> ("asked");
    QTest::newRow ("NBMODES sulla frequenza intermedia") << 144.130e6 << 116.0e6 << 28.120e6 << 28.130e6;
    QTest::newRow ("transverter nelle Impostazioni: NBMODES sui 144 MHz") << 144.130e6 << 116.0e6 << 144.125e6 << 144.130e6;
    QTest::newRow ("senza transverter") << 144.130e6 << 0.0 << 144.125e6 << 144.130e6;
    QTest::newRow ("la radio e' su un'altra banda") << 144.130e6 << 116.0e6 << 14.074e6 << 144.130e6;
    QTest::newRow ("oscillatore non tondo") << 432.080e6 << 404.0015e6 << 28.075e6 << 28.0785e6;
    QTest::newRow ("3 cm, frequenza intermedia sui 144 MHz") << 10368.150e6 << 10224.0e6 << 144.150e6 << 144.150e6;
    QTest::newRow ("oscillatore usato per correggere il quarzo") << 144.130e6 << 500.0 << 144.125e6 << 144.130e6;
    QTest::newRow ("convertitore per le HF") << 50.190e6 << -125.0e6 << 50.200e6 << 50.190e6;
    QTest::newRow ("frequenza della radio non nota") << 144.130e6 << 116.0e6 << 0.0 << 144.130e6;
  }
  void dial_for_a_qmap_station ()
  {
    QFETCH (double, rf);
    QFETCH (double, lo);
    QFETCH (double, shown);
    QFETCH (double, asked);
    QCOMPARE (dialFor (rf, lo, shown), asked);
  }

  // voce 806 (IK0NHT): con la DLL ExtIO dell'IC-7610 il centro e' la frequenza della radio
  void extio_center_is_the_radio ()
  {
    for (auto const * n : {"ExtIO_IC7610", "extio_ic7610", "ExtIO IC-7610 (2)", "ICOM IC-7610"})
      QVERIFY2 (nbm::extioCenterIsRadio (n), n);
    for (auto const * n : {"", "ExtIO_RTL2832U", "ExtIO_SDRplay", "ExtIO_ELAD", "ExtIO_IC17610", "ExtIO_76100"})
      QVERIFY2 (!nbm::extioCenterIsRadio (n), n);
  }

  void radio_start_center ()
  {
    using nbm::radioStartCenter;
    QCOMPARE (radioStartCenter (7074000, 3573000, 0, 0), 3573000.0);            // la radio non si sposta
    QCOMPARE (radioStartCenter (7074000, 0, 0, 0), 7074000.0);                  // senza CAT la frequenza non si sa
    QCOMPARE (radioStartCenter (7074000, 144174000, -116e6, 0), 28174000.0);    // transverter delle Impostazioni
    QCOMPARE (radioStartCenter (7074000, 144174000, 0, 116e6), 28174000.0);     // oscillatore della finestra SDR
    QCOMPARE (radioStartCenter (7074000, 10489540000., 0, 0), 7074000.0);       // QO-100 senza oscillatore: non e' la radio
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
