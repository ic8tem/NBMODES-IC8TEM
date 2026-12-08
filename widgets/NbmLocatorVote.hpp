// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, IC8TEM: «per l'attività del mercoledì il locatore giusto lo ricavi prima dalle decodifiche, poi dalla
// chat on4kst (se l'utente ti connette), poi da pskreporter, poi dal cluster dm4x. tutto viene confrontato»).
// Locatori sentiti in questa sessione, per nominativo e per fonte. resolve () sceglie quello della fonte piu' alta che lo
// conosce; se una fonte piu' bassa ha il locatore a 6 caratteri dello stesso quadrato, si prende quello (piu' preciso).
// Il confronto di tutte le fonti va nel testo «detail» (registro verboso). Funzioni pure, provate da test_nbm_locator_vote.
#ifndef NBM_LOCATOR_VOTE_HPP
#define NBM_LOCATOR_VOTE_HPP

#include <QHash>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  class LocatorVote
  {
  public:
    enum Source {Decode = 0, Kst = 1, Psk = 2, Dm4x = 3, Count = 4};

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
    void note (int source, QString const& call0, QString const& grid0)
    {
      if (source < 0 || source >= Count) return;
      auto const call = baseCall (call0);
      auto g = grid0.trimmed ().toUpper ();
      if (g.size () > 6) g = g.left (6);
      if (g.size () == 6 && (g.endsWith ("LL") || g.endsWith ("MM")) && source != Decode) g = g.left (4);
      if (call.size () < 3 || !validGrid (g) || g == QLatin1String ("RR73")) return;
      auto& e = map_[call];
      // stessa fonte: non si perde il 6 caratteri se poi arriva il 4 dello stesso quadrato
      if (!(e.grid[source].size () == 6 && g.size () == 4 && e.grid[source].startsWith (g))) e.grid[source] = g;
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
              auto const& g = it->grid[s];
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
              if (!it->grid[s].isEmpty () && it->grid[s].left (4) != best.left (4)) disagree << sourceName (s);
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

    void clear () {map_.clear ();}
    int size () const {return int (map_.size ());}

  private:
    struct Entry {QString grid[Count];};
    QHash<QString, Entry> map_;
  };

  inline LocatorVote& locatorVote ()
  {
    static LocatorVote v;
    return v;
  }
}

#endif
