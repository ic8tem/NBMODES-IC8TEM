// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (C7): elenchi Ricercati (W&P) e DXpedition, scelti dall'utente.
// Una voce e' un nominativo esatto (IC8TEM), un prefisso con l'asterisco (3Y*) o il nome
// di un'entita' DXCC tra virgolette ("Bouvet").
// IC8TEM-Claude (4/12, JTDX-2): oppure un locatore di 4 caratteri (JN70). removeLogged toglie
// nominativo, entita' e locatore dopo un QSO loggato; i prefissi con * restano, come in JTDX.
#ifndef NBM_LISTS_HPP
#define NBM_LISTS_HPP

#include <QString>
#include <QStringList>

namespace nbm
{
  struct CallList
  {
    QStringList entries;

    // IC8TEM-Claude (4/12, JTDX-2): voce locatore = 2 lettere A-R e 2 cifre (mai un nominativo valido)
    static bool isGrid (QString const& e)
    {
      if (e.size () != 4) return false;
      auto const a = e[0].toUpper (), b = e[1].toUpper ();
      return a >= 'A' && a <= 'R' && b >= 'A' && b <= 'R' && e[2].isDigit () && e[3].isDigit ();
    }

    bool matches (QString const& call, QString const& entity = {}, QString const& grid = {}) const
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
          if (isGrid (e))
            {
              if (grid.size () >= 4 && grid.left (4).compare (e, Qt::CaseInsensitive) == 0) return true;
              continue;
            }
          auto const u = e.toUpper ();
          if (u.endsWith ('*') ? c.startsWith (u.left (u.size () - 1)) : c == u) return true;
        }
      return false;
    }

    // IC8TEM-Claude (4/12, JTDX-2): dopo il log del QSO toglie le voci "consumate": il nominativo
    // (esatto o base, es. F/IC8TEM e IC8TEM), l'entita' tra virgolette e il locatore (primi 4
    // caratteri). I prefissi con * restano. Ritorna quante voci ha tolto (elencate in *removed).
    int removeLogged (QString const& call, QString const& baseCall, QString const& entity
                      , QString const& grid, QStringList * removed = nullptr)
    {
      auto const c = call.trimmed ();
      auto const b = baseCall.trimmed ();
      auto const g = grid.trimmed ().left (4);
      int n = 0;
      for (int i = entries.size () - 1; i >= 0; --i)
        {
          auto const e = entries[i].trimmed ();
          bool hit = false;
          if (e.size () > 2 && e.startsWith ('"') && e.endsWith ('"'))
            hit = !entity.isEmpty () && entity.compare (e.mid (1, e.size () - 2), Qt::CaseInsensitive) == 0;
          else if (isGrid (e))
            hit = g.size () == 4 && g.compare (e, Qt::CaseInsensitive) == 0;
          else if (!e.isEmpty () && !e.endsWith ('*'))
            hit = (!c.isEmpty () && e.compare (c, Qt::CaseInsensitive) == 0)
                  || (!b.isEmpty () && e.compare (b, Qt::CaseInsensitive) == 0);
          if (!hit) continue;
          if (removed) removed->prepend (e);
          entries.removeAt (i);
          ++n;
        }
      return n;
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
