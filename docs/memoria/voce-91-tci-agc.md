# Voce 91 – NBMODES regola il guadagno RX via TCI

Proposta di IZ0JNY. Ramo `v91-tci-agc`, commit `575c1c4dd` (unito in lavoro-locale) e `d4afcd869` (manopola, da unire), worktree `src-v91`, build `wsjtx-build-v91`.
Niente push.

## Cosa fa
- Spunta «Consenti a NBMODES di regolare l'AGC» (EN «Allow NBMODES to adjust AGC»).
- Sta in Impostazioni › Radio, sotto «Server TCI». Si vede solo con radio TCI.
- Chiave `[Configuration] NBM\TciAutoAgc`. Spenta di serie.
- Va messa nel gruppo `[Configuration]`, non in `[NBM]`. Il file .ini ha fine riga CRLF.

## Comandi TCI
- Guadagno RX: `agc_gain:<rx>,<dB>;` per scrivere, `agc_gain:<rx>;` per leggere.
- Era già mappato come `Cmd_AgcGain` in TCITransceiver, ma nessuno lo gestiva. Ora sì.
- La prima lettura diventa il valore base.
- Se l'operatore cambia il guadagno a mano, il suo valore resta e la regolazione si ferma (vedi sotto).
- NBMODES si muove al massimo di ±20 dB dalla base.
- Alla chiusura della radio (`do_stop`) e allo spegnimento della spunta il guadagno torna alla base.
- Non tocca mai il guadagno in TX (PTT_ o requested_PTT_ attivi).

## Regolazione
- Logica pura in `Audio/NbmTciAgc.hpp`, test in `tests/unit/common/test_nbm_tci_agc.cpp` (12/12).
- Misura: la media della barretta `m_px` (dB) su tutto il periodo.
- Bersaglio 30 dB. Comincia a correggere oltre ±6 dB e smette entro ±3 dB.
- Passo massimo 3 dB, uno ogni 2 periodi buoni.
- I periodi con TX, Tune o `g_iptt` vengono scartati.
- Picco ≥ 85 dB = sovraccarico: scende di un passo subito.
- Fine periodo: quando `m_ihsym` riparte.
- Aggancio: `MainWindow::nbmTciAgcFeed` in `mainwindow_nbmlayout.cpp`, chiamato da `dataSink`.
- Il comando passa per `Transceiver::rx_gain_step/rx_gain_restore`. EmulateSplit e TxInhibit lo inoltrano.

## Finto server TCI
- Script node `v91-prove/tcisim-agc.js <porta> <secondi> <registro>`. Non serve Python.
- Fa il WebSocket a mano, risponde ai comandi e manda audio RX finto.
- Il livello del rumore segue `agc_gain`, così si vede la regolazione chiudere l'anello.
- Audio TCI binario: intestazione di 64 byte (ricevitore, frequenza, formato 3 = float32, codec, crc, lunghezza, tipo 1 = RxAudio, canali), poi i campioni.
- Trappola: nel frame WebSocket la lunghezza va scritta col formato più corto (16 bit fino a 65535). Con 64 bit Qt chiude la connessione ogni 5 s.
- Trappola: aspettare che la porta sia libera prima di rilanciarlo, altrimenti EADDRINUSE e prova persa.
- Configurazione di prova: TCI 127.0.0.1:40991, TCIAudio=true, NBM\TciAutoAgc=true, profilo `prova-v91`.
- Esito: agc_gain 40 → 43 → 46 → 49 → 52, un passo ogni 30 s in FT8. La barretta arriva a 20 dB, fascia «OK».

## Da provare con la SunSDR vera
- Quanto vale davvero agc_gain: minimo, massimo, passo.
- Che effetto ha con AGC normal, fast e off.
- Che in TX non arrivi nessun comando agc_gain.
- Se ±20 dB e 3 dB a passo sono valori sensati sulla radio.

## Collaudo in locale (9/12 sera)
- Chiusura ordinata: si manda WM_CLOSE alla finestra (`CloseMainWindow` in PowerShell), non `timeout`.
  Script `v91-prove/collaudo-chiusura.sh`. Esito: alla chiusura parte `agc_gain:0,40;` prima di `audio_stop`. Funziona.
- Manopola dell'operatore: `SIM_MANOPOLA=<secondi>:<dB>` nel finto server. Script `v91-prove/collaudo-manopola.sh`.
  Esito: 43, 46, manopola a 30, poi 33, 36, 39; alla chiusura torna 30. Il nuovo punto di partenza funziona.
- Così NBMODES andava contro l'operatore. IC8TEM (10/12) ha deciso: dopo la manopola ci si ferma.

## Manopola ferma la regolazione (10/12, commit d4afcd869)
- Se l'operatore cambia agc_gain a mano (manopola o ExpertSDR), il suo valore resta.
- NBMODES smette di regolare finché la spunta non si spegne o la radio non si richiude.
- La risposta al nostro comando non conta come manopola, anche se la radio la limita (`agc_gain_await_echo_`).
- Alla chiusura si dimentica il valore letto: alla riapertura si rilegge dalla radio.
- Collaudo (`collaudo-manopola3.sh`): 43, 46, manopola a 30, poi nessun passo; alla chiusura resta 30.
  Senza manopola la chiusura rimette ancora 40.
- Una chiusura con WM_CLOSE su quattro non è riuscita (finestra rimasta aperta, nessun audio_stop).
  Non si è ripetuta: probabile caso, da tenere d'occhio.
- Non provato: spegnere la spunta a programma aperto (serve un clic nelle Impostazioni).
