// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G4 popup 13): filtri DXCC, quadrati e continenti sulle decodifiche.
// Le righe filtrate non si mostrano in Attivita' di banda ma restano in ALL.TXT; le righe
// per il mio nominativo passano sempre.
#ifndef NBM_FILTERS_HPP
#define NBM_FILTERS_HPP

#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>

namespace nbm
{
  struct DecodeFilter
  {
    bool enabled {false};
    QSet<QString> continents;   // ammessi (EU, AF...); vuoto = tutti
    // IC8TEM-Claude (6/12, JTDX-2 «nascondi il proprio continente», COMMIT-MANCANTI voce 37): come JTDX
    // nasconde le stazioni del continente del mio nominativo, che segue il nominativo se cambia
    bool hideMyContinent {false};
    QString myContinent;        // dal mio nominativo (cty.dat), es. "EU"; vuoto = sconosciuto, non nasconde
    QStringList dxccYes;        // nome o prefisso principale; vuoto = tutti
    QStringList dxccNo;
    QStringList gridYes;        // 4 o 6 caratteri, * = jolly; vuoto = tutti
    QStringList gridNo;
    bool onlyNew {false};       // solo nuovi DXCC o quadrati sulla banda
    bool forDecodes {true};
    bool forCluster {true};
    bool forWaitPounce {false};
    bool forSounds {false};

    static QStringList parseList (QString const& text)
    {
      QStringList out;
      for (auto t : text.split (QRegularExpression {"[,;\\s]+"}, Qt::SkipEmptyParts))
        out << t.trimmed ().toUpper ();
      return out;
    }

    static bool gridMatches (QString const& pattern, QString const& grid)
    {
      if (grid.size () < 4) return false;
      auto const p = pattern.toUpper ();
      auto const g = grid.toUpper ();
      auto re = QRegularExpression::escape (p).replace ("\\*", ".*");
      // un quadrato a 4 caratteri vale anche per i suoi sotto-quadrati
      return QRegularExpression {"^" + re + (p.contains ('*') ? "$" : ".*$")}.match (g).hasMatch ();
    }

    static bool dxccMatches (QStringList const& list, QString const& name, QString const& prefix)
    {
      for (auto const& e : list)
        if (!e.isEmpty () && (e.compare (name, Qt::CaseInsensitive) == 0
                              || e.compare (prefix, Qt::CaseInsensitive) == 0))
          return true;
      return false;
    }

    // true = la riga si mostra. grid puo' essere vuoto (messaggio senza locatore):
    // in quel caso i filtri sui quadrati "si" non la scartano.
    bool accept (QString const& grid, QString const& continent, QString const& dxccName,
                 QString const& dxccPrefix, bool newOnBand) const
    {
      if (!enabled) return true;
      if (hideMyContinent && !myContinent.isEmpty () && !continent.isEmpty ()
          && continent.compare (myContinent, Qt::CaseInsensitive) == 0)
        return false;
      if (!continents.isEmpty () && !continent.isEmpty () && !continents.contains (continent.toUpper ()))
        return false;
      if (!dxccYes.isEmpty () && !dxccMatches (dxccYes, dxccName, dxccPrefix)) return false;
      if (dxccMatches (dxccNo, dxccName, dxccPrefix)) return false;
      if (!grid.isEmpty ())
        {
          if (!gridYes.isEmpty ())
            {
              bool any {false};
              for (auto const& p : gridYes) any = any || gridMatches (p, grid);
              if (!any) return false;
            }
          for (auto const& p : gridNo) if (gridMatches (p, grid)) return false;
        }
      if (onlyNew && !newOnBand) return false;
      return true;
    }
  };
}

#endif
