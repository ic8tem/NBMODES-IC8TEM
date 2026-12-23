// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, IC8TEM: «le caselle di call locatore dxcc che sono un sistema di evidenziazione proveniente dal
// codice di jtdx, oggi non trovano riscontro in nbmodes, non funzionano. mi serve una evidenziazione in corsivo maiuscolo
// ed un colore a scelta dell'utente, così come avviene nel listato di jtdx»): le tre righe nominativi / locatori / paesi
// della vista JTDX. Prima nascondevano (erano le liste «nascondi» della finestra Filtri, che restano li'); ora una
// decodifica che corrisponde a una voce si scrive tutta in corsivo maiuscolo, nel colore scelto (uno solo per le tre
// liste: IC8TEM ha scelto «Uno solo» e «Tutta la riga»).
//  - nominativi: esatti (IC8TEM, anche IC8TEM/P) o con l'asterisco (3Y*, *TEM, IC8*/P); il mittente o il destinatario
//  - locatori: 4 o 6 caratteri, * = jolly (JN*, KN05); il locatore scritto nel messaggio. Una voce di 6 caratteri
//    vale anche per il quadrato di 4 che la contiene, perche' i messaggi FT8 portano solo 4 caratteri
//  - paesi: nome come in cty.dat (Italy) o prefisso (OH, HB9), separati da virgole; il paese del mittente
// Le liste non hanno limite di lunghezza (IC8TEM: «non deve essere limitata a 32000 caratteri (come jtdx)»).
#ifndef NBM_JTDX_HIGHLIGHT_HPP
#define NBM_JTDX_HIGHLIGHT_HPP

#include <QColor>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

namespace nbm
{
  struct JtdxHighlight
  {
    bool callsOn {true};
    bool gridsOn {true};
    bool countriesOn {true};
    QStringList calls;           // maiuscolo
    QStringList grids;           // maiuscolo
    QStringList countries;       // come scritti (nomi o prefissi), maiuscolo
    QStringList countryNames;    // paesi trovati in cty.dat per le voci che sono prefissi (li riempie chi carica)
    QColor color {0xc0, 0x00, 0xc0};   // viola: diverso dai colori delle righe (CQ, mio nominativo, gia' lavorato)

    QSet<QString> exactCalls;
    QVector<QRegularExpression> callPatterns;
    QVector<QRegularExpression> gridPatterns;   // solo le voci con l'asterisco
    QSet<QString> gridPrefixes;  // voci senza asterisco: valgono per ogni locatore che comincia cosi' (JN = JN70, JN70AB)
    QSet<QString> gridSquares;   // primi 4 caratteri delle voci di 6 senza asterisco: il messaggio FT8 ne ha solo 4
    QSet<QString> countrySet;

    static QColor defaultColor () {return {0xc0, 0x00, 0xc0};}

    // nominativi e locatori: separati da virgole, punti e virgola o spazi
    static QStringList parseWords (QString const& text)
    {
      static QRegularExpression const sep {"[,;\\s]+"};
      QStringList out;
      QSet<QString> seen;   // revisione: con decine di migliaia di voci out.contains costava il quadrato
      for (auto const& t : text.split (sep, Qt::SkipEmptyParts))
        {
          auto const u = t.trimmed ().toUpper ();
          if (!u.isEmpty () && !seen.contains (u)) {seen.insert (u); out << u;}
        }
      return out;
    }

    // paesi: separati da virgole o punti e virgola (i nomi possono avere spazi: «United States»). Un pezzo di soli
    // prefissi separati da spazi («I OH SP», come nella finestra Filtri) vale come piu' voci
    static QStringList parseCountries (QString const& text)
    {
      static QRegularExpression const sep {"[,;\\n]+"};
      static QRegularExpression const space {"\\s+"};
      static QRegularExpression const prefix {"^[A-Z0-9]{1,5}$"};
      static QRegularExpression const digit {"[0-9]"};
      QStringList out;
      QSet<QString> seen;
      auto const add = [&out, &seen] (QString const& u) {if (!u.isEmpty () && !seen.contains (u)) {seen.insert (u); out << u;}};
      for (auto const& piece : text.split (sep, Qt::SkipEmptyParts))
        {
          auto const u = piece.simplified ().toUpper ();
          auto const words = u.split (space, Qt::SkipEmptyParts);
          bool allPrefixes = words.size () > 1;
          for (auto const& w : words)
            allPrefixes = allPrefixes && w.contains (prefix) && (w.contains (digit) || w.size () <= 2);
          if (allPrefixes) for (auto const& w : words) add (w);
          else add (u);
        }
      return out;
    }

    // * = qualsiasi sequenza di caratteri; senza asterisco il nominativo esatto o il nominativo base (la parte piu'
    // lunga fra le barre: IC8TEM vale anche per IC8TEM/P e EA8/IC8TEM)
    static QString bareCall (QString const& call_in)
    {
      auto call = call_in.trimmed ().toUpper ();
      call.remove (QLatin1Char {'<'}).remove (QLatin1Char {'>'});
      return call;
    }

    // come Radio::base_callsign: a parita' di lunghezza vince la parte di destra (VP8A/G3AB -> G3AB)
    static QString baseOf (QString const& call)
    {
      if (!call.contains (QLatin1Char {'/'})) return call;
      QString best;
      for (auto const& part : call.split (QLatin1Char {'/'}, Qt::SkipEmptyParts))
        if (part.size () >= best.size ()) best = part;
      return best;
    }

    // un nominativo ha almeno una cifra e una lettera: CQ, QRZ, DE, TU non si confrontano (il destinatario puo'
    // essere «CQ»; con la voce * o C* la riga si sarebbe colorata sempre)
    static bool looksLikeCall (QString const& call)
    {
      bool digit = false, letter = false;
      for (auto const c : call)
        {
          if (c.isDigit ()) digit = true;
          else if (c.isLetter ()) letter = true;
        }
      return digit && letter;
    }

    static QRegularExpression wildcard (QString const& entry, bool prefixOnly)
    {
      auto re = QRegularExpression::escape (entry).replace (QStringLiteral ("\\*"), QStringLiteral (".*"));
      return QRegularExpression {"^" + re + (prefixOnly ? ".*$" : "$")};
    }

    // una volta, dopo aver cambiato le liste: le voci esatte in un insieme, quelle con * come espressioni gia' pronte.
    // Con migliaia di voci ogni decodifica costa una ricerca nell'insieme piu' le sole voci con l'asterisco
    void prepare ()
    {
      exactCalls.clear ();
      callPatterns.clear ();
      gridPatterns.clear ();
      for (auto const& e : calls)
        {
          if (e.contains (QLatin1Char {'*'})) callPatterns << wildcard (e, false);
          else exactCalls.insert (e);
        }
      // come i Filtri: un locatore di 4 caratteri vale anche per i suoi sotto-quadrati
      gridSquares.clear ();
      gridPrefixes.clear ();
      for (auto const& e : grids)
        {
          // revisione: prima una espressione per ogni voce, provate tutte a ogni decodifica (20.000 locatori = 20.000
          // espressioni per riga); ora le voci senza asterisco stanno in un insieme e bastano al piu' 6 ricerche
          if (e.contains (QLatin1Char {'*'})) gridPatterns << wildcard (e, false);
          else gridPrefixes.insert (e);
          // voce 644, revisione: anche con l'asterisco in fondo («KN05A*»), come nei Filtri: il messaggio porta solo 4 caratteri
          if (e.size () > 4 && !e.left (4).contains (QLatin1Char {'*'})) gridSquares.insert (e.left (4));
        }
      countrySet.clear ();
      for (auto const& e : countries) countrySet.insert (e.toUpper ());
      for (auto const& n : countryNames) countrySet.insert (n.toUpper ());
    }

    bool matchesCall (QString const& call_in) const
    {
      if (!callsOn) return false;
      auto const call = bareCall (call_in);
      if (call.isEmpty () || !looksLikeCall (call)) return false;
      auto const base = baseOf (call);
      if (exactCalls.contains (call) || exactCalls.contains (base)) return true;
      // il jolly anche sul nominativo base: 3Y* vale per LA/3Y0J
      for (auto const& re : callPatterns)
        if (re.match (call).hasMatch () || (base != call && re.match (base).hasMatch ())) return true;
      return false;
    }

    bool matchesGrid (QString const& grid_in) const
    {
      if (!gridsOn) return false;
      auto const grid = grid_in.trimmed ().toUpper ();
      if (grid.size () < 4) return false;
      if (grid.size () == 4 && gridSquares.contains (grid)) return true;   // voce KN05AB, messaggio KN05
      for (int n = 1; n <= grid.size (); ++n) if (gridPrefixes.contains (grid.left (n))) return true;
      for (auto const& re : gridPatterns) if (re.match (grid).hasMatch ()) return true;
      return false;
    }

    // name e prefix: il paese del mittente (cty.dat, nome e prefisso principale). shortName: il nome abbreviato che
    // l operatore vede a destra della riga (cty.dat dice «Fed. Rep. of Germany», lo schermo «Germany»): vale anche quello
    bool matchesCountry (QString const& name, QString const& prefix, QString const& shortName = {}) const
    {
      if (!countriesOn) return false;
      return (!name.isEmpty () && countrySet.contains (name.toUpper ()))
          || (!shortName.isEmpty () && countrySet.contains (shortName.toUpper ()))
          || (!prefix.isEmpty () && countrySet.contains (prefix.toUpper ()));
    }

    bool any () const
    {
      return (callsOn && !calls.isEmpty ()) || (gridsOn && !grids.isEmpty ()) || (countriesOn && !countries.isEmpty ());
    }
  };

  inline JtdxHighlight& jtdxHighlight () {static JtdxHighlight h; return h;}
}

#endif
