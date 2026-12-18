// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 475, IC8TEM: «Scheda MA più piccola»): nella vista JTDX a 1366x697 la scheda Multi Answer
// (sotto i comandi) tagliava Tx6. Si stringono righe, margini e spazi della scheda; le scritte restano della stessa
// grandezza e sopra i 1366 px non cambia niente. Funzione pura, senza widget: prova test_nbm_ma_card_fit.
#ifndef NBM_MA_CARD_FIT_HPP
#define NBM_MA_CARD_FIT_HPP

namespace nbm
{
  namespace macard
  {
    // larghezza della finestra fino alla quale la scheda si stringe (1366 compresa)
    constexpr int tightMaxWidth = 1366;

    struct Metrics
    {
      int marginH {12};    // margine a destra e a sinistra dentro la scheda
      int marginV {12};    // margine sopra e sotto
      int spacing {6};     // spazio fra titolo, stato ed elenco
      int listMax {170};   // altezza massima dell'elenco di chi chiama
    };

    // solo nella vista JTDX (e' li' che la scheda sta sotto i comandi e li taglia) e solo fino a 1366 px di larghezza
    inline bool isTight (int windowWidth, bool jtdxView)
    {
      return jtdxView && windowWidth > 0 && windowWidth <= tightMaxWidth;
    }

    // le misure di sempre (non strette) restano quelle scritte nel costruttore della scheda
    inline Metrics metrics (bool tight)
    {
      return tight ? Metrics {8, 4, 2, 40} : Metrics {};
    }
  }
}

#endif
