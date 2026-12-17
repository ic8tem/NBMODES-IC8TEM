// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 465, IC8TEM: «i nomi dei paesi ricercati vanno secondo i prefissi, compreso della lista
// wae (is0 it9)»): JTDX scrive i paesi (Wanted e filtro per paese) col prefisso (S0, IS0, IT9, JD1/O); NBMODES li
// vuole per nome fra virgolette nei Ricercati («"Sicily"») e per prefisso principale nei Filtri. Qui un lettore
// minimo del cty.dat (solo nomi, prefisso principale, entita' WAE e prefissi alias) e la conversione, senza
// AD1CCty e senza Configuration: si usa durante l'importazione e nelle prove con un cty.dat finto o vero.
#ifndef NBM_CTY_PREFIX_HPP
#define NBM_CTY_PREFIX_HPP

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

namespace nbm
{
  namespace cty
  {
    struct Entity
    {
      QString name;      // «Sicily»
      QString primary;   // «IT9» (senza l'asterisco delle WAE)
      bool wae {false};  // solo WAE (asterisco nel cty.dat)
    };

    struct Table
    {
      QVector<Entity> entities;
      QHash<QString, int> byPrimary;   // prefisso principale maiuscolo -> indice
      QHash<QString, int> byAlias;     // prefisso alias maiuscolo -> indice (a parita' vince l'entita' WAE)
      bool isEmpty () const {return entities.isEmpty ();}
    };

    // il testo del cty.dat: «Nome: CQ: ITU: Cont: Lat: Lon: UTC: Prefisso:» poi gli alias fino al «;»
    inline Table parse (QString const& text)
    {
      Table t;
      int current = -1;
      for (auto const& raw : text.split ('\n'))
        {
          auto const line = raw.trimmed ();
          if (line.isEmpty ()) continue;
          if (!raw.startsWith (' ') && !raw.startsWith ('\t') && line.count (':') >= 8)
            {
              auto const f = line.split (':');
              Entity e;
              e.name = f[0].trimmed ();
              auto p = f[7].trimmed ();
              e.wae = p.startsWith ('*');
              if (e.wae) p.remove (0, 1);
              e.primary = p;
              if (e.name.isEmpty () || p.isEmpty ()) {current = -1; continue;}
              current = t.entities.size ();
              t.entities << e;
              if (!t.byPrimary.contains (p.toUpper ())) t.byPrimary.insert (p.toUpper (), current);
              continue;
            }
          if (current < 0) continue;
          for (auto a : line.split (',', Qt::SkipEmptyParts))
            {
              a = a.trimmed ();
              bool const end = a.endsWith (';');
              if (end) a.chop (1);
              // «=IT9AAK/0» e' un nominativo esatto, non un prefisso; «JT2[33]» ha le zone fra parentesi
              if (!a.isEmpty () && !a.startsWith ('='))
                {
                  int cut = a.size ();
                  for (char const c : {'(', '[', '<', '{', '~'})
                    {
                      int const i = a.indexOf (QLatin1Char (c));
                      if (i >= 0 && i < cut) cut = i;
                    }
                  auto const key = a.left (cut).trimmed ().toUpper ();
                  if (!key.isEmpty ())
                    {
                      auto const old = t.byAlias.constFind (key);
                      if (old == t.byAlias.cend () || (t.entities[current].wae && !t.entities[*old].wae))
                        t.byAlias.insert (key, current);
                    }
                }
              if (end) current = -1;
            }
        }
      return t;
    }

    // il paese di un prefisso scritto come in JTDX. Prima il prefisso principale (S0, IT9, R1FJ), poi la forma di
    // JTDX con la cifra («JD1/O» = «JD/o» del cty.dat), poi il prefisso alias piu' lungo (IS0 -> Sardinia, I8 -> Italy).
    // -1 se non si trova
    inline int find (Table const& t, QString prefix)
    {
      prefix = prefix.trimmed ().toUpper ();
      prefix.remove ('"');
      prefix.remove ('*');   // voce 461: il filtro paesi di JTDX scrive le WAE come nel cty.dat («*IT9», «*TA1»)
      if (prefix.isEmpty () || t.isEmpty ()) return -1;
      auto const p = t.byPrimary.constFind (prefix);
      if (p != t.byPrimary.cend ()) return *p;
      auto const slash = prefix.indexOf ('/');
      if (slash > 0)
        {
          auto base = prefix.left (slash);
          while (!base.isEmpty () && base.at (base.size () - 1).isDigit ()) base.chop (1);
          auto const q = t.byPrimary.constFind (base + prefix.mid (slash));
          if (q != t.byPrimary.cend ()) return *q;
          return -1;   // un «/» che non e' un prefisso principale: meglio scartarlo che indovinare
        }
      for (int n = prefix.size (); n > 0; --n)
        {
          auto const a = t.byAlias.constFind (prefix.left (n));
          if (a != t.byAlias.cend ()) return *a;
        }
      return -1;
    }
  }
}

#endif
