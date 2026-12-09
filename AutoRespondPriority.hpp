// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef AUTORESPONDPRIORITY_HPP
#define AUTORESPONDPRIORITY_HPP

// IC8TEM-Claude (9/12, voce 4, IC8TEM: «l'auto-sequenza prende prima i nuovi DXCC/banda, poi il piu' lontano»):
// quando piu' stazioni rispondono al mio CQ nello stesso periodo (Multi Answer spenta) la scelta
// «CQ: DXCC+Dist» prende prima chi porta un DXCC nuovo, poi un DXCC nuovo sulla banda, poi un nominativo
// non ancora lavorato sulla banda, e a parita' il piu' lontano. Come «Max Dist» la scelta si aggiorna riga per
// riga dentro il periodo: la risposta non parte piu' tardi del solito.

#include "AutoRespondPolicy.hpp"

namespace nbm
{
  namespace respond
  {
    // Quello che si sa della stazione che risponde (dai colori delle notifiche e dal locatore).
    struct Facts
    {
      bool newDxcc {false};          // DXCC mai lavorato
      bool newDxccOnBand {false};    // DXCC non lavorato su questa banda
      bool newCallOnBand {false};    // nominativo non lavorato su questa banda
      int distanceKm {0};            // 0 se il locatore non e' noto
    };

    struct Rank
    {
      int novelty {-1};              // 3 DXCC nuovo, 2 DXCC nuovo in banda, 1 nominativo nuovo in banda, 0 gia' lavorato
      int distanceKm {-1};
    };

    inline Rank rankOf (Facts const& f)
    {
      Rank r;
      r.novelty = f.newDxcc ? 3 : f.newDxccOnBand ? 2 : f.newCallOnBand ? 1 : 0;
      r.distanceKm = f.distanceKm > 0 ? f.distanceKm : 0;
      return r;
    }

    // a batte b? A parita' piena resta il primo arrivato.
    inline bool better (Rank const& a, Rank const& b)
    {
      if (a.novelty != b.novelty) return a.novelty > b.novelty;
      return a.distanceKm > b.distanceKm;
    }

    // Migliore del periodo: consider() dice se il candidato diventa il nuovo scelto.
    class PeriodPicker final
    {
    public:
      void reset () {m_best = Rank {};}
      bool wouldImprove (Rank const& r) const {return better (r, m_best);}
      bool consider (Rank const& r)
      {
        if (!wouldImprove (r)) return false;
        m_best = r;
        return true;
      }
      Rank best () const {return m_best;}

    private:
      Rank m_best;
    };

    // Con la Multi Answer accesa resta tutto come prima: «DXCC+Dist» vale come «First» (la MA fa la sua scelta).
    constexpr AutoRespondPolicy effectivePolicy (AutoRespondPolicy policy, bool multiAnswerOn)
    {
      return multiAnswerOn && policy == AutoRespondPolicy::NewDxccThenDistance ? AutoRespondPolicy::First : policy;
    }
  }
}

#endif
