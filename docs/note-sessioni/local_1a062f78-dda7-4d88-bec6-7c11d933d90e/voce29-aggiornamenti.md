# Voce 29 – canale sviluppo provato (ramo v29b-aggiorna, commit b0621514a)
- Difetto corretto: `1.6.0-dev1` non era -dev e valeva quanto `1.6.0`; dopo la -dev1 la -dev2 della stessa versione non arrivava mai.
- Ordine ora: 1.5.1 < 1.6.0-dev1 < 1.6.0; -dev < -dev1 < -dev2 < -dev10; 1.6.0-rc1-dev < 1.6.0-rc1.
- `nbm::version::pickRelease` (tolta da Updater::onReleases); prova test_nbm_version_compare 55/55 (build wsjtx-build-v29b, -DNBM_SVILUPPO=ON, versione 1.6.0-dev1; anche nbmodes.exe compila).
- Prova a vista FATTA 9/12 alle 03:50 (foto voce29-prova-a-vista.jpg): «Prova: sarebbe scaricata la 1.6.0-dev3 (canale sviluppo)». Serve anche NBM_TEST_GUI=1, altrimenti con --test-mode il menu Aggiornamenti non esiste.
  NBM_UPDATE_RELEASES_FILE=<questa cartella>\voce29-releases-finte.json, poi nbmodes --test-mode --rig-name=laytest-v29,
  menu Aggiornamenti › Controlla ora → atteso «Prova: sarebbe scaricata la 1.6.0-dev3 (canale sviluppo)» (build 1.6.0-dev1 con NBM_SVILUPPO).
- Nessuna release, nessun push, nessuna richiesta a GitHub.
