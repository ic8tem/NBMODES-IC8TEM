#ifndef WATERFALL_SCALE_HPP_
#define WATERFALL_SCALE_HPP_

#include <algorithm>
#include <cmath>

#include <QString>
#include <QVector>

class WaterfallScale
{
public:
  struct GridLayout
  {
    int majorSpacingHz;
    double pixelsPerDivision;
    int overlayDivisionCount;
    int scaleDivisionCount;
    double firstMajorDivisionOffset;
    int verticalGridOffsetPixels;
    int minorDivisionCount;
    QVector<QString> labels;
  };

  int width() const { return m_width; }
  void setWidth(int width) { m_width = std::max(0, width); }

  int startHz() const { return m_startHz; }
  void setStartHz(int startHz) { m_startHz = startHz; }

  int binsPerPixel() const { return m_binsPerPixel; }
  void setBinsPerPixel(int binsPerPixel)
  {
    m_binsPerPixel = std::max(1, binsPerPixel);
  }

  double fftBinWidthHz() const { return m_fftBinWidthHz; }
  void setFftBinWidthHz(double fftBinWidthHz)
  {
    m_fftBinWidthHz = fftBinWidthHz;
  }

  double hzPerPixel() const
  {
    return m_binsPerPixel * m_fftBinWidthHz;
  }

  float spanHz() const
  {
    return float(m_width * hzPerPixel());
  }

  // IC8TEM-Claude (23/12, voce 726, da WSJT-X eaef134b2): senza taglio ai bordi, per chi deve sapere che e' fuori
  double unclampedXFromFreqHz(double frequencyHz) const
  {
    if(!(spanHz() > 0.0f)) return 0.0;
    return (frequencyHz - m_startHz) / hzPerPixel();
  }

  int xFromFreqHz(float frequencyHz) const
  {
    auto const span = spanHz();
    if(!(span > 0.0f)) return 0;

    int x = int(m_width * (frequencyHz - m_startHz) / span + 0.5);
    if(x < 0) return 0;
    if(x > m_width) return m_width;
    return x;
  }

  float freqHzFromX(int x) const
  {
    return float(m_startHz + x * m_binsPerPixel * m_fftBinWidthHz);
  }

  int maxFreqHz() const
  {
    return freqHzFromX(xFromFreqHz(5000.0f));
  }

  // IC8TEM-Claude (17/12, voce 463, IC8TEM: «lo voglio che si restringa anche a 3000 Hz»): pixel di cascata che
  // servono per vedere spanHz con questi Bins/Pixel (FT8, 4 Bins/Pixel: 3000 Hz = 1024 px, 5000 Hz = 1707 px)
  static int widthForSpanHz(double spanHz, int binsPerPixel, double fftBinWidthHz)
  {
    double const hzPerPx = std::max(1, binsPerPixel) * fftBinWidthHz;
    if(!(spanHz > 0.0) || !(hzPerPx > 0.0)) return 0;
    return int(std::ceil(spanHz / hzPerPx - 0.0001));
  }

  // IC8TEM-Claude (17/12, voce 483, IU8MHG Gianni non scendeva sotto 500 Hz; IC8TEM: «dobbiamo avere di base la partenza di
  // uno spettro audio che sia 0-3000hz»): i Bins/Pixel piu' fitti (interi, almeno 1) con cui widthPx pixel arrivano
  // ALMENO a spanHz (il limite alto della decodifica e' il bordo destro della cascata se va oltre 4000 Hz: voce 483
  // seguito, widgets/NbmDecodeBand.hpp), quindi mai sotto (revisione: arrotondando al piu' vicino con 1200 px si fermava a 2636 Hz). FT8: 1024 px -> 4 (0-3000 Hz),
  // 1535 px -> 3 (0-3373 Hz), 800 px -> 6 (0-3516 Hz). 0 se larghezza o risoluzione non sono note: chi chiama non cambia
  static int binsPerPixelForSpanHz(double spanHz, int widthPx, double fftBinWidthHz)
  {
    if(!(spanHz > 0.0) || widthPx <= 0 || !(fftBinWidthHz > 0.0)) return 0;
    return std::max(1, int(std::ceil(spanHz / (widthPx * fftBinWidthHz) - 0.0001)));
  }

  // IC8TEM-Claude (17/12, voce 463, IC8TEM: «lo voglio che si restringa anche a 3000 Hz»): con la cascata stretta
  // l'ultima scritta dell'asse usciva a meta' dal bordo destro («30» invece di «3000» a 1024 px). Bordo sinistro
  // della scritta larga textWidth centrata sulla tacca centreX, tenuta dentro [0, areaWidth]; -1 (non si scrive) se
  // la tacca e' fuori dall'asse o se, spostata, toccherebbe la scritta prima, che finisce a previousRight
  static int axisLabelLeft(int centreX, int textWidth, int areaWidth, int previousRight)
  {
    if(textWidth <= 0 || areaWidth < textWidth) return -1;
    if(centreX < 0 || centreX > areaWidth) return -1;
    int const left = keepInside(centreX - textWidth / 2, textWidth, areaWidth);
    if(left < previousRight + 4) return -1;
    return left;
  }

  // voce 463: tutte le scritte dell'asse come le disegna CPlotter::DrawOverlay (textWidths[i] = larghezza di
  // labels[i]): bordo sinistro di ognuna, -1 per quelle che non si scrivono (prime 70 px, fuori asse, accavallate)
  static QVector<int> axisLabelLefts(GridLayout const& grid, QVector<int> const& textWidths, int areaWidth)
  {
    QVector<int> lefts(grid.scaleDivisionCount + 1, -1);
    int previousRight = -1000;
    for(int i = 0; i <= grid.scaleDivisionCount && i < textWidths.size(); ++i) {
      int const x = int((grid.firstMajorDivisionOffset + i) * grid.pixelsPerDivision
                        - grid.pixelsPerDivision / 2);
      int const centre = int(x + grid.pixelsPerDivision / 2);
      if(centre <= 70) continue;
      int const left = axisLabelLeft(centre, textWidths[i], areaWidth, previousRight);
      if(left < 0) continue;
      lefts[i] = left;
      previousRight = left + textWidths[i];
    }
    return lefts;
  }

  // voce 463: bordo sinistro di un'etichetta larga width (RX, TX, FTOL) spinta dentro la cascata larga areaWidth,
  // cosi' con la finestra stretta non si taglia al bordo
  static int keepInside(int left, int width, int areaWidth)
  {
    return std::max(0, std::min(left, areaWidth - width));
  }

  GridLayout gridLayout() const
  {
    auto const span = spanHz();
    int majorSpacingHz = 10;
    if(span > 100) majorSpacingHz = 20;
    if(span > 250) majorSpacingHz = 50;
    if(span > 500) majorSpacingHz = 100;
    if(span > 1000) majorSpacingHz = 200;
    if(span > 2500) majorSpacingHz = 500;

    double const pixelsPerDivision = majorSpacingHz / hzPerPixel();
    int const scaleDivisionCount = divisionCount(
      m_width * hzPerPixel() / majorSpacingHz);
    int const overlayDivisionCount = scaleDivisionCount + 1;

    double startDivision = double(m_startHz) / majorSpacingHz;
    startDivision -= int(startDivision);
    int const verticalGridOffsetPixels =
      startDivision * pixelsPerDivision + 0.5;

    int labelFrequency =
      (m_startHz + majorSpacingHz - 1) / majorSpacingHz;
    labelFrequency *= majorSpacingHz;
    double const firstMajorDivisionOffset =
      double(labelFrequency - m_startHz) / majorSpacingHz;

    QVector<QString> labels(scaleDivisionCount + 1);
    for(int i = 0; i <= scaleDivisionCount; ++i) {
      labels[i].setNum(labelFrequency);
      labelFrequency += majorSpacingHz;
    }

    return {majorSpacingHz,
            pixelsPerDivision,
            overlayDivisionCount,
            scaleDivisionCount,
            firstMajorDivisionOffset,
            verticalGridOffsetPixels,
            majorSpacingHz == 200 ? 4 : 5,
            labels};
  }

private:
  static int divisionCount(double divisions)
  {
    constexpr double tolerance = 0.0001;
    return int(std::ceil(divisions - tolerance));
  }

  int m_width {0};
  int m_startHz {0};
  int m_binsPerPixel {1};
  double m_fftBinWidthHz {1500.0 / 2048.0};
};

#endif
