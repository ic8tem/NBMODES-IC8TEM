// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 456, IK0NHT: «riesce a fare il layout stile jtdx anche per gli schermi da 15'? ... Rimane il
// fatto che ci sono ancora spazi vuoti che si possono ottimizzare»): misure della vista JTDX a tre colonne.
// Attività di banda | Frequenza RX | comandi, le due colonne di decodifiche alte quanto la finestra (come in JTDX, affiancate).
// Funzione pura, senza widget: prova test_nbm_jtdx_fit. Quando non ci sta (finestra stretta o bassa, carattere grande) resta
// la disposizione di prima (comandi sopra e sotto Frequenza RX).
#ifndef NBM_JTDX_FIT_HPP
#define NBM_JTDX_FIT_HPP

#include <algorithm>

namespace nbm
{
  namespace jtdxfit
  {
    // caratteri di una riga di decodifica: 36 = fino al secondo nominativo, 60 = anche paese e stato interi (con 38 a
    // 1280x720 non ci stava per pochi pixel: corpo largo 1240)
    constexpr int minChars = 36;
    constexpr int maxChars = 60;
    // margine per passare a tre colonne (non per restarci): così non si va avanti e indietro mentre si ridimensiona
    constexpr int enterMargin = 24;

    struct Input
    {
      int width {0};       // larghezza del divisore (tutto il corpo della finestra)
      int height {0};      // altezza del divisore
      int gap {6};         // spazio fra una colonna e l'altra (la maniglia del divisore)
      int sideMin {0};     // larghezza minima della colonna dei comandi, tutti interi
      int sideNeedH {0};   // altezza che serve alla colonna dei comandi, senza Frequenza RX
      int charW {0};       // larghezza di un carattere delle decodifiche
      int paneExtra {0};   // barra di scorrimento, cornice e margini di un pannello di decodifiche
      int userShare {0};   // larghezza di Attività di banda scelta col mouse, in millesimi (0 = automatica)
      bool wasThree {false};   // la disposizione e' gia' in questa forma (tre colonne o due colonne): niente margine per restarci
      int rowH {16};           // altezza di una riga di decodifiche (solo per le due colonne)
    };

    struct Plan
    {
      bool three {false};
      int band {0};        // Attività di banda
      int rx {0};          // Frequenza RX
      int side {0};        // comandi
    };

    inline int paneWidth (Input const& in, int chars) {return chars * in.charW + in.paneExtra;}

    inline Plan plan (Input const& in)
    {
      Plan p;
      if (in.width <= 0 || in.charW <= 0 || in.sideMin <= 0) return p;
      int const low = paneWidth (in, minChars);
      int const high = paneWidth (in, maxChars);
      int const margin = in.wasThree ? 0 : enterMargin;
      int const avail = in.width - 2 * in.gap;          // spazio per le tre colonne
      if (avail < 2 * low + in.sideMin + margin) return p;
      if (in.height < in.sideNeedH + margin) return p;

      int const decodes = avail - in.sideMin;           // per le due colonne di decodifiche, se i comandi stanno al minimo
      int const each = std::min (decodes / 2, high);
      p.three = true;
      p.band = p.rx = each;
      if (in.userShare > 0 && in.userShare < 1000)
        {
          // il mouse decide Attività di banda; Frequenza RX non scende sotto il minimo
          p.band = std::max (low, std::min ((in.width - in.gap) * in.userShare / 1000, decodes - low));
          p.rx = std::min (decodes - p.band, high);
        }
      p.side = avail - p.band - p.rx;                   // il resto ai comandi: niente strisce vuote
      return p;
    }

    // IC8TEM-Claude (17/12, voce 466, IC8TEM: «la A come scelta nel menu»): la forma «come JTDX». Attivita' di banda e Frequenza RX
    // affiancate, meta' e meta' (o come le ha tirate l'operatore), e sotto di loro, a tutta larghezza, la fascia dei comandi in due blocchi
    // (in.sideMin = larghezza minima di un blocco, in.sideNeedH = altezza della fascia, in.height = altezza di tutto il corpo
    // della finestra: fascia compresa). Se non ci sta resta la disposizione di prima (comandi sopra e sotto Frequenza RX).
    constexpr int minRows = 8;         // righe di decodifiche che devono restare, almeno, sopra la fascia
    constexpr int rowsHeader = 40;     // titolo del pannello sopra le righe

    struct Plan2
    {
      bool two {false};
      int band {0};        // Attivita' di banda
      int rx {0};          // Frequenza RX
      int stripH {0};      // altezza che si da alla fascia dei comandi
    };

    inline Plan2 planTwo (Input const& in)
    {
      Plan2 p;
      if (in.width <= 0 || in.charW <= 0 || in.sideMin <= 0 || in.sideNeedH <= 0) return p;
      int const low = paneWidth (in, minChars);
      int const margin = in.wasThree ? 0 : enterMargin;
      int const total = in.width - in.gap;                        // le due colonne di decodifiche
      if (total < 2 * in.sideMin + in.gap + margin) return p;     // la fascia: due blocchi
      if (total < 2 * low) return p;
      if (in.height < in.sideNeedH + rowsHeader + minRows * std::max (in.rowH, 1) + margin) return p;
      p.two = true;
      p.band = total / 2;
      if (in.userShare > 0 && in.userShare < 1000)
        p.band = std::max (low, std::min (total * in.userShare / 1000, total - low));
      p.rx = total - p.band;
      p.stripH = in.sideNeedH;
      return p;
    }

    // righe intere di decodifiche in un pannello alto h (testata header), per le prove e il registro
    inline int rows (int h, int header, int lineH) {return lineH > 0 && h > header ? (h - header) / lineH : 0;}
  }
}

#endif
