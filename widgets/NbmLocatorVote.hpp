// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, IC8TEM: «per l'attività del mercoledì il locatore giusto lo ricavi prima dalle decodifiche, poi dalla
// chat on4kst (se l'utente ti connette), poi da pskreporter, poi dal cluster dm4x. tutto viene confrontato»).
// Locatori sentiti in questa sessione, per nominativo e per fonte. resolve () sceglie quello della fonte piu' alta che lo
// conosce; se una fonte piu' bassa ha il locatore a 6 caratteri dello stesso quadrato, si prende quello (piu' preciso).
// Il confronto di tutte le fonti va nel testo «detail» (registro verboso). Funzioni pure, provate da test_nbm_locator_vote.
#ifndef NBM_LOCATOR_VOTE_HPP
#define NBM_LOCATOR_VOTE_HPP

#include <algorithm>
#include <iterator>
#include <vector>

#include <QElapsedTimer>
#include <QHash>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace nbm
{
  class LocatorVote
  {
  public:
    enum Source {Decode = 0, Kst = 1, Psk = 2, Dm4x = 3, Count = 4};

    // IC8TEM-Claude (12/12, voce 397 D6, IC8TEM: «Meno RAM»): la tabella e' statica (locatorVote ()) e prima cresceva
    // senza limite con decodifiche, ricevitori PSKReporter, utenti ON4KST e spot DM4X, per giorni. Ora un nominativo che
    // nessuna fonte riporta da piu' di 24 ore viene dimenticato (pulizia pigra in note (), al piu' ogni 10 minuti: niente
    // timer) e c'e' un tetto di 50000 nominativi. Per chi e' stato notato nelle ultime 24 ore resolve () da' lo stesso
    // risultato e lo stesso «detail» di prima. nowMs serve solo ai test; le chiamate esistenti usano l'orologio monotono.
    static constexpr qint64 maxAgeMs = 24 * 3600 * 1000LL;
    static constexpr qint64 sweepEveryMs = 10 * 60 * 1000LL;
    static constexpr int maxEntries = 50000;

    static qint64 clockMs ()
    {
      static QElapsedTimer const timer = [] {QElapsedTimer t; t.start (); return t;} ();
      return timer.elapsed ();
    }

    static QString sourceName (int s)
    {
      static char const * const n[] {"decodifiche", "ON4KST", "PSKReporter", "DM4X"};
      return QString::fromLatin1 (s >= 0 && s < Count ? n[s] : "?");
    }

    static bool validGrid (QString const& g)
    {
      static QRegularExpression const re {"^[A-R]{2}[0-9]{2}([A-X]{2})?$"};
      return re.match (g).hasMatch ();
    }

    static QString baseCall (QString c)
    {
      c = c.trimmed ().toUpper ();
      c.remove ('<').remove ('>');
      static QRegularExpression const ssid {R"((-#|-[0-9]{1,2}|[-/_]SDR)$)"};
      c.remove (ssid);
      return c;
    }

    // ultimo locatore visto da una fonte; i centri «LL»/«MM» messi per riempire valgono come 4 caratteri
    void note (int source, QString const& call0, QString const& grid0, qint64 nowMs = clockMs ())
    {
      if (source < 0 || source >= Count) return;
      auto const call = baseCall (call0);
      auto g = grid0.trimmed ().toUpper ();
      if (g.size () > 6) g = g.left (6);
      if (g.size () == 6 && (g.endsWith ("LL") || g.endsWith ("MM")) && source != Decode) g = g.left (4);
      if (call.size () < 3 || !validGrid (g) || g == QLatin1String ("RR73")) return;
      auto& e = map_[call];
      // IC8TEM-Claude (12/12, voce 397 D6): una voce ferma da piu' di 24 ore vale come dimenticata anche se la pulizia
      // pigra non e' ancora passata, cosi' chi si risente riparte da zero (le ricerche la vedono ancora fino alla pulizia, al massimo 10 minuti)
      if (nowMs - e.seen > maxAgeMs) e = Entry {};
      // stessa fonte: non si perde il 6 caratteri se poi arriva il 4 dello stesso quadrato
      if (!(e.grid[source].n == 6 && g.size () == 4 && e.grid[source].startsWith (g))) e.grid[source].set (g);
      e.seen = nowMs;
      if (nowMs - lastSweep_ >= sweepEveryMs || map_.size () > maxEntries) sweep (nowMs);
    }

    // fallback: il locatore che si avrebbe senza il confronto (campo Locatore, CALL3.TXT)
    QString resolve (QString const& call0, QString const& fallback, QString * detail = nullptr) const
    {
      auto const call = baseCall (call0);
      auto const it = map_.constFind (call);
      QString best = fallback.trimmed ().toUpper ();
      int bestSrc = -1;
      QStringList parts;
      if (it != map_.cend ())
        {
          for (int s = 0; s < Count; ++s)
            {
              auto const g = it->grid[s].toString ();
              if (g.isEmpty ()) continue;
              parts << sourceName (s) + ' ' + g;
              if (bestSrc < 0) {best = g; bestSrc = s;}
              else if (best.size () == 4 && g.size () == 6 && g.startsWith (best)) best = g;   // piu' preciso, stesso quadrato
            }
        }
      if (detail)
        {
          QStringList disagree;
          if (it != map_.cend ())
            for (int s = 0; s < Count; ++s)
              if (it->grid[s].n && it->grid[s].toString ().left (4) != best.left (4)) disagree << sourceName (s);
          *detail = QStringLiteral ("%1: scelto %2 (%3)%4%5")
            .arg (call, best.isEmpty () ? QStringLiteral ("nessuno") : best,
                  bestSrc >= 0 ? sourceName (bestSrc) : QStringLiteral ("campo Locatore/CALL3"),
                  parts.isEmpty () ? QString {} : QStringLiteral ("; fonti: ") + parts.join (QStringLiteral (", ")),
                  disagree.isEmpty () ? QString {} : QStringLiteral ("; quadrato diverso da: ") + disagree.join (QStringLiteral (", ")));
          if (!fallback.trimmed ().isEmpty () && fallback.trimmed ().toUpper ().left (4) != best.left (4))
            *detail += QStringLiteral ("; il campo Locatore diceva ") + fallback.trimmed ().toUpper ();
        }
      return best;
    }

    void clear () {map_.clear (); lastSweep_ = 0;}
    int size () const {return int (map_.size ());}

  private:
    // IC8TEM-Claude (12/12, voce 397 D6): validGrid () ammette solo 4 o 6 caratteri ASCII, quindi 7 byte per fonte dentro
    // il nodo invece di quattro QString (32 byte piu' ~70 byte sul heap per ogni fonte presente)
    struct Grid6
    {
      char c[6] {};
      quint8 n {};
      QString toString () const {return n ? QString::fromLatin1 (c, n) : QString {};}
      bool startsWith (QString const& p) const
      {
        if (p.size () > n) return false;
        for (int i = 0; i < p.size (); ++i) if (p[i] != QLatin1Char (c[i])) return false;
        return true;
      }
      void set (QString const& g)
      {
        n = quint8 (qMin (g.size (), 6));
        for (int i = 0; i < n; ++i) c[i] = g[i].toLatin1 ();
      }
    };
    struct Entry
    {
      Grid6 grid[Count];
      qint64 seen {};
    };

    // O(n) al piu' ogni 10 minuti, o quando si supera il tetto: allora si scende al 90% del tetto (costo ammortizzato)
    void sweep (qint64 nowMs)
    {
      lastSweep_ = nowMs;
      for (auto it = map_.begin (); it != map_.end ();)
        it = nowMs - it->seen > maxAgeMs ? map_.erase (it) : std::next (it);
      if (map_.size () > maxEntries)
        {
          std::vector<qint64> seen;
          seen.reserve (std::size_t (map_.size ()));
          for (auto const& e : map_) seen.push_back (e.seen);
          auto const drop = std::size_t (map_.size () - maxEntries * 9 / 10);
          std::nth_element (seen.begin (), seen.begin () + std::ptrdiff_t (drop - 1), seen.end ());
          auto const cut = seen[drop - 1];
          std::size_t removed {};
          for (auto it = map_.begin (); it != map_.end ();)
            if (removed < drop && it->seen <= cut) {it = map_.erase (it); ++removed;}
            else ++it;
        }
      // erase () non restringe la tabella dei bucket di QHash: la si restringe se e' rimasta molto piu' grande
      if (map_.capacity () > 4 * map_.size () + 64) map_.squeeze ();
    }

    QHash<QString, Entry> map_;
    qint64 lastSweep_ {};
  };

  inline LocatorVote& locatorVote ()
  {
    static LocatorVote v;
    return v;
  }
}

#endif
