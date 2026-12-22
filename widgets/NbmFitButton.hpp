// -*- Mode: C++ -*-
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_FIT_BUTTON_HPP_
#define NBM_FIT_BUTTON_HPP_

#include <QEvent>
#include <QPushButton>
#include <QResizeEvent>
#include <QStringList>

namespace nbm
{
// IC8TEM-Claude (22/12, voce 655, Felipe CE3SX: «Clear dx ? Only with esc keyboard? Need a button for that please»; IC8TEM:
// «tutto deve essere visibile in tutte le gui»): pulsante che scrive il nome intero dove c'e' posto e una forma piu' corta dove
// non c'e', senza tagliarla. Chiede sempre le stesse misure (nome intero, minimo la forma piu' corta) e sceglie la scritta dalla
// larghezza che ha avuto: cambiando la scritta il layout non si muove
class FitButton final
  : public QPushButton
{
public:
  // forms: dalla piu' lunga alla piu' corta; la prima e' il nome del pulsante
  FitButton (QStringList const& forms, QWidget * parent)
    : QPushButton {forms.first (), parent}
    , forms_ {forms}
  {
    setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
    setAccessibleName (forms.first ());
  }

  // mai dentro il chiamante: GCC 16 porterebbe forms_ nei sizeHint () dei QPushButton normali (vedi NbmWaitButton.hpp)
  Q_NEVER_INLINE QSize sizeHint () const override {return {widthFor (forms_.first ()), QPushButton::sizeHint ().height ()};}
  Q_NEVER_INLINE QSize minimumSizeHint () const override {return {widthFor (forms_.last ()), QPushButton::sizeHint ().height ()};}

  // bordo e margine ai due lati (1 + 5 px, nel foglio di stile QPushButton#nbmClearDx) piu' un punto d'aria
  int widthFor (QString const& text) const
  {
    ensurePolished ();
    return fontMetrics ().horizontalAdvance (text) + 14;
  }

protected:
  void resizeEvent (QResizeEvent * e) override
  {
    QPushButton::resizeEvent (e);
    fit ();
  }
  void changeEvent (QEvent * e) override
  {
    QPushButton::changeEvent (e);
    if (e->type () != QEvent::FontChange && e->type () != QEvent::StyleChange) return;
    updateGeometry ();
    fit ();
  }

private:
  void fit ()
  {
    auto best = forms_.last ();
    for (auto const& t : forms_)
      if (widthFor (t) <= width ())
        {
          best = t;
          break;
        }
    if (text () != best) setText (best);
  }

  QStringList const forms_;
};
}

#endif
