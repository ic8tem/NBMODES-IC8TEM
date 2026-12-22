// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 528, IC8TEM per IK5AEQ: «voglio un bozzetto grafico preciso per 1024x768 con almeno 30 righe
// di decodifica e l'essenziale per ft8»; scelta «Variante A», bozzetto docs/bozzetti/V528-1024-proposta.html?v=A).
// Conti della vista «1024» senza widget, cosi' si provano in tests/unit/common/test_nbm_view1024.cpp:
//  - righe intere in un pannello delle decodifiche (Courier New 10: passo 15,86 px misurato sulla compatta);
//  - colonna destra: Frequenza RX prende quello che resta sotto DX, Tx1-Tx6 e pulsanti. Tx1-Tx6 in colonna (6 righe,
//    come nel bozzetto) solo se Frequenza RX tiene ancora le sue righe minime, se no nella griglia 2x3 della compatta;
//  - posto di Tx n nella griglia (riga, colonna) nelle due forme.
// Il bozzetto A a 1024x706 (area del programma su 1024x768 con barra delle applicazioni): 39 righe in Attivita' di
// banda (pannello alto 664 px) e 26 in Frequenza RX (456 px).
#pragma once

#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace v1024
  {
    // cornice del QTextEdit (1 + 1 px) e margine del documento (4 + 4 px, documentMargin di serie)
    constexpr int kTextChrome = 2 + 8;

    // righe intere che stanno in un'area di testo alta textH px (sotto la testata del pannello)
    inline int rowsIn (int textH, double rowPx)
    {
      if (rowPx <= 0 || textH <= kTextChrome) return 0;
      return std::max (0, int (std::floor ((textH - kTextChrome) / rowPx + 1e-6)));
    }

    // altezza dell'area di testo che serve per n righe intere
    inline int textHeightFor (int rows, double rowPx)
    {
      return kTextChrome + int (std::ceil (rows * rowPx - 1e-6));
    }

    struct Column
    {
      bool txColumn {true};   // Tx1-Tx6 in colonna (6 righe); falso: griglia 2x3 (3 righe)
      int txH {0};            // altezza del riquadro Tx1-Tx6
      int rxH {0};            // altezza che resta al pannello Frequenza RX (testata compresa)
      int rxRows {0};         // righe intere di Frequenza RX
    };

    struct ColumnIn
    {
      int colH {0};           // altezza della colonna destra
      int headH {20};         // testata del pannello Frequenza RX
      int dxH {0};            // riga Nominativo DX e Locatore
      int txRowH {0};         // una riga di Tx (casella o pulsante, la piu' alta)
      int txGap {3};          // spazio fra le righe di Tx
      int btnH {0};           // le due righe di pulsanti
      int gap {6};            // spazio fra i pezzi della colonna (4 pezzi: 3 spazi)
      double rowPx {15.86};
      int minRxRows {8};      // sotto, Tx1-Tx6 tornano nella griglia 2x3
      bool wasColumn {true};  // forma di adesso: per cambiare serve una riga di margine (niente avanti e indietro)
    };

    inline int txHeight (int rows, int rowH, int gap)
    {
      return rows <= 0 ? 0 : rows * rowH + (rows - 1) * gap;
    }

    inline Column column (ColumnIn const& in)
    {
      auto with = [&in] (bool col) {
          Column c;
          c.txColumn = col;
          c.txH = txHeight (col ? 6 : 3, in.txRowH, in.txGap);
          c.rxH = std::max (0, in.colH - in.dxH - c.txH - in.btnH - 3 * in.gap);
          c.rxRows = rowsIn (c.rxH - in.headH, in.rowPx);
          return c;
        };
      Column const col = with (true);
      // margine di una riga: chi e' gia' in colonna ci resta finche' Frequenza RX tiene il minimo; chi e' in griglia
      // torna in colonna solo con una riga in piu'
      int const need = in.minRxRows + (in.wasColumn ? 0 : 1);
      if (col.rxRows >= need) return col;
      return with (false);
    }

    // IC8TEM-Claude (22/12, voce 562, IK5AEQ): larghezza della colonna destra. Era quella della compatta (316 px): una riga
    // FT8 di Frequenza RX (24 caratteri di ora, dB, DT, Hz e poi il messaggio) finiva con «…» proprio sul rapporto, mentre
    // ad Attivita' di banda avanzavano ~240 px vuoti. Ora 47 caratteri interi («IK5AEQ VE3/DL1ABCD/P -12»), se Attivita'
    // di banda ne tiene 57 (messaggio, pallino e paese). minW: il minimo della compatta (Tx1-Tx6 e pulsanti interi)
    constexpr int kRxChars = 47, kBandChars = 57;
    constexpr int kTextSide = 2 + 8 + 18;   // cornice, margine del documento e barra di scorrimento
    // IC8TEM-Claude (22/12, voce 583): sopra questa larghezza la colonna destra cresce in proporzione. A 1920 px restava di
    // ~400 px e ad Attivita' di banda ne avanzavano circa 1000 vuoti
    constexpr int kWideFrom = 1280;

    inline int rxColumnWidth (int total, double charPx, int minW)
    {
      if (charPx <= 0 || total <= 0) return minW;
      int const rx = int (std::ceil (kRxChars * charPx)) + kTextSide;
      int const band = int (std::ceil (kBandChars * charPx)) + kTextSide;
      int const wide = total > kWideFrom ? int (std::ceil (double (rx) * total / kWideFrom)) : rx;
      return std::max (minW, std::min (wide, total - band));
    }

    // altezza della finestra dopo un cambio di vista: quella di prima, mai sotto il minimo della vista e mai oltre lo
    // schermo (area utile meno titolo e bordi). 0 = niente da cambiare
    inline int keepHeight (int now, int before, int minH, int screenH)
    {
      int want = before > 0 ? before : now;
      if (screenH > 0) want = std::min (want, screenH);
      want = std::max (want, minH);
      return want < now ? want : 0;
    }

    // IC8TEM-Claude (22/12, voce 562, foto in MSK144 coi comandi aperti): altezza del riquadro Comandi. Tutto il contenuto
    // (full) se sotto la testata di Frequenza RX restano kCommandsRxRows righe, se no quello che resta (il riquadro scorre).
    // others: le altre parti della colonna con i loro spazi, senza Frequenza RX e senza il riquadro
    constexpr int kCommandsRxRows = 5;

    inline int commandsHeight (int full, int colH, int headH, int others, double rowPx)
    {
      return std::max (0, std::min (full, colH - headH - others - textHeightFor (kCommandsRxRows, rowPx)));
    }

    struct Cell
    {
      int row, col;
    };

    // posto di Tx n (0..5): in colonna il pulsante «Tx n» in colonna 0 e il messaggio in 1;
    // nella griglia 2x3 come la compatta (pulsante in 0/2, messaggio in 1/3)
    inline Cell txButtonCell (int i, bool columnForm)
    {
      return columnForm ? Cell {i, 0} : Cell {i / 2, (i % 2) * 2};
    }
    inline Cell txMessageCell (int i, bool columnForm)
    {
      return columnForm ? Cell {i, 1} : Cell {i / 2, (i % 2) * 2 + 1};
    }
  }
}
