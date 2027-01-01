// IC8TEM-Claude (29/12, voce 840, IC8TEM: «si potrebbe fare un controllo di congruenza della decodifica tra paese e
// locatore?», riga «IZ7NLJ DG1DBO R PB21 ? a2 Germany»: un tedesco in Antartide). Decide se il locatore di una riga
// FT8/FT4 sta dove stanno davvero le stazioni di quel paese. Tabella pronta nel programma (NbmGridCountryData.hpp):
// niente lettura di CALL3.TXT e niente RAM in piu' sui PC vecchi. La riga si segna, non si toglie mai.
#ifndef NBM_GRID_COUNTRY_HPP
#define NBM_GRID_COUNTRY_HPP

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include <QHash>
#include <QString>

#include "widgets/NbmGridCountryData.hpp"

namespace nbm
{
  namespace gridcountry
  {
    // campo del locatore (0..17, 0..17) accanto o uguale: in longitudine il mondo e' un cerchio
    inline bool adjacent (int lon1, int lat1, int lon2, int lat2)
    {
      int const d = std::abs (lon1 - lon2);
      return std::min (d, 18 - d) <= 1 && std::abs (lat1 - lat2) <= 1;
    }

    // voce 873: il contrario, serve la certezza: paese in tabella e campo fra i suoi o accanto
    inline bool known (QString const& dxccPrefix)
    {
      auto const key = dxccPrefix.toLatin1 ();
      auto const end = std::end (kRows);
      auto const row = std::lower_bound (std::begin (kRows), end, key.constData (), [] (Row const& r, char const * k) {
          return std::strcmp (r.prefix, k) < 0;
        });
      return row != end && !std::strcmp (row->prefix, key.constData ());
    }

    // falso solo se il paese e' in tabella e il campo non e' fra i suoi ne' accanto. Paese non in tabella (meno di 20
    // stazioni conosciute) o locatore non leggibile: nessun giudizio, cioe' vero
    inline bool plausible (QString const& dxccPrefix, QString const& grid)
    {
      if (dxccPrefix.isEmpty () || grid.size () < 4 || grid == QLatin1String ("RR73")) return true;
      int const lon = grid[0].toUpper ().unicode () - 'A', lat = grid[1].toUpper ().unicode () - 'A';
      if (lon < 0 || lon > 17 || lat < 0 || lat > 17) return true;
      auto const key = dxccPrefix.toLatin1 ();
      auto const end = std::end (kRows);
      auto const row = std::lower_bound (std::begin (kRows), end, key.constData (), [] (Row const& r, char const * k) {
          return std::strcmp (r.prefix, k) < 0;
        });
      if (row == end || std::strcmp (row->prefix, key.constData ())) return true;
      for (char const * f = row->fields; f[0] && f[1]; f += 2)
        if (adjacent (lon, lat, f[0] - 'A', f[1] - 'A')) return true;
      return false;
    }

    // Chi trasmette davvero da un altro paese senza /P (un americano in Europa) si risente con lo stesso locatore; una
    // decodifica falsa no. Dal secondo periodo la riga non e' piu' dubbia. Non contano le righe con «?» e quelle con la
    // sigla «a7»: ripropone da sola i messaggi del periodo prima
    class Heard final
    {
    public:
      // vero = gia' sentito con questo locatore in un altro periodo
      bool confirmed (QString const& call, QString const& grid, QString const& period, bool sure)
      {
        auto const key = call + ' ' + grid;
        auto const it = first_.find (key);
        if (it == first_.end ())
          {
            if (!sure) return false;
            if (first_.size () >= kMax) first_.clear ();
            first_.insert (key, period);
            return false;
          }
        if (it.value ().isEmpty ()) return true;
        if (!sure || it.value () == period) return false;
        it.value ().clear ();   // vuoto = confermato
        return true;
      }
      void clear () {first_.clear ();}

    private:
      static constexpr int kMax = 1000;
      QHash<QString, QString> first_;
    };

    inline Heard& heard ()
    {
      static Heard h;
      return h;
    }
  }
}

#endif
