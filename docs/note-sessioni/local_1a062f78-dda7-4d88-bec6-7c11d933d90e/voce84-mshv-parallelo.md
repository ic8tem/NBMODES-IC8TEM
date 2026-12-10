# Voce 84 — MSHV in parallelo (commit f1b5b8950 sul ramo v84-mshv, worktree src-v84, niente push)

File: widgets/NbmMshv.{cpp,hpp}, widgets/NbmMshvConfig.hpp, widgets/mainwindow_nbmlayout.cpp (aggancio
NBM_MSHVPAR_STOP_S nel blocco di avvio MshvParallel), tests/unit/common/test_nbm_settings_keep_keys.cpp,
translations/wsjtx_it.ts (1 stringa, contesto nbm::MshvCompanion), docs/COMMIT-MANCANTI.md (riga 84).
Build: wsjtx-build-v84 (build-v84.sh); QtTest 8/8. Prova: run-v84-test.sh (laytest-v84, --test-mode).

Provato: copia di C:/MSHV-IC8TEM-NEW, controllo della copia OK, finestra visibile, stop dal percorso del menu
(0,4 s, copia cancellata, nessun MSHV rimasto), chiusura NBMODES (copia cancellata), originali MSHV invariati (md5).
Non provato: righe CONFRONTO MSHV con decodifiche vere (nessun audio utile di notte); scelta fra piu' MSHV (clic).
Nota: al WM_CLOSE di taskkill MSHV-IC8TEM non si e' chiuso (si e' iconizzato); con QProcess::terminate si chiude.
