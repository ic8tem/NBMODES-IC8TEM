// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 181: TX nel buco libero (decisione pura, senza Qt Widgets)
// IC8TEM-Claude (10/12, voce 181, IC8TEM: «ok apri sessione e compila»): IDEA presa dal firmware sBITX di
// VU3EXH (comando «txbest» descritto in FEATURES.md di github.com/vroOoms/sbitx-vu3exh): la frequenza TX al centro
// del tratto libero piu' largo fra 250 e 2950 Hz, guardando le decodifiche. Solo l'idea: il codice e' riscritto da
// zero (la licenza di quel repository non e' chiara). Differenze: qui si guardano gli ultimi 4 periodi (pari e
// dispari), si tiene conto della larghezza del segnale del modo e la scelta si fa SOLO quando la chiede
// l'operatore (pulsante o Ctrl+Maiusc+T), mai da sola: niente cambi della TX senza l'operatore.
#ifndef NBM_TX_GAP_HPP
#define NBM_TX_GAP_HPP

#include <QList>
#include <QPair>
#include <QString>
#include <QVector>
#include <algorithm>
#include <cstdlib>
#include <utility>
#include <vector>

namespace nbm
{
  namespace txgap
  {
    constexpr int kLowHz = 250;      // bordo basso del tratto in cui si cerca il buco
    constexpr int kHighHz = 2950;    // bordo alto
    constexpr int kPeriods = 4;      // periodi ricordati (2 pari + 2 dispari)
    constexpr int kPerPeriod = 200;  // decodifiche ricordate per periodo (banda piena: ne bastano)

    // larghezza del segnale (Hz) dal tono piu' basso, che e' la frequenza scritta nella riga e nella casella Tx;
    // 0 = modo dove la scelta non ha senso (Fox con frequenze fisse, modi larghi o a un solo segnale)
    inline int signalWidthHz (QString const& mode)
    {
      if (mode == QLatin1String ("FT8")) return 50;   // 8 toni da 6,25 Hz
      if (mode == QLatin1String ("FT4")) return 84;   // 4 toni da 20,8 Hz
      return 0;
    }

    struct Pick
    {
      bool ok {false};
      int txHz {0};      // nuova frequenza TX (tono piu' basso)
      int gapLo {0};     // buco scelto (Hz)
      int gapHi {0};
    };

    // offsets: frequenze delle decodifiche (tono piu' basso), anche ripetute; ognuna occupa [f, f + width].
    // Si sceglie il buco libero piu' largo dentro [lo, hi]; a pari larghezza quello piu' vicino alla TX attuale
    // (current). La TX va al centro del buco. ok = false se il buco piu' largo non contiene il segnale.
    inline Pick pickFreeGap (std::vector<int> offsets, int width, int current, int lo = kLowHz, int hi = kHighHz)
    {
      Pick p;
      if (width <= 0 || hi - lo < width) return p;
      std::sort (offsets.begin (), offsets.end ());
      std::vector<std::pair<int, int>> busy;   // intervalli occupati, fusi, tagliati a [lo, hi]
      for (int f : offsets)
        {
          int const a = std::max (lo, f), b = std::min (hi, f + width);
          if (b <= a) continue;                // fuori dal tratto
          if (!busy.empty () && a <= busy.back ().second) busy.back ().second = std::max (busy.back ().second, b);
          else busy.emplace_back (a, b);
        }
      int edge = lo;
      int bestLen = -1, bestLo = 0, bestHi = 0, bestDist = 0;
      auto consider = [&] (int a, int b) {
          if (b - a < width) return;
          int const tx = (a + b - width) / 2;
          int const dist = std::abs (tx - current);
          if (b - a > bestLen || (b - a == bestLen && dist < bestDist))
            {
              bestLen = b - a; bestLo = a; bestHi = b; bestDist = dist;
            }
        };
      for (auto const& iv : busy)
        {
          consider (edge, iv.first);
          edge = std::max (edge, iv.second);
        }
      consider (edge, hi);
      if (bestLen < 0) return p;
      p.ok = true;
      p.gapLo = bestLo;
      p.gapHi = bestHi;
      p.txHz = (bestLo + bestHi - width) / 2;
      return p;
    }

    // decodifiche degli ultimi periodi (periodo = «hhmmss» della riga); memoria fissa: 4 periodi x 200 frequenze
    class History
    {
    public:
      void add (QString const& period, int hz)
      {
        if (period.isEmpty ()) return;
        int i = 0;
        while (i < periods_.size () && periods_[i].first != period) ++i;
        if (i == periods_.size ())
          {
            periods_.append ({period, {}});
            while (periods_.size () > kPeriods) periods_.removeFirst ();
            i = periods_.size () - 1;
          }
        auto& v = periods_[i].second;
        if (v.size () < kPerPeriod) v.append (hz);
      }
      std::vector<int> offsets () const
      {
        std::vector<int> all;
        for (auto const& p : periods_) all.insert (all.end (), p.second.cbegin (), p.second.cend ());
        return all;
      }
      int periods () const {return periods_.size ();}
      void clear () {periods_.clear ();}
    private:
      QList<QPair<QString, QVector<int>>> periods_;
    };
  }
}

#endif
