// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (30/12, voce 858, IC8TEM: «revisionare gli stati usa nel log esistente»: «Solo quelli senza stato», «Solo
// CALL3», «Comando nel menu»): riempie il campo STATE vuoto dei QSO con stazioni USA. Uno stato gia' scritto non si tocca mai.
// Parte pura, provata da test_nbm_us_state
#pragma once

#include <functional>

#include "NbmLogBook.hpp"

namespace nbm
{
  namespace logbook
  {
    struct StateFill
    {
      int filled {0};      // stato trovato
      int unsure {0};      // stazione USA, ma il quadrato e' in piu' stati e CALL3 non basta
      int noGrid {0};      // stazione USA senza locatore nel QSO
      QStringList records; // il log con gli stati nuovi, stesso ordine
      QStringList sample;  // i primi «W8ABC EN91 → OH», per la domanda
    };

    // isUsa: la stazione sta nei 50 stati o in DC; stateOf: stato sicuro («OH») oppure vuoto
    inline StateFill fillUsStates (QStringList const& records, std::function<bool (QString const& call)> const& isUsa
                                   , std::function<QString (QString const& call, QString const& grid)> const& stateOf)
    {
      StateFill out;
      out.records = records;
      for (auto& rec : out.records)
        {
          if (!field (rec, QStringLiteral ("STATE")).trimmed ().isEmpty ()) continue;
          auto const call = field (rec, QStringLiteral ("CALL")).trimmed ().toUpper ();
          if (call.isEmpty ()) continue;
          auto const dxcc = field (rec, QStringLiteral ("DXCC")).trimmed ();
          if (!dxcc.isEmpty () && dxcc.toInt () != 291 && dxcc.toInt () != 110 && dxcc.toInt () != 6) continue;   // il log dice altrove
          if (!isUsa (call)) continue;
          auto const grid = field (rec, QStringLiteral ("GRIDSQUARE")).trimmed ().toUpper ();
          if (grid.size () < 4) {++out.noGrid; continue;}
          auto const state = stateOf (call, grid);
          if (state.isEmpty ()) {++out.unsure; continue;}
          rec = setField (rec, QStringLiteral ("STATE"), state);
          ++out.filled;
          if (out.sample.size () < 8) out.sample << call + QLatin1Char (' ') + grid + QStringLiteral (" → ") + state;
        }
      return out;
    }
  }
}
