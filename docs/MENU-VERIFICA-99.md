# Voce 99 — verifica del menu ☰ (9/12)

Richiesta di IC8TEM (9/12 sera): «il bottone wait and pounce va inserito ovunque, così come il bottone locatori e dx. poi
questi bottoni vanno anche inseriti nel menu a tendina. se mancano altre impostazioni dal menu a tendina, verifica e le inserisci».

Il menu ☰ (fascia in alto delle viste compatta e MSHV) contiene la sezione «In aria» (Multi Answer, Caccia W&P+, e da
questa voce Wait and Pounce e Locatori e DXCC…) e poi tutti i menu della barra (File, Vista, Decodifica, Accessori,
Strumenti, Profili, Aiuto). Nelle viste normale e JTDX c'è la barra dei menu, con le stesse voci.

Metodo: albero completo con `NBM_MENU_DUMP` (elenco di tutte le QAction e del menu che le contiene) confrontato con i
pulsanti, le barre e le schede delle quattro viste. Albero dopo la voce: `NBMODES-build/v99-shots/dopo/menu-1920x1080.txt`.

## Pulsanti W&P e Locatori nelle viste

| Vista | Wait and Pounce prima | Wait and Pounce ora | Locatori e DXCC prima | Locatori e DXCC ora |
|---|---|---|---|---|
| Normale | nessun pulsante (solo tasto destro su Abilita TX in WSJT-X; in NBMODES quel tasto destro è l'aggancio, voce 90) | «W&P» nella riga 3 della scheda, prima di Caccia W&P+ | scheda Decodifica a destra | uguale |
| Compatta G19 | nessuno | «W&P» nella fascia in alto, dopo Filtri | fascia in alto | uguale |
| MSHV | nessuno | «W&P» nella fascia in alto | fascia in alto | uguale |
| JTDX | nessuno | «W&P» riga 5 della griglia dei pulsanti | **mancava** (scheda a destra nascosta) | «DXCC…» riga 5 della griglia |
| Menu ☰ | mancava | voce con spunta «Wait and Pounce» | solo in Accessori › Finestre | anche voce diretta «Locatori e DXCC…» |
| Barra dei menu | mancava | Accessori › FT8/FT4 › Wait and Pounce | Accessori › Finestre | uguale (stessa azione) |

Una sola azione (`nbmActWaitPounce`, spunta = `pounce` di WSJT-X): pulsanti e voci hanno sempre lo stesso stato. Visibile in
FT8, FT4, FST4, Q65, MSK144 (e modi MS di MSHV, che girano come MSK144), JT65, JT9. Non ha senso in WSPR, FST4W, Echo, JT4 e
FreqCal (niente risposta automatica al CQ): lì pulsanti e voce spariscono. Grigio se in Impostazioni › Generale le funzioni
Wait sono spente o se si è Fox.

Tasto destro su Abilita TX: solo l'aggancio del nominativo (voce 90, «aspettare il DX»). Fino a questa voce lo stesso tasto
destro armava anche il W&P di WSJT-X (se Abilita TX aveva il fuoco): con «CQ: Nessuna» compariva «Wait & Pounce requires a CQ
response mode» e il fuoco saltava su «CQ:». Tolto: W&P ora ha il suo pulsante. Provato con un tasto destro simulato (pressione,
rilascio e menu contestuale al widget sotto il cursore) nelle quattro viste: arma e disarma l'aggancio, W&P invariato.

## Voci che mancavano dal menu ☰ (aggiunte)

| Funzione o impostazione | Dove stava | Dove è ora nel menu |
|---|---|---|
| Wait and Pounce | tasto destro su Abilita TX (WSJT-X), poi nessun posto | ☰ › In aria; Accessori › FT8/FT4 |
| Locatori e DXCC… | pulsanti; Accessori › Finestre | ☰ › In aria (anche Accessori › Finestre) |
| Noise blanker NB2 (con e senza) | casella nella scheda Decodifica (solo vista normale) | Decodifica |
| Recupero drift (da 144 MHz) | casella nella scheda Decodifica | Decodifica |
| Drift massimo cercato (±2…±6 Hz/s) | tendina nella scheda Decodifica | Decodifica › Drift massimo cercato |
| AP storico | casella nella scheda Decodifica | Decodifica |
| Filtri accesi | casella nella scheda Decodifica; pulsante Filtri della fascia | Strumenti (prima di «Filtri: DXCC, quadrati, continenti…») |
| Lavorato = gruppo di bande (HF / VHF-up) | casella nella scheda Decodifica; tasto destro su Filtri | Strumenti |
| Modi MS di MSHV: MSKMS, FSK441, JTMS, ISCAT, JT6M | solo pillole dei modi e tendina Modo della fascia | Decodifica › Modo, dopo MSK144 |
| EME (solo Q65 e JT65, aircraft scatter spento) | solo pillola EME | Decodifica › Modo, dopo Eco |
| Durata di Accorda (10, 30, 60 s, finché non lo fermo) | solo la freccia accanto ad Accorda | Strumenti › Potenza TX e ROS › Durata di Accorda |

Le voci nuove comandano la stessa casella o la stessa azione dei pulsanti (impostazione, registro e file del decoder restano
quelli di prima); la spunta si aggiorna anche quando si cambia dalla scheda.

## Voci messe al posto giusto

| Voce | Prima | Ora |
|---|---|---|
| Log… (finestra Log come MSHV-IC8TEM, Ctrl+Maiusc+G) | in fondo a File, «voce non prevista» | File › Log, prima voce |
| Benchmark dei decoder FT8… | registro: «voce non prevista lasciata in fondo a Vista» (poi spostata in Strumenti, con un separatore in più in Vista) | Strumenti › Prove e confronti, senza passare da Vista |
| Benchmark a priori | come sopra | Strumenti › Prove e confronti |
| Chi mi chiama sotto il riquadro TX | in fondo a Vista, «voce non prevista» | Vista, accanto a «Pulsanti dei modi e delle bande…» |

Dopo la voce il registro non ha più righe «Menu ad albero: voce non prevista».

## Controllate e lasciate fuori (non sono impostazioni o sono già raggiungibili)

| Elemento | Perché resta così |
|---|---|
| Caccia W&P+ e Opzioni Caccia W&P+… | già in ☰ › In aria; nella vista normale c'è il pulsante |
| Comandi della scheda (Abilita TX, Ferma TX, Monitor, Accorda, Decodifica, Log QSO, Cancella, Genera messaggi, Auto Seq, CQ:, Tx pari, CQ/73, BP, Watchdog TX, Frequenze Tx/Rx, Rapporto) | sono i comandi del QSO, sempre visibili in ogni vista; il watchdog è anche in Impostazioni › Generale |
| Profondità (Veloce/Normale/Profondo) | già in Decodifica |
| Solo stazioni LoTW, Nascondi già lavorati, Solo nuovi | menu del pulsante Filtri (tasto destro) e finestra Filtri; Filtri: DXCC… è in Strumenti |
| Tendine Banda e Modo della fascia, pillole delle bande | bande: Impostazioni › Frequenze; modi: Decodifica › Modo |
| «Come gestire gli errori di controllo del rig» (actionRig_Control_Errors) | azione della .ui di WSJT-X non collegata a niente: aprirla non farebbe nulla |
| Voci della finestra Colori (Predefiniti, Monocromatico, Alto contrasto…) | stanno nella finestra Schema di evidenziazione del colore (Vista › Aspetto) |

## Prove

- QtTest `test_nbm_wait_pounce` (7 prove): modi, pulsanti visibili in quattro viste, ☰ con le stesse azioni senza doppioni,
  spunte sincronizzate da pulsante, menu e da WSJT-X, visibilità per modo.
- A programma avviato (`NBM_TEST_GUI=1 NBM_WP_CHECK=<file>`, lanciato da `foto-v99.sh` con
  `avvia-prova.sh wsjtx-build-v99 --test-mode --rig-name=prova-v99`): quattro viste in catena a 1920×1080 e 1366×768,
  «TUTTO OK» (22 controlli per misura, compreso armare e disarmare W&P dal pulsante con CQ: il primo).
- Foto: `NBMODES-build/v99-shots/dopo/{normal,compact,mshv,jtdx}-{1920x1080,1366x768}.png`.
