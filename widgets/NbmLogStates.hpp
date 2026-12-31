// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (30/12, voce 858, IC8TEM: «revisionare gli stati usa nel log esistente»: «Solo quelli senza stato», «Solo
// CALL3», «Comando nel menu»): riempie il campo STATE vuoto dei QSO con stazioni USA. Uno stato gia' scritto non si tocca mai.
// Parte pura, provata da test_nbm_us_state
#pragma once

#include <functional>

#include <QMap>
#include <QVector>

#include <algorithm>

#include "NbmLogBook.hpp"
#include "../logbook/NbmUsState.hpp"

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

    // IC8TEM-Claude (31/12, voce 867, IC8TEM: «Solo stati USA»): i 50 stati per banda, lavorati e confermati (LoTW o cartolina).
    // DC vale Maryland, come nel WAS dell'ARRL
    struct StateTable
    {
      QStringList states;                         // 50, in ordine alfabetico
      QStringList bands;                          // quelle del log con almeno uno stato, dalla piu' lunga
      QMap<QString, QMap<QString, int>> cells;    // stato -> banda -> 1 lavorato, 2 confermato
      int unknown {0};                            // QSO con stazioni USA senza stato scritto ne' sicuro
      int at (QString const& state, QString const& band) const {return cells.value (state).value (band);}
      int any (QString const& state) const
      {
        int best = 0;
        for (int const v : cells.value (state)) best = std::max (best, v);
        return best;
      }
      // stati lavorati (level 1) o confermati (level 2) su una banda; banda vuota = su almeno una
      int count (QString const& band, int level) const
      {
        return int (std::count_if (states.cbegin (), states.cend (), [&] (QString const& s) {return (band.isEmpty () ? any (s) : at (s, band)) >= level;}));
      }
    };

    // lunghezza d'onda in mm di «20m», «70cm», «6mm»
    inline double bandLength (QString const& band)
    {
      auto const b = band.toLower ();
      int const unit = b.endsWith (QLatin1String ("mm")) || b.endsWith (QLatin1String ("cm")) ? 2 : 1;
      double const n = b.left (b.size () - unit).toDouble ();
      return n * (b.endsWith (QLatin1String ("mm")) ? 1. : b.endsWith (QLatin1String ("cm")) ? 10. : 1000.);
    }

    // isUsa e stateOf come sopra (vuote = conta solo il campo STATE). Con STATE scritto decide il DXCC del log, se c'e': «PA» e'
    // anche Palermo e «MI» Milano
    inline StateTable usStatesByBand (QStringList const& records, std::function<bool (QString const& call)> const& isUsa
                                      , std::function<QString (QString const& call, QString const& grid)> const& stateOf)
    {
      StateTable out;
      out.states = nbm::usStates ().mid (1);
      out.states.removeAll (QStringLiteral ("DC"));
      for (auto const& rec : records)
        {
          auto const call = field (rec, QStringLiteral ("CALL")).trimmed ().toUpper ();
          auto const band = field (rec, QStringLiteral ("BAND")).trimmed ().toLower ();
          if (call.isEmpty () || band.isEmpty ()) continue;
          int const dxcc = field (rec, QStringLiteral ("DXCC")).trimmed ().toInt ();
          if (dxcc && dxcc != 291 && dxcc != 110 && dxcc != 6) continue;
          if (!dxcc && isUsa && !isUsa (call)) continue;
          auto state = field (rec, QStringLiteral ("STATE")).trimmed ().toUpper ().left (2);
          if (state.isEmpty () && stateOf && (!isUsa || isUsa (call)))
            {
              auto const grid = field (rec, QStringLiteral ("GRIDSQUARE")).trimmed ().toUpper ();
              if (grid.size () >= 4) state = stateOf (call, grid);
            }
          if (state == QLatin1String ("DC")) state = QStringLiteral ("MD");
          if (!out.states.contains (state)) {++out.unknown; continue;}
          auto const yes = [&rec] (char const * name) {
              auto const v = field (rec, QLatin1String (name)).trimmed ().toUpper ();
              return v == QLatin1String ("Y") || v == QLatin1String ("V");
            };
          int& cell = out.cells[state][band];
          cell = std::max (cell, yes ("LOTW_QSL_RCVD") || yes ("QSL_RCVD") ? 2 : 1);
          if (!out.bands.contains (band)) out.bands << band;
        }
      std::sort (out.bands.begin (), out.bands.end (), [] (QString const& a, QString const& b) {return bandLength (a) > bandLength (b);});
      return out;
    }
  }
}
