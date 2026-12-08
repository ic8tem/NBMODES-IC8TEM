#ifndef NBM_KEYWORD_FILTERS_HPP
#define NBM_KEYWORD_FILTERS_HPP

// IC8TEM-Claude (8/12, voce 65 «Finestra Filtri unica»): i filtri che stavano solo nella linguetta Filtri di WSJT-X
// (parole chiave rifiuta / accetta / passa sempre, territori 1-4, tre opzioni) ora si impostano nella finestra Filtri
// di NBMODES. Le chiavi salvate restano quelle di WSJT-X (gruppo «Configuration»): chi aggiorna ritrova i suoi filtri.
// Le 12 caselle per lista diventano un campo unico: si uniscono con la virgola e si ridividono quando si salva;
// se le parole sono piu' di 12, l'ultima casella le tiene tutte separate da virgola e expand() le riapre.

#include <QSettings>
#include <QString>
#include <QStringList>

namespace nbm
{
  struct KeywordFilters
  {
    static int constexpr boxes = 12;
    static int constexpr territories = 4;

    QStringList black;       // Blacklist1..12 «nascondi»
    QStringList white;       // Whitelist1..12 «mostra solo»
    QStringList pass;        // Pass1..12 «passa sempre»
    QStringList territory;   // Territory1..4
    bool blacklisted {false};      // Blacklisted
    bool whitelisted {false};      // Whitelisted
    bool alwaysPass {false};       // AlwaysPass
    bool waitPounceOnly {false};   // FiltersForWaitAndPounceOnly
    bool word2 {false};            // FiltersForWord2
    bool twoDays {false};          // TwoDays

    KeywordFilters ()
      : black (pad ({}, boxes)), white (pad ({}, boxes)), pass (pad ({}, boxes)), territory (pad ({}, territories))
    {
    }

    static QStringList pad (QStringList l, int n)
    {
      while (l.size () < n) l << QString {};
      while (l.size () > n) l.removeLast ();
      return l;
    }

    // le 12 caselle -> un campo «A, B, C» (le vuote si saltano)
    static QString joinBoxes (QStringList const& boxes_in)
    {
      return expand (boxes_in).join (QStringLiteral (", "));
    }

    // il campo -> 12 caselle in maiuscolo; dalla dodicesima in poi tutto nell'ultima, separato da virgola
    static QStringList splitToBoxes (QString const& text, int n = boxes)
    {
      QStringList words;
      for (auto const& w : text.split (QLatin1Char (','), Qt::SkipEmptyParts))
        {
          auto const t = w.trimmed ().toUpper ();
          if (!t.isEmpty ()) words << t;
        }
      QStringList out;
      for (int i = 0; i < n - 1 && i < words.size (); ++i) out << words[i];
      if (words.size () >= n) out << words.mid (n - 1).join (QStringLiteral (", "));
      return pad (out, n);
    }

    // le caselle come parole da cercare: una casella con virgole vale piu' parole
    static QStringList expand (QStringList const& boxes_in)
    {
      QStringList out;
      for (auto const& b : boxes_in)
        for (auto const& w : b.split (QLatin1Char (','), Qt::SkipEmptyParts))
          {
            auto const t = w.trimmed ();
            if (!t.isEmpty ()) out << t;
          }
      return out;
    }

    // lettura e scrittura con le chiavi di sempre; il gruppo («Configuration») lo apre chi chiama
    void load (QSettings const& s)
    {
      auto list = [&s] (QString const& key, int n) {
          QStringList l;
          for (int i = 1; i <= n; ++i) l << s.value (key + QString::number (i), QString {}).toString ();
          return l;
        };
      black = list (QStringLiteral ("Blacklist"), boxes);
      white = list (QStringLiteral ("Whitelist"), boxes);
      pass = list (QStringLiteral ("Pass"), boxes);
      territory = list (QStringLiteral ("Territory"), territories);
      blacklisted = s.value (QStringLiteral ("Blacklisted"), false).toBool ();
      whitelisted = s.value (QStringLiteral ("Whitelisted"), false).toBool ();
      alwaysPass = s.value (QStringLiteral ("AlwaysPass"), false).toBool ();
      waitPounceOnly = s.value (QStringLiteral ("FiltersForWaitAndPounceOnly"), false).toBool ();
      word2 = s.value (QStringLiteral ("FiltersForWord2"), false).toBool ();
      twoDays = s.value (QStringLiteral ("TwoDays"), false).toBool ();
    }

    void save (QSettings & s) const
    {
      auto list = [&s] (QString const& key, QStringList const& l, int n) {
          auto const p = pad (l, n);
          for (int i = 1; i <= n; ++i) s.setValue (key + QString::number (i), p[i - 1]);
        };
      list (QStringLiteral ("Blacklist"), black, boxes);
      list (QStringLiteral ("Whitelist"), white, boxes);
      list (QStringLiteral ("Pass"), pass, boxes);
      list (QStringLiteral ("Territory"), territory, territories);
      s.setValue (QStringLiteral ("Blacklisted"), blacklisted);
      s.setValue (QStringLiteral ("Whitelisted"), whitelisted);
      s.setValue (QStringLiteral ("AlwaysPass"), alwaysPass);
      s.setValue (QStringLiteral ("FiltersForWaitAndPounceOnly"), waitPounceOnly);
      s.setValue (QStringLiteral ("FiltersForWord2"), word2);
      s.setValue (QStringLiteral ("TwoDays"), twoDays);
    }
  };
}

#endif
