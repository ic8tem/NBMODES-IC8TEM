#ifndef NBM_TERRITORY_HPP_
#define NBM_TERRITORY_HPP_

#include <QString>
#include <QStringList>
#include <QRegularExpression>

#include <functional>

// IC8TEM-Claude (23/12, voce 685, IK0NHT): i nomi dei paesi scritti a mano nella finestra Filtri. Solo testo: si prova in
// tests/unit/common/test_nbm_territory.cpp.

namespace nbm
{
  // Territori da nascondere o evidenziare. Come prima vale l'inizio di una parola del nome breve con le stesse maiuscole («Russ»);
  // in piu', senza guardare le maiuscole, parole intere del nome breve («italy», «eu russia») e il nome intero di cty.dat
  // («United States»). Mai in mezzo a una parola: «oman» prendeva la Romania e «mali» la Somalia
  inline bool territoryMatches (QString const& territory, QString const& shortName, QString const& fullName)
  {
    auto const t = territory.trimmed ();
    if (t.isEmpty ()) return false;
    if (!t.compare (fullName, Qt::CaseInsensitive)) return true;
    for (int at = shortName.indexOf (t, 0, Qt::CaseInsensitive); at >= 0; at = shortName.indexOf (t, at + 1, Qt::CaseInsensitive))
      {
        if (at && shortName[at - 1].isLetterOrNumber ()) continue;
        int const end = at + t.size ();
        if (end >= shortName.size () || !shortName[end].isLetterOrNumber () || shortName.midRef (at, t.size ()) == t) return true;
      }
    return false;
  }

  // Elenchi DXCC «mostra solo» e «nascondi»: separano virgola, punto e virgola e a capo. Anche lo spazio, come prima («DL OK
  // HB9»), ma non dentro un nome di paese: «EU Russia» diventava «EU», la Bielorussia, e «Papua New Guinea» prendeva la Guinea
  inline QStringList parseCountryList (QString const& text, std::function<bool (QString const&)> const& isCountry)
  {
    static QRegularExpression const separators {"[,;\\r\\n]+"};
    QStringList out;
    for (auto const& piece : text.split (separators, Qt::SkipEmptyParts))
      {
        auto const words = piece.simplified ().toUpper ().split (' ', Qt::SkipEmptyParts);
        for (int i = 0; i < words.size ();)
          {
            int n = words.size () - i;   // il nome piu' lungo che comincia qui
            while (n > 1 && !(isCountry && isCountry (words.mid (i, n).join (' ')))) --n;
            out << words.mid (i, n).join (' ');
            i += n;
          }
      }
    return out;
  }
}

#endif
