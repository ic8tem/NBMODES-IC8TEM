# Voce 102: collaudo guidato IC-7300 (HF) — solo 1.7.1

- Commit 442445abd. Ramo `v102-collaudo-ic7300` (worktree `src-v102`, compilato in `wsjtx-build-v102`), da `lavoro-locale` 1d743277d.
  Va unito SOLO nella 1.7.1; la 1.7.0 dei beta tester non lo contiene (niente interruttore: basta non unirlo).
- Menu Strumenti › «Collaudo guidato IC-7300 (HF)…», finestra non modale a 16 passi, Riuscito / Non riuscito /
  Salta + nota; rapporto `collaudo-IC7300-AAAAMMGG-hhmmss.txt` (UTC) nella cartella dei log, salvato da solo a fine
  collaudo. Descrizione completa in `src-fix/docs/COLLAUDO-IC7300.md` (sul ramo).
- **Regola**: il collaudo non manda comandi alla radio e non trasmette mai; i passi in TX nominano il pulsante che
  preme l'operatore (Prova PTT, Accorda, Abilita TX) e vengono tutti dopo il passo del PTT (lo controlla la prova).
- Logica pura in `widgets/NbmIc7300Checkup.hpp` (QtCore soltanto), finestra in `NbmIc7300CheckupDialog.cpp`;
  in `mainwindow_nbmlayout.cpp` solo un include e una chiamata (`nbm::installIc7300Checkup`), per unire senza conflitti.
- Testi in inglese nel codice, italiano in `wsjtx_it.ts` contesto `NbmIc7300Checkup` (81 stringhe, aggiunte con uno
  script node). In italiano il pulsante Tune si chiama «Accorda»; Enable Tx «Abilita TX»; Fake It «Simula».
- Foto in `v102-shots/it` (4 passi + rapporto-esempio.txt). Foto: `NBM_TEST_GUI=1 NBM_IC7300_DEMO=<cartella>` in `--test-mode` (script `NBMODES-build/foto-v102.sh`).
- Lezione: la prova pura si compila e si prova in un minuto fuori dalla cartella di compilazione con
  `moc` + `g++ -I/c/msys64/ucrt64/include/QtCore -I…/QtTest … -lQt5Test -lQt5Core` (gli header Qt sono in
  `/c/msys64/ucrt64/include/Qt*`, non in `include/qt5`): utile mentre la compilazione completa è in corso.
- Non verificato: con l'IC-7300 vero (testi dei menu della radio, livelli attesi).
- Lezione: se si tocca CMake/Sources.cmake mentre gira la prima configurazione, il collegamento fallisce (undefined reference): touch di Sources.cmake e CMakeLists.txt e si ricompila.
