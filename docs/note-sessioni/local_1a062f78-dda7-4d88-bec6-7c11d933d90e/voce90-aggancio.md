# Voce 90 – aggancio di un nominativo (tasto destro su Abilita TX)

Ramo `v90-aggancio` (da `lavoro-locale` 4e6fd36a5), worktree `src-v90`, compilazione `wsjtx-build-v90` (`build-v90.sh`, test accesi).

## Cosa fa
- Tasto destro su Abilita TX (`ui->autoButton`, lo stesso pulsante in tutte le viste) con Nominativo DX pieno: arma; di nuovo: disarma.
  Campo vuoto: avviso in barra e fumetto, nulla di armato.
- Segni: cornice arancione sopra il pulsante (figlio trasparente, lo stile di check_button_color non si tocca),
  etichetta nella barra di stato «In attesa di K1ABC» / «Chiamo K1ABC (n/max)» / «QSO con K1ABC», riga in più nel fumetto.
- Ogni riga decodificata passa PRIMA dei filtri (`nbmCallArmCollect` subito prima di `nbmDecodeStatsLine`/`applyFiltering`).
- A fine decodifica (`nbmCallArmComplete`, dopo `nbmActivityCheckWindow`): scatto = `processSyntheticMessage` come il doppio clic
  (come voce 6) + Abilita TX (origine Automatic). Max cicli = watchdog×60/(2×periodo) (watchdog 0 = 6 min).
  Senza risposta: TX spenta, di nuovo in attesa (armato). QSO avanti: sequenza normale. Disarmo: QSO nel log (acceptQSO),
  Halt TX (on_stopTxButton_clicked, quindi anche Esc/Alt+H), tasto destro. Non scatta con Fox/Hound, MA, Caccia, QSO con altri.

## Agganci (per l'unione)
- mainwindow.cpp: 5 righe (collect, complete, acceptQSO, createStatusBar → setup, fine check_button_color → decorate).
- mainwindow_slots.cpp: 1 riga in on_stopTxButton_clicked. mainwindow.h: include + blocco dopo `nbmHuntQsoLogged`.
- Sources.cmake: `NbmCallArm.cpp` dopo NbmFsk441Seq, `mainwindow_nbmcallarm.cpp` dopo mainwindow_nbmnew.
- tests CMakeLists: blocco dopo test_nbm_fsk441_seq (NON in fondo, dove aggiunge la voce 6).
- Distanza dalle righe della voce 6 in readFromStdout: 2 righe invariate in mezzo.

## Prova a vista
`NBM_TEST_GUI=1 NBM_CALLARM_DEMO=<CALL> NBM_CALLARM_DEMO_PNG=<prefisso>`: a 10 s arma, foto -armato/-fumetto,
a 16 s decodifica finta «CQ <CALL> JN70», foto -scattato, poi TX spenta e foto -attesa.

## Esito (9/12, 13:05)
- Commit su v90-aggancio: 810a5c02d (funzione) + 325c85b3d (scritta visibile anche col layout NBM, prova estesa). Niente push.
- test_nbm_call_arm (build cmake): 8 passati, 0 falliti.
- Prova a vista, solo --test-mode --rig-name=laytest-v90 (NBM_TEST_GUI, NBM_CALLARM_DEMO=K1ABC), vista normale e JTDX:
  armato col tasto destro (cornice arancione, «In attesa di K1ABC», fumetto) -> decodifica finta di K1ABC immessa prima dei filtri ->
  Tx1 «K1ABC IZ0ZZZ JN70», Abilita TX acceso, «Chiamo K1ABC (0/12)» -> TX spenta da fuori: torna in attesa ->
  seconda chiamata + 12 cicli simulati (watchdog 6 min, FT8): «nessuna risposta… TX spenta, torno in attesa», armato si, Abilita TX no ->
  secondo tasto destro: disarmato, cornice e scritta spariscono.
- Nota: nella configurazione di prova ho messo MyCall=IZ0ZZZ / MyGrid=JN70AA (qttest/... laytest-v90 - test.ini); senza un mio nominativo i messaggi sono vuoti e lo scatto sceglie Tx6.
- INCIDENTE: alle 12:44 ho lanciato per errore avvia-prova.sh wsjtx-build-v90 senza --test-mode (lo script allora non aveva il controllo):
  nbmodes v90 è partito con la config vera NBMODES-IC8TEM per circa 10 minuti; la radio non ha mai risposto (timeout hamlib, PTT «rig null»), quindi nessuna TX. File scritti: vedi messaggio alla sessione principale.
