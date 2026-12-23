# NBMODES-IC8TEM: novità dalla 1.12.0 alla 1.13.0

Elenco per voce di lavoro. Fra parentesi chi l'ha segnalato o chiesto. Le decisioni di IC8TEM sono in `docs/REQUISITI-IC8TEM.md`.

## Da sapere subito
- **Voce 514 (IW2DNI):** i WAV salvati ora si conservano davvero **7 giorni**, come diceva già il manuale. Prima, per un difetto, chi non aveva mai scelto nel menu li teneva per sempre. Per chi usa già NBMODES la pulizia parte **dal giorno dopo l'aggiornamento**. Per tenerli tutti: **☰ › File › Salva › Conserva i WAV salvati › Per sempre** (oppure 3, 7, 14 o 30 giorni), lasciando spenta «Rimuovi i file salvati dopo 30 giorni», che di serie è spenta. Chi aveva già scelto tiene la sua scelta. Si cancellano solo i file salvati da NBMODES, riconosciuti dal nome. Come prima, con meno di 500 MB liberi sul disco i WAV salvati più vecchi di un giorno si cancellano comunque.

## Satelliti
- **Voce 659 (IC8TEM):** QO-100 è una banda come le altre: un clic mette salita e ricezione, con l'SDR o con la radio. In FT8 e FT4 il full duplex parte da solo. La tua eco si vede segnata («mia eco +12 Hz») e non guida niente. La riga del satellite c'è in ogni vista. Sul QO-100 il DT non corregge l'orologio del PC.
- **Voce 660 (IC8TEM):** nuova banda RS-44 in FT4, salita 145,993 MHz LSB e discesa 435,612 MHz USB, col Doppler calcolato dai dati orbitali. Nel log vanno frequenze di salita e discesa, nome del satellite e, su richiesta di IV3DXW, anche SAT_MODE. Limite: sulla Kenwood TS-2000 non c'è il full duplex, il programma usa lo split fra VFO A e B.
- **Voce 705:** la pagina QO-100 delle Impostazioni cambiava da sola la sorgente: SpyServer e KiwiSDR diventavano SDRplay a ogni OK. Corretto.

## Profili
- **Voce 650 (IZ5MMT, IU1MJS, IT9RWB):** due tipi di profilo. I leggeri sono quelli di prima. I completi cambiano anche radio, audio e tutte le impostazioni, come le configurazioni di WSJT-X.

## Viste e finestra
- **Voce 655 (CE3SX):** pulsante «Pulisci DX» in ogni vista; svuota nominativo, locatore e rapporti. F4 e il clic destro su «Nominativo DX» fanno la stessa cosa.
- **Voce 656 (CE3SX):** una banda tolta sparisce davvero, QO-100 compresa. Tolta la banda in uso, radio e frequenza non cambiano.
- **Voce 657 (CE3SX):** righe verde e rossa della cascata intere, «solo in alto» o nessuna, e ora a sinistra o a destra. Si sceglie da «Linee e ora» nella testata dello Spettro o in ☰ › Vista.
- **Voce 658 (CE3SX):** il Tx1 saltato col doppio clic resta saltato anche dopo Esc, come «SkipTx1» di JTDX, e si vede in ogni vista.
- **Voci 567, 568 e 581 (IK0NHT):** pulsante AP nelle opzioni di ascolto; voci del menu in orizzontale, a scelta, se c'è posto; gli avvisi della barra di stato nascosta si vedono in ogni vista, i rifiuti in rosso, e ☰ › Aiuto › «Ultimi avvisi» mostra gli ultimi 20.
- **Voce 708:** F1 apre la finestra del manuale di NBMODES, con la ricerca nel testo.
- **Voce 714:** il programma poteva cadere partendo nella Vista 1024. Difetto della 1.12.0, corretto.
- **Voce 715:** nei temi scuri i collegamenti di «Chi mi riceve» e della riga Rete e le scritte dell'indicatore del segnale erano quasi invisibili. Corretto.
- **Voce 548 (IK0LYL):** sul Mac con il monitor largo Attività di banda restava schiacciata a sinistra. Ora, se spingi il separatore contro il limite, si allarga. Vista › Disposizione finestra › Automatica toglie la larghezza scelta così.
- **Voce 554 (IW1ACL):** meno spazio perso su Linux e Mac. La riga «Banda» sparisce quando i pulsanti delle bande sono spenti, carattere e margini sono compatti come su Windows, le righe di comandi mezze vuote si uniscono, Nominativo e Locatore non si schiacciano più. Misure a 1260x725, con le bande spente e le misure di Linux simulate su Windows: Attività di banda da circa 280 a circa 435 px, Frequenza RX da circa 110 a 180 px di altezza. Cambia anche la vista normale su Windows: a 1366x768 Frequenza RX passa da 6 a 8 righe; a 1024x768 Attività di banda passa da 11 a 36 righe e Frequenza RX da 11 a 6. Chi preferisce com'era sceglie Vista › Disposizione finestra › Classica.
- **Voce 562 (IK5AEQ):** Vista 1024. In MSK144 l'orologio non copre più la frequenza e si vede il livello audio; in Frequenza RX il rapporto non è più tagliato (47 caratteri interi); F Tol, T/R, Rapporto, Tx/Rx Hz e CQ selettivo si cambiano da «Altro…» › «Comandi del modo» o con un clic su «Attivi e non visibili qui»; cambiando vista la finestra non cresce più oltre i 768 px; corretti i tagli con lo schermo al 125%.
- **Voce 583:** nella vista compatta con la finestra bassa pulsanti e caselle non si schiacciano più. Se lo spazio non basta si nasconde la cosa meno usata, mai i comandi di trasmissione. Nella Vista 1024, sopra i 1280 punti, Frequenza RX cresce in proporzione.
- **Voce 573 (IK0NHT):** all'avvio il titolo di Frequenza RX poteva dire una frequenza (1665 Hz) mentre righe e decoder lavoravano su un'altra (1500 Hz). Ora è la stessa.
- **Voce 578 (IK0NHT):** Alt+H ferma la trasmissione in ogni lingua, vista e finestra, anche con un menu aperto o mentre scrivi in un campo. Prima in inglese, tedesco, spagnolo e altre lingue apriva un menu. Fa eccezione solo una finestra che blocca il programma e usa la H per sé, come Impostazioni › Radio. Nessun menu prende più la lettera di un comando: in italiano Alt+S è il pulsante Stop, Strumenti e Aiuto si aprono da ☰.
- **Voce 678:** la larghezza di Attività di banda scelta da te resta anche partendo dalla vista MSHV, JTDX o compatta.
- **Voce 687:** l'aiuto F3 dice le lettere Alt+ giuste in ogni lingua.
- **Voce 718:** nella finestra Log QSO il pulsante «Aggiungi» dei commenti non è più tagliato.
- **Voce 719:** nella vista JTDX si leggono i messaggi della barra in basso, che erano neri su blu scuro.
- **Voce 720:** col tema Notte, cambiando modo, le righe già scritte in Attività di banda restano leggibili.
- Col tema Notte, nelle righe rosse di chi ti chiama, il paese scritto dopo il segno ora si legge: era nero su blu scuro (722).

## Impostazioni e log
- **Voci 526 e 692 (IC8TEM):** le opzioni di NBMODES stanno nelle linguette di WSJT-X, accanto a quelle dello stesso argomento: ALC e potenza in Radio, limiti TX in Frequenze, 73 e RR73 in Generale, server TCI, rigctld e DX cluster in Segnalazione, invio a QRZ e Club Log in Avanzate. A 1024x768 nessuna linguetta scorre di lato.
- **Voce 517:** l'importazione dei QSO non ferma più decodifiche e trasmissione.
- **Voce 674:** in JT65 con OOO/RO e in Q65 Pile-up il log poteva prendere i rapporti del QSO di prima. Ora cambiando stazione nel campo DX i rapporti si azzerano, anche se correggi il nominativo a mano.
- **Voce 560 (IW1DQS):** il «già lavorato» può contare anche l'ADIF di un altro programma, in sola lettura e spento di serie. Si accende in Impostazioni › Registro e LoTW, «Usa anche l'ADIF di un altro programma (sola lettura)», o da ☰ › File › Log › «ADIF di un altro programma…», che propone i log di WSJT-X, JTDX e MSHV trovati sul PC. I QSO nuovi vanno solo nel log di NBMODES; quelli dell'altro file non vanno mai ai servizi in rete. Lo stesso QSO nei due file conta una volta sola. Un QSO aggiunto dall'altro programma si vede in pochi secondi; prima si rileggeva tutto ogni volta (42-44 secondi con 100.000 QSO su un PC occupato). Chi parte con il log vuoto riceve la domanda una volta sola: usarlo, importarlo o no.
- **Voce 553 (DK5EW):** in Accessori › FT8/FT4 › Opzioni Multi Answer… ci sono due scelte nuove:
  - «Registra in automatico i QSO della Multi Answer, senza la finestra Log QSO», spenta di serie;
  - «Log della Multi Answer»: unito al log di sempre (di serie) o in un file ADIF a parte, uno per sessione. Il file a parte non va nel log di sempre, in UDP, N1MM, Club Log, QRZ, Cloudlog o eQSL, ma conta come lavorato anche dopo un riavvio. Quando spegni la Multi Answer una finestra dice quanti QSO ci sono e dov'è il file, con «Apri cartella». Se il file non si può scrivere, il QSO va nel log di sempre.

  In più, per tutti i QSO: Impostazioni › Segnalazione, riquadro Registrazione, «Registra la frequenza del dial (senza audio)», spenta di serie: 144,174 MHz invece di 144,1762. Il «RIG failure» quando si ferma la Multi Answer resta aperto: ci sono solo righe in più nel registro per capirlo.
- **Voce 569 (trovata in revisione):** cambio di configurazione, «Azzera» o copia nella configurazione attuale: rispondendo «No» alla domanda di chiusura ora si annulla tutto. Prima la chiusura dopo riapriva il programma con l'altra configurazione oppure, dopo un «Azzera», cancellava le impostazioni.
- **Voce 570 (trovata in revisione):** con la finestra «Rinomina» di una configurazione aperta, le impostazioni salvate intanto non si perdono più.
- **Voce 679:** le voci del rotore aprono un posto solo, Impostazioni › Varie › Rotore. In Radio › Controllo CAT c'è la casella «AGC spento via CAT nei modi MS», spenta di serie.

## Modi e decodifica
- **Voci 693-697 (IU1DOF):** con la Multi Answer accesa la stazione che clicchi viene prima del CQ, con le ripetizioni e il «poi CQ» delle Impostazioni. Se chiami qualcuno che non risponde e clicchi un altro, si passa subito a lui; un QSO avviato si finisce prima. L'aggiornamento avvisa e aspetta 2 minuti di stazione, mouse e tastiera fermi.
- **Voce 564 (IC8TEM):** Q65 con ascolto multiplo a finestre strette (F Tol basso su più punti dello spettro). Spento di serie.
- **Voce 577 (IK0NHT):** «AP storico» fino alla 1.12.0 non faceva niente. Ora funziona e si riaccende una volta sola per tutti; chi non lo vuole lo rispegne.
- **Voci 601 e 602 (IC8TEM):** Decodifica › Motore Decodium: Automatico, Sempre o Mai. In Automatico si spegne fino alla chiusura se dopo 10 periodi trova da solo meno del 3% delle righe. Sui PC lenti salta i primi 4 periodi.
- **Voci 642, 643 e 646:** la fase tardiva non perde più i CQ direzionali («CQ DX», «CQ POTA»), le righe doppie delle DXpedition e gli scambi dei contest. Con Bypass si vedono anche le decodifiche a priori non confermate, in grigio.
- **Voce 566:** i decoder MSHV usano circa il 31% di CPU in meno con le stesse righe; meno memoria su Windows; CALL3 non si riscrive se non è cambiato.
- **Voce 555 (IU1DOF):** in FT8 il tuo clic (doppio clic, Tx1-Tx6, Abilita TX) va in aria subito, a qualunque secondo. A TX ferma si parte fino a circa 11 secondi dall'inizio del periodo; nei registri 145 clic su 857 venivano rimandati di un periodo. Se stai già trasmettendo, in FT8 e in FT4 il cambio di stazione o di messaggio è immediato e si vede nella casella gialla e in una riga gialla di Frequenza RX. Fino a circa 5 secondi di solito il messaggio si decodifica ancora; dopo no, e il messaggio intero si ripete al periodo dopo. Le partenze automatiche in FT8 restano entro 4,5 secondi, e in FT4 la TX parte sempre entro 1,8. Un RR73 o un 73 entrato a periodo iniziato, ma ancora decodificabile, va nel log a fine trasmissione; se lo interrompi conta la conferma del DX, anche se arriva nei 10 minuti dopo.
- **Voce 558 (DK5EW):** Q65 e JT65, che restano sperimentali e spenti di serie. I dB del Q65 erano sbagliati (aveva ragione MSHV): errore medio nelle prove da 2,4 a 1,0 dB, con F Tol 1000 da 9,2 a 1,0; le righe decodificate non cambiano. Le righe JT65 di solo sincronismo («#», «##») non contano più fra le decodifiche né nel DT medio. Doppler: senza il locatore del DX la TX non si sposta più con un locatore finto, il Tx Shift arriva alla radio, si legge la temperatura di rumore scritta da te. 60D e 60E restano tali passando dal JT65 al Q65. Clear Avg non si perde più, e cambiando banda le medie del Q65 si azzerano. In EME il proprio 73 parte una volta sola e poi si torna al CQ. Col TCI a RX e TX separate il periodo T/R è giusto subito dopo il cambio di modo.
- **Voce 516 (IW2DNI):** nella fase tardiva FT8/FT4 Decodium, il motore più pesante, parte solo se il decoder principale ha almeno 10 righe, oppure un periodo su 4. Con un QSO in corso, la TX abilitata o un nominativo nella casella DX parte sempre. Regola riprovata sui registri veri: per IW2DNI il tempo di Decodium scende del 48%, con 2 righe perse su 19; su una banda affollata del 5,5%, con 11 righe perse su 1090. Nessuna riga persa conteneva il nominativo dell'operatore. Su Windows 7 non cambia niente: lì Decodium non parte.
- **Voce 561 (IK0NHT):** finestra Filtri, «Si applica a», pillola nuova «anche Frequenza RX», spenta di serie: le righe nascoste in Attività di banda spariscono anche da Frequenza RX. Restano le righe per te, quelle del DX in corso e il testo libero durante un QSO.
- **Voce 576 (IK0NHT):** finestra Filtri, la pillola «Wait and Pounce» ora funziona: accesa, il W&P, il Best S+P e la Caccia W&P+ non chiamano le stazioni nascoste. «solo per W&P e CQ: il primo (si vede tutto)» vale anche per paesi, quadrati, continenti e righe tardive. Chi ti chiama si vede anche con il W&P armato. Tolta la pillola «avvisi sonori», che non faceva niente. Chi non tocca le pillole ha le stesse chiamate di prima.
- **Voce 575:** con il Motore sensibile acceso, un 73, RR73 o RRR dubbio («?») di un'altra stazione non chiude più il tuo QSO. Lo chiude solo se viene dal tuo DX ed è per te.
- **Voce 582:** il doppio clic su una riga col «?» del Motore sensibile ora vale come su una riga sicura; prima non faceva niente, nemmeno su un CQ. Le scelte automatiche continuano a scartarla.
- **Voce 547 (IC8TEM):** nell'ascolto a banda larga HF c'è la tendina **FT2** con le frequenze di chiamata da 1,843 a 1296,177 MHz: si sceglie la banda, **Aggiungi**, poi **Applica**.
- **Voce 580 (IK0NHT):** se l'orologio del PC torna indietro di pochi millisecondi, per esempio per un programma che corregge l'ora, il periodo in corso non si perde più (8 periodi persi nei suoi registri).
- **Voce 590:** con l'orologio del PC avanti e corretto da NBMODES, le righe della fase tardiva portavano l'ora del periodo dopo: la TX si fermava a metà e poi andava sopra il DX, e la Multi Answer perdeva risposte. Corretto.
- **Voce 676:** il Deep search JT65 carica prima i nominativi EME. Prima leggeva solo i primi 10.000 di CALL3.TXT in ordine alfabetico.
- **Voce 677:** Multi Answer nel Q65 Pile-up: dopo il 73 del DX va avanti subito, un periodo senza decodifiche conta come prova e l'RRR non si ripete più senza limite.
- **Voce 682:** JTAlert e GridTracker ricevono di nuovo tutte le decodifiche quando le chiedono, anche se l'ultima riga era nascosta.
- **Voce 683:** Hound. Se l'RR73 della Fox lo trova solo la fase tardiva, la TX si ferma e il QSO va nel log.
- **Voce 684:** una parola chiave dei filtri non fa più perdere al W&P la stazione migliore già trovata.
- **Voce 685:** i Territori accettano il nome intero del paese; gli elenchi DXCC i nomi di più parole. Prima «EU Russia» prendeva la Bielorussia.
- **Voce 686:** una stazione esclusa dai filtri non riceve più la risposta automatica quando la trova la media del Q65.

## Radio e audio
- **Voci 651, 698 e 699:** nessun messaggio copre più Halt TX. Con un guasto vero la TX si ferma e la riaccendi solo tu; per disco e rete basta un riquadro rosso e la TX continua. Aprire un WAV o premere Stop spegne davvero «Abilita TX». Senza la scheda di trasmissione il PTT non sale.
- **Voce 509 (IC8TEM):** solo TCI: se la radio è in TX senza che NBMODES lo chieda, avviso dopo 10 secondi e stop dopo 20. Vale anche se a trasmettere è un altro programma sullo stesso ricevitore.
- **Voci 515 e 521:** TCI: lo split che ExpertSDR spegne al cambio di banda non chiude più la radio, e i messaggi dicono che cosa controllare.
- **Voce 675:** Echo ripartito a Monitor spento usa le correzioni davvero mandate alla radio.
- **Voci 565, 706 e 707:** MAP65 e QMAP ricevono da SDRplay, ExtIO e IC-7610 (Strumenti › MAP65 / QMAP dall'SDR…), senza fermare l'audio della radio. QMAP è in tutti i pacchetti; quando lavora usa circa 850 MB di RAM.
- **Voce 506 (IW2DNI):** DX cluster che accetta il collegamento e tace: tentativi più radi, server di riserva (modificabile) e ritorno al principale.
- **Voce 556 (IZ1KGY):** se il Test CAT dura più di un secondo, sotto il pulsante si legge a che punto è e alla fine quanto è durato; il registro dice il tempo di ogni passaggio. Nessuna attesa è stata accorciata: NBMODES manda alla radio gli stessi comandi di WSJT-X e il tempo sta quasi tutto nell'aprire e chiudere il collegamento.
- **Voce 572 (IK0NHT):** se la radio non risponde all'avvio, dopo qualche secondo il Monitor si accende da solo: cascata e decodifiche funzionano. Non succede con «Monitor spento all'avvio», con l'audio via TCI, in Echo e in FreqCal, o dopo un clic su Monitor o Stop. Una TX rifiutata dice «radio non collegata» nel riquadro rosso.
- **Voce 579 (IK0NHT):** nessuna segnalazione a PSK Reporter e WSPRnet, e nessuno stato della radio a Wavelog, finché la radio non ha dato la sua frequenza. Nel registro di IK0NHT erano partite 169 segnalazioni con la radio mai collegata. Dopo il collegamento si può saltare al massimo circa un periodo. Lo spot a mano resta possibile, con un avviso.
- **Voce 557 (IK0NHT):** IC-7610, provato finora solo con una radio finta.
  - I/Q diretto: il secondo canale e la banda larga non spostano più il centro, quindi non si decodifica più una frequenza sbagliata. Con la radio spenta o il cavo staccato c'è un avviso e un nuovo tentativo ogni 5 secondi, anche se NBMODES parte prima della radio. Messaggi diversi per radio non vista, driver mancante, porta occupata da HDSDR e firmware vecchio.
  - CAT nativo e Icom LAN: il DATA e il filtro scelti sulla radio restano, e lo split acceso a mano si spegne prima della TX.
  - Icom con Main e Sub via Hamlib: si legge sempre il Main.
  - Linux: la regola per usare la porta senza essere root si installa con i pacchetti deb e Arch.
- **Voce 571 (IK0NHT):** dopo un errore la scheda audio riparte da sola anche su Windows e Linux. Prima il riavvio automatico non partiva mai: nel suo registro 140 periodi persi di fila, 35 minuti. La scheda si cerca per nome; se non c'è non si apre niente al suo posto. Il riquadro rosso compare una volta per guasto.
- **Voce 574 (IK0NHT):** se l'audio arriva ma è tutto muto, dopo un periodo intero di ascolto (almeno 20 secondi) compare il riquadro rosso «Audio di ricezione muto». La spia dell'audio scrive «muto: radio spenta, ingresso sbagliato o silenziato?». Al primo suono il riquadro va via da solo. La TX non si ferma. Vale per scheda audio, TCI e SDR.
- **Voce 710:** all'avvio la radio resta sull'ultima frequenza, se l'hai chiesto con la casella delle Impostazioni e il modo è quello dell'ultima volta.
- **Voce 712 (IC8TEM):** IC-9700, IC-9100 e IC-910H cambiano banda anche se quella banda è già sull'altro ricevitore: NBMODES scambia Main e Sub. Il Sub prende la frequenza che aveva il Main.

## Mac e Linux
- **Voce 545 (DV6YDG, IK0LYL):** NBMODES si chiudeva da solo alla prima fase tardiva: sugli Apple Silicon 39 secondi dopo l'avvio (DV6YDG), e la stessa causa c'è nel rapporto di un Mac Intel (IK0LYL). Causa corretta (voci 545 e 713), da confermare su un Mac vero. Su ogni sistema, un server UDP mancante o non raggiungibile ferma solo l'invio; prima poteva chiudere il programma senza chiedere.
- **Voce 549 (IK0LYL):** un registro dettagliato enorme non blocca più l'avvio, su nessun sistema. Sul PC di sviluppo, con un registro da 39 MB, da 28,2 a 2,6 secondi; con uno da 399 MB, 3,6 secondi. Su Mac e Linux i messaggi di dettaglio della radio vanno nel registro solo con «CAT della radio in dettaglio», come su Windows. Se NBMODES si chiude di colpo il decoder finisce da solo, e un decoder rimasto acceso non impedisce più l'avvio.
- **Voce 551 (IK0LYL):** Mac con altri programmi aperti. Dopo lo stop radio e schede audio si riaprono da sole, e una TX che stava per partire si ferma. Una scheda audio USB sparita non spegne più la ricezione e non blocca la chiusura. Un decoder lento a partire si riprova con attese più lunghe prima di chiudere il programma. Funziona la guardia della memoria.
- **Voce 552:** l'AppImage si potrà aggiornare con AppImageUpdate o Gear Lever, che scaricano solo le parti cambiate; quelle fino alla 1.12.0 vanno sostituite una volta a mano. (Riga da togliere se il pacchetto pubblicato non ha l'informazione di aggiornamento: VEDI-PACCHETTO.)
- **Voce 713 (IK0LYL):** se il Mac non concede la memoria al decoder MSHV, NBMODES salta quel periodo invece di chiudersi.
- **Voce 681:** «Rimuovi file di blocco» non toglie più il blocco a un NBMODES ancora aperto.

## Stabilità e aggiornamenti
- **Voce 652:** alla chiusura si aspetta l'audio al massimo 5 secondi e tutto il resto 60; NBMODES non resta più acceso senza finestre.
- **Voce 546 (IU1DOF):** le impostazioni si mettono da parte prima dell'aggiornamento e, se al primo avvio mancano, sono rovinate o senza nominativo, si rimettono da sole. Dopo l'aggiornamento non parte mai una seconda copia vuota. Se dopo 4 minuti la versione vecchia non si è chiusa non si copia niente e NBMODES riparte. Vale per gli aggiornamenti che partono dalla 1.13.0 in poi.
- **Voce 559 (IU1DOF, IK0NHT):** chiudendo NBMODES con la fase tardiva in corso il programma poteva cadere e restare aperto a metà («NBMODES è già aperto»), anche durante un aggiornamento. Ora i decoder si fermano prima della chiusura.
- **Voce 563 (IK0NHT):** controllo degli aggiornamenti 90 secondi dopo ogni avvio e poi ogni 24 ore; dopo un errore riprova dopo un'ora. Prima si faceva solo all'avvio e al massimo una volta al giorno. Con la 1.11.0 e la 1.12.0 c'è Aiuto › «Aggiornamenti automatici…» › «Controlla ora».
- **Voce 551, su ogni sistema:** due decoder MSHV insieme non fanno più cadere il programma al cambio di modo. Un errore del decoder MSHV fa perdere solo quel periodo. Un errore nei lavori in sottofondo (log, WAV, CALL3, locatori…) o un disco pieno non chiudono più NBMODES. Alla chiusura si aspettano al massimo 3 secondi le decodifiche MSHV in corso.
- **Voce 519 (IW2DNI):** l'archiviazione del registro dettagliato non perde e non raddoppia più righe (fatta con la voce 549).
- **Voce 681, su ogni sistema:** «Segnala problema» con un registro grande non tiene più ferma la finestra per secondi.

## Manuale
- Manuale italiano e inglese aggiornato con le novità di questa versione; corretta la parte che prometteva avvisi sonori (voce 576).
- Nuovi ringraziamenti a DV6YDG (voce 545), IZ1KGY e I5MZY (voce 556), IZ5MMT, IU1MJS e IT9RWB (voce 650), CE3SX (voci 655-658), IV3DXW (voce 660).

## Da provare in aria
Con una radio vera non l'ha ancora provato nessuno:
- QO-100 in full duplex e RS-44 col Doppler (659, 660);
- profili completi con due radio (650);
- cambio di banda con IC-9700, IC-9100 e IC-910H (712);
- SDRplay, ExtIO e IC-7610 con MAP65 e QMAP (565);
- cambio di stazione al volo in FT8 (555);
- le tre scelte del log della Multi Answer con «Chiedi di registrare» acceso (553);
- Q65 e JT65 in EME (558);
- IC-7610: I/Q diretto, CAT nativo, Icom LAN (557);
- cavo USB della scheda audio staccato e riattaccato (571), audio muto (574);
- filtri in Frequenza RX (561) e con il W&P (576), righe col «?» (575, 582);
- frequenze FT2 con un SDR (547).

Su un Mac o un Linux vero:
- chiusura e nuovo avvio (545, 549), stop e risveglio, cavo USB dell'audio staccato (551);
- spazio nella finestra (554) e separatore sul monitor largo (548).

Se sul Mac NBMODES si chiude ancora da solo, serve il rapporto di macOS.
