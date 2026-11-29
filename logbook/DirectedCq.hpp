// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (C11): CQ diretti (CQ EU, CQ DX, CQ POTA, CQ SOTA, CQ TEST...).
#ifndef NBM_DIRECTED_CQ_HPP
#define NBM_DIRECTED_CQ_HPP

#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include "AD1CCty.hpp"

namespace nbm
{
  // Restituisce la parola dopo CQ quando il CQ e' diretto ("EU", "DX", "POTA"...),
  // vuoto per un CQ semplice o per un messaggio che non e' un CQ.
  inline QString directedCq (QString const& message)
  {
    static QRegularExpression const re {"(?:^|\\s)CQ[ _]([A-Z]{1,4})\\s+[A-Z0-9/<>.]+"};
    auto const m = re.match (message.toUpper ());
    if (!m.hasMatch ()) return {};
    return m.captured (1);   // i nominativi hanno sempre una cifra: qui solo parole
  }

  // Categoria per l'etichetta: continente, DX, attivita' (POTA/SOTA/WWFF/IOTA), contest
  inline bool isActivityCq (QString const& w)
  {
    static QStringList const act {"POTA", "SOTA", "WWFF", "IOTA", "BOTA", "LOTA", "COTA", "MOTA"};
    return act.contains (w);
  }

  inline bool isContestCq (QString const& w)
  {
    static QStringList const c {"TEST", "FD", "RU", "WW", "BU", "ARRL", "WPX"};
    return c.contains (w);
  }

  // Il CQ e' per me? CQ <continente> solo dal continente indicato, CQ DX solo da un
  // continente diverso da quello di chi chiama. Le altre parole (POTA, TEST, ...) sono per tutti.
  inline bool cqIsForMe (QString const& w, AD1CCty::Continent mine, AD1CCty::Continent theirs)
  {
    if (w.isEmpty () || mine == AD1CCty::Continent::UN) return true;
    if (w == "DX") return theirs == AD1CCty::Continent::UN || theirs != mine;
    static QStringList const conts {"AF", "AN", "AS", "EU", "NA", "OC", "SA"};
    if (conts.contains (w)) return AD1CCty::continent (w) == mine;
    return true;
  }
}

#endif
