// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_ADDRESSED_TO_ME_HPP__
#define NBM_ADDRESSED_TO_ME_HPP__

// IC8TEM-Claude (16/12, voce 442, IC8TEM: «tutti i chiamanti verso la stazione che opera devono uscire sempre in rosso!»):
// una riga e' per me se un destinatario del messaggio e' il mio nominativo, senza <>, /P e prefissi. Destinatario: il primo
// nominativo e quello dopo un «;» («K1ABC RR73; IU1TKT <KH1Z> -10», «TU; IU1TKT K1ABC ...»). Usata da tutte le finestre
// delle decodifiche.

#include <QColor>
#include <QString>
#include <QStringList>

namespace nbm
{
  // rosso di «mi chiama» in tutte le finestre delle decodifiche (testo nero)
  inline QColor toMeBackground () {return QColor {0xff, 0x66, 0x66};}

  inline QString addressBase (QString call)
  {
    call.remove ('<').remove ('>');
    QString best;
    for (auto const& p : call.trimmed ().toUpper ().split ('/'))
      if (p.size () > best.size ()) best = p;
    return best;
  }

  inline bool addressedToMe (QString const& message, QString const& myCall)
  {
    auto const me = addressBase (myCall);
    if (me.isEmpty ()) return false;
    auto const words = message.simplified ().split (' ');
    if (words.size () < 2 || words.value (0) == "CQ") return false;
    for (int i = 0; i < words.size (); ++i)
      if ((!i || words[i - 1].endsWith (';')) && addressBase (words[i]) == me) return true;
    return false;
  }
}

#endif
