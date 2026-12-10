# Voce 111 — spazio vuoto sotto i volumi (vista normale)

Richiesta di IC8TEM (10/12, 1.7.0, finestra ~1816 px): «puoi spostare qualcosa dove ho messo il riquadro rosso?».
Lo spazio era sotto Vol RX/AGC/Vol TX/livello, a destra di Tx5-Tx6, sopra «Blocca la Freq Tx».

Ramo `v111-spazio-vuoto` (commit 75145b685), worktree `src-v111`, compilazione `wsjtx-build-v111` (`build-v111.sh`, -j3,
prove ON). Foto: `NBMODES-build/v111-shots/dopo/` (script `foto-v111.sh <cartella>`). Niente push.

## Cosa fa
- Contenitore `nbmQsoSideExtra` dentro `volW` (sotto le due righe dei volumi), due righe:
  1. W&P (`nbmNormalWp`), Caccia W&P+, ⚙ (`nbmHuntGear`), prima nella riga 3 (CQ/73, BP, Menù);
  2. Locatori e DXCC (`nbmAsideGrid`, prima nella colonna Decodifica, dove finiva tagliato), Watchdog TX con i minuti.
- `MainWindow::nbmPlaceSideExtra (mk, volsSide)` sposta gli stessi widget. È acceso solo con i volumi a destra di Tx1-Tx6 nella
  vista normale (non compatta, MSHV, JTDX, WSPR, comandi MSHV a destra). Altrimenti rimette tutto com'era: Watchdog dopo Menù
  (+2 per lo spazio di 12 px), W&P/Caccia/⚙ in fondo alla riga 3, Locatori al suo indice (proprietà `nbmHomeAt`).
- Chiamata a fine `nbmSetCardCompact` e nel timer da 500 ms (cambi di vista, WSPR).

## Trappole
- `nbmFitMainArrangement` prova i livelli uno dopo l'altro: la funzione si accende e spegne decine di volte all'avvio.
  Per questo non scrive righe nel registro. Le misure del livello 2 contano anche il contenitore: a 1440x900 entra lo stesso.
- `removeWidget` non scende nei layout annidati: la riga 3 sta dentro moreV, quindi si cerca ricorsivamente dal layout del genitore.

## Prove
- Foto: normale 1920x1080, 1816x1000 e 1440x900 (niente tagliato), compatta, MSHV e JTDX a 1816x1000, uguali a prima.
- ctest (prove ON): nessuna rossa nuova. Rosse già note: test_frequency_editors, test_wsjtx_operating_band, test_displaytext, test_mainwindow_compact_controls(_scaled) e test_wsjtx_best_sp (dalla voce 99, la corregge la voce 101). Le scadute per carico sono passate al secondo giro.
