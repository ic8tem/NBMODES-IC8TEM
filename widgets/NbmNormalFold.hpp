// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 407, IC8TEM: «la gui a percentuali potrebbe interessare anche le altre sistemazioni di
// GUI»; vista scelta: «Normale»): chi cede per primo nella vista normale sulle finestre piccole. A 1024x768 la colonna
// Stato (336 px fissi) lasciava 4 righe di decodifiche e la scheda dei comandi da far scorrere: la colonna si piega nel
// pulsante «Stato», e le fasce Modo e Banda diventano una riga sola con due tendine. Solo calcolo, senza widget.
// La scelta guarda solo la misura della finestra, non quella dei pezzi: piegare la colonna non la puo' far riaprire.
#pragma once

namespace nbm
{
  namespace normalfold
  {
    inline bool smallWindow (int width, int height) {return width < 1440 && height < 900;}

    // IC8TEM-Claude (17/12, voce 407, IC8TEM: «Allarga le decodifiche»): sotto 1100 px di larghezza i margini ai lati si
    // stringono, per dare alle decodifiche righe intere (a 1024 px mancavano 26 px, e la riga finiva al locatore)
    constexpr int tightWidth = 1100;
    inline bool tightSides (int width, int height, bool normalView)
    {
      return normalView && smallWindow (width, height) && width < tightWidth;
    }

    struct State
    {
      bool normalView {false};   // ne' compatta ne' MSHV ne' JTDX ne' WSPR
      bool detached {false};     // colonna gia' in una finestra separata
      bool queues {false};       // Fox, Q65 Pile-up o Multi Answer: la coda sta nella colonna
      bool stayOpen {false};     // l'operatore l'ha riaperta col pulsante «Stato»
    };

    // il pulsante «Stato» ha senso
    inline bool offerButton (int width, int height, State const& s)
    {
      return s.normalView && !s.detached && !s.queues && smallWindow (width, height);
    }

    // la colonna Stato / Code e liste / Opzioni ascolto si piega
    inline bool foldAside (int width, int height, State const& s)
    {
      return offerButton (width, height, s) && !s.stayOpen;
    }

    // Modo e Banda su una riga con le tendine: solo se la finestra e' bassa e le pillole andrebbero a capo
    inline bool oneRowBars (bool normalView, bool sideBars, int width, int height, int pillsNeed)
    {
      return normalView && !sideBars && smallWindow (width, height) && pillsNeed > width;
    }
  }
}
