// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 105): riga sotto un campo «computer:porta» di DX cluster e KST. Si controlla
// quando l'operatore ha finito; non apre finestre e non impedisce di salvare.
// Voce 839 (29/12): spostata qui da mainwindow_nbmlayout.cpp, la usano la finestra Telnet e quella di KST.
#ifndef NBM_ADDRESS_LABEL_HPP
#define NBM_ADDRESS_LABEL_HPP

#include <QLabel>
#include <QLineEdit>

#include "../NbmAddressCheck.hpp"

namespace nbm
{
  inline QLabel * addressLabel (QWidget * parent, QLineEdit * edit, address::Field field)
  {
    auto * label = new QLabel {parent};
    label->setObjectName ("nbmAddressError");
    label->setWordWrap (true);
    label->hide ();
    auto show = [edit, label, field] {
      auto const text = address::message (address::check (edit->text (), field).problem);
      label->setText (QStringLiteral ("⚠ ") + text);
      label->setVisible (!text.isEmpty ());
      edit->setAccessibleDescription (text);
    };
    QObject::connect (edit, &QLineEdit::editingFinished, label, show);
    QObject::connect (edit, &QLineEdit::textChanged, label, [edit, label, show] {
        if (edit->hasFocus ()) label->hide ();
        else show ();   // scritto dal programma (elenco, «Aggiungi server…»)
      });
    show ();
    return label;
  }
}

#endif
