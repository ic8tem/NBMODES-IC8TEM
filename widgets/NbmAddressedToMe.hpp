// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_ADDRESSED_TO_ME_HPP__
#define NBM_ADDRESSED_TO_ME_HPP__

// IC8TEM-Claude (16/12, voce 442, IC8TEM: «tutti i chiamanti verso la stazione che opera devono uscire sempre in rosso!»):
// una riga e' per me se un destinatario del messaggio e' il mio nominativo, senza <>, /P e prefissi. Destinatario: il primo
// nominativo e quello dopo un «;» («K1ABC RR73; IU1TKT <KH1Z> -10», «TU; IU1TKT K1ABC ...»). Usata da tutte le finestre
// delle decodifiche.

#include <QColor>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  // rosso di «mi chiama» in tutte le finestre delle decodifiche (testo nero)
  inline QColor toMeBackground () {return QColor {0xff, 0x66, 0x66};}

  inline QString addressBase (QString call)
  {
    call.remove ('<').remove ('>');
    static QRegularExpression const digit {QStringLiteral ("[0-9]")};
    QString best;
    for (auto const& p : call.trimmed ().toUpper ().split ('/'))
      // voce 702: a pari lunghezza vale la seconda parte, come Radio::base_callsign (VP2V/WE9G, CE0Y/W1AW): chi mi risponde
      // puo' scrivere solo WE9G, e la riga non diventava rossa. Senza cifre non e' un nominativo (K1A/QRP)
      if (p.size () > best.size () || (p.size () == best.size () && p.contains (digit))) best = p;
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

  // IC8TEM-Claude (22/12, voce 643): riga doppia di una DXpedition, o di MSHV con piu' stazioni insieme: in «A RR73; B <LUI>
  // -10» l'RR73 e' per A e il rapporto per B. Rende la riga del decoder col solo messaggio per me («A <LUI> RR73» o «B <LUI>
  // -10») e «?», «a7» e «(L)» nelle loro colonne; vuota se la riga non e' doppia o non e' per me. Revisione: LUI resta fra <>,
  // se no «IC8TEM EM35UARL -04» e' un testo libero e la sequenza non lo segue; «...» (non risolto) resta come arriva
  inline QString dualLineForMe (QString line, QString const& myCall)
  {
    if (!line.contains (QLatin1String (" RR73; "))) return {};
    static QRegularExpression const dual {R"((\S+) RR73; (\S+) <([^<>\s]+)>(?: +([+-]\d\d))?)"};
    auto const m = dual.match (line);
    if (!m.hasMatch ()) return {};
    auto const me = addressBase (myCall);   // di VP2V/WE9G Fox e Multi Answer scrivono WE9G (voce 702)
    auto const mine = [&] (QString const& word) {return !me.isEmpty () && addressBase (word) == me;};
    bool const closing = mine (m.captured (1));
    if (!closing && !mine (m.captured (2))) return {};
    auto const dx = m.captured (3) == QLatin1String ("...") ? m.captured (3) : '<' + m.captured (3) + '>';
    auto const text = m.captured (closing ? 1 : 2) + ' ' + dx + ' ' + (closing ? QStringLiteral ("RR73") : m.captured (4));
    return line.replace (m.capturedStart (), m.capturedLength (), text.leftJustified (m.capturedLength ()));
  }
}

#endif
