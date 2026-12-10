# Voce 7: Hound automatico (ramo v7-hound, worktree src-v7, build wsjtx-build-v7)

- Logica pura: `HoundAutoTracker.hpp/.cpp` (riconosce il Fox dai messaggi composti in 2 periodi, coda stimata, decide passaggio/ritorno).
- Agganci: `widgets/mainwindow_houndauto.cpp` (file nuovo), 19 righe in `mainwindow.h` (prima di `nbmMaSetup`),
  1 riga in `mainwindow.cpp` `readFromStdout` dopo `processFoxSignals`, 1 riga in `mainwindow_nbmnew.cpp` `nbmSetupNewFeatures`.
- CMake: `HoundAutoTracker.cpp` e `widgets/mainwindow_houndauto.cpp` in `CMake/Sources.cmake`; test `test_hound_auto_tracker` in `tests/unit/common/CMakeLists.txt` (dopo la policy Hound).
- Possibili conflitti all'unione: `mainwindow.h` (blocco membri), `wsjtx_it.ts` (12 messaggi prima di «Who hears me» riga 72 di nbmnew), manuali it/en (paragrafo dopo «Ricercati e DXpedition»), COMMIT-MANCANTI voce 7.
- Prova a vista: `run-v7-test.sh <cartella-schermate>` (NBM_HOUND_DEMO=1, --test-mode --rig-name=laytest-v7, mai radio).
- Build: `build-v7.sh` mette /c/msys64/usr/bin IN CODA al PATH (in testa il bash di msys2 perde le variabili d'ambiente).
