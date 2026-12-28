#ifndef NBM_HEADER_FIT_HPP_
#define NBM_HEADER_FIT_HPP_

#include <QString>

// IC8TEM-Claude (17/12, voce 478, IC8TEM: «la pillola profilo la metterei nel fascione blu ... se si decide di non far
// comparire bande e modi, deve comunque comparire un menu a tendina per scelta di bande e modi nel fascione blu»):
// quali pezzi stanno nella barra blu in alto (titolo, ☰ Menu, Fox/Hound, Apri spettro, Apri display MS) e quali no,
// data la larghezza. Solo numeri (niente widget): si prova in tests/unit/common/test_nbm_header_fit.cpp.
//
// Ordine di rinuncia quando non c'e' posto:
//   1. il sottotitolo («narrow-band digital modes ...»), che e' solo un'etichetta;
//   2. voce 801: il pulsante «Fox/Hound» si accorcia in «Fox» (accanto ci sono sempre H e SH);
//   3. le etichette «Modo» e «Banda» davanti alle tendine;
//   4. la pillola del profilo (resta ☰ › Profili e il pulsante nella barra di stato, voce 440).
// Voce 568 (IK0NHT, scelta facoltativa, spenta di serie): le voci del menu in orizzontale accanto a «☰ Menu». Stanno solo se ci
// stanno tutte intere: cede prima il sottotitolo, poi le voci tutte insieme, e la barra torna quella di sempre.
// Le tendine Modo e Banda, quando le righe sono nascoste, restano SEMPRE: sono l'unico modo di scegliere modo e banda
// dalla finestra.

namespace nbm
{
  namespace headerfit
  {
    // larghezze in pixel dei pezzi della barra (0 = non c'e')
    struct Widths
    {
      int title {0};      // «NBMODES-IC8TEM» col suo margine
      int subtitle {0};   // il sottotitolo a due righe
      int menus {0};      // i menu della barra (in pratica «☰ Menu»)
      int menuRow {0};    // voce 568: le voci del menu in orizzontale (0 = l'operatore non le ha chieste)
      int buttons {0};    // Fox/Hound, Apri spettro, Apri display MS
      int profile {0};    // pillola del profilo e «+»
      int combos {0};     // tendine Modo e Banda con le loro etichette (e «Stato» quando sta qui)
      int labels {0};     // di cui le sole etichette «Modo» e «Banda»
      int dxpedSave {0};  // voce 801: di cui, nei pulsanti, quanto si risparmia col pulsante Fox/Hound corto
    };

    struct Plan
    {
      bool subtitle {true};
      bool menuRow {false};
      bool labels {true};   // etichette «Modo» e «Banda» davanti alle tendine
      bool profile {false};
      bool combos {false};
      bool dxpedShort {false};   // voce 801
    };

    // available: larghezza della barra dei menu; wantProfile: la vista chiede la pillola (normale, JTDX); rowsHidden: le
    // righe Modo e Banda sono nascoste, quindi servono le tendine
    inline Plan plan (int available, Widths const& w, bool wantProfile, bool rowsHidden)
    {
      Plan p;
      p.profile = wantProfile;
      p.combos = rowsHidden;
      auto const total = [&] (Plan const& q) {
          return w.title + (q.subtitle ? w.subtitle : 0) + w.menus + w.buttons - (q.dxpedShort ? w.dxpedSave : 0)
              + (q.profile ? w.profile : 0) + (q.combos ? w.combos - (q.labels ? 0 : w.labels) : 0);
        };
      if (w.menuRow > 0)
        for (bool subtitle : {true, false})
          {
            Plan q {p};
            q.subtitle = subtitle;
            q.menuRow = true;
            if (total (q) + w.menuRow <= available) return q;
            if (subtitle || w.dxpedSave <= 0) continue;
            q.dxpedShort = true;
            if (total (q) + w.menuRow <= available) return q;
          }
      if (!wantProfile && !rowsHidden)   // niente di nuovo da mettere: la barra resta com'era
        {
          p.dxpedShort = w.dxpedSave > 0 && total (p) > available;
          return p;
        }
      if (total (p) <= available) return p;
      p.subtitle = false;
      if (total (p) <= available) return p;
      p.dxpedShort = w.dxpedSave > 0;
      if (p.dxpedShort && total (p) <= available) return p;
      p.labels = false;   // le tendine si capiscono dal fumetto e dal contenuto («FT8», «2 m»)
      if (total (p) <= available) return p;
      p.profile = false;
      return p;
    }

    // IC8TEM-Claude (17/12, voce 478, IC8TEM: «Nascoste sotto 1100 px»): di serie, con la finestra sotto i 1100 px le righe
    // Modo e Banda partono nascoste (tendine nella barra blu); da 1100 px in su si vedono. Se l'operatore sceglie a mano
    // «mostra» o «nascondi» vale la sua scelta a ogni larghezza. Chiave NBM/Layout/ModeBandRows: «auto» (o assente), «show»,
    // «hide»
    namespace rows
    {
      constexpr int autoWidth = 1100;
      enum class Choice {Automatic, Show, Hide};

      inline Choice choiceFrom (QString const& text)
      {
        auto const t = text.trimmed ().toLower ();
        if (t == QLatin1String ("show") || t == QLatin1String ("true")) return Choice::Show;
        if (t == QLatin1String ("hide") || t == QLatin1String ("false")) return Choice::Hide;
        return Choice::Automatic;
      }

      inline QString textOf (Choice c)
      {
        return c == Choice::Show ? QStringLiteral ("show") : c == Choice::Hide ? QStringLiteral ("hide") : QStringLiteral ("auto");
      }

      inline bool shown (Choice c, int windowWidth)
      {
        return c == Choice::Show || (c == Choice::Automatic && windowWidth >= autoWidth);
      }
    }
  }
}

#endif
