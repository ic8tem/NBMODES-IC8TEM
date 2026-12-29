// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 406, IC8TEM: «potresti usare una sorta di tabella percentuale con delle righe fittizie,
// che tornano utili per impilare bene tutti i comandi e non farli sfuggire»; scelta: «Tutta la finestra»): quote in
// percentuale di righe (o colonne) con minimo, massimo e ordine di chi cede. Solo calcolo, senza widget: la voce 407
// lo riusa per le altre viste.
//
// Ogni pezzo vuole share % del totale, stretto fra min e max. Se la somma non ci sta, i pezzi cedono uno alla volta
// fino al loro minimo, nell'ordine di cede (1 per primo, poi 2...; 0 = cede per ultimo). Se avanza spazio, va ai pezzi
// sotto il massimo in proporzione alle quote; quello che nessuno prende e' la riga «fittizia» (rest).
#pragma once

#include <algorithm>
#include <QVector>

namespace nbm
{
  namespace grid
  {
    struct Track
    {
      int min {0};
      int max {0};     // sotto min vale min
      int share {0};   // percentuale del totale
      int cede {0};    // 1 = cede per primo; 0 = per ultimo
    };

    struct Plan
    {
      QVector<int> size;
      int rest {0};       // spazio che nessun pezzo prende
      bool fits {true};   // false: anche coi minimi non ci sta (size sono i minimi)
    };

    inline Plan plan (int total, QVector<Track> const& tracks)
    {
      Plan p;
      total = std::max (total, 0);
      auto top = [&tracks] (int i) {return std::max (tracks[i].max, tracks[i].min);};
      int sum = 0;
      for (int i = 0; i < tracks.size (); ++i)
        {
          int const want = int (qint64 (total) * tracks[i].share / 100);
          p.size << std::min (std::max (want, tracks[i].min), top (i));
          sum += p.size[i];
        }
      if (sum > total)
        {
          QVector<int> order;
          for (int i = 0; i < tracks.size (); ++i) order << i;
          auto rank = [&tracks] (int i) {return tracks[i].cede > 0 ? tracks[i].cede : 1 << 30;};
          std::stable_sort (order.begin (), order.end (), [&rank] (int a, int b) {return rank (a) < rank (b);});
          int over = sum - total;
          for (int i : order)
            {
              int const take = std::min (over, p.size[i] - tracks[i].min);
              p.size[i] -= take;
              over -= take;
            }
          p.fits = over == 0;
          return p;
        }
      int extra = total - sum;
      while (extra > 0)
        {
          int shares = 0;
          for (int i = 0; i < tracks.size (); ++i)
            if (p.size[i] < top (i)) shares += tracks[i].share;
          if (shares <= 0) break;
          int const round = extra;
          for (int i = 0; i < tracks.size () && extra > 0; ++i)
            {
              if (p.size[i] >= top (i) || tracks[i].share <= 0) continue;
              int const give = std::min ({std::max (1, int (qint64 (round) * tracks[i].share / shares)), top (i) - p.size[i], extra});
              p.size[i] += give;
              extra -= give;
            }
        }
      p.rest = extra;
      return p;
    }

    // IC8TEM-Claude (29/12, voce 819): larghezza di Attivita' di banda quando l'operatore non l'ha scelta col mouse. Una quota
    // del totale (share %), mai sotto low e mai oltre quello che lascia rightMin alla colonna accanto; se c'e' posto almeno
    // good (la riga di decodifica intera). Dipende solo dalle misure, non da com'era prima
    inline int bandWidth (int total, int share, int low, int good, int rightMin)
    {
      int const most = std::max (low, total - rightMin);
      int const quota = plan (total, {{low, most, share, 0}, {std::max (0, total - most), 1 << 24, 100 - share, 1}}).size[0];
      return std::max (quota, std::min (good, most));
    }
  }
}
