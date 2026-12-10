# Voce 112 — FT8 Activity: un solo comando, auto-mercoledì (10/12)

- Voce 15 di COMMIT-MANCANTI (audit 3/12 di IC8TEM). Ramo `v112-ft8-activity` (da lavoro-locale), worktree `src-v112`,
  build `wsjtx-build-v112`, script `build-v112.sh` (-j 1), foto `foto-v112.sh` + `foto-v112-ini.js`.
- Il 6/12 (13dbbd3, 32d089f) era stata fatta metà: la seconda voce di menu era nascosta ma l'azione `m_nbmActAct`
  (chiave `NBM/Activity/On`, in `nbmSetupAircraft`) esisteva ancora, con il SUO auto-mercoledì e il popup; e i
  `setChecked(false)` sparsi (fine orario) spegnevano la spunta senza passare da `nbmSetFt8Activity`.
- Ora c'è un solo comando: `m_nbmFt8Activity` (menu FT8/FT4), collegato solo a `triggered` (clic). Tutto il resto
  (tabellone #19, scheda, 1 slot del Multi Answer, già lavorato dalla serata, Caccia spenta) lo segue.
- Regola: il programma non tocca mai la spunta con un `setChecked` nudo. Passa da `nbmSetFt8Activity(on, ask)`
  (salva) o `nbmFt8ActivityOffForEvening(data)` (spento per la serata, NON salva): tutti e due spostano la spunta
  con `QSignalBlocker`, quindi niente riparte da solo.
- Auto-mercoledì: `nbmFt8ActivityAuto(startup)` all'avvio e ogni minuto (timer in `nbmSetupAircraft`). Decisioni pure in
  `widgets/NbmFt8Activity.hpp`: `eveningDate` (serata di oggi, o di ieri se passa la mezzanotte UTC), `autoStep`
  (On / OffForToday solo all'avvio / niente), `autoCutoff` (inizio serata dalle Opzioni StartUtc, UTC).
- Difetto vecchio corretto: alla ripartenza automatica l'inizio serata leggeva `NBM/Activity/Start` (ora locale) che
  dall'8/12 nessuno scrive più; ora `NBM/Activity/StartUtc`.
- Con «Stop a fine orario»: serata chiusa una volta (`NBM/Activity/AskedFor`) e ricordata in memoria; se il programma
  viene riaperto dopo la fine, l'auto-mercoledì la riaccende e al primo minuto si rispegne (solo se accesa dall'auto,
  non se l'ha riaccesa a mano l'operatore).
- `NBM/Activity/On` non si legge più; si scrive ancora come copia per chi torna a una versione vecchia.
- Prove: `NBM_FT8ACT_NOW=<ISO UTC>` finge l'ora, SOLO in --test-mode. Con `NBM_TEST_GUI` senza data finta oggi conta
  come serata (come prima). QtTest `test_nbm_ft8_activity` (date finte 15-17/12/2026).
- Nessuna stringa nuova da tradurre (riusati «FT8 Activity on» e il popup «FT8 Activity is a Wednesday event»);
  sparisce «FT8 Activity (Wednesday)» / «FT8 Activity off».
- Esito 10/12: compila (build da zero `wsjtx-build-v112`, -j 1). `test_nbm_ft8_activity` 14/14 (ctest verde).
  Prova a vista `foto-v112.sh` in --test-mode (foto 1600x1400 in `v112-shots`, la scheda FT8 Activity sta in fondo
  alla colonna destra: a 900 righe non si vede): mercoledì 18:00 comando acceso da solo, inizio serata portato
  da 09/12 a 16/12 17:00 UTC, scheda visibile; giovedì 18:00 «spenta per oggi senza salvare», scheda nascosta,
  `Ft8Activity=true` resta nell'ini; mercoledì 21:30 con Stop a fine orario e serata già chiusa: acceso all'avvio,
  spento al primo minuto. ctest completo non lanciato. Non provati a mano: clic sul menu, dialogo dell'inizio serata.
- Trappola trovata con la foto del giovedì: all'avvio la spunta è ancora spenta, quindi «spenta per oggi» deve
  guardare la chiave salvata, non la spunta (altrimenti niente avviso).
