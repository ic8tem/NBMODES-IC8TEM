// SPDX-License-Identifier: GPL-3.0-or-later
// Provenienza (voce 467): pulsanti ZAP e NB2 della riga «Segnale» per MSK144. ZAP: idea dello ZAP del vecchio WSJT (Joe Taylor,
// K1JT, e WSJT Development Group, GPLv3); NB2: idea del noise blanker NB2 di WDSP (Warren Pratt, NR0V, GPLv2 o successiva).
// Il codice e' scritto per NBMODES. Vedi docs/PROVENIENZA.md.
// NBMODES-IC8TEM: pulizia dell'audio per i modi meteor scatter (display MS del bozzetto PingMS)
// - ZAP portanti: le portanti fisse (birdie, spurie) nella banda 200-2800 Hz si riconoscono dallo
//   spettro medio degli ultimi secondi e si tolgono con filtri notch stretti, campione per campione
//   (niente blocchi, niente artefatti); al massimo 4 portanti.
// - NB2 che risparmia i ping: si azzerano solo gli impulsi brevi (fino a ~8 ms) molto sopra il
//   rumore; un aumento lungo come un ping (decine di ms e piu') non si tocca.
// L'audio originale non si modifica: si lavora su una copia passata al decoder.
#ifndef NBM_MSCLEANER_HPP
#define NBM_MSCLEANER_HPP

#ifdef __cplusplus
extern "C" {
#endif
  // stato interno unico per il flusso MS; reset = nuovo periodo o cambio di impostazioni
  void nbm_mscleaner_reset (void);
  // pulisce in[0..n) in out[0..n) (possono coincidere); zap, nb = 0/1. Ritorna il numero di
  // portanti tolte nell'ultimo aggiornamento (bit alti: campioni azzerati dal NB, >>8).
  int nbm_mscleaner_process (short const * in, short * out, int n, int zap, int nb);
  // un intero periodo con uno stato separato (decodifica dei ping cliccati)
  int nbm_mscleaner_process_once (short const * in, short * out, int n, int zap, int nb);
  // per il bench Fortran: stessa funzione con argomenti per riferimento
  void nbm_mscleaner_process_ (short const * in, short * out, int * n, int * zap, int * nb, int * result);
  void nbm_mscleaner_reset_ (void);
#ifdef __cplusplus
}
#endif

#endif
