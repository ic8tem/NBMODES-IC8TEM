# Voce 40 — U7 «Mi chiama» nel riquadro TX (ramo locale `v40-michiama`, worktree `NBMODES-build/src-v40`, niente push)

FATTA: commit 253e3de30 (da lavoro-locale cdd80da1d). test_displaytext 70/70.

Bozzetto nuovo (da far approvare a IC8TEM): docs/bozzetti/MiChiama-proposta.html/.png, variante A sobria (scritta nel
codice) e B (riquadro TX arancio, scartata: il clic sul riquadro cambia già primo/secondo periodo). Il bozzetto del 1/12
resta nella storia di git.

Cosa fa: QLabel `nbmTxCallsMe` nella scheda QSO, sotto la riga orologio + «TX 00/30», con al massimo 3 righe di chi mi
chiama nell'ultimo periodo decodificato (elenco `nbmCallsMe` della voce 8 filtrato da `nbm::callsMeLastPeriod`, sparisce
dopo 2 periodi senza righe nuove; riga accorciata `nbm::callsMeShortLine` = «dB Hz messaggio»). Rosso, blu se è il DX
del QSO. Clic = `DisplayText::nbmAnswerCallsMe` = come il doppio clic in Attività di banda (stessi modificatori).
Spenta di serie: Vista › «Chi mi chiama sotto il riquadro TX» (`NBM/TxCallsMe`) oppure tasto destro su «TX 00/30».
Nella vista compatta la scheda QSO sparisce e con lei le righe.

File toccati (per il merge): widgets/displaytext.h/.cpp (funzioni nbm:: nuove + nbmAnswerCallsMe; la striscia della
voce 8 ora la usa per il doppio clic), widgets/mainwindow_nbmlayout.cpp (blocco dopo `info->addLayout (clkRow)` e demo
`NBM_TXCALLSME_DEMO` prima di NBM_PILEUP_DEMO), tests/unit/common/test_displaytext.cpp (2 prove txCallsMe*),
translations/wsjtx_it.ts (3 stringhe), manuali it/en (riga «Scheda dei comandi»), COMMIT-MANCANTI voce 40.
manual_*.html/pdf NON rigenerati (si fa all'uscita).

Prova a vista: NBMODES-build/v40-shots/v40-1366.png, v40-1920.png (run-v40-test.sh, via avvia-prova.sh,
--test-mode --rig-name=laytest-v40). Il clic vero sulla riga non è provato a mano: è provato nel QtTest
(nbmAnswerCallsMe -> selectCallsign), il collegamento linkActivated no.
Build: NBMODES-build/wsjtx-build-v40, script build-v40.sh, log build-v40-1/2.log.
