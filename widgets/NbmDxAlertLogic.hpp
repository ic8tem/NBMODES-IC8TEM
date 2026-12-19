// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 62 / T3, IC8TEM: «T3: la segnalazione DX multimodo… questo ci vorrebbe»; alle 4 domande:
// cosa conta come DX «si» (DXCC nuovo, banda nuova, modo nuovo, spedizione, Ricercati), dove «solo qua» (solo una scheda
// nella finestra della banda larga), suono «no», spot automatici «solo pskrep»): la parte di decisione della scheda
// «Segnalazioni DX», senza GUI, per provarla in tests/unit/common/test_nbm_dx_alert.cpp.
// Un rigo per DX con tutte le bande e i modi in cui si sente, dal piu' importante; il rigo scade da solo.
// Costo sui PC vecchi: al massimo 300 DX con pochi ascolti ciascuno (meno di 1 MB); nessun thread, nessun suono.
#ifndef NBM_DX_ALERT_LOGIC_HPP
#define NBM_DX_ALERT_LOGIC_HPP

#include <QHash>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>
#include <algorithm>
#include <functional>

namespace nbm
{
  namespace dx
  {
    // perche' un DX si segnala (piu' di uno insieme)
    enum Flag : int {NewDxcc = 1, NewBand = 2, NewMode = 4, Dxpedition = 8, Wanted = 16};

    // ordine della scheda (piano del 12/12 approvato da IC8TEM): DXCC nuovo > banda nuova > modo nuovo > spedizione > Ricercato
    inline int rank (int flags)
    {
      if (flags & NewDxcc) return 5;
      if (flags & NewBand) return 4;
      if (flags & NewMode) return 3;
      if (flags & Dxpedition) return 2;
      if (flags & Wanted) return 1;
      return 0;
    }

    // dal log: DXCC mai lavorato, lavorato ma non su questa banda, lavorato sulla banda ma non in questo modo.
    // known = entita' trovata in cty.dat (nominativi sconosciuti o fra < > non si segnalano).
    // modeCounts = modo che si lavora dalla finestra principale (FT8, FT4): revisione, FT2 e MSK144 dei canali larghi
    // sarebbero «modo nuovo» per sempre (nessun QSO in quel modo li toglie)
    inline int workedFlags (bool known, bool anyB4, bool bandB4, bool bandModeB4, bool modeCounts = true)
    {
      if (!known) return 0;
      if (!anyB4) return NewDxcc;
      if (!bandB4) return NewBand;
      if (!bandModeB4 && modeCounts) return NewMode;
      return 0;
    }

    // revisione: oltre il tetto di righe escono prima i «modo nuovo» (possono essere centinaia: ogni stazione FT4 di un
    // paese lavorato solo in FT8), poi banda nuova; Ricercati, spedizioni e DXCC nuovi restano
    inline int keepRank (int flags)
    {
      if (flags & NewDxcc) return 5;
      if (flags & Dxpedition) return 4;
      if (flags & Wanted) return 3;
      if (flags & NewBand) return 2;
      if (flags & NewMode) return 1;
      return 0;
    }

    // solo decodifiche sicure, come gli avvisi della voce 392: niente «?» (incerte) e niente a priori («a1»… in fondo)
    inline bool sureLine (QString const& message)
    {
      static QRegularExpression const unsure {"\\?|\\sa[0-9]+$"};
      return !unsure.match (message.trimmed ()).hasMatch ();
    }

    struct Spot
    {
      QString band, mode, utc;
      double dialHz {0};
      int audio {0};
      int db {-99};
      qint64 lastMs {0};
      int flags {0};
      bool cq {false};
    };

    struct Entry
    {
      QString call, country, grid;
      QVector<Spot> spots;     // uno per banda e modo, il piu' recente per primo
      qint64 firstMs {0};      // primo ascolto: tiene fermo l'ordine delle righe (revisione: niente doppio clic sul DX sbagliato)
      int flags () const {int f = 0; for (auto const& s : spots) f |= s.flags; return f;}
      int rank () const {return dx::rank (flags ());}
      qint64 lastMs () const {return spots.isEmpty () ? 0 : spots.front ().lastMs;}
      int bestDb () const {int b = -99; for (auto const& s : spots) b = std::max (b, s.db); return b;}
      bool cq () const {return !spots.isEmpty () && spots.front ().cq;}
      // revisione: il doppio clic va sull'ascolto che rende il DX interessante (il piu' importante, a parita' il piu' recente),
      // non sull'ultimo: un Ricercato con banda nuova su 17 m e gia' lavorato su 20 m porta su 17 m
      Spot const * bestSpot () const
      {
        Spot const * b = nullptr;
        for (auto const& s : spots) if (!b || dx::rank (s.flags) > dx::rank (b->flags)) b = &s;
        return b;
      }
      // «20m FT8, 17m FT4» (dal piu' recente)
      QString where () const
      {
        QStringList t;
        for (auto const& s : spots) t << s.band + ' ' + s.mode;
        return t.join (QStringLiteral (", "));
      }
    };

    class Board
    {
    public:
      explicit Board (int maxEntries = 300, qint64 maxAgeMs = 15 * 60000) : max_ {maxEntries}, age_ {maxAgeMs} {}

      // una decodifica sicura; flags == 0 non si segnala. Ritorna true se la scheda e' cambiata
      bool add (QString const& call, QString const& country, QString const& grid, QString const& band, QString const& mode,
                double dialHz, int audio, int db, QString const& utc, qint64 nowMs, int flags, bool cq)
      {
        if (call.isEmpty () || band.isEmpty () || flags == 0) return false;
        auto& e = map_[call];
        if (e.call.isEmpty ()) e.firstMs = nowMs;
        e.call = call;
        if (!country.isEmpty ()) e.country = country;
        if (!grid.isEmpty ()) e.grid = grid;
        Spot s;
        int i = 0;
        for (; i < e.spots.size (); ++i)
          if (e.spots[i].band == band && e.spots[i].mode == mode) break;
        if (i < e.spots.size ()) s = e.spots.takeAt (i);
        s.band = band;
        s.mode = mode;
        s.utc = utc;
        s.dialHz = dialHz;
        s.audio = audio;
        s.db = db;
        s.lastMs = nowMs;
        s.flags = flags;
        s.cq = cq;
        e.spots.prepend (s);
        trim ();
        return true;
      }

      // toglie gli ascolti piu' vecchi di maxAge e i DX rimasti senza; ritorna quanti ascolti ha tolto
      int expire (qint64 nowMs)
      {
        int n = 0;
        for (auto it = map_.begin (); it != map_.end ();)
          {
            auto& sp = it->spots;
            auto const before = sp.size ();
            sp.erase (std::remove_if (sp.begin (), sp.end (), [&] (Spot const& s) {return nowMs - s.lastMs > age_;}), sp.end ());
            n += before - sp.size ();
            if (sp.isEmpty ()) it = map_.erase (it);
            else ++it;
          }
        return n;
      }

      // dopo un QSO a log il DX puo' non essere piu' nuovo: fn ridà i motivi di ogni ascolto (0 = non piu' da segnalare)
      int reclassify (std::function<int (Entry const&, Spot const&)> const& fn)
      {
        int changed = 0;
        for (auto it = map_.begin (); it != map_.end ();)
          {
            auto& sp = it->spots;
            for (auto& s : sp)
              {
                int const f = fn (*it, s);
                if (f != s.flags) {s.flags = f; ++changed;}
              }
            sp.erase (std::remove_if (sp.begin (), sp.end (), [] (Spot const& s) {return s.flags == 0;}), sp.end ());
            if (sp.isEmpty ()) it = map_.erase (it);
            else ++it;
          }
        return changed;
      }

      void clear () {map_.clear ();}
      int size () const {return map_.size ();}
      Entry const * find (QString const& call) const {auto it = map_.constFind (call); return it == map_.cend () ? nullptr : &*it;}

      // dal piu' importante; a parita', nell'ordine del primo ascolto (revisione: con «il piu' recente» le righe saltavano
      // a ogni periodo e il doppio clic poteva cadere su un altro DX)
      QVector<Entry const *> sorted () const
      {
        QVector<Entry const *> v;
        v.reserve (map_.size ());
        for (auto const& e : map_) v << &e;
        std::stable_sort (v.begin (), v.end (), [] (Entry const * a, Entry const * b) {
            if (a->rank () != b->rank ()) return a->rank () > b->rank ();
            if (a->firstMs != b->firstMs) return a->firstMs < b->firstMs;
            return a->call < b->call;
          });
        return v;
      }

    private:
      // oltre il tetto esce il meno da tenere (keepRank) e, a parita', quello sentito meno di recente
      void trim ()
      {
        while (map_.size () > max_)
          {
            auto worst = map_.begin ();
            for (auto it = map_.begin (); it != map_.end (); ++it)
              {
                int const k = keepRank (it->flags ()), kw = keepRank (worst->flags ());
                if (k < kw || (k == kw && it->lastMs () < worst->lastMs ())) worst = it;
              }
            map_.erase (worst);
          }
      }

      QHash<QString, Entry> map_;
      int max_;
      qint64 age_;
    };
  }
}

#endif
