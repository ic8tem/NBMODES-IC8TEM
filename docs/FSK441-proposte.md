# FSK441 in NBMODES — proposte (8/12/2026)

Raccolta requisiti con IC8TEM, 8/12. Nessun codice scritto: solo proposte. **Aggiornamento 8/12 sera**: IC8TEM ha scelto il
blocco 1-4 (QSO FSK441 completo), scritto nel ramo `v10-fsk441` (vedi «Stato» sotto le proposte 1-4). Le altre restano da
scegliere. Riprende e completa la voce 10 di
`docs/COMMIT-MANCANTI.md` e i punti 9-13 di `docs/REQUISITI-IC8TEM.md` (risposte del 5/12).

## Com'è fatto oggi (lettura del codice)

- La pillola FSK441 **mette la radio in MSK144** e sceglie il modo vero nel display MS
  (`MainWindow::nbmSelectMsMode`, `widgets/mainwindow_nbmlayout.cpp` ~9723).
- Ricezione: decoder di MSHV (`mshv/HvDecoderMs/decoderfsk441.cpp` + `decoderms.cpp`) tramite
  `nbm::MshvEngine` (`widgets/NbmMshvEngine.cpp`), alimentato dal display MS a fine periodo. Il motore chiama solo
  `setMode`/`SetDecode`: **non riceve il periodo**, non chiama `SetDfSdb` (soglia) né `SetWords` (mio nominativo).
- Trasmissione: `nbmGenMsTxWave` → `nbm_ms_txgen_48k` dentro il ramo MSK144 della generazione TX in
  `widgets/mainwindow.cpp` ~9271. I messaggi però sono quelli standard a 77 bit di MSK144.
- **Periodo T/R**: condiviso con MSK144 (`TRPeriod_MSK144_2m` = 30 s, `_6m` = 15 s, `widgets/mainwindow.cpp`
  ~14720, `widgets/mainwindow_settings.cpp` ~397).
- **Auto-sequenza**: le righe FSK441 passano da `nbmFastDecodeLine` (~3777) a `processWaitReplyCall`, che si
  aspetta messaggi a 77 bit: la sequenza IARU non c'è.
- Già fatti: display MS con elenco dei ping e statistica, 0 dB mobile per modo, bottone «TX 1st/odd / 2nd/even»,
  rinuncia dei QSO random dopo N minuti (`NBM/MsGiveUpMin`), doppio ascolto MSK144 144,360 + FSK441 144,370 dall'SDR.
- CW ID: c'è il meccanismo WSJT-X (`icw`/`morse_`, `widgets/mainwindow.cpp` ~9017), ma il ramo MSHV usa
  un'onda precalcolata (`foxcom_.wave`, `tone_spacing = -5`) e il CW ID non viene aggiunto.

## Risposte di IC8TEM (8/12)

| Domanda | Risposta |
|---|---|
| Con cosa fai FSK441 oggi | MSHV e NBMODES **in parallelo** |
| Cosa manca di più | **Sequenza automatica** |
| Periodi e bande | **30 s su 144** |
| Come avanza la sequenza | **Come MSHV**: da sola appena decodifica il messaggio giusto; avvio io con CQ o chiamando |
| Forme dei messaggi | **IARU classica** (26 → R26 → RRR → 73), **rapporti 26/27/37…**, **testo libero** (anche CQ con suffisso) |
| Chi decide il rapporto | **Automatico dai ping** (durata e forza, come MSHV) |
| Decoder rispetto a MSHV | **Non ancora confrontato**: serve la prova affiancata |
| Cosa vedere in più sui ping | **Testo parziale**, **durata in ms e tipo di ping** |
| Soglia dei ping | **Bassa fissa** (più ping; le false le giudica lui) |
| Frequenze | **144,370 random di serie**; **QSY dopo il CQ** («CQ 370 …») |
| Sked | **1st/2nd fissati per tutto lo sked**; **fine sked a tempo** |
| CW ID | **Sì, a fine QSO** |
| Rete neurale e sequenza | **Prima come MSHV, poi la rete** (sui pezzi, quando ci sono registrazioni vere) |
| Quando registrare nel log | **Quando ricevo RRR e mando 73** |
| Da dove partire | **Auto-sequenza + messaggi** |

## Proposte (in ordine di priorità scelto da IC8TEM)

### 1. Auto-sequenza IARU FSK441 come MSHV
- **Risposte**: manca di più; avanza da sola sul messaggio giusto decodificato, avvio con CQ o chiamando;
  solo dopo la rete (proposta 11).
- **Cosa fa**: macchina a stati CQ/chiamata → rapporto → R+rapporto → RRR → 73, con lo stesso criterio di avanzamento
  di MSHV (messaggio del corrispondente decodificato con i due nominativi o la R/RRR attesa). Rinuncia nei random
  già esistente (`NBM/MsGiveUpMin`) riusata.
- **Difficoltà**: alta (trasmette: prima tutta in simulazione).
- **File toccati**: `widgets/mainwindow.cpp` (`nbmFastDecodeLine`, `processWaitReplyCall` o un ramo FSK441
  a parte, `m_ntx`), nuovo `widgets/NbmMsSequencer.{hpp,cpp}` (macchina a stati separata, provabile da sola),
  `tests/unit/` (QtTest con righe finte), `CMakeLists.txt`.
- **Prova senza trasmettere**: QtTest della macchina a stati; `tools/mshv_ms/ms_gen.cpp` per periodi simulati;
  `--test-mode --rig-name=laytest`.
- **Stato (8/12, ramo `v10-fsk441`)**: SCRITTA. `widgets/NbmFsk441Seq.{hpp,cpp}` (macchina a stati, solo logica),
  agganciata in `MainWindow::nbmFastDecodeLine` al posto di attesa/risposta e auto-sequenza a 77 bit quando il display MS è
  in FSK441 (solo il canale della radio, non il secondo canale SDR); serve «Auto Seq» acceso e la TX abilitata. Doppio clic
  su una riga FSK441: `nbmFsk441Pick` (chi trasmette: il nominativo dopo CQ che ricorre di più, poi il secondo della coppia
  «K1ABC G4XYZ», perché il testo arriva ripetuto e rovinato dal rumore; Tx1; con «Double-click on call sets Tx enable» abilita la TX). Avanzamento:
  CQ → risposta «IC8TEM K1ABC» → Tx2; Tx1 → «26» → Tx3, «R26» → Tx4; Tx2 → «R26» → Tx4, «RRR» → Tx5; Tx3 → «RRR» → Tx5;
  Tx4 → «73» → fine. Una riga per me da un altro nominativo durante il QSO non cambia niente (scritto nel verboso).
  Prove: QtTest `test_nbm_fsk441_seq` (righe finte) e `nbm_fsk441_qso_sim` (QSO simulato con generatore e decoder
  FSK441 di MSHV fra due stazioni finte). Da collaudare a vista con `--test-mode --rig-name=laytest`.

### 2. Messaggi FSK441 propri (IARU, rapporti, testo libero)
- **Risposte**: IARU classica, rapporti 26/27/37…, testo libero anche per «CQ 370 …».
- **Cosa fa**: in FSK441 i campi Tx1…Tx6 diventano testo FSK441 (non 77 bit): «DX IC8TEM 26», «IC8TEM DX R26»,
  «RRR», «73», «CQ IC8TEM» / «CQ 370 IC8TEM»; Tx5 libero e modificabile. Controllo dei caratteri ammessi dal
  generatore MSHV.
- **Difficoltà**: media.
- **File toccati**: `widgets/mainwindow.cpp` (`genStdMsgs` ~11614, ramo TX ~9271),
  `widgets/mainwindow_nbmlayout.cpp` (`nbmGenMsTxWave` ~9545), `mshv/nbm_ms_txgen.hpp` (solo lettura dei limiti).
- **Stato (8/12)**: SCRITTA. Tx1 «K1ABC IC8TEM», Tx2 «K1ABC IC8TEM 26», Tx3 «K1ABC IC8TEM R26», Tx4 «RRR», Tx5 «73»
  (modificabile), Tx6 «CQ IC8TEM» (`nbmFsk441GenMsgs`, chiamata da `genStdMsgs` e `genCQMsg`; si rigenerano cambiando
  modo nel display MS). Caratteri ammessi dal generatore MSHV: spazio, 0-9, A-Z, . , ? / # $. «CQ 370 …» resta della
  proposta 7.

### 3. Rapporto automatico dai ping
- **Risposte**: automatico, come MSHV.
- **Cosa fa**: rapporto FSK441 a due cifre (prima = durata del ping, seconda = forza) calcolato dai ping del
  corrispondente nel periodo, con la stessa tabella di MSHV; inserito nei messaggi della proposta 2.
- **Difficoltà**: bassa-media.
- **File toccati**: `widgets/NbmPingDisplay.cpp` (durata e dB dei ping già misurati), `widgets/mainwindow.cpp`
  (`genStdMsgs`), lettura della regola in `mshv/HvDecoderMs/decoderfsk441.cpp`/MSHV.
- **Stato (8/12)**: SCRITTA con la regola IARU: prima cifra dalla durata del ping più lungo del corrispondente (2 fino a
  5 s, 3 fino a 20 s, 4 fino a 2 minuti, 5 oltre), seconda dal dB più forte (6 fino a 7 dB, 7 fino a 15, 8 fino a 23,
  9 oltre: stima di S3/S5/S7, nel sorgente di MSHV qui non c'è una tabella da copiare). Il rapporto si fissa alla prima
  TX che lo porta; senza ping misurati vale 26. Soglie da confrontare con MSHV sugli stessi WAV (proposta 12).

### 4. Registrazione nel log a RRR ricevuto + 73 inviato
- **Risposte**: quando ricevo RRR e mando 73.
- **Cosa fa**: QSO FSK441 completo e registrato (modo FSK441 in ADIF, rapporti inviato/ricevuto, ora) quando
  parte il 73 dopo un RRR decodificato.
- **Difficoltà**: bassa (dopo la 1).
- **File toccati**: `widgets/mainwindow.cpp` (logQSO, modo in ADIF), `logbook/` solo se il modo FSK441 non è ammesso.
- **Stato (8/12)**: SCRITTA. Log (richiesta o automatico, come impostato) quando arriva RRR e si passa al 73, oppure,
  se sono io a mandare RRR, quando arriva il 73 (e lì finiscono le TX automatiche). Un solo log per QSO. ADIF: MODE
  FSK441 con rapporti inviato/ricevuto. Il 73 trasmesso in FSK441 non fa più partire il log di WSJT-X (tipo di messaggio
  a 77 bit rimasto da MSK144).

### 5. CW ID a fine QSO in FSK441
- **Risposte**: sì, a fine QSO.
- **Cosa fa**: CW ID accodato all'onda FSK441 precalcolata dopo il 73 (e opzionalmente ogni N minuti come la casella
  di WSJT-X), con la durata della TX corretta.
- **Difficoltà**: media (l'onda MSHV va allungata con i punti/linee di `icw`).
- **File toccati**: `widgets/mainwindow_nbmlayout.cpp` (`nbmGenMsTxWave`), `widgets/mainwindow.cpp` (~9017-9153,
  calcolo `tx2`), `Modulator/Modulator.cpp` solo se il ramo `tone_spacing = -5` non suona il CW.
- **Stato (11/12, voce 178)**: FATTA. CW ID col 73 FSK441/JT6M (di serie, `NBM/Fsk441CwId`), negli ultimi 5 s del periodo come MSK144. Da sentire in radio.

### 6. Periodo T/R FSK441 separato da MSK144 (30 s di serie su 144)
- **Risposte**: usa 30 s su 144.
- **Cosa fa**: chiave propria `TRPeriod_FSK441` (30 s di serie), applicata quando il display MS passa a FSK441 e
  ripristinata tornando a MSK144; il periodo passato anche al motore MSHV.
- **Difficoltà**: media (il modo radio resta MSK144: attenzione a non rompere i periodi MSK144 per banda).
- **File toccati**: `widgets/mainwindow.cpp` (`on_sbTR_valueChanged` ~14665), `widgets/mainwindow_settings.cpp`,
  `widgets/mainwindow_nbmlayout.cpp` (`msModeChanged`, `nbmSelectMsMode`), `widgets/NbmMshvEngine.{hpp,cpp}`.

### 7. 144,370 di serie e QSY dopo il CQ
- **Risposte**: pillola FSK441 → 144,370 random; supporto «CQ 370».
- **Cosa fa**: frequenza FSK441 per banda nella tabella frequenze (144,370 su 2 m); se il CQ porta un suffisso
  numerico (es. «CQ 370»), rispondendo propone/esegue il QSY su 144,<suffisso> come MSHV, scritto nel verboso.
- **Difficoltà**: media (il QSY tocca la radio: solo CAT di frequenza, provato con laytest).
- **File toccati**: `models/FrequencyList.cpp` (frequenze di serie), `widgets/mainwindow_nbmlayout.cpp`
  (`nbmSelectMsMode`), `widgets/mainwindow.cpp` (risposta al CQ).
- **Stato (11/12, voce 178)**: FATTA. 144,360 <-> 144,370 entrando/uscendo da FSK441; doppio clic su «CQ 375 …» = QSY temporanea a 144,375. Il proprio «CQ 375» non sposta la radio. Da provare col CAT vero.

### 8. Sked: 1st/2nd fisso e fine sked a tempo
- **Risposte**: 1st/2nd fissati per tutto lo sked; lo sked si chiude da solo dopo un tempo.
- **Cosa fa**: modalità «Sked» nel display MS: blocca 1st/2nd (nessun cambio automatico rispondendo) e chiude il
  QSO (TX spenta, riga nel verboso) dopo N minuti regolabili (es. 60), separato dalla rinuncia dei random.
- **Difficoltà**: bassa-media.
- **File toccati**: `widgets/mainwindow_nbmlayout.cpp` (bottone 1st/2nd ~5324), `Configuration.cpp` (minuti
  dello sked accanto a `nbm_ms_giveup_`), `widgets/mainwindow.cpp` (~9647, timer di rinuncia).
- **Stato (11/12, voce 178)**: FATTA. Pulsante «Sked» e minuti nella riga del modo del display MS (FSK441).

### 9. Ping: testo parziale, durata in ms e tipo
- **Risposte**: testo parziale e durata/tipo sì; il mio nominativo evidenziato non richiesto.
- **Cosa fa**: le righe FSK441 mostrano anche i pezzi di messaggio; display MS e Attività di banda con durata del
  ping in ms e tipo (corto/lungo).
- **Difficoltà**: media.
- **File toccati**: `widgets/NbmMshvEngine.cpp` (lambda delle righe), `mshv/HvDecoderMs/decoderfsk441.cpp`
  (solo se i pezzi oggi si scartano), `widgets/NbmPingDisplay.cpp`, `widgets/displaytext.cpp`.
- **Stato (11/12, voce 178)**: durata e tipo FATTI (Attivita' di banda «240 ms corto», display MS lettera C/L); testo parziale nella voce 110.

### 10. Soglia dei ping bassa fissa
- **Risposte**: bassa fissa, le false le giudica l'operatore.
- **Cosa fa**: il motore chiama `DecoderMs::SetDfSdb` con una soglia più bassa di quella di MSHV; misura prima/dopo
  dei ping trovati sui WAV.
- **Difficoltà**: bassa (codice), media (taratura).
- **File toccati**: `widgets/NbmMshvEngine.cpp`, `mshv/HvDecoderMs/decoderms.cpp` (`G_MinSigdB`).
- **Rischio**: più righe false; si lega a N5 (voce 24) con la regola «segnare, non togliere».

### 11. Rete neurale sui pezzi (dopo la 1)
- **Risposte**: prima l'auto-sequenza come MSHV, la rete dopo, con registrazioni vere.
- **Cosa fa**: la rete accanto a N1 indica i ping che probabilmente contengono un messaggio per me non decodificato,
  li fa ridecodificare e in un secondo tempo può guidare la sequenza sui pezzi.
- **Difficoltà**: alta, bloccata dai WAV veri.
- **File toccati**: `lib/nbm_pingfeatures.*`, `widgets/NbmPingDisplay.cpp` (`runAuto`), `tools/nbm_pingnet/`,
  il sequencer della proposta 1.

### 12. Prova affiancata decoder NBMODES ↔ MSHV
- **Risposte**: non ancora confrontati, IC8TEM li usa in parallelo.
- **Cosa fa**: banco offline sugli stessi WAV FSK441 (simulati e veri) che conta ping, righe e messaggi di
  NBMODES e di MSHV-IC8TEM; serve anche a tarare la proposta 10.
- **Difficoltà**: media.
- **File toccati**: `tools/mshv_ms/ms_ndecode.cpp`, `tools/mshv_ms/ms_gen.cpp`, `CMake/Mshv.cmake`.

## Seconda tornata di domande (8/12)

| Domanda | Risposta |
|---|---|
| Ricomporre un messaggio dai pezzi di ping diversi | **Sì, con una rete neurale** |
| Come trattare la riga ricomposta | **Segnata** (es. «~») **e guida la sequenza** |
| Avvisi (suoni, lampeggi) | **Nessun avviso** |
| Spot delle decodifiche FSK441 | **PSK Reporter** e **DX cluster** |
| Tolleranza in frequenza (DF) | **Massima di serie** |
| Doppio ascolto MSK144 + FSK441 | **TX nel modo di chi risponde** (la radio va a 144,370 in FSK441 da sola) |
| Chat ON4KST | **Sked da KST in un clic** e **stato su KST** (con conferma) |
| Cosa mandare su KST | **«QRV FSK441 144.370 1st»** all'avvio del CQ e **QSO completato** dopo il log |
| WAV | **Solo ping decodificati** (spezzone corto, come MSK144) |
| Antenna | **Hot spot A/B sulla riga** e **rotore via CAT** |
| Rotore | **PstRotator / rotctl, gira a inizio QSO** e resta fermo |

### 13. Ricomposizione dei pezzi con rete neurale (allarga la 11)
- **Risposte**: sì con una rete; riga segnata che guida la sequenza.
- **Cosa fa**: la rete unisce i pezzi di testo di ping diversi dello stesso periodo/QSO (unione di testo, **non media
  del segnale**: resta valida la regola «mai una media in msk144 o fsk441») in una riga «~» marcata come ricomposta;
  il sequencer della proposta 1 la accetta come messaggio ricevuto. Nel log resta scritto che era ricomposta.
- **Difficoltà**: alta, bloccata dalle registrazioni vere (voci 11 e 24 di `COMMIT-MANCANTI.md`).
- **File toccati**: `lib/nbm_pingfeatures.*`, `tools/nbm_pingnet/`, nuovo `widgets/NbmMsAssemble.{hpp,cpp}`,
  `widgets/NbmMshvEngine.cpp` (pezzi in uscita), il sequencer della proposta 1, `widgets/displaytext.cpp` (segno «~»).
- **Rischio**: una riga ricomposta sbagliata fa trasmettere il passo sbagliato: soglia di fiducia alta, verboso.

### 14. Spot FSK441 a PSK Reporter e al DX cluster
- **Risposte**: tutti e due.
- **Cosa fa**: le decodifiche FSK441 con nominativo (e locatore se c'è) vanno a PSK Reporter col modo «FSK441»; al
  cluster uno spot dei CQ/QSO FSK441 (es. «FSK441 ping 26»), con la stessa regola di conferma degli altri spot.
  Righe ricomposte («~») e parziali **non** spottate.
- **Difficoltà**: bassa-media.
- **File toccati**: `widgets/mainwindow.cpp` (~8956, `addRemoteStation` col modo giusto), `widgets/NbmCluster.cpp`.
- **Stato (11/12, voce 178)**: FATTA. PSK Reporter col modo FSK441/JT6M; cluster dal tasto destro con conferma. Secondo canale SDR non spottato.

### 15. Tolleranza DF massima di serie in FSK441
- **Risposte**: massima di serie.
- **Cosa fa**: F Tol di FSK441 al massimo consentito dal decoder MSHV, passato al motore.
- **Difficoltà**: bassa.
- **File toccati**: `widgets/NbmMshvEngine.cpp` (`SetDfSdb`), `widgets/plotter.cpp` (~948, finestra F Tol).
- **Stato (11/12, voce 178)**: FATTA. Decoder a ±400 Hz dalla voce 110; ora anche la finestra del waterfall (482-2605 Hz).

### 16. Doppio ascolto: rispondere da FSK441 mette la radio in FSK441
- **Risposte**: TX nel modo di chi risponde.
- **Cosa fa**: doppio clic su una riga del secondo canale (FSK441 a 144,370) porta la radio a 144,370, il display MS
  e la TX in FSK441, e avvia la sequenza; finito il QSO torna al canale di prima. Ogni cambio scritto nel verboso.
- **Difficoltà**: media (frequenza via CAT: prova solo con laytest).
- **File toccati**: `widgets/mainwindow_nbmlayout.cpp` (~9748 doppio ascolto, `nbmSelectMsMode`),
  `widgets/mainwindow.cpp` (doppio clic sulle righe).

### 17. ON4KST: sked in un clic e stato in chat
- **Risposte**: sked da KST; «QRV FSK441 144.370 1st» e «QSO completato», sempre con la conferma dell'operatore.
- **Cosa fa**: nella chat KST già presente, un messaggio di sked riconosciuto (frequenza, 1st/2nd, modo) diventa un
  pulsante che imposta call, frequenza, 1st/2nd e FSK441 (proposte 7 e 8). Due messaggi pronti da mandare solo dopo
  il clic di conferma: QRV all'avvio del CQ e TNX QSO dopo il log.
- **Difficoltà**: media.
- **File toccati**: `widgets/NbmKstChat.cpp`, `widgets/NbmKstDialog.cpp`, `widgets/mainwindow_nbmlayout.cpp`.
- **Stato (11/12, voce 178)**: FATTA. Pulsante di sked dall'ultimo messaggio della stazione; QRV e TNX pronti nella riga di invio, mai inviati da soli.

### 18. Hot spot A/B sulla riga e rotore a inizio QSO
- **Risposte**: hot spot sulla riga; rotore via PstRotator/rotctl che gira a inizio QSO e resta fermo.
- **Cosa fa**: sulla riga FSK441 l'azimut consigliato (diretto ± δ, tabella AMS già prevista in
  `REQUISITI-IC8TEM.md`); all'avvio del QSO il rotore va sull'hot spot (una volta sola), riga nel verboso.
- **Difficoltà**: media.
- **File toccati**: `widgets/NbmRotator.cpp` (già parla rotctl), `widgets/mainwindow.cpp` (riga di decode, avvio
  QSO), `widgets/mainwindow_nbmlayout.cpp`.

### 19. WAV FSK441: solo ping decodificati
- **Risposte**: solo i ping decodificati, come MSK144.
- **Cosa fa**: la regola «uno spezzone corto per ping decodificato» già fatta per MSK144 vale anche per FSK441.
- **Difficoltà**: bassa (forse è già così: da verificare).
- **File toccati**: `widgets/NbmPingDisplay.cpp`, `widgets/mainwindow_nbmlayout.cpp`.

Non richiesti: avvisi sonori o visivi.

## Ordine proposto
1 → 2 → 3 → 4 (un blocco: QSO FSK441 completo), poi 6, 5, 15, 8, 7, 16, 17, 18, 9, 10, 14, 19, 12, 11 → 13.
