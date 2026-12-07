// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (7/12, IC8TEM: «vedo più semplice l'uso del file jtdx.ini come sintesi. studia un modo per
// revisionare il file ini, che poi diviene operativo quando si installa una versione nuova»; risposte: «tutto
// quello che memorizzi come dati», «anche chi aggiorna da file vecchi»).
//
// File di impostazioni di serie: defaults/nbmodes-defaults.ini (dentro il programma, :/nbm/defaults/...).
// Righe «chiave = valore ; commento». [Revisione] numero = N. Le chiavi sono quelle di NBMODES (QSettings),
// piu' due forme per i colori delle decodifiche:
//     colore.chiaro.<Tipo>.sfondo|testo = #rrggbb   (Tipo = nome Highlight: DXCC, GridBand, CQ, MyCall, Tx…)
//     acceso.<Tipo> = true|false                    (casella «controlla ed evidenzia» / «per banda»)
// Valori: true/false, numeri, #rrggbb (colore), testo. Un «!» davanti alla chiave = obbligatoria: vale anche
// se l'operatore l'aveva cambiata.
// Regola: a una revisione nuova si applica ogni voce che l'operatore non ha mai cambiato: la chiave non c'e',
// oppure vale ancora quello che la revisione precedente aveva messo (NBM/Defaults/Applied/<chiave>).
// Funzioni pure, provate da test_nbm_defaults.
#ifndef NBM_DEFAULTS_HPP
#define NBM_DEFAULTS_HPP

#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>

namespace nbm
{
  namespace defaults
  {
    struct Entry
    {
      QString key;
      QString value;     // testo del file (gia' senza commento)
      bool forced {false};
      int line {0};
    };

    struct File
    {
      int revision {0};
      QList<Entry> entries;
      QStringList errors;   // righe che non si capiscono (numero: testo)
    };

    inline File parse (QString const& text)
    {
      File f;
      QString section;
      int n = 0;
      for (auto raw : text.split (QLatin1Char ('\n')))
        {
          ++n;
          auto line = raw;
          int const c = line.indexOf (QLatin1Char (';'));
          if (c >= 0) line = line.left (c);
          line = line.trimmed ();
          if (line.isEmpty () || line.startsWith (QLatin1Char ('#'))) continue;
          if (line.startsWith (QLatin1Char ('[')) && line.endsWith (QLatin1Char (']')))
            {
              section = line.mid (1, line.size () - 2).trimmed ();
              continue;
            }
          int const eq = line.indexOf (QLatin1Char ('='));
          if (eq <= 0) {f.errors << QStringLiteral ("%1: %2").arg (n).arg (raw.trimmed ()); continue;}
          Entry e;
          e.key = line.left (eq).trimmed ();
          e.value = line.mid (eq + 1).trimmed ();
          e.line = n;
          if (section.compare (QLatin1String ("Revisione"), Qt::CaseInsensitive) == 0)
            {
              if (e.key.compare (QLatin1String ("numero"), Qt::CaseInsensitive) == 0) f.revision = e.value.toInt ();
              continue;
            }
          if (e.key.startsWith (QLatin1Char ('!'))) {e.forced = true; e.key = e.key.mid (1).trimmed ();}
          if (e.key.isEmpty ()) {f.errors << QStringLiteral ("%1: %2").arg (n).arg (raw.trimmed ()); continue;}
          f.entries << e;
        }
      return f;
    }

    // valore del file nel tipo giusto: bool, intero, decimale, colore, testo
    inline QVariant typed (QString const& v)
    {
      auto const l = v.toLower ();
      if (l == QLatin1String ("true") || l == QLatin1String ("false")) return l == QLatin1String ("true");
      if (v.startsWith (QLatin1Char ('#')) && (v.size () == 7 || v.size () == 9))
        {
          QColor const c {v};
          if (c.isValid ()) return c;
        }
      bool ok = false;
      int const i = v.toInt (&ok);
      if (ok) return i;
      double const d = v.toDouble (&ok);
      if (ok && v.contains (QLatin1Char ('.'))) return d;
      return v;
    }

    // confronto tollerante fra quello che c'e' e quello del file (QSettings rende spesso stringhe)
    inline bool same (QVariant const& a, QVariant const& b)
    {
      if (!a.isValid () || !b.isValid ()) return a.isValid () == b.isValid ();
      QColor const ca = a.value<QColor> (), cb = b.value<QColor> ();
      if (b.userType () == QMetaType::QColor || a.userType () == QMetaType::QColor)
        return ca.isValid () && cb.isValid () ? ca == cb : a.toString ().compare (b.toString (), Qt::CaseInsensitive) == 0;
      if (b.userType () == QMetaType::Bool) return a.toBool () == b.toBool () && (a.toString () == QLatin1String ("true") || a.toString () == QLatin1String ("false") || a.userType () == QMetaType::Bool);
      return a.toString () == b.toString ();
    }

    // si applica? current = valore attuale (non valido se la chiave non c'e'); lastApplied = quello messo dalla
    // revisione precedente (non valido se mai messo)
    inline bool shouldApply (Entry const& e, QVariant const& current, QVariant const& lastApplied)
    {
      if (e.forced) return true;
      if (!current.isValid ()) return true;                   // mai scelto dall'operatore
      if (lastApplied.isValid () && same (current, lastApplied)) return true;   // ancora quello di serie
      return false;
    }
  }
}

#endif
