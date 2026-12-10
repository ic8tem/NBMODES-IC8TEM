# Voce 8 — Attività di banda: evidenze e «chi mi chiama» sempre visibile (ramo locale `v8-evidenze`, worktree `NBMODES-build/src-v8`, niente push)

Stato delle quattro evidenze: nuovo DXCC/banda e quadrato nuovo c'erano già (sfondo riga + grassetto); LoTW = pallino,
già acceso di serie (`NBM/LotwMark` true). Mancava «chi mi chiama sempre visibile»: fatto.

Cosa fa: in Attività di banda (solo `high_volume_`, non Frequenza Rx) una striscia in cima (QLabel figlio della
viewport, `nbmCallsMeStrip`) mostra le righe a me che NON sono in vista (scorse via, o nascoste da «solo CQ»),
max 3 stazioni, 4 periodi (contati da `new_period`), rosso / blu se DX del QSO. Freccia ↑/↓ o «·» se non scritta.
Clic = la riga torna in vista (dopo doubleClickInterval); doppio clic = `selectCallsign(line, call, mods, call)`.
Se la riga a me è in vista la striscia non c'è (non toglie righe agli schermi piccoli).

File toccati (per il merge):
- widgets/displaytext.h: `nbm::CallsMeEntry`, `nbm::CallsMeList`, membri/metodi nbmCallsMe* in fondo alla classe, `eventFilter`
- widgets/displaytext.cpp: costruttore (striscia + timer), funzioni nuove dopo il costruttore, `clear`, fine di
  `updateReturnToLiveButton`, `nbmUpgradeSourceMark` (retext (W)->(WM)), `new_period` (expire), `displayDecodedText`
  (ramo bCQonly, ramo myCall: nbmCallsMePartner, riga doppia Fox, fine funzione)
- tests/unit/common/test_displaytext.cpp: 3 prove nuove (callsMe*)
- translations/wsjtx_it.ts: 1 stringa (tooltip della striscia)
- manual/manuale-it.md: riga «Attività di banda» in «Le zone della finestra»
- mainwindow.cpp non toccato: readFromStdout e nbmFastDecodeLine passano già da displayDecodedText.

FATTA: commit 894af660a sul ramo v8-evidenze (niente push). 68/68 prove test_displaytext passano.
In più rispetto a sopra: striscia limitata a 1/3 dell'altezza visibile (almeno 1 riga); tests/unit/common/CMakeLists.txt
aggiunge NbmMsPriori.cpp a test_displaytext (link rotto dopo la voce 23, non mio); mainwindow_nbmlayout.cpp: demo
NBM_TEST_GUI+NBM_CALLSME_DEMO (vicino a NBM_PILEUP_DEMO). Schermate laytest: NBMODES-build/v8-shots/ (1366 con
striscia, 1920 senza perché le righe sono in vista). Script: NBMODES-build/build-v8.sh, run-v8-test.sh.

## Aggiornamento 9/12 pomeriggio (richiesto da IC8TEM)
Due commit in piu' su v8-evidenze, sopra 894af660a (da unire tutti e tre):
- 9184b8926: la striscia non taglia il testo a destra (Attivita' di banda stretta: segnale + messaggio, poi «…").
- 7495f255e: nessuna riga tagliata a meta' sopra/sotto la striscia (parte dal bordo alto, finisce sul fondo di una riga).
test_displaytext: 69/69. Schermate: v8-shots/laytest-1366c.png e laytest-1366d.png.
