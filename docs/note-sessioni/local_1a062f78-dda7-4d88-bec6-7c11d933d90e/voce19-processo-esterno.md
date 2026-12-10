# Voce 19 – Airscatter + KST in un processo esterno (ramo v19-esterno, worktree src-v19)

- Commit `ba840f9db` su `v19-esterno` (da lavoro-locale b6d619f25). Niente push. Nessun file mainwindow*.cpp toccato.
- Esito: processo esterno SCONSIGLIATO. A riposo AS/KST non costano niente (laytest 606,7/101 MB spento, 606,1/98,5 acceso);
  processo Qt minimo in piu' = 35 MB impegnati / 13 MB in uso (udp_daemon).
- Costo vero: aircraft::windows() sul thread GUI, ~1,2 ms per aereo e percorso; nbmKstRows lo ripete per ogni utente KST
  (ogni 120 s e a ogni userSeen): 150 aerei x 100 utenti ~19 s di blocco, 300 x 200 ~73 s (PC carico).
- Prototipo: aircraft::mayGiveWindow (prefiltro di Lipschitz, stesse finestre), spento di serie, NBM_AS_PREFILTER=1;
  27x-63x piu' svelto. QtTest test_nbm_aircraft_prefilter (solo Qt5::Test + NbmAircraft.cpp), 20/20 passati.
- Passo dopo l'unione: una riga in nbmSetupAircraft (setPrefilter da NBM/AS/Prefilter o accenderlo di serie) + cache griglia→KstAir in nbmKstRows.
- Banchi: v19/bench.cpp, v19/bench2.cpp in questa cartella. Build: build-v19.sh (va lanciato con MSYSTEM=UCRT64 bash -lc).
