// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 444, IC8TEM: «se serve inserire delle caselle di filtro con dei testi (tipo quella per alcuni
// call), non deve essere limitata a 32000 caratteri (come jtdx), ma avere lunghezza illimitata»): QLineEdit tiene al
// massimo 32767 caratteri e taglia il resto senza dirlo, sia quando si scrive o si incolla sia quando il testo salvato
// viene rimesso nella casella. Qui si toglie il limite alle caselle di testo dei filtri. Va chiamata PRIMA di mettere il
// testo nelle caselle (prima di read_settings), altrimenti il testo e' gia' tagliato.
#ifndef NBM_UNLIMITED_BOXES_HPP
#define NBM_UNLIMITED_BOXES_HPP

#include <limits>
#include <QLineEdit>
#include <QRegularExpression>
#include <QWidget>

namespace nbm
{
  // le caselle di Impostazioni: parole chiave (Blacklist/Whitelist/Pass 1-12), territori (Territory 1-4),
  // evidenzia arancio e blu. Restituisce quante caselle ha sbloccato (per la prova)
  inline int unlimitFilterBoxes (QWidget * root)
  {
    static QRegularExpression const filterBox {
      "^(Blacklist|Whitelist|Pass|Territory)[0-9]+$|^highlight_(orange|blue)_callsigns$"};
    int n = 0;
    if (!root) return n;
    for (auto * e : root->findChildren<QLineEdit *> ())
      if (filterBox.match (e->objectName ()).hasMatch ())
        {
          e->setMaxLength (std::numeric_limits<int>::max ());
          ++n;
        }
    return n;
  }
}

#endif
