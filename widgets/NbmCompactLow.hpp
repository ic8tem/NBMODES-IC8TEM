// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 583, IC8TEM: «nessun pulsante e nessuna casella sotto la sua altezza leggibile»): vista compatta
// con la finestra bassa. A corto di altezza Qt toglieva pixel a tutti i pezzi della colonna destra, perche' il minimo di
// pulsanti e caselle col foglio di stile e' di 4 px: a 1024x705 in FT8 la seconda riga di pulsanti, le caselle DX, «Blocca
// Freq TX» e «Stop / Ignora» diventavano strisce. Ora ogni pezzo tiene la sua altezza e, se la somma non ci sta, cedono in
// quest'ordine (quello della Vista 1024: prima cio' che serve meno durante il QSO, mai i comandi TX):
//   0. niente: il riquadro Comandi scorre;
//   1. Nominativo DX, Locatore e azimut su una riga sola (non si perde niente);
//   2. «Chi mi riceve» (resta nella finestra a parte e nella vista normale);
//   3. la scheda Multi Answer se e' spenta (l'interruttore resta in ☰ › Automazione); il blocco di ascolto se sta
//      nella colonna (Multi Answer accesa, Fox, Pile-up: resta nel menu Decodifica);
//   4. la fascia in basso: periodo, stato, modo e profilo (la barra dei secondi e' in alto, i profili in ☰);
//   5. Frequenza RX a tre righe e riquadro Comandi al suo minimo.
// Conti senza widget: tests/unit/common/test_nbm_compact_low.cpp. I collegamenti sono in MainWindow::nbmCompactLowFit.
#pragma once

#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace compactlow
  {
    constexpr int lastStep = 5;

    // altezze intere dei pezzi; quelli dopo «fixed» comprendono la spaziatura che li separa dal vicino (0 = non c'e')
    struct In
    {
      int colH {0};       // altezza della colonna con la fascia in basso visibile
      int foot {0};       // altezza che torna alla colonna nascondendo la fascia in basso
      int rxHead {33};    // testata di Frequenza RX
      double rowPx {15.86};
      int rxRows {5};     // righe di Frequenza RX che si vorrebbero (3 con la Multi Answer accesa, che si prende il resto)
      int rxMinRows {3};
      int fixed {0};      // Tx1-Tx6, pulsanti, volumi, Blocca Freq TX e quello che non cede mai
      int dxTwo {0};      // DX e Locatore con le etichette sopra e l'azimut sotto
      int dxOne {0};      // tutto su una riga
      int heard {0};      // «Chi mi riceve»
      int ma {0};         // scheda Multi Answer senza «Chi mi riceve»
      bool maOn {false};
      int listen {0};     // blocco di ascolto, quando sta nella colonna (se c'e' il riquadro Comandi sta li' dentro)
      int cmd {0};        // riquadro Comandi: altezza comoda (il resto scorre)
      int cmdMin {0};     // e minima
    };

    inline int rowsHeight (int rows, double rowPx)
    {
      return 10 + int (std::ceil (rows * rowPx - 1e-6));   // cornice e margini del testo, come nbm::v1024::textHeightFor
    }

    // altezza della colonna con uno scalino, senza il riquadro Comandi
    inline int needNoCommands (int step, In const& in)
    {
      return in.rxHead + rowsHeight (step >= 5 ? in.rxMinRows : in.rxRows, in.rowPx) + in.fixed
        + (step >= 1 ? in.dxOne : in.dxTwo)
        + (step >= 2 ? 0 : in.heard)
        + (step >= 3 && !in.maOn ? 0 : in.ma)
        + (step >= 3 ? 0 : in.listen);
    }

    inline int need (int step, In const& in)
    {
      return needNoCommands (step, in) + (step >= 5 ? in.cmdMin : in.cmd);
    }

    inline int avail (int step, In const& in)
    {
      return in.colH + (step >= 4 ? in.foot : 0);
    }

    // il primo scalino che ci sta (o l'ultimo). Per tornare indietro servono hyst px in piu': niente avanti e indietro
    inline int plan (int prev, In const& in, int hyst = 8)
    {
      for (int step = 0; step < lastStep; ++step)
        if (need (step, in) + (step < prev ? hyst : 0) <= avail (step, in)) return step;
      return lastStep;
    }

    // posto per il riquadro Comandi con quello scalino (spaziatura compresa, mai sotto il minimo)
    inline int commandsRoom (int step, In const& in)
    {
      return std::max (in.cmdMin, avail (step, in) - needNoCommands (step, in));
    }
  }
}
