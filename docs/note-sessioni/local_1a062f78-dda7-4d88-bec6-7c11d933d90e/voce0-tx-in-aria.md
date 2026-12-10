# Voce 0 – cambio della TX già in aria (sessione v0, ramo `v0-tx-tardiva`, worktree `NBMODES-build/src-v0`)

Decisioni di IC8TEM (8/12 sera, domande della sessione v0):
- limite: «Finché si decodifica» (esatto fino a ~4,4 s FT8 / ~2,1 s FT4 nello stesso QSO, poi pochi simboli sbagliati misurati);
- log: «A fine periodo di TX» (Halt prima della fine annulla);
- Multi Answer: «puoi cambiare entro 4,4sec in ft8 e 2,1sec in ft4 se non hai attivi SMSG per quella stazione»;
- CQ→risposta entro 3 s (1.3.31): «Sì, stessa regola» (limite misurato).

File toccati: `widgets/NbmTxSwitch.hpp` (nuovo), `widgets/mainwindow_txswitch.cpp` (nuovo), `widgets/mainwindow.cpp`
(`nbmFastDecodeLine` dopo auto_sequence, `guiUpdate` log rinviato, `stopTx`), `widgets/mainwindow_slots.cpp`
(`requestTxStop`), `widgets/mainwindow_multianswer.cpp` (`nbmMaCollect`, `nbmMaServeInPeriod`), `widgets/mainwindow.h`,
`CMake/Sources.cmake`, `tests/unit/common/test_nbm_tx_switch.cpp`, 22 `translations/*.ts` (una stringa).
Conflitti probabili con chi tocca `nbmMaCollect`/`nbmMaServeInPeriod` o la coda di `guiUpdate`.

Banco misure: scratchpad della sessione v0 (`meas/run.sh`, `splice.exe`): ft8sim/ft4sim + unione dei WAV nel punto del cambio,
decoder NBMODES, jt9 di WSJT-X 2.7, MSHV (`bench-v24/bin/nbm_ms_ndecode.exe 11|13`).
