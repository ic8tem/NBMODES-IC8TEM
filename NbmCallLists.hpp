#ifndef NBM_CALL_LISTS_HPP_
#define NBM_CALL_LISTS_HPP_
// NBMODES-IC8TEM: confronto esatto con ignore.list (una voce "CALL," per riga).
// Prima si usava list.contains(call + ","), che trova anche WK1ABC cercando K1ABC.
#include <QString>
#include <QStringList>
#include <QRegularExpression>
#include "Radio.hpp"

inline bool nbm_ignore_has_exact (QString const& list, QString const& call)
{
  if (call.isEmpty () || list.isEmpty ()) return false;
  QString const key = call + ',';
  int from = 0;
  while ((from = list.indexOf (key, from)) >= 0)
    {
      if (from == 0 || list.at (from - 1) == '\n' || list.at (from - 1) == '\r'
          || list.at (from - 1) == ',' || list.at (from - 1) == ' ')
        return true;
      from += key.size ();
    }
  return false;
}

// IC8TEM-Claude (28/12, voce 800, IC8TEM: «crea commit e compila» sulle idee dello studio di Signal DX, K9CJS): asterisco nella
// lista degli ignorati: K1* = tutti quelli che cominciano per K1, *XYZ = che finiscono per XYZ. Con meno di due lettere o cifre
// («*», «K*») la voce non vale: nasconderebbe quasi tutto
inline bool nbm_ignore_pattern_ok (QString const& entry)
{
  int n = 0;
  for (auto const c : entry) if (c.isLetterOrNumber ()) ++n;
  return n >= 2;
}

inline bool nbm_ignore_glob (QString const& pattern, QString const& call)
{
  auto const parts = pattern.split ('*');
  if (parts.size () < 2) return pattern == call;
  if (!call.startsWith (parts.first ())) return false;
  int at = parts.first ().size ();
  for (int i = 1; i + 1 < parts.size (); ++i)
    {
      if (parts[i].isEmpty ()) continue;
      int const p = call.indexOf (parts[i], at);
      if (p < 0) return false;
      at = p + parts[i].size ();
    }
  return call.size () - at >= parts.last ().size () && call.endsWith (parts.last ());
}

inline bool nbm_ignore_has_pattern (QString const& list, QString const& call, QString const& base)
{
  if (call.isEmpty () || !list.contains ('*')) return false;   // senza asterischi (quasi sempre) costa una scansione
  static QRegularExpression const separators {QStringLiteral ("[,;\\s]+")};
  for (auto const& raw : list.split (separators, Qt::SkipEmptyParts))
    {
      if (!raw.contains ('*')) continue;
      auto const entry = raw.toUpper ();
      if (nbm_ignore_pattern_ok (entry) && (nbm_ignore_glob (entry, call) || nbm_ignore_glob (entry, base))) return true;
    }
  return false;
}

// Nessun limite di lunghezza (è un file), i nominativi barrati sono ammessi.
// IC8TEM nell'elenco esclude anche IC8TEM/P, F/IC8TEM...; IC8TEM/P esclude solo IC8TEM/P.
inline bool nbm_ignore_has (QString const& list, QString const& call)
{
  if (nbm_ignore_has_exact (list, call)) return true;
  QString base = call;
  if (call.contains ('/'))
    {
      base = Radio::base_callsign (call);
      if (base != call && nbm_ignore_has_exact (list, base)) return true;
    }
  return nbm_ignore_has_pattern (list, call, base);
}
#endif
