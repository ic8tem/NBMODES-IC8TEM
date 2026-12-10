# Voce 24 — N5 decodifiche false nei modi MS (ramo locale `v24-false-ms`, worktree `NBMODES-build/src-v24`, niente push)

File toccati (per il merge):
- widgets/NbmFalseDecode.cpp, widgets/NbmFalseDecode.hpp (nbm::n5MsSuspect, n5MsTextMode, n5LineMode)
- widgets/displaytext.cpp (segno N5 subito dopo il blocco N2)
- widgets/mainwindow.cpp (include + 1 riga in nbmFastDecodeLine: nbm::n5LineMode () = modo vero della riga)
- tests/unit/common/test_nbm_colors.cpp, tests/unit/common/test_displaytext.cpp
- CMake/Mshv.cmake (nbm_ms_gen / nbm_ms_ndecode anche su Windows, EXCLUDE_FROM_ALL), tools/mshv_ms/ms_ndecode.cpp
- docs/COMMIT-MANCANTI.md (riga 24 e scheda ### 24)
Nessuna stringa nuova dell'interfaccia (solo LOG_INFO): niente .ts.

Banco (fuori dal repo, contiene WAV di IC8TEM): NBMODES-build/bench-v24 (rumore.py, ms_run.sh, msk_wsjtx.sh, analisi.py).
Attenzione: l'uscita di nbm_msk144_bench contiene NUL, grep la scarta come binaria (usare tr -d '\000' | grep -a).
