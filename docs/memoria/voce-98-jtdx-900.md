# Voce 98: vista JTDX a 1440x900 (IZ7NLJ, 1.6.0)

Ramo `v98-jtdx-900`, worktree `src-v98`, compilazione `wsjtx-build-v98` (`build-v98.sh`, -j2). Niente push.
Foto: `NBMODES-build/v98-shots/`.
- `tester`: la foto di IZ7NLJ.
- `prima`, `prima-tester`, `prima-tester16`: la 1.6.0 rifatta.
- `dopo`: con la correzione.
Script delle foto: `foto-v98.sh <cartella> [LxA ...]`. Fa due avvii per misura: diretto in JTDX e compatta → JTDX dal menu.

## Cause (tre, non una)
1. **Tx1-Tx6 alti pochi pixel.** `nbmCapTxTabs` lascia alla scheda Tx il massimo di TRE righe (griglia 2x3), sia dalla vista compatta sia dalla normale «classica». La vista JTDX mette sei righe in colonna e non rifaceva il massimo, quindi le sei righe stavano nello spazio di tre. Frequenza RX (Ignored, stretch 1) prendeva tutto il resto, da qui lo «spazio sprecato».
2. **«ominativi:», «ocatori:», «aesi:».** Attività di banda era fissa a 49 caratteri (minimo = massimo). Con il carattere delle decodifiche grande (il tester ~Courier 14 grassetto) colonna destra + 49 caratteri non entrano più in 1440 px. Il divisore allora mette la colonna destra sotto il pannello e le scritte perdono le prime lettere. Si vede bene con Courier New 16 a 1440x830.
3. **Altezza.** La colonna JTDX chiedeva ~755 px di finestra. Con la finestra massimizzata su 1440x900 restano ~830 px e il riquadro «nessun audio» ne toglie altri. A 1366x768 la finestra usciva dallo schermo.
- La prima riga di Attività di banda tagliata a metà dipende dallo scorrimento in fondo, con una zona visibile che non è un multiplo dell'altezza di riga.

## Correzione
- `widgets/NbmTxRowsFit.hpp` (nuovo):
  - `capTabs` è il vecchio `nbmCapTxTabs`, con gli stessi numeri;
  - `fitColumn` dà il minimo a ogni riga di gridLayout_6 e alla scheda il minimo e il massimo di 6 righe;
  - `unfitColumn` si usa uscendo dalla vista;
  - `compactRowHeight` dà la riga alta quanto il campo Tx.
- `nbmApplyJtdxLayout`:
  - i pulsanti Tx n hanno come massimo la riga (uscendo tornano senza limite);
  - comandi in alto (tranne la riga della frequenza), filtri e «Genera messaggi» sono alti quanto un campo di testo, con 2 px fra le righe;
  - Attività di banda ha come minimo la misura «stretta» (fino al CQ) e come massimo 49 caratteri. `nbmJtdxBandWidth` le dà 49 caratteri solo se accanto la colonna destra sta intera; vale anche nel riallineamento ogni 0,5 s e in `nbmFitMainArrangement`;
  - con la finestra sotto 800 px i tre filtri vanno su una riga sola (`nbmJtdxFiltersOneRow`, proprietà `nbmFiltRC`). Si ricontrolla ogni 0,5 s, perché dopo la compatta `nbmFitMainArrangement` può uscire prima.
- `DisplayText::setNbmWholeLines`: zona visibile alta un numero intero di righe; l'avanzo va in un margine sotto. È acceso solo nella vista JTDX, e mai con «decodifiche dall'alto».
- Ganci di prova (`NBM_TEST_GUI`):
  - `NBM_GRAB_AUDIO_OK=1` toglie il riquadro rosso «nessun audio»;
  - `NBM_LAYOUT_DEBUG` ha una riga «LAYOUTDBG JTDX» con la riga Tx più bassa, la scheda, la banda, la colonna e i filtri.

## Prove
- `test_nbm_jtdx_tx_rows` (QtTest, 49 casi): colonna JTDX finta a 768/900/1080 px, caratteri da 8 a 14, da compatta o diretta, righe strette o della 1.6.0. Il caso della 1.6.0 schiaccia le righe; `fitColumn` le tiene leggibili e uscendo rimette tutto.
- Trappola: in offscreen Qt non trova i caratteri (`lib/fonts` di MSYS2 manca) e le altezze sono false. In ctest la prova usa `QT_QPA_FONTDIR=C:/Windows/Fonts`, messo nel CMakeLists.
- Per rifare il caso del tester serve, nell'ini di prova (`qttest/NBMODES-IC8TEM - prova-v98 - test`), `[Configuration] DecodedTextFont="Courier New,14,..."` (copia dell'originale: `.ini.v98-orig`). La misura giusta è la finestra massimizzata, non lo schermo: 1440x900 → 1440x830, 1366x768 → 1366x700, 1920x1080 → 1920x1010.

## Note
- Passando da compatta a JTDX la finestra di prova, qualche secondo dopo la foto, torna alta quanto la vista normale (891 px a 1440x830). C'era già prima; il tester aveva la finestra massimizzata.
- Voce 99 (W&P, DXCC…) aggiunge una riga 5 nella griglia `nbmJtdxButtons`: all'unione non c'è conflitto di altezza (la colonna Tx accanto è più alta).
