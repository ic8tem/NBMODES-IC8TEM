# Voce 36 — V12 TCI robusto (sessione v36)

- Commit `ae84a4ef1` sul ramo `v36-tci` (worktree `src-v36`), non unito, non spinto.
- Tocca solo `Transceiver/TCITransceiver.cpp/.hpp` (+ file nuovo `Transceiver/NbmTciLink.hpp`), banco TCI, `wsjtx_it.ts`
  (1 messaggio dopo «TCI failed set rxfreq»), manuali (1 riga), COMMIT-MANCANTI. `mainwindow.cpp` NON toccato.
- Provato: `test_nbm_tci_link` 10/10; `TCITransceiver.cpp` compila (oggetto singolo in `wsjtx-build-v36`).
- NON provato: caso `server_drop_in_receive_reconnects_without_failure` in `test_tci_transceiver_characterization`
  e la prova a vista: il disco C: si è riempito (9/12 ~4.25, «No space left on device»).
- Pronto per la prova a vista: config `qttest/NBMODES-IC8TEM - laytest-v36 - test` (TCI-client1 su 127.0.0.1:40991)
  e finto server node `C:\Users\IC8TEM\AppData\Local\Temp\claude\s\843135321011\scratchpad\tcisim.js <porta> <secondi>`
  (greeting spezzato a metà comando, si spegne dopo N secondi per simulare la caduta).
- Da sapere all'unione con la voce 31: una caduta TCI in TX arriva a `rigFailure`, che con la v31 riprova ogni 5 s.
- Da fare: `Configuration::handle_frequency_result` chiude ancora la radio sui «Failed» (frequenza rifiutata);
  potenza `drive_` sul cursore TX; `do_txvolume`; prova su SunSDR/ExpertSDR veri.
