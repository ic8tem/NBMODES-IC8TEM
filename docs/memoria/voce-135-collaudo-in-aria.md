# Voce 135: collaudo in aria RX/TX guidato (IC-7300 + microHAM)

- Ramo `v135-collaudo-in-aria` (da v1.7.2), worktree `src-v135`, build `wsjtx-build-v135` (`build-v135.sh`,
  `-DNBM_COLLAUDO_ARIA=ON -DWSJT_ENABLE_TESTS=ON`). Piano e risposte di IC8TEM: `memoria/collaudo-in-aria-piano.md`.
- Nuova opzione CMake `NBM_COLLAUDO_ARIA` (implica NBM_COLLAUDO): nome app `NBMODES-COLLAUDO-ARIA` (ini e cartella
  dati nuovi anche se c'e' la vecchia build MA-MAP `NBMODES-COLLAUDO`), etichetta «NBMODES-IC8TEM COLLAUDO IN ARIA».
  Pacchetto: `NBM_PKG_PREFIX=NBMODES-COLLAUDO-ARIA`.
- Logica pura `widgets/NbmAirCheckup.hpp` (prova `test_nbm_air_checkup`, 16 casi; si compila in un minuto fuori
  dalla build con moc + g++ come la voce 102). Finestra `widgets/NbmAirCheckupWindow.cpp`; collegamento in
  `mainwindow_collaudo.cpp` (segnali `Configuration::transceiver_update` e `transceiver_failure`: niente modifiche
  a mainwindow.cpp/.h).
- Testi in italiano nel codice (build solo per IC8TEM, come la vecchia NbmCollaudo): niente voci in wsjtx_it.ts.
- La finestra legge ALL.TXT e ADIF «in coda» (dal punto in cui erano) e i WAV nuovi della cartella di salvataggio
  (livello = 20·log10 RMS, stessa scala dei dB del misuratore). Potenza mW, ROS x100, ALC per mille da TransceiverState.
- Credenziali nell'ini: EQSLPasswd, EQSLUser, CloudLogApiKey, IcomLanUser, NBM/QrzXml/User, NBM/Dm4x/Login,
  NBM/Sdr/AngelApi, access_token; QRZ/Club Log nel portachiavi (non nell'ini). Nell'ini di QSettings i gruppi
  annidati usano «\».
- Trappola: windows.h prima di <algorithm>/std::max rompe la compilazione: va incluso per ultimo con NOMINMAX.
- La libreria wsjt_qt si compila con -Werror -Wall -Wextra: controllo rapido di un file con i flag di
  `CMakeFiles/wsjt_qt.dir/flags.make` e `g++ -fsyntax-only`.
