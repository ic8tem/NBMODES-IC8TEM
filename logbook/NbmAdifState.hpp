// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 255, IC8TEM: «da 250 a 255», JTDX 2.2.160 rc4 «State written to the log»): nel QSO con
// una stazione USA (K, KL, KH6) si scrive il campo ADIF STATE ricavato dal locatore (tabella degli stati di JTDX, la
// stessa dell'avviso «nuovo stato»). Solo se lo stato e' sicuro (due lettere: niente «KS-MO» di un quadrato a cavallo,
// niente «**») e se il record non ha gia' uno STATE (es. dal contest RTTY Roundup).
#pragma once

#include <QByteArray>
#include <QRegularExpression>
#include <QString>

namespace nbm
{
  // IC8TEM-Claude (28/12, voce 804, IZ8ESX): la stessa regola serve alla Caccia W&P+. Stato sicuro di una stazione USA
  // (K, KL, KH6: Alaska e Hawaii sono stati come gli altri), oppure vuoto se non e' USA o se il quadrato e' a cavallo
  inline QString sureUsState (QString const& primaryPrefix, QString const& state)
  {
    if (primaryPrefix != QLatin1String ("K") && primaryPrefix != QLatin1String ("KL")
        && primaryPrefix != QLatin1String ("KH6"))
      return {};
    static QRegularExpression const twoLetters {"^[A-Z]{2}$"};
    return twoLetters.match (state).hasMatch () ? state : QString {};
  }

  inline QByteArray adifWithUsState (QByteArray record, QString const& primaryPrefix, QString const& state)
  {
    if (record.toLower ().contains ("<state:")) return record;
    if (sureUsState (primaryPrefix, state).isEmpty ()) return record;
    if (!record.isEmpty ()) record += ' ';
    record += "<state:2>" + state.toLatin1 ();
    return record;
  }
}
