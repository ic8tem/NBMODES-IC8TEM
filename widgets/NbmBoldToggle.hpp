// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, IZ7NLJ: schermata della 1.9.0 in MSK144 a 1280 px, vista MSHV; IC8TEM: «iz7nlj problemi
// grafica»): il pulsante verde «Tempo reale» del display MS si leggeva «empo reale», tagliato ai due lati.
// Il tema (NbmTheme.cpp, «QWidget#nbmPingDisplay QPushButton:checked») mette in grassetto i pulsanti premuti, ma
// QPushButton misura la scritta col carattere normale e non rifa' la misura quando cambia lo stato: premuto, il testo
// in grassetto e' piu' largo del pulsante. Con il carattere di serie di Windows (Segoe UI 9, MS Shell Dlg 2) mancano
// 5-11 px; con Inter 9,75 (le nostre prove) entrava per caso.
// Questo pulsante chiede sempre la larghezza del testo in grassetto: premuto o no ha la stessa misura (niente salti
// della riga quando lo si accende) e la scritta entra intera. Serve solo dove lo stile cambia il peso nello stato
// :checked; il resto (segnali, stile, colori) e' quello di QPushButton.
#pragma once

#include <algorithm>
#include <QChar>
#include <QFont>
#include <QFontMetrics>
#include <QPushButton>
#include <QSize>
#include <QString>

namespace nbm
{
  // pixel in piu' che servono al testo in grassetto rispetto a quello normale (0 se non serve niente). Il tema usa il
  // peso 600 (DemiBold); con alcuni caratteri di Windows (MS Shell Dlg 2, Tahoma) il DemiBold e' piu' largo del Bold
  // (revisione 11/12: «Tempo reale» in Tahoma 9 normale 67, DemiBold 78, Bold 74 px): si prende il piu' largo dei due
  inline int boldExtraWidth (QFont const& font, QString const& text)
  {
    QString t {text};
    t.replace (QStringLiteral ("&&"), QString {QChar {0x01}}).remove (QLatin1Char ('&')).replace (QChar {0x01}, QLatin1Char ('&'));   // «&» acceleratore non si vede, «&&» si' (una)
    int const normal = QFontMetrics {font}.horizontalAdvance (t);
    int widest = normal;
    for (auto const weight : {QFont::DemiBold, QFont::Bold})
      {
        QFont f {font};
        f.setWeight (weight);
        widest = std::max (widest, QFontMetrics {f}.horizontalAdvance (t));
      }
    return widest - normal;
  }

  class BoldToggle : public QPushButton
  {
  public:
    explicit BoldToggle (QString const& text, QWidget * parent = nullptr) : QPushButton {text, parent} {}

    QSize sizeHint () const override
    {
      QSize s = QPushButton::sizeHint ();
      s.rwidth () += boldExtraWidth (font (), text ());
      return s;
    }

    // come QPushButton (minimo = misura voluta), ma con la misura in grassetto
    QSize minimumSizeHint () const override {return sizeHint ();}
  };
}
