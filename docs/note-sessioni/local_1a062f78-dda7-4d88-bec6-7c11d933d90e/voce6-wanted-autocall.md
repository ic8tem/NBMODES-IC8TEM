# Voce 6 — Ricercati, chiamata automatica al CQ (sessione v6)

- Ramo `v6-wanted` (worktree `src-v6`): d5804c9ab (voce), cbffe6780 (include), 7d0d07abb + affa114be (stato), 02b22bec9 (prova a vista). Non unito, non spinto.
- Compilato in `wsjtx-build-v6` (1.5.1-v6, `build-v6.sh`, -j3): `nbmodes.exe` collegato senza errori; `test_nbm_wanted_call` 14/14.
- Avvio con avvia-prova.sh wsjtx-build-v6 --test-mode --rig-name=laytest-v6: parte, decoder ok. I primi tentativi (crash/timeout del decoder) erano SOLO il PATH senza hamlib/fftw (lancio da PowerShell): errore mio, non il PC carico. Casella non ancora vista a schermo (accesso allo schermo non concesso).
- Prova a vista FATTA con foto interna: NBM_TEST_GUI=1 NBM_WANTED_TEST=<prefisso> avvia-prova.sh wsjtx-build-v6 --test-mode --rig-name=laytest-v6 (copia con MyCall=I0TST, MyGrid=JN70). Foto v6/voce6-finestra.png (casella accesa, K1ABC) e v6/voce6-chiamata.png (DX K1ABC, Tx1 K1ABC I0TST JN70, Abilita TX rosso). Nessuna PTT. Resta la prova in aria.
- Da sapere all'unione: tocca `mainwindow.h` (include + 4 membri), `mainwindow.cpp` (2 righe: `nbmWantedCollect` in
  readFromStdout, `nbmWantedComplete` dopo `nbmHuntComplete`), `mainwindow_nbmlayout.cpp` (casella), `CMake/Sources.cmake`,
  `tests/unit/common/CMakeLists.txt`, `wsjtx_it.ts` (4 messaggi), manuali it/en, COMMIT-MANCANTI voce 6.
