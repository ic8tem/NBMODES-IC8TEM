// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 819): riga di comandi che non si copre mai. Finche' i minimi ci stanno i pezzi si stringono sulla
// stessa riga; quando non ci stanno piu' l'ultimo va a capo. La larghezza minima e' quella del pezzo piu' largo, non la
// somma. Le righe dipendono solo dalla larghezza: tornando alla stessa misura si torna allo stesso aspetto.
#ifndef NBM_WRAP_ROW_HPP
#define NBM_WRAP_ROW_HPP

#include <algorithm>

#include <QLayout>
#include <QPointer>
#include <QStyle>
#include <QTimer>
#include <QVector>
#include <QWidget>

namespace nbm
{
  // quanti pezzi per riga (min: larghezze minime, gap: spazio fra i pezzi)
  inline QVector<int> wrapRows (QVector<int> const& min, int gap, int width)
  {
    QVector<int> rows;
    int used = 0;
    for (int const m : min)
      {
        if (rows.isEmpty () || used + gap + m > width) {rows << 1; used = m;}
        else {++rows.last (); used += gap + m;}
      }
    return rows;
  }

  // larghezze dei pezzi di una riga: quella voluta se ci sta, se no tutti cedono in proporzione a quanto possono
  inline QVector<int> wrapWidths (QVector<int> const& min, QVector<int> const& hint, int gap, int width)
  {
    int const room = width - gap * std::max (0, min.size () - 1);
    int want = 0, give = 0;
    for (int i = 0; i < min.size (); ++i) {want += hint[i]; give += hint[i] - min[i];}
    QVector<int> out = hint;
    int over = want - room, left = give;
    for (int i = 0; i < min.size () && over > 0 && left > 0; ++i)
      {
        int const can = hint[i] - min[i];
        int const cut = std::min (can, int ((qint64 (over) * can + left - 1) / left));
        out[i] -= cut;
        over -= cut;
        left -= can;
      }
    return out;
  }

  class WrapRow final : public QLayout
  {
  public:
    WrapRow () {setContentsMargins (0, 0, 0, 0);}
    ~WrapRow () override {while (auto * it = takeAt (0)) delete it;}

    void addItem (QLayoutItem * it) override {items_ << it; invalidate ();}
    int count () const override {return items_.size ();}
    QLayoutItem * itemAt (int i) const override {return items_.value (i, nullptr);}
    QLayoutItem * takeAt (int i) override
    {
      if (i < 0 || i >= items_.size ()) return nullptr;
      auto * it = items_.takeAt (i);
      invalidate ();
      return it;
    }
    Qt::Orientations expandingDirections () const override {return {};}

    QSize minimumSize () const override
    {
      Row const r = shown ();
      int w = 0;
      for (int const m : r.min) w = std::max (w, m);
      return {w, heightFor (r, width_ > 0 ? width_ : QWIDGETSIZE_MAX)};
    }
    QSize sizeHint () const override
    {
      Row const r = shown ();
      int w = gap () * std::max (0, r.hint.size () - 1);
      for (int const h : r.hint) w += h;
      return {w, minimumSize ().height ()};
    }

    // voce 852: la larghezza piu' piccola che tiene le stesse righe che si avrebbero con «wide»
    int narrowestLike (int wide) const
    {
      Row const r = shown ();
      int const rows = wrapRows (r.min, gap (), wide).size ();
      int w = std::min (wide, minimumSize ().width ());
      while (w < wide && wrapRows (r.min, gap (), w).size () > rows) ++w;
      return w;
    }

    void setGeometry (QRect const& rect) override
    {
      QLayout::setGeometry (rect);
      Row const r = shown ();
      int const before = heightFor (r, width_ > 0 ? width_ : QWIDGETSIZE_MAX);
      width_ = rect.width ();
      int y = rect.y (), at = 0;
      for (int const n : wrapRows (r.min, gap (), width_))
        {
          auto const ws = wrapWidths (r.min.mid (at, n), r.hint.mid (at, n), gap (), width_);
          int h = 0;
          for (int i = 0; i < n; ++i) h = std::max (h, r.high[at + i]);
          for (int i = 0, x = rect.x (); i < n; ++i)
            {
              int const own = std::min (h, r.item[at + i]->maximumSize ().height ());
              // ebraico: da destra a sinistra
              r.item[at + i]->setGeometry (QStyle::visualRect (parentWidget () ? parentWidget ()->layoutDirection () : Qt::LeftToRight, rect,
                                                               {x, y + (h - own) / 2, ws[i], own}));
              x += ws[i] + gap ();
            }
          y += h + kRowGap;
          at += n;
        }
      // l'altezza nuova si chiede dopo, mai dentro la disposizione
      if (heightFor (r, width_) != before)
        if (auto * p = parentWidget ())
          QTimer::singleShot (0, p, [self = QPointer<WrapRow> {this}] {if (self) self->invalidateUp ();});
    }

  private:
    static constexpr int kRowGap = 2;
    struct Row {QVector<QLayoutItem *> item; QVector<int> min, hint, high;};

    int gap () const {return std::max (0, spacing ());}
    void invalidateUp ()
    {
      invalidate ();
      if (auto * p = parentWidget ())
        {
          if (p->layout ()) p->layout ()->invalidate ();
          p->updateGeometry ();
        }
    }
    Row shown () const
    {
      Row r;
      for (auto * it : items_)
        {
          if (it->isEmpty ()) continue;
          int const m = it->minimumSize ().width ();
          r.item << it;
          r.min << m;
          r.hint << std::max (m, std::min (it->sizeHint ().width (), it->maximumSize ().width ()));
          r.high << std::max (it->minimumSize ().height (), std::min (it->sizeHint ().height (), it->maximumSize ().height ()));
        }
      return r;
    }
    int heightFor (Row const& r, int width) const
    {
      int total = 0, at = 0;
      for (int const n : wrapRows (r.min, gap (), width))
        {
          int h = 0;
          for (int i = 0; i < n; ++i) h = std::max (h, r.high[at + i]);
          total += h + (at ? kRowGap : 0);
          at += n;
        }
      return total;
    }

    QVector<QLayoutItem *> items_;
    int width_ {0};
  };
}

#endif
