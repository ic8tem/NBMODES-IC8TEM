// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: layout che va a capo quando la finestra e' stretta (fascia dei modi, delle bande,
// pulsanti grandi della scheda QSO): niente pulsanti tagliati o sovrapposti nelle finestre piccole.
// Stessi metodi di QHBoxLayout usati nel programma: addWidget, insertWidget, addSpacing, addStretch
// (uno spazio nullo, per non cambiare gli indici), indexOf. Le righe sono centrate in verticale.
#ifndef NBM_FLOW_LAYOUT_HPP
#define NBM_FLOW_LAYOUT_HPP

#include <QLayout>
#include <QSpacerItem>
#include <QWidget>
#include <algorithm>

namespace nbm
{
  class FlowLayout final : public QLayout
  {
  public:
    explicit FlowLayout (QWidget * parent = nullptr, int hSpacing = 6, int vSpacing = 6)
      : QLayout {parent}, h_ {hSpacing}, v_ {vSpacing} {}
    ~FlowLayout () override {while (auto * it = takeAt (0)) delete it;}

    void addItem (QLayoutItem * item) override {items_.append (item);}
    void insertWidget (int index, QWidget * w)
    {
      addChildWidget (w);
      items_.insert (std::max (0, std::min (index, int (items_.size ()))), new QWidgetItem {w});
      invalidate ();
    }
    void addSpacing (int size) {addItem (new QSpacerItem {size, 0, QSizePolicy::Fixed, QSizePolicy::Minimum}); invalidate ();}
    void addStretch (int = 0) {addItem (new QSpacerItem {0, 0, QSizePolicy::Fixed, QSizePolicy::Minimum}); invalidate ();}
    int count () const override {return items_.size ();}
    QLayoutItem * itemAt (int i) const override {return items_.value (i);}
    QLayoutItem * takeAt (int i) override {return i >= 0 && i < items_.size () ? items_.takeAt (i) : nullptr;}
    Qt::Orientations expandingDirections () const override {return {};}
    bool hasHeightForWidth () const override {return true;}
    int heightForWidth (int width) const override {return doLayout (QRect {0, 0, width, 0}, true);}
    void setGeometry (QRect const& r) override {QLayout::setGeometry (r); doLayout (r, false);}
    QSize sizeHint () const override
    {
      // larghezza preferita: tutto su una riga
      int w = 0, hmax = 0;
      for (auto * it : items_)
        {
          if (it->isEmpty () && !it->spacerItem ()) continue;
          w += it->sizeHint ().width () + h_;
          hmax = std::max (hmax, it->sizeHint ().height ());
        }
      auto const m = contentsMargins ();
      return {w + m.left () + m.right (), hmax + m.top () + m.bottom ()};
    }
    QSize minimumSize () const override
    {
      QSize s;
      for (auto * it : items_)
        if (!it->isEmpty ()) s = s.expandedTo (it->minimumSize ());
      auto const m = contentsMargins ();
      return s + QSize {m.left () + m.right (), m.top () + m.bottom ()};
    }

  private:
    int doLayout (QRect const& rect, bool testOnly) const
    {
      auto const m = contentsMargins ();
      QRect const area = rect.adjusted (m.left (), m.top (), -m.right (), -m.bottom ());
      int x = area.x (), y = area.y ();
      QList<QLayoutItem *> line;
      int lineH = 0;
      auto flush = [&] {
          if (!testOnly)
            {
              int lx = area.x ();
              for (auto * it : line)
                {
                  auto const s = it->sizeHint ();
                  it->setGeometry (QRect {QPoint {lx, y + (lineH - s.height ()) / 2}, s});
                  lx += s.width () + h_;
                }
            }
          line.clear ();
        };
      for (auto * it : items_)
        {
          if (it->isEmpty () && !it->spacerItem ()) continue;
          auto const s = it->sizeHint ();
          if (x + s.width () > area.right () + 1 && !line.isEmpty ())
            {
              flush ();
              y += lineH + v_;
              x = area.x ();
              lineH = 0;
            }
          line << it;
          x += s.width () + h_;
          lineH = std::max (lineH, s.height ());
        }
      flush ();
      return y + lineH - rect.y () + m.bottom ();
    }

    QList<QLayoutItem *> items_;
    int h_, v_;
  };
}

#endif
