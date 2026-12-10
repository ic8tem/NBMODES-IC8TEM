# Voce 10 / 78 — FSK441, blocco 1-4 (ramo `v10-fsk441`)

Scelta di IC8TEM (8/12 sera): proposte 1-4 di `docs/FSK441-proposte.md`, nell'ordine del file.

- Worktree `NBMODES-build/src-v10`, build `NBMODES-build/wsjtx-build-v10`, script `NBMODES-build/build-v10.sh`.
- Nuovo `widgets/NbmFsk441Seq.{hpp,cpp}`: messaggi IARU, rapporto dai ping, macchina a stati `next`, doppio clic `pick`.
- MainWindow: `nbmFsk441Active/GenMsgs/Decode/Pick/Apply` in `mainwindow_nbmlayout.cpp` (dopo `nbmGenMsTxWave`);
  ganci in `mainwindow.cpp` (`nbmFastDecodeLine`: in FSK441 niente `processWaitReplyCall`/`updateRespondTarget`/
  `auto_sequence`; `genStdMsgs`, `genCQMsg`, `processMessage`), `mainwindow_qso.cpp` (`captureLogQso`: modo FSK441).
- Non toccato: MSK144 (voce 9), decoder MSHV, `NbmMshvEngine`.
- Prove: `test_nbm_fsk441_seq` (QtTest), `nbm_fsk441_qso_sim` (QSO simulato con generatore/decoder MSHV, in `CMake/Mshv.cmake`
  dentro `WSJT_ENABLE_TESTS`).
- Possibili conflitti nell'unione: `tests/unit/common/CMakeLists.txt`, `CMake/Sources.cmake`, `CMake/Mshv.cmake`,
  `widgets/mainwindow.h` (righe aggiunte vicino a `nbmGenMsTxWave`), docs (voci 10 e 78).

## 9/12 notte: fatto
- Commit 9498c820e su `v10-fsk441` (src-v10), niente push.
- nbmodes.exe collegato; test_nbm_fsk441_seq 22/22; nbm_fsk441_qso_sim OK su 8 semi (441, 7, 2026, 1, 2, 3, 99, 1234).
- Corretto pick (doppio clic) su testo rumoroso: vince il nominativo dopo CQ più frequente.
- Attenzione build: la configurazione del 8/12 20:31 non aveva preso NbmFsk441Seq.cpp in wsjtx; serve rieseguire cmake nella cartella di build dopo il merge.
- Scontro di due make in wsjtx-build-v10 (00:52-01:58) chiuso; i 7 link falliti non miei si sono rifatti puliti.

## 9/12 mattina: collaudo a vista (senza controllo del desktop)
- Commit 00cc5677b su `v10-fsk441` (sopra 9498c820e), niente push, niente unione: va portato nella 1.6.0.
  - Difetto corretto: File › Apri in FSK441 dava 0 righe (periodCompleted partiva solo al periodo dopo) → `PingDisplay::finishPeriod()` a fine `diskDat`.
  - Intestazione del periodo in Attività di banda: FSK441 invece di MSK144.
  - Ganci di prova (NBM_TEST_GUI): NBM_FSK441_DEMO=<DX>, NBM_FSK441_WAV, NBM_FSK441_OPEN; script `NBMODES-build/run-v10-test.sh` (passa da avvia-prova.sh).
- Prove: ctest fsk441 2/2; nbm_fsk441_qso_sim OK su 8 semi; i 5 WAV danno 3/3/1/1/2 righe sia fuori sia dentro il programma.
- Foto in `NBMODES-build/collaudo-v10-fsk441/`: foto1-tx, foto2-wav, foto3-oh5k-rapporto, foto4-file-apri.
- Non provato: doppi clic (accendono la TX con QuickCall, lasciato false) e auto-sequenza con Abilita TX.
