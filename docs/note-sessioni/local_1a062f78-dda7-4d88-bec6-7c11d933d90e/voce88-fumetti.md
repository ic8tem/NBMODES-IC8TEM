# Voce 88 - fumetti lunghi a capo (9/12)
Ramo `v88-fumetti` (worktree src-v88, da lavoro-locale cdd80da1d): commit 5cda97b0f + 360a3aa7b. Build: wsjtx-build-v88 (build-v88.sh).
- widgets/NbmToolTipWrap.* + 2 righe in main.cpp: filtro sull'app che agisce su QTipLabel (Show / Resize da visibile):
  testo semplice > 480 px -> `<p style='white-space:pre-wrap'>` + escape, larghezza 480 px; HTML lasciato (solo cap, non tabelle/pre/nowrap).
- NBM_TIP_WRAP=0 lo spegne. Aggancio di prova: NBM_TEST_GUI + NBM_TIP_SHOTS=<dir> [NBM_TIP_ACTION=<QAction>, NBM_TIP_COUNT, NBM_TIP_NAMES, NBM_TIP_QUIT].
  Script: run-v88-test.sh <dir> <it|de> <1|0> [azione]. Foto: NBMODES-build/v88-shots/.
- Prova test_nbm_tooltip_wrap 10/10. Prima 950-1788 px su un rigo; dopo 494 px su 2-6 righe (it e de).
- Conflitti possibili: solo CMake/Sources.cmake (1 riga in fondo a wsjt_qt_CXXSRCS), main.cpp (include + 1 riga dopo la creazione dell'app), tests/unit/common/CMakeLists.txt.
