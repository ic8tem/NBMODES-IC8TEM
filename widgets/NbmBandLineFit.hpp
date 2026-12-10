// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 109, foto IU1TKT/IW1DQS): righe di Attivita' di banda / Frequenza RX piu' larghe del
// pannello. Prima uscivano a destra (NoWrap) e, col pannello stretto (carattere grande, mezzo schermo), il carattere
// di controllo colorato della notifica (il «pallino», colonna 42) restava fuori vista. Ora DisplayText disegna sopra
// la riga un taglio con «…» e, se serve, riporta il pallino (e i segni di fine riga) dentro la vista. Il testo del
// documento non cambia: doppio clic, menu e lettura delle righe restano come prima.
// Funzione pura, provata da test_nbm_band_line_fit.
#ifndef NBM_BAND_LINE_FIT_HPP
#define NBM_BAND_LINE_FIT_HPP

#include <algorithm>

namespace nbm
{
  namespace bandLineFit
  {
    struct Plan
    {
      bool elide {false};   // la riga non sta: taglio con «…»
      int cutX {-1};        // da qui a destra si copre la riga (poi il chiamante lo porta al bordo di un carattere)
      int markerX {-1};     // dove disegnare il pallino riportato (-1 = resta dov'e', oppure non c'e')
      int marksX {-1};      // dove cominciano i segni di fine riga (rombo, quadratini) se la riga e' tagliata
    };

    // textEnd: fine del testo della riga (px, coordinate della vista); avail: bordo destro utile della vista;
    // markerX/markerW: posizione e larghezza del pallino nella riga (markerX < 0 = la riga non ne ha);
    // ellW: larghezza di «…»; marksW: spazio dei segni di fine riga (0 = nessuno); textStart: inizio del testo.
    // Regole:
    //  - la riga sta (testo + segni): niente;
    //  - il pallino si vede ancora con «…» e i segni dopo: si taglia solo la coda (paese, sigle);
    //  - altrimenti si taglia prima, poi «…», il pallino e i segni; mai prima di textStart.
    inline Plan plan (int textEnd, int avail, int markerX, int markerW, int ellW, int marksW, int textStart = 0)
    {
      Plan p;
      if (textEnd + marksW <= avail) return p;
      p.elide = true;
      if (markerX >= 0 && markerX + markerW + ellW + marksW <= avail)
        {
          p.cutX = std::max (markerX + markerW, avail - ellW - marksW);
          p.marksX = p.cutX + ellW;
          return p;
        }
      int const slot = ellW + (markerX >= 0 ? markerW : 0) + marksW;
      p.cutX = std::max (textStart, avail - slot);
      if (markerX >= 0) p.markerX = p.cutX + ellW;
      p.marksX = p.cutX + ellW + (markerX >= 0 ? markerW : 0);
      return p;
    }
  }
}

#endif
