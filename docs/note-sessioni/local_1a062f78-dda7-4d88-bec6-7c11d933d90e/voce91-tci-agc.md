# Voce 91 – AGC/guadagno RX via TCI (IZ0JNY)

Ramo `v91-tci-agc` (da `lavoro-locale` f39f053fa), worktree `src-v91`, build `wsjtx-build-v91` (`build-v91.sh`, test accesi).
Commit **575c1c4dd**, niente push, niente unione.

## Cosa fa
- Spunta «Allow NBMODES to adjust AGC» / «Consenti a NBMODES di regolare l'AGC», Impostazioni › Radio sotto «Server TCI»
  (figlio del gruppo CAT, inserito in codice come il riquadro Icom LAN della voce 68), visibile solo con radio TCI.
  Chiave `[Configuration] NBM\TciAutoAgc`, spenta di serie.
- `Audio/NbmTciAgc.hpp` (puro): media di m_px per periodo, bersaglio 30 dB, isteresi ±6/±3, max 3 dB ogni 2 periodi,
  periodi con TX/Tune/g_iptt scartati, picco >= 85 -> giù. `applyStep` con limiti.
- `MainWindow::nbmTciAgcFeed` (mainwindow_nbmlayout.cpp, dopo nbmLevel) chiamata da dataSink (1 riga in mainwindow.cpp);
  fine periodo = m_ihsym che riparte.
- `Transceiver::rx_gain_step/rx_gain_restore` (vuoti), inoltrati da EmulateSplit/TxInhibit; TCITransceiver usa
  `agc_gain:<rx>,<dB>;` entro ±20 dB dal valore letto all'avvio (Cmd_AgcGain ora gestito), restore in do_stop e allo spegnimento spunta.

## Prove
- test_nbm_tci_agc: 12/12.
- Foto della spunta: `voce91-spunta-radio-it.png` (NBM_SETTINGS_DEMO=1, --test-mode --rig-name=prova-v91).
- Simulatore `voce91-tcisim-agc.js <porta> <secondi> <registro>`: WebSocket a mano, eco dei comandi, audio RX finto
  (rumore il cui livello segue agc_gain). Config prova `qttest/NBMODES-IC8TEM - prova-v91 - test` (TCI-client1 127.0.0.1:40991,
  TCIAudio=true, NBM\TciAutoAgc=true). Esito: agc_gain 40 -> 43 -> 46 -> 49 -> 52, un passo ogni 30 s (FT8), barretta a 20 dB «OK».
- NON provato: ripristino a chiusura (timeout uccide il processo), comportamento in TX (regola: mai TX), SunSDR/ExpertSDR veri:
  la portata reale di agc_gain e il suo effetto con AGC normal/fast/off vanno verificati sulla radio.
- Attenzione: chi lancia il simulatore deve aspettare che la porta sia libera (due mie corse sono andate a vuoto per questo).

## Collaudo in locale (9/12 sera, build wsjtx-build-v91, stesso codice unito in lavoro-locale)
- QtTest test_nbm_tci_agc: 12/12 (`v91-prove/collaudo-qttest.txt`).
- Chiusura ordinata (WM_CLOSE alla finestra, `v91-prove/collaudo-chiusura.sh`): 40 -> 43 -> 46 -> 49, alla chiusura
  `agc_gain:0,40;` prima di `audio_stop` (sim4.log). Programma chiuso da solo.
- Manopola girata dall'operatore (`SIM_MANOPOLA=70:30`, `collaudo-manopola.sh`): 43, 46, manopola a 30,
  poi 33, 36, 39; alla chiusura `agc_gain:0,30;` (sim5.log). Il nuovo centro funziona.
- Dubbio di progetto: dopo la manopola NBMODES riprende a correggere subito, cioè «contrasta» l'operatore
  (entro ±20 dB dal nuovo centro). Si potrebbe fermare la regolazione dopo un intervento a mano.
- Ancora non provati: TX (vietato), spegnimento della spunta a programma aperto (serve un clic), SunSDR vera.

## 10/12: la manopola ferma la regolazione (commit d4afcd869 su v91-tci-agc, da unire in lavoro-locale)
- Scelta di IC8TEM. Collaudo: 43, 46, manopola a 30, poi niente; la chiusura lascia 30. Senza manopola la chiusura rimette 40.
- Una chiusura WM_CLOSE su quattro non riuscita, non ripetuta.
