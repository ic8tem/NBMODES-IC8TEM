#include <cmath>
#include <limits>

#include <QtTest/QtTest>

#include "widgets/WaterfallScale.hpp"
#include "widgets/NbmImportSpectrumStart.hpp"

class TestWaterfallScale final
  : public QObject
{
  Q_OBJECT

private slots:
  void frequencyToPixelClampsAtVisibleEndpoints ();
  void pixelToFrequencyRemainsUnclamped ();
  void conversionsRoundTripAtPixelResolution ();
  void supportedConfigurationsPreserveScaleArithmetic ();
  void emptyScaleQueriesAreSafe ();
  void derivedValuesUpdateAfterEveryMutation ();
  void maximumFrequencyPreservesFiveKilohertzRounding ();
  void majorDivisionThresholdsPreserveStrictBoundaries ();
  void gridLayoutPreservesAlignedLabelsAndCounts ();
  void gridLayoutPreservesNonAlignedLabelOrigin ();
  void divisionCountsIgnoreTinyFloatingPointOvershoot ();
  void majorTickPositionsUseFullPrecision ();
  void twoHundredHertzDivisionsUseFourMinorTicks ();
  void widthForSpanFt8ThreeAndFiveKilohertz ();
  void binsPerPixelForAboutThreeKilohertz ();
  void importedSpectrumStartIsReported ();
  void axisLabelStaysInsideAndSkipsOverlaps ();
  void labelsKeptInsideTheWaterfall ();
  void narrowWaterfallAxisLabelsNeverCutOrOverlap ();
};

namespace
{
  WaterfallScale scaleWith(double hzPerPixel, int width = 1000,
                           int startHz = 0)
  {
    WaterfallScale scale;
    scale.setWidth(width);
    scale.setStartHz(startHz);
    scale.setFftBinWidthHz(hzPerPixel);
    return scale;
  }
}

void TestWaterfallScale::frequencyToPixelClampsAtVisibleEndpoints ()
{
  auto scale = scaleWith(0.5, 1000, 200);
  scale.setBinsPerPixel(4);

  QCOMPARE(scale.spanHz(), 2000.0f);
  QCOMPARE(scale.xFromFreqHz(200.0f), 0);
  QCOMPARE(scale.xFromFreqHz(2200.0f), 1000);
  QCOMPARE(scale.xFromFreqHz(-1000.0f), 0);
  QCOMPARE(scale.xFromFreqHz(4000.0f), 1000);
  QCOMPARE(scale.xFromFreqHz(201.0f), 1);
}

void TestWaterfallScale::pixelToFrequencyRemainsUnclamped ()
{
  auto scale = scaleWith(2.0, 1000, 200);

  QCOMPARE(scale.freqHzFromX(-10), 180.0f);
  QCOMPARE(scale.freqHzFromX(0), 200.0f);
  QCOMPARE(scale.freqHzFromX(1000), 2200.0f);
  QCOMPARE(scale.freqHzFromX(1010), 2220.0f);
}

void TestWaterfallScale::conversionsRoundTripAtPixelResolution ()
{
  auto scale = scaleWith(1500.0 / 2048.0, 1537, 125);
  scale.setBinsPerPixel(7);

  for(int x : {0, 1, 127, 768, 1536, 1537}) {
    QCOMPARE(scale.xFromFreqHz(scale.freqHzFromX(x)), x);
  }

  double const halfPixel = scale.hzPerPixel() / 2.0;
  for(float frequency : {125.0f, 126.0f, 999.25f, 4000.0f, 7999.0f}) {
    int const x = scale.xFromFreqHz(frequency);
    if(x > 0 && x < scale.width()) {
      QVERIFY(std::abs(scale.freqHzFromX(x) - frequency) <= halfPixel);
    }
  }
}

void TestWaterfallScale::supportedConfigurationsPreserveScaleArithmetic ()
{
  double const fftBinWidths[] = {
    1500.0 / 2048.0,
    1500.0 / 6144.0,
    1500.0 / 12288.0,
    1500.0 / 32768.0
  };

  for(double fftBinWidth : fftBinWidths) {
    for(int startHz : {0, 100, 2500}) {
      for(int width : {50, 1000, 2048}) {
        for(int binsPerPixel : {1, 4, 1000}) {
          WaterfallScale scale;
          scale.setWidth(width);
          scale.setStartHz(startHz);
          scale.setBinsPerPixel(binsPerPixel);
          scale.setFftBinWidthHz(fftBinWidth);

          QCOMPARE(scale.width(), width);
          QCOMPARE(scale.startHz(), startHz);
          QCOMPARE(scale.binsPerPixel(), binsPerPixel);
          QCOMPARE(scale.fftBinWidthHz(), fftBinWidth);
          QCOMPARE(scale.hzPerPixel(), binsPerPixel * fftBinWidth);
          QCOMPARE(scale.spanHz(), float(width * binsPerPixel * fftBinWidth));
          QCOMPARE(scale.freqHzFromX(width),
                   float(startHz + width * binsPerPixel * fftBinWidth));
        }
      }
    }
  }

  WaterfallScale scale;
  scale.setBinsPerPixel(0);
  QCOMPARE(scale.binsPerPixel(), 1);
  scale.setBinsPerPixel(-100);
  QCOMPARE(scale.binsPerPixel(), 1);

  scale.setWidth(-100);
  QCOMPARE(scale.width(), 0);
}

void TestWaterfallScale::emptyScaleQueriesAreSafe ()
{
  WaterfallScale scale;

  QCOMPARE(scale.spanHz(), 0.0f);
  QCOMPARE(scale.xFromFreqHz(5000.0f), 0);
  QCOMPARE(scale.maxFreqHz(), 0);

  scale.setStartHz(200);
  QCOMPARE(scale.xFromFreqHz(5000.0f), 0);
  QCOMPARE(scale.maxFreqHz(), 200);
}

void TestWaterfallScale::derivedValuesUpdateAfterEveryMutation ()
{
  auto scale = scaleWith(1.0, 1000, 0);

  QCOMPARE(scale.spanHz(), 1000.0f);
  QCOMPARE(scale.maxFreqHz(), 1000);

  scale.setWidth(2000);
  QCOMPARE(scale.spanHz(), 2000.0f);
  QCOMPARE(scale.maxFreqHz(), 2000);

  scale.setStartHz(1000);
  QCOMPARE(scale.freqHzFromX(0), 1000.0f);
  QCOMPARE(scale.maxFreqHz(), 3000);

  scale.setBinsPerPixel(2);
  QCOMPARE(scale.spanHz(), 4000.0f);
  QCOMPARE(scale.maxFreqHz(), 5000);

  scale.setFftBinWidthHz(0.25);
  QCOMPARE(scale.spanHz(), 1000.0f);
  QCOMPARE(scale.maxFreqHz(), 2000);
}

void TestWaterfallScale::maximumFrequencyPreservesFiveKilohertzRounding ()
{
  QCOMPARE(scaleWith(1.0, 4999).maxFreqHz(), 4999);
  QCOMPARE(scaleWith(1.0, 5000).maxFreqHz(), 5000);
  QCOMPARE(scaleWith(1.0, 6000).maxFreqHz(), 5000);
  QCOMPARE(scaleWith(2.0, 1000, 4000).maxFreqHz(), 5000);
  QCOMPARE(scaleWith(2.0, 1000, 4999).maxFreqHz(), 5001);
  QCOMPARE(scaleWith(3.0, 1666).maxFreqHz(), 4998);
}

void TestWaterfallScale::majorDivisionThresholdsPreserveStrictBoundaries ()
{
  struct Threshold
  {
    float spanHz;
    int atBoundary;
    int aboveBoundary;
  };

  Threshold const thresholds[] = {
    {100.0f, 10, 20},
    {250.0f, 20, 50},
    {500.0f, 50, 100},
    {1000.0f, 100, 200},
    {2500.0f, 200, 500}
  };

  for(auto const& threshold : thresholds) {
    auto scale = scaleWith(threshold.spanHz, 1);
    QCOMPARE(scale.gridLayout().majorSpacingHz, threshold.atBoundary);

    scale.setFftBinWidthHz(std::nextafter(
      threshold.spanHz, std::numeric_limits<float>::infinity()));
    QCOMPARE(scale.gridLayout().majorSpacingHz, threshold.aboveBoundary);
  }
}

void TestWaterfallScale::gridLayoutPreservesAlignedLabelsAndCounts ()
{
  auto const grid = scaleWith(1.0, 1000, 200).gridLayout();

  QCOMPARE(grid.majorSpacingHz, 100);
  QCOMPARE(grid.pixelsPerDivision, 100.0);
  QCOMPARE(grid.overlayDivisionCount, 11);
  QCOMPARE(grid.scaleDivisionCount, 10);
  QCOMPARE(grid.firstMajorDivisionOffset, 0.0);
  QCOMPARE(grid.verticalGridOffsetPixels, 0);
  QCOMPARE(grid.minorDivisionCount, 5);
  QCOMPARE(grid.labels.size(), 11);
  QCOMPARE(grid.labels[0], QStringLiteral("200"));
  QCOMPARE(grid.labels[1], QStringLiteral("300"));
  QCOMPARE(grid.labels[10], QStringLiteral("1200"));
}

void TestWaterfallScale::gridLayoutPreservesNonAlignedLabelOrigin ()
{
  auto const grid = scaleWith(1.0, 1000, 225).gridLayout();

  QCOMPARE(grid.majorSpacingHz, 100);
  QCOMPARE(grid.firstMajorDivisionOffset, 0.75);
  QCOMPARE(grid.verticalGridOffsetPixels, 25);
  QCOMPARE(grid.labels[0], QStringLiteral("300"));
  QCOMPARE(grid.labels[1], QStringLiteral("400"));
  QCOMPARE(grid.labels.last(), QStringLiteral("1300"));
}

void TestWaterfallScale::divisionCountsIgnoreTinyFloatingPointOvershoot ()
{
  auto scale = scaleWith(3000.025, 1);
  QCOMPARE(scale.gridLayout().majorSpacingHz, 500);
  QCOMPARE(scale.gridLayout().scaleDivisionCount, 6);
  QCOMPARE(scale.gridLayout().overlayDivisionCount, 7);

  scale.setFftBinWidthHz(3000.1);
  QCOMPARE(scale.gridLayout().scaleDivisionCount, 7);
  QCOMPARE(scale.gridLayout().overlayDivisionCount, 8);
}

void TestWaterfallScale::majorTickPositionsUseFullPrecision ()
{
  WaterfallScale scale;
  scale.setWidth(1181);
  scale.setStartHz(4349);
  scale.setBinsPerPixel(213);
  scale.setFftBinWidthHz(1500.0 / 12288.0);
  auto const grid = scale.gridLayout();

  QCOMPARE(grid.majorSpacingHz, 500);
  QCOMPARE(grid.firstMajorDivisionOffset, 151.0 / 500.0);
  QCOMPARE(int((grid.firstMajorDivisionOffset + 53)
               * grid.pixelsPerDivision), 1024);
}

void TestWaterfallScale::twoHundredHertzDivisionsUseFourMinorTicks ()
{
  auto const grid = scaleWith(1.5, 1000).gridLayout();

  QCOMPARE(grid.majorSpacingHz, 200);
  QCOMPARE(grid.minorDivisionCount, 4);
  QCOMPARE(grid.overlayDivisionCount, 9);
  QCOMPARE(grid.scaleDivisionCount, 8);
}

// IC8TEM-Claude (17/12, voce 463, IC8TEM: «lo voglio che si restringa anche a 3000 Hz»): pixel che servono per N Hz
void TestWaterfallScale::widthForSpanFt8ThreeAndFiveKilohertz ()
{
  double const ft8 = 1500.0 / 2048.0;   // bin della cascata in FT8 (CPlotter::setNsps)
  QCOMPARE(WaterfallScale::widthForSpanHz(3000.0, 4, ft8), 1024);
  QCOMPARE(WaterfallScale::widthForSpanHz(5000.0, 4, ft8), 1707);
  QCOMPARE(WaterfallScale::widthForSpanHz(4000.0, 4, ft8), 1366);
  QCOMPARE(WaterfallScale::widthForSpanHz(3000.0, 1, ft8), 4096);   // oltre MAX_SCREENSIZE: con 1 Bin/Pixel non si puo'
  QCOMPARE(WaterfallScale::widthForSpanHz(3000.0, 0, ft8), 4096);   // Bins/Pixel 0 vale 1, come setBinsPerPixel
  QCOMPARE(WaterfallScale::widthForSpanHz(0.0, 4, ft8), 0);
  QCOMPARE(WaterfallScale::widthForSpanHz(3000.0, 4, 0.0), 0);
  for(int bpp : {2, 3, 4, 5, 7, 10}) {
    for(double span : {3000.0, 4000.0, 5000.0}) {
      int const w = WaterfallScale::widthForSpanHz(span, bpp, ft8);
      auto scale = scaleWith(ft8, w);
      scale.setBinsPerPixel(bpp);
      QVERIFY(scale.spanHz() >= span - 0.01);           // con w pixel la scala arriva a span
      scale.setWidth(w - 1);
      QVERIFY(scale.spanHz() < span);                   // un pixel in meno non ci arriva
    }
  }
}

void TestWaterfallScale::axisLabelStaysInsideAndSkipsOverlaps ()
{
  QCOMPARE(WaterfallScale::axisLabelLeft(500, 40, 1000, -1000), 480);   // in mezzo: centrata sulla tacca
  QCOMPARE(WaterfallScale::axisLabelLeft(1024, 36, 1024, 900), 988);    // «3000» a 1024 px: spinta dentro
  QCOMPARE(WaterfallScale::axisLabelLeft(1010, 36, 1024, 900), 988);
  QCOMPARE(WaterfallScale::axisLabelLeft(1025, 36, 1024, 900), -1);     // tacca fuori dall'asse
  QCOMPARE(WaterfallScale::axisLabelLeft(-1, 36, 1024, -1000), -1);
  QCOMPARE(WaterfallScale::axisLabelLeft(10, 36, 1024, -1000), 0);      // al bordo sinistro
  QCOMPARE(WaterfallScale::axisLabelLeft(1024, 36, 1024, 990), -1);     // spostata toccherebbe la precedente
  QCOMPARE(WaterfallScale::axisLabelLeft(1024, 36, 1024, 984), 988);    // 4 px di stacco bastano
  QCOMPARE(WaterfallScale::axisLabelLeft(20, 40, 30, -1000), -1);       // scritta piu' larga dell'asse
  QCOMPARE(WaterfallScale::axisLabelLeft(20, 0, 30, -1000), -1);
}

void TestWaterfallScale::labelsKeptInsideTheWaterfall ()
{
  QCOMPARE(WaterfallScale::keepInside(100, 60, 1024), 100);
  QCOMPARE(WaterfallScale::keepInside(1000, 60, 1024), 964);   // TX vicino alla fine della scala
  QCOMPARE(WaterfallScale::keepInside(-50, 60, 1024), 0);      // RX vicino a 0 Hz
  QCOMPARE(WaterfallScale::keepInside(10, 60, 40), 0);         // piu' larga della cascata: dal bordo sinistro
}

// la stessa funzione che usa CPlotter::DrawOverlay, dalla larghezza minima della finestra Spettro (243 px) a 5000 Hz,
// con Start 0 e 200 e scritte larghe come in Arial 12 a 96 DPI (9 px a cifra) e al 125% (11 px): nessuna scritta esce
// dall'asse o tocca la vicina, ognuna copre ancora la sua tacca (frequenza calcolata a parte), a 1024 px c'e' «3000»
void TestWaterfallScale::narrowWaterfallAxisLabelsNeverCutOrOverlap ()
{
  double const ft8 = 1500.0 / 2048.0;
  for(int perDigit : {9, 11}) {
    for(int start : {0, 200}) {
      for(int width = 243; width <= 1707; ++width) {
        auto scale = scaleWith(ft8, width, start);
        scale.setBinsPerPixel(4);
        auto const grid = scale.gridLayout();
        QVector<int> widths;
        for(auto const& text : grid.labels) widths << perDigit * text.size();
        auto const lefts = WaterfallScale::axisLabelLefts(grid, widths, width);
        QCOMPARE(lefts.size(), grid.labels.size());
        int previousRight = -1000;
        int drawn = 0;
        bool has3000 = false;
        for(int i = 0; i < lefts.size(); ++i) {
          if(lefts[i] < 0) continue;
          ++drawn;
          auto const where = qPrintable(QString {"%1 px, Start %2, %3"}.arg(width).arg(start).arg(grid.labels[i]));
          QVERIFY2(lefts[i] >= 0 && lefts[i] + widths[i] <= width, where);
          QVERIFY2(lefts[i] >= previousRight + 4, where);
          int const tick = int((grid.labels[i].toInt() - start) / scale.hzPerPixel());
          QVERIFY2(tick >= lefts[i] - 1 && tick <= lefts[i] + widths[i] + 1, where);
          previousRight = lefts[i] + widths[i];
          if(grid.labels[i] == QLatin1String("3000")) has3000 = true;
        }
        QVERIFY(drawn >= 2);
        if(start == 0 && width == 1024) QVERIFY(has3000);
      }
    }
  }
}

// IC8TEM-Claude (17/12, voce 483, IU8MHG: non scendeva sotto 500 Hz; IC8TEM: «di base ... uno spettro audio che sia 0-3000hz»):
// Bins/Pixel scelti alla prima apertura per vedere circa 3000 Hz con la larghezza che ha la cascata
void TestWaterfallScale::binsPerPixelForAboutThreeKilohertz ()
{
  double const ft8 = 1500.0 / 2048.0;
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 1024, ft8), 4);   // 0-3000 Hz esatti
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 1535, ft8), 3);   // la finestra della foto di IU8MHG
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 800, ft8), 6);    // 0-3516 Hz: mai sotto 3000
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 1200, ft8), 4);   // con 3 si fermava a 2636 Hz
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 1920, ft8), 3);
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 4096, ft8), 1);   // 0-3000 Hz con 1 Bin/Pixel
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 10000, ft8), 1);  // mai sotto 1
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 0, ft8), 0);      // larghezza non nota: non si cambia
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(3000.0, 1024, 0.0), 0);
  QCOMPARE(WaterfallScale::binsPerPixelForSpanHz(0.0, 1024, ft8), 0);
  for(int w = 250; w <= 2600; w += 7) {
    int const bpp = WaterfallScale::binsPerPixelForSpanHz(3000.0, w, ft8);
    QVERIFY(bpp >= 1);
    auto scale = scaleWith(ft8, w);
    scale.setBinsPerPixel(bpp);
    QVERIFY(scale.spanHz() >= 3000.0 - 0.01);   // arriva a 3000 Hz (anche la decodifica)
    if(bpp > 1) {
      scale.setBinsPerPixel(bpp - 1);
      QVERIFY(scale.spanHz() < 3000.0);          // uno in meno non ci arriva: il piu' fitto possibile
    }
  }
}

// voce 483 (sessione generale): l'import dice da dove partiranno spettro e decodifica se il file porta StartFreq sopra 0
void TestWaterfallScale::importedSpectrumStartIsReported ()
{
  using nbm::importSpectrum::startHz;
  QCOMPARE(startHz({{"WideGraph/StartFreq", 500}}), 500);                    // il WSJT-X.ini di IU8MHG
  QCOMPARE(startHz({{"WideGraph/StartFreq", QStringLiteral (" 200 ")}}), 200); // testo letto da un .ini
  QCOMPARE(startHz({{"WideGraph/StartFreq", 0}}), 0);                        // da 0: niente avviso
  QCOMPARE(startHz({{"WideGraph/StartFreq", -100}}), 0);
  QCOMPARE(startHz({{"WideGraph/StartFreq", QStringLiteral ("abc")}}), 0);
  QCOMPARE(startHz({{"WideGraph/BinsPerPixel", 4}}), 0);                     // chiave assente
  QCOMPARE(startHz({}), 0);
}

QTEST_APPLESS_MAIN (TestWaterfallScale)

#include "test_waterfall_scale.moc"
