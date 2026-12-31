// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 819, IC8TEM: «dato che si rimodella la GUI, i bottoni si restringono nello spazio se la GUI si
// rimpicciolisce»): prima il minimo di un pulsante era la scritta intera coi suoi margini, e quando lo spazio finiva il
// pulsante usciva o copriva il vicino. Ora fra la misura piena e il minimo si stringono prima i margini, poi il carattere,
// mai sotto 8 punti: la scritta resta sempre intera, senza sigle da tradurre.
//
// La misura chiesta al layout (sizeHint) resta quella piena: il disegno piu' piccolo non fa ricalcolare niente, e con piu'
// spazio il pulsante torna da solo com'era.
#ifndef NBM_SHRINK_BUTTON_HPP
#define NBM_SHRINK_BUTTON_HPP

#include <algorithm>

#include <QEvent>
#include <QFontInfo>
#include <QFontMetrics>
#include <QPainter>
#include <QPushButton>
#include <QStyle>
#include <QStringList>
#include <QStyleOptionButton>
#include <QVariant>

namespace nbm
{
  namespace shrink
  {
    constexpr double kMinPt = 8;   // carattere minimo leggibile
    constexpr int kSide = 3;       // px fra scritta e bordo quando il pulsante e' stretto

    inline double pointSize (QFont const& f)
    {
      return f.pointSizeF () > 0 ? f.pointSizeF () : QFontInfo {f}.pointSizeF ();
    }

    // larghezza della scritta in grassetto (il pulsante acceso lo diventa) col carattere f
    inline int textWidth (QFont f, QString text)
    {
      f.setBold (true);
      text.replace (QLatin1String ("&&"), QLatin1String ("\x01")).remove (QLatin1Char ('&')).replace (QLatin1Char ('\x01'), QLatin1Char ('&'));
      return QFontMetrics {f}.horizontalAdvance (text);
    }

    // di quanto si puo' rimpicciolire il disegno di un carattere da pt punti
    inline double minScale (double pt) {return pt > kMinPt ? kMinPt / pt : 1.;}

    // Un pulsante che cambia scritta ha le altre nella proprieta' nbmShrinkAlso (QStringList): vale la piu' larga.
    // pt > 0: carattere che il foglio di stile dara' al pulsante (alla costruzione non c'e' ancora)
    inline int minWidth (QPushButton const * b, QString const& text, double pt = 0)
    {
      QFont f = b->font ();
      if (pt > 0) f.setPointSizeF (pt);
      int w = textWidth (f, text);
      for (auto const& also : b->property ("nbmShrinkAlso").toStringList ()) w = std::max (w, textWidth (f, also));
      return int (w * minScale (pointSize (f)) + .999) + 2 * kSide;
    }

    class Painter final : public QObject
    {
    public:
      explicit Painter (QPushButton * b) : QObject {b} {b->installEventFilter (this);}

      bool eventFilter (QObject * o, QEvent * e) override
      {
        if (e->type () != QEvent::Paint) return false;
        auto * b = static_cast<QPushButton *> (o);
        if (b->text ().isEmpty () || !b->icon ().isNull () || b->menu ()) return false;
        int const text = textWidth (b->font (), b->text ()), room = b->width () - 2 * kSide;
        // IC8TEM-Claude (31/12, foto della 1.18): acceso, il tema passa la scritta in grassetto ma la misura chiesta resta
        // quella del carattere normale: «Monitor» verde era tagliato dai margini anche nel pulsante a misura piena
        int const bold = b->isChecked () ? std::max (0, text - QFontMetrics {b->font ()}.horizontalAdvance (b->text ().remove (QLatin1Char ('&')))) : 0;
        if (b->width () >= b->sizeHint ().width () + bold) return false;
        if (text <= 0 || room <= 0) return false;
        struct Access : QPushButton {using QPushButton::initStyleOption;};   // protetta in Qt 5
        void (QPushButton::* const init) (QStyleOptionButton *) const = &Access::initStyleOption;
        QStyleOptionButton opt;
        (b->*init) (&opt);
        QPainter p {b};
        b->style ()->drawControl (QStyle::CE_PushButtonBevel, &opt, &p, b);
        if (opt.state & QStyle::State_HasFocus)
          {
            QStyleOptionFocusRect focus;
            focus.QStyleOption::operator= (opt);
            focus.rect = b->style ()->subElementRect (QStyle::SE_PushButtonFocusRect, &opt, b);
            b->style ()->drawPrimitive (QStyle::PE_FrameFocusRect, &focus, &p, b);
          }
        double const s = std::max (minScale (pointSize (b->font ())), std::min (1., double (room) / text));
        // la scritta la disegna lo stile (colori di acceso, spento, disabilitato), in uno spazio che poi si rimpicciolisce
        int const w = int (b->width () / s) + 1, h = int (b->height () / s) + 1;
        p.translate (b->width () / 2., b->height () / 2.);
        p.scale (s, s);
        opt.rect = QRect {-w / 2, -h / 2, w, h};
        b->style ()->drawControl (QStyle::CE_PushButtonLabel, &opt, &p, b);
        return true;
      }
    };

    // il pulsante si stringe; si puo' richiamare quando cambiano scritta o carattere (rifa' solo il minimo)
    inline void install (QPushButton * b, QString const& text, double pt = 0)
    {
      if (!b) return;
      if (!b->property ("nbmShrink").toBool ())
        {
          b->setProperty ("nbmShrink", true);
          new Painter {b};
        }
      int const w = std::min (minWidth (b, text, pt), b->maximumWidth ());
      if (b->minimumWidth () != w) b->setMinimumWidth (w);
    }
    inline void install (QPushButton * b) {if (b) install (b, b->text ());}
  }
}

#endif
