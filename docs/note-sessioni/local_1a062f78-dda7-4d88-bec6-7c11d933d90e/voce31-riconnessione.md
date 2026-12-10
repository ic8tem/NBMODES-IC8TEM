# Voce 31 — V5 riconnessione ogni 5 s (sessione v31)

- Commit `ebe618c2c` sul ramo `v31-riconnessione` (worktree `src-v31`), non unito, non spinto.
- Compilato in `wsjtx-build-v31` (1.5.1-v31, script `build-v31.sh`); `test_nbm_reconnect` 10/10 passate.
- Collaudo a vista CAT: copia `laytest-v31` della config laytest con `Rig=Hamlib NET rigctl`, `CATNetworkPort=127.0.0.1:4599`
  (porta vuota, nessuna radio). Registro: tentativi a 5 s esatti, nessuna finestra; riquadro Stato «riconnessione: tentativo N,
  prossimo fra X s». Schermata: `v31/laytest-v31.png`.
- Audio: laytest non ha scheda scelta, quindi il riavvio della scheda non si vede a vista; coperto solo dalla prova di logica.
- Da sapere all'unione: tocca `rigFailure` (tolta la finestra modale), `showSoundInError` (tolta la finestra), timer del riquadro
  Stato in `mainwindow_nbmlayout.cpp`, `handle_transceiver_update` (una riga), `wsjtx_it.ts` (7 messaggi dopo «No receive audio»).
