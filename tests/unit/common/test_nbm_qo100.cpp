// IC8TEM-Claude (9/12, QO-100): catena delle frequenze, inseguitore del beacon PSK (NbmQo100.hpp) e banda
// QO-100 nell'ADIF (3cm)
#include <QtTest>
#include <QDateTime>
#include <random>
#include "NbmQo100.hpp"
#include "logbook/AdifQso.hpp"

using namespace nbm::qo100;

namespace
{
  // spettro con fondo rumoroso e un lobo largo ~800 Hz centrato a centerHz
  std::vector<double> spectrum (double f0, double bin, int n, double centerHz, double peak, unsigned seed = 7)
  {
    std::mt19937 rng {seed};
    std::exponential_distribution<double> noise {1.0};
    std::vector<double> p (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i)
      {
        double const f = f0 + i * bin;
        double const d = (f - centerHz) / 300.0;
        p[size_t (i)] = noise (rng) + peak * std::exp (-d * d);
      }
    return p;
  }
}

class TestNbmQo100 : public QObject
{
  Q_OBJECT
private:
  // bozzetto: RX 10489,540 000, LO 9750, deriva +1240 -> SDR 739,538 760; TX 2400,040; 13cm -1968 -> 432,040
  Q_SLOT void chain_of_the_sketch ()
  {
    auto const c = chain (10489540000LL, 9750000000.0, 1240.0, -1968000000LL, 1500);
    QCOMPARE (c.tx, 2400040000LL);
    QCOMPARE (c.radio, 432040000LL);
    QCOMPARE (qint64 (c.sdr), 739538760LL);
    QCOMPARE (c.txReal, 2400041500LL);
    QVERIFY (inDownlink (10489540000LL));
    QVERIFY (!inDownlink (10368200000LL));
  }

  Q_SLOT void beacon_found_with_offset ()
  {
    double const bin = 192000.0 / 16384;
    double const f0 = 10489750000.0 - 96000.0;
    auto const p = spectrum (f0, bin, 16384, 10489751240.0, 200.0);
    auto const fix = findBeacon (p, f0, bin, double (kBeaconPsk), 25000.0);
    QVERIFY (fix.found);
    QVERIFY (fix.inBand);
    QVERIFY2 (std::abs (fix.offsetHz - 1240.0) < 30.0, qPrintable (QString::number (fix.offsetHz)));
    QVERIFY (fix.snrDb > 15);
  }

  Q_SLOT void beacon_outside_search_or_weak ()
  {
    double const bin = 192000.0 / 16384;
    double const f0 = 10489750000.0 - 96000.0;
    auto const weak = spectrum (f0, bin, 16384, 10489751240.0, 1.5);
    QVERIFY (!findBeacon (weak, f0, bin, double (kBeaconPsk), 25000.0).found);
    // spettro tutto altrove: finestra di ricerca fuori banda
    auto const far = spectrum (1e9, bin, 16384, 1e9 + 5000, 200.0);
    auto const fix = findBeacon (far, 1e9, bin, double (kBeaconPsk), 25000.0);
    QVERIFY (!fix.inBand);
    QVERIFY (!fix.found);
  }

  Q_SLOT void drift_filter_median_and_jump ()
  {
    DriftFilter f;
    BeaconFix x;
    x.found = true;
    for (double v : {1200.0, 1260.0, 1240.0, 9000.0, 1250.0}) {x.offsetHz = v; f.add (x);}
    QVERIFY (f.locked ());
    QVERIFY2 (std::abs (f.value () - 1245.0) <= 15.0, qPrintable (QString::number (f.value ())));
    // salto isolato oltre 3 kHz: ignorato; confermato tre volte: accettato
    x.offsetHz = 20000;
    f.add (x);
    QVERIFY (std::abs (f.value () - 1245.0) <= 15.0);
    x.offsetHz = 20100; f.add (x);
    x.offsetHz = 20050; f.add (x);
    QVERIFY2 (std::abs (f.value () - 20050.0) < 100.0, qPrintable (QString::number (f.value ())));
    // senza beacon la correzione resta
    BeaconFix none;
    for (int i = 0; i < 10; ++i) f.add (none);
    QVERIFY (!f.locked ());
    QVERIFY (std::abs (f.value () - 20050.0) < 100.0);
  }

  Q_SLOT void fft_tone_lands_on_its_bin ()
  {
    size_t const N = 4096;
    std::vector<std::complex<float>> x (N * 2);
    for (size_t i = 0; i < x.size (); ++i)
      x[i] = std::polar (1.0f, float (2 * M_PI * 100.0 * double (i) / double (N)));   // bin +100
    auto const p = powerSpectrum (x.data (), x.size (), N, 2);
    QCOMPARE (int (std::max_element (p.begin (), p.end ()) - p.begin ()), int (N / 2 + 100));
  }

  Q_SLOT void adif_band_qo100_is_3cm ()
  {
    auto const rec = AdifQso::to_adif ("DL1ABC", "JO62", "FT8", "-10", "-12",
                                       QDateTime (QDate (2026, 12, 9), QTime (10, 0, 0), Qt::UTC),
                                       QDateTime (QDate (2026, 12, 9), QTime (10, 1, 0), Qt::UTC),
                                       "13cm", {}, {}, "2400.041500", "IC8TEM", "JN70", {}, {}, {}, {}, "SAT", "QO-100", {},
                                       "10489.541500", AdifQso::Contest::None, "QO-100");
    QVERIFY2 (rec.contains ("<band_rx:3>3cm"), rec.constData ());
    auto const rx = AdifQso::to_adif ("DL1ABC", "JO62", "FT8", "-10", "-12",
                                      QDateTime (QDate (2026, 12, 9), QTime (10, 0, 0), Qt::UTC),
                                      QDateTime (QDate (2026, 12, 9), QTime (10, 1, 0), Qt::UTC),
                                      "QO-100", {}, {}, "10489.541500", "IC8TEM", "JN70", {}, {}, {}, {}, {}, {}, {},
                                      {}, AdifQso::Contest::None, {});
    QVERIFY2 (rx.contains ("<band:3>3cm"), rx.constData ());
    QVERIFY (!rx.contains ("QO-100>") && !rx.contains ("<band:6>"));
  }

  // IC8TEM-Claude (22/12, voce 660): RS-44 come lo vuole LoTW: salita in 2m, discesa in 70cm, frequenze al satellite
  Q_SLOT void adif_rs44_for_lotw ()
  {
    auto const rec = AdifQso::to_adif ("DL1ABC", "JO62", "FT4", "-10", "-12",
                                       QDateTime (QDate (2026, 12, 23), QTime (10, 0, 0), Qt::UTC),
                                       QDateTime (QDate (2026, 12, 23), QTime (10, 1, 0), Qt::UTC),
                                       "2m", {}, {}, "145.991500", "IC8TEM", "JN70", {}, {}, {}, {}, "SAT", "RS-44", {},
                                       "435.613500", AdifQso::Contest::None, "RS-44");
    for (auto const * field : {"<band:2>2m", "<freq:10>145.991500", "<band_rx:4>70cm", "<freq_rx:10>435.613500",
                               "<prop_mode:3>SAT", "<sat_name:5>RS-44"})
      QVERIFY2 (rec.contains (field), rec.constData ());
  }
};

QTEST_GUILESS_MAIN (TestNbmQo100);

#include "test_nbm_qo100.moc"
