// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (C7): elenchi Ricercati (W&P) e DXpedition, scelti dall'utente.
// Una voce e' un nominativo esatto (IC8TEM), un prefisso con l'asterisco (3Y*) o il nome
// di un'entita' DXCC tra virgolette ("Bouvet").
#ifndef NBM_LISTS_HPP
#define NBM_LISTS_HPP

#include <QString>
#include <QStringList>

namespace nbm
{
  struct CallList
  {
    QStringList entries;
    bool matches (QString const& call, QString const& entity = {}) const
    {
      auto const c = call.trimmed ().toUpper ();
      if (c.isEmpty ()) return false;
      for (auto const& raw : entries)
        {
          auto const e = raw.trimmed ();
          if (e.isEmpty ()) continue;
          if (e.size () > 2 && e.startsWith ('"') && e.endsWith ('"'))
            {
              if (!entity.isEmpty () && entity.compare (e.mid (1, e.size () - 2), Qt::CaseInsensitive) == 0) return true;
              continue;
            }
          auto const u = e.toUpper ();
          if (u.endsWith ('*') ? c.startsWith (u.left (u.size () - 1)) : c == u) return true;
        }
      return false;
    }
    static QStringList parse (QString const& text)
    {
      QStringList out;
      for (auto const& line : text.split (QRegExp {"[\\n,;]"}, Qt::SkipEmptyParts))
        {
          auto const t = line.trimmed ();
          if (!t.isEmpty () && !out.contains (t, Qt::CaseInsensitive)) out << t;
        }
      return out;
    }
  };

  inline CallList& wantedList () {static CallList l; return l;}
  inline CallList& dxpeditionList () {static CallList l; return l;}
}

#endif
