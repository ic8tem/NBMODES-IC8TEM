# Voce 110: FSK441, il resto della voce 10 (periodo, soglia bassa, testo parziale)

Ramo `v110-fsk441-resto`, commit 754b263d4 (da lavoro-locale b9f683a72), worktree `src-v110`, build `wsjtx-build-v110` (`build-v110.sh`). 10/12 mattina (consegnata dopo le 5.30: non è nella 1.7.0/1.7.1 delle 6.30).

## Cosa fa
- **Periodo T/R** (proposta 6): FSK441 ha un periodo suo, 15 o 30 s, per banda (`TRPeriod_FSK441_2m`, `_6m` per 6 e 4 m, `TRPeriod_FSK441`); di serie 30 s (15 su 6/4 m come MSK144). La radio resta in MSK144 e la casella T/R è la stessa: passando a FSK441 nel display MS si mette il periodo FSK441, tornando a MSK144 quello MSK144 della banda. In FSK441 il periodo lo cambia solo l'operatore (casella col fuoco); i valori messi dal programma (cambio banda, ripristino del modo) tornano al periodo FSK441; 5 e 10 diventano 15. Il periodo MSK144 salvato non viene toccato. Regola pura in `widgets/NbmFsk441Rx.hpp` (`PeriodPolicy`), collegata in `MainWindow::nbmFsk441TrModeChanged` e in testa a `on_sbTR_valueChanged`.
- **Soglia** (proposta 10): casella «Soglia» nella riga del modo del display MS (solo FSK441/FSK315), −2..+6 dB, `NBM/Fsk441SogliaDb`, di serie **−1 dB** (MSHV +1). Il motore chiama finalmente `DecoderMs::SetDfSdb` (soglia + F Tol 400, il massimo) prima di ogni decodifica; negli altri modi rimette i valori di MSHV.
- **Testo parziale** (proposta 9): interruttore «Parziali» accanto (`NBM/Fsk441Parziali`, acceso di serie). In `decoderms.cpp` la larghezza minima dei ping FSK passa da 40 a 20 ms e, per i ping fino a 120 ms che chk441 scarterebbe, valgono le soglie che MSHV usa già per il clic (CCF 2,1, aggancio 0,60). Queste righe hanno la colonna 8 = "p"; il motore le passa con apTag "p" e il verboso scrive «(parziale, ping corto)». Il testo resta intero: un taglio ai bordi del ping è stato provato e tolto (la durata misurata dal rivelatore è gonfiata, non migliorava).
- Statici nuovi in DecoderMs: `nbm_fsk_min_width_ms`, `nbm_fsk_partial`, `nbm_fsk_partial_max_s`, `nbm_fsk_stats[6]` (conteggi per il banco). Valgono anche per il secondo canale SDR.

## Prove (QtTest `test_nbm_fsk441_resto`, solo segnali sintetici: generatore FSK441 di MSHV + rumore + ping rettangolari)
- Con `NBM_FSK441_BANCO=1` stampa la tabella; `NBM_FSK441_RIGHE=1` stampa ogni riga del decoder.
- «Testo vero» = la riga contiene almeno 4 caratteri di fila giusti: il decoder legge da 20 ms prima a 50 ms dopo il ping, ai lati c'è rumore.
- Soglia, ping di 300 ms: +4 dB SNR → 0/20 con +1 dB (MSHV), 20/20 con 0, −1, −2 dB; +2 dB → 2/20 solo con −2. Somma della prova: 0 → 12 su 48.
- Rumore, 20 periodi da 30 s: 0 righe false con MSHV, con −2 dB e con −2 dB + parziali (rumore gaussiano: le scintille vere non sono provate).
- Ping corti a +12 dB (20/30/40 ms, 12 ciascuno): ping con testo vero 8 → 11 su 36. Al banco a +10 dB: 30 ms 2 → 4 su 20, 40 ms 14 → 15; da 60 ms in su quasi uguale (MSHV li prendeva già).
- Ping lunghi 400 ms: uguali con e senza parziali (8 righe vere su 8).

## Non verificato
- In aria e su registrazioni FSK441 vere (nessun WAV vero); falsi con QRN/scintille vere alla soglia −1/−2.
- Cambio banda coi tasti di banda: se la casella T/R cambia prima della frequenza, resta il periodo FSK441 della banda di prima. (11/12: verificato e corretto nella voce 178, `PeriodPolicy::onBand`.)
- Foto: `v110-shots/fsk441-mshv-1440x900.png` e `-1366x768.png` (`foto-v110.sh`): Soglia −1 dB e Parziali nella riga del modo, T/R 30 s su 2 m. Prove vicine verdi: test_nbm_fsk441_seq, test_nbm_rx_period. ctest completo NON lanciato.
