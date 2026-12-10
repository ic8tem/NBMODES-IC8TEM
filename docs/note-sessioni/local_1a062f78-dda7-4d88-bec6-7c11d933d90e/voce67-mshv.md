# Voce 67 — vista MSHV (commit 5540d23fc sul ramo mshv-67, worktree src-mshv, niente push)

File toccati (per il merge):
- widgets/NbmPingDisplay.cpp, widgets/NbmPingDisplay.hpp
- widgets/mainwindow.h, widgets/mainwindow_nbmlayout.cpp, widgets/mainwindow_settings.cpp
- translations/wsjtx_*.ts (20 lingue, solo aggiunte: 4 msg MainWindow + 26 nbm::PingDisplay)
- docs/COMMIT-MANCANTI.md (riga 67)

Build: NBMODES-build/wsjtx-build-mshv (script build-mshv.sh, run-mshv-test.sh fuori dal repo).
Prova: laytest, NBM_GRAB + NBM_GRAB_VIEW. laytest lasciato in vista normale.

Da seguire a parte (non della voce 67):
- Blocco di ~10 s in applyApplicationStyle quando si attiva/disattiva la vista compatta (accade anche senza display MS).
- Tendina della banda vuota nella barra in alto (vuota anche in compatta).

## Aggiunta 8/12: blocco vista compatta (commit 440959d16 su mshv-67)
- Causa: qApp->setStyleSheet (il carattere compatto sta nel foglio di stile dell'app) → ~8 s; metà nelle intestazioni
  ResizeToContents delle Impostazioni (Frequenze/Stazioni) nascoste, rimisurate a ogni passata (~30 volte).
- Correzione in widgets/mainwindow.cpp (applyApplicationStyle): intestazioni delle finestre nascoste messe a Interactive
  durante setStyleSheet, poi ripristinate. A pari condizioni 3,9-7,1 s invece di 8,2-19 s.
- Resta ~4 s: tendine nascoste (0,5 s), rig_combo_box (0,4 s) e il ripolish ripetuto per gli stili annidati.
  Per toglierlo davvero il carattere compatto non dovrebbe stare nel foglio di stile dell'app (ma le regole del tema
  tipo «QMainWindow QPushButton {font-size}» rendono rischiosa una regola con selettore a proprietà).
- Non provato: aprire Impostazioni › Frequenze dopo un cambio di vista (le colonne dovrebbero riadattarsi da sole).

## Aggiunta 8/12: tendina banda vuota (commit b8c311afd su mshv-67)
- Causa: nbmFillCompactCombos cercava il pulsante di banda premuto; la banda scelta si segna solo con lo stile g_nbmSel.
- Correzione: nbmIsSelectedPill() in widgets/mainwindow.cpp, usata in widgets/mainwindow_nbmlayout.cpp.

## O9 (8/12) su mshv-67
- d5ae17218: vista MSHV con waterfall WSJT-X dentro la finestra nei modi non MS (display MS solo nei modi MS),
  margini/bordi a zero. File: mainwindow_nbmlayout.cpp, mainwindow.h, NbmTheme.cpp, widegraph.cpp, COMMIT-MANCANTI.md.
- 36ce5fff9: Strumenti › Prove e confronti › MSHV in parallelo (confronto). File nuovi NbmMshvParallel.{hpp,cpp},
  NbmMshvConfig.hpp; CMake/Sources.cmake, mainwindow_nbmmenus.cpp, test_nbm_settings_keep_keys.cpp, 20 .ts.
- docs/OSSERVAZIONI-IC8TEM.md (O9) sta in src-fix, non tracciato, di un'altra sessione: non l'ho toccato.
- ATTENZIONE: d5ae17218 e 36ce5fff9 (O9) sono un DOPPIONE di 32f3dc639, a15d3f017, 33240626b già in lavoro-locale:
  NON unirli. Da unire da mshv-67 solo 5540d23fc (voce 67), 440959d16 (blocco compatta), b8c311afd (tendina banda).
