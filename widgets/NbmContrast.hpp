#ifndef NBM_CONTRAST_HPP_
#define NBM_CONTRAST_HPP_
// IC8TEM-Claude (31/12, voce 864, temi ad alto contrasto): rapporto di contrasto WCAG fra due colori (1..21) e colore del
// testo che si legge su un fondo. Funzioni pure, senza widget
#include <QColor>
#include <cmath>

namespace nbm
{
  inline double relativeLuminance (QColor const& c)
  {
    auto const lin = [] (double v) {return v <= 0.03928 ? v / 12.92 : std::pow ((v + 0.055) / 1.055, 2.4);};
    return 0.2126 * lin (c.redF ()) + 0.7152 * lin (c.greenF ()) + 0.0722 * lin (c.blueF ());
  }

  inline double contrastRatio (QColor const& a, QColor const& b)
  {
    double const x = relativeLuminance (a), y = relativeLuminance (b);
    return x > y ? (x + 0.05) / (y + 0.05) : (y + 0.05) / (x + 0.05);
  }

  // il colore scelto resta se si legge (almeno 4,5); altrimenti nero o bianco, quello dei due che stacca di piu': su
  // qualunque fondo arriva sempre sopra 4,5
  inline QColor readableText (QColor const& fg, QColor const& bg)
  {
    if (fg.isValid () && contrastRatio (fg, bg) >= 4.5) return fg;
    QColor const black {0, 0, 0}, white {255, 255, 255};
    return contrastRatio (black, bg) >= contrastRatio (white, bg) ? black : white;
  }
}

#endif
