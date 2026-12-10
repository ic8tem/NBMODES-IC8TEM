# Voce 47 – cursore Potenza via CAT (9/12)

- Ramo `v47-potenza` (worktree `src-v47`), commit **9b230408a** su `lavoro-locale` cdd80da1d. Niente push, niente unione.
- Build: `wsjtx-build-v47` (script `build-v47.sh`, log `build-v47-1.log` / `-2.log`), compila senza errori.
- QtTest `test_hamlib_transceiver`: 27/27 (nuovo `rfPowerIsReadAndWrittenOnlyOnRequest`, radio finta di Hamlib, nessun PTT).
- A vista: `v47-shots/potenza-60.png` (CAT None: cursore nascosto, giusto) e `v47-shots/potenza-60b.png`
  (`NBM_RFPOWER_DEMO=60`: «Potenza 60%» accanto a Vol TX).
- File toccati fuori da Transceiver/: `Configuration.cpp/.hpp` (solo collegamento, vicino a agc_off), `CMake/Sources.cmake`
  (+1 riga), `widgets/NbmRfPowerControl.*` (nuovi), 3 righe in `widgets/mainwindow_nbmlayout.cpp` (dopo `txGrp->addWidget (txSpin)`).
- Restano: le 3 stringhe `nbm::RfPowerControl` nelle altre 19 lingue; collaudo con IC-7300/7610/9700 vera.
