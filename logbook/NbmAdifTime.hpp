#ifndef NBM_ADIF_TIME_HPP_
#define NBM_ADIF_TIME_HPP_

// IC8TEM-Claude (23/12, voce 729, da WSJT-X 68f5994d8): data e ora ADIF a cifre fisse lette a mano. QDate::fromString col
// formato rifa' l'analisi del formato a ogni QSO: con un log grande era una parte grossa del caricamento. Quello che non
// e' fatto di sole cifre, o non e' una data vera, passa ancora da Qt: il risultato e' lo stesso.

#include <QDate>
#include <QString>
#include <QTime>

namespace nbm
{
  namespace adiftime
  {
    // -1 se c'e' qualcosa che non e' una cifra ASCII
    inline int digits (QString const& text)
    {
      int value {0};
      for (auto const c : text)
        {
          int const digit = int (c.unicode ()) - '0';
          if (digit < 0 || digit > 9) return -1;
          value = 10 * value + digit;
        }
      return value;
    }

    // yyyyMMdd
    inline QDate date (QString const& text)
    {
      if (text.isEmpty ()) return {};
      if (8 == text.size ())
        {
          int const v = digits (text);
          if (v >= 0)
            {
              QDate const d {v / 10000, v / 100 % 100, v % 100};
              if (d.isValid ()) return d;
            }
        }
      return QDate::fromString (text, QStringLiteral ("yyyyMMdd"));
    }

    // HHmmss
    inline QTime time (QString const& text)
    {
      if (text.isEmpty ()) return {};
      if (6 == text.size ())
        {
          int const v = digits (text);
          if (v >= 0)
            {
              QTime const t {v / 10000, v / 100 % 100, v % 100};
              if (t.isValid ()) return t;
            }
        }
      return QTime::fromString (text, QStringLiteral ("HHmmss"));
    }
  }
}

#endif
