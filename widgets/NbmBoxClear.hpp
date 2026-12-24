// -*- Mode: C++ -*-
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_BOX_CLEAR_HPP_
#define NBM_BOX_CLEAR_HPP_

#include <algorithm>

#include <QAbstractButton>
#include <QEvent>
#include <QLineEdit>
#include <QPainter>
#include <QRegularExpression>
#include <QString>

#include "Radio.hpp"

namespace nbm
{
// IC8TEM-Claude (24/12, voce 767, IC8TEM: «in tutte le gui serve un pulsante di cancella il call dalla casella preposta»): la «×»
// dentro la casella, a destra, in ogni vista. Quello della voce 655 stava sopra il locatore e, stretto, diceva «× DX»: DK5EW ce
// l'aveva davanti e non l'ha riconosciuto. Va con la casella quando la vista la sposta, le toglie il suo posto dal testo (il
// nominativo non ci finisce mai sotto) e non prende un pixel alle altre scritte. Colori suoi: si vede in ogni tema, anche con la
// casella colorata
class BoxClear final
  : public QAbstractButton
{
public:
  static constexpr int side = 15;   // px, piu' bassa se lo e' la casella
  static constexpr int gap = 3;     // fra la «×» e il bordo, e fra il testo e la «×»

  explicit BoxClear (QLineEdit * box)
    : QAbstractButton {box}
  {
    setFocusPolicy (Qt::NoFocus);   // si sta scrivendo nella casella: il cursore resta li' (dalla tastiera c'e' F4)
    setCursor (Qt::ArrowCursor);
    box->installEventFilter (this);
    auto m = box->textMargins ();
    m.setRight (m.right () + room ());
    box->setTextMargins (m);
    place ();
  }

  // posto in piu' che serve alla casella
  static constexpr int room () {return side + gap;}

  QSize sizeHint () const override {return {side, side};}

protected:
  bool eventFilter (QObject * o, QEvent * e) override
  {
    if (e->type () == QEvent::Resize || e->type () == QEvent::Show) place ();
    return QAbstractButton::eventFilter (o, e);
  }
  bool event (QEvent * e) override
  {
    if (e->type () == QEvent::Enter || e->type () == QEvent::Leave) update ();
    return QAbstractButton::event (e);
  }
  void paintEvent (QPaintEvent *) override
  {
    QPainter p {this};
    p.setRenderHint (QPainter::Antialiasing);
    p.setPen (Qt::NoPen);
    p.setBrush (isDown () ? QColor {0x8e, 0x1b, 0x12} : underMouse () ? QColor {0xc0, 0x39, 0x2b} : QColor {0x5f, 0x6b, 0x77});
    p.drawRoundedRect (rect (), 3, 3);
    p.setPen (QPen {Qt::white, 1.8, Qt::SolidLine, Qt::RoundCap});
    qreal const d = width () * 0.3;
    QRectF const x = QRectF {rect ()}.adjusted (d, d, -d, -d);
    p.drawLine (x.topLeft (), x.bottomRight ());
    p.drawLine (x.topRight (), x.bottomLeft ());
  }

private:
  void place ()
  {
    auto const * box = parentWidget ();
    int const s = std::max (8, std::min (side, box->height () - 4));
    setGeometry (box->width () - s - gap, (box->height () - s) / 2, s, s);
  }
};

namespace box
{
  // il messaggio nomina quella stazione? («EA7ALL DK5EW 73», «<EA7ALL/P> DK5EW RR73»; non «TNX ERWIN 73»)
  inline bool callsStation (QString const& message, QString const& call)
  {
    auto const base = Radio::base_callsign (call.trimmed ().toUpper ());
    if (base.isEmpty ()) return false;
    for (auto w : message.toUpper ().split (QRegularExpression {QStringLiteral ("[\\s<>;]+")}, Qt::SkipEmptyParts))
      if (Radio::base_callsign (w) == base) return true;
    return false;
  }
}
}

#endif
