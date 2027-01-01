// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 894): il filtro a somme mobili della sottrazione FT8 di MSHV da' lo stesso risultato della somma diretta
#include <QtTest>
#include <algorithm>
#include <complex>
#include <vector>
#include "mshv/HvDecoderMs/nbm_sliding_lowpass.h"

class TestNbmSlidingLowpass : public QObject
{
  Q_OBJECT

private slots:
  void sameAsDirectSum_data ()
  {
    QTest::addColumn<int> ("n");
    QTest::addColumn<int> ("nfilt");
    QTest::newRow ("messaggio lungo") << 6000 << 400;
    QTest::newRow ("messaggio piu' corto della finestra") << 150 << 400;
    QTest::newRow ("un campione") << 1 << 400;
  }

  void sameAsDirectSum ()
  {
    QFETCH (int, n);
    QFETCH (int, nfilt);
    typedef std::complex<double> C;
    std::vector<C> x (static_cast<size_t> (n));
    unsigned r = 894;
    auto next = [&r] {r = r * 1103515245u + 12345u; return double ((r >> 8) & 0xffff) - 32768.;};
    for (auto& v : x) {double const a = next (); v = C {a, next ()};}
    double const pi = 4. * std::atan (1.);
    double worst = 0;
    int calls = 0;
    nbm::SlidingLowpass const f {nfilt};
    f.run (n, [&x] (int k, double& a, double& b) {a = x[size_t (k)].real (); b = x[size_t (k)].imag ();},
           [&] (int i, double a, double b) {
             C z {0, 0};
             for (int j = -nfilt / 2; j <= nfilt / 2; ++j)
               if (i + 1 + j >= 0 && i + 1 + j < n) z += x[size_t (i + 1 + j)] * std::pow (std::cos (pi * j / nfilt), 2) * (2. / nfilt);
             worst = std::max (worst, std::abs (z - C {a, b}));
             ++calls;
           });
    QCOMPARE (calls, n);
    QVERIFY2 (worst < 1e-6, qPrintable (QString::number (worst)));   // su campioni fino a 32768
  }
};

QTEST_GUILESS_MAIN (TestNbmSlidingLowpass)
#include "test_nbm_sliding_lowpass.moc"
