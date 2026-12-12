// IC8TEM-Claude (12/12, voce 394, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA, F19): prove dell'uscita I/Q a
// 96 kHz per QMAP/MAP65 (Audio/NbmIqOut.hpp): tono nella banda al posto giusto, tono fuori banda tolto, 96000 campioni
// al secondo da 2,4 MS/s e da 192 kS/s, pacchetto Linrad da 1416 byte con coniugato e segno alternato.
#include <QtTest>
#include <cstring>
#include "Audio/NbmIqOut.hpp"

namespace
{
  // potenza del tono a f Hz nell'uscita a 96 kHz (DFT su un tratto, dopo il transitorio dei filtri)
  double powerAt (std::vector<std::complex<float>> const& y, double f, size_t from)
  {
    std::complex<double> acc {0, 0};
    size_t n = 0;
    for (size_t i = from; i < y.size (); ++i, ++n)
      acc += std::complex<double> (y[i]) * std::polar (1.0, -2 * M_PI * f * double (i) / 96000.0);
    return n ? std::norm (acc) / double (n * n) : 0.0;
  }

  // un secondo di tono complesso a offsetHz dal centro del flusso
  std::vector<std::complex<float>> tone (double fs, double offsetHz, int n)
  {
    std::vector<std::complex<float>> x (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i) x[size_t (i)] = std::complex<float> (std::polar (0.5, 2 * M_PI * offsetHz * i / fs));
    return x;
  }
}

class TestNbmIqOut : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // SDR a 2,4 MS/s centrato 300 kHz sotto l'uscita: un segnale 20 kHz sopra il centro dell'uscita esce a +20 kHz
  void tone_in_band ()
  {
    double const fs = 2400000, center = 100e6, out = center + 300000;
    nbm::IqOut q {fs, center, out};
    QVERIFY (q.inBand ());
    QCOMPARE (q.decimation (), 12);
    auto const x = tone (fs, 320000, int (fs));
    std::vector<std::complex<float>> y;
    for (int i = 0; i < int (fs); i += 4800) q.process (x.data () + i, 4800, y);   // a blocchi come i motori
    QVERIFY (std::abs (int (y.size ()) - 96000) < 300);
    double const want = powerAt (y, 20000, 2000), image = powerAt (y, -20000, 2000), other = powerAt (y, 7000, 2000);
    QVERIFY2 (std::abs (10 * std::log10 (want / 0.25)) < 0.5, "guadagno 1 nella banda");
    QVERIFY2 (10 * std::log10 (want / (image + 1e-30)) > 60, "niente immagine");
    QVERIFY2 (10 * std::log10 (want / (other + 1e-30)) > 60, "niente spurie");
  }

  // un segnale forte 150 kHz fuori dal centro dell'uscita non ricade dentro i +-44 kHz
  void tone_out_of_band ()
  {
    double const fs = 2400000, center = 100e6, out = center;
    nbm::IqOut q {fs, center, out};
    auto const x = tone (fs, 150000, int (fs));
    std::vector<std::complex<float>> y;
    q.process (x.data (), int (x.size ()), y);
    double total = 0;
    for (size_t i = 2000; i < y.size (); ++i) total += std::norm (std::complex<double> (y[i]));
    total /= double (y.size () - 2000);
    QVERIFY2 (10 * std::log10 (total / 0.25 + 1e-30) < -60, "fuori banda attenuato di 60 dB");
  }

  void rate_from_192k ()
  {
    nbm::IqOut q {192000, 0, 0};
    QCOMPARE (q.decimation (), 1);
    auto const x = tone (192000, 1000, 192000);
    std::vector<std::complex<float>> y;
    q.process (x.data (), int (x.size ()), y);
    QVERIFY (std::abs (int (y.size ()) - 96000) < 100);
    QVERIFY (std::abs (10 * std::log10 (powerAt (y, 1000, 1000) / 0.25)) < 0.5);
  }

  void band_limits ()
  {
    QVERIFY (!nbm::IqOut (48000, 0, 0).rateOk ());                   // scheda audio a 48 kHz: troppo stretta
    QVERIFY (nbm::IqOut (2400000, 0, 1100000).inBand ());
    QVERIFY (!nbm::IqOut (2400000, 0, 1160000).inBand ());           // i 96 kHz uscirebbero dal bordo
    nbm::IqOut q {2400000, 0, 2000000};
    QVERIFY (!q.inBand ());
    q.setCenter (1500000);                                            // l'SDR si sposta: l'uscita torna dentro
    QVERIFY (q.inBand ());
  }

  void linrad_packet ()
  {
    std::complex<float> s[nbm::linrad::Pairs];
    for (auto& v : s) v = {1.0f, 2.0f};
    char pkt[nbm::linrad::Bytes];
    nbm::linrad::pack (pkt, 144.125, 3723000, 513, s, 10.0f);
    QCOMPARE (nbm::linrad::Bytes, 1416);
    double mhz; std::int32_t ms; float rate; std::uint16_t blk; std::int8_t nrx; float re0, im0, re1, im1;
    std::memcpy (&mhz, pkt, 8);
    std::memcpy (&ms, pkt + 8, 4);
    std::memcpy (&rate, pkt + 12, 4);
    std::memcpy (&blk, pkt + 20, 2);
    std::memcpy (&nrx, pkt + 22, 1);
    std::memcpy (&re0, pkt + 24, 4);
    std::memcpy (&im0, pkt + 28, 4);
    std::memcpy (&re1, pkt + 32, 4);
    std::memcpy (&im1, pkt + 36, 4);
    QCOMPARE (mhz, 144.125);
    QCOMPARE (ms, 3723000);
    QCOMPARE (rate, 96000.0f);
    QCOMPARE (int (blk), 513);
    QCOMPARE (int (nrx), -1);                                         // un ricevitore, dati float (QMAP e MAP65)
    QCOMPARE (re0, -10.0f);                                           // campione pari: coniugato e cambiato di segno
    QCOMPARE (im0, 20.0f);
    QCOMPARE (re1, 10.0f);                                            // campione dispari: solo coniugato
    QCOMPARE (im1, -20.0f);
  }
};

QTEST_GUILESS_MAIN (TestNbmIqOut)
#include "test_nbm_iq_out.moc"
