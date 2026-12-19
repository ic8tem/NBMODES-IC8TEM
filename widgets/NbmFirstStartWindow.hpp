// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 456, IK0NHT: «ho notato che quando lo apri prima si mette in modalità jtdx poi dice che non ci
// entra e si sistema con le finestrelle piccole»; IC8TEM: «Sì, ingrandisci»): al primo avvio la finestra principale si
// ingrandisce da sola, solo se nel .ini non c'e' una geometria salvata. Dopo resta come l'ha lasciata l'operatore (alla
// chiusura si salva anche lo stato «ingrandita»). Funzione pura: prova test_nbm_first_start_window.
#ifndef NBM_FIRST_START_WINDOW_HPP
#define NBM_FIRST_START_WINDOW_HPP

namespace nbm
{
  namespace firststart
  {
    // hasSavedGeometry: nel gruppo MainWindow esiste «geometry» e non e' vuota (scritta alla chiusura precedente)
    // disabled: NBM_NO_FIRSTMAX=1, solo per le prove che vogliono la misura predefinita del disegno
    inline bool maximizeOnFirstStart (bool hasSavedGeometry, bool disabled)
    {
      return !hasSavedGeometry && !disabled;
    }
  }
}

#endif
