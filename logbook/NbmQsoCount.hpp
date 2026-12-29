// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 818, IC8TEM: «Sì, mettilo»; idea dal WSJT-X QO-100 di PA1HD, codice scritto da capo): quanti QSO
// e quanti quadrati diversi per modo, da una data scelta. Qui solo conti, senza file ne' finestre.
// Il «gia' lavorato» (WorkedBefore) unisce i QSO uguali per nominativo, banda, modo e quadrato e ne tiene i giorni, non le
// ore: da li' «da oggi alle 14:00» non si ricava. Qui 12 byte per QSO (100.000 QSO = 1,2 MB) e, per ogni modo, i conti gia'
// fatti: un QSO nuovo aggiorna solo i suoi.
#ifndef NBM_QSO_COUNT_HPP__
#define NBM_QSO_COUNT_HPP__

#include <algorithm>
#include <tuple>
#include <vector>

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QTime>

#include "NbmAdifTime.hpp"

namespace nbm
{
  namespace qsocount
  {
    quint16 constexpr kNoGrid = 0xffff;
    int constexpr kGrids = 18 * 18 * 100;

    // Quadrato (primi 4 caratteri) come numero, kNoGrid se il locatore non e' valido. Buoni 4, 6, 8 o 10 caratteri: JO32cg e
    // JO32 sono lo stesso. RR73 e' fatto come un locatore ma in FT8 e' un saluto: non conta.
    inline quint16 gridCode (QString const& locator)
    {
      auto const g = locator.trimmed ().toUpper ();
      if (g.size () < 4 || g.size () > 10 || g.size () % 2) return kNoGrid;
      for (int i = 0; i < g.size (); ++i)
        {
          auto const c = g.at (i).unicode ();
          bool const digits = i / 2 % 2;                       // coppie: lettere, cifre, lettere, cifre, lettere
          ushort const last = i < 2 ? 'R' : 'X';
          if (digits ? c < '0' || c > '9' : c < 'A' || c > last) return kNoGrid;
        }
      if (g.startsWith (QLatin1String ("RR73"))) return kNoGrid;
      auto const v = [&g] (int i, char zero) {return int (g.at (i).unicode ()) - zero;};
      return quint16 (((v (0, 'A') * 18 + v (1, 'A')) * 10 + v (2, '0')) * 10 + v (3, '0'));
    }

    // Nome del modo come lo mostra NBMODES. ADIF scrive FT4, FT2, Q65, FST4, JTTY come MFSK col sottomodo; altri programmi
    // mettono solo il sottomodo, o il sottomodo con la lettera (JT65B, JT9H FAST, Q65-30B)
    inline QString modeName (QString const& mode, QString const& submode = QString {})
    {
      auto m = mode.trimmed ().toUpper ();
      if (m.isEmpty () || m == QLatin1String ("MFSK"))
        {
          auto const s = submode.trimmed ().toUpper ();
          if (!s.isEmpty ()) m = s;
        }
      for (char const * family : {"JT65", "JT9", "Q65", "ISCAT"})
        if (m.startsWith (QLatin1String (family))) return QString::fromLatin1 (family);
      if (m.size () == 4 && m.startsWith (QLatin1String ("JT4")) && m.at (3) >= QLatin1Char ('A') && m.at (3) <= QLatin1Char ('G'))
        return QStringLiteral ("JT4");   // non JT44
      return m.isEmpty () ? QStringLiteral ("?") : m;
    }

    // Secondi dal 1970 di QSO_DATE e TIME_ON; 0 = data mancante o sbagliata (conta solo in «tutto il log»)
    inline quint32 seconds (QString const& qsoDate, QString const& timeOn)
    {
      auto const date = adiftime::date (qsoDate.trimmed ());
      if (!date.isValid ()) return 0;
      auto text = timeOn.trimmed ().left (6);
      while (text.size () < 6) text += QLatin1Char ('0');
      auto const time = adiftime::time (text);
      qint64 const s = (date.toJulianDay () - 2440588) * 86400 + (time.isValid () ? QTime {0, 0}.secsTo (time) : 0);
      return s <= 0 || s > 0xffffffffll ? 0 : quint32 (s);
    }

    // La partenza va al minuto: molti log scrivono l'ora senza secondi. Data non valida = 0 = tutto il log
    inline quint32 startSeconds (QDateTime const& from)
    {
      if (!from.isValid ()) return 0;
      qint64 const s = from.toSecsSinceEpoch () / 60 * 60;
      return s <= 0 || s > 0xffffffffll ? 0 : quint32 (s);
    }

    // Un QSO come sta scritto nell'ADIF, gia' ridotto a quello che serve
    struct Contact
    {
      Contact () = default;
      Contact (QString const& call, QString const& band, QString const& mode, QString const& submode,
               QString const& qsoDate, QString const& timeOn, QString const& locator)
        : mode {modeName (mode, submode)}
        , time {seconds (qsoDate, timeOn)}
        , grid {gridCode (locator)}
      {
        who = 2166136261u;
        for (auto const& part : {call.trimmed ().toUpper (), band.trimmed ().toUpper ()})
          {
            for (auto const c : part) who = (who ^ c.unicode ()) * 16777619u;
            who = (who ^ 0xffffu) * 16777619u;
          }
      }

      QString mode;
      quint32 who {0};    // nominativo e banda
      quint32 time {0};
      quint16 grid {kNoGrid};
    };

    struct Count
    {
      int qsos {0};
      int grids {0};
      bool operator == (Count const& o) const {return qsos == o.qsos && grids == o.grids;}
    };

    // I QSO in ordine di tempo e i conti dalla partenza scelta. Stesso nominativo, banda, modo e minuto = lo stesso QSO, una
    // volta sola; senza data non si puo' dire e si conta
    class Log
    {
    public:
      // lettura del log: push () per ogni QSO, poi settle () una volta sola
      void push (Contact const& c) {items_.push_back (item (c, id (c.mode)));}
      void settle (quint32 start)
      {
        std::sort (items_.begin (), items_.end ());   // a parita' di QSO prima quello col quadrato
        items_.erase (std::unique (items_.begin (), items_.end (), same), items_.end ());
        items_.shrink_to_fit ();
        setStart (start);
      }

      // un QSO nuovo su un log gia' ordinato; falso se c'era gia'
      bool add (Contact const& c)
      {
        auto const n = item (c, id (c.mode));
        auto first = n;
        first.grid = 0;
        auto at = std::lower_bound (items_.begin (), items_.end (), first);
        if (at != items_.end () && same (*at, n))
          {
            if (at->grid == kNoGrid && n.grid != kNoGrid)   // lo stesso QSO, adesso col quadrato
              {
                at->grid = n.grid;
                if (counted (*at))
                  {
                    mark (tallies_[at->mode], at->grid);
                    mark (total_, at->grid);
                  }
              }
            return false;
          }
        items_.insert (at, n);
        if (counted (n)) take (n);
        return true;
      }

      void merge (Log const& other)
      {
        for (auto const& i : other.items_)
          {
            Contact c;
            c.mode = other.modes_.at (i.mode);
            c.who = i.who;
            c.time = i.time;
            c.grid = i.grid;
            add (c);
          }
      }

      // partenza in secondi (startSeconds), 0 = tutto il log
      void setStart (quint32 start)
      {
        start_ = start;
        total_ = {};
        tallies_.assign (std::size_t (modes_.size ()), Tally {});
        for (auto const& i : items_) if (counted (i)) take (i);
      }

      quint32 start () const {return start_;}
      int size () const {return int (items_.size ());}
      std::size_t bytes () const   // per le misure
      {
        auto n = items_.capacity () * sizeof (Item) + total_.seen.capacity () * 8;
        for (auto const& t : tallies_) n += sizeof t + t.seen.capacity () * 8;
        return n;
      }
      Count count (QString const& mode) const
      {
        int const i = modes_.indexOf (modeName (mode));
        return i >= 0 && i < int (tallies_.size ()) ? tallies_[std::size_t (i)].count : Count {};
      }
      Count total () const {return total_.count;}

    private:
      struct Item
      {
        quint32 time;
        quint32 who;
        quint16 mode;
        quint16 grid;
        std::tuple<quint32, quint32, quint16, quint16> key () const {return std::make_tuple (time / 60, who, mode, grid);}
        bool operator < (Item const& o) const {return key () < o.key ();}
      };
      struct Tally
      {
        Count count;
        std::vector<quint64> seen;   // un bit per quadrato, 4 kB, solo quando ne arriva uno
      };

      static bool same (Item const& a, Item const& b)
      {
        return a.time && b.time && a.time / 60 == b.time / 60 && a.who == b.who && a.mode == b.mode;
      }
      static Item item (Contact const& c, quint16 mode) {return {c.time, c.who, mode, c.grid};}
      bool counted (Item const& i) const {return !start_ || i.time >= start_;}

      quint16 id (QString const& mode)
      {
        int i = modes_.indexOf (mode);
        if (i < 0 && modes_.size () >= 500) i = 0;   // un file rovinato non deve riempire la memoria di nomi
        if (i < 0)
          {
            i = modes_.size ();
            modes_ << mode;
            tallies_.resize (std::size_t (modes_.size ()));
          }
        return quint16 (i);
      }

      static void mark (Tally& t, quint16 grid)
      {
        if (grid >= kGrids) return;
        if (t.seen.empty ()) t.seen.resize (kGrids / 64 + 1);
        auto& word = t.seen[grid / 64];
        quint64 const bit = quint64 {1} << (grid % 64);
        if (word & bit) return;
        word |= bit;
        ++t.count.grids;
      }

      void take (Item const& i)
      {
        for (auto * t : {&tallies_[i.mode], &total_})
          {
            ++t->count.qsos;
            mark (*t, i.grid);
          }
      }

      QStringList modes_;
      std::vector<Item> items_;
      std::vector<Tally> tallies_;   // uno per modo, stesso indice di modes_
      Tally total_;
      quint32 start_ {0};
    };
  }
}

#endif
