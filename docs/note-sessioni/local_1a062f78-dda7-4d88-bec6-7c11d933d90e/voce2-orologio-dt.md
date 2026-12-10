# Voce 2 — Orologio/DT: avviso e correzione (9/12, 02:35)

- Commit e85073277 sul ramo `v2-orologio-dt` (worktree `src-v2`, partito da lavoro-locale 8290fe103). Non unito.
- Build: `wsjtx-build-v2` (script `build-v2.sh`; lanciarlo con `MSYSTEM=UCRT64 /c/msys64/usr/bin/bash -lc "bash .../build-v2.sh"`: da Git Bash le variabili NBM_* non arrivano a build-local.sh).
- QtTest `test_nbm_clockfix`: 15/15.
- Prova a vista: `run-v2-test.sh <cartella> <scarto>` (NBM_TEST_GUI + NBM_TEST_CLOCK_NTP finge lo scarto NTP). Foto in `v2-orologio/` qui.
- File toccati anche da altre voci: `widgets/mainwindow.cpp` (guiUpdate, decode, fastSink: solo l'ora), `widgets/mainwindow_nbmlayout.cpp` (testata Attività di banda, nbmDecodeStatsDone, orologio NTP), `widgets/mainwindow.h`, `Modulator/Modulator.cpp` (voce 0 lo tocca), `translations/wsjtx_it.ts`, `tests/unit/common/CMakeLists.txt` (in coda), `docs/COMMIT-MANCANTI.md` (riga 2).
- Non provato: il clic su Correggi in finestra e la TX con la correzione (da provare in aria). Traduzioni solo in italiano.
