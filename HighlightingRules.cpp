#include "HighlightingRules.hpp"

#include <QSet>
#include <QStringList>

namespace HighlightingRules
{
  namespace
  {
    // True if `token` + `delimiter` occurs in `entries` starting at the
    // beginning of the string or right after a previous entry's own ','
    // or ';' terminator -- so an unrelated, longer configured entry (e.g.
    // "AK1ABC,") can't spuriously match as a substring tail of a lookup
    // for "K1ABC", and so the first entry in a list matches even when (per
    // the documented format, e.g. "VK;ZL;T88;") it has no delimiter before it.
    //
    // IC8TEM-Claude (16/12, voce 447 A7, IC8TEM: «Sì, fai la A7»): prima si compilava un'espressione regolare nuova a ogni
    // controllo, 5 per nominativo e per colore: 1,3-1,6 ms a riga decodificata con l'evidenziazione arancio/blu accesa,
    // 4-7,5 ms con liste da 32.000 caratteri (voce 444). Ora la lista si spezza una volta sola, quando cambia, nei pezzi
    // che iniziano all'inizio o dopo ',' o ';' e finiscono col primo ',' o ';' (pezzo -> separatore che lo chiude).
    // Stesso risultato della regex "(?:^|[,;])TOKEN," per ogni token senza ',' e ';' (nominativi e prefissi non ne
    // hanno): il token sta all'inizio di un pezzo, e il separatore subito dopo c'e' solo se il pezzo e' proprio il token.
    // test_highlighting_rules confronta vecchio e nuovo su liste casuali
    struct Parsed
    {
      QString source;
      QSet<QString> comma;      // pezzi chiusi da ','
      QSet<QString> semicolon;  // pezzi chiusi da ';'
      QSet<QString> directional;  // matchesDirectionalCall: voci fra virgole, senza spazi, in minuscolo per Unicode
    };

    Parsed const& parsed (QString const& entries)
    {
      // due liste (arancio e blu) a ogni riga: due posti, il piu' vecchio si riusa
      thread_local Parsed cache[2];
      thread_local int next = 0;
      for (auto const& c : cache)
        if (c.source.isSharedWith (entries) || c.source == entries) return c;   // vuota == nulla: insiemi vuoti, giusto
      auto & p = cache[next];
      next = 1 - next;
      p = Parsed {};
      p.source = entries;
      int start = 0;
      for (int i = 0; i < entries.size (); ++i)
        {
          QChar const ch = entries.at (i);
          if (ch == QLatin1Char (',') || ch == QLatin1Char (';'))
            {
              (ch == QLatin1Char (',') ? p.comma : p.semicolon).insert (entries.mid (start, i - start));
              start = i + 1;
            }
        }
      for (auto const& entry : entries.split (','))
        p.directional.insert (entry.trimmed ().toCaseFolded ());
      return p;
    }

    bool containsDelimitedToken (QString const& entries, QString const& token, QChar delimiter)
    {
      if (token.contains (QLatin1Char (',')) || token.contains (QLatin1Char (';')))
        {
          // mai con nominativi veri: si resta alla ricerca di prima, senza regex
          QString const needle = token + delimiter;
          for (int at = entries.indexOf (needle); at >= 0; at = entries.indexOf (needle, at + 1))
            if (at == 0 || entries.at (at - 1) == QLatin1Char (',') || entries.at (at - 1) == QLatin1Char (';')) return true;
          return false;
        }
      auto const& p = parsed (entries);
      return (delimiter == QLatin1Char (',') ? p.comma : p.semicolon).contains (token);
    }
  }

  bool matchesDirectionalCall (QString const& configured_entries,
                               QString const& directional_call)
  {
    auto const wanted = directional_call.trimmed ();
    if (wanted.isEmpty ()) return false;
    // voce 447 A7: voci preparate una volta (prima split della lista intera a ogni CQ). Il confronto senza maiuscole
    // di Qt piega ogni carattere come toCaseFolded ()
    return parsed (configured_entries).directional.contains (wanted.toCaseFolded ());
  }

  bool matchesCallsignPrefix (QString const& configured_entries, QString const& call)
  {
    if (call.size () < 3) return false;

    bool const matched =
      containsDelimitedToken (configured_entries, call, ',')
      || containsDelimitedToken (configured_entries, call.left (3), ';')
      || containsDelimitedToken (configured_entries, call.left (2), ';')
      || (containsDelimitedToken (configured_entries, call.left (1), ';') && call.at (1).isDigit ())
      || containsDelimitedToken (configured_entries, call.left (1) + "*", ';');
    if (!matched) return false;

    return !configured_entries.contains ("!" + call.left (2) + "!")
        && !configured_entries.contains ("!" + call.left (3) + "!");
  }
}
