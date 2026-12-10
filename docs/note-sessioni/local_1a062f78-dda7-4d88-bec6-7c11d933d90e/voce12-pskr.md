# Voce 12 — PSK Reporter come conferma, allargato (ramo `v12-pskr`, worktree `src-v12`)

- File nuovo `widgets/NbmPskConfirm.*` (aggiunto a `CMake/Sources.cmake` e al test `test_nbm_ap_filter`).
- Ritocchi piccoli: `widgets/NbmApBenchmark.cpp` (alimenta l'archivio), `widgets/NbmMshvEngine.cpp` (banda larga),
  `widgets/mainwindow_late.cpp` (fase tardiva ≤ -20 dB), `Network/PSKReporter.cpp` (niente spot con --test-mode).
- NON tocca `mainwindow.cpp` né `mainwindow_nbmlayout.cpp`.
- Possibili conflitti all'unione: `widgets/mainwindow_late.cpp` (blocco «#9: validazione su richiesta»),
  `widgets/NbmMshvEngine.cpp` (blocco apGate_ FT8/FT4), `CMake/Sources.cmake` (riga dopo NbmApFilter.cpp).
- Build: `build-v12.sh` → `wsjtx-build-v12`.
- Esito 9/12: commit bdccb9780; compilata (build-v12-2.log) e provata a vista con --test-mode --rig-name=laytest-v12
  alle 08:56. Schermate: `voce12-prova-principale.png` (finestra principale), `voce12-prova-benchmark.png`
  (Benchmark a priori con dati finti).
