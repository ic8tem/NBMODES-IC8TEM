// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 524, IC8TEM: «multi answer potrebbe anche non vedersi, metti tickbox e menu per farlo
// sparire e riapparire»): quando si vede la scheda Multi Answer, il riquadro Comandi della compatta e la pillola
// «MA accesa». Funzioni pure, provate in tests/unit/common/test_nbm_ma_card_show.cpp; i collegamenti con la finestra in
// widgets/mainwindow_v524.cpp e widgets/mainwindow_nbmlayout.cpp.
//
// «wanted» e' la scelta dell'operatore (casella «Mostra» nella testata della scheda e Vista › Scheda Multi Answer,
// chiave NBM/Layout/MaCard dell'.ini, di serie vera). Nascondere la scheda non spegne la Multi Answer.
#pragma once

namespace nbm
{
  namespace macardshow
  {
    inline char const * settingsKey () {return "NBM/Layout/MaCard";}

    // vista compatta (colonna destra G19): la scheda c'e' in FT8/FT4, senza Fox e Pile-up Q65, se l'operatore la vuole
    inline bool compactCard (bool g19, bool fox, bool pileup, bool ftx, bool wanted)
    {
      return g19 && !fox && !pileup && ftx && wanted;
    }

    // vista compatta: il riquadro Comandi sta al posto della scheda Multi Answer accesa. Con la scheda nascosta lo
    // spazio torna al riquadro (e il resto a Frequenza RX) anche a Multi Answer accesa: niente buco sotto i comandi
    inline bool compactCommands (bool g19, bool hasCommands, bool fox, bool pileup, bool ftx, bool maOn, bool wanted)
    {
      return g19 && hasCommands && !fox && !pileup && !(ftx && maOn && wanted);
    }

    // viste MSHV e JTDX (colonna destra stretta): «Code e liste» c'e' con la coda Fox, il Pile-up Q65 o la Multi Answer
    // accesa; quest'ultima solo se l'operatore vuole la scheda
    inline bool narrowLists (bool foxShown, bool pileup, bool ma, bool wanted)
    {
      return foxShown || pileup || (ma && wanted);
    }

    // vista normale (colonna Stato, anche nella finestra a parte): «Code e liste» c'e' sempre fuori da WSPR; nascosta
    // dall'operatore resta solo per Fox e Pile-up Q65, che non sono la Multi Answer
    inline bool asideLists (bool wspr, bool fox, bool pileup, bool wanted)
    {
      return !wspr && (fox || pileup || wanted);
    }

    // la casella «Mostra» nella testata di «Code e liste» ha senso solo quando la scheda parla della Multi Answer
    inline bool listsTick (bool fox, bool pileup)
    {
      return !fox && !pileup;
    }

    // pillola «MA accesa» nella barra in alto: Multi Answer accesa e scheda nascosta (con Fox o Pile-up la MA non
    // lavora e la scheda che si vede e' la loro)
    inline bool badge (bool maOn, bool wanted, bool fox, bool pileup)
    {
      return maOn && !wanted && !fox && !pileup;
    }
  }
}
