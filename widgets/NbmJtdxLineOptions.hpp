// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 465, IC8TEM: funzioni nuove scelte «Nascondi le mie TX» e «Prefisso e stato» accanto
// al paese): due opzioni delle righe che JTDX ha e NBMODES no, con le decisioni pure per le prove.
// - «Nascondi le TX interrotte» = HideTxMessages di JTDX («Hide partially transmitted messages»): se il messaggio
//   cambia entro 2 secondi dall'inizio della TX, la riga TX di prima si sostituisce invece di restare. Le proprie TX
//   del tutto si tolgono gia' con Impostazioni › «Tx messages to Rx frequency window» (Tx2QSO, importata).
// - «Prefisso accanto al paese» = countryPrefix di JTDX, ma accanto al nome come ha chiesto IC8TEM («IT9 Sicily»):
//   JTDX scrive il prefisso al posto del nome, e per quello NBMODES ha gia' «Show principal prefix instead of
//   country name». Lo stato USA (stateName) e' «Map Grid locator to U.S. State» (MapGridEntity), gia' presente.
#ifndef NBM_JTDX_LINE_OPTIONS_HPP
#define NBM_JTDX_LINE_OPTIONS_HPP

#include <QString>
#include <QStringList>

namespace nbm
{
  // impostati dalla finestra principale (menu), letti da DisplayText a ogni riga
  inline bool& hidePartialTx () {static bool on {false}; return on;}
  inline bool& prefixBesideCountry () {static bool on {false}; return on;}

  // la riga TX nuova prende il posto della precedente? Solo se la precedente e' ancora l'ultima del pannello,
  // scritta meno di 2 s fa, sulla stessa frequenza TX (le righe della Multi Answer a piu' slot e del Fox, scritte
  // insieme su frequenze diverse, restano tutte) e fuori dal modo Fox
  inline bool replacePreviousTx (bool on, qint64 msSincePrevious, bool previousIsLast, bool sameFreq, bool fox)
  {
    return on && previousIsLast && sameFreq && !fox && msSincePrevious >= 0 && msSincePrevious < 2000;
  }

  // IC8TEM-Claude (17/12, voce 465, IC8TEM su «Prefisso e stato»: «USA e Canada»): la provincia canadese dal
  // nominativo (VE3ABC -> ON, VO1 -> NL, VY2 -> PE, anche VA/CF..CK/CZ/XJ..XO e K1ABC/VE3); vuoto se non si sa
  // (VE0 in mare, prefissi non canadesi). Lo stato USA viene dal locatore (state_data.bin di JTDX, findState).
  inline QString canadaProvince (QString const& call)
  {
    static QString const letters[] {"VA", "VE", "VO", "VY", "CF", "CG", "CH", "CI", "CJ", "CK", "CZ",
                                    "XJ", "XK", "XL", "XM", "XN", "XO"};
    static char const* const byDigit[] {"", "NS", "QC", "ON", "MB", "SK", "AB", "BC", "NT", "NB"};
    for (auto const& part : call.trimmed ().toUpper ().remove ('<').remove ('>').split ('/'))
      {
        if (part.size () < 3 || !part[2].isDigit ()) continue;
        auto const lead = part.left (2);
        bool known = false;
        for (auto const& l : letters) known = known || lead == l;
        if (!known) continue;
        int const d = part[2].digitValue ();
        if (lead == QLatin1String ("VO")) return d == 1 || d == 2 ? QStringLiteral ("NL") : QString {};
        if (lead == QLatin1String ("VY"))
          return d == 0 ? QStringLiteral ("NU") : d == 1 ? QStringLiteral ("YT") : d == 2 ? QStringLiteral ("PE") : QString {};
        return QString::fromLatin1 (byDigit[d]);
      }
    return {};
  }

  // «Sicily» + «IT9» -> «IT9 Sicily»; niente doppioni quando il nome e' gia' il prefisso
  inline QString countryText (QString const& name, QString const& prefix, bool beside)
  {
    if (!beside || prefix.isEmpty () || name.isEmpty () || name.compare (prefix, Qt::CaseInsensitive) == 0) return name;
    return prefix + QLatin1Char (' ') + name;
  }
}

#endif
