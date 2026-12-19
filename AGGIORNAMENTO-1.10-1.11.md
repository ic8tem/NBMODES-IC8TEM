# NBMODES-IC8TEM: dalla 1.10.0 alla 1.11.0 / from 1.10.0 to 1.11.0

[Italiano](#italiano) · [English](#english)

Release: https://github.com/ic8tem/NBMODES-IC8TEM/releases/tag/v1.11.0

NBMODES-IC8TEM è una versione modificata di WSJT-X 3.3: non è il WSJT-X ufficiale. /
NBMODES-IC8TEM is a modified version of WSJT-X 3.3: it is not the official WSJT-X.

## Italiano

Questo è l'elenco completo delle novità della 1.11.0 rispetto alla 1.10.0, lo stesso del capitolo «Novità della 1.11.0»
del manuale (☰ › Aiuto › Manuale). Ogni punto indica fra parentesi il numero della voce di lavoro.

La 1.11.0 mette ordine nell'interfaccia (un solo menu ☰ in tutte le viste, gli stessi comandi in ogni vista, fumetti
nei menu), porta da JTDX l'evidenziazione e un'importazione delle impostazioni molto più completa, rende sicuri gli
aggiornamenti automatici e la pulizia dei file salvati, e aggiunge rotore sui punti HOT, KiwiSDR e SpyServer, finestre
testuali per il cluster e gli aerei. Dove una funzione nuova è spenta, decodifiche, file e schermo restano come nella
1.10.0.

### Come passare alla 1.11.0 (da leggere prima)

- **Chi ha la 1.9.0 o la 1.10.0 deve installare la 1.11.0 una volta a mano.** Quelle versioni non vedono il pacchetto di
  aggiornamento nuovo (`.nbmpkg2`). Scarica l'installatore dalla pagina delle release di NBMODES-IC8TEM su GitHub:
  **x64** (`NBMODES-IC8TEM-1.11.0-windows-x64-setup.exe`) per Windows a 64 bit, **x86** (`…-windows-x86-setup.exe`) per
  Windows a 32 bit, lo stesso tipo che avevi. Installalo sopra la versione vecchia: impostazioni e log restano.
- **Dopo, gli aggiornamenti sono automatici con conferma**: NBMODES scarica e controlla la versione nuova da solo, poi
  chiede «Installo ora?» e installa solo a stazione ferma (vedi «Aggiornamenti automatici» nel capitolo **Strumenti di
  controllo**).
- Il nome nuovo del pacchetto protegge chi usa la versione a 32 bit, che prima rischiava di prendere il pacchetto a 64
  bit e di non ripartire più.

### Un solo menu ☰ e i fumetti dei menu

- **Un solo menu in tutte le viste** (voce 400). Nelle viste normale e JTDX la barra in alto ha solo **☰ Menu**; nelle
  viste compatta e MSHV c'è il pulsante ☰ di sempre. **Ctrl+Maiusc+M** lo apre in ogni vista. In cima c'è
  **Automatismi** (Multi Answer, Caccia W&P+, Wait and Pounce, risposta ai CQ, DXpedition Fox/Hound, Locatori e DXCC);
  sotto, File, Vista, Decodifica, Accessori, Strumenti, Profili e Aiuto come prima. Le voci di Automatismi restano anche
  in Accessori. In questo manuale «File › …» vuol dire «☰ › File › …».
- **Fumetti nei menu** (voce 412): fermando il mouse su una voce compare cosa fa, se fa trasmettere e perché è grigia.
  Si spengono con **☰ › Vista › Fumetti nei menu**.
- Nelle finestre con le schede i nomi delle schede non si tagliano più (voce 429).

Vedi «Lingua e nomi dei comandi» nel capitolo **Che cos'è NBMODES**.

### Le viste: stessi comandi dappertutto

- **Un comando è uno solo in tutte le viste** (voci 420 e 445): Auto Seq, Solo CQ, F Tol, «Tx CQ», Blocca Freq TX (che
  nella vista JTDX si chiama Tx/Rx Split) funzionano allo stesso modo in ogni vista, e le copie sono grigie quando lo è
  il comando vero. Se una vista non mostra un comando acceso, lo dice: «⚠ Attivi e non visibili qui: …».
- **Vista compatta**: a Multi Answer spenta c'è il riquadro **Comandi** con i comandi della scheda (voce 405), e sotto i
  pulsanti sempre **Vol RX**, **Vol TX** e **Blocca Freq TX** (voce 424).
- **Vista JTDX**: il divisore fra le decodifiche e la parte destra si sposta e resta salvato (voce 405); la scheda Fox
  si vede intera a 1024×768 (voce 402).
- **Vista MSHV** a righe in percentuale (voce 406): quando manca spazio cede per primo lo spettro, così decodifiche e
  comandi restano interi; passando a MSK144 i comandi non saltano più fuori posto (voce 415).
- **Vista normale su finestre piccole** (voce 407): sotto 1440×900 la colonna Stato si piega in un pulsante, sotto 1100
  pixel le decodifiche si allargano; Modo e Banda diventano tendine quando le pillole non entrano.
- **Sottoprofili** visibili in ogni vista (voci 440 e 478): nella vista normale e nella vista JTDX la **pillola del
  profilo** (col menu dei profili e il «+») sta nella barra blu in alto, subito dopo il titolo; la riga dei profili della
  vista normale non c'è più. Se la barra blu è troppo stretta (finestre sotto circa 900 pixel) la pillola lascia il posto
  a un pulsante col nome del profilo in basso; nelle viste compatta e MSHV il pulsante sta nella fascia in basso.
- **Righe Modo e Banda** (voce 478): di serie si nascondono quando la finestra è larga meno di 1100 pixel e al loro
  posto ci sono le tendine Modo e Banda nella barra blu. Si sceglie in **☰ › Vista › Mostra le righe Modo e Banda** o in
  *Impostazioni › Varie*, riquadro **Finestra principale**, **Righe Modo e Banda:**.
- **Vista JTDX a tre colonne** (voce 456): sugli schermi da 15" (1366×768, 1280×720) Attività di banda, Frequenza RX e
  comandi stanno affiancati. **Vista JTDX a due colonne** (voce 466) è la seconda scelta in **☰ › Vista › Disposizione
  finestra**: decodifiche affiancate a tutta larghezza e comandi in una fascia sotto. La scheda Multi Answer è più
  compatta nella vista JTDX fino a 1366 pixel (voce 475).
- **Finestra ingrandita al primo avvio** (voce 456): la prima volta la finestra principale si apre a tutto schermo; dopo
  si riapre com'era alla chiusura.
- **Spettro** più stretto (voci 426 e 463): sui monitor 4:3 la cascata scende fino a 0-3000 Hz in 1024 pixel, la testata
  va a capo, c'è la casella **Scala** come in JTDX.
- **Display MS in finestra a parte** più piccolo di un terzo, con le scritte uguali (voce 464).
- **Spettro audio da 0 a 3000 Hz** di base (voce 483): alla prima apertura lo spettro mostra 0-3000 Hz e **Inizio**
  resta sempre in vista nella testata. La **decodifica** però arriva sempre almeno fino a 4000 Hz: i segnali sopra i
  3000 Hz si decodificano anche se nello spettro non li vedi.
- **Rotella solo dopo un clic** (voce 446): Vol RX, Vol TX, AGC e Potenza cambiano con la rotella solo dopo un clic sul
  cursore, così non si cambiano per sbaglio passandoci sopra col mouse.
- **Vista JTDX: azimut e distanza del DX** (voce 500): sotto **Cerca** e **Aggiungi** si leggono azimut e distanza del DX
  (**Az** e **km**; nei modi MS anche **HOT** ed **El**), come in JTDX. I pulsanti **Tx1–Tx6** si leggono anche con la
  finestra stretta, e la finestra **Stato e decodifica** staccata si apre accanto alla principale.
- **Vista compatta: «Chi mi riceve»** (voce 503): con la Multi Answer spenta, la sua scheda mostra **Chi mi riceve**, le
  ultime stazioni che ti hanno ricevuto secondo PSK Reporter (nominativo, dB, distanza, minuti fa); «recenti/lontane»
  cambia l'ordine e **⧉** apre l'elenco completo, che c'è anche in **Finestre › Stazioni che mi ricevono (PSK
  Reporter)**.
- **Secondo display MS con impostazioni sue** (voce 491): il display MS del secondo canale SDR ricorda le sue scelte
  (tono, contrasto, velocità, tavolozza…) senza più cambiare quelle del primo.

Descrizione completa nel capitolo **La finestra principale**.

### Fox, Hound, SuperFox e SuperHound in tutte le viste

Sottomenu **DXpedition (Fox/Hound)** in **☰ › Automatismi** e in **☰ › Decodifica › Modo**, con una sola scelta
segnata (Spento, Hound, SuperHound, Fox, SuperFox), più «Hound automatico» e «Riconosci il SuperFox»; un pulsante rosso
mostra lo stato (voce 402). Col Fox o col SuperFox la Multi Answer si spegne e torna con l'FT8 normale (voce 445).
Uscendo dall'FT8 Fox e Hound si spengono da soli, con Abilita TX (voce 460). Vedi «Hound automatico e SuperFox» nel
capitolo **Fare un QSO**.

### Filtri, Bypass, Evidenzia e righe rosse

- **Pulsante Bypass** nella testata di Attività di banda, in tutte le viste (voce 399): fa vedere tutto per un momento;
  non sta mai acceso insieme a Filtri e CQ/73.
- **Blocco di ascolto uguale in tutte le viste** (voce 410): Profondità, NB2, ZAP, AGCc, Filtri, Bypass, CQ/73 e
  Altro…, con il menu **☰ › Decodifica** ordinato negli stessi gruppi (Pulizia del segnale, Righe da mostrare, Meteor
  scatter). Nessuna opzione è stata tolta.
- **Evidenzia nominativi, locatori e paesi** come in JTDX (voce 441): le righe che cerchi in corsivo maiuscolo nel
  colore che scegli, senza nascondere niente. Nella vista JTDX le tre righe «nominativi / locatori / paesi» ora
  **evidenziano** invece di nascondere.
- **Chi ti chiama è sempre rosso** (voce 442): sfondo rosso e testo nero in tutte le viste e finestre.
- **Caselle dei filtri senza limite di lunghezza** (voce 444) e nome breve del paese valido anche nei Filtri DXCC
  («Germany»).
- «Solo CQ/73» filtra anche nella vista SWL e sulle righe AP confermate (voce 460).
- **Niente fondo rosso sul DX e blu sul suo locatore** (voce 502): le evidenze **rossa** (nominativo del DX) e **blu**
  (locatore del DX), ereditate da WSJT-X Improved, sono tolte in ogni vista; le due caselle non ci sono più nelle
  Impostazioni. Restano l'avviso sonoro del DX e le evidenze mandate via UDP da JTAlert e GridTracker.

Descrizione completa nel capitolo **Colori, notifiche e filtri**.

### Importazione da JTDX più completa

**☰ › File › Importa impostazioni da WSJT-X / JTDX / MSHV…** ora porta da JTDX le due serie di colori (chiara e scura),
i filtri dei messaggi, le liste Wanted nei Ricercati, gli avvisi e il locatore fino a 8 caratteri; con l'audio TCI
accende anche l'audio TX via TCI (voci 465 e 428). Prende anche i paesi Wanted (entità WAE comprese), i filtri di JTDX
che nascondono nominativi o paesi (se in JTDX erano accesi), **Nascondi le TX interrotte** e il numero di passate FT8.
Porta anche l'accensione all'avvio e lo spegnimento alla chiusura della radio (**RigPower**, voce 491).
Password e token non si prendono mai. Vedi «Importare le impostazioni
da WSJT-X, JTDX o MSHV» nel capitolo **Installazione e primo avvio**.

### Decodifica

- **Nominativi composti**: una memoria in più nel decoder FT8 multithread, accesa di serie, trova più righe con
  nominativi composti o «< >» (voce 439).
- **Parte JTDX rc9** e **WSJT-X b8 in aggiunta**: due prove sperimentali del decoder FT8, spente di serie (voce 439).
- **MSK144**: un ping si decodifica una volta sola, niente righe doppie (voce 473).
- **Ricerca del locatore** (pulsante Ricerca, Ctrl+L, doppio clic) anche oltre il milione di righe di CALL3.TXT: prima
  i nominativi dopo OM6KDD non si trovavano (voce 419).
- **Decodifica almeno fino a 4000 Hz** (voci 483 e 461): anche la fase tardiva e il secondo canale SDR, che prima si
  fermavano a 3200 Hz.
- **Sui PC che non ce la fanno** (voce 490): prima si decodifica fino a **3000 Hz invece di 4000**, poi si riducono cicli
  e sensibilità. Quando il PC ha di nuovo margine si torna a 4000 Hz da soli. Vedi «PC lenti: il decoder si adatta da
  solo» nel capitolo **Decodifica**.
- **«Tx CQ» in grigio subito** quando il nominativo diventa composto, anche alla chiusura delle Impostazioni e al cambio
  di sottoprofilo; la frequenza CQ si può scrivere solo con «Tx CQ» acceso (voce 460).
- **Due NBMODES aperti** (voce 484): le decodifiche della fase tardiva non si mescolano più fra le due copie; prima una
  copia poteva mostrare righe tardive che venivano dall'altra.

### Radio e CAT

- **TX sulla stessa frequenza del DX** (voce 482): la casella nuova **Permetti la TX sulla stessa frequenza del DX**
  (*Impostazioni › Generale*, riquadro **Comportamento**) è **accesa di serie**, anche per chi aggiorna dalla 1.10.0. Vuol dire che
  in FT8 e FT4 non c'è più lo stop anti-QRM di WSJT-X: se chiami il DX sulla sua frequenza e lui risponde a un altro,
  la TX continua. Lo stop resta in Fox/Hound, nei contest, con la Caccia W&P+ e con la Multi Answer. Se vuoi il
  comportamento di WSJT-X e JTDX, togli la spunta. Chiesta da IK0NHT.
- **Accendere e spegnere la radio** dal programma, come in JTDX (voce 413): **☰ › Strumenti › Accensione della
  radio**, e due caselle in **Impostazioni › Radio**.
- **Split «Simula»**: un VFO B rimasto da un altro uso non diventa più la frequenza di trasmissione; prima del PTT la
  frequenza di trasmissione si controlla (voce 455).
- **Senza CAT** si riparte dall'ultima frequenza usata (voce 448).
- **Pillola «23 cm»**: se la radio non cambia banda la barra lo dice, con un consiglio per IC-9700 e simili (voce 453).
- **ALC**: il limite del Vol TX resta fermo e non cala più con le radio che mandano l'ALC solo 0 o 100 % (voci 405 e
  457).
- **Doppio clic su uno spot con Abilita TX acceso**: si cambia banda e Abilita TX si spegne, così il messaggio vecchio
  non parte sulla banda nuova (voce 459).
- Su Linux la tendina delle schede audio è un elenco normale con la barra di scorrimento (voce 449).
- **Radio col TCI** (voce 485): se il programma dell'SDR (ExpertSDR, Thetis…) smette di rispondere col collegamento
  ancora aperto, o l'audio RX non arriva più, NBMODES se ne accorge, lo scrive nella barra di stato e si ricollega da
  solo ogni 5 secondi; finché il collegamento non torna non trasmette.
- **TX bloccato col TCI** (voce 508, segnalato da IW2DNI con SunSDR): uno stop della trasmissione arrivato mentre
  NBMODES aspettava ancora la conferma dell'accensione andava perso e la radio restava in TX. Ora lo stop si manda
  appena possibile e, se la radio risulta ancora in TX subito dopo, si ripete; alla chiusura o alla disconnessione
  NBMODES spegne sempre la trasmissione. Se la TX viene accesa dall'SDR o da un altro programma, un solo avviso.
- **Secondo NBMODES sulla stessa radio** (voce 485): se un altro NBMODES comanda già la stessa radio (stessa porta COM o
  stesso TCI), la seconda copia parte **senza CAT, in solo ascolto**: riceve l'audio, non comanda la radio e non
  trasmette. Le impostazioni non cambiano.
- **CAT fermo nel driver** (voce 479): se la radio non risponde per 45 secondi compare un avviso con cosa fare (staccare
  per qualche secondo il cavo USB); NBMODES si ricollega da solo, ogni 5 secondi e dopo il primo minuto ogni 30. Il
  link **Dettagli** nel riquadro rosso mostra gli ultimi messaggi di Hamlib, e l'errore di Hamlib è scritto in una frase
  sola.
- **Copia appesa all'avvio** (voce 479): se una copia di NBMODES è rimasta bloccata in chiusura, all'avvio puoi
  chiuderla e ripartire normalmente.
- **Orologio corretto da solo** (voce 476): se l'orologio del PC è avanti o indietro, NBMODES lo misura col server NTP
  (o, se nessun server risponde, col DT medio delle decodifiche) e corregge fino a 3 secondi per ricevere e
  trasmettere, senza toccare l'orologio di Windows. Vedi «Correzione automatica dell'orologio».
- **FT-847: potenza in trasmissione** (voce 504): spunta **Leggere e visualizzare PWR e SWR** (*Impostazioni › Radio*) e
  metti il tasto METER della radio su PO: in TX NBMODES mostra la potenza come JTDX (watt indicativi). La potenza
  dell'FT-847 non si imposta via CAT: al posto del cursore **Potenza** c'è la scritta «Potenza: dalla radio».
- **Porta COM del CAT sparita** (voce 499): se la porta della radio sparisce (cavo staccato) e poi torna, NBMODES si
  ricollega da solo; la TX resta spenta finché non la riaccendi tu.
- **Banda cambiata dalla manopola della radio** (voce 499): con Multi Answer o Caccia W&P+ accese, si fermano entrambe.
- **Modo della radio sbagliato** (voce 497): se la radio risulta su un modo sbagliato, NBMODES lo rimette a posto da solo.
- **Test CAT in una copia in solo ascolto** (voce 491): resta rosso e il messaggio dice «Radio già in uso», perché da
  quella copia la prova non si può fare.

### Log

- Dopo ogni QSO registrato la barra di stato dice «QSO con … registrato (banda modo)» (voce 452).
- Frequenza RX del log calcolata con l'audio RX e campo **Frequenza TX** nella finestra Log QSO: idee di PA1HD per il
  QO-100 (voce 443).
- La finestra del log si aggiorna dopo ogni QSO e il pulsante Log QSO non resta muto (voce 405).
- **QSO doppio** (voce 497): un QSO che c'è già nel log si registra lo stesso, con un avviso.
- **Log ADIF bloccato** (voce 496): se il file del log è bloccato e non si può scrivere, NBMODES scrive in un file di riserva e riprova più tardi.

### SDR, ascolto largo, cluster e aerei

- **KiwiSDR** (I/Q e audio) e **SpyServer**: ricevitori in rete, solo ricezione (voce 44b). Vedi «Sorgenti SDR».
- Scheda **Segnalazioni DX** nell'ascolto a banda larga HF: un rigo per ogni DX da chiamare, con bande e modi dove si
  sente (voce 62).
- **Doppio ascolto SDR + radio** misurabile: contatori «S+R / solo S / solo R» giusti e freno per i ricevitori lontani
  (voci 450 e 457).
- **SDR a 32 bit**: nella versione a 32 bit si caricano le DLL ExtIO a 32 bit (voce 461).
- Finestra **Telnet cluster** col testo del server e finestra **Dati aerei** con ogni scambio con airplanes.live, VHF e
  Superiori e OpenSky, più la fonte di riserva VHF e Superiori (voce 409).
- Secondo canale e canali larghi in un thread a parte: circa un quarto di CPU in meno con quattro canali o più (voce
  380).

### Rotore e finestra «Stazione»

- **☰ › Strumenti › Stazione (rotore, potenza, ROS)…**: rotore (Gira, Stop, Al DX, Percorso lungo) e wattmetro dalla
  radio in una finestra (voce 428).
- **Rotore sui punti HOT A/B** nei modi meteor scatter, col lato scelto all'inizio dello sked; i punti HOT anche nel file
  di stato per YA-ROT (voce 403).

Descrizione completa nel capitolo **VHF: tropo, aerei, chat e rotore**.

### Macro come MSHV

Le macro Tx1–Tx7 come in MSHV, anche per MSK144, FT8, FT4, Q65 e JT65, stanno nella scheda **Tx Macros** delle
Impostazioni; **☰ › Strumenti › Macro MS (come MSHV)…** apre quella scheda. Le macro di serie danno gli stessi messaggi
di prima (voce 427). Vedi «Macro come in MSHV» nel capitolo **Meteor scatter**.

### Multi Answer: chi non risponde mai

**Chi preso dalla coda non risponde mai viene lasciato dopo 3 chiamate** (voce 499); chi ha già risposto segue «Prove per
slot prima di lasciarlo». Se richiama, torna in coda. Vedi «Comandi sulla coda e sugli slot» nel capitolo **Multi Answer**.

### Memoria sui PC con poca RAM

- **Cascata e scheda grafica** (voce 481): con alcune schede grafiche la cascata disegnata dalla GPU continuava a
  prendere memoria. Ora NBMODES se ne accorge, passa il disegno al processore e lo scrive nella barra di stato. Con
  **☰ › Vista › Aspetto › Disegno di waterfall e spettro › Automatico (GPU se adatta)** riprova la GPU dopo 7 giorni (un driver
  nuovo può aver corretto il difetto); con **Sempre con la GPU** resta sulla GPU.
- **Storico dei pannelli** (voce 481): sui PC con 4 GB di RAM o meno i pannelli delle decodifiche tengono le ultime
  2000 righe, così la memoria non cresce nelle sessioni lunghe; nella versione a 32 bit sempre 2000. Sugli altri PC lo
  storico resta com'era.
- **CALL3.TXT più veloce** (voce 486): si legge in una frazione di secondo, la fase tardiva non ne tiene una seconda
  copia in memoria e il file si salva al massimo una volta l'ora e alla chiusura.

### Chiusura, blocchi e registri

- **Niente più blocco alla chiusura** (voci 479 e 487): la radio si aspetta al massimo 10 secondi e CALL3.TXT si scrive
  in sottofondo; NBMODES si chiude anche se la radio o un collegamento non rispondono.
- **Avviso di blocco** (voce 487): se NBMODES resta fermo per 60 secondi, una finestra «NBMODES non risponde» lo dice e
  prepara sul Desktop un file zip per l'assistenza da mandare a IC8TEM. Puoi scegliere **Aspetta** o **Chiudi**.
- **«Elenco nominativi…»** (voce 487): questa riga nella barra di stato compare mentre NBMODES rilegge l'elenco dei
  nominativi, così non sembra fermo.
- **Registri verbosi** (voce 487): si tengono gli ultimi 30 giorni, poi si cancellano da soli. Dalla voce 494 non
  superano **200 MB in tutto**.
- **Trasmissione bloccata** (voce 494): se NBMODES resta bloccato per più di 15 secondi mentre trasmette, toglie da solo
  PTT e audio e spegne **Abilita TX**: la trasmissione non riparte finché non la riaccendi tu.
- **Audio fermo e standby** (voce 495): se l'audio si ferma, avviso dopo 5 s e nuovo tentativo; dopo lo standby del PC
  si spegne **Abilita TX** e si riconnettono radio e audio. Se la porta UDP è già occupata compare una finestra che
  propone porte nuove o ne cerca altre.
- **Decoder, log, finestre e antivirus** (voce 496): il decoder che si chiude riparte da solo; le finestre fuori schermo
  tornano sullo schermo; se l'antivirus mette in quarantena il decoder o una sua DLL, NBMODES non si chiude: un avviso
  dice quale file manca e come ripristinarlo, e c'è **Riprova**.
- **Memoria della 32 bit e ALL.TXT** (voce 497): con poca memoria la versione a 32 bit ne libera e avvisa una volta;
  ALL.TXT diventa un file al mese.
- **Copia di sicurezza del .ini** (voce 499): se il file delle impostazioni è rovinato, NBMODES rimette da solo la copia
  di sicurezza.
- **Prove con `--test-mode`** (voce 492): non scaricano niente da internet; i locatori imparati vanno in
  `CALL3-in-attesa.txt`.

Il dettaglio sta in «Cosa fa NBMODES da solo quando qualcosa si ferma» nel capitolo **Strumenti di controllo**.

### Aggiornamenti e file salvati più sicuri

- **Aggiornamenti con conferma** (voce 454): solo versioni ufficiali, nessun token da creare, mai durante la
  trasmissione, una sola copia scaricata, copia di riserva prima di installare e ritorno alla versione di prima se
  qualcosa va storto.
- **Pulizia dei file salvati** (voci 458 e 474): «Rimuovi i file salvati dopo 30 giorni» e «Conserva i WAV salvati»
  cancellano solo i file col nome che dà il programma; prima la prima cancellava tutto quello che era vecchio nella
  cartella. Vedi «File salvati e pulizia della cartella» nel capitolo **Strumenti di controllo**.
- **Controllo degli aggiornamenti al massimo una volta al giorno** (voce 461): NBMODES non interroga GitHub a ogni
  avvio; **Controlla ora** controlla sempre subito.
- **Schermata di avvio** (voce 489): se hai spuntato **Non mostrare più**, ricompare una volta a ogni versione nuova;
  ora la casella prende sempre il clic.
- **Aiuto › Mostra di nuovo la schermata d'avvio** (voce 491): la schermata ricompare al prossimo avvio.
- **Novità al primo avvio** (voce 491): al primo avvio di una versione nuova compare una finestrella con le novità e il
  pulsante **Apri il manuale**. Si vede una volta sola.
- **Zip dell'assistenza** (voce 491): si chiama sempre `NBMODES-support-…zip`.
- **File salvati** (voce 494): con meno di 500 MB liberi sul disco NBMODES cancella i WAV salvati più vecchi di un
  giorno (mai quelli dell'ultimo giorno).

### Ringraziamenti

Fra i ringraziamenti ci sono gli autori delle idee dei filtri **NB2** (NR0V, LZ2HV, DL2FW) e **ZAP** (K1JT e il WSJT
Development Group) (voce 467), PA1HD per le idee sul QO-100 e i tester che hanno provato questa versione: IK0LYL, IZ1DNQ, IU1MJS,
IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY e gli altri. Elenco completo nel
capitolo **Crediti**.

## English

This is the full list of what changed in 1.11.0 compared to 1.10.0, the same as the «What is new in 1.11.0» chapter
of the manual (☰ › Help › Manual). Each item gives the work-item number in brackets.

1.11.0 puts the interface in order (a single ☰ menu in every view, the same commands in every view, tooltips in the menus), brings from JTDX the highlighting and a much more complete import of the settings, makes the automatic updates and the cleaning of the saved files safe, and adds the rotator on the HOT spots, KiwiSDR and SpyServer, and text windows for the cluster and the aircraft. Wherever a new function is off, decodes, files and screen stay as in 1.10.0.

### How to move to 1.11.0 (read this first)

- **If you have 1.9.0 or 1.10.0 you must install 1.11.0 once by hand.** Those versions do not see the new update package (`.nbmpkg2`). Download the installer from the NBMODES-IC8TEM releases page on GitHub: **x64** (`NBMODES-IC8TEM-1.11.0-windows-x64-setup.exe`) for 64-bit Windows, **x86** (`…-windows-x86-setup.exe`) for 32-bit Windows, the same type you had. Install it over the old version: settings and log stay.
- **After that, updates are automatic with confirmation**: NBMODES downloads and checks the new version by itself, then asks «Install now?» and installs only when the station is idle (see «Automatic updates» in the **Checking tools** chapter).
- The new package name protects those who use the 32-bit version: before, they risked taking the 64-bit package and no longer starting.

### A single ☰ menu and menu tooltips

- **A single menu in every view** (item 400). In the normal and JTDX views the bar at the top has only **☰ Menu**; in the compact and MSHV views there is the usual ☰ button. **Ctrl+Shift+M** opens it in every view. At the top there is **Automation** (Multi Answer, Hunt W&P+, Wait and Pounce, answer to CQs, DXpedition Fox/Hound, Locators and DXCC); below, File, View, Decode, Accessories, Tools, Profiles and Help as before. The Automation items also stay in Accessories. In this manual «File › …» means «☰ › File › …».
- **Menu tooltips** (item 412): if you stop the mouse on an item you see what it does, whether it makes you transmit and why it is grey. You turn them off with **☰ › View › Menu tooltips**.
- In the windows with tabs the tab names are no longer cut (item 429).

See «Language and command names» in the **What NBMODES is** chapter.

### The views: the same commands everywhere

- **A command is one and the same in every view** (items 420 and 445): Auto Seq, CQ only, F Tol, «Tx CQ», Hold Tx Freq (called Tx/Rx Split in the JTDX view) work the same way in every view, and the copies are grey when the real command is grey. If a view does not show a command that is on, it says so: «⚠ Active, not shown here: …».
- **Compact view**: with Multi Answer off there is the **Commands** box with the commands of the card (item 405), and below the buttons always **Vol RX**, **Vol TX** and **Hold Tx Freq** (item 424).
- **JTDX view**: the divider between the decodes and the right part can be moved and stays saved (item 405); the Fox card is shown whole at 1024×768 (item 402).
- **MSHV view** with rows in percent (item 406): when space is short the spectrum gives way first, so decodes and commands stay whole; switching to MSK144 the commands no longer jump out of place (item 415).
- **Normal view in small windows** (item 407): below 1440×900 the Status column folds into a button, below 1100 pixels the decodes get wider; Mode and Band become drop-down lists when the pills do not fit.
- **Sub-profiles** visible in every view (items 440 and 478): in the normal view and in the JTDX view the **profile pill** (with the profile menu and the «+») sits in the blue bar at the top, right after the title; the profile row of the normal view is gone. If the blue bar is too narrow (windows below about 900 pixels) the pill gives way to a button with the profile name at the bottom; in the compact and MSHV views the button is in the bottom strip.
- **Mode and Band rows** (item 478): by default they hide when the window is less than 1100 pixels wide, and the Mode and Band drop-down lists in the blue bar take their place. You choose in **☰ › View › Show the Mode and Band rows** or in *Settings › Extras*, **Main window** box, **Mode and Band rows:**.
- **JTDX view with three columns** (item 456): on 15" screens (1366×768, 1280×720) Band Activity, RX Frequency and the commands sit side by side. **JTDX view, two columns** (item 466) is the second choice in **☰ › View › Main window arrangement**: decodes side by side at full width and commands in a strip below. The Multi Answer card is more compact in the JTDX view up to 1366 pixels (item 475).
- **Maximized window at first start** (item 456): the first time, the main window opens maximized; after that it opens again as it was when closed.
- **Narrower spectrum** (items 426 and 463): on 4:3 monitors the waterfall goes down to 0-3000 Hz in 1024 pixels, the header wraps, and there is the **Scale** box as in JTDX.
- **MS display in a separate window** one third smaller, with the same text size (item 464).
- **Audio spectrum from 0 to 3000 Hz** by default (item 483): when first opened the spectrum shows 0-3000 Hz and **Start** always stays in view in the header. **Decoding**, however, always reaches at least 4000 Hz: signals above 3000 Hz are decoded even if you do not see them in the spectrum.
- **Wheel only after a click** (item 446): Vol RX, Vol TX, AGC and Power change with the wheel only after a click on the slider, so you do not change them by mistake when the mouse passes over them.
- **JTDX view: azimuth and distance of the DX** (item 500): under **Lookup** and **Add** you read the azimuth and distance of the DX (**Az** and **km**; in the MS modes also **HOT** and **El**), as in JTDX. The **Tx1–Tx6** buttons can be read even with a narrow window, and the detached **Status and decoding** window opens next to the main one.
- **Compact view: «Who receives me»** (item 503): with Multi Answer off, its card shows **Who receives me**, the latest stations that received you according to PSK Reporter (callsign, dB, distance, minutes ago); «recent/far» changes the order and **⧉** opens the full list, which is also in **Windows › Stations receiving me (PSK Reporter)**.
- **Second MS display with its own settings** (item 491): the MS display of the second SDR channel remembers its own choices (tone, contrast, speed, palette…) without changing those of the first one any more.

Full description in the **The main window** chapter.

### Fox, Hound, SuperFox and SuperHound in every view

**DXpedition (Fox/Hound)** submenu in **☰ › Automation** and in **☰ › Decode › Mode**, with a single choice marked (Off, Hound, SuperHound, Fox, SuperFox), plus «Automatic Hound» and «Recognize SuperFox»; a red button shows the state (item 402). With Fox or SuperFox the Multi Answer switches off and comes back with normal FT8 (item 445). Leaving FT8, Fox and Hound switch off by themselves, together with Enable Tx (item 460). See «Automatic Hound and SuperFox» in the **Making a QSO** chapter.

### Filters, Bypass, Highlight and red lines

- **Bypass button** in the header of Band Activity, in every view (item 399): it shows everything for a moment; it is never on together with Filters and CQ/73.
- **The same listening block in every view** (item 410): Depth, NB2, ZAP, AGCc, Filters, Bypass, CQ/73 and More…, with the **☰ › Decode** menu ordered in the same groups (Signal cleaning, Lines to show, Meteor scatter). No option was removed.
- **Highlight callsigns, grids and countries** as in JTDX (item 441): the lines you are looking for in italic capitals in the colour you choose, without hiding anything. In the JTDX view the three rows «callsigns / grids / countries» now **highlight** instead of hiding.
- **Whoever calls you is always red** (item 442): red background and black text in every view and window.
- **Filter boxes without a length limit** (item 444), and the short country name also works in the DXCC filters («Germany»).
- «Only CQ/73» also filters in the SWL view and on the confirmed AP lines (item 460).
- **No red background on the DX and blue on its locator** (item 502): the **red** (DX callsign) and **blue** (DX locator) highlights inherited from WSJT-X Improved are removed in every view; the two boxes are no longer in the Settings. The DX sound alert and the highlights sent over UDP by JTAlert and GridTracker stay.

Full description in the **Colors, notifications and filters** chapter.

### More complete import from JTDX

**☰ › File › Import settings from WSJT-X / JTDX / MSHV…** now brings from JTDX the two color sets (light and dark), the message filters, the Wanted lists into Wanted, the alerts and the locator up to 8 characters; with TCI audio it also turns on TX audio via TCI (items 465 and 428). It also takes the Wanted countries (WAE entities included), the JTDX filters that hide callsigns or countries (if they were on in JTDX), **Hide partially transmitted messages** and the number of FT8 passes. It also brings the switch-on at start and the switch-off at closing of the radio (**RigPower**, item 491). Passwords and tokens are never taken. See «Importing the settings from WSJT-X, JTDX or MSHV» in the **Installation and first start** chapter.

### Decoding

- **Compound callsigns**: an extra memory in the multithreaded FT8 decoder, on by default, finds more lines with compound callsigns or «< >» (item 439).
- **JTDX rc9 front end** and **WSJT-X b8 in addition**: two experimental options of the FT8 decoder, off by default (item 439).
- **MSK144**: a ping is decoded only once, no double lines (item 473).
- **Locator lookup** (Lookup button, Ctrl+L, double click) also beyond one million lines of CALL3.TXT: before, the callsigns after OM6KDD were not found (item 419).
- **Decoding at least up to 4000 Hz** (items 483 and 461): also the late phase and the second SDR channel, which before stopped at 3200 Hz.
- **On PCs that cannot cope** (item 490): first decoding goes up to **3000 Hz instead of 4000**, then cycles and sensitivity are reduced. When the PC has room again it goes back to 4000 Hz by itself. See «Slow PCs: the decoder adapts by itself» in the **Decoding** chapter.
- **«Tx CQ» grey right away** when the callsign becomes compound, also when the Settings close and when the sub-profile changes; the CQ frequency can be typed only with «Tx CQ» on (item 460).
- **Two NBMODES open** (item 484): the late-phase decodes no longer mix between the two copies; before, one copy could show late lines that came from the other.

### Radio and CAT

- **TX on the same frequency as the DX** (item 482): the new box **Allow TX on the same frequency as the DX**
  (*Settings › General*, **Behavior** box) is **on by default**, also for those who update from 1.10.0. This means that in FT8 and
  FT4 the WSJT-X anti-QRM stop is gone: if you call the DX on their own frequency and they answer someone else, TX goes
  on. The stop stays in Fox/Hound, in contests, with W&P+ Hunt and with Multi Answer. If you want the WSJT-X and JTDX
  behaviour, untick it. Asked for by IK0NHT.
- **Switching the radio on and off** from the program, as in JTDX (item 413): **☰ › Tools › Radio power**, and two boxes in **Settings › Radio**.
- **«Fake It» split**: a VFO B left over from another use no longer becomes the transmit frequency; the transmit frequency is checked before PTT (item 455).
- **Without CAT** the program starts again from the last frequency used (item 448).
- **«23 cm» pill**: if the radio does not change band the bar says so, with a tip for the IC-9700 and similar radios (item 453).
- **ALC**: the Vol TX limit stays fixed and no longer drops with radios that send the ALC only as 0 or 100 % (items 405 and 457).
- **Double click on a spot with Enable Tx on**: the band changes and Enable Tx switches off, so the old message does not go out on the new band (item 459).
- On Linux the sound card drop-down is a normal list with a scroll bar (item 449).
- **Radios on TCI** (item 485): if the SDR program (ExpertSDR, Thetis…) stops answering with the connection still open, or the RX audio no longer arrives, NBMODES notices it, says so in the status bar and reconnects by itself every 5 seconds; it does not transmit until the connection is back.
- **TX stuck on TCI** (item 508, reported by IW2DNI with a SunSDR): a transmit stop arriving while NBMODES was still waiting for the confirmation of the start got lost and the radio stayed in TX. Now the stop is sent as soon as possible and repeated if the radio still reports TX right after; on closing or disconnecting NBMODES always turns transmission off. If TX is turned on from the SDR or another program, a single warning.
- **A second NBMODES on the same radio** (item 485): if another NBMODES already controls the same radio (same COM port or same TCI), the second copy starts **without CAT, listen only**: it receives the audio, does not control the radio and does not transmit. The settings do not change.
- **CAT stuck in the driver** (item 479): if the radio does not answer for 45 seconds a warning appears with what to do (unplug the USB cable for a few seconds); NBMODES reconnects by itself, every 5 seconds and after the first minute every 30. The **Details** link in the red box shows the last Hamlib messages, and the Hamlib error is written in a single sentence.
- **Copy stuck at start** (item 479): if a copy of NBMODES stayed stuck while closing, at start you can close it and start normally.
- **Clock corrected by itself** (item 476): if the PC clock is ahead or behind, NBMODES measures it with the NTP server (or, if no server answers, with the average DT of the decodes) and corrects up to 3 seconds for receiving and transmitting, without touching the Windows clock. See «Automatic clock correction».
- **FT-847: power in transmission** (item 504): tick **Read and display PWR and SWR** (*Settings › Radio*) and set the METER key of the radio to PO: in TX NBMODES shows the power as JTDX does (indicative watts). The FT-847 power cannot be set via CAT: in place of the **Power** slider there is the text «Power: set on the radio».
- **CAT COM port gone** (item 499): if the radio's port disappears (cable pulled out) and then comes back, NBMODES reconnects by itself; TX stays off until you turn it on again.
- **Band changed with the radio's knob** (item 499): with Multi Answer or Hunt W&P+ on, both stop.
- **Wrong radio mode** (item 497): if the radio is on a wrong mode, NBMODES puts it right by itself.
- **Test CAT in a listen-only copy** (item 491): it stays red and the message says «Radio already in use», because the test cannot be done from that copy.

### Log

- After every logged QSO the status bar says «QSO with … logged (band mode)» (item 452).
- RX frequency of the log computed with the RX audio, and **TX Frequency** field in the Log QSO window: ideas by PA1HD for QO-100 (item 443).
- The log window is updated after every QSO and the Log QSO button no longer stays silent (item 405).
- **Duplicate QSO** (item 497): a QSO that is already in the log is logged anyway, with a warning.
- **ADIF log locked** (item 496): if the log file is locked and cannot be written, NBMODES writes to a spare file and tries again later.

### SDR, wide listening, cluster and aircraft

- **KiwiSDR** (I/Q and audio) and **SpyServer**: network receivers, receive only (item 44b). See «SDR sources».
- **DX alerts** tab in HF wideband listening: one row for each DX to call, with the bands and modes where it is heard (item 62).
- **Dual listening SDR + radio** that can be measured: correct «S+R / S only / R only» counters and a brake for distant receivers (items 450 and 457).
- **32-bit SDR**: in the 32-bit version the 32-bit ExtIO DLLs are loaded (item 461).
- **Telnet cluster** window with the server text, and **Aircraft data** window with every exchange with airplanes.live, VHF e Superiori and OpenSky, plus the VHF e Superiori backup source (item 409).
- Second channel and wide channels in a separate thread: about a quarter less CPU with four channels or more (item 380).

### Rotator and the «Station» window

- **☰ › Tools › Station (rotator, power, SWR)…**: rotator (Turn, Stop, To DX, Long path) and power meter from the radio in one window (item 428).
- **Rotator on the HOT A/B spots** in the meteor scatter modes, with the side chosen at the start of the sked; the HOT spots also in the status file for YA-ROT (item 403).

Full description in the **VHF: tropo, aircraft, chat and rotator** chapter.

### Macros like MSHV

The Tx1–Tx7 macros as in MSHV, also for MSK144, FT8, FT4, Q65 and JT65, are in the **Tx Macros** tab of the Settings; **☰ › Tools › MS macros (as MSHV)…** opens that tab. The default macros give the same messages as before (item 427). See «Macros as in MSHV» in the **Meteor scatter** chapter.

### Multi Answer: who never answers

**A station taken from the queue that never answers is left after 3 calls** (item 499); one that has already answered follows «Tries per slot before leaving it». If it calls again, it goes back into the queue. See «Commands on the queue and on the slots» in the **Multi Answer** chapter.

### Memory on PCs with little RAM

- **Waterfall and graphics card** (item 481): with some graphics cards the waterfall drawn by the GPU kept taking memory. Now NBMODES notices it, moves the drawing to the processor and says so in the status bar. With **☰ › View › Appearance › Waterfall and spectrum drawing › Automatic (GPU if suitable)** it tries the GPU again after 7 days (a new driver may have fixed the fault); with **Always with the GPU** it stays on the GPU.
- **Panel history** (item 481): on PCs with 4 GB of RAM or less the decode panels keep the last 2000 lines, so memory does not grow in long sessions; in the 32-bit version always 2000. On the other PCs the history stays as it was.
- **Faster CALL3.TXT** (item 486): it is read in a fraction of a second, the late phase does not keep a second copy of it in memory, and the file is saved at most once an hour and on closing.

### Closing, hangs and logs

- **No more hang on closing** (items 479 and 487): the radio is waited for at most 10 seconds and CALL3.TXT is written in the background; NBMODES closes even if the radio or a connection does not answer.
- **Hang warning** (item 487): if NBMODES stays frozen for 60 seconds, a «NBMODES is not responding» window says so and prepares on the Desktop a support zip file to send to IC8TEM. You can choose **Wait** or **Close**.
- **«Preparing the callsign list…»** (item 487): this line appears in the status bar while NBMODES reads the callsign list again, so it does not look frozen.
- **Verbose logs** (item 487): the last 30 days are kept, then they are deleted by themselves. Since item 494 they do not exceed **200 MB in all**.
- **Stuck transmission** (item 494): if NBMODES stays stuck for more than 15 seconds while transmitting, it releases PTT and audio by itself and turns **Enable TX** off: transmission does not start again until you turn it on again.
- **Stopped audio and standby** (item 495): if the audio stops, a warning after 5 s and a new attempt; after the PC's standby **Enable TX** is turned off and radio and audio are reconnected. If the UDP port is already taken, a window offers new ports or looks for others.
- **Decoder, log, windows and antivirus** (item 496): a decoder that closes restarts by itself; windows that are off screen come back onto the screen; if the antivirus quarantines the decoder or one of its DLLs, NBMODES does not close: a warning says which file is missing and how to restore it, and there is **Retry**.
- **32-bit memory and ALL.TXT** (item 497): with little memory the 32-bit version frees some and warns once; ALL.TXT becomes one file per month.
- **Safety copy of the .ini** (item 499): if the settings file is damaged, NBMODES puts the safety copy back by itself.
- **Tests with `--test-mode`** (item 492): they download nothing from the internet; the learned locators go to `CALL3-in-attesa.txt`.

The details are in «What NBMODES does by itself when something stops» in the **Checking tools** chapter.

### Safer updates and saved files

- **Updates with confirmation** (item 454): only official versions, no token to create, never during transmission, a single downloaded copy, a backup copy before installing and a return to the previous version if something goes wrong.
- **Cleaning of the saved files** (items 458 and 474): «Remove saved files after 30 days» and «Keep saved WAV files» delete only the files with the names the program gives them; before, the first one deleted everything old in the folder. See «Saved files and folder cleaning» in the **Checking tools** chapter.
- **Update check at most once a day** (item 461): NBMODES does not ask GitHub at every start; **Check now** always checks right away.
- **Start screen** (item 489): if you ticked **Do not show this again**, it shows up again once with every new version; now the box always takes the click.
- **Help › Show the start screen again** (item 491): the screen comes back at the next start.
- **News at first start** (item 491): at the first start of a new version a small window with the news appears, with the **Open the manual** button. It is shown only once.
- **Support zip** (item 491): it is always called `NBMODES-support-…zip`.
- **Saved files** (item 494): with less than 500 MB free on the disk NBMODES deletes the saved WAV files older than one day (never those of the last day).

### Thanks

The credits include the authors of the ideas of the **NB2** filters (NR0V, LZ2HV, DL2FW) and **ZAP** (K1JT and the WSJT Development Group) (item 467), PA1HD for the QO-100 ideas, and the testers who tried this version: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY and the others. Full list in the **Credits** chapter.
