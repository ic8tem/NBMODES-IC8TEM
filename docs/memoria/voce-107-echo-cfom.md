# Voce 107 (voce 79): Echo con CFOM, arrotondamento delle correzioni RX/TX

Ramo `v107-echo-cfom` (da lavoro-locale b9f683a72), worktree `src-v107`, build `wsjtx-build-v107` (script `build-v107.sh`, `-j 2`).
Notte 9-10/12. Commit `b16c87854`, niente push. Compilato (nbmodes.exe in wsjtx-build-v107, log build-v107-1 e -2).

## Cosa c'era già (voce 27, banco-25-27-76, in lavoro-locale)
- `Astro::roundToStep`: arrotondamento al passo simmetrico sui negativi (prima -130 a passi di 100 diventava 0).
- `Astro::echoAudioOffset` e `m_echoAudioOffset`: con CFOM nDop = scarto vero dell'eco sulle correzioni date alla radio.

## Cosa mancava e cosa fa la voce 107
- **Tremolio**: astrosub dà dop00 già arrotondato all'Hz (`nint` in `lib/astro0.f90`) e CFOM ne prende la metà intera (`dop00 / 2`).
  Vicino a un mezzo Hz, o a metà del passo della radio, il valore andava avanti e indietro di 1 Hz fra un aggiornamento (1 s) e l'altro,
  e la radio riceveva un passo intero avanti e indietro (a 100 Hz: -2400/-2500/-2400…).
- **TX non speculare col Tx Shift**: arrotondando TX = -RX + shift come un numero solo, a metà passo RX e TX andavano in versi diversi
  (rx 2450 → 2500, tx 1997550 → 1997600: somma 2000100, non 2000000).
- Correzione: `widgets/nbm_doppler_step.hpp` (funzioni pure, senza Qt):
  - `stepForResolution` (stessa tabella di prima: 1/10/20/100 Hz; risoluzione negativa = tronca), `roundToStep` (quella della voce 27, `Astro::roundToStep` ora la chiama);
  - `StepHold`: segue subito la Doppler nella sua direzione; all'indietro solo se il grezzo supera il limite di più di `kReversalHz` = 2 Hz;
  - `RxTxHold`: coppia RX/TX; si azzera se cambiano metodo, Tx Shift o passo; della TX arrotonda solo TX − shift (se lo shift è multiplo del passo, cioè sempre: lo shift va a kHz).
- `MainWindow::astroUpdate`: `m_nbmDopplerHold.update(...)` al posto dei due `roundToStep`; `reset()` quando la correzione RF è spenta (tracking spento, metodo 0, sotto i 21 MHz, niente split, non in ricezione).
- Lo scarto dell'eco (`m_echoAudioOffset`) si calcola sempre sulle correzioni davvero date: il ritardo di al più 2 Hz finisce lì e l'eco non si perde.

## Prove
- `tests/unit/common/test_doppler_step.cpp`: **26/26**. Passo dalla risoluzione; simmetria su ±1000 Hz a 1/10/20/100 Hz; valori noti;
  CFOM speculare dopo il passo (dop00 da -30000 a +30000, shift 0, +2 MHz, -600 MHz, 4 passi); tremolio di 1 Hz per 60 aggiornamenti
  (prima 59 cambi a 1, 10, 20 e 100 Hz; ora al più 1, poi fermo); Doppler che scende o sale senza ritardo; inversione vera (meridiano)
  seguita entro 2 Hz; salto subito al cambio di metodo o di shift; 10 minuti di CFOM simulato (a 1 Hz: 42 avanti e indietro prima, 0 ora; cambi 71 → 3).
- `test_echo_txshift` 13/13 e `test_astro` 24 passate + 1 saltata: invariate.
- Uscite in `NBMODES-build/v107-test_*.txt`.

## Non verificato
- Non provata in --test-mode né in aria: serve una radio vera in split con CFOM, che non si usa.
- Il ramo `no_tx_QSY` di `Astro::astroUpdate` (una sola TX a metà periodo) passa dallo stesso `RxTxHold` ma non ha una prova sua.
