// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (30/12, voce 841, IC8TEM: «serve pure fare la valutazione del più corretto stato usa verificando dal database
// call3 e/o dall'assegnazione dei quadrati», poi «841 la devi aggiungere»). Un quadrato su quattro sta in piu' stati («OH-PA»):
// se CALL3 ha il locatore a 6 caratteri di quella stazione, nello stesso quadrato, vale il suo stato (97,8% di 3.496 nominativi
// con stato confermato LoTW; lo stato piu' esteso del quadrato ne indovina il 65%). Misure in docs/STUDIO-841-STATO-USA.md
#pragma once

#include <functional>

#include <QString>
#include <QStringList>

#include "logbook/AD1CCty.hpp"

namespace nbm
{
  // locatore di CALL3 per quel nominativo esatto (K1ABC/7 non e' K1ABC: e' altrove); lo mette la finestra principale. Solo
  // dal thread della finestra
  inline std::function<QString (QString const&)>& call3LocatorLookup ()
  {
    static std::function<QString (QString const&)> f;
    return f;
  }

  // cresce quando l'indice di CALL3 si rilegge: gli stati lavorati ricavati da li' si rifanno
  inline int& call3LocatorRevision ()
  {
    static int n {0};
    return n;
  }

  // entita' coi nominativi americani: uno di loro puo' trasmettere da uno dei 50 stati. Per tutti gli altri niente stato: un
  // canadese in FN03 non e' «New York», e STATE nel log puo' essere una provincia («PA» = Palermo)
  inline bool usStateFamily (QString const& primaryPrefix)
  {
    static QStringList const list {"K", "KL", "KH6", "KH0", "KH2", "KH8", "KP2", "KP4", "KG4"};
    return list.contains (primaryPrefix);
  }

  // 1-51 = stato, 0 = non e' uno stato USA. Un byte per voce del log invece di una stringa
  inline QStringList const& usStates ()
  {
    static QStringList const list {
      "", "AK", "AL", "AR", "AZ", "CA", "CO", "CT", "DC", "DE", "FL", "GA", "HI", "IA", "ID", "IL", "IN", "KS", "KY", "LA",
      "MA", "MD", "ME", "MI", "MN", "MO", "MS", "MT", "NC", "ND", "NE", "NH", "NJ", "NM", "NV", "NY", "OH", "OK", "OR", "PA",
      "RI", "SC", "SD", "TN", "TX", "UT", "VA", "VT", "WA", "WI", "WV", "WY"};
    return list;
  }
  constexpr quint8 usStateUnknown {255};   // stazione USA, stato non scritto e non sicuro

  inline quint8 usStateIndex (QString const& state)
  {
    int const i = state.size () == 2 ? usStates ().indexOf (state) : 0;
    return i > 0 ? quint8 (i) : quint8 (0);
  }

  // Stato di una voce del log: prima il campo STATE, poi il locatore se dice uno stato solo
  inline quint8 loggedUsState (AD1CCty const& countries, QString const& primaryPrefix, QString const& stateField, QString const& grid)
  {
    if (!usStateFamily (primaryPrefix)) return 0;
    if (auto const i = usStateIndex (stateField.trimmed ().toUpper ())) return i;
    if (auto const i = grid.size () >= 4 ? usStateIndex (countries.findState (grid.toUpper ())) : quint8 (0)) return i;
    return usStateUnknown;
  }

  // Stato di una stazione col nominativo e il locatore: «OH», «OH-PA» se resta incerto, vuoto se fuori dagli Stati Uniti.
  // Chi chiama ha gia' guardato usStateFamily
  inline QString usState (AD1CCty const& countries, QString const& call, QString const& grid)
  {
    if (grid.size () < 4) return {};
    auto const g = grid.toUpper ();
    auto const state = countries.findState (g);
    if (state.isEmpty () || state.startsWith ('*')) return {};
    if (usStateIndex (state) || !call3LocatorLookup ()) return state;
    auto const known = call3LocatorLookup () (call.toUpper ()).toUpper ();
    if (known.size () < 6 || known.left (4) != g.left (4)) return state;
    auto const exact = countries.findState (known.left (6));
    return usStateIndex (exact) ? exact : state;
  }
}
