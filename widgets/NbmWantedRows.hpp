// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 794, IK4ICZ: «i nominativi ricercati a parte il cambio colore della stringa è possibile farli
// visualizzare in grassetto oppure evidenziare, ancora meglio farli slittare nella finestra RX»): regole delle righe dei
// Ricercati nelle decodifiche. Solo a video: DX, frequenze, sequenza, Multi Answer, log e spot non passano di qui.
// Provate da test_nbm_wanted_rows.
#ifndef NBM_WANTED_ROWS_HPP_
#define NBM_WANTED_ROWS_HPP_

namespace nbm
{
  // Grassetto, in piu' del colore: vale su ogni messaggio di un Ricercato (CQ, rapporti, 73). Non se la categoria e' spenta
  // nei colori delle decodifiche, non sulle righe dubbie (grigie) ne' sulle mie trasmesse
  inline bool wantedBold (bool wanted, bool categoryOn, bool doubtful, bool myOwnTx)
  {
    return wanted && categoryOn && !doubtful && !myOwnTx;
  }

  struct WantedCopy
  {
    bool enabled {false};       // casella «Copia i Ricercati nella finestra Frequenza RX» (di serie spenta)
    bool writtenLeft {false};   // scritta davvero in Attivita' di banda: cio' che i filtri nascondono non ricompare a destra
    bool goesRight {false};     // a destra ci va (o l'ha tolta un filtro) per conto suo: niente doppione
    bool rightClosed {false};   // W&P armato o Best S+P: Frequenza RX e' ferma
    bool doubtful {false};      // riga dubbia o a priori non confermata
    bool fox {false};           // Fox: a destra ci sono i rapporti dei Hound
  };

  // 'isWanted' si chiama per ultimo e solo se serve: a casella spenta la riga non costa niente (PC lenti)
  template<typename IsWanted>
  bool wantedCopyRight (WantedCopy const& c, IsWanted&& isWanted)
  {
    return c.enabled && c.writtenLeft && !c.goesRight && !c.rightClosed && !c.doubtful && !c.fox && isWanted ();
  }
}

#endif
