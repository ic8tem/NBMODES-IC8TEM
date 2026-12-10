# Voce 120 – TCI robusto (resto della voce 36)

Ramo `v120-tci-robusto` (da `rel172`), worktree `src-v120`, build `wsjtx-build-v120` (`build-v120.sh`, -j 1, prove accese).
Niente push. Provato SOLO con il server TCI finto della prova (QWebSocketServer), mai con un SDR vero.

## Cosa fa
- **Server riavviato** (porta chiusa e poi riaperta): i tentativi ogni 5 s (voce 36) trovano la porta chiusa
  senza guasto; quando riapre, il collegamento torna da solo con l'avvio rifatto e la frequenza dell'operatore.
- **Frequenza RX rifiutata** dall'SDR (nessuna conferma in 2 s o un'altra frequenza): niente eccezione.
  `TransceiverBase::refuse_frequency` chiude l'operazione «Failed» con base `Readback` e la frequenza vera.
  `Configuration::handle_frequency_result`: con il TCI e base Readback NON chiude la radio; nuova generazione
  del FrequencyAdapter e avviso non bloccante (frequency_failure). Un guasto vero (base Retained) chiude come prima.
- Dopo un rifiuto la TX non parte (`do_ptt` lancia «did not accept the frequency»): con Fake It la frequenza RX
  e' quella di TX, non si trasmette altrove. Niente comando di modo dopo il rifiuto.
- **Fake It**: l'eco della frequenza TX (all'inizio della TX o in ritardo dopo il ritorno in RX) in
  `EmulateSplitTransceiver::handle_frequency_observation` va sul percorso TX, mai come lettura RX.
- **Potenza dell'SDR** (`drive`): `query_rf_power`/`set_rf_power` come la voce 47 (cursore Potenza).
  Lettura `drive:<rx>;`, scrittura `drive:<rx>,<%>;` solo quando l'operatore muove il cursore; il cambio fatto in
  ExpertSDR/Thetis arriva al cursore; caduta del collegamento = cursore nascosto, riletto alla ripresa.
  Con ExpertSDR2 (non ESDR3/Thetis) il formato e' `drive:<%>;`.

## Prove
- Nel banco `test_tci_transceiver_characterization` (server finto): `server_restart_reconnects_after_refused_attempts`,
  `unacknowledged_rx_vfo_is_refused_boundedly_and_connection_stays_open` (prima si aspettava il guasto),
  `refused_frequency_request_reports_readback_and_blocks_tx`, `fake_it_tx_echo_is_not_adopted_as_rx_frequency`,
  `sdr_drive_reaches_power_slider_and_is_written_only_on_request`.
- `TciSimServer::listen (port)`: riapre sulla stessa porta (server riavviato).

## Da provare con l'SDR vero (IC8TEM)
- Che ExpertSDR/Thetis rispondano a `drive:0;` e in che scala (0-100).
- Come rifiuta davvero una frequenza (silenzio o un'altra frequenza).
- Eco della frequenza TX con Fake It: quando arriva davvero.

## Prova instabile test_tci_transceiver_characterization (10/12)
- Prima (eseguibile della 1.7.1, wsjtx-build-171b): da sola 20/20 passate; sotto carico (4 copie in parallelo
  x 8) 30/32, le 2 fallite sempre `split_and_tx_vfo_settle_before_ptt` («TCI failed to enable split»).
- Causa: do_start manda «split_enable:false» senza aspettare la conferma; sotto carico la conferma arriva
  mentre rig_split aspetta la risposta al suo «split_enable:0,true» e chiudeva l'attesa (tci_done5 con
  qualunque split_enable). Correzione: l'attesa si chiude solo con la risposta attesa (split_ == requested_split_).
- Prova deterministica nuova `late_startup_split_acknowledgement_does_not_end_split_wait`: senza la correzione
  fallisce, con la correzione passa (prova contraria fatta). Idem per `fake_it_tx_echo_is_not_adopted_as_rx_frequency`.
- Dopo: 1 corsa completa 50/50 passate. Le 20 ripetizioni «dopo» NON fatte (lavoro interrotto il 10/12 ~14.30):
  la corsa ctest partita e' fallita in 0,1 s anche per test_tci_sim_smoke e test_nbm_tci_link: problema di
  ambiente della corsa (da rifare con PATH di hamlib/fftw/ucrt64), non un esito.

## Stato al 10/12 (INTERROTTO)
- Compilate solo le prove TCI in wsjtx-build-v120 (wsjt_qt con Configuration.cpp compreso); il programma
  intero (wsjtx) NON compilato, quindi nessuna prova a vista della frequenza rifiutata nella finestra.
- Da fare: 20 ripetizioni dopo (da sola e sotto carico), ctest TCI, compilare wsjtx e provare a vista con un
  finto server node (banda rifiutata: avviso non bloccante, collegamento TCI aperto, nuova banda funziona),
  riga in COMMIT-MANCANTI.
