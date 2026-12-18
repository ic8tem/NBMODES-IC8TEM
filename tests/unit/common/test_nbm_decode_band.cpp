// IC8TEM-Claude (17/12, voce 483 seguito, IC8TEM: «Decodifica sempre fino a 4000 Hz»): il limite alto della decodifica
// e' almeno 4000 Hz anche con lo spettro di base 0-3000 Hz, e segue il bordo dello spettro quando va oltre
#include <QtTest>

#include "widgets/NbmDecodeBand.hpp"
#include "widgets/WaterfallScale.hpp"

static_assert (nbm::decodeband::highHz (3000) == 4000, "spettro di base 0-3000 Hz: decodifica fino a 4000 Hz");

class TestNbmDecodeBand : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void atLeast4000 ()
  {
    using nbm::decodeband::highHz;
    QCOMPARE (highHz (3000), 4000);   // spettro di base della voce 483
    QCOMPARE (highHz (2636), 4000);
    QCOMPARE (highHz (3516), 4000);   // FT8, 800 px a 6 Bins/Pixel
    QCOMPARE (highHz (3999), 4000);
    QCOMPARE (highHz (0), 4000);      // spettro non ancora pronto
    QCOMPARE (highHz (-1), 4000);
  }

  void spectrumWiderWins ()
  {
    using nbm::decodeband::highHz;
    QCOMPARE (highHz (4000), 4000);
    QCOMPARE (highHz (4001), 4001);
    QCOMPARE (highHz (4500), 4500);
    QCOMPARE (highHz (5000), 5000);   // WideGraph::Fmax () non va oltre
  }

  // la cascata di base (FT8, 1024 px, Bins/Pixel scelti per 0-3000 Hz) finisce sotto 4000 Hz: la decodifica no
  void defaultWaterfallStillDecodesTo4000 ()
  {
    double const ft8BinHz = 1500.0 / 2048.0;
    int const bpp = WaterfallScale::binsPerPixelForSpanHz (3000.0, 1024, ft8BinHz);
    QCOMPARE (bpp, 4);
    int const spectrumHigh = int (1024 * bpp * ft8BinHz);
    QVERIFY (spectrumHigh < 4000);
    QCOMPARE (nbm::decodeband::highHz (spectrumHigh), 4000);
  }
};

QTEST_GUILESS_MAIN (TestNbmDecodeBand)

#include "test_nbm_decode_band.moc"
