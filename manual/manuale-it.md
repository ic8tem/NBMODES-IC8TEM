---
title: "NBMODES-IC8TEM — Manuale d'uso"
subtitle: "Versione 1.19.0 · gennaio 2027"
lang: it
toc-title: "Indice"
---

# Che cos'è NBMODES

NBMODES-IC8TEM è un programma per i **modi digitali a banda stretta** dei radioamatori: FT8, FT4, Q65, MSK144, FSK441, JT65, WSPR e gli altri modi di WSJT-X, più i modi meteor scatter di MSHV. È un programma libero (licenza GPL versione 3), curato da **IC8TEM**.

NBMODES nasce da **WSJT-X 3.3.0-beta8** (K1JT, G4WJS, K9AN e il WSJT Development Group) e ne conserva tutti i modi, i decoder e il modo di lavorare. Chi conosce WSJT-X ritrova subito le cose importanti: Attività di banda, Frequenza Rx, i messaggi Tx1–Tx6, Abilita TX, Monitor, Accorda, l'auto-sequenza. A questa base aggiunge funzioni prese da **JTDX** e da **MSHV** (LZ2HV), idee di altri programmi, e molte funzioni scritte apposta per il DX in HF, il VHF, il meteor scatter e l'EME.

> **Non è WSJT-X ufficiale.** I problemi di NBMODES vanno segnalati a IC8TEM (con **Aiuto › Segnala problema…**), non al gruppo di WSJT-X. WSJT-X™ è un marchio del WSJT Development Team: per questo il programma si chiama NBMODES-IC8TEM.

## A chi serve

NBMODES è pensato soprattutto per:

- chi lavora in **FT8 e FT4 in HF** e vuole decodificare di più (fase tardiva, più decoder insieme) e rispondere a più stazioni (Multi Answer, Caccia W&P+);
- chi fa **VHF e UHF**: meteor scatter (MSK144, FSK441 e gli altri modi di MSHV), tropo, aircraft scatter, chat KST, rotore;
- chi fa **EME e satelliti** (finestra EME, Doppler, QO-100);
- chi ha un **SDR** e vuole ascoltare più bande insieme mentre la radio trasmette;
- chi ha un **PC vecchio**: Windows 7, 4 GB di RAM e 2 core lenti bastano. Ogni scelta del programma viene pesata su questi PC, non su quelli moderni.

Esempio. IZ7NLJ ha un portatile del 2012 con Windows 7, 4 GB di RAM e due core. Con NBMODES lavora FT8 in HF la sera e MSK144 il mattino presto, con la stessa installazione: il programma riduce da solo il lavoro del decoder quando il PC è carico, e i modi meteor scatter non richiedono un secondo programma.

## Cosa offre rispetto a WSJT-X, JTDX e MSHV

La tabella dice cosa NBMODES prende da ciascun programma (codice oppure solo l'idea, riscritta) e cosa aggiunge di suo. I nomi delle voci sono quelli dei menu italiani.

| Da dove | Cosa trovi in NBMODES |
|---|---|
| **WSJT-X 3.3.0-beta8** | tutti i modi e i decoder (FT8, FT4, FST4, Q65, JT65, JT9, JT4, WSPR, MSK144, Echo), Fox/Hound e SuperFox, i file e le cartelle di sempre (ALL.TXT, wsjtx.log), il CAT con Hamlib |
| **JTDX** | colori delle decodifiche, filtri, notifiche, regole dell'auto-sequenza (idee riscritte), la **Vista JTDX** (*Vista › Disposizione finestra › Vista JTDX*: disposizione come in JTDX, scritta per NBMODES), alcune traduzioni; il decoder FT8 multithread era già arrivato da JTDX dentro la beta8 |
| **MSHV** (LZ2HV) | i modi meteor scatter FSK441, JTMS, ISCAT, JT6M, MSKMS, il **display meteor scatter**, il **Multi Answer** (idea di MSHV, riscritto), le **Macro MS**, la **Vista MSHV** (disposizione come in MSHV, scritta per NBMODES) |
| **Scritto per NBMODES** (IC8TEM) | la **fase tardiva** FT8/FT4 (ogni periodo riletto con altri decoder), il **Multi Answer a slot simultanei** (idea uguale a quella di Hristo, LZ2HV, in MSHV), la **Caccia W&P+**, l'**aggancio** di un nominativo (tasto destro su Abilita TX), l'**Hound automatico**, il **filtro a priori**, la ricezione da **SDR** e l'**ascolto a banda larga** in HF, i **sottoprofili** per nominativo, il pulsante **Rientro CQ**, la **Vista compatta** per due NBMODES affiancati, aggiornamenti automatici con conferma, registro dettagliato, collaudo automatico e pulsante per segnalare i problemi |

In più trovi: chat KST, DX cluster, aircraft scatter, finestra EME, rotore, avvisi di apertura tropo ed Es, FT8 Activity del mercoledì, invio del log a Club Log, QRZ, LoTW e Wavelog, estratto OQRS per una stazione.

NBMODES si installa **accanto** a WSJT-X, JTDX e MSHV senza toccarli: cartelle, impostazioni e log sono separati. Al primo avvio puoi importare le impostazioni di quei programmi (**File › Importa impostazioni da WSJT-X / JTDX / MSHV…**): i loro file vengono solo letti, mai modificati.

## Autoadattività: NBMODES si regola da solo sul tuo PC

**Autoadattività** vuol dire che NBMODES guarda il computer su cui gira e regola da solo il proprio lavoro. Lo stesso programma va così bene su un portatile del 2012 con 4 GB di RAM e su un PC moderno, senza che tu debba conoscere thread, memoria o schede grafiche.

Lo fa in due momenti.

**All'avvio** riconosce processore, memoria, scheda grafica e monitor, e sceglie:

- la versione del decoder adatta al processore;
- quanti thread può usare il decoder FT8 senza riempire la memoria;
- se disegnare la cascata con la scheda grafica o col processore.

La finestra che lo racconta compare al primo avvio e quando cambi computer o monitor. La rivedi con **Aiuto › Adattamento a questo computer...**.

**Mentre lavori** misura quanto dura ogni decodifica e quanta memoria resta:

| Che cosa succede | Che cosa fa NBMODES da solo |
|---|---|
| La decodifica non finisce in tempo (FT8, FT4 e Q65) | la alleggerisce un gradino alla volta |
| Il PC ha di nuovo margine | torna, un gradino alla volta, alle tue impostazioni |
| La cascata disegnata dalla scheda grafica continua a prendere memoria | la fa disegnare al processore |
| La RAM libera scende sotto 500 MB (Windows e Linux) | alleggerisce prima la cascata, poi il decoder FT8, e infine mette in pausa la ricerca dei locatori (G7VRD) |

**Comandi sempre tu.** Le scelte che fai nelle Impostazioni hanno la precedenza e l'adattamento non le cambia: le alleggerisce solo finché serve. Se vuoi che la decodifica resti sempre come l'hai scelta, togli la spunta a **Decodifica › Potenza del PC › Adatta il decoder alla potenza del PC**. Su un PC lento non conviene: le decodifiche arriverebbero tardi.

L'autoadattività non fa miracoli: su un PC al limite, con la banda piena, qualche segnale debole si può perdere. In cambio le decodifiche arrivano in tempo per rispondere. I gradini e i messaggi che vedi sono spiegati in «PC lenti: il decoder si adatta da solo».

## Ottimizzazioni di CPU, GPU e RAM

NBMODES-IC8TEM è pensato anche per PC vecchi: Windows 7, 4 GB di RAM, 2 core. Queste sono le ottimizzazioni misurate dalla 1.9.0 alla 1.14.0.

### CPU

| Versione | Cosa | Prima → dopo |
|---|---|---|
| 1.9.0 | MSK144 a riposo col display MS | 20,8 → 7,9% di un core |
| 1.9.0 | JT6M con audio vero | 111 → 9,7% di un core |
| 1.10.0 | Finestra a riposo | 1,9 → 1,65% di un core |
| 1.10.0 | Finestra in FT8 con audio | 8,3 → 8,0% di un core |
| 1.11.0 | Avvio con un CALL3.TXT da 1,3 milioni di righe | 18,4 → 5,2 s di CPU |
| 1.12.0 | File per il decoder, riscritti solo se cambiano | −88% del tempo |
| 1.12.0 | Timer del decoder | −93% a chiamata |
| 1.13.0 | Motore MSHV in FT8, stesse righe trovate | 55,0 → 38,2 s (−31%) |
| 1.13.0 | Riga nuova con Attività di banda piena | 8,8 → 0,9 ms |
| 1.13.0 | Avvio del programma | 20,4 → 15,6 s di CPU |
| 1.14.0 | Decoder FT8 con 2 thread, stesse righe trovate | 4,78 → 1,88 s (−61%) |

### GPU e cascata

| Versione | Cosa | Prima → dopo |
|---|---|---|
| 1.9.0 | Sotto i 6 GB di RAM la cascata passa al processore | la scheda video non serve più |
| 1.11.0 | Scheda video riconosciuta all'avvio | 0,7-0,9 s → 12-14 ms |
| 1.11.0 | Driver della scheda video che perde memoria (caso studio) | la cascata passa da sola al processore |
| 1.12.0 | Mouse sulla cascata disegnata dal processore | circa 1,5 → 0,04 ms (−97%) |
| 1.13.0 | Ridisegno intero della cascata | 440-960 → 63 ms |

### RAM

| Versione | Cosa | Prima → dopo |
|---|---|---|
| 1.9.0 | MSK144 e JT6M | circa −63 MB |
| 1.10.0 | Nominativi della fase tardiva | circa −120 MB |
| 1.10.0 | Informazioni sul nominativo con 50.000 QSO | 26 → meno di 1 MB |
| 1.11.0 | Finestra in FT8 (impegnata) | 336 → 257 MB |
| 1.11.0 | Righe nei pannelli sui PC da 4 GB | 5000 → 2000 righe |
| 1.13.0 | Decoder in attesa (impegnata) | 139 → 47 MB |
| 1.13.0 | Decoder mentre lavora in FT8 (impegnata) | 257 → 163 MB |
| 1.13.0 | Finestra dopo la prima TX (impegnata) | 221,7 → 170,4 MB |
| 1.13.0 | Aggiornamento di CALL3.TXT, picco | 611 → 187 MB |

**Caso studio.** PC Windows con processore a 4 core, 8 GB di RAM e grafica integrata Intel UHD Graphics, in FT8. Con la cascata disegnata dalla scheda video il driver perdeva circa 35 MB di memoria a periodo, fino a 5,8 GB impegnati. Lo stesso disegno, su un PC con Intel HD 630, resta stabile. Dalla 1.11.0 NBMODES misura quanto in fretta cresce la memoria: se cresce troppo passa la cascata al processore e, in Automatico, se lo ricorda per 7 giorni.

**Come leggere la tabella**

- **Le righe non si sommano.** Ognuna è una prova a sé, in condizioni diverse.
- **Memoria impegnata** è quella che il sistema riserva al programma. Dove è scritto «impegnata», la RAM davvero in uso è rimasta quasi uguale.
- **PC di prova.** Le misure sono fatte su un Intel i7-7700, spesso limitato a 2 core e carico di altri lavori: conta il rapporto fra prima e dopo, non il numero in sé. Su un vero PC con Windows 7 e 4 GB non sono ancora state fatte.
- **Un costo in più.** Dalla 1.11.0 si decodifica fino a 4000 Hz, con circa l'11% di CPU in più in FT8. Se il PC non ce la fa, NBMODES torna da solo a 3000 Hz.

## Da dove viene il codice (chi ha fatto cosa)

NBMODES è costruito sul lavoro di molti radioamatori. IC8TEM ha studiato e compilato i sorgenti dei programmi qui sotto; da alcuni ha preso codice, da altri solo idee, riscritte da capo. La tabella è un riassunto: per ogni modo digitale chi ha ideato il protocollo, il codice di correzione e il decoder, e l'elenco completo con le licenze, vedi il capitolo **Provenienza del codice: chi ha fatto cosa** (in fondo al manuale), il capitolo **Crediti**, la finestra **Aiuto › Informazioni su NBMODES-IC8TEM** e il file `docs/PROVENIENZA.md` del sorgente.

| Programma studiato | Autori | Cosa c'è in NBMODES | Come |
|---|---|---|---|
| WSJT-X 3.3.0-beta8 | Joe Taylor K1JT, Bill Somerville G4WJS, Steve Franke K9AN e il WSJT Development Group | tutto il programma di partenza: interfaccia, decoder ed encoder; protocolli FT8 e FT4 di K9AN, G4WJS e K1JT (QEX, luglio/agosto 2020) | codice (base) |
| JTDX | UA3DJY, ES1JA e il team JTDX | decoder FT8 multithread (già nella beta8), traduzioni; colori, filtri, notifiche e auto-sequenza riscritti | codice e idee |
| MSHV 2.76.7 (attraverso MSHV-IC8TEM, di IC8TEM) | Hrisimir Hristov LZ2HV | decoder dei modi meteor scatter (anche PI4 e FT2), decoder FT8/FT4 dei canali SDR, display MS; idea e limiti del Multi Answer | codice (cartella `mshv/`) e idee |
| Decodium 4.0 Core Shannon | Martino Merola IU8LMC e Salvatore Raccampo 9H1SR | idee per l'interfaccia e l'uso (fino alla 1.13.0 anche il decoder superldpc e una fonte della fase tardiva) | solo idee |
| MadModem | Lucian-Ioan Papadopol IZ6NNH | recupero del drift FT8/FT4 (da 144 MHz) | codice portato in C++ |
| WSJT-Z e i suoi fork; F5UKW | SQ9FVE e collaboratori; F5UKW | idee della Caccia W&P+ e di Info nominativo | idee riscritte |
| mshv-macos-port e jtdx-vu | Manoj Kumar R VU2CPL | ripresa del collegamento TCI e altre idee di base | idee riscritte; due piccoli file per macOS nella cartella `mshv/` vengono probabilmente da mshv-macos-port (da confermare) |
| JTSkimmer | Alex Shovkoplyas VE3NEA | idee per l'SDR e la banda larga della 1.10.0 (pausa in TX, correzione ppm, uscite cluster/UDP, uscita I/Q) | solo idee, nessuna riga copiata |
| altri | DF7CB (ic7610ftdi), SM5BSZ (Linrad), NR0V (WDSP), DL2FW (UHSDR), GW4WND (FSK441-PLUS), IK2JUB (Club Log Universal Listener), wfview e kappanhang, YL3JG (ft8_lib) | I/Q dell'IC-7610, noise blanker, Icom LAN, idee per FSK441 e Club Log | codice (blanker MSK144 portato da UHSDR) o solo idee, vedi **Provenienza del codice: chi ha fatto cosa** |

Tutto il resto è lavoro di IC8TEM, scritto dal 26 novembre 2026 in gran parte con l'aiuto di Claude (Anthropic). Nel sorgente le parti nuove sono segnate `NBMODES-IC8TEM` o `IC8TEM`.

## Requisiti di sistema

### Sistema operativo

| Sistema | Pacchetto | Note |
|---|---|---|
| Windows 7 SP1, 8.1, 10, 11 (64 bit) | installatore `…-win64.exe` | è il pacchetto più provato. Su Windows 7 e 8.1 serve la Universal C Runtime (aggiornamento KB2999226 di Windows Update, oppure «Visual C++ Redistributable 2015-2022 x64»): se manca, l'installatore te lo dice prima di installare |
| Windows a 32 bit | installatore a 32 bit | dalla 1.9.0, ancora da provare bene |
| macOS (Apple Silicon e Intel) | pacchetto per macOS | dalla 1.9.0, ancora da provare |
| Linux | deb, AppImage, pacchetti per Arch | dalla 1.9.0, ancora da provare |

### Computer

- **Processore**: bastano 2 core, anche lenti. Con 4 core o più il decoder FT8 multithread lavora meglio.
- **Memoria**: 4 GB di RAM bastano. Le funzioni pesanti (per esempio il database dei nominativi dei modi MS) si caricano solo quando servono e si liberano quando non servono più.
- **Schermo**: da 1024×768 in su. Sotto 1600×900 il programma usa da solo la disposizione per schermi piccoli; con 1920×1080 puoi tenere due NBMODES affiancati con la vista compatta.
- **Orologio**: va tenuto preciso (entro ±0,5 s), come per tutti i modi digitali. NBMODES lo controlla e ti avvisa (capitolo **La finestra principale**).

### Radio e collegamenti

- Una radio con **CAT** (porta seriale o USB, Hamlib, CAT nativo Icom/Kenwood/Yaesu, TCI, Icom LAN) oppure senza CAT, col solo PTT o col VOX.
- Una **scheda audio** (o quella dentro la radio), oppure l'audio via TCI o via rete Icom.
- In alternativa per la sola ricezione: un **SDR** (SDRplay, porta I/Q dell'IC-7610, TCI I/Q, DLL ExtIO a 32 o a 64 bit, rtl_tcp, KiwiSDR e SpyServer in rete, file WAV I/Q). La trasmissione resta sempre sulla radio.
- **Internet** non è obbligatoria: serve per l'orologio NTP, PSK Reporter, cluster, chat, aggiornamenti e invio del log.

### Consigli per PC vecchi

Se il tuo PC è come quello dell'esempio (Windows 7, 4 GB, 2 core):

1. Al primo avvio (e ogni volta che cambiano computer o monitor) compare la finestra in cui NBMODES dice cosa ha trovato (processore, memoria, scheda video, monitor) e come si è regolato: per esempio quanti thread usa il decoder FT8 multithread per non consumare troppa memoria. La rivedi quando vuoi con **Aiuto › Adattamento a questo computer...**. Le tue scelte nelle Impostazioni hanno sempre la precedenza.
2. Lascia accesa **Decodifica › Potenza del PC › Adatta il decoder alla potenza del PC** (accesa di serie): misura quanto dura ogni decodifica e, se il PC non finisce in tempo, abbassa da sola sensibilità, cicli o profondità; li rialza quando c'è margine.
3. Lascia la spunta su **Vista › Testo con FreeType (meno CPU, dal prossimo avvio)** (solo Windows, accesa di serie dalla 1.10.0): disegna i caratteri con molta meno CPU.
4. Il **Motore sensibile** dell'FT4 non si sceglie più: dalla 1.19 è sempre acceso e pesa pochissimo.
5. Guarda ogni tanto **Aiuto › Risorse (RAM e CPU)…**: mostra quanta memoria e quanto processore usa NBMODES.
6. Chiudi gli altri programmi pesanti (browser con tante schede) mentre sei in aria.

Errore comune: accendere tutti i decoder «per decodificare di più». Su un PC lento il periodo successivo arriva prima che il decoder abbia finito, e si perdono decodifiche invece di guadagnarle. Il programma se ne accorge e riduce il lavoro da solo, ma conviene partire dalle impostazioni di serie.

## Il manuale dentro il programma

Questo manuale si apre anche dentro NBMODES, senza internet, in una finestra che **non blocca il programma**: puoi
tenerla aperta accanto alla finestra principale e continuare a usare NBMODES (cambiare banda, guardare le decodifiche…)
mentre leggi.

1. Premi **F1**, oppure scegli **☰ › Manuale NBMODES…** (in fondo al menu; c'è anche in **☰ › Aiuto**). In JTTY e con i tasti F1-F6
   alternativi F1 fa altro: usa il menu. Le voci di WSJT-X del menu Aiuto restano dove sono.
2. Si apre la finestra **Manuale NBMODES**, con il cursore già nella riga di ricerca. In alto ci sono: **Indietro**, la
   riga **Cerca nel manuale (Ctrl+F)…**, le frecce **▲** e **▼** e **Apri il PDF**. Sotto, le pillole dei documenti
   (**Manuale** e **Wait and Pounce**), l'indice a sinistra e il testo a destra.
3. **Cercare.** Scrivi una o più parole, in qualsiasi ordine (per esempio «correzione orologio»). Mentre scrivi, sotto la
   riga si apre l'elenco dei risultati: per ognuno, in grigio dove si trova (documento › capitolo), il titolo della
   sezione e un pezzo di testo con le parole cercate in grassetto.
   - **Invio** apre il primo risultato; le **frecce su e giù** scelgono; **Esc** chiude l'elenco (un secondo Esc chiude la
     finestra). Anche un clic su un risultato lo apre.
   - Il testo si apre alla sezione giusta e le parole cercate restano **evidenziate in giallo**.
   - Le maiuscole e gli accenti non contano; «trappola» e «trappole» si trovano a vicenda; basta l'inizio di una parola
     di almeno 4 lettere. Le sezioni che hanno **tutte** le parole stanno sopra, e contano di più le parole nel titolo.
   - **Frasi, tasti e frequenze.** «Alt+C», «14.074» o una riga copiata dal PDF: in cima vanno le sezioni che le hanno scritte
     così. Punti, virgole, trattini e apostrofi non contano.
   - Sinonimi comuni: «ROS» trova anche «SWR», «cascata» anche «waterfall», «nominativo» anche «callsign», e così via.
     Chi usa NBMODES in un'altra lingua può cercare anche con le parole inglesi dell'interfaccia.
   - Se non trovi niente, prova con meno parole o con una parola diversa: la finestra dice «Nessun risultato».
4. **Voci di menu.** In cima ai risultati compaiono anche le voci di menu che contengono le parole cercate, con il loro
   percorso (per esempio «☰ › Vista › …»). Il clic **non esegue** la voce: sotto il testo compare «Dove si trova: ☰ › …»,
   così sai dove andarla a prendere.
5. **▲ e ▼** cercano le parole scritte nella riga dentro la pagina aperta, una occorrenza alla volta, anche senza premere
   Invio.
6. I collegamenti dell'indice portano al capitolo; **Indietro** torna dove eri. Un clic sul testo chiude l'elenco dei
   risultati.
7. **Apri il PDF** apre il manuale che stai leggendo (anche quello del Wait and Pounce) nel tuo lettore PDF, per stamparlo.
8. **Esc** chiude l'elenco dei risultati e, se non c'è, la finestra.

La ricerca avviene sul tuo computer, senza rete: l'indice si prepara nel primo istante dopo l'apertura, senza fermare la
finestra, e se scrivi subito compare «Preparo l'indice di ricerca…» per un attimo.

Il manuale c'è in 21 lingue. Se la tua lingua non ha il manuale, si apre quello inglese.

> **Manuale dedicato al Wait and Pounce.** Il pulsante W&P, la scelta «CQ:», l'aggancio col tasto destro su Abilita TX, i Ricercati e la Caccia W&P+ sono spiegati passo per passo, con esempi e domande frequenti, nel **[Manuale Wait and Pounce](manual_wp-it.html)** (nel sorgente: `manual/manuale-wp-it.md` e `manual/NBMODES-manuale-wp-it.pdf`). Dentro il programma ci arrivi dal collegamento qui sopra; col pulsante **Indietro** torni a questo manuale. Qui quegli argomenti non si ripetono.

## Lingua e nomi dei comandi

In questo manuale i comandi sono scritti come appaiono in italiano: *Menu › Sottomenu › Voce*. Esempio: **File › Log › Log…** vuol dire: apri il menu File, poi il sottomenu Log, poi clicca la voce «Log…».

- **Dalla 1.11.0 c'è un solo menu, ☰, in tutte le viste.** Nelle viste normale e JTDX la barra in alto ha solo **☰ Menu** (le parole File, Vista, Decodifica… non ci sono più); nelle viste compatta e MSHV è il pulsante **☰** della fascia in alto. **Ctrl+Maiusc+M** lo apre in ogni vista. Dentro trovi, in cima, **Automatismi** (Multi Answer, Caccia W&P+, Wait and Pounce, risposta ai CQ, DXpedition Fox/Hound, Locatori e DXCC) e poi, come prima, **File**, **Vista**, **Decodifica**, **Accessori**, **Strumenti**, **Profili** e **Aiuto**. Quando il manuale scrive **File › Log › Log…** intende **☰ › File › Log › Log…**. Le scorciatoie da tastiera restano le stesse. Dalla versione dopo la 1.12.0 cambia solo qualche lettera Alt+ dei menu: se la stessa lettera è di un comando vale il comando, e Alt+H ferma sempre la TX (tabelle in **Scorciatoie utili**).
- Fermando il mouse su una voce di menu compare un **fumetto** che dice cosa fa, se fa trasmettere e perché è grigia. Si spengono con **☰ › Vista › Fumetti nei menu** (accesi di serie).
- La lingua si sceglie in **Impostazioni › Generale**, riquadro «Grafica», casella **Lingua (serve il riavvio):**, oppure all'avvio con `--language <codice>` (per esempio `nbmodes.exe --language en`), che ha la precedenza. I file di traduzione sono 38 (l'inglese ne ha due, americano e britannico); arabo, ebraico e urdu si leggono da destra a sinistra. I pulsanti standard (OK, Annulla, Sì, No) sono tradotti in tutte le lingue (dalla 1.14 anche in svedese, estone, norvegese, rumeno, greco, lituano, hindi, indonesiano, islandese, tailandese, urdu e sloveno).
- Se usi un'altra lingua i nomi cambiano, ma la posizione dei comandi resta la stessa.
- Nelle 15 lingue aggiunte per ultime (arabo, ceco, greco, ebraico, hindi, indonesiano, islandese, coreano, lituano, norvegese, olandese, rumeno, slovacco, tailandese, urdu) dalla 1.10.0 sono tradotti anche i testi originali di WSJT-X; alcune finestre nuove di NBMODES restano in inglese, e il manuale è quello inglese.
- Dalla 1.14 c'è anche lo **sloveno**, per tutto il programma. È una traduzione automatica non ancora riletta da un radioamatore sloveno: se trovi un termine sbagliato, scrivilo a IC8TEM. Il manuale è quello inglese.


## Come leggere le novità

I capitoli che seguono raccontano cosa è cambiato versione per versione, dalla più nuova alla più vecchia. Per ogni novità c'è una spiegazione breve e il rimando al capitolo dove la funzione è descritta per intero. Se usi NBMODES per la prima volta puoi saltarli e andare a **Installazione e primo avvio**. I numeri tra parentesi («voce 350») sono quelli dell'elenco dei lavori di IC8TEM: servono quando segnali un problema.

# Novità della 1.19.0

## Decodifica

- **MSK144:** il decoder MSHV lavora anche in MSK144, accanto a quello di WSJT-X. In più: aiuto coi due nominativi noti (sigla «a2»), ricerca del segnale debole sotto quello forte e correzione più profonda. Tutto si aggiunge a quello che si decodificava prima.
- **FSK441:** una riga «(N)» intera coi due nominativi giusti manda avanti il QSO. Le righe senza niente di riconoscibile sono in grigio. **Non letti: N** tiene gli ultimi 20 ping non letti: con un clic si riprova.
- **FT8, più segnali deboli:** passaggi in più nella fase tardiva, i più pesanti solo sui PC veloci. I segnali al limite sono in grigio con «?»: non fanno partire risposte automatiche e non vanno a PSK Reporter.
- **FT8, dB come WSJT-X:** i rapporti mandati alle stazioni forti sono più alti di prima.
- **FT4:** un passaggio in più per i segnali deboli e meno lavoro per il PC. Il motore sensibile è sempre acceso e non c'è niente da scegliere.
- **QO-100 e satelliti:** con **Recupero drift** acceso si recuperano i segnali FT8 che scivolano in frequenza, da 144 MHz in su. Spento di serie, solo PC veloci.
- **Q65:** si vede quanti periodi sono sommati. In EME un avviso arriva 10, 3 e 1 minuto prima della fine della finestra comune della Luna.
- **Quanto è sicura una riga:** ferma il mouse su una riga FT8 o FT4 e il fumetto dice «sicura», «buona» o «al limite».

## Sicurezza in trasmissione

- **Guardiano del PTT** (Windows): un piccolo programma a parte toglie il PTT se NBMODES cade o viene chiuso di forza.
- **TX senza operatore:** si ferma dopo i minuti che scegli tu. Spento di serie, in Impostazioni › Generale.
- **Decoder che non riparte:** NBMODES resta aperto, ferma la TX e riprova dopo 5, 15 e 60 secondi. In MSK144 si può continuare a trasmettere.
- **Multi Answer** è sempre spenta all'avvio di NBMODES.
- **Chiusura durante un QSO:** puoi scegliere **Chiudi a fine QSO**.
- **Hound:** i minuti di chiamata si scelgono nelle Impostazioni.

## Finestre

- **Menu sempre in vista** (IK0NHT, Pierluigi): la casella che lo nascondeva non c'è più.
- **Già lavorati barrati in ogni messaggio** (IZ8EDJ, Oreste), non solo in CQ e 73.
- **Avviso «ti chiama»** (IZ0BTV, Simone): con «CQ: nessuno» resta a video finché qualcuno ti chiama. Se gli avvisi sono più d'uno si vedono a turno.
- **Due temi ad alto contrasto**, nero e bianco, e temi scuri più leggibili.
- **Ctrl e rotella del mouse** cambiano la grandezza delle decodifiche. Le righe alterne sono nel menu Vista.
- **Doppio ascolto** (IK0NHT): «[S]» segna le righe sentite solo dall'SDR. L'ascolto a banda larga arriva anche a 160 e 80 metri.

## Log, rete e file

- **eQSL, QRZ e Club Log:** senza rete i QSO aspettano e partono da soli. **Non inviati**, nella finestra Log, dice quali mancano e perché. Dopo una correzione NBMODES chiede se rimandare il QSO.
- **Password di eQSL** nel portachiavi del sistema, non più in chiaro. Se torni a una versione più vecchia devi riscriverla.
- **Stati USA per banda:** tabella degli stati lavorati e confermati, nel menu della finestra Log.
- **JTAlert e GridTracker** ricevono anche le righe nascoste dai filtri. Un altro programma non può più chiudere NBMODES.
- **KiwiSDR:** quello che sente non va più a PSK Reporter né a LiveCQ.
- **WAV salvati:** al massimo 5 GB, o quanto scegli tu. La prima volta un avviso arriva tre giorni prima di cancellare.
- **Ultimi 10 minuti di audio** da decodificare di nuovo. Spento di serie.
- **Impostazioni rovinate:** NBMODES rimette da solo la copia di un giorno prima e lo dice.
- **Configurazioni di WSJT-X** importate come profili completi.

## Più leggero

- I motori MSHV impegnano 71-78 MB di memoria in meno e il registro si scrive molto meno spesso sul disco.

Queste funzioni sono provate al PC, non ancora in aria. Se le usi, dicci com'è andata.

# Novità della 1.18.0

## QSO e decodifica

- **Multi Answer, TX che restava spenta** (IZ0BTV, Simone): NBMODES ora torna da solo al CQ, anche quando l'altro non riceve il tuo RR73 e ripete il rapporto. Il registro scrive perché la TX si è spenta. L'RR73 riparte subito anche con «CQ:» spento.
- **Multi Answer con più slot** (IW0QOX, Andrea): a chi ha già chiuso il QSO manda 73, non un altro RR73.
- **Locatore dubbio:** in FT8 e FT4 «⚠ locatore?» segna un locatore lontano dal paese del nominativo. La riga resta, ma non conta come quadrato nuovo.
- **Nominativo e locatore senza CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» non è più segnato Giappone; il paese è quello del nominativo.
- **Doppio clic sul 73 di un nominativo composto** (IZ7NLJ): su una riga come «IU5SEY/7 \<E21EIC\> 73» ora si chiama E21EIC. Prima restava il DX precedente, che riceveva il 73.
- **MSK144:** un tentativo in più sui ping in cui la fase del segnale si sposta. Si aggiunge al decoder di prima, non lo cambia.
- **FSK441, secondo decoder (N):** ora è acceso di serie, e si accende una volta anche a chi aggiorna. Se lo spegni resta spento.
- **FT8, meno rapporti sbagliati:** tolti quelli che il decoder riportava dal periodo prima.
- **Avviso Hound:** un messaggio ti avverte se Hound o SuperHound è acceso sulla normale frequenza di chiamata FT8.

## Finestre

- **Finestre che si adattano meglio:** alla stessa misura c'è sempre lo stesso aspetto, e i pulsanti si stringono invece di uscire dal bordo.
- **Stessi comandi in tutte le viste.** Quelli di un modo si vedono solo in quel modo.
- **Contatore di QSO e quadrati** nel modo in uso.
- **Finestra Log in ordine di data e ora** (IC8FAX).
- **Colore su tutte le righe** (IK3BNO, Emiliano): acceso di serie, una volta anche per chi aggiorna.
- **Cascata con la scala in alto** (IC8AIK, Mario): a scelta, in «Linee e ora» dello Spettro.
- **Temi scuri:** il verde del «già lavorato» è più scuro e il testo si legge.
- **Nominativi fra < > più piccoli** (IZ7NLJ): una scelta nel menu Vista, spenta di serie. Le righe lunghe occupano meno posto e il paese si legge meglio.
- **Elenco delle frequenze** (IZ7NLJ): in Impostazioni › Generale scegli carattere e allineamento. La scheda Frequenze ha tre linguette interne e i filtri Banda e Modo, e si legge anche a 1024x768.
- **Vista JTDX** (IZ7NLJ): la barra fra le due finestre delle decodifiche si può tirare più a destra.

## Radio e SDR

- **Clic sul modo** (IK0NHT, Pierluigi): riporta la radio nel modo dati se un altro programma l'ha lasciata in LSB o CW.
- **IC-7610 come SDR** (IK0XBX): una voce sola, «IC-7610 (automatico)», che cerca da sola la strada giusta.
- **KiwiSDR e SDR in rete:** si incolla l'indirizzo della pagina web; ci sono gli ultimi usati e i preferiti.
- **MAP65 e QMAP con più ricevitori:** RTL-SDR, Airspy, HackRF, SoapySDR e HPSDR, anche con due antenne. Linrad funziona come prima. Seguono la radio anche con l'SDR sulla sua uscita IF.
- **Banda larga a linguette** (IK0NHT): HF e 50 MHz, VHF con transverter, MAP65 e QMAP, ognuna con i suoi canali.
- **MSKMAP, sperimentale:** un programma a parte che decodifica MSK144 su tutta la larghezza dell'SDR. Con un doppio clic su una stazione NBMODES ci va, col nominativo già scritto; la TX la accendi tu.
- **Profili** (DK5EW): nominativo e locatore sono già scritti, e c'è un pulsante per il profilo di un'altra radio. **Trasforma in profilo per una radio…** dà radio e audio propri a un profilo che cambiava solo il nominativo.

## Rete e log

- **LiveCQ di N6NU:** puoi mandare le tue decodifiche e leggere quelle degli altri. Spento di serie.
- **DX cluster** (IC8FAX): carattere a scelta, impostazioni nella stessa finestra, spot automatico di ogni QSO (spento di serie).
- **LoTW** (DD0VF, Steffen): data finale a scelta, e le opzioni si aprono anche dai Filtri.
- **QRZ e Club Log** (IU8MHG, Gianni): gli spazi copiati con la chiave si tolgono da soli, e la chiave si può riscrivere dal menu.
- **Importa QSO da Log4OM e CQRLOG:** frequenza, giorno e ora giusti. Chi aveva già importato da CQRLOG o da un altro log SQLite tolga quei QSO prima di reimportare, altrimenti li trova doppi.
- **Stato USA più giusto:** se il quadrato è a cavallo di più stati si guarda il locatore di CALL3, e lo stato va anche nel log. **Completa gli stati USA mancanti…**, nel menu della finestra Log, sistema i QSO vecchi: prima mostra i numeri e chiede.
- **WAV salvati** anche per **1 giorno** solo: File › Salva › Conserva i WAV salvati.

## Più leggero

- Il salvataggio di CALL3.TXT ogni ora passa da circa 3,5 a 0,3 secondi. La scheda dei comandi non si rimisura più a ogni inizio e fine TX. Fuori da FT8 e FT4 si liberano circa 50 MB.

Queste funzioni sono provate al PC, non ancora in aria. Se le usi, dicci com'è andata.

# Novità della 1.13.0

La 1.13.0 fa partire subito il tuo clic in FT8 anche a periodo iniziato, riporta i profili con radio, audio e tutte le
impostazioni, lascia scegliere dove va il log della Multi Answer, legge il log di un altro programma per il «già
lavorato», regge meglio radio e schede audio che non rispondono, corregge Q65, JT65 e IC-7610 e mette le impostazioni
di NBMODES nelle linguette di WSJT-X. Le scelte nuove (log della Multi Answer, ADIF di un altro programma, pillole
nuove dei filtri, FTOL multiplo del Q65) sono spente di serie. Senza toccare niente cambiano invece la pulizia dei WAV
salvati, la disposizione della vista normale sugli schermi piccoli, **AP storico** che si riaccende una volta per
tutti, la scelta automatica dei motori della fase tardiva e, con i Filtri accesi, qualche stazione in più che si
vede (vedi sotto).

## Come passare alla 1.13.0 (da leggere prima)

- **Chi ha la 1.11.0 o la 1.12.0** per Windows (64 o 32 bit) riceve l'aggiornamento da solo: NBMODES chiede
  **«Installo ora?»**, mai durante la trasmissione.
- **Se la domanda non compare** (con queste due versioni può arrivare il giorno dopo): **☰ › Aiuto › Aggiornamenti
  automatici…** › **Controlla ora**.
- **Linux e Mac**: scarica a mano il pacchetto nuovo dalla pagina delle release di NBMODES-IC8TEM su GitHub.
- Chi passa dalla 1.11.0 trova anche le novità della 1.12.0: leggi anche il capitolo **Novità della 1.12.0**.

## Attenzione: i WAV salvati ora si conservano 7 giorni

Il manuale diceva già 7 giorni, ma per un difetto chi non aveva mai scelto nel menu teneva i WAV per sempre (voce 514,
IW2DNI).

- La pulizia parte **dal giorno dopo l'aggiornamento**.
- **Per tenerli tutti** scegli subito **☰ › File › Salva › Conserva i WAV salvati › Per sempre**, e lascia spenta
  **Rimuovi i file salvati dopo 30 giorni** (spenta di serie). Nello stesso menu ci sono anche 3, 7, 14 e 30 giorni.
- Chi aveva già scelto in quel menu tiene la sua scelta.
- Si cancellano solo i file salvati da NBMODES, riconosciuti dal nome: gli altri file della cartella restano dove sono.
- Come prima, se sul disco restano meno di 500 MB liberi i WAV salvati più vecchi di un giorno si cancellano comunque.

Vedi «File salvati e pulizia della cartella» nel capitolo **Strumenti di controllo**.

## Impostazioni riordinate

Le impostazioni di NBMODES che stavano in un menu, in una finestrella, nella linguetta Varie o solo nel file `.ini` ora
stanno nelle linguette di WSJT-X, accanto a quelle dello stesso argomento (voce 526, IC8TEM):

- **Radio › Dati del RIG**: ALC e potenza.
- **Radio › Metodo PTT**: blocco della TX fra istanze.
- **Radio › Controllo CAT**: **AGC spento via CAT nei modi MS**.
- **Generale**: riquadro **Comportamento** e riquadro nuovo **Fine del QSO (FT8, FT4, FT2)**.
- **Generale › Grafica**: il tema. Per chi vede poco, o col sole sullo schermo, ci sono **Alto contrasto nero** (comandi
  accesi gialli) e **Alto contrasto bianco** (blu scuro): i comandi spenti hanno il bordo tratteggiato e il testo delle
  righe si legge sempre, anche coi colori scelti da te. I due temi sono anche in *Vista › Aspetto › Tema*.
- **Frequenze**: **Limiti TX per banda**.
- **Segnalazione**: UDP in più e server per gli altri programmi.
- **Avanzate**: invio a QRZ e Club Log, orologio, motori della fase tardiva.
- **Registro e LoTW**: TQSL.
- **Audio**: livello di ricezione.
- **Varie › Rotore**.
- **Rotore in un posto solo** (voce 679, IC8TEM): le voci del rotore nei menu e nella finestra Stazione aprono **Impostazioni ›
  Varie › Rotore**, dove ci sono anche HOT A e HOT B. In **Radio › Controllo CAT** c'è la casella **AGC spento via CAT nei
  modi MS**, spenta di serie: prima si accendeva solo dal promemoria e non si poteva più spegnere.

La linguetta **Avvisi sonori** non c'è più (voce 597): prometteva suoni che NBMODES non fa. Le scelte salvate restano nel
file delle impostazioni, senza effetto.

Le voci di menu restano e sono la stessa scelta della linguetta. Un **OK** senza cambiare niente non scrive niente.
Vedi «Le schede in breve» nel capitolo **Impostazioni**.

## Profili con radio, audio e tutte le impostazioni

Accanto ai profili che cambiano solo nominativo e locatore tornano quelli che cambiano **tutto**, come le configurazioni
di WSJT-X (voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB).

- **Un menu solo, due gruppi**: «Nominativo e locatore» e «Radio, audio e impostazioni». È lo stesso nella pillola del
  profilo, nel pulsante «▾», nella tendina e in **☰ › Profili**, in ogni vista.
- **Un clic cambia radio, audio e impostazioni**: la finestra si chiude e si riapre in qualche secondo, con l'avviso
  «Cambio profilo in corso». Le decodifiche a video restano. Mai durante una trasmissione o un QSO.
- **Nuovo, rinomina, elimina…** apre una finestra sola. Un profilo nuovo è una copia di quello in uso.
- **Chi aveva già più configurazioni** le ritrova tutte lì, col loro nome.
- **Un collegamento sul desktop per ogni profilo**, con `--config="NOME"`, anche insieme a `--rig-name`.
- L'elenco dei profili di «Nominativo e locatore» ora è uno solo per tutti.

Vedi «Profili completi: radio, audio e impostazioni» nel capitolo **Installazione e primo avvio**.

## Cambio di stazione al volo in FT8

- **Il tuo clic va in aria subito** (voce 555, IU1DOF): in FT8 doppio clic, Tx1–Tx6 o Abilita TX fanno partire la TX a
  qualunque secondo, senza più il limite dei 4,5 secondi. A TX ferma si parte fino a circa 11 secondi dall'inizio del
  periodo; prima, nei registri, 145 clic su 857 venivano rimandati di un periodo.
- **Se stai già trasmettendo**, in FT8 e in FT4 il cambio di stazione o di messaggio va in aria subito: lo vedi nella
  casella gialla e in una riga gialla di Frequenza RX.
- Fino a circa 5 secondi di solito il messaggio si decodifica ancora; dopo no, e il messaggio intero si ripete al
  periodo dopo.
- Le partenze automatiche in FT8 restano entro 4,5 secondi; in FT4 la TX parte sempre entro 1,8 secondi.
- Un RR73 o un 73 messo in aria a periodo iniziato, ma ancora decodificabile, va nel log a fine trasmissione. Se lo
  interrompi conta la conferma del DX, anche se arriva nei 10 minuti dopo.
- **Niente TX a vuoto dopo l'ultima ripetizione** (voce 520, IW2DNI): finite le ripetizioni senza risposta (4 di
  serie) la radio andava in trasmissione ancora una volta, per un attimo, e in ALL.TXT restava una riga mai trasmessa.
  Ora si ferma prima. Le chiamate fatte mentre il DX lavora un'altra stazione non si contano.

Vedi «Quando parte la trasmissione» nel capitolo **Fare un QSO**.

## Multi Answer: il log lo scegli tu

In **Accessori › FT8/FT4 › Opzioni Multi Answer…** ci sono due scelte nuove (voce 553, DK5EW):

- **Registra in automatico i QSO della Multi Answer, senza la finestra Log QSO**, spenta di serie.
- **Log della Multi Answer**: unito al log di sempre (di serie) o in un file ADIF a parte, uno per sessione. Il file a
  parte non va nel log di sempre, in UDP, N1MM, Club Log, QRZ, Cloudlog o eQSL, ma conta come lavorato anche dopo un
  riavvio, nell'estratto della FT8 Activity e nelle scelte «lavorate oggi» e «lavorate ieri». Quando spegni la Multi
  Answer una finestra dice quanti QSO ci sono e dov'è il file, con **Apri cartella**. Se il file non si può scrivere,
  il QSO va nel log di sempre.

In più, per tutti i QSO: **Registra la frequenza del dial (senza audio)** (*Impostazioni › Segnalazione*, riquadro
Registrazione), spenta di serie: nel log va 144,174 MHz invece di 144,1762.

Vedi «Le opzioni» nel capitolo **Multi Answer** e «Opzioni del QSO registrato» nel capitolo **Log e servizi in rete**.

## Multi Answer: comandi tu quando clicchi

Con la **Multi Answer** accesa la stazione che clicchi tu ha la precedenza (voci 693, 694 e 695, IU1DOF):

- **Con la TX ferma** la prima trasmissione va subito a lei. Prima partiva un CQ.
- **Se la Multi Answer sta chiamando uno che non ha mai risposto**, passa subito alla stazione cliccata. Un QSO già
  avviato si finisce prima.
- **Valgono le tue Ripetizioni senza risposta** (*Impostazioni › Generale*), non le 3 o 4 prove della Multi Answer. Alla
  fine la TX si ferma; torna al CQ solo se hai acceso **poi CQ**.

Per chi ti chiama non cambia niente. Inoltre, se cancelli il DX dopo la sua conferma, il QSO si registra e la Multi Answer
non riaccende più la TX da sola (voce 697).

## Nessun QSO perso o doppio

- **Alla chiusura** (voce 585): prima di chiudersi NBMODES registra i QSO finiti che aspettano ancora: quelli in coda,
  quelli confermati dal corrispondente mentre il tuo ultimo messaggio era in aria e quello della finestra **Log QSO**
  rimasta aperta (se non lo vuoi nel log, premi **Annulla** in quella finestra prima di chiudere).
- **Spegnimento di Windows** (voce 585): se spegni il PC con NBMODES aperto, la domanda «Vuoi chiudere?» non compare:
  NBMODES registra i QSO, salva le impostazioni e si chiude.
- **Dopo un riavvio** (voce 512, IC8TEM): NBMODES rilegge dal log i QSO degli ultimi 10 minuti, così la stessa
  stazione sulla stessa banda e nello stesso modo non si registra due volte, nemmeno con la Multi Answer.
- **Mentre importi un log** (voce 517, IW2DNI): l'importazione lavora in sottofondo, la finestra non si ferma più e un
  QSO registrato nel frattempo resta nel log. Con un QSO in corso o **Abilita TX** acceso NBMODES chiede prima.
- **Se cambi stazione o banda prima del tuo 73** (voci 587 e 621): il QSO già confermato dal corrispondente va nel log
  lo stesso, con la sua banda e i suoi rapporti.

## Il «già lavorato» anche dal log di un altro programma

NBMODES può leggere l'ADIF di WSJT-X, JTDX, MSHV o del tuo log di stazione per sapere chi hai già lavorato (voce 560,
IW1DQS). Di serie è spento, e quando lo accendi lo legge soltanto. Dalla 1.17.0 può anche aggiungerci i tuoi QSO nuovi, se lo
chiedi tu (voce 805, IZ8ESX).

- Si accende in *Impostazioni › Registro e LoTW*, **Usa anche l'ADIF di un altro programma**, oppure da
  **☰ › File › Log › ADIF di un altro programma…**, che propone i log di WSJT-X, JTDX e MSHV trovati sul PC.
- I QSO nuovi vanno nel log di NBMODES, e anche nell'altro file solo con **Aggiungi anche lì i miei QSO nuovi**. Quelli
  dell'altro file non vanno mai ai servizi in rete. Lo stesso QSO nei due file conta una volta sola.
- Un QSO aggiunto dall'altro programma si vede in pochi secondi; prima si rileggeva tutto il file ogni volta (42-44
  secondi con 100.000 QSO su un PC occupato).
- Chi parte con il log vuoto riceve la domanda una volta sola: usarlo, importarlo o no.

Vedi «Registro e LoTW» nel capitolo **Impostazioni**.

## Viste e finestra

- **Più spazio alle decodifiche** (voce 554, IW1ACL), soprattutto su Linux e Mac: la riga «Banda» sparisce quando i
  pulsanti delle bande sono spenti, caratteri e margini sono compatti come su Windows, le righe di comandi mezze vuote
  si uniscono, Nominativo e Locatore non si schiacciano più.
- **Vista normale su Windows** (voce 554): a 1366×768 Frequenza RX passa da 6 a 8 righe; a 1024×768 Attività di banda
  passa da 11 a 36 righe e Frequenza RX da 11 a 6. Chi preferisce com'era sceglie **☰ › Vista › Disposizione
  finestra › Classica**.
- **Vista 1024** (voce 562, IK5AEQ): in Frequenza RX il rapporto si legge intero. F Tol, T/R, Rapporto, Tx/Rx Hz e CQ
  selettivo si cambiano da **Altro… › Comandi del modo**, o con un clic su «⚠ Attivi e non visibili qui». In MSK144
  l'orologio non copre più la frequenza.
- **Vista compatta con la finestra bassa** (voce 583, IC8TEM): pulsanti e caselle non si schiacciano più. Se lo spazio
  non basta si nascondono le cose meno usate, mai i comandi TX.
- **Monitor largo sul Mac** (voce 548, IK0LYL): Attività di banda non resta più schiacciata a sinistra; spingendo il
  separatore contro il limite si allarga. **☰ › Vista › Disposizione finestra › Automatica** toglie la larghezza scelta
  così.
- **Titolo di Frequenza RX** (voce 573, IK0NHT): all'avvio poteva dire una frequenza (1665 Hz) mentre righe e decoder
  lavoravano su un'altra (1500 Hz). Ora è la stessa.
- **Alt+H ferma la trasmissione** (voce 578, IK0NHT) in ogni lingua, vista e finestra, anche con un menu aperto o mentre
  scrivi in un campo; prima in inglese, tedesco, spagnolo e altre lingue apriva un menu. Fanno eccezione solo le finestre
  di Windows per scegliere un file o una cartella e una finestra che blocca il programma e usa la H per sé, come *Impostazioni › Radio*.
  Nessun menu prende più la lettera di un comando: in italiano Alt+S è il pulsante Stop, Strumenti e Aiuto si aprono da ☰.
- **Pulsanti con la stessa lettera** (voce 620): in tedesco, greco, polacco, danese, svedese e portoghese del Brasile due
  pulsanti della finestra principale avevano la stessa lettera Alt e non ne scattava nessuno. In ceco e in indonesiano
  uno aveva la H, che ferma la trasmissione. Ora ognuno ha la sua.
- **Testi che restavano in inglese** (voce 672): in 22 lingue 67 testi già tradotti, 8 in italiano, uscivano in
  inglese. Ora si vedono nella tua lingua.
- **Una banda spenta sparisce davvero, QO-100 compresa** (voce 656, CE3SX): in *Vista › Pulsanti dei modi e delle bande…*
  la pillola appena spenta restava blu, come se fosse ancora accesa, e il pulsante QO-100 restava sullo schermo anche
  senza la spunta. Ora QO-100 si accende e si spegne come ogni altra banda, in tutte le viste. Se **Usa QO-100** è spento
  il pulsante QO-100 non c'è più: per averlo lo stesso, accendi la sua pillola.
- **Tx1 saltato resta saltato** (voce 658, CE3SX), come **SkipTx1** di JTDX: col doppio clic su **Tx1** il QSO parte dal
  rapporto, ma Tx1 poteva tornare da solo (con la Multi Answer, uscendo da Hound, cambiando contest o nominativo) e coi temi
  di NBMODES non si vedeva se era saltato. Ora la scelta resta anche dopo **Esc** e al riavvio, finché non la togli tu, e si
  vede in ogni vista: la scritta «Tx1» è barrata. La trovi anche in **☰ › Automatismi › Salta Tx1: i QSO partono dal rapporto**.
- **Pulsante «Pulisci DX» in tutte le viste** (voce 655, CE3SX): c'era solo nella vista JTDX. Sta accanto a nominativo e
  locatore del DX e svuota nominativo, locatore e rapporti; dove manca il posto diventa «× DX» o «×», col nome nel fumetto.
  **F4** e il clic destro su **Nominativo DX** fanno lo stesso. Se stai trasmettendo, il messaggio in aria finisce.
- **GitHub e ♥ Ko-fi** (IC8TEM, dalla 1.14.0): accanto al titolo di **Attività di banda**, in ogni vista, e nel menu **Aiuto**. Aprono nel browser la pagina del programma e quella per offrire un caffè.
- **Più decodifiche sugli schermi piccoli** (voce 740, IC8TEM, dalla 1.14.0): vedi «Più decodifiche sugli schermi piccoli».
- **Più comandi nelle viste compatta, 1024 e JTDX** (voce 741, IC8TEM), senza passare dalla vista normale:
  - **Vista JTDX**: **Ignora** accanto a **Stop**; **Vol RX** e **AGC** in verticale accanto a **Vol TX**; in MSK144 **F Tol**,
    **T/R** e **Sh** a destra di azimut e distanza, e **RX: entrambi / 1° / 2°** sotto i pulsanti; **◀▶** (TX nel buco libero)
    accanto a ▲ ▼. In basso, un clic sul **nome del modo** apre l'elenco dei modi e un clic su **WD:6m** cambia i minuti del
    watchdog (spento si legge **WD:spento**). Il tasto destro su **AutoTX** sceglie a chi rispondere dopo il tuo CQ.
  - **Viste compatta e 1024**, nel riquadro **Comandi**: **◀▶** accanto a **Tx ← Rx**, **Sh** nella riga di Tx CQ (MSK144),
    **Ricerca** e **Aggiungi** accanto a **Stop** e **Ignora**; nella 1024 anche **Vol RX**.
  - In tutte le viste il **tasto destro sul pulsante della Caccia** (nella JTDX **Ricercati**) apre le sue opzioni.
- **Linee e ora della cascata, a scelta** (voce 657, CE3SX): le linee verde (RX) e rossa (TX) possono correre lungo tutta la
  cascata, come prima, oppure stare **solo in alto**; l'ora può andare **a destra**. Si sceglie nella finestra **Spettro** col
  pulsante **Linee e ora** e, da ogni vista, in **☰ › Vista › Linee e ora del waterfall**. Nello stesso elenco puoi portare
  **in alto** la scala delle frequenze coi segni RX e TX (voce 848, IC8AIK).
- **Pulsante AP nel blocco di ascolto** (voce 567, IK0NHT), in tutte le viste: accende e spegne **Abilita AP** con un
  clic. È grigio dove il decoder decide da solo, e il fumetto dice se lì l'AP è sempre acceso o sempre spento. Con il tasto
  destro si apre il menu **AP e media di più periodi**, con i parametri AP. La stessa scelta ora si chiama allo stesso modo
  nei menu, nella scheda e nelle Impostazioni (vedi «Il blocco di ascolto»).
- **Voci del menu in orizzontale** (voce 568, IK0NHT), spente di serie: **☰ › Vista › Voci del menu in orizzontale (se c'è
  posto)** mette Automatismi, File, Vista, Decodifica e le altre anche accanto a **☰ Menu**, nelle viste normale e JTDX.
- **Gli avvisi brevi ora si vedono** (voce 581, dai registri di IK0NHT). «QSO con … registrato», i rifiuti di Abilita TX e
  gli errori finivano in una barra nascosta in tutte le viste tranne la JTDX. Ora coprono per qualche secondo una scritta
  che c'è già, senza spostare niente; rifiuti ed errori in rosso, nessun suono. **☰ › Aiuto › Ultimi avvisi** mostra gli
  ultimi 20.
- **Manuale con F1** (voce 708, IC8TEM): il manuale si apre in una finestra di NBMODES, con la riga per cercare nel testo. È
  completo come il PDF.
- **Vista 1024 all'avvio** (voce 714): la 1.12.0 poteva chiudersi da sola partendo in questa vista. Corretto.
- **Larghezza di Attività di banda** (voce 678): resta quella scelta da te anche partendo dalla vista MSHV, JTDX o compatta.
- **Temi scuri** (voce 715): si leggono i collegamenti e la scala del misuratore.
- **Tema Notte** (voce 720): cambiando modo, le righe già scritte in Attività di banda restano leggibili.
- **Vista JTDX** (voce 719): si leggono i messaggi della barra in basso, che erano neri su blu scuro.
- **Finestra Log QSO** (voce 718): il pulsante **Aggiungi** dei commenti non è più tagliato.

Vedi «Disposizione della vista normale e schermi piccoli» e «Pillole dei modi e delle bande» nel capitolo **La finestra
principale** e il capitolo **Scorciatoie utili**.

## Filtri

- **Pillola nuova «anche Frequenza RX»** nella finestra Filtri, riquadro «Si applica a», spenta di serie (voce 561,
  IK0NHT): le righe nascoste in Attività di banda spariscono anche da Frequenza RX. Restano le righe per te, quelle del
  DX in corso e il testo libero durante un QSO.
- **La pillola «Wait and Pounce» ora funziona** (voce 576, IK0NHT): accesa, il W&P, il Best S+P e la Caccia W&P+ non
  chiamano le stazioni nascoste. «solo per W&P e CQ: il primo (si vede tutto)» vale anche per paesi, quadrati,
  continenti e righe tardive. Chi ti chiama si vede anche con il W&P armato.
  Chi non tocca le pillole ha le stesse chiamate di prima.
- **«passa sempre» vince anche su paesi, quadrati, continenti e «solo nuovi»** (voce 599, trovata in revisione), anche
  negli spot del cluster. Prima una stazione scritta lì restava nascosta da quelle scelte.
- **Con le parole chiave chi ti chiama si vede sempre** (voce 616, trovata in revisione). **nascondi** e **mostra solo**
  buttavano via anche le righe per te, quelle del DX in corso e il suo «TNX 73 GL», pure per l'auto-sequenza e la Multi
  Answer. Ora le righe per te si vedono sempre, di solito in Frequenza RX, e quelle del DX in corso arrivano sempre
  all'auto-sequenza. In Q65 con **Abilita Media** accesa, quando chiami CQ, NBMODES non risponde più da solo a chi i
  filtri nascondono o ignorano; chi ti ripete il rapporto a fine QSO ha sempre risposta.
- **«guarda solo il nominativo di chi chiama» legge il nominativo giusto** (voce 617, trovata in revisione). In «CQ POTA» o
  «CQ TEST» guardava la sigla, e nei CQ in Q65 e FST4 da 60 secondi in su il locatore.
- **Con i continenti scelti si vede anche chi non ha un paese noto** (voce 600, trovata in revisione): `/MM`, `/AM` e
  prefissi nuovi. Se non li vuoi, accendi **DXCC sconosciuti** in **Nascondi messaggi**: con **Filtri accesi** toglie
  anche i loro spot dal cluster.
- **La finestra Filtri sta sempre nello schermo** (voce 561, IK0NHT): sugli schermi alti 768 o 800 punti e a 1600×900
  **Annulla** e **OK** finivano sotto la barra delle applicazioni. Ora restano in vista e il resto si scorre con la
  rotella. Le pillole non si tagliano più in nessuna lingua.
- **La striscia «chi mi chiama» resta davvero 4 periodi** (voce 618, trovata in revisione). Con i filtri che nascondono
  molte righe spariva prima, a volte subito. Con **Riga vuota tra i periodi di decodifica** spenta non spariva più, e
  **Nuovo periodo in alto** non funzionava.
- **Con Bypass si vedono anche le decodifiche a priori trattenute** (voce 646), in grigio con la marca **[BYP]**: sono
  solo da leggere. Quando arriva la conferma resta solo la riga confermata, e nessuna toglie più dalla lista una riga
  buona della stessa stazione. Nel pannello **Altro…** la riga **Trattieni le AP deboli non confermate** si può usare
  anche in Q65, JT65 e FST4, e la soglia va da −30 a +30 dB. Vedi «Decodifiche a priori».
- **Quadrati di 6 caratteri nei Filtri** (voce 644): «KN05AB» in **mostra solo** toglieva tutte le righe con un locatore,
  anche quelle di KN05. Ora vale per tutto KN05.
- **Territori e DXCC** (voce 685): nei **Territori** vale anche il nome intero del paese, con maiuscole o minuscole («united
  states»). Negli elenchi **DXCC** si possono scrivere nomi di più parole: «EU Russia» prima prendeva la Bielorussia.
- **Le parole chiave non cambiano più la scelta del W&P** (voce 684): prima, con Bypass, azzeravano i punteggi delle stazioni
  già trovate.
- **JTAlert e GridTracker** (voce 682): se chiedono di rimandare tutte le decodifiche, le ricevono anche quando l'ultima riga
  era nascosta.

Vedi «Filtri» nel capitolo **Colori, notifiche e filtri**.

## Decodifica

- **Fase tardiva più leggera** (voce 516, IW2DNI): nella 1.13.0 uno dei suoi motori partiva solo quando
  serviva. Dalla 1.14 quel motore non c'è più. Vedi «FT8 e FT4 in tre tempi».
- **La fase tardiva non butta più via i CQ direzionali** (voce 642, IK0NHT): «CQ DX», «CQ POTA» e simili si scartavano
  come messaggi sbagliati. Lo stesso per le righe doppie delle DXpedition («SP2LQR RR73; SP9IML <EA8ABC> -06») e per gli
  scambi dei contest (voce 643). Nei suoi registri le righe perse così erano 43 in tre giorni. I nominativi devono essere
  noti come prima. La Multi Answer ora legge bene le righe doppie: prima poteva mettere in coda la parola «RR73;». E se la
  DXpedition ha un nominativo speciale (EM35UARL, VP2V/WE9G) la sequenza segue anche il rapporto per te scritto in una riga
  doppia. Vedi «FT8 e FT4 in tre tempi».
- **Il rapporto ricevuto nel log è quello giusto** (voce 643, trovata in revisione). Se la fase tardiva leggeva una riga
  del tuo DX per un'altra stazione («R6NA A33AA +12»), nel log finiva il rapporto dell'altro; lo stesso con un doppio clic
  su una riga così. Nei registri di IC8TEM è successo in 3 QSO su 283 ricontrollati.
- **Motore sensibile** (voci 575 e 582): un 73, RR73 o RRR dubbio («?») di un'altra stazione non chiude più il tuo QSO;
  lo chiude solo se viene dal tuo DX ed è per te. Il doppio clic su una riga col «?» ora vale come su una riga sicura
  (prima non faceva niente, nemmeno su un CQ); le scelte automatiche continuano a scartarla. Vedi «Motore sensibile
  (FT4)».
- **AP storico** (voce 577): la casella del menu Decodifica ora funziona. Fino alla 1.12.0 spegnerla non cambiava
  niente: per questo all'aggiornamento si riaccende una volta per tutti, poi resta come la lasci. Spenta fa perdere
  circa il 6% delle righe FT8 e non fa risparmiare CPU.
- **Orologio che torna indietro** (voce 580, IK0NHT): se l'orologio del PC torna indietro di pochi millisecondi, per
  esempio per un programma che corregge l'ora, il periodo in corso non si perde più (8 periodi persi nei suoi
  registri). Vedi «Orologio e periodo».
- **Orologio avanti** (voce 590): quando NBMODES corregge da solo un orologio del PC avanti, le righe della fase
  tardiva portano ora l'ora giusta. Prima la TX poteva fermarsi a metà e la Multi Answer perdeva qualche risposta.
- **Multi Answer, risposta un giro prima** (voce 611): chi ti chiama e viene trovato dalla fase tardiva prima della
  fine del suo periodo, in FT4 quasi sempre, riceve subito la risposta.
- **Frequenze FT2 nell'ascolto a banda larga** (voce 547, IC8TEM): nella tendina **FT2** ci sono le frequenze di
  chiamata da 1,843 a 1296,177 MHz; si sceglie la banda, **Aggiungi**, poi **Applica**. Vedi «Ascolto a banda larga
  HF».
- **Hound** (voce 683): se l'RR73 della Fox lo legge solo la fase tardiva, la TX si ferma e il QSO va nel log. Un rapporto
  letto tardi fa partire Tx3. Con **Abilita TX** spento la riga si vede soltanto.

Descrizione completa nel capitolo **Decodifica**.

## Radio e audio

- **Radio spenta all'avvio** (voce 572, IK0NHT): se la radio non risponde, dopo qualche secondo il Monitor si accende da
  solo e cascata e decodifiche funzionano. Non succede con «Monitor spento all'avvio», con l'audio via TCI, in Echo e in
  FreqCal, o dopo un clic su Monitor o Stop. Una TX rifiutata dice «radio non collegata» nel riquadro rosso.
- **Radio in USB con DATA nelle Impostazioni** (voce 510, IC8TEM): con **Abilita TX** acceso NBMODES rimette la radio
  in DATA, al massimo due volte in 10 minuti. Prima fermava la TX e basta.
- **Radio fuori da tutte le bande** (voce 511, IC8TEM): dopo 10 secondi si fermano la TX, la Multi Answer e la Caccia
  W&P+. Prima NBMODES continuava a chiamare.
- **Scheda audio che riparte** (voce 571, IK0NHT): dopo un errore la scheda audio riparte da sola anche su Windows e
  Linux; prima il riavvio automatico non partiva mai (nel suo registro 140 periodi persi di fila, 35 minuti). La scheda
  si cerca per nome: se non c'è non si apre niente al suo posto. Il riquadro rosso compare una volta per guasto.
- **Scheda audio dentro la radio** (voci 593, 608 e 610): se la radio (per esempio IC-7300, FT-991A o FTDX10) è spenta
  quando apri NBMODES, l'audio parte da solo quando la accendi, senza passare dalle Impostazioni. Se manca la scheda
  di trasmissione la TX si ferma con un errore: NBMODES non ne usa mai un'altra.
- **Audio dalla rete e SDR** (voci 606, 607, 609 e 630): una scheda USB che manca non spegne più la ricezione dalla
  rete (Icom LAN), il secondo canale, l'ascolto a banda larga e l'uscita I/Q per MAP65 e QMAP.
- **La sorgente SDR non cambia più da sola** (voce 705): con **SpyServer** o **KiwiSDR** ogni **OK** delle Impostazioni,
  anche senza toccare niente, la cambiava in **SDRplay**, e un offset del transverter a 0 diventava 9750 MHz. Ora la
  linguetta **QO-100** conosce tutte le sorgenti e salva solo quello che cambi tu. Se ti è successo, scegli di nuovo la
  tua sorgente e controlla l'offset in **File › Sorgente SDR in ricezione…**.
- **Audio muto** (voce 574, IK0NHT): se l'audio arriva ma è tutto muto, dopo un periodo intero di ascolto (almeno 20
  secondi) compare il riquadro rosso «Audio di ricezione muto» e la spia dell'audio scrive «muto: radio spenta,
  ingresso sbagliato o silenziato?». Al primo suono il riquadro va via da solo. La TX non si ferma. Vale per scheda
  audio, TCI e SDR.
- **Un avviso alla volta** (voci 594 e 874): se non vanno più cose insieme, il riquadro rosso parte dalla più importante e
  dalla 1.19.0 le mostra a turno, 8 secondi ciascuna, con «1 di 2» accanto all'ora. Col mouse sopra il turno si ferma. Un avviso chiuso a mano non torna prima di un minuto.
- **Niente segnalazioni sbagliate** (voce 579, IK0NHT): finché la radio non ha dato la sua frequenza non parte niente
  verso PSK Reporter e WSPRnet, e nessuno stato della radio verso Wavelog. Nel registro di IK0NHT erano partite 169
  segnalazioni con la radio mai collegata. La stessa regola vale nella copia in solo ascolto e con il TCI caduto; per
  la banda larga con l'I/Q dell'IC-7610 si aspetta che la radio risponda da 30 secondi (voce 596). Lo spot a mano
  resta possibile, con un avviso.
- **TCI, radio rimasta in trasmissione** (voce 509, IC8TEM): se la radio trasmette ma NBMODES non glielo ha chiesto,
  dopo 10 secondi compare il riquadro rosso e dopo 20 NBMODES la ferma. Vale anche se a trasmettere è un altro
  programma sullo stesso ricevitore.
- **TCI, split e messaggi** (voci 515 e 521, IW2DNI): con un SunSDR e lo split «Rig» il cambio di banda non dà più
  «Errore di controllo rig». Se il server TCI chiude il collegamento o il programma SDR è fermo, il riquadro rosso
  dice che cosa guardare.
- **IC-9700, IC-9100 e IC-910H, cambio di banda** (voce 712, IC8TEM): col **CAT nativo** e con **Icom LAN**, se la banda
  scelta era già sull'altro ricevitore la radio la rifiutava e il CAT dava errore. Ora NBMODES scambia Main e Sub e
  riprova. Esempio: Main su 144,174 e Sub in FM su 433,500; un clic su 70 cm porta il Main su 432,174, sempre in USB-D,
  e i 2 m passano sul Sub. Per ora provato solo con radio finte.
- **Test CAT** (voce 556, IZ1KGY): se dura più di un secondo, sotto il pulsante si legge a che punto è e alla fine
  quanto è durato; il registro dice il tempo di ogni passaggio. Nessuna attesa è stata accorciata: NBMODES manda alla
  radio gli stessi comandi di WSJT-X.
- **All'avvio la radio resta sull'ultima frequenza** (voce 710), se l'hai chiesto con la casella apposita delle Impostazioni e
  il modo è quello dell'ultima volta. Prima tornava su quella standard, per esempio da 14,0755 a 14,074 MHz.
- **SDR e audio della radio** (voce 707): aprire o chiudere un ricevitore SDR non ferma più l'audio della radio.

Vedi «Audio assente: nessuna decodifica» nel capitolo **Problemi frequenti** e «Scegliere la radio, passo per passo» nel
capitolo **Impostazioni**.

## QO-100: una banda come le altre, in full duplex

Basta un clic sulla pillola **QO-100** (voce 659, IC8TEM): coppia di frequenze, salita sulla radio e ricezione dall'SDR
o dalla radio si mettono a posto da sole. Cambiando banda torna tutto com'era.

- **Full duplex da solo**: in FT8 e FT4 la cascata, la ricezione e le decodifiche continuano mentre trasmetti. Sulle
  altre bande vale sempre la tua scelta in **Decodifica › Modalità Full Duplex**, che non viene toccata.
- **La tua eco** dal satellite si vede in Attività di banda con la scritta «mia eco +12 Hz»: quanto torna spostata. Non
  fa partire risposte, Multi Answer, log o spot.
- **Le altre stazioni** ricevute mentre trasmetti si vedono e vanno a PSK Reporter. Le chiamate automatiche guardano solo
  i periodi in cui ascolti.
- **SDR sull'LNB**: quando torni in HF o in VHF riceve di nuovo la radio, senza spegnere l'SDR a mano. Con l'SDR che
  riceve **Abilita TX** funziona anche con **Operazione in Split** su «Nessuno».
- **In ogni vista** una riga dice la frequenza di salita: sotto la frequenza nella vista normale, sopra le decodifiche
  nelle altre. Arancione = la trasmissione sarebbe rifiutata; il fumetto dice perché.

Esempi per ogni tipo di stazione in «QO-100 con un clic», nel capitolo **Satelliti e crossband**.

## RS-44: banda nuova in FT4, col Doppler

Un clic sulla pillola **RS-44** (voce 660, IC8TEM) e sei in FT4 sul satellite: discesa 435,612 MHz in USB, salita
145,993 MHz in LSB. Split, modi e Doppler li mette il programma. Cambiando banda torna tutto com'era. Nella vista JTDX,
che non ha le pillole, scegli la riga **(RS-44)** nella tendina delle frequenze; per QO-100 la riga **(QO-100)**.

- **Modo giusto da solo**: in salita LSB-D (il nome cambia con la marca: DATA-L, LSB-DATA, DATA-REV) se la radio ce l'ha,
  altrimenti LSB. IC-9700, IC-9100, IC-910H e FT-847 vanno nella loro modalità satellite: ricevono anche mentre trasmetti.
- **Doppler automatico** in ricezione e in trasmissione, con una radio sola o con radio più SDR. La frequenza che leggi e
  quella del log restano quelle del satellite. Mentre ricevi o trasmetti la radio non riceve comandi.
- **Dati orbitali da Internet** (CelesTrak, di riserva AMSAT), al massimo una volta al giorno e solo con RS-44 scelta.
  Senza rete valgono gli ultimi, con scritto quanti giorni hanno. Si possono anche incollare a mano.
- **In ogni vista** una riga con elevazione, azimut, Doppler e fine del passaggio, oppure col prossimo passaggio. Un clic
  sulla riga apre i prossimi sei.
- **Trasmissione sicura**: mai fuori da 145,935-145,995 MHz. Col satellite sotto l'orizzonte CQ, Multi Answer e Caccia si
  fermano; a mano si può trasmettere, con un avviso.
- **Log già compilato** (chiesto da IV3DXW): nella finestra Log QSO trovi già scritti Frequenza TX, Frequenza RX, Modo
  Propagazione, Satellite e Modalità Sat (VU). Vale anche per QO-100 (SX).

Provata finora solo con radio finte. Esempi per ogni tipo di stazione in «RS-44 con un clic», nel capitolo **Satelliti e
crossband**.

## IC-7610

Provato finora solo con una radio finta (voce 557, IK0NHT).

- **I/Q diretto**: il secondo canale e la banda larga non spostano più il centro, quindi non si decodifica più una
  frequenza sbagliata. Con la radio spenta o il cavo staccato c'è un avviso e un nuovo tentativo ogni 5 secondi, anche
  se NBMODES parte prima della radio. Messaggi diversi per radio non vista, driver mancante, porta occupata da HDSDR e
  firmware vecchio.
- **CAT nativo e Icom LAN**: il DATA e il filtro scelti sulla radio restano, e lo split acceso a mano si spegne prima
  della TX.
- **Icom con Main e Sub via Hamlib**: si legge sempre il Main.
- **Linux**: la regola per usare la porta senza essere root si installa con i pacchetti deb e Arch.

Vedi «Sorgenti SDR» nel capitolo **SDR e ascolto a banda larga** e «Icom LAN» nel capitolo **Impostazioni**.

## Q65 e JT65

Dalla 1.15.0 Q65 e JT65 sono sempre abilitati (voci 558, DK5EW, e 774).

- **I dB del Q65 erano sbagliati** (aveva ragione MSHV): errore medio nelle prove da 2,4 a 1,0 dB, con F Tol 1000 da 9,2
  a 1,0. Le righe decodificate non cambiano.
- Le righe JT65 di solo sincronismo («#», «##») non contano più fra le decodifiche né nel DT medio.
- **Doppler**: senza il locatore del DX la TX non si sposta più con un locatore finto, il Tx Shift arriva alla radio, si
  legge la temperatura di rumore scritta da te.
- 60D e 60E restano tali passando dal JT65 al Q65. Clear Avg non si perde più, e cambiando banda le medie del Q65 si
  azzerano.
- In EME il proprio 73 parte una volta sola e poi si torna al CQ. Col TCI a RX e TX separate il periodo T/R è giusto
  subito dopo il cambio di modo.
- **Q65, FTOL multiplo** (voce 564, IC8TEM), scelta nuova spenta di serie: **☰ › Decodifica › Q65, FTOL multiplo
  (finestre strette)**. La banda si divide in tante finestre strette e il decoder cerca in ognuna: si leggono più
  chiamanti deboli insieme, anche accanto a uno forte. Nelle prove simulate a −30 dB, 8 chiamanti in 60A: 67 messaggi
  letti su 128, di solito 38. Le finestre hanno un tempo massimo e non fanno tardare la risposta.
- **Rapporti del QSO di prima** (voce 674): cambiando il DX i rapporti si azzerano, e in JT65 e nel Q65 Pile-up non finiscono
  più nel log del QSO nuovo.
- **Deep search JT65** (voce 676): carica prima i nominativi EME. Prima leggeva solo i primi 10.000 di CALL3.TXT in ordine
  alfabetico. Vale dal primo aggiornamento di CALL3.TXT.
- **Multi Answer nel Q65 Pile-up** (voce 677): dopo il 73 del DX va avanti subito, un periodo senza decodifiche conta come
  prova e l'RRR non si ripete più senza limite.
- **Medie del Q65 e filtri** (voce 686): una stazione esclusa dai filtri non riceve la risposta automatica nemmeno se la trova
  la media.

Vedi «Q65, FTOL multiplo (finestre strette)» e il resto del capitolo **EME**.

## MAP65 e QMAP dal tuo SDR

NBMODES passa l'I/Q del tuo SDR a **MAP65** e **QMAP**, i due programmi di WSJT-X per l'EME a larga banda, senza
bisogno di Linrad (voce 565, IC8TEM). Il ricevitore può essere un SDRplay, uno con la DLL ExtIO, un IC-7610 o una
radio TCI. Si accende da **☰ › Strumenti › MAP65 / QMAP / MSKMAP dall'SDR…**; da spento non consuma niente. Finora è stato provato
senza una radio vera. QMAP adesso è in tutti gli installatori: prima c'era solo in quello per Windows a 64 bit (voce 706).

Vedi «MAP65 / QMAP / MSKMAP dall'SDR» nel capitolo **SDR e ascolto a banda larga**.

## Mac e Linux

- **Chiusura 39 secondi dopo l'avvio** sui Mac Apple Silicon, alla prima fase tardiva: corretta (voce 545, DV6YDG,
  IK0LYL). Su ogni sistema, un server UDP mancante o non raggiungibile ferma solo l'invio; prima poteva chiudere il
  programma senza chiedere.
- **Registro enorme** (voce 549, IK0LYL): un registro dettagliato molto grande non blocca più l'avvio, su nessun sistema
  (con un registro da 39 MB, da 28,2 a 2,6 secondi). Su Mac e Linux i messaggi di dettaglio della radio vanno nel
  registro solo con «CAT della radio in dettaglio», come su Windows. Se NBMODES si chiude di colpo il decoder finisce da
  solo, e un decoder rimasto acceso non impedisce più l'avvio. L'archiviazione del registro non perde e non raddoppia
  più righe (voce 519, IW2DNI).
- **Mac con altri programmi aperti** (voce 551, IK0LYL): dopo lo stop del Mac radio e schede audio si riaprono da sole,
  e una TX che stava per partire si ferma. Una scheda audio USB sparita non spegne più la ricezione e non blocca la
  chiusura.
- **Prima apertura sul Mac** (voce 604, IK0LYL): NBMODES non ha il certificato di Apple e macOS ferma la prima
  apertura di ogni versione scaricata. I passi per autorizzarlo cambiano da macOS 15 in poi: sono nel LEGGIMI dentro
  il .dmg e nel capitolo **Installazione e primo avvio**.
- **Decoder che non parte** (voce 604), su ogni sistema: ora il messaggio si legge. Prima NBMODES si chiudeva senza
  dire perché.
- **Memoria del decoder MSHV** (voce 713, IK0LYL): se il Mac non la concede, NBMODES salta quel periodo invece di chiudersi.

Sul Mac la causa di alcune chiusure improvvise non è ancora certa: chi le vede mandi a IC8TEM il rapporto di macOS. Vedi
«Registro dettagliato» nel capitolo **Strumenti di controllo**.

## Aggiornamenti e stabilità

- **Controllo degli aggiornamenti** (voce 563, IK0NHT) 90 secondi dopo ogni avvio e poi ogni 24 ore; dopo un errore
  riprova dopo un'ora. Prima si faceva solo all'avvio e al massimo una volta al giorno.
- **Riavvio annunciato** (voce 696, IU1DOF): dopo **Installa ora** NBMODES aspetta che per 2 minuti siano fermi, oltre
  alla stazione, anche mouse e tastiera, e avvisa un minuto prima di riavviarsi. Vale dal prossimo aggiornamento.
- **Impostazioni messe da parte** (voce 546, IU1DOF): prima di aggiornare NBMODES mette da parte le impostazioni e, se
  al primo avvio mancano, sono rovinate o senza nominativo, le rimette da solo. Dopo l'aggiornamento non parte mai una
  seconda copia vuota. Vale per gli aggiornamenti che partono dalla 1.13.0, quindi dal prossimo.
- **Chiusura con la fase tardiva in corso** (voce 559, IU1DOF, IK0NHT): il programma poteva cadere e restare aperto a
  metà («NBMODES è già aperto»), anche durante un aggiornamento. Ora i decoder si fermano prima della chiusura.
- **NBMODES chiuso che restava acceso senza finestre** (voce 652): se la scheda audio o l'SDR non rispondono, alla chiusura
  si aspettano 5 secondi e non più all'infinito, e tutta la chiusura ha il limite di un minuto. Se è un driver di Windows a
  tenerlo fermo può restare in Gestione attività, ma NBMODES riparte lo stesso. Il messaggio «è già aperto» dice che cosa
  fare se quella copia è rimasta senza finestre.
- **Trasmissione ferma prima dei messaggi di guasto** (voce 651): con il decoder mancante, la scheda audio o la radio in
  errore la trasmissione poteva continuare dietro il messaggio, che copriva **Ferma TX**. E dopo un guasto o lo standby la
  riaccendi solo tu: prima potevano farlo da sole le funzioni di attesa (Wait), il modo Hound, l'aggancio o JTAlert.
- **Niente trasmissioni a vuoto o inattese** (voce 699): aprire un WAV dal menu File, o premere **Stop**, spegne davvero
  «Abilita TX»; prima si spegneva solo il pulsante e la TX partiva al suo periodo. Se la scheda audio di trasmissione non
  c'è, il PTT non sale più. Se si ferma a trasmissione partita (cavo USB staccato), NBMODES ferma la TX dopo circa 6
  secondi, anche col Tune. Se la radio non risponde più, la TX si ferma e non riparte finché la radio non torna. In tutti
  questi casi la riaccendi tu con **Abilita TX**.
- **Meno finestre davanti a Ferma TX** (voce 698): se un file non si scrive (disco pieno, file aperto in un altro
  programma) o l'elenco LoTW non si scarica, compare un riquadro rosso invece di una finestra, e la trasmissione continua.
  Quasi tutti spariscono da soli quando il file torna a scriversi. Se `wsjtx.log` dà errore il QSO va lo stesso nel log
  ADIF e nei log esterni. Se non si scrive neanche il log ADIF, la riga del QSO resta nel registro verboso. La domanda sui
  certificati di rete non ferma più il programma: quella richiesta non viene fatta e, dopo **Ignora**, passano le prossime.
- **Segnala problema più svelto** (voce 681): la lettura di un registro grande non tiene più ferma la finestra per secondi.
- **Mac e Linux, «Rimuovi file di blocco»** (voce 681): il pulsante non toglie più il blocco a un NBMODES ancora aperto,
  che faceva partire una seconda copia sulle stesse impostazioni e sulla stessa radio. Un messaggio lo dice.
- **Decoder MSHV e lavori in sottofondo** (voce 551): due decoder MSHV insieme non fanno più cadere il programma al
  cambio di modo, e un errore del decoder MSHV fa perdere solo quel periodo. Un errore nei lavori in sottofondo (log,
  WAV, CALL3, locatori…) o un disco pieno non chiudono più NBMODES.
- **Cambio di configurazione** (voci 569 e 570): rispondendo «No» alla domanda di chiusura, la chiusura dopo riapriva il
  programma con l'altra configurazione; con la finestra «Rinomina» aperta si perdevano le impostazioni salvate intanto.
  Non succede più. Le configurazioni ora sono i profili con radio, audio e impostazioni (vedi sopra).
- **Più leggero** (voci 550 e 566, IC8TEM), misurato sul PC di sviluppo contro la 1.12.0: dopo la prima TX in FT8 la
  finestra impegna circa 50 MB di memoria in meno e il decoder circa 90; con Attività di banda piena una riga nuova
  costa un decimo della CPU; l'aggiornamento di CALL3 arriva a 190 MB invece di 610; il decoder MSHV della fase
  tardiva usa circa il 30% di CPU in meno, con le stesse righe. Su Windows ogni thread del decoder impegna solo la
  memoria che usa: con 4 thread il massimo scende da 162 a 135 MB.
- **CALL3.TXT al sicuro** (voce 673): se un antivirus o un altro programma lo tiene occupato, l'aggiornamento non lo
  riscrive più e riprova la volta dopo. Prima potevano sparire i nominativi messi a mano.
- **Registro dettagliato più corto** (voce 522, IW2DNI): lo stato della radio si scrive solo quando cambia qualcosa
  (da 7482 a 2073 righe su quattro registri veri) e gli spot a PSK Reporter in una riga per invio. Senza rete gli spot
  aspettano e partono quando la rete torna.
- **Pacchetto per l'assistenza** (voce 518, IW2DNI): contiene anche i rapporti di crash degli ultimi 7 giorni.
- **Cluster DX che tace** (voce 506, IW2DNI): se il server accetta il collegamento ma non manda niente, NBMODES
  riprova dopo 1, 2, 4, 8 e poi ogni 15 minuti; dopo due tentativi passa al server di riserva, **dxmaps.com:7300** di
  serie. Quando il principale risponde si torna lì da soli.
- **Aiuto F3** (voce 687): dice le lettere Alt+ giuste in ogni lingua.

Vedi «Aggiornamenti automatici» nel capitolo **Strumenti di controllo**.

## Da provare in aria

Nessuno ha ancora provato con una radio vera: il cambio di stazione al volo in FT8, il log della Multi Answer, Q65 e
JT65 in EME, l'IC-7610, una scheda audio USB staccata e riattaccata, la radio con la scheda audio dentro accesa dopo
NBMODES, l'avviso di audio muto, i filtri in Frequenza RX e con il W&P, le righe col «?», le frequenze FT2 con un SDR,
la radio TCI rimasta in trasmissione, MAP65 / QMAP / MSKMAP dall'SDR. Chi li usa ci scriva com'è andata.

## Motore Decodium: Automatico, Sempre o Mai

> **Solo nella 1.13.0.** Dalla 1.14 Decodium non c'è più in FT8 e FT4, e questo menu è stato tolto.

Nella 1.13.0 il menu **☰ › Decodifica › Motore Decodium (SuperLDPC)** decideva quando usare questa fonte della fase
tardiva: in automatico, sempre o mai (voci 601 e 602, IC8TEM).

Vedi «FT8 e FT4 in tre tempi» nel capitolo **Decodifica**.

## Aircraft scatter: il calcolo solo dove serve

Il calcolo degli aerei resta facoltativo e spento di serie. Da acceso ora lavora solo dai **2 metri (144 MHz) in su** e
mai su **QO-100** (voce 603, IC8TEM). Su un'altra banda va in pausa da solo: niente richieste in rete, niente calcolo,
niente avvisi né pallini nella chat KST. Tornando dai 2 metri in su riparte da solo. La tua scelta non cambia e la voce
del menu dice quando è in pausa e perché. In **6 e 4 metri** fino alla 1.12.0 calcolava: dalla 1.13 no.

Vedi «Aircraft scatter» nel capitolo **VHF: tropo, aerei, chat e rotore**.

## Ringraziamenti

Grazie ai tester, in modo speciale a IK0NHT, IK7FPV, IW2DNI e IZ7NLJ, e a CE3SX, DK5EW, DV6YDG, I5MZY, IK0LYL, IK5AEQ, IT9RWB, IU1DOF,
IU1MJS, IV3DXW, IW1ACL, IW1DQS, IZ1KGY e IZ5MMT per le segnalazioni e le prove di questa versione. Fra i ringraziamenti nuovi ci sono DV6YDG
(voce 545), IZ1KGY e I5MZY (voce 556). Elenco completo nel capitolo **Crediti**.

# Novità della 1.12.0

La 1.12.0 aggiunge la Vista 1024 per gli schermi 1024×768, la barra dei secondi e pulsanti più bassi in tutte le viste,
i CQ selettivi, il server TCI per gli altri programmi e il ritorno di JTTY come modo sperimentale; rende più oneste le
decodifiche a priori e alleggerisce il programma.

## Come passare alla 1.12.0 (da leggere prima)

- **Chi ha la 1.11.0** (64 o 32 bit) riceve l'aggiornamento da solo: NBMODES chiede **«Installo ora?»**, mai durante
  la trasmissione.
- **Chi ha la 1.9.0 o la 1.10.0 a 32 bit** installa questa versione una volta a mano con l'installatore a 32 bit
  (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`).
- Con la 1.12.0 la casella **«Abilita AP»** si accende una volta per tutti, anche per chi l'aveva spenta: ora comanda
  anche il decoder multithread. Chi la vuole spenta la rispegne e resta spenta.

## Viste e finestra

- **Vista 1024 (essenziale FT8)** per gli schermi 1024×768 (voce 528, IK5AEQ): 41 righe di Attività di banda e 26 di
  Frequenza RX. Vedi «Le viste: quale scegliere» nel capitolo **La finestra principale**.
- **Barra dei secondi** con il conto alla rovescia del periodo in tutte le viste (voce 527, IT9SVJ). Vedi «Orologio e
  periodo».
- **Pulsanti più bassi** in tutte le viste (voce 530, IT9SVJ).
- **Vista normale senza vuoti** (voce 523, IW2DNI); riquadri non più bianchi col tema scuro, separatori che si spostano
  solo se li sposti tu, vista JTDX più fedele (voci 534, 535 e 536, IK0NHT).
- **Riga delle statistiche** (numero di decodifiche, tempo di consegna, media del DT) di nuovo visibile in tutte le
  viste (voce 539).
- **Attività di banda** si rimette da sola in fondo se resta ferma, e il registro dice quando succede (voce 533,
  IK0NHT).
- **Ridimensionare la finestra** non rallenta più e non fa perdere la radio (voce 538, DK5EW).

## Impostazioni

- **Linguetta CPU LOAD** nelle Impostazioni (voce 531, IT9SVJ): dice quanto pesa ogni funzione accesa.
- **Server TCI per gli altri programmi** (voce 525, IK2JUG): porta, audio e CAT si cambiano dal menu e dalle
  Impostazioni. Vedi «Il server TCI per gli altri programmi» nel capitolo **Impostazioni**.

## Modi e decodifica

- **CQ selettivi FT8/FT4** (CQ DX, CQ EU, CQ POTA…) in tutte le viste; niente più falsi SuperFox (voce 529, IZ8EDJ).
- **JTTY di nuovo disponibile, sperimentale** (voce 544, IZ5MMT, I2SVA): si sblocca da **Abilita JTTY (sperimentale)**,
  con i pulsanti Run/S&P/Chat e i nominativi cliccabili sopra lo spettro. Vedi il capitolo **JTTY: tastiera libera come
  in RTTY (sperimentale)**.
- **Decodifiche a priori più oneste** (voce 541): la sigla a2 ora esce, niente più «a9» false, la fase tardiva cerca
  alla frequenza RX vera. Nel manuale c'è che cosa vuol dire ogni sigla a1…a9 (voce 540): vedi «Che cosa vuol dire ogni
  sigla» nel capitolo **Decodifica**.
- **Tx5 in attesa** non torna al Tx1 se il DX manda RR73 a un altro (voce 513, IW2DNI).

## Multi Answer

La scheda si può nascondere dal menu (voce 524). Dopo il 73 la Multi Answer torna subito al CQ, senza aspettare l'OK
della finestra di log (voce 538, DK5EW). Vedi il capitolo **Multi Answer**.

## Radio

- **IC-7610 via USB (FTD3XX)** (voce 537, IK0NHT): il driver ora è negli installatori e si cerca in più cartelle, con
  controllo 32/64 bit. Vedi «Sorgenti SDR» nel capitolo **SDR e ascolto a banda larga**.
- **IC-9700** che legge il PTT in ritardo: gestito (voce 538, DK5EW).

## Più leggero

File per il decoder riscritti solo quando cambiano (-88%), timer del decoder (-93%), cascata senza GPU al movimento del
mouse (-97%) (voce 542).

## Mac

La «Segnala problema» ora contiene il registro (era vuoto su tutti i sistemi), i file dell'app si trovano anche col nome
nuovo, c'è il rapporto di crash anche su macOS e Linux (voce 543, IK0LYL). Vedi «Segnala problema» nel capitolo
**Strumenti di controllo**.

## Ringraziamenti

Grazie ai tester, in modo speciale a IK0NHT, IK7FPV, IW2DNI e IZ7NLJ, e a DK5EW, I2SVA, IK0LYL, IK2JUG, IK5AEQ, IT9SVJ,
IZ5MMT e IZ8EDJ per le segnalazioni di questa versione. Elenco completo nel capitolo **Crediti**.

# Novità della 1.11.0

La 1.11.0 mette ordine nell'interfaccia (un solo menu ☰ in tutte le viste, gli stessi comandi in ogni vista, fumetti
nei menu), porta da JTDX l'evidenziazione e un'importazione delle impostazioni molto più completa, rende sicuri gli
aggiornamenti automatici e la pulizia dei file salvati, e aggiunge rotore sui punti HOT, KiwiSDR e SpyServer, finestre
testuali per il cluster e gli aerei. Dove una funzione nuova è spenta, decodifiche, file e schermo restano come nella
1.10.0.

## Come passare alla 1.11.0 (da leggere prima)

- **Chi ha la 1.9.0 o la 1.10.0 deve installare una volta a mano la 1.11.0 o una versione più recente.** Quelle versioni non vedono il pacchetto di
  aggiornamento nuovo (`.nbmpkg2`). Scarica l'installatore dalla pagina delle release di NBMODES-IC8TEM su GitHub:
  **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) per Windows a 64 bit, **x86** (`…-windows-x86-setup.exe`) per
  Windows a 32 bit, lo stesso tipo che avevi. Installalo sopra la versione vecchia: impostazioni e log restano.
- **Dopo, gli aggiornamenti sono automatici con conferma**: NBMODES scarica e controlla la versione nuova da solo, poi
  chiede «Installo ora?» e installa solo a stazione ferma (vedi «Aggiornamenti automatici» nel capitolo **Strumenti di
  controllo**).
- Il nome nuovo del pacchetto protegge chi usa la versione a 32 bit, che prima rischiava di prendere il pacchetto a 64
  bit e di non ripartire più.

## Un solo menu ☰ e i fumetti dei menu

- **Un solo menu in tutte le viste** (voce 400). Nelle viste normale e JTDX la barra in alto ha solo **☰ Menu**; nelle
  viste compatta e MSHV c'è il pulsante ☰ di sempre. **Ctrl+Maiusc+M** lo apre in ogni vista. In cima c'è
  **Automatismi** (Multi Answer, Caccia W&P+, Wait and Pounce, risposta ai CQ, DXpedition Fox/Hound, Locatori e DXCC);
  sotto, File, Vista, Decodifica, Accessori, Strumenti, Profili e Aiuto come prima. Le voci di Automatismi restano anche
  in Accessori. In questo manuale «File › …» vuol dire «☰ › File › …».
- **Fumetti nei menu** (voce 412): fermando il mouse su una voce compare cosa fa, se fa trasmettere e perché è grigia.
  Si spengono con **☰ › Vista › Fumetti nei menu**.
- Nelle finestre con le schede i nomi delle schede non si tagliano più (voce 429).

Vedi «Lingua e nomi dei comandi» nel capitolo **Che cos'è NBMODES**.

## Le viste: stessi comandi dappertutto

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
  a un pulsante col nome del profilo in basso; nella vista compatta il pulsante sta nella fascia in basso, nella vista
  MSHV c'è la tendina nella fascia in alto.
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

## Fox, Hound, SuperFox e SuperHound in tutte le viste

Sottomenu **DXpedition (Fox/Hound)** in **☰ › Automatismi** e in **☰ › Decodifica › Modo**, con una sola scelta
segnata (Spento, Hound, SuperHound, Fox, SuperFox), più «Hound automatico» e «Riconosci il SuperFox»; un pulsante rosso
mostra lo stato (voce 402). Col Fox o col SuperFox la Multi Answer si spegne e torna con l'FT8 normale (voce 445).
Uscendo dall'FT8 Fox e Hound si spengono da soli, con Abilita TX (voce 460). Dalla 1.17.0 i pulsanti **H** e **SH** sono
sempre in vista in ogni GUI (voce 801). Vedi «Hound automatico e SuperFox» nel
capitolo **Fare un QSO**.

## Filtri, Bypass, Evidenzia e righe rosse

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
  Impostazioni. Restano le evidenze mandate via UDP da JTAlert e GridTracker.

Descrizione completa nel capitolo **Colori, notifiche e filtri**.

## Importazione da JTDX più completa

**☰ › File › Importa impostazioni da WSJT-X / JTDX / MSHV…** ora porta da JTDX le due serie di colori (chiara e scura),
i filtri dei messaggi, le liste Wanted nei Ricercati, gli avvisi e il locatore fino a 8 caratteri; con l'audio TCI
accende anche l'audio TX via TCI (voci 465 e 428). Prende anche i paesi Wanted (entità WAE comprese), i filtri di JTDX
che nascondono nominativi o paesi (se in JTDX erano accesi), **Nascondi le TX interrotte** e il numero di passate FT8.
Porta anche l'accensione all'avvio e lo spegnimento alla chiusura della radio (**RigPower**, voce 491).
Password e token non si prendono mai. Vedi «Importare le impostazioni
da WSJT-X, JTDX o MSHV» nel capitolo **Installazione e primo avvio**.

## Decodifica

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

## Radio e CAT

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
  solo ogni 5 secondi; finché il collegamento non torna non trasmette e non manda spot a PSK Reporter.
- **Secondo NBMODES sulla stessa radio** (voce 485): se un altro NBMODES comanda già la stessa radio (stessa porta COM o
  stesso TCI), la seconda copia parte **senza CAT, in solo ascolto**: riceve l'audio, non comanda la radio e non
  trasmette. Non sa su che frequenza è la radio, quindi non manda spot a PSK Reporter. Le impostazioni non cambiano.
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
- **Banda cambiata dalla manopola della radio** (voce 499): con Multi Answer o Caccia W&P+ accese, si fermano
  entrambe.
- **Modo della radio sbagliato** (voce 497): se la radio risulta su un modo sbagliato, NBMODES lo rimette a posto da
  solo.
- **Test CAT in una copia in solo ascolto** (voce 491): resta rosso e il messaggio dice «Radio già in uso», perché da
  quella copia la prova non si può fare.

## Log

- Dopo ogni QSO registrato la barra di stato dice «QSO con … registrato (banda modo)» (voce 452).
- Frequenza RX del log calcolata con l'audio RX e campo **Frequenza TX** nella finestra Log QSO: idee di PA1HD per il
  QO-100 (voce 443).
- La finestra del log si aggiorna dopo ogni QSO e il pulsante Log QSO non resta muto (voce 405).
- **QSO doppio** (voce 497): un QSO che c'è già nel log si registra lo stesso, con un avviso.
- **Log ADIF bloccato** (voce 496): se il file del log è bloccato e non si può scrivere, NBMODES scrive in un file di riserva e riprova più tardi.

## SDR, ascolto largo, cluster e aerei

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

## Rotore e finestra «Stazione»

- **☰ › Strumenti › Stazione (rotore, potenza, ROS)…**: rotore (Gira, Stop, Al DX, Percorso lungo) e wattmetro dalla
  radio in una finestra (voce 428).
- **Rotore sui punti HOT A/B** nei modi meteor scatter, col lato scelto all'inizio dello sked; i punti HOT anche nel file
  di stato per YA-ROT (voce 403).

Descrizione completa nel capitolo **VHF: tropo, aerei, chat e rotore**.

## Macro come MSHV

Le macro Tx1–Tx7 come in MSHV, anche per MSK144, FT8, FT4, Q65 e JT65, stanno nella scheda **Tx Macros** delle
Impostazioni; **☰ › Strumenti › Macro MS (come MSHV)…** apre quella scheda. Le macro di serie danno gli stessi messaggi
di prima (voce 427). Vedi «Macro come in MSHV» nel capitolo **Meteor scatter**.

## Multi Answer: chi non risponde mai

**Chi preso dalla coda non risponde mai viene lasciato dopo 3 chiamate** (voce 499); chi ha già risposto segue «Prove per
slot prima di lasciarlo». Se richiama, torna in coda. Vedi «Comandi sulla coda e sugli slot» nel capitolo **Multi Answer**.

## Memoria sui PC con poca RAM

- **Cascata e scheda grafica** (voce 481): con alcune schede grafiche la cascata disegnata dalla GPU continuava a
  prendere memoria. Ora NBMODES se ne accorge, passa il disegno al processore e lo scrive nella barra di stato. Con
  **☰ › Vista › Aspetto › Disegno di waterfall e spettro › Automatico (GPU se adatta)** riprova la GPU dopo 7 giorni (un driver
  nuovo può aver corretto il difetto); con **Sempre con la GPU** resta sulla GPU.
- **Storico dei pannelli** (voce 481): sui PC con 4 GB di RAM o meno i pannelli delle decodifiche tengono le ultime
  1000 righe (2000 fino alla 1.13), così la memoria non cresce nelle sessioni lunghe; nella versione a 32 bit con più di
  4 GB sono 2000. Sugli altri PC lo storico resta com'era. ALL.TXT ha sempre tutte le righe.
- **CALL3.TXT più veloce** (voce 486): si legge in una frazione di secondo, la fase tardiva non ne tiene una seconda
  copia in memoria e il file si salva al massimo una volta l'ora e alla chiusura.

## Chiusura, blocchi e registri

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

## Aggiornamenti e file salvati più sicuri

- **Aggiornamenti con conferma** (voce 454): solo versioni ufficiali, nessun token da creare, mai durante la
  trasmissione, una sola copia scaricata, copia di riserva prima di installare e ritorno alla versione di prima se
  qualcosa va storto.
- **Pulizia dei file salvati** (voci 458 e 474): «Rimuovi i file salvati dopo 30 giorni» e «Conserva i WAV salvati»
  cancellano solo i file col nome che dà il programma; prima la prima cancellava tutto quello che era vecchio nella
  cartella. Vedi «File salvati e pulizia della cartella» nel capitolo **Strumenti di controllo**.
- **Controllo degli aggiornamenti a ogni avvio e ogni 24 ore** (voce 563; nella 1.11.0 e nella 1.12.0 solo all'avvio e
  al massimo una volta al giorno); **Controlla ora** controlla sempre subito.
- **Schermata di avvio** (voce 489): se hai spuntato **Non mostrare più**, ricompare una volta a ogni versione nuova;
  ora la casella prende sempre il clic.
- **Aiuto › Mostra di nuovo la schermata d'avvio** (voce 491): la schermata ricompare al prossimo avvio.
- **Novità al primo avvio** (voce 491): al primo avvio di una versione nuova compare una finestrella con le novità e il
  pulsante **Apri il manuale**. Si vede una volta sola.
- **Zip dell'assistenza** (voce 491): si chiama sempre `NBMODES-support-…zip`.
- **File salvati** (voce 494): con meno di 500 MB liberi sul disco NBMODES cancella i WAV salvati più vecchi di un
  giorno (mai quelli dell'ultimo giorno).

## Ringraziamenti

Fra i ringraziamenti ci sono gli autori delle idee dei filtri **NB2** (NR0V, LZ2HV, DL2FW) e **ZAP** (K1JT e il WSJT
Development Group) (voce 467), PA1HD per le idee sul QO-100 e i tester che hanno provato questa versione: IK0LYL, IZ1DNQ, IU1MJS,
IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY e gli altri. Elenco completo nel
capitolo **Crediti**.

# Novità della 1.10.0

La 1.10.0 arriva dopo la 1.9.0, la prima release ufficiale. Contiene i sottoprofili per nominativo, il pulsante Rientro CQ, viste più adatte agli schermi piccoli, un terzo motore di decodifica sperimentale, molte funzioni nuove per l'SDR, e un lavoro grande per consumare meno CPU e RAM sui PC vecchi. Le decodifiche, i file e lo schermo restano identici a prima dove la funzione nuova è spenta.

## Sottoprofili per nominativo

**A cosa servono.** Se usi più nominativi con la stessa stazione (per esempio IZ7NLJ da casa e IZ7NLJ/P in portatile, oppure il tuo nominativo e quello di un club), ora puoi passare dall'uno all'altro con un clic, senza cambiare configurazione e **senza perdere le decodifiche** già in Attività di banda. Ogni sottoprofilo ha solo tre dati: **nome**, **nominativo** e **locatore**. Radio, audio e tutte le altre impostazioni restano le stesse.

**Dove si trovano.**

- **Vista normale**: una riga **«Profili»** con le linguette, sotto le fasce Modo e Banda. La linguetta attiva è piena. Il pulsante **«+»** crea un profilo nuovo; il **tasto destro** su una linguetta offre **Modifica…** ed **Elimina…**. Con il mouse sopra una linguetta vedi «nominativo · locatore».
- **Viste compatta e MSHV**: una tendina nella fascia in alto, subito dopo il pulsante «Locatori e DXCC…», col solo nome. È il primo pezzo che sparisce se la fascia non entra nella larghezza.
- **Vista JTDX** (e vista normale con le fasce in colonna a destra): un piccolo pulsante **▾** nella barra dei menu, a sinistra di «Apri spettro». Il suo menu elenca i profili come «nome · nominativo», con la spunta su quello in uso; il fumetto dice «Profilo: …».
- In fondo alla tendina e al menu del pulsante ▾ ci sono **Nuovo profilo…**, **Modifica questo profilo…** ed **Elimina questo profilo…** (l'ultimo profilo rimasto non si elimina). Prima di eliminare il programma chiede conferma («Eliminare il profilo …?»).

**Come si usa.**

1. Clicca **«+»** (o **Nuovo profilo…** nella tendina).
2. Nella finestra «Nuovo profilo» scrivi **Nome** (per esempio «Portatile»), **Nominativo** (IZ7NLJ/P, al massimo 12 caratteri) e **Locatore** (per esempio JN70, al massimo 10 caratteri).
3. Premi OK. Compare la linguetta nuova.
4. Per cambiare profilo clicca la linguetta (o scegli il nome nella tendina). I messaggi Tx1–Tx6, compreso il CQ di Tx6, si rifanno col nominativo nuovo.

**Quando il cambio è rifiutato.** Per non mescolare due QSO, il cambio non si fa se stai trasmettendo, se Abilita TX o Accorda sono accesi, se c'è un QSO in corso, se la finestra Log QSO è aperta o se c'è un QSO finito non ancora registrato. Una finestra «Profili» ti dice cosa fare, per esempio «Ferma la trasmissione prima di cambiare profilo». Anche il profilo in uso non si modifica in queste situazioni: se una di esse comincia mentre la finestra di modifica è aperta, alla conferma compare anche «Le tue modifiche non sono state salvate.».

**Cosa succede al cambio.** La coda e gli slot della Multi Answer si azzerano (così non rispondi col nominativo nuovo a chi chiamava il vecchio). Gli spot PSK Reporter ancora in coda partono prima col nominativo vecchio. Un secondo QSO con la stessa stazione col nominativo nuovo va regolarmente nel log. A Club Log ogni QSO parte col proprio nominativo di stazione. Se cambi nominativo o locatore nelle Impostazioni, il profilo attivo li segue.

**Errori comuni.**

- Confondere i sottoprofili col vecchio menu **Profili** della barra dei menu: quello, basato sulle Configurazioni di WSJT-X, c'è ancora ed è un'altra cosa (cambia anche radio e audio).
- Aspettarsi un file ADIF separato per ogni profilo: nella 1.10.0 il sottoprofilo cambia solo nominativo e locatore; il log resta uno solo e ogni QSO porta il proprio nominativo di stazione.
- Scrivere il locatore in modo sbagliato: il programma accetta forme come «JN35» o «JN35ab».

Descrizione completa nel capitolo **Installazione e primo avvio**.

## Pulsante «Rientro CQ»

**A cosa serve.** In meteor scatter capita spesso: chiami CQ sulla tua frequenza, poi dalla chat KST o dal cluster una stazione ti chiede uno sked su un'altra frequenza. Finito il QSO devi tornare a mano al dial del CQ e alle frequenze audio di prima. Il pulsante **Rientro CQ** lo fa con un clic.

**Dove si trova.** Nella riga di «Tx CQ nnn», subito dopo la casella; nella vista JTDX accanto a «Tx CQ». Si vede solo nei modi in cui c'è la casella «Tx CQ» (per esempio MSK144).

**Come si usa.**

1. Chiama CQ come sempre, per esempio in MSK144 su 144,150 MHz. Quando parte la trasmissione del CQ, NBMODES memorizza da solo dial e frequenze audio TX e RX (solo se il CQ è la prima trasmissione su quel dial).
2. IK0NHT ti chiede uno sked su 144,325 dalla chat KST. Ci vai e fai il QSO.
3. A QSO finito, con la TX ferma, clicca **Rientro CQ**: il dial torna a 144,150 e le frequenze audio tornano quelle del CQ. Nella barra di stato (nelle viste dove si vede) leggi «Rientro sulla frequenza di CQ …» con la frequenza.

Il pulsante **non trasmette mai**. È spento se non hai ancora chiamato CQ, se stai trasmettendo o accordando, se Abilita TX è acceso, se sei già sulla frequenza del CQ, o se il CQ era su un'altra banda o in un altro modo (prima cambia tu banda o modo). Il fumetto dice frequenza, modo e audio del CQ memorizzato.

Nella vista JTDX ora si vede anche la casella **«Tx CQ nnn»** con la frequenza: prima il CQ poteva partire su MHz+nnn senza che la frequenza si vedesse.

Descrizione completa nei capitoli **Meteor scatter** e **La finestra principale**.

## I comandi di ogni modo, in tutte le viste (dalla 1.18.0)

Ogni comando c'è in tutte le viste, e quelli di un modo solo (Q65, JT65, MSK144, FSK441, JTTY, FT8) si vedono solo in quel modo. Dove stanno:

- **Normale e MSHV**: accanto a **Stop**, nello spazio libero; quelli che non entrano sono nel pulsante **Comandi »**.
- **Compatta e 1024**: in fondo al riquadro **Comandi**, che scorre. Con Multi Answer, Fox o Pile-up il riquadro è nascosto: lo riapre il
  pulsante **Comandi** accanto a Blocca Freq TX.
- **JTDX**: accanto a **F Tol**, più una riga che compare solo nei modi che la usano.

**Multi Answer** ha un pulsante in ogni vista, in FT8 e FT4.

## Viste più adatte agli schermi piccoli

- **Vista normale più stretta** (voce 320): quando la finestra è stretta, la scheda dei comandi passa da circa 858 a circa 600 pixel. Volumi, W&P, Caccia e Watchdog vanno sotto Tx1–Tx6; Macro, Log QSO, Cancella e Ignora su una seconda riga. Scatta solo quando la disposizione precedente non entra: sulle finestre larghe resta tutto come nella 1.9.0. A 1024×768 con la colonna Stato accanto non si taglia nulla, anche in tedesco. In MSK144 la riga «Tx CQ / Rientro CQ» va su una riga sua, così la scheda non scorre di lato.
- **Vista MSHV ridisegnata** (voce 335, su un disegno di IC8TEM partito da una schermata di IZ7NLJ): «Tempo reale» si legge intero, niente spazi vuoti, via le righe di pillole Modo e Banda (doppioni delle tendine della fascia), nei pannelli MS cascata al 75% e curva al 25%, Attività di banda al 65% e Messaggi Tx al 35%. Entra anche a 1024×740. Frequenza e orologio della fascia non vengono più schiacciati: se il nome dell'istanza è lungo si accorcia nel mezzo.
- **Frequenza grande con rotella e clic** anche nelle viste MSHV e compatta: la rotella sopra una cifra cambia quella cifra, altrove sposta di ±1 kHz; clic sulla metà alta di una cifra la alza di uno, sulla metà bassa la abbassa (il clic destro alza); clic accanto alle cifre per scrivere la frequenza. Utile, per esempio, per tornare su una frequenza di QSY mentre ascolti in split.
- **Carattere più grande sugli schermi piccoli**: con lo schermo piccolo (scelta **Schermo piccolo** in *Impostazioni › Generale*, riga «Schermo (dal prossimo avvio):», oppure **Automatico (piccolo sotto 1600x900)** su uno schermo sotto 1600×900) il carattere di serie è MS Shell Dlg 2 a **10 punti** invece di 8. Vale dal prossimo avvio, e solo se non hai scelto tu un carattere.
- **Vista JTDX**: la casella **Nascondi** accanto a «Ricercati» toglie le tre righe di nominativi, locatori e paesi dei filtri (i filtri restano attivi; la scelta resta salvata); se la riga non entra, «Genera msg std» si accorcia in **«Msg std»**.

Descrizione completa nel capitolo **La finestra principale**.

## Decodifica: le aggiunte della 1.10.0

### Nuovo: il Motore sensibile

In FT4 riprova i segnali più promettenti che gli altri decoder non hanno letto. Le sue righe escono con **«?»** in grigio: controllale prima di rispondere. Nella 1.10.0 si accendeva a mano; dalla 1.19 è **sempre acceso**, senza interruttore. Vedi «Motore sensibile (FT4)».

### Noise blanker contro i disturbi a impulsi

- **Decodifica › Noise blanker NB2 (con e senza)** ora vale anche in **FT4** e **Q65** (non con la media Q65). Il programma decodifica l'audio due volte, con e senza gli impulsi azzerati, e mostra solo i messaggi nuovi. Nelle prove in FT4 con impulsi le righe sono passate da 10 a 18-19, senza righe false.
- In **FT8** lo stesso interruttore aggiunge un passaggio di **riparazione** degli impulsi, alla fine: nelle prove con disturbi a impulsi da 57 a 112 righe, identiche senza impulsi.
- NB2 e recupero del drift ora girano anche col **decoder FT8 multithread** (prima non partivano mai).

### Nominativi composti e non standard

- Righe come «<DL50SANTA> <7O73T> -10» ora si vedono; «CQ TM2024» non viene più scartato se quel nominativo è già stato sentito.
- La tabella dei nominativi abbreviati (hash) si salva in `nbm_hashcalls.txt`, così dopo un riavvio una riga come «IC8TEM <7O73T> -10» esce già risolta.
- **QSO fra due nominativi non standard** (voce 261, regola di MSHV): per esempio IC8TEM/P con IK0NHT/QRP. Prima Tx1 e rapporto non si codificavano e il QSO si fermava. Vale anche in Multi Answer.

### Fumetto del segno ⚠

Con il mouse sopra il segno **⚠** in Attività di banda, un fumetto spiega perché la riga è dubbia: in FT8/FT4 il controllo delle decodifiche false la giudica probabilmente falsa; nei modi meteor scatter a testo una riga con meno di due nominativi spesso è rumore. La riga viene solo segnata, mai tolta.

**«⚠ locatore?» (dalla 1.18.0, voce 840).** In FT8 e FT4 NBMODES controlla che il locatore stia nel paese del nominativo, o
nelle zone vicine. Se è lontano, per esempio «IZ7NLJ DG1DBO R PB21» (un tedesco in Antartide), accanto al paese compare
**⚠ locatore?**: quasi sempre è una decodifica falsa. La riga resta al suo posto, ma:

- non prende il colore di «quadrato nuovo»;
- non va a PSK Reporter;
- Multi Answer, Wait and Pounce e le risposte automatiche non la seguono. Con un clic puoi rispondere comunque.

Se la stazione si risente in un altro periodo con lo stesso locatore, il segno sparisce: è il caso di chi trasmette dall'estero
senza /P. I nominativi con la barra (/P, /MM, EA8/…) e i paesi con poche stazioni conosciute non si giudicano. Un locatore
sbagliato ma dentro il paese giusto non si può scoprire.

Descrizione completa nel capitolo **Decodifica**.

## Wait and Pounce: attesa del DX e filtri

- **Manuale W&P a sé** (voce 340): vedi il riquadro in *Che cos'è NBMODES*.
- I filtri **«Ignora le stazioni lavorate prima sulla banda»**, **«Ignora le stazioni lavorate oggi o ieri»** e **«Ignora le stazioni dell'elenco esclusi»** ora valgono in tutti i modi, anche per la risposta automatica di W&P e «CQ:» in FT8 e FT4 (prima solo in MSK144 e Best S+P).
- Nuova casella **«poi attendi il DX e richiamalo appena è decodificato»** in *Impostazioni › Generale*, sotto «Ferma la TX se il DX non è decodificato per:» (spenta di serie). Quando il DX sparisce la TX si ferma come prima, ma invece di arrendersi NBMODES resta in attesa (cornice arancione su Abilita TX) e lo richiama appena torna a farsi decodificare.
- Il fumetto della tendina **«CQ:»** ricorda che le sue voci valgono per le risposte al **tuo** CQ; per chiamare una stazione precisa si usa il tasto destro su Abilita TX.

Tutti i dettagli nel **Manuale Wait and Pounce**.

## SDR e banda larga: le aggiunte della 1.10.0

Molte idee prese da JTSkimmer (VE3NEA), tutte riscritte:

- **Pausa dei canali SDR sulla banda della radio durante la trasmissione** (*File › Sorgente SDR in ricezione…*, accesa di serie): mentre trasmetti, i canali SDR sulla stessa banda non ricevono il tuo segnale e quel periodo muto non va al decoder.
- **Correzione di frequenza** in ppm e pulsante **Calibra…**, per correggere l'errore del quarzo dell'SDR; soglia regolabile del noise blanker sull'I/Q.
- Nella finestra **Strumenti › Ascolto a banda larga HF (SDR)…**: colonna **Modo**, righe colorate (rosse se chiamano te, arancio per i Ricercati, viola per un DXCC nuovo), pulsante **Pulisci** e casella **Avvisi**.
- **Invia agli altri programmi:** (tutto spento di serie) un **server cluster DX** sulla porta 7300 con gli spot delle stazioni decodificate, l'**UDP** nel formato di WSJT-X (per GridTracker e i programmi di log) e il **file ALL_WIDE**.
- **Uscita I/Q per QMAP/MAP65**: 96 kHz di I/Q per lavorare Q65 e JT65 in EME con QMAP o MAP65 dallo stesso SDR.
- **MSK144 sui canali della banda larga**, per esempio «50.260 MSK144».
- **Doppio ascolto SDR + radio** più preciso: le righe lette da tutte e due le fonti sono segnate «S+R».
- **Audio a 12 kHz** per il TCI (*Impostazioni › Radio*, spento di serie): meno CPU se l'SDR lo permette.
- Dopo uno stop per **ROS alta**, nessun automatismo riaccende la TX: serve premere tu **Abilita TX**.

Descrizione completa nel capitolo **SDR e ascolto a banda larga**.

## Radio e CAT nella 1.10.0

- **«Simula»** (*Impostazioni › Radio › Operazione in Split*, è il «Fake It» di WSJT-X): a fine trasmissione, se la radio è rimasta sulla frequenza di TX (per esempio per un ritorno di RF sul cavo CAT), NBMODES rimanda la frequenza di ricezione.
- Una frequenza CAT non confermata dalla radio viene rimandata invece di chiudere subito il collegamento.
- **IC-9700 con split «Nessuno»**: il programma non trasmette più sulla frequenza del VFO B (difetto che c'era già in WSJT-X 3.3.0-beta8).
- **QO-100**: salita a 13 cm e discesa a 3 cm nel log, con modo di propagazione SAT; **Split libero** in *Strumenti › Crossband RX/TX (satelliti, split)...* per chi usa la radio solo per il PTT.
- **Usa le DAX** per le radio FlexRadio (*Impostazioni › Audio*; mai provato con un Flex vero).
- **CAT perso**: dopo il primo minuto un tentativo ogni 30 secondi, con un messaggio che suggerisce cosa controllare (radio accesa, cavo, porta presa da un altro programma).

Descrizione completa nei capitoli **Impostazioni** e **Satelliti e crossband**.

## Log: estratto OQRS, UDP e mappa

- **Estratto per una stazione (OQRS)…**: nella finestra del log (*File › Log › Log…*, Ctrl+Maiusc+G, pulsante «☰ Menu») scegli un nominativo e vedi tutti i suoi QSO, in ogni banda e modo, pronti da copiare nel modulo OQRS della stazione o da salvare in ADIF o CSV.
- **Presentati come WSJT-X sulla UDP** (*Impostazioni › Segnalazione*, spenta di serie): per i programmi di log che accettano solo WSJT-X.
- **Strumenti › Mappa PSK Reporter**: apre nel browser la mappa di chi ti ha ascoltato negli ultimi 15 minuti sulla tua banda e nel tuo modo.
- Salvataggi ed esportazioni rifiutano di scrivere sopra il file del log stesso.

Descrizione completa nel capitolo **Log e servizi in rete**.

## Meno CPU e meno RAM

Un secondo giro di ottimizzazione pensato per i PC vecchi, con decodifiche, file e schermo identici (a parte le lettere disegnate con FreeType, un po' più chiare e larghe):

- caratteri disegnati con **FreeType** di serie (**Vista › Testo con FreeType (meno CPU, dal prossimo avvio)**, solo Windows); togliendo la spunta si torna al disegno di prima;
- il database dei nominativi della fase tardiva occupa circa 11 MB invece di circa 130 MB;
- niente ridisegni inutili ogni secondo; ALL.TXT scritto a raffiche invece che riga per riga;
- l'indice dei nominativi dei modi MS (circa 20 MB) si libera dopo 10 minuti fuori dai modi MS;
- meno memoria per CALL3, LoTW e stati USA (per esempio il picco di CALL3 scende di circa 107 MB).

Descrizione nei capitoli **Strumenti di controllo** (Risorse) e **Decodifica**.

## Informazioni, crediti e tester

La finestra **Aiuto › Informazioni su NBMODES-IC8TEM** ora dice, per ogni modo digitale, chi ha fatto protocollo, codice di correzione e decoder (FT8/FT4, JT65, JT4/WSPR/JT9, Q65, FST4, MSK144, SuperFox, Echo, modi MS, PI4, FT2), con le fonti. I crediti di superldpc vanno a IU8LMC (con l'unità AVX2, la versione NEON e la correzione per le CPU senza AVX2 di 9H1SR); quelli del codice LDPC(174,91), del CRC-14 e del decoder BP+OSD a K9AN, G4WJS e K1JT. Ci sono anche i ringraziamenti ai tester. Vedi i capitoli **Provenienza del codice: chi ha fatto cosa** e **Crediti**.

## Riga di comando

Le opzioni `--version`, `--help`, `--view-cfg` (cartelle, file delle impostazioni, log, radio, porte), `--check`, `--support-bundle` e `--force-setup` ora funzionano anche con l'uscita in un file: per esempio `nbmodes.exe --version > versione.txt` scrive «NBMODES-IC8TEM 1.10.0» nel file senza aprire la finestra. Utile per chi aiuta un amico a distanza.

## Traduzioni

Nelle 15 lingue nuove sono stati tradotti 2388 testi originali di WSJT-X, con due verifiche per lingua. In tutto i file di traduzione sono 37.

# Novità della 1.9.0

La 1.9.0 (11 dicembre 2026) è la **prima release ufficiale** su GitHub, con pacchetti per Windows a 64 e 32 bit, macOS e Linux.

## Q65 e JT65 spenti di serie

**Dalla 1.15.0 Q65 e JT65 sono sempre abilitati**, come gli altri modi: niente lucchetto e niente finestra. Dalla 1.9.0 alla 1.14.0 andavano sbloccati. Per Q65 sono arrivate anche le **Preimpostazioni Q65 per uso** (in fondo al menu Decodifica), meno RAM nei periodi lunghi e il Multi Answer seriale nel Q65 Pile-up. Vedi il capitolo **EME**.

## Idee da Decodium

Dallo studio di Decodium (IU8LMC), riscritte per NBMODES:

- nuova scheda **Varie** nelle Impostazioni, con tutte le voci spente tranne l'avviso di ingresso saturo: priorità più alta per NBMODES, regolazione automatica di Vol RX, avviso «Ingresso della scheda audio saturo», fino a 3 destinatari UDP in più, RR73 ripetuto quando il corrispondente è debole;
- **Strumenti › Taratura dell'ALC col Tune…** (trasmette una portante per al massimo 25 secondi e chiede conferma prima);
- **File › Storico delle decodifiche (ALL.TXT)…** (in fondo, dopo Esci), con esportazione in CSV;
- la casella **«Cerca nelle impostazioni (es. PTT, porta seriale, UDP)…»** sopra le schede delle Impostazioni;
- le **DXpedition attive oggi** (calendario NG3K, DXCAL) nella finestra dei Ricercati.

## Idee da JTDX 2.2.160

- **Impostazioni › Generale › Ferma la TX se il DX non è decodificato per:** N periodi (0 = mai).
- **Pausa mentre il DX lavora un'altra stazione** (spenta di serie).
- CQ direzionali solo se sono per te; tre filtri nuovi (nominativi tra < >, DXCC sconosciuti, solo CQ/RR73/73).
- **Decodifica › FT8/FT4: decodifica solo dentro il filtro RX della radio** (con TCI, in fondo al menu).
- **Strumenti › Messaggio QSY...**: testo libero come «QSY 14080 FT4» in Tx5.

Vedi i capitoli **Fare un QSO** e **Impostazioni**.

## Impostazioni prese da MSHV

Righe per i periodi senza decodifiche in meteor scatter, massimo di decodifiche JT65, avviso se chiami una stazione già collegata, copia giornaliera del log (ultimi 14 giorni), cartelle delle copie e dei rapporti di crash, esportazione e importazione delle impostazioni, avvisi su ALC e potenza, «Invia 73 dopo RR73». Vedi i capitoli **Log e servizi in rete** e **Meteor scatter**.

## Meteor scatter nella 1.9.0

- **Secondo decoder FSK441 (N)**, facoltativo e spento di serie (*Impostazioni › Generale*): le righe trovate solo da lui sono segnate «(N)».
- JT6M, JTMS, ISCAT e MSKMS con i rapporti come FSK441; **Strumenti › Macro MS (come MSHV)…** e pulsante **Macro** accanto a «Genera msg std».
- Display MS molto più leggero (da 37 a 0,3 ms per disegno) e casella «Anche MSK144» in FSK441, JTMS e ISCAT.

Vedi il capitolo **Meteor scatter**.

## Interfaccia nella 1.9.0

- La scheda della colonna destra si chiama **Opzioni ascolto** e il suo pulsante **Decoder** (prima «Decodifica» e «Filtri», che si confondevano col pulsante grande Decodifica).
- Nella vista compatta, il mouse sul Nominativo DX mostra un fumetto con DXCC, zone, distanza e QSO già fatti; c'è anche l'accesso a **HamQTH**.
- La fascia della vista MSHV cede i pezzi come la compatta: frequenza intera anche in tedesco a 960 pixel.
- Banda larga con il TCI: il flusso I/Q parte anche con la sola banda larga e si ricollega da solo.

# Novità della 1.8.0

La 1.8.0 (11 dicembre 2026) riunisce i lavori della notte fra il 10 e l'11 dicembre. È stata data a IC8TEM come installatore di prova; le sue novità sono uscite al pubblico con la 1.9.0.

## Viste e frequenza

- **Vista compatta**: la colonna destra si allarga trascinando il divisore.
- **Vista JTDX** rifatta: W&P e DXCC… nella riga di «Genera msg std», pulsanti a coppie sotto Abilita TX, Vol TX verticale accanto allo S-meter.
- **Frequenza** (idea di IK0NHT): clic sulla metà alta o bassa di una cifra per alzarla o abbassarla, clic accanto alle cifre per scrivere la frequenza; frequenza e orologio più piccoli (da 24 a 18 punti).

## Decodifica e meteor scatter

- FT8: ricerca del sincronismo su tutti i bin (circa +1,9% di righe vere con +0,4% di CPU).
- **FSK441**: somma dei ping deboli con righe segnate «★» (idea di FSK441-PLUS di GW4WND); CW ID col 73, QSY fra 144,360 e 144,370, sked a tempo, durata e tipo del ping, spot su PSK Reporter, sked dalla chat KST.
- Filtri DXCC anche in MSK144; nome giusto dei file WAV MSK144.

## Coda, Multi Answer e Caccia

- Andamento dell'SNR nella coda di Multi Answer e Caccia; a parità di punteggio vince la tratta più aperta.
- Scelta «solo DXCC non confermati su LoTW».
- **Ascolto a rotazione di banda (solo RX)**, in *Accessori › FT8/FT4* (con le sue opzioni in **Ascolto a rotazione di banda (solo RX)…**).

Vedi i capitoli **Multi Answer** e **Caccia W&P+**.

## Strumenti nuovi

- **TX nel buco libero più largo** (a video «TX in the widest free gap», Ctrl+Maiusc+T, in fondo al menu Strumenti): porta la frequenza TX al centro del tratto libero più largo fra 250 e 2950 Hz, guardando le decodifiche degli ultimi 4 periodi; solo in FT8 e FT4 e solo quando lo chiedi tu (idea di sBITX, VU3EXH).
- **CQ persi…** (a video «Missed CQs…», *Accessori › Finestre*): elenca chi ha chiamato CQ e non è nel tuo log su quella banda, con ultimo SNR e quante volte l'hai sentito; raccoglie solo mentre la finestra è aperta.
- **Ferma la TX se il ROS resta sopra** una soglia per un certo numero di secondi (*Impostazioni › Radio*).
- **Nascondi le portanti fisse (maschera imparata)** (a video «Hide fixed carriers (learned mask)»), in *Vista › Aspetto › Disegno di waterfall e spettro*.
- **Blocco della TX fra istanze…** (in fondo al menu Strumenti): due o più NBMODES (avviati con `--rig-name`) che dividono antenna, amplificatore o banda non trasmettono mai insieme, se li metti nello stesso gruppo di blocco.
- Elenco unico delle radio, con il CAT nativo Icom, Kenwood e Yaesu (*Impostazioni › Radio*).

## Log, assistenza e controlli

- Invio a Club Log e QRZ più robusto: si ferma se le credenziali sono rifiutate e riprova da solo (idee di IK2JUB); coda Wavelog che resta fra un avvio e l'altro.
- **Stato DXCC Club Log e avvisi Telegram…** in *File › Log › Caricamento del log (QRZ, Club Log)*: avvisi per ATNO e nuova banda.
- **Crea pacchetto per l'assistenza…** (a video «Create support package…», menu Aiuto) e opzione `--support-bundle`.
- **Controllo della stazione…** (in fondo al menu Aiuto) e opzione `--check`.
- **Azzera l'apprendimento delle reti neurali…** (in fondo al menu Aiuto); le reti neurali usano al massimo il 5% della CPU.
- Pulsante **POTA** nella finestra del DX cluster.
- Opzioni `--force-setup` e `--view-cfg` sulla riga di comando.
- Crediti nella finestra Informazioni e file `docs/PROVENIENZA.md`; guida alla compilazione `docs/COMPILARE.md`.

# Novità della 1.7.0

- **Meno CPU a riposo**: il riquadro rosso degli avvisi non si ridisegna più di continuo; a riposo nbmodes scende da circa 57-81% di un core a meno dell'1% (FT8, FT4, MSK144, Q65). L'avvio del decoder aspetta fino a 30 s se il PC è carico.
- **Hound automatico**: con un Fox in banda NBMODES passa in Hound e torna all'FT8 normale dopo l'RR73; la coda del Fox si vede in «Code e liste».
- **Aggancio del nominativo**: tasto destro su «Abilita TX» col Nominativo DX compilato: appena quel nominativo viene decodificato (anche se i filtri lo nascondono) NBMODES lo chiama per la durata del watchdog TX, poi torna in attesa; un altro tasto destro annulla.
- **Ricercati**: chiamata automatica al CQ dei nominativi della lista Ricercati.
- **Più risposte al CQ** senza Multi Answer: nuova scelta «CQ: DXCC+Dist».
- **Cursore Potenza via CAT** accanto a Vol TX, solo se la radio lo permette (scrive solo quando lo muovi).
- **Noise blanker «smart»** sul percorso SDR (*File › Sorgente SDR in ricezione…*), spento di serie.
- **TCI più robusto**: se il server cade, si riprova ogni 5 s e ci si ricollega da soli.
- **Nuovo DXCC / ATNO** dal log locale, con notifica di Windows senza suono (*Impostazioni › Notifiche*, spenta di serie).
- **Info nominativo** (Vista): paese, zone, distanza, QSO già fatti, «nuovo sulla banda».
- **«Chi mi chiama» nel riquadro TX** (Vista, spento di serie) e striscia «chi mi chiama» senza tagli.
- **Fumetti lunghi** che vanno a capo, in tutte le finestre; **Impostazioni** senza scorrimento orizzontale a 1366×768.
- **Lingue**: 8 lingue nuove (ceco, greco, coreano, lituano, norvegese, olandese, rumeno, slovacco).
- **Vista compatta**: due istanze a 1366×768, fascia in alto che si adatta alla larghezza, Vol RX da −60 dB.
- **FT8 a un thread** più leggero (4-13% di CPU in meno, stesse decodifiche); Airscatter con cache per locatore; FSK441 da file; avviso dell'orologio su due righe.

# Novità della 1.6.0

- **TX corretta già in aria** (voce 0): se la fase tardiva trova la risposta del DX mentre trasmetti, il messaggio cambia subito finché si è in tempo, altrimenti al periodo dopo.
- **Orologio** (voce 2): avviso in Attività di banda quando l'orologio del PC è fuori, e correzione del DT.
- **Log al mio RR73** (voce 5): il QSO va nel log quando parte il mio RR73, senza doppioni.
- **«Chi mi chiama»** (voce 8) sempre visibile in Attività di banda, anche con i Filtri.
- **MSK144** (voce 9): interruttore «Somma delle trame dentro il ping» (*Decodifica › Decoder MSK144*).
- **FSK441** (voce 10): auto-sequenza IARU come MSHV, rapporto dai ping, log a RRR + 73.
- **Bande** (voce 18): in *Impostazioni › Frequenze* si mostrano o nascondono le bande, come in MSHV.
- **Riconnessione automatica** (voce 31): CAT e scheda audio si ricollegano da soli, senza finestre.
- **Pochi blocchi audio mancanti** (voce 55): il periodo FT8/FT4 si decodifica lo stesso, come in JTDX.
- **Due istanze affiancate** (voce 60): vista compatta più bassa per due finestre una accanto all'altra a 1920×1080, con Multi Answer.
- **MSHV in parallelo** (voce 84): controllo della copia prima dell'avvio; disposizione MSHV con waterfall al 40%.
- **Vista JTDX**: CL, AutoTX e Tx/Rx Split.
- **Filtri** (voce 86): tasto destro sul pulsante Filtri della compatta con le opzioni generali; pulsante **Locatori e DXCC…**; il DX in corso resta sempre visibile.
- **Ripetizioni senza risposta**: casella «poi CQ»; spenta, la TX si ferma.
- **Aggancio di un nominativo** (voce 90) e pulsante **W&P** in tutte le viste (voce 99), con la scelta **«CQ:»** anche nel menu (**☰ › Automatismi › Risposta ai CQ (CQ:)**, voce 101). Molte caselle che prima stavano solo nella scheda Opzioni ascolto sono anche nei menu Decodifica e Strumenti. Tutto spiegato nel **Manuale Wait and Pounce**.
- **Rispondi a tutti al mio CQ** (voce 133): spunta **Quando chiamo CQ, rispondi a tutti (anche già a log, su questa o altre bande)** nelle opzioni della Caccia W&P+ e nel menu, spenta all'inizio.
- **Auto-sequenza**: a «MIOCALL DX R locatore» Tx4 risponde sempre RR73.
- **Meteor scatter**: riconoscitore MS a priori (voce 23); righe sospette in grigio con ⚠ (voce 24).
- **Aggiornamenti** (voce 29): canale «sviluppo» per le build di sviluppo.
- **Traduzioni e manuale** (voci 14 e 46): stringhe nuove e manuale in 19 lingue.

# Novità della 1.5.0

- **Vista MSHV** (*Vista › Disposizione finestra › Vista MSHV*): finestra singola come MSHV, con il display MS dentro la finestra, Attività di banda e Frequenza Rx affiancate.
- **Icom LAN**: radio «Icom LAN» in *Impostazioni › Radio*: CAT, PTT e audio sul cavo di rete, senza scheda audio né cavo USB. *Ancora da collaudare con la radio vera.*
- **Finestra Filtri unica**: la linguetta Filtri di WSJT-X entra nella finestra Filtri di NBMODES.
- **Meteor scatter**: «Grafico veloce» diventa *Vista › Display meteor scatter*, con il cursore «Livello della riga bianca»; la decodifica del clic sul display non blocca più la finestra.
- **MSK144**: ogni ping va subito ai decoder di WSJT-X e di MSHV; «Automatico» usa sempre tutti e due.
- **Chat KST nuova**: stanza a tendina, filtri per distanza, «Per me», «Solo QRV nel modo», «Nascondi lavorati».
- **Decodifiche come JTDX 2.2.160**: colori di serie presi da JTDX, testo leggibile sulle righe colorate anche dopo il cambio di tema.
- **Menu** riordinati; benchmark in *Strumenti › Prove e confronti*.
- **Log verboso**: il file tiene solo l'ultimo giorno, il resto va nell'archivio (*File › Log verboso*).
- **EME**: Doppler confrontato con MSHV e con un calcolo indipendente; Q65-60D ed Echo provati con segnali simulati.

# Novità della 1.4.1 e della 1.4.2

- **Decodifiche in stile JTDX**: DT in una sola colonna, pallino LoTW, paese e sigla a priori (a1…a9, (L)); una novità (DXCC, quadrato, prefisso, nominativo) colora tutta la riga, in grassetto.
- **Vista compatta**: frequenza, orologio e «TX 00/30» nella fascia in alto; sei pulsanti grandi in una griglia 2×3; pulsante **Filtri** (clic = acceso/spento, tasto destro = finestra dei filtri).
- **Tema «Malva»** in *Vista › Aspetto › Tema*.
- **Info nominativo** (*Vista › Info nominativo…*): DXCC, continente, zone, distanza, azimut e QSO già fatti; riquadro QRZ.com con l'accesso XML (password nel portachiavi del sistema).
- **FT8 come JTDX 2.2.160**: *Decodifica › Compensazione AGC FT8* (spenta di serie: accenderla solo con l'AGC della radio acceso) e DT center automatico.
- **Multi Answer**: con più RR73 che slot si registrano solo i QSO il cui RR73 va davvero in aria.
- **CALL3.TXT** unico con oltre 1,3 milioni di nominativi e cluster **DM4X** per correggere i locatori.
- **FT8 Activity**: giorno e orario in UTC, estratto ADIF da inviare a fine serata.
- **Ascolto a banda larga**: il campo Frequenze accetta anche «7.074.000», «14074 kHz», «28.074FT4».
- **EME**: Tx Shift fino a ±999,999 MHz a passi di 1 kHz.
- **Linux**: primi pacchetti per Arch Linux.

# Installazione e primo avvio

Questo capitolo spiega come installare NBMODES, cosa succede la prima volta che lo apri e come preparare i profili per
uno o più nominativi. Se usi già WSJT-X o JTDX, la maggior parte delle impostazioni si può importare: non serve
riscriverle a mano.

## Prima di installare: cosa serve

NBMODES è pensato anche per i PC vecchi. Funziona con:

- **Windows 7 SP1, 8.1, 10 e 11 a 64 bit** (pacchetto principale);
- **Windows a 32 bit** (pacchetto a parte, pensato per i Windows 7 a 32 bit; è fra i pacchetti nuovi, ancora da
  provare bene);
- **Linux** e **macOS**: pacchetti più recenti, ancora da provare bene (vedi più avanti).

Bastano 4 GB di RAM e 2 core. Sui PC lenti NBMODES riduce da solo il lavoro del decoder quando serve (lo spiega il
capitolo sulla decodifica).

> **Windows 7 e 8.1 a 64 bit: serve la Universal C Runtime.** Il programma a 64 bit ha bisogno del file di Windows
> `ucrtbase.dll`. Windows 10 e 11 lo hanno già. Su Windows 7 SP1 e 8.1 arriva con l'aggiornamento **KB2999226** di
> Windows Update, oppure con il «Visual C++ Redistributable 2015-2022 x64» di Microsoft. Se manca, l'installatore lo
> dice prima di copiare i file e chiede se continuare comunque: senza quel file NBMODES non parte. Conviene rispondere
> **No**, installare l'aggiornamento e rilanciare l'installatore.
>
> Il pacchetto **a 32 bit** non ha bisogno della Universal C Runtime: va anche su un Windows 7 senza KB2999226.

## Installare su Windows

1. Scarica l'installatore. Il nome è del tipo `NBMODES-IC8TEM-<versione>-windows-x64-setup.exe` (64 bit) oppure
   `NBMODES-IC8TEM-<versione>-windows-x86-setup.exe` (32 bit).
2. Fai doppio clic sul file e segui i passi. L'installatore non è firmato con il certificato del progetto WSJT-X: quella
   firma vale solo per il WSJT-X ufficiale.
3. Alla fine avvia **NBMODES-IC8TEM** dal menu Start.

NBMODES si installa **accanto** a WSJT-X e JTDX senza toccarli. I nomi dei programmi sono diversi (`nbmodes`,
`nbmodes-decoder`, `nbmodes-wsprd`) e cartelle, impostazioni e log sono separati: puoi tenere tutti e tre i programmi
sullo stesso PC e usarli a turno.

> **Cosa non c'è nell'installatore.** L'API SDRplay e le DLL ExtIO non sono incluse: se ti servono per ricevere da un
> SDR, installale dai siti dei produttori; NBMODES le usa solo se le trova. Dalla 1.12.0 per l'IC-7610 ci sono invece
> la FTD3XXWU.dll di FTDI e, nella cartella `drivers`, i pacchetti di Icom (vedi «IC-7610 diretto»).

## Linux e macOS (pacchetti da provare)

Sono i primi pacchetti per questi sistemi e vanno ancora provati: servono conferme dagli utenti.

| Sistema | Pacchetto | Come si installa |
|---|---|---|
| Ubuntu, Debian e derivate (x86_64) | `nbmodes-ic8tem_<versione>_amd64.deb` | con il gestore dei pacchetti; tutto va in `/opt/nbmodes-ic8tem`, si avvia con `nbmodes` o dal menu |
| Linux recenti (x86_64), con glibc 2.35 o più nuova (come Ubuntu 22.04 e successive) | `NBMODES-IC8TEM-<versione>-x86_64.AppImage` | un file solo con tutto dentro: rendilo eseguibile e avvialo |
| Arch Linux, Manjaro, EndeavourOS (x86_64; anche Arch Linux ARM aarch64) | `nbmodes-ic8tem-<versione>-…-<arch>.pkg.tar.zst` | `sudo pacman -U` seguito dal nome del file; tutto in `/opt/nbmodes-ic8tem`, con Qt 5.15 e Hamlib 4.7 propri |
| Arch, versione portatile | `nbmodes-ic8tem-<versione>-<arch>-portatile.tar.gz` | estrai l'archivio e avvia `./nbmodes.sh`; le librerie di sistema necessarie sono elencate in `LEGGIMI.txt` |
| macOS con Apple Silicon (M1 e successivi), macOS 11 o più nuovo | `NBMODES-IC8TEM-<versione>-macos-arm64.dmg` | apri il .dmg e trascina l'app nella cartella Applicazioni |
| macOS con Intel, macOS 10.13 o più nuovo | `NBMODES-IC8TEM-<versione>-macos-x86_64.dmg` | come sopra |

> **Linux, porta seriale del CAT.** Su Arch l'utente deve stare nel gruppo `uucp`:
> `sudo usermod -aG uucp $USER`, poi esci e rientra nella sessione.
>
> **macOS, prima apertura.** NBMODES non ha il certificato di Apple, quindi macOS blocca la prima apertura di ogni
> versione scaricata. Non è un guasto: va autorizzato una volta. Copia l'app in Applicazioni e aprila da lì, non dal .dmg.
>
> - **macOS 15 (Sequoia) e successivi**, anche 26 e 27: apri l'app con un doppio clic e nell'avviso premi **Fine**, non
>   «Sposta nel Cestino». Poi menu Apple › **Impostazioni di Sistema** › **Privacy e Sicurezza**, scorri fino a
>   **Sicurezza**, premi **Apri comunque** e conferma con la password del Mac. Il pulsante resta circa un'ora: se non c'è,
>   riprova ad aprire l'app.
> - **macOS da 10.13 a 14 (Sonoma)**: nel Finder, in Applicazioni, clic destro sull'app › **Apri** › **Apri**. Se «Apri»
>   non c'è, premi **Apri comunque** in Preferenze di Sistema › Sicurezza e Privacy › Generali (macOS 13 e 14:
>   Impostazioni di Sistema › Privacy e Sicurezza).
>
> Se macOS dice che l'app è **danneggiata**, scarica di nuovo il .dmg. Se lo dice ancora, dal Terminale:
> `xattr -dr com.apple.quarantine /Applications/NBMODES-IC8TEM.app`
>
> **macOS, microfono.** Per macOS anche la scheda audio della radio è un microfono: quando chiede il permesso rispondi di
> sì, altrimenti NBMODES non riceve niente. Si cambia dopo in Privacy e Sicurezza › **Microfono** (fino a macOS 12:
> Sicurezza e Privacy › Privacy › **Microfono**). Dopo un aggiornamento macOS può chiederlo di nuovo.

### Aggiornamenti su Linux dal gestore della distribuzione

Su Linux NBMODES non si aggiorna da solo come su Windows. Basta però aggiungere **una volta** il repository di NBMODES:
dopo, le versioni nuove compaiono nel gestore aggiornamenti della distribuzione (Update Manager di Ubuntu e Mint,
Aggiornamenti software, Pamac) insieme agli altri programmi. La pagina <https://ic8tem.github.io/NBMODES-IC8TEM/>
riporta gli stessi comandi, la versione presente nel repository e l'impronta della chiave.

**Ubuntu, Linux Mint, Debian e derivate (apt).** Apri un terminale e incolla una riga alla volta:

```bash
sudo install -d -m 0755 /etc/apt/keyrings
curl -fsSL https://ic8tem.github.io/NBMODES-IC8TEM/apt/nbmodes-ic8tem.gpg | sudo tee /etc/apt/keyrings/nbmodes-ic8tem.gpg > /dev/null
printf 'Types: deb\nURIs: https://ic8tem.github.io/NBMODES-IC8TEM/apt\nSuites: stable\nComponents: main\nArchitectures: amd64\nSigned-By: /etc/apt/keyrings/nbmodes-ic8tem.gpg\n' | sudo tee /etc/apt/sources.list.d/nbmodes-ic8tem.sources
sudo apt update
sudo apt install nbmodes-ic8tem
```

Se `curl` manca: `sudo apt install curl`. Se hai già installato il .deb a mano, `apt install` lo tiene e da lì in poi
lo aggiorna. Il file `.sources` funziona da Ubuntu 20.04 e Mint 20 in avanti. Sui sistemi più vecchi usa al suo posto
una riga in `/etc/apt/sources.list.d/nbmodes-ic8tem.list`:

```bash
echo "deb [arch=amd64 signed-by=/etc/apt/keyrings/nbmodes-ic8tem.gpg] https://ic8tem.github.io/NBMODES-IC8TEM/apt stable main" | sudo tee /etc/apt/sources.list.d/nbmodes-ic8tem.list
```

Da quel momento gli aggiornamenti arrivano con Update Manager oppure con `sudo apt update && sudo apt upgrade`.

**Arch Linux, Manjaro, EndeavourOS (pacman).** L'impronta della chiave è nella pagina del repository: scrivila al posto
di `IMPRONTA`.

```bash
curl -fsSL https://ic8tem.github.io/NBMODES-IC8TEM/apt/nbmodes-ic8tem.asc | sudo pacman-key --add -
sudo pacman-key --lsign-key IMPRONTA
printf '\n[nbmodes-ic8tem]\nSigLevel = Required DatabaseRequired\nServer = https://ic8tem.github.io/NBMODES-IC8TEM/arch/$arch\n' | sudo tee -a /etc/pacman.conf
sudo pacman -Syu nbmodes-ic8tem
```

Poi gli aggiornamenti arrivano con `sudo pacman -Syu` oppure con Pamac. Il repository ha solo il pacchetto x86_64:
chi usa Arch Linux ARM continua a installare a mano il file della release.

**AppImage.** Si aggiorna con **AppImageUpdate** o con **Gear Lever**, che scaricano solo le parti cambiate. Le AppImage
fino alla 1.12.0 non hanno l'informazione di aggiornamento: la versione successiva va scaricata a mano una volta.

Nella finestra **Aiuto › Aggiornamenti automatici…** NBMODES riconosce da dove l'hai installato e ti dice chi lo
aggiorna. Non scarica niente e non tocca `/opt/nbmodes-ic8tem`, quindi non si scontra mai con apt o pacman.

## Il collaudo automatico (Test di collaudo)

La prima volta che apri **ogni versione nuova**, dopo circa 8 secondi NBMODES fa da solo un piccolo controllo
dell'impianto. **Non trasmette mai** e non cambia nulla: legge e prova soltanto. Controlla:

- che le sue cartelle di lavoro siano scrivibili;
- che ci sia il file `CALL3.TXT` (se manca, ti dice di scaricarlo da **File › Liste e database**);
- che il decoder sia presente accanto al programma;
- che le schede audio scelte (ingresso e uscita) siano collegate e accettino 48 kHz a 16 bit (con l'audio TCI della radio
  questo passo è considerato a posto);
- che nelle Impostazioni sia scelta una radio per il CAT (controlla solo la scelta, non apre la porta);
- che il PC trovi in rete i servizi usati (LoTW, PSK Reporter, l'elenco dei paesi): controlla solo che il loro nome
  venga trovato, senza collegarsi.

**Cosa vedi:** se è tutto a posto, niente. Se c'è qualcosa da sistemare, compare un riquadro rosso nella finestra
principale con «Test di collaudo: N OK, M avvisi» e l'elenco dei problemi. Ogni riga del controllo finisce nel registro
dettagliato con la parola `COLLAUDO`: è quella che chi ti aiuta ti chiederà di mandare.

Puoi rifare il controllo quando vuoi da **Strumenti › Prove e confronti › Test di collaudo**: questa volta alla fine
compare una finestra con il riepilogo.

**Esempio.** IK0NHT aggiorna NBMODES alla versione nuova, ma ha lasciato staccata l'interfaccia audio USB. Dopo circa
8 secondi il riquadro rosso dice per esempio «ingresso audio: «USB Audio CODEC» non è collegata». Ricollega
l'interfaccia, controlla la scheda in **File › Impostazioni › Audio** e rifà il test da **Strumenti › Prove e confronti ›
Test di collaudo**: ora è tutto OK.

## La schermata di avvio e la finestra principale al primo avvio

Mentre NBMODES parte compare la **schermata di avvio**. Se spunti **Non mostrare più** non la vedi più, ma dalla 1.11.0
ricompare **una volta a ogni versione nuova**. Ora la casella prende sempre il clic: la schermata si nasconde da sola
quando si apre una finestra che chiede una risposta. Per rivederla quando vuoi: **☰ › Aiuto › Mostra di nuovo la
schermata d'avvio** (compare al prossimo avvio).

**Le novità, una volta sola.** Al primo avvio di una versione nuova compare anche una finestrella con le novità, col
pulsante **Apri il manuale**. Non ricompare finché non esce un'altra versione, non compare mai insieme alla finestra
di benvenuto del primo avvio (in quel caso aspetta l'avvio dopo) e non compare mai con `--force-setup`.

Al primo avvio (quando non c'è ancora una posizione salvata) la finestra principale si apre **ingrandita** a tutto
schermo. Dopo si riapre com'era alla chiusura.

## La finestra di benvenuto (primo avvio)

Al primo avvio, circa 2 secondi e mezzo dopo l'apertura, compare la finestra **«Benvenuto in NBMODES-IC8TEM»**. Ti guida
nelle tre cose da fare subito: portare il log, portare le impostazioni, controllare stazione e audio.

### 1. Importare il log

Il log di NBMODES parte **vuoto**. Se importi i QSO dal tuo log di stazione, il «già lavorato» e i colori delle
decodifiche sono giusti fin dal primo minuto. Nella finestra ci sono tre pulsanti:

- **Importa da QLog**
- **Importa da Log4OM**
- **Importa da file ADIF** (va bene per qualsiasi programma di log che sappia esportare in ADIF)

Il database dell'altro programma viene **solo letto**, mai modificato. Altre sorgenti (KLog, PyQSO, CQRLOG, un altro log
SQLite) si trovano dopo in **File › Log › Importa QSO**.

Di **CQRLOG** ci sono due casi. Dalla versione 4.0 il log è un file `.cqrlog`: usa **Da un altro log SQLite…** e scegli quel
file. Fino alla 3.x il log sta in MySQL: usa **Da CQRLOG…** con CQRLOG aperto oppure, se non si collega, esporta un ADIF.

> **Se hai già importato con la 1.17.0 o una versione prima.** Da CQRLOG e da un altro log SQLite potevano arrivare giorno e ora
> sbagliati: togli quei QSO dal log prima di reimportarli, altrimenti li trovi doppi. Da Log4OM la frequenza era sbagliata (14074 MHz invece di 14.074):
> reimportando non nascono doppioni, ma i QSO già nel log tengono la frequenza di prima.

I QSO senza banda la prendono dalla frequenza (dalla 1.19.0). Se manca anche la frequenza il QSO si salta, e il messaggio finale
dice quanti sono.

Sotto c'è **Usa l'ADIF di un altro programma senza copiarlo…**: NBMODES legge il log di WSJT-X, JTDX, MSHV o di
stazione e lo conta per il «già lavorato», senza portarlo nel proprio log. È una scelta: se non ti serve, non toccarlo. Vedi
**Registro e LoTW** nel capitolo delle impostazioni.

### 2. Importare le impostazioni da WSJT-X, JTDX o MSHV

Se sul PC ci sono WSJT-X, JTDX o MSHV, la finestra lo dice («Impostazioni di altri programmi trovate su questo
computer: …») e mostra il pulsante **Importa impostazioni da WSJT-X / JTDX / MSHV**. Puoi prendere nominativo,
locatore, audio, radio (CAT) e UDP.

1. Premi **Importa impostazioni da WSJT-X / JTDX / MSHV**.
2. Scegli dalla tendina in alto il programma da cui importare (oppure **Altro file .ini…** o **Cartella MSHV…**).
3. Guarda la tabella (colonne **Parametro**, **NBMODES ora**, **Importato**, **Nota**): per ogni voce vedi il valore
   di adesso e quello che verrebbe importato. Sono spuntate solo le voci sicure e diverse; togli la spunta a quello che
   non vuoi.
4. Premi **Importa le voci scelte**. Nominativo, locatore, audio, radio (CAT) e UDP **non sono ancora salvati**:
   finiscono già scritti nelle Impostazioni. Alcune voci (per esempio i gruppi di impostazioni di JTDX) vengono invece
   salvate subito o messe da parte per il prossimo avvio: il messaggio finale dice quali.
5. Premi **Apri le impostazioni** nella finestra di benvenuto, controlla i valori e premi **OK** per tenerli.

I file degli altri programmi vengono prima copiati e poi letti dalla copia: non si cancella e non si sposta nulla.

**Più configurazioni di WSJT-X (dalla 1.19.0).** Se in WSJT-X hai più configurazioni, premi **Configurazioni come profili…**: un
elenco le mostra con nominativo, radio e ingresso audio. Quelle che spunti diventano **profili completi** di NBMODES, ognuno con la
sua radio, audio, nominativo, UDP, modo e frequenza; colori, filtri e il resto si copiano dal profilo in uso, che non cambia. La
prima volta che ne usi uno controlla radio e PTT nelle Impostazioni.

**Cosa si prende da JTDX (dalla 1.11.0).** Oltre a nominativo, locatore (anche a 8 caratteri), audio, radio e UDP:

- **tutte e due le serie di colori** di JTDX, quella chiara e quella scura, che vanno nelle serie «tema chiaro» e «tema
  scuro» di **Impostazioni › Notifiche**, con la casella **RR73/73**;
  se in JTDX il «già lavorato» era ancora il verde di serie, nella serie scura si schiarisce, perché sul nero non si leggeva
  (dalla 1.19.0). Un colore scelto da te resta com'è;
- i filtri «nascondi messaggi» **liberi**, **contest** e **telemetria** e «nascondi il mio continente» (che accende i
  Filtri solo se non ne avevi già preparati altri);
- le liste **Wanted** di JTDX (nominativi, prefissi con `*`, locatori), che si aggiungono ai **Ricercati** al riavvio
  senza togliere quelli che avevi, con «togli dopo il log»;
- i **paesi Wanted** di JTDX: ogni prefisso diventa il nome del paese dal cty.dat, anche le entità WAE (IS0 Sardegna,
  IT9 Sicilia); i prefissi con l'asterisco («*IT9», «*TA1») ora si riconoscono;
- i filtri di JTDX che **nascondono** nominativi o paesi, ma solo se in JTDX erano accesi: i nominativi vanno
  nell'**elenco esclusi** (e si accende **Nascondi le stazioni dell'elenco esclusi**, ma solo se l'elenco era vuoto: se aveva già dei nominativi lo accendi tu), i paesi nella riga **nascondi** del **DXCC** nella finestra Filtri; le entità
  che sono solo WAE si scartano e il riepilogo lo dice;
- «nascondi i messaggi trasmessi» di JTDX, che accende **Nascondi le TX interrotte**;
- il numero di passate FT8 (da 1 a 3): vale `NFT8Passes` di JTDX (da rc8), oppure `NFT8Cycles` nei file delle versioni
  precedenti;
- dal decoder, oltre alle passate: modo in uso (FT8, FT4…), profondità, numero di thread di FT8, **Sensibilità del
  decoder** e **Sensibilità della frequenza RX QSO**, ricerca a banda larga del nominativo DX, duplicati FT8 nascosti,
  **SWL**, **Decodifica dopo il ritardo EME** e decodifica solo dentro il filtro RX della radio (riga **JTDX:
  Decodificatore** della tabella);
- con l'audio TCI di JTDX si accendono insieme **Audio RX via TCI** e **Audio TX via TCI** (prima la radio non
  modulava).

Non si prendono: password, token e chiavi; gli avvisi sonori, perché NBMODES non suona mai (vedi «Bip e avvisi sonori» nel
capitolo **Colori, notifiche e filtri**); gli stati «Wanted»; il filtro di parole; «solo CQ», le bande a orario, le
regole di risposta automatica, i profili contest e le altre impostazioni del decoder di JTDX (per esempio
`Aggressive` e `nTrials`, che hanno una scala diversa). Nel registro dettagliato una riga dice quante chiavi c'erano nel
file, quante sono state importate e quante ignorate. I valori scartati si leggono fermando il mouse sulla riga
**Valori JTDX fuori dall'intervallo di NBMODES** della finestra; per i paesi c'è scritto anche il perché. Quello che devi
accendere tu (i Filtri, l'elenco esclusi) è scritto col ⚠ nella riga del suo gruppo (dalla versione dopo la 1.12.0, nella
lingua del programma).

> **Attenzione:** se chiudi la finestra di benvenuto con **Più tardi**, i valori importati che dovevano finire nelle
> Impostazioni vengono scartati.
> L'importazione resta comunque disponibile in **File › Importa impostazioni da WSJT-X / JTDX / MSHV…**.
> Quando premi OK nelle Impostazioni la radio si ricollega: controlla il PTT prima di trasmettere.

### 3. Controllare nominativo, locatore, radio e audio

- Se non è stata scelta nessuna scheda audio di ingresso, la finestra mostra un avviso: senza audio non si decodifica.
  La scheda si sceglie in **Impostazioni › Audio** (oppure si usa l'audio TCI della radio).
- Il pulsante **Apri le impostazioni** apre subito le Impostazioni per completare nominativo, locatore, radio (CAT) e
  audio.
- **Più tardi** chiude la finestra: potrai fare tutto dopo.

In fondo alla finestra c'è anche un promemoria sulle **istanze multiple** (vedi «Più radio sullo stesso PC» qui sotto).

> **Per rivedere la finestra di benvenuto** avvia il programma con `--force-setup` (per esempio
> `nbmodes.exe --force-setup`). Non cancella niente: riapre solo questa finestra, una volta.

## Riconfigurazione guidata

**Dove:** **File › Riconfigurazione guidata…**

**A cosa serve:** a ripassare tutte le impostazioni importanti, in ordine, senza dimenticarne una. Utile dopo aver
cambiato radio, interfaccia audio o PC.

La guida ha sei passi. Ogni passo è una piccola finestra «Riconfigurazione guidata — passo N di 6»:

| Passo | Cosa controllare | Scheda che si apre |
|---|---|---|
| 1. Nominativo e locatore | il tuo nominativo e il locatore Maidenhead | Generale |
| 2. Schede audio | schede audio in ingresso e in uscita, frequenza di campionamento | Audio |
| 3. Radio e CAT | modello della radio, porta CAT, metodo del PTT | Radio |
| 4. Bande e frequenze | frequenze di lavoro e bande che usi | Frequenze |
| 5. Avanzate (facoltativo) | attività operative speciali, decodifica, display a cascata | Avanzate |
| 6. Importa il tuo log (facoltativo) | QSO da un altro log, per un «già lavorato» giusto | importazione ADIF |

Fino alla 1.12.0 il passo 5 apriva per errore la scheda **Notifiche**.

Come si usa:

1. Premi **Apri le impostazioni…** (all'ultimo passo **Importa QSO…**): si apre la scheda del passo.
2. Controlla, correggi e chiudi con **OK**. Torni allo stesso passo.
3. Premi **Prossimo** per andare avanti, **Indietro** per tornare, **Fine** all'ultimo passo. **Annulla** esce in
   qualsiasi momento.

## Più radio sullo stesso PC: le istanze

Se hai più radio o più impianti (per esempio HF, VHF/UHF e QO-100 con l'SDR) puoi aprire **più NBMODES insieme**, uno
per radio. Ognuno ha le sue impostazioni, il suo log e il suo colore.

1. Crea un secondo collegamento a NBMODES sul desktop.
2. Nelle proprietà del collegamento aggiungi in fondo alla destinazione `--rig-name=NOME` (oppure `-r "NOME"`), per
   esempio `nbmodes.exe -r "IC-9700"`. Il nome non può contenere
   `\ / , : * ? " < > |`.
3. Avvia quel collegamento: la prima volta parte come un programma nuovo, con la sua finestra di benvenuto.

Se apri NBMODES quando è già aperto, ti chiede lui il nome della seconda istanza. Dalla 1.18.0, se il nome non va o se
quell'istanza è già aperta, la finestra lo dice e puoi riscriverlo (prima il programma si chiudeva senza avvisare).

Il nome dell'istanza si vede nella fascia delle viste compatta e MSHV, con un pallino del suo colore. Il colore si
sceglie in **Vista › Colore dell'istanza…**.

> **Istanze o profili?** Un'istanza è un secondo programma: serve per usare **due radio insieme**. Se le usi una per
> volta basta un **profilo completo** (radio, audio e tutte le impostazioni); se cambia solo il nominativo (casa,
> portatile, club) con la stessa radio, usa i **sottoprofili**. Sono descritti qui sotto: non aprono un secondo programma,
> cosa che conta sui PC con 4 GB di RAM.

## Controllare l'installazione senza aprire il programma

Alcuni parametri di avvio aiutano a capire dove NBMODES tiene i suoi file, senza aprire la finestra principale:

- `nbmodes.exe --version` scrive la versione;
- `nbmodes.exe --view-cfg` dice dove stanno impostazioni (.ini), log, rapporti di crash, `CALL3.TXT`, quale radio,
  nominativo e locatore sono impostati e quali porte seriali ci sono;
- `nbmodes.exe --check` controlla la stazione (porte COM, schede audio, altri programmi radio, orologio di Windows) e
  legge soltanto.

Per un'altra istanza aggiungi `--rig-name=NOME`. Se rimandi l'uscita in un file (`nbmodes.exe --version > versione.txt`)
il testo va nel file. I dettagli sono nel capitolo «Strumenti di controllo».

## Errori comuni all'installazione

- **NBMODES non parte e Windows dice che manca una DLL (Windows 7 o 8.1 a 64 bit):** manca la Universal C Runtime.
  Installa KB2999226 o il Visual C++ Redistributable 2015-2022 x64, oppure usa il pacchetto a 32 bit.
- **Nessuna decodifica dopo il primo avvio:** quasi sempre è la scheda audio di ingresso non scelta o sbagliata. Guarda
  la riga **Audio** della scheda **Stato** e il riquadro rosso.
- **Ho premuto «Più tardi» e le impostazioni importate sono sparite:** è voluto. Rifai **File › Importa impostazioni da
  WSJT-X / JTDX / MSHV…** e questa volta conferma con OK nelle Impostazioni.
- **«Già lavorato» sbagliato:** il log di NBMODES parte vuoto. Importa il tuo log da **File › Log › Importa QSO**.

## Profili di stazione

I profili fanno passare la stazione da una situazione a un'altra con un clic. Sono di **due tipi**, nello stesso menu:

| | «Nominativo e locatore» (sottoprofili, dalla 1.10.0) | «Radio, audio e impostazioni» (profili completi, dalla 1.13.0) |
|---|---|---|
| Cosa cambia | **solo** nominativo e locatore | **tutto**: radio, CAT, audio, modo, ogni impostazione, e anche nominativo e locatore |
| La finestra | resta aperta: il cambio è immediato | si chiude e si riapre in qualche secondo |
| Le decodifiche a video | restano | restano |
| Quando usarlo | stessa radio, nominativi diversi (casa, /P, club) | radio o schede audio diverse, una per volta |

Il menu è lo stesso dappertutto: la pillola del profilo nella barra blu, il pulsante col nome del profilo e «▾», la
tendina e **☰ › Profili**. Per usare due radio **insieme** servono due istanze (vedi «Più radio sullo stesso PC: le
istanze»).

## Sottoprofili per nominativo (novità della 1.10.0)

**A cosa servono.** Se usi la stessa radio con più nominativi — il tuo di casa e quello portatile (IC8TEM e IC8TEM/P),
oppure il tuo e quello di un club — con un clic passi da uno all'altro. Ogni sottoprofilo ha tre dati: **nome**,
**nominativo** e **locatore**. Tutto il resto (radio, audio, CAT, colori, filtri, opzioni di decodifica) resta com'è.

**La cosa più comoda:** il cambio non ricrea la finestra. Le righe già presenti in Attività di banda restano dove sono,
la ricezione non si ferma e non devi aspettare la fine del periodo.

### Dove si trovano

Dipende dalla vista che usi:

| Vista | Come si presentano | Come si cambia |
|---|---|---|
| **Vista normale** | dalla 1.11.0 una **pillola col nome del profilo e «▾»** nella barra blu in alto, subito dopo il titolo, con il pulsante **«+»** accanto (la riga «Profili» con le linguette non c'è più). Se la barra blu è troppo stretta (finestra sotto circa 900 pixel) la pillola lascia il posto a un pulsante col nome del profilo nella striscia in basso, accanto a «Segnala problema» | dal menu della pillola o del pulsante |
| **Vista compatta** | una **tendina** nella fascia in alto, se c'è spazio, e (dalla 1.11.0) un **pulsante col nome del profilo e «▾»** nella fascia in basso; la fascia si nasconde solo nelle finestre molto basse (per esempio 1366×768 con Windows al 125%) e lì resta **☰ › Profili** | dalla tendina o dal menu del pulsante |
| **Vista JTDX** | la **pillola del profilo** nella barra blu in alto, come nella vista normale; se non c'è posto, un **pulsante col nome del profilo e «▾»** nella barra di stato in basso | dal menu della pillola o del pulsante |
| **Vista MSHV** | la tendina nella fascia in alto, se c'è spazio; la fascia in basso, col pulsante, in questa vista non c'è | dalla tendina, o da **☰ › Profili** |
| **Vista 1024** | la tendina nella fascia in alto solo se c'è spazio (a 1024×768 non c'è); la fascia in basso, col pulsante, in questa vista non si vede | da **☰ › Profili**, o dalla tendina |
| **Bande e modi a destra** | la pillola nella barra blu, come nella vista normale | dal menu della pillola |

Sulla pillola e sul pulsante col nome il fumetto dice «Profilo: …» col profilo attivo; i nomi più lunghi di 14 caratteri sul pulsante sono accorciati.

Sempre, in ogni vista, i profili si scelgono anche da **☰ › Profili**.

Nel menu, sotto il titolo **«Nominativo e locatore»**, ci sono i sottoprofili (la spunta è su quello attivo) e tre voci: **Nuovo
profilo…**, **Modifica questo profilo…** e **Elimina questo profilo…** (quest'ultima solo se i profili sono almeno due). Più in
basso, sotto **«Radio, audio e impostazioni»**, ci sono i profili completi, descritti più avanti. Se i profili completi sono più di
uno, la pillola e il pulsante mostrano tutti e due i nomi, per esempio «Portatile · IC-9700».

### Il primo profilo

Non devi crearlo tu. Al primo avvio della 1.10.0 NBMODES crea un profilo solo, con il nominativo e il locatore che hai
nelle Impostazioni; il nome del profilo è il nominativo stesso (oppure «Profilo 1» se il nominativo è ancora vuoto).

### Creare un sottoprofilo

1. Nella vista normale e nella vista JTDX premi **«+»** accanto alla pillola del profilo nella barra blu (fumetto:
   «Nuovo profilo: nome, nominativo e locatore»). Altrimenti apri la tendina (o il menu della pillola o del pulsante col
   nome del profilo) e scegli **Nuovo profilo…**.
2. Si apre la finestra **«Nuovo profilo»** con tre caselle:
   - **Nome**: come vuoi chiamarlo (per esempio «Portatile»). Deve essere diverso dagli altri, anche solo per maiuscole e
     minuscole.
   - **Nominativo**: da 3 a 12 caratteri; lettere, cifre e «/» (la «/» non all'inizio né alla fine). Deve contenere
     almeno una lettera e una cifra.
   - **Locatore**: 4, 6, 8 o 10 caratteri (JN35, JN35ab, …). Non può restare vuoto.
   Dalla 1.18.0 nominativo e locatore sono già scritti: cambia quello che serve.
3. Premi **OK**. Il profilo nuovo compare nel menu della pillola (e nella tendina e nel menu del pulsante col nome del
   profilo) ma **non diventa attivo** da solo: per usarlo sceglilo dall'elenco.

Il nominativo viene scritto in maiuscolo e il locatore nella forma giusta (JN35ab) anche se lo scrivi in modo diverso.

**Vuoi un profilo per un'altra radio** (per esempio «IC-9700» e «FTDX-10»)? Non è questo: qui cambiano solo nominativo e
locatore. Dalla 1.18.0 il pulsante **Profilo per un'altra radio…** della stessa finestra ti porta alla creazione di un
**profilo completo**, col nome già scritto (vedi «Profili completi» più avanti).

Se qualcosa non va, sotto le caselle compare in rosso il motivo e la finestra resta aperta:

| Messaggio | Cosa fare |
|---|---|
| «Scrivi un nome.» | dai un nome al profilo |
| «Questo nome è già usato.» | scegli un nome diverso |
| «Scrivi un nominativo valido.» | controlla lunghezza (da 3 a 12) e caratteri del nominativo |
| «Scrivi un locatore come JN35 o JN35ab.» | scrivi un locatore completo di 4, 6, 8 o 10 caratteri |
| «Il profilo … ha già questo nominativo e questo locatore.» | cambia nominativo o locatore; per un'altra radio premi **Profilo per un'altra radio…** |

### Cambiare profilo

1. Assicurati di non essere in trasmissione e di non avere un QSO a metà (vedi la tabella qui sotto).
2. Apri il menu della pillola del profilo (o la tendina, o il menu del pulsante col nome del profilo) e scegli il profilo.
3. La pillola mostra il nome nuovo: da questo momento nominativo e locatore sono quelli del profilo.

Nel registro dettagliato resta una riga `PROFILO: cambio a …, le decodifiche restano`.

### Quando il cambio è rifiutato

Cambiare nominativo a metà di un QSO lo rovinerebbe. Per questo, se NBMODES è occupato, il cambio viene rifiutato e una
finestra **«Profili»** ne dice il motivo. Il profilo attivo resta quello di prima.

| Messaggio | Perché | Cosa fare |
|---|---|---|
| «Ferma la trasmissione prima di cambiare profilo» | stai trasmettendo | aspetta la fine della trasmissione o premi Ferma TX |
| «Spegni Abilita TX e Tune prima di cambiare profilo» | Abilita TX o Accorda sono accesi | spegnili |
| «C'è un QSO in corso: chiudilo o svuota il nominativo DX prima di cambiare profilo» | il QSO è andato oltre la chiamata e c'è un nominativo DX | finisci il QSO oppure svuota la casella Nominativo DX |
| «Chiudi la finestra Log QSO prima di cambiare profilo» | la finestra Log QSO è aperta | registra o chiudi la finestra |
| «Registra il QSO finito prima di cambiare profilo» | c'è un QSO concluso che aspetta di andare a log | registralo |

Se le cause sono più di una, la finestra dice la prima, nell'ordine della tabella: durante un QSO, con Abilita TX
acceso, compare prima «Spegni Abilita TX e Tune…».

La stessa regola vale se modifichi o elimini il profilo **attivo**. Se la finestra di modifica era già aperta e nel
frattempo è partita una trasmissione o un QSO, alla conferma compare il motivo seguito da «Le tue modifiche non sono
state salvate.»: riapri la modifica più tardi.

Un profilo **non attivo** si può invece modificare o eliminare in qualsiasi momento: non tocca il nominativo in uso.

### Modificare o eliminare un profilo

- In ogni vista: dal menu della pillola, dalla tendina o dal menu del pulsante col nome del profilo, **Modifica questo profilo…** o **Elimina questo
  profilo…** (agiscono sul profilo attivo).

**Modifica** apre la finestra **«Modifica profilo»** con le stesse tre caselle e le stesse regole di prima. Se cambi
nominativo o locatore del profilo attivo, valgono subito.

**Elimina** chiede conferma («Eliminare il profilo …?»). L'ultimo profilo rimasto non si può eliminare (nei menu la voce non c'è). Se elimini il profilo attivo, diventa attivo quello
che prende il suo posto nell'elenco (o l'ultimo).

### Cosa succede quando cambi profilo

| Cosa | Cosa succede |
|---|---|
| Nominativo e locatore | cambiano come se li avessi scritti nelle Impostazioni e premuto OK |
| Messaggi Tx | vengono rifatti con il nominativo e il locatore nuovi: con la casella Nominativo DX vuota si rifà il CQ di Tx6, con un nominativo DX si rifanno i messaggi standard Tx1-Tx6 |
| Decodifiche in Attività di banda e Frequenza RX | restano dove sono |
| Spot per PSK Reporter già in coda | partono prima, ancora col nominativo vecchio |
| DX cluster | se è collegato si ricollega col nominativo nuovo, e gli spot escono con quello (dalla 1.17.0) |
| Multi Answer | coda e slot si **azzerano**: chi chiamava il nominativo vecchio non riceve risposta dal nominativo nuovo |
| Protezione dai doppioni nel log (log automatico e Multi Answer) | è tenuta **per nominativo**: un secondo QSO con la stessa stazione fatto col nominativo nuovo va a log normalmente |
| Solo il locatore cambia, il nominativo no | si aggiorna il locatore; Multi Answer e protezioni dai doppioni non vengono toccate |
| Radio, audio, CAT, colori, filtri, decodifica | non cambiano |

Vale anche al contrario: se cambi nominativo o locatore in **File › Impostazioni › Generale**, il profilo attivo li
**segue** da solo e la pillola si aggiorna.

### Log, Club Log e «già lavorato»

- Il file del log (ADIF) è **uno solo** per tutti i profili. Ogni QSO però porta il nominativo con cui l'hai fatto, nel
  campo ADIF `STATION_CALLSIGN`.
- Se in **File › Impostazioni › Generale** è spuntata **«Usa il nominativo attuale»** (riquadro «Filtro del log»), il
  «già lavorato» conta solo i QSO fatti con il nominativo in uso: al cambio di profilo i colori seguono il nominativo
  nuovo.
- **Club Log:** ogni QSO viene mandato con il suo nominativo. Se Club Log rifiuta i QSO di un nominativo che non è nel
  tuo account (errore 403), l'invio si ferma come sempre e l'avviso dice di quale nominativo si tratta: «Club Log ha
  rifiutato i QSO di …: controlla che il nominativo sia nel tuo account o le credenziali».

> **Non ancora nella 1.10.0:** un file ADIF separato per ogni profilo e l'invio a Club Log e LoTW con credenziali
> diverse per profilo. Per ora il sottoprofilo cambia solo nominativo e locatore.

### Esempio: IC8TEM e IC8TEM/P

IC8TEM usa la stessa radio a casa e in portatile.

1. Al primo avvio trova già un profilo **IC8TEM** con il locatore di casa.
2. Preme **«+»** e crea il profilo: Nome «Portatile», Nominativo `IC8TEM/P`, Locatore quello del posto dove va
   (per esempio `JN70ab`, locatore di esempio).
3. Arrivato in portatile, sceglie **Portatile** dal menu della pillola del profilo. Il CQ di Tx6 viene rifatto subito con IC8TEM/P e i
   QSO vanno a log con `STATION_CALLSIGN` IC8TEM/P.
4. Un'ora dopo ha appena chiamato K1ABC e il QSO è a metà: prova a tornare a **IC8TEM** e NBMODES risponde «Spegni
   Abilita TX e Tune prima di cambiare profilo». Spento Abilita TX, il messaggio diventa «C'è un QSO in corso:
   chiudilo o svuota il nominativo DX prima di cambiare profilo». Finisce il QSO, lo registra, poi cambia.
5. Le righe decodificate prima del cambio sono ancora in Attività di banda.

Lo stesso schema vale per un club: un profilo «Casa» con il tuo nominativo e un profilo «Sezione» con quello della
stazione del club.

### Errori comuni con i sottoprofili

- **«Ho creato il profilo ma il nominativo non è cambiato»:** creare un profilo non lo attiva. Sceglilo dal menu della
  pillola del profilo.
- **«Nella vista compatta non vedo la tendina»:** la fascia è troppo stretta e la tendina ha ceduto il posto. Usa il
  pulsante col nome del profilo nella fascia in basso (dalla 1.11.0) o **☰ › Profili**, che c'è sempre.
- **«Non trovo più la riga Profili con le linguette»:** dalla 1.11.0 il profilo si sceglie dalla pillola col suo nome
  nella barra blu in alto, subito dopo il titolo.
- **«Non vedo la pillola del profilo»:** la finestra è troppo stretta. Il pulsante col nome del profilo è in basso
  (barra di stato nella vista JTDX, striscia in basso nella vista normale); in ogni caso c'è **☰ › Profili**.
- **«Il cambio è rifiutato anche se non sto trasmettendo»:** probabilmente è acceso Abilita TX, oppure è aperta la
  finestra Log QSO, oppure c'è un nominativo DX con il QSO a metà. Leggi il motivo nella finestra «Profili».
- **«Mi aspettavo radio e audio diversi»:** i sottoprofili non li cambiano. Usa un profilo completo, nel gruppo «Radio,
  audio e impostazioni» dello stesso menu.

## Profili completi: radio, audio e impostazioni (novità della 1.13.0)

**A cosa servono.** Se usi più radio o più schede audio, **una per volta**, ogni profilo completo tiene tutto di una
stazione: radio e CAT, audio, SDR, modo e frequenza, colori, filtri, decodifica, nominativo e locatore. Con un clic passi
dall'uno all'altro senza rifare le impostazioni. Sono le configurazioni di WSJT-X, tornate nel menu dei profili (voce 650,
chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB).

**Se ne avevi già** (fatte con una versione vecchia di NBMODES, o arrivate col file delle impostazioni di WSJT-X) le trovi
tutte nel menu, sotto **«Radio, audio e impostazioni»**, col loro nome. Non devi rifare niente.

### Creare un profilo completo

1. Apri il menu dei profili (la pillola, il pulsante «▾» o **☰ › Profili**) e scegli **Nuovo, rinomina, elimina…**.
2. Premi **Nuovo…** e scrivi il nome, per esempio «IC-9700». Il profilo nuovo è una **copia** di quello in uso.
3. Lascia la spunta su **«Passaci subito, poi scegli la sua radio e il suo audio nelle Impostazioni»** e premi **OK**.
4. Quando la finestra è di nuovo aperta vai in **File › Impostazioni**, scegli radio, porta e schede audio, poi premi
   **OK**. Da qui in poi quello che cambi nelle Impostazioni vale solo per questo profilo.

### Trasformare un sottoprofilo in un profilo per una radio

Un sottoprofilo cambia **solo** nominativo e locatore, anche se lo hai chiamato «IC-9700»: radio e audio restano gli
stessi. Se ne hai fatto uno per ogni radio (è successo a DK5EW, voce 845):

1. Passa al sottoprofilo della radio che ti interessa.
2. Apri il menu dei profili, col clic sinistro o col **tasto destro**, e scegli **Trasforma in profilo per una radio…**.
3. Il nome è già scritto: premi **OK**. Il profilo nuovo è una copia di com'è adesso NBMODES; scegli la sua radio e il suo
   audio nelle Impostazioni.
4. Ripeti per l'altra radio.

Registro, QSO da mandare a QRZ, Club Log o Wavelog e password restano come sono. Il sottoprofilo esce dall'elenco; se era
l'ultimo con quel nominativo resta, col nominativo per nome.

**L'avviso nelle Impostazioni.** Se hai due o più sottoprofili e un solo profilo completo, la prima volta che cambi radio,
porta CAT, PTT o scheda audio NBMODES ti ricorda che valgono per tutti i sottoprofili. Da lì **Trasforma in profilo per una
radio…** dà un profilo suo alla radio appena scelta e rimette al profilo di prima la radio e l'audio che aveva. **Lascia
così** non cambia niente. L'avviso esce una volta sola, mai in trasmissione o durante un QSO.

### Passare da un profilo completo all'altro

Scegli il nome nel menu, sotto **«Radio, audio e impostazioni»**: accanto c'è la sua radio, per esempio «IC-9700 · Icom
IC-9700». Con due o più profili completi questo gruppo è il primo; quelli sotto **«Nominativo e locatore (stessa radio)»**
non cambiano la radio. Compare l'avviso **«Cambio profilo in corso»**: NBMODES
chiude la radio e l'audio di prima, apre quelli del profilo scelto e in qualche secondo è di nuovo in ascolto (sui PC
vecchi ci mette di più). Si può fare anche dalla finestra **«Profili: radio, audio e impostazioni»**, col pulsante **Passa
a questo profilo** o con un doppio clic sul nome.

| Cosa | Cosa succede |
|---|---|
| Radio, audio, SDR, cluster, server per gli altri programmi | si chiudono quelli di prima e si aprono quelli del profilo scelto |
| Decodifiche in Attività di banda e Frequenza RX | restano (le ultime 1000 righe di ogni pannello); una riga col nome del profilo segna il cambio |
| Doppio clic su una riga di prima del cambio | prende solo il nominativo e **non trasmette**: quella stazione la sentiva l'altra radio. Per lo stesso motivo il tasto destro non offre né la chiamata né lo spot |
| Frequenza | con la stessa radio e lo stesso modo resta quella di adesso. Con un'altra radio o un altro modo succede come all'avvio del programma: la radio va sulla frequenza standard del modo, nella banda in cui si trova; con la casella **Monitor returns to last used frequency** accesa va invece sull'ultima frequenza usata, se il modo è lo stesso dell'ultima volta |
| Frequenza senza CAT | con la stessa scheda audio e lo stesso modo resta quella di adesso; se no vale l'ultima usata in quel profilo |
| Nominativo e locatore | quelli del profilo scelto |
| Sottoprofili («Nominativo e locatore») | l'elenco è uno solo per tutti; la spunta va su quello col nominativo del profilo scelto (se non c'è, si aggiunge) |
| File del log (ADIF) | lo stesso per tutti, salvo che in un profilo tu ne abbia scelto un altro |
| QSO che aspettano di partire per Wavelog, QRZ o Club Log | partono come sempre se nel profilo scelto indirizzo e nominativo sono gli stessi; se no aspettano nel loro profilo e partono quando ci torni |
| MAP65 e QMAP | restano aperti; se il profilo scelto non gli manda il segnale, un avviso lo dice |

Nel registro dettagliato resta una riga `PROFILO COMPLETO: da … a …`.

### Quando il cambio completo è rifiutato

Valgono le regole dei sottoprofili: mai in trasmissione, con Abilita TX o Tune accesi, durante un QSO o con un QSO ancora
da registrare. In più bisogna aspettare, o spegnere:

- l'**accordatore** della radio, se sta lavorando;
- la **Multi Answer** che sta collegando delle stazioni, la **Caccia W&P+** e l'**Aggancio**;
- il **Fox** che ha ancora QSO in corso;
- un'**importazione di QSO** in corso.

La finestra **«Profili»** dice il motivo e non cambia niente. Lo stesso vale se il cambio lo chiede un altro programma via
UDP: in quel caso il motivo si legge nella barra di stato.

### Rinominare o eliminare un profilo completo

**Nuovo, rinomina, elimina…** mostra l'elenco, con nominativo, radio e ingresso audio di ogni profilo.

- **Rinomina…** cambia solo il nome. Se hai un collegamento sul desktop con quel nome, correggi anche quello: se il
  collegamento ha pure `--rig-name`, quell'istanza si riprenderebbe il profilo vecchio dal programma principale.
- **Elimina…** chiede conferma: radio, audio e impostazioni di quel profilo si perdono e non si torna indietro. I QSO del
  log non si toccano; se alcuni aspettano ancora di partire per Wavelog, QRZ o Club Log la domanda lo dice, perché non
  partiranno più. Il profilo in uso non si elimina: prima passa a un altro.

### Un collegamento sul desktop per ogni profilo

1. Fai una copia del collegamento a NBMODES che hai sul desktop e chiamala, per esempio, «NBMODES IC-9700».
2. Tasto destro › **Proprietà**: in fondo alla casella **Destinazione** (dopo le virgolette, se ci sono) lascia uno spazio
   e aggiungi `--config="IC-9700"`. La riga finisce così: `nbmodes.exe --config="IC-9700"`.
3. Col doppio clic NBMODES si apre già con quel profilo.

- Maiuscole e minuscole non contano. Se il nome non c'è, NBMODES si apre con l'ultimo profilo usato e un avviso lo dice.
- Il collegamento **non** cambia profilo a un NBMODES già aperto: per quello usa il menu.
- **Insieme a `--rig-name`** apre il profilo in una seconda istanza, per usare due radio insieme:
  `nbmodes.exe --rig-name="IC-9700" --config="IC-9700"`. Se quell'istanza non ha il profilo, NBMODES lo copia dal
  programma principale: radio e audio sono già a posto. Solo la chiave di Wavelog, per sicurezza, non si copia: in quella
  istanza rimettila una volta nelle Impostazioni.

### Esempio: una radio per le HF e una per i 2 metri

1. Il profilo che c'è già si chiama «Default»: con **Rinomina…** diventa «HF».
2. Con **Nuovo…** nasce «IC-9700». NBMODES ci passa e nelle Impostazioni si scelgono la radio, la porta CAT e la scheda
   audio della IC-9700.
3. La sera basta scegliere «IC-9700» dal menu: in qualche secondo NBMODES ascolta i 2 metri. Le decodifiche delle HF sono
   ancora lì, sopra la riga `=== IC-9700 ===`.
4. Se Abilita TX era rimasto acceso, la finestra «Profili» dice di spegnerlo e non cambia niente.

### Errori comuni con i profili completi

- **«È cambiato il nominativo ma non la radio»:** hai scelto un nome del primo gruppo. Quelli che cambiano la radio stanno
  sotto «Radio, audio e impostazioni».
- **«Vorrei usare le due radio insieme»:** i profili si usano uno per volta. Servono due istanze (`--rig-name`).
- **«L'importazione da WSJT-X ha portato una configurazione sola»:** **Importa le voci scelte** prende
  quella in uso in WSJT-X. Per le altre premi **Configurazioni come profili…** nella stessa finestra (dalla 1.19.0).
- **«Dopo il cambio le decodifiche di prima non c'erano più»:** la radio di prima non rispondeva. Dopo 10 secondi NBMODES
  riparte da solo, già col profilo scelto, e l'elenco ricomincia da vuoto. Succede anche passando a un profilo in **Hound**
  con SuperFox, che svuota sempre i due pannelli.

# La finestra principale

La finestra principale è dove passi quasi tutto il tempo: qui vedi le decodifiche, scegli chi chiamare e comandi la
trasmissione. NBMODES offre più **viste** (modi di disporre la finestra) per adattarsi allo schermo e alle abitudini di
chi arriva da WSJT-X, JTDX o MSHV. Qui sotto prima le zone della vista normale, poi le altre viste.

## Le zone della finestra (vista normale)

### Attività di banda (a sinistra)

Tutte le decodifiche del periodo, una riga per messaggio. Alcune righe sono messe in evidenza:

- nuovo DXCC o nuova banda, quadrato nuovo (colore di sfondo della riga);
- utenti LoTW (pallino);
- **chi ti chiama**: riga con lo sfondo rosso (con i colori di serie) e il segno rosso a fine riga; il segno è blu se
  la riga viene dalla stazione del QSO in corso (la legenda in basso lo ricorda).

**La striscia di chi ti chiama.** Se la riga di chi ti chiama esce dalla vista (l'elenco scorre, oppure stai rileggendo
più in alto) o è nascosta dal filtro «solo CQ», resta visibile in una striscia in cima ad Attività di banda:

- ci resta per 4 periodi, al massimo le ultime 3 stazioni (sugli schermi bassi non più di un terzo dell'elenco);
- la freccia dice dov'è la riga: sopra (↑) o sotto (↓); «·» se la riga non è scritta nell'elenco;
- **un clic** sulla striscia riporta in vista la riga;
- **doppio clic** = rispondi, come il doppio clic sul nominativo.

**Esempio.** Stai guardando le righe di dieci minuti fa per cercare IZ7NLJ. Intanto K1ABC ti chiama: la sua riga rossa
compare nella striscia con «↓». Doppio clic sulla striscia e NBMODES prepara la risposta a K1ABC, senza dover tornare in
fondo all'elenco.

### Frequenza RX

Le righe sulla tua frequenza di ricezione e quelle del QSO in corso. È la finestra da guardare durante un QSO.

### Scheda dei comandi

Contiene:

- la **frequenza** grande della radio (si cambia con clic e rotella, vedi più avanti);
- l'**orologio UTC** grande, il riquadro **TX 00/30** (o **TX 15/45**) e la **barra del periodo**;
- il **Nominativo DX** e i messaggi **Tx1–Tx6**;
- i pulsanti grandi (**Abilita TX**, **Ferma TX**, **Monitor**, **Accorda**) e i volumi RX e TX.

**Chi mi chiama sotto il riquadro TX.** Con **Vista › Chi mi chiama sotto il riquadro TX** (spenta di serie; si
accende anche col tasto destro sul riquadro «TX 00/30») sotto l'orologio compaiono le righe di chi ti chiama
nell'ultimo periodo decodificato: al massimo 3, rosse (blu se è il DX del QSO in corso). **Un clic** su una riga =
rispondi, come il doppio clic su quella riga in Attività di banda. Le righe restano fino al periodo dopo, al massimo 2
periodi. È comoda quando Attività di banda è piena e non vuoi cercare la riga con gli occhi.

**Scheda stretta.** Se la finestra è stretta, la scheda dei comandi si stringe da sola (da circa 860 a circa 600 pixel):
volumi, W&P, Caccia e Watchdog passano sotto Tx1–Tx6, e Macro, Log QSO, Cancella e Ignora vanno su una seconda riga.
Scatta solo quando la forma normale non entra: su uno schermo 1024×768, anche con la colonna di destra accanto, non si
taglia nulla.

**Finestre piccole (dalla 1.11.0).** Sotto circa 1440×900 la colonna **Stato** si piega in un pulsante **Stato**: un clic
la apre. Resta aperta da sola quando servono Fox, Q65 Pile-up o Multi Answer. Sotto circa 1100 pixel di larghezza i
margini si stringono e le finestre delle decodifiche si allargano (circa 350 pixel ciascuna a 1024×768). Così tutti i
comandi restano visibili anche su un portatile piccolo.

**La rotella sui cursori.** Vol RX, Vol TX, AGC e il cursore **Potenza** (la potenza della radio via CAT) cambiano con
la rotella del mouse **solo dopo un clic** sul cursore o sul suo valore, e per 30 secondi. Prima bastava passarci sopra
col mouse per cambiare volume o potenza senza volerlo. Ogni cambio di volume è scritto nel registro dettagliato con la
sua causa.

### Colonna di destra

Le schede comprimibili:

- **Stato** (radio, TX, rete, audio: spiegata più avanti);
- **Code e liste** (la coda della Multi Answer, oppure Fox e Hound, oppure il Pile-up Q65);
- **Opzioni ascolto**, con il **blocco di ascolto** (profondità, pulizia del segnale, righe da mostrare);
- **FT8 Activity**, che compare solo quando l'FT8 Activity del mercoledì è accesa.

Un clic sul titolo apre o chiude una scheda. Trascina la striscia sul bordo per allargare o stringere la colonna; doppio
clic sulla striscia per tornare alla larghezza automatica.

**Le schede in una finestra a parte.** Con **Vista › Disposizione finestra › Schede Stato e Opzioni ascolto in una
finestra separata** la colonna diventa una finestra propria («NBMODES - Stato e decodifica») da mettere dove vuoi, anche
su un secondo schermo. Funziona anche nelle viste compatta, MSHV e JTDX, dove la colonna delle schede non c'è.
Chiudendo quella finestra la colonna torna al suo posto.

### Pillole dei modi e delle bande

Le pillole sono i pulsanti dei modi (FT8, FT4, MSK144…) e delle bande (20 m, 6 m, 2 m…). Stanno in alto, oppure in
colonna sul bordo destro con **Vista › Disposizione finestra › Bande e modi a destra**.

- **Vista › Pulsanti dei modi e delle bande…** sceglie quali pillole mostrare.
- Se le pillole non entrano in una riga, **Modo** e **Banda** diventano due tendine su una riga (dalla 1.11.0). Si
  cambiano solo scegliendo dall'elenco aperto: rotella, frecce e lettere non fanno nulla, così non si cambia banda per
  sbaglio.
- **Righe Modo e Banda nascoste** (dalla 1.11.0, solo nella vista normale): di serie, quando la finestra è larga meno di
  1100 pixel, le righe delle pillole spariscono e le tendine **Modo** e **Banda** vanno nella barra blu in alto, insieme
  al pulsante **Stato**; le decodifiche prendono l'altezza liberata. Le tendine hanno gli stessi modi e le stesse bande
  delle pillole (quelle spente restano spente). Con le righe nascoste sparisce anche la colonna di «Bande e modi a
  destra». Si sceglie in due posti:
  - **☰ › Vista › Mostra le righe Modo e Banda**: un clic è una scelta a mano che vale a ogni larghezza;
  - *Impostazioni › Varie*, riquadro **Finestra principale**, **Righe Modo e Banda:** con **Automatico (nascoste sotto
    1100 px di larghezza della finestra)** (di serie), **Sempre mostrate** e **Sempre nascoste**.
  - Dalla 1.14, sugli **schermi piccoli** la scelta automatica le nasconde a ogni larghezza (vedi «Più decodifiche sugli
    schermi piccoli»).
- Le bande si possono spegnere anche in **File › Impostazioni › Frequenze › Bande mostrate** (come in MSHV): è la
  stessa scelta. Una banda spenta sparisce da tutte le viste e dalle tendine delle bande; le sue frequenze restano
  nell'elenco.
- **Se spegni la banda in uso** cambia solo quello che vedi: radio, frequenza e modo restano dove sono. Dove la banda è una
  tendina, il suo nome resta scritto in grigio finché non cambi banda.
- **QO-100** (dalla 1.13.0) è una banda come le altre, ma di serie è spenta. La accendi e la spegni con la sua pillola, con
  la casella **QO-100** di **Bande mostrate** o con **Usa QO-100** in *Impostazioni › QO-100*. La pillola e la casella
  mostrano solo il pulsante: le altre scelte di QO-100 non cambiano.
- **RS-44** (dalla 1.13.0) sta accanto a 70 cm ed è già accesa. Se non lavori i satelliti la spegni come le altre bande.

Nella vista normale il profilo si sceglie dalla **pillola del profilo** nella barra blu in alto, subito dopo il titolo
(vedi «Profili di stazione»). Se la barra blu è stretta cede prima il sottotitolo, poi le etichette «Modo» e «Banda»
davanti alle tendine, poi la pillola, che passa nella striscia in basso.

### La striscia in basso

In fondo alla finestra ci sono la legenda dei colori, il pulsante **⚑ Segnala problema** (prepara uno zip con il registro
degli ultimi 15 minuti, l'ALL.TXT recente e le schermate; non manda nulla da solo), la versione del programma e lo
scarto dell'orologio dal server NTP (vedi «Orologio e periodo»). Dalla 1.14, sugli schermi piccoli la striscia non c'è:
vedi «Più decodifiche sugli schermi piccoli».

### Il riquadro rosso degli errori

Errori e avvisi importanti (radio che non risponde, audio che non arriva, avvisi del collaudo) non aprono finestre che
bloccano il lavoro: compaiono in un riquadro rosso nella finestra principale, con l'ora e il collegamento **chiudi**.

Dalla 1.13, se gli avvisi sono più di uno, se ne vede uno alla volta, il più importante: prima la radio che non risponde,
poi l'audio che non arriva, l'audio muto, gli errori dell'SDR e infine gli altri. Quando quello si risolve, o lo chiudi,
compare il successivo, se vale ancora. Fermando il mouse sul riquadro si leggono i titoli degli altri. Un avviso chiuso
non torna prima di un minuto. La risposta a un tuo comando (per esempio «Trasmissione non partita») passa davanti a
tutto per 15 secondi.

## Le viste: quale scegliere

Le viste si scelgono in **Vista › Disposizione finestra**, nella sezione «Vista» (Vista normale, Vista compatta, Vista
1024, Vista MSHV, Vista JTDX). Se ne usa una alla volta: scegliendone una si esce dalle altre. La scelta resta fra un
avvio e l'altro. **Bande e modi a destra** non è una vista a sé: è una voce da accendere o spegnere, nello stesso menu
più in basso, che sposta le pillole; nella tabella è messa insieme alle viste perché cambia molto l'aspetto della
finestra.

| Vista | A chi serve | Cosa cambia |
|---|---|---|
| **Vista normale** | uso di tutti i giorni, uno schermo per NBMODES | menu, pillole, finestre delle decodifiche e scheda dei comandi complete, colonna delle schede a destra |
| **Vista compatta** | due NBMODES affiancati su uno schermo, schermi piccoli | una sola riga di comandi al posto di menu e pillole, Attività di banda a tutta altezza, colonna destra stretta |
| **Vista 1024 (essenziale FT8)** | schermi 1024×768 | Attività di banda a tutta altezza; a destra Frequenza RX, Nominativo DX, Tx1-Tx6 e sei pulsanti. In **Altro…** ci sono Accorda, Decodifica, Cancella, Blocca Freq TX e **Comandi del modo**, che apre sotto i pulsanti Tx/Rx Hz, Rapporto, F Tol, T/R, risposta al CQ e CQ selettivo. Li apre anche un clic su «⚠ Attivi e non visibili qui» |
| **Vista MSHV** | chi arriva da MSHV, meteor scatter | finestra unica: fascia in alto, display meteor scatter (o spettro) dentro la finestra, decodifiche affiancate, comandi sotto |
| **Vista JTDX** | chi arriva da JTDX | Attività di banda a sinistra a tutta altezza, comandi sopra e sotto Frequenza RX, colonna stretta a destra con potenza, Accorda, Monitor e Ferma |
| **Bande e modi a destra** («colonna») | schermi larghi e bassi | come la normale, ma le pillole stanno in colonna sul bordo destro invece che in alto |

### Vista normale

È la vista di partenza: tutto quello descritto in «Le zone della finestra». Si torna qui in qualsiasi momento con
**Vista › Disposizione finestra › Vista normale**.

### Vista compatta

**A cosa serve:** tenere due NBMODES uno accanto all'altro su uno schermo 1920×1080, per esempio uno per l'HF e uno per
la radio VHF, oppure usare uno schermo piccolo.

**Come si accende:** **Vista › Vista compatta** oppure **Ctrl+Maiusc+P**. Ripremi Ctrl+Maiusc+P per tornare alla
finestra completa.

Al posto della riga **☰ Menu** e delle pillole c'è **una sola riga** (la «fascia»). Da sinistra:

- **☰**: apre il menu (anche con **Ctrl+Maiusc+M**), lo stesso di tutte le viste: in cima **Automatismi** (Multi Answer
  e le sue opzioni, Caccia W&P+ e le sue opzioni, Wait and Pounce, risposta ai CQ, DXpedition Fox/Hound, Locatori e
  DXCC), sotto File, Vista, Decodifica, Accessori, Strumenti, Profili e Aiuto;
- il **nome dell'istanza** (quello dato con `-r`) col pallino del suo colore; il colore è anche il bordo in alto della
  fascia e si cambia con **Vista › Colore dell'istanza…**;
- le tendine **Banda** e **Modo**;
- la **frequenza** grande (rotella e clic come nella vista normale) e l'**ora UTC**;
- il riquadro del **periodo TX** (un clic passa dal primo al secondo periodo, come in JTDX) e la tendina dei periodi RX;
- la barretta del livello audio (i **Filtri** sono nel blocco di ascolto, nella colonna di destra);
- **W&P** e **Locatori e DXCC…**;
- la tendina dei **sottoprofili** (con poco spazio cede il posto; dalla 1.11.0 il pulsante col nome del profilo sta
  anche nella fascia in basso);
- in fondo a destra lo stato del CAT (nella vista MSHV anche il livello audio in dB, che lì sostituisce la barretta).
- con la vista JTDX stretta o allargata a mano, dove il misuratore non ci sta, una barretta verticale sottile accanto al cursore
  Pwr (dalla 1.19.0): fermandoci il mouse si leggono i dB.

L'Attività di banda prende tutta l'altezza a sinistra. A destra restano Frequenza RX, la scheda dei comandi e, in FT8 e
FT4, la scheda **Multi Answer** con il suo interruttore (acceso/spento anche da ☰), gli slot e la coda.

**Il riquadro «Comandi» (dalla 1.11.0).** A Multi Answer spenta, al suo posto c'è il riquadro **Comandi** con i comandi
che nella vista normale stanno nella scheda: Tx/Rx con **Tx ← Rx** e **Rx ← Tx**, Rapporto, Genera messaggi, la risposta al
CQ, Macro, Stop, Ignora, Caccia W&P+, Bypass, Solo CQ, Watchdog TX, AGC, F Tol, T/R e Sottomodo, più la riga **Tx CQ
nnn** con **Rientro CQ** (grigia nei modi FSK441, JTMS, ISCAT, JT6M e MSKMS, dove il CQ con la frequenza è la macro
Tx7). Sotto i pulsanti c'è sempre la riga **Vol RX**, **Vol TX** e **Blocca Freq TX nnn Hz** (quest'ultima solo nei modi
che la usano). Se un comando acceso non si vede in questa vista, la fascia lo dice: «⚠ Attivi e non visibili qui: F Tol ·
T/R…». Il riquadro è nascosto col Fox e nel Q65 Pile-up. Le schede Stato e Opzioni ascolto, la legenda e le pillole spariscono (per vedere le schede
usa la finestra separata); Code e liste ricompare solo per Fox e per il Pile-up Q65. In WSPR la colonna delle schede
resta.

**«Chi mi riceve» (dalla 1.11.0, voce 503).** In FT8 e FT4, con la Multi Answer **spenta**, la sua scheda mostra **Chi mi
riceve**: le ultime stazioni che ti hanno ricevuto secondo PSK Reporter, con nominativo, dB, distanza (o paese) e minuti
fa; le righe sono 3 sotto gli 820 pixel di altezza, 5 da 820 e 6 da 1000. Il collegamento **recenti/lontane** cambia
l'ordine e **⧉** apre l'elenco completo in una finestra a parte, che c'è anche in **Finestre › Stazioni che mi ricevono
(PSK Reporter)**. Non fa richieste nuove: usa quelle che NBMODES fa già ogni 10 minuti. Con la Multi Answer accesa
torna la sua scheda. In prova (`--test-mode`) non legge PSK Reporter.

**In tabella e in ogni vista (dalla 1.17.0, voce 808, IU1DOF e IK6BFH).** Nel riquadro **Chi mi riceve** (vista compatta, e
colonna Stato della vista normale quando c'è posto) nominativo, dB, distanza, **azimut in gradi** e minuti stanno in colonna.
Se il riquadro è stretto spariscono prima i minuti, poi l'azimut, poi la distanza; il nominativo resta intero. Chi non
dichiara il locatore ha il paese al posto di distanza e azimut. Il riquadro non c'è nelle viste JTDX, MSHV e 1024, nella
compatta con la Multi Answer accesa e nella normale con la finestra piccola: lì, e in ogni altra vista, il pulsante
**Chi mi riceve ⧉** nella testata di **Attività di banda** (solo **⧉** quando il posto è poco) apre l'elenco completo. La
finestra non si apre da sola e ricorda posizione e misure.

**L'elenco completo in tabella (voce 782, IK6BFH).** La finestra **Stazioni che mi ricevono (PSK Reporter)** ha una riga
per stazione, con l'ultima ricezione della mezz'ora: nominativo, banda, modo, livello in dB, distanza (km, o miglia se
le hai scelte nelle Impostazioni), azimut in gradi verso cui puntare l'antenna, paese, locatore e minuti fa.

- **Clic sull'intestazione** di una colonna: ordina; un altro clic inverte l'ordine. Per dB e distanza il primo clic mette
  in cima il segnale più forte e la stazione più lontana.
- Chi non dichiara il locatore ha distanza e azimut vuoti e resta **in fondo** quando ordini per quelle colonne.
- Le larghezze si cambiano trascinando i bordi delle intestazioni. NBMODES le ricorda, insieme all'ordine scelto.
- Quando arrivano dati nuovi restano l'ordine, la stazione scelta e il punto della lista in cui sei.

**Finestra bassa (dalla 1.13, voce 583).** Pulsanti e caselle tengono sempre la loro altezza. Se lo spazio non basta
cedono, in quest'ordine: DX, Locatore e azimut, che vanno su una riga sola; «Chi mi riceve»; la scheda Multi Answer se
è spenta (resta in ☰ › Automatismi) o il blocco di ascolto se è accesa (resta in ☰ › Decodifica); la fascia in basso;
Frequenza RX, che scende a 3 righe. I comandi TX restano sempre.

La prima volta, lo **Spettro** si mette da solo sotto la finestra, largo uguale; poi resta dove lo sposti tu.

**Quando la fascia non entra.** Se la finestra è stretta, la fascia cede i pezzi uno alla volta: prima la tendina dei
profili, poi gli spazi, poi la scritta «Locatori e DXCC…» diventa «DXCC…», poi altri pezzi minori (come la scritta
«nessuna radio» e il livello). La frequenza e l'orologio restano sempre interi, al massimo con cifre più piccole.

**Carattere.** Nella vista compatta il carattere dell'interfaccia è di serie MS Shell Dlg 2 a 8 punti; fuori dalla
vista torna quello scelto nelle Impostazioni.

**Esempio.** IZ7NLJ ha un solo schermo 1920×1080 e due radio. Avvia `nbmodes.exe -r "HF"` e `nbmodes.exe -r "VHF"`,
mette tutti e due in vista compatta e li affianca. Dà un colore diverso a ciascuna istanza, così capisce a colpo d'occhio
quale finestra comanda quale radio.

### Vista MSHV

**A cosa serve:** a chi è abituato a MSHV e a chi lavora in meteor scatter. È una finestra unica: fascia dei comandi in
alto (la stessa della vista compatta), poi il display, poi le due finestre delle decodifiche affiancate e sotto la scheda
dei comandi.

- Nei modi meteor scatter (MSK144, FSK441…) dentro la finestra c'è il **display meteor scatter**; negli altri modi (FT8,
  FT4…) c'è lo spettro a cascata di WSJT-X.
- Nella 1.10.0 la vista è stata ridisegnata: niente spazi vuoti, niente righe di pillole Modo e Banda (c'erano già le
  tendine della fascia), «Tempo reale» si legge intero, nei pannelli MS la cascata prende il 75% dell'altezza e la curva
  il 25%, all'ingresso Attività di banda prende circa il 45% della larghezza e Messaggi Tx circa il 55% (finché non
  sposti tu il divisore).
- Con la finestra bassa (sotto circa 820 pixel, o su uno schermo basso) la vista sceglie da sola, se entra in
  larghezza, Attività di banda a tutta altezza a sinistra con Messaggi Tx e la scheda dei comandi a destra; altrimenti
  resta la disposizione classica.
- Entra anche in una finestra 1024×740.
- **Righe in percentuale (dalla 1.11.0).** Quando manca spazio in altezza cede per primo lo spettro (o il display MS),
  fino al suo minimo, e non diventa mai più alto di prima: decodifiche e comandi restano interi. A 1024×768 in MSK144
  Attività di banda mostra circa 9 righe. Passando da un altro modo a MSK144 i comandi non saltano più a destra di
  Tx1–Tx6 quando lì non ci stanno.

### Vista JTDX

**A cosa serve:** a chi arriva da JTDX e vuole i comandi negli stessi posti. Attività di banda a sinistra a tutta
altezza, a destra i comandi sopra e sotto la finestra Frequenza RX: i pulsanti a coppie (Abilita TX, Ferma TX, Log QSO,
Accorda, Monitor, Stop...) sono stretti come in JTDX, larghi quanto la loro scritta, e lo spazio che resta va ai
messaggi Tx1–Tx6. Potenza (Vol TX) in verticale accanto allo strumento S. La barra di stato in basso c'è, come in JTDX.

Dalla 1.12.0 la vista JTDX è una sola, sempre in questa forma: non ci sono più la forma a tre colonne e la voce
«Vista JTDX a due colonne» (avevano Frequenza RX alta quanto la finestra, diversa da JTDX).

Cose da sapere:

- **Banda e modo** stanno affiancati (dalla 1.17.0, chiesto da IK4ICZ): a destra della tendina della banda c'è quella del
  **modo**, con gli stessi modi del menu *☰ › Decodifica › Modo*. È grigia quando il modo non si può cambiare, per esempio
  in trasmissione; se cambi modo da un'altra parte si aggiorna da sola;
- sopra Frequenza RX, accanto a **Ricercati**, la casella **Nascondi** toglie le tre righe dei filtri (nominativi,
  locatori, paesi) per guadagnare spazio; i filtri restano attivi e la scelta resta fra un avvio e l'altro;
- nei modi VHF si vede anche la casella **Tx CQ** con la sua frequenza e il pulsante **Rientro CQ** accanto;
- se la riga è stretta, «Genera messaggi standard» diventa **Msg std** (il fumetto mostra la scritta intera);
- i sottoprofili si scelgono dalla pillola del profilo nella barra blu in alto; se lì non c'è posto, dal pulsante col
  nome del profilo e «▾» nella barra di stato in basso;
- con la finestra larga fino a 1366 pixel la scheda **Multi Answer** è più compatta (margini e spazi più stretti,
  elenco più basso) e lascia più posto alle decodifiche; le scritte restano della stessa grandezza;
- **il divisore** fra Attività di banda e la parte destra si trascina e la larghezza resta salvata (dalla 1.11.0); un
  doppio clic sulla maniglia torna alla larghezza automatica;
- **Auto Seq**, Solo CQ, F Tol e la casella «Tx CQ» funzionano come nella vista normale; **Tx/Rx Split** è lo stesso
  comando di «Blocca Freq TX» delle altre viste e la scelta resta al cambio fra FT8 e FT4;
- c'è il pulsante **DXpedition** per Fox e Hound (vedi «Hound automatico e SuperFox») e la scheda Fox si vede intera
  anche a 1024×768;
- i comandi accesi che questa vista non mostra sono elencati nella barra di stato («⚠ Attivi e non visibili qui: …»);
- **azimut e distanza del DX** (dalla 1.11.0, voce 500): sotto **Cerca** e **Aggiungi**, a sinistra sotto DX Call e
  locatore, si leggono **Az** e **km**, e nei modi MS anche **HOT** ed **El**, come in JTDX. Uscendo dalla vista JTDX
  tornano al loro posto;
- i pulsanti **Tx1–Tx6** si leggono anche con la finestra stretta (il più stretto fa ancora stare «IK0ABC IC8TEM»);
- la finestra **Stato e decodifica** staccata si apre accanto alla principale, dal lato dove c'è più posto, e ricorda la
  sua posizione.

### Bande e modi a destra («colonna»)

**Vista › Disposizione finestra › Bande e modi a destra** è una voce con la spunta (non una delle cinque viste):
accesa, sposta le pillole dei modi e delle bande in una colonna sul bordo destro (non tutte e due le posizioni
insieme); spenta, le pillole tornano in alto. La scelta resta fra un avvio e l'altro. Serve sugli schermi larghi ma
bassi, per esempio 1366×768: le righe guadagnate in altezza vanno alle decodifiche. Anche in questa disposizione i
sottoprofili si scelgono dalla pillola del profilo nella barra blu o da **☰ › Profili**.

## Le voci del menu in orizzontale

Tutti i menu stanno dentro **☰ Menu**. Se preferisci vederli affiancati, accendi **☰ › Vista › Voci del menu in
orizzontale (se c'è posto)**, oppure la stessa casella in **Impostazioni › Varie**. È spenta di serie.

- Accanto a **☰ Menu** compaiono Automatismi, File, Vista, Decodifica, Accessori, Strumenti, Profili e Aiuto. Sono gli stessi menu:
  dentro **☰ Menu** restano tutti.
- Vale nelle viste **normale** e **JTDX**. Le viste compatta, 1024 e MSHV restano come sono.
- Le voci si vedono solo se ci stanno **tutte**. Se la finestra si stringe sparisce prima il sottotitolo, poi le voci
  tutte insieme, e resta **☰ Menu**.
- **Alt** con la lettera del menu (per esempio **Alt+F** per File) apre la voce nella barra. **Ctrl+Maiusc+M** apre sempre **☰ Menu**.

## Gli avvisi brevi

NBMODES scrive avvisi di una riga: «QSO con K1ABC registrato (20m FT8)», «Doppio clic su …: Abilita TX non attivata»,
«La radio risponde di nuovo». Dalla 1.13.0 si vedono in ogni vista. L'avviso copre per 5-30 secondi una scritta che c'è già,
poi torna la scritta di prima:

| Vista | Dove compare |
|---|---|
| Normale | sulla legenda in basso; **⚑ Segnala problema**, versione e NTP restano |
| Compatta | sulla riga di stato in basso; la barra del periodo e **Profilo** restano |
| MSHV | sulla barra del periodo in alto; la parte colorata continua ad avanzare |
| JTDX | nella barra di stato in basso, come prima |

- **Rosso** = un rifiuto o un errore (nella vista JTDX la barra resta com'era).
- **Un clic sull'avviso** apre **Ultimi avvisi**: gli ultimi 20, con l'ora UTC. Lo stesso elenco è in **☰ › Aiuto › Ultimi avvisi**.
- Nessun suono. I riquadri rossi in alto («Nessun audio in ricezione» e simili) non cambiano.

## Chiudere NBMODES durante un QSO

Dalla 1.19.0, se chiudi a metà di un QSO con **Abilita TX** acceso, la domanda «Vuoi chiudere?» dice con chi sei in QSO e ha due pulsanti in più:

- **Chiudi a fine QSO** (è anche il tasto **Invio**): la finestra sparisce e il QSO va avanti. NBMODES si chiude da solo quando il QSO è nel log e il tuo ultimo messaggio è partito, senza cominciarne un altro. Una finestrella ricorda che sta per chiudersi e a che ora al massimo: dopo 5 minuti (di più nei modi con periodi lunghi, mai oltre mezz'ora) ferma la TX e si chiude anche se il QSO non è finito. **Non chiudere**, **Ferma TX** o togliere **Abilita TX** annullano.
- **Ferma TX**: ferma subito la trasmissione senza dover rispondere alla domanda.

Se stai solo chiamando CQ c'è in più soltanto **Ferma TX**, e **Invio** vale **Sì**.

**Sì** chiude subito, come prima. Chi cambia configurazione non trova «Chiudi a fine QSO». Lo spegnimento di Windows e il riavvio per un aggiornamento non fanno domande.

## Disposizione della vista normale e schermi piccoli

**Vista › Disposizione finestra** offre tre scelte per la vista normale:

- **Automatica**: NBMODES sceglie la disposizione in base a larghezza e altezza della finestra;
- **Attività di banda a tutta altezza**: decodifiche a sinistra per tutta l'altezza, comandi a destra;
- **Classica**: la disposizione di WSJT-X.

Se la disposizione scelta non entra nella finestra, NBMODES usa la più vicina che entra e lo scrive nel registro (riga
«Disposizione finestra»). Se la scegli mentre sei in un'altra vista (compatta, MSHV, JTDX), la scelta viene salvata e
vale quando torni alla vista normale.

### Schermo piccolo

Per gli schermi sotto 1600×900, in **File › Impostazioni › Generale**, riquadro **Grafica**, c'è **Schermo (dal prossimo
avvio):** con tre scelte:

- **Automatico (piccolo sotto 1600x900)**: decide il programma all'avvio;
- **Schermo piccolo (es. 1440x900, 1366x768)**: pulsanti e campi più sottili;
- **Schermo normale**.

Sugli schermi piccoli, se non hai scelto tu un carattere, quello di serie è **MS Shell Dlg 2 a 10 punti** (nella 1.10.0;
prima era a 8 punti e si leggeva poco). La scelta vale dal prossimo avvio.

### Più decodifiche sugli schermi piccoli (voce 740, dalla 1.14)

Con lo schermo piccolo (automatico sotto 1600×900, quindi anche 1024×768 e 1366×768, o scelto da te) i comandi occupano meno
spazio e le decodifiche di più. Sugli schermi grandi non cambia niente.

- **Vista normale**: al posto delle righe Modo e Banda ci sono le due tendine nella barra blu, e la striscia in basso
  sparisce. L'orologio NTP passa nella barra blu; se la finestra è larga meno di 1100 pixel, orologio e profilo stanno
  accanto al titolo di Frequenza RX. **⚑ Segnala problema** resta nel menu **Aiuto**.
- **Vista MSHV**: lo spettro è più basso e Attività di banda un po' più larga.
- **Vista compatta**: Frequenza RX è più larga e più alta; il riquadro Multi Answer e «Chi mi riceve» si apre quando la
  Multi Answer è accesa.

| Righe di Attività di banda / Frequenza RX | 1024×768, prima | dopo | 1366×768, prima | dopo |
|---|---|---|---|---|
| Vista normale | 10 / 10 | 37 / 6 | 30 / 6 | 37 / 11 |
| Vista MSHV | 26 / 5 | 28 / 7 | 24 / 6 | 28 / 9 |
| Vista compatta | 37 / 7 | 37 / 10 | 37 / 7 | 37 / 10 |

I numeri cambiano un po' col carattere e con la lingua. Le viste 1024 e JTDX restano com'erano.

**Le tue scelte restano**: divisori spostati, righe Modo e Banda mostrate a mano e riquadri aperti non cambiano, neanche
aggiornando. L'altezza dello spettro nella vista MSHV la decide sempre il programma. Per tornare alla disposizione di prima togli la spunta a **☰ › Vista › Più decodifiche sullo
schermo piccolo**: vale subito.

**Righe più fitte.** **☰ › Vista › Righe più fitte** toglie spazio fra una decodifica e l'altra: circa il 20% di righe in più,
in tutte le viste e su ogni schermo, con lo stesso carattere. È spenta di serie, perché le righe si toccano di più; vale
subito, anche per le righe già scritte.

**Righe alterne (dalla 1.19.0).** **☰ › Vista › Righe alterne in Attività di banda** mette una riga sì e una no su uno sfondo un po'
diverso. I colori delle decodifiche restano sopra. È spenta di serie, vale subito e in tutte le viste.

**Carattere più grande o più piccolo al volo (dalla 1.19.0).** Tieni premuto **Ctrl** e gira la **rotella** sopra le decodifiche: cambiano
tutti e due i pannelli, da 6 a 40 punti, e la scelta resta al riavvio. **Ctrl+0** (o **☰ › Vista › Carattere delle decodifiche come nelle
Impostazioni**) torna al carattere delle Impostazioni.

**Elenco delle frequenze.** In **Impostazioni › Generale**, riquadro Display, **Carattere dell'elenco delle frequenze** cambia il
carattere dell'elenco che si apre dalla casella della banda (il pulsante ↺ torna a quello del programma) e **Allineamento
dell'elenco delle frequenze** mette le righe a destra (di serie), a sinistra o al centro. Vale subito dopo l'OK.

**Nominativi fra < > più piccoli.** **☰ › Vista › Nominativi fra < > più piccoli** scrive i nominativi fra le parentesi `< >`, come
`<S79/OL1T>`, un punto più piccoli del resto della riga. Le righe lunghe occupano meno posto e il paese a destra si legge meglio.
È spenta di serie, vale in tutte le viste e subito, anche per le righe già scritte.

### Lo spettro su monitor 4:3 e finestre strette

Dalla 1.11.0 la finestra **Spettro** (la cascata) si stringe molto di più:

- prima non scendeva sotto circa 1300-1400 pixel; ora la cascata scende fino a circa 243 pixel, e 0-3000 Hz stanno in
  1024 pixel (con un file di impostazioni nuovo **Bins/Pixel** parte da 4);
- la testata dei comandi va a capo invece di allargare la finestra, e i cursori mostrano il loro numero;
- scale ed etichette RX, TX e F Tol restano dentro il bordo;
- la casella **Comandi** (mostra o nasconde i comandi dello spettro) sta sempre nella testata, anche nella vista
  compatta; è la stessa scelta di **☰ › Vista › Comandi dello spettro**;
- c'è la casella **Scala** come in JTDX (spenta di serie);
- alla **prima apertura** (quando i Bins/Pixel non sono mai stati salvati) lo spettro parte da 0 e arriva almeno a
  3000 Hz con la larghezza vera della cascata; su una finestra larga si vede circa 0-3400 Hz. Chi ha già le sue
  impostazioni tiene partenza e Bins/Pixel di prima;
- la casella **Inizio** (la frequenza audio più bassa mostrata) sta sempre in vista nella testata, accanto a Palette e
  Velocità, e scende fino a 0 Hz.

**Linee RX e TX e ora (dalla 1.13.0).** Il pulsante **Linee e ora** è nella testata dello Spettro (se lo spazio è poco
diventa «⋯»); lo stesso elenco si apre col **clic destro sulla testata** e da ogni vista con **☰ › Vista › Linee e ora del
waterfall**. La scelta si salva subito.

**Nominativi sopra i segnali in FT8 e FT4 (voce 737, dalla 1.14).** È l'ultima voce dello stesso elenco, spenta di serie. Da
accesa, ogni riga mostrata in Attività di banda mette il nominativo di chi trasmette sul suo segnale, in fondo alla cascata:
verde chi fa CQ, rosso chi chiama te, grigio gli altri. Il **doppio clic** sul nominativo vale come il doppio clic sulla sua
riga; il clic semplice sceglie la frequenza, come sempre. Se due nominativi non ci stanno, resta quello più importante: prima
chi ti chiama, poi i CQ. Le righe nascoste dai filtri e quelle con «?» non hanno il nominativo. Ognuno sparisce poco dopo che la
stazione non si decodifica più, e tutti spariscono se cambi banda, modo o frequenza della radio.

| Scelta | Che cosa vedi |
|---|---|
| **Linee RX e TX: intere** (di serie) | le linee verde (RX) e rossa (TX) lungo tutta la cascata |
| **Linee RX e TX: solo in alto** | un segno corto accanto alle etichette RX e TX; restano i segni sulla scala delle frequenze, quelli della Multi Answer e le finestre di F Tol |
| **Linee RX e TX: nessuna, neanche le etichette** | cascata pulita, senza neppure i segni della Multi Answer e le finestre di F Tol: è la casella **Barre** dei comandi dello spettro, spenta |
| **Scala delle frequenze coi segni RX e TX: in alto** (spenta di serie; voce 848, chiesta da Mario, IC8AIK) | la scala, col segno rosso (TX) e quello verde (RX), sta sopra la cascata, come in WSJT-X; da spenta sta sotto lo spettro |
| **Ora: a sinistra**, **a destra** o **nessuna** | dove si scrivono ora e banda di ogni periodo: è la tendina **Time stamp** dei comandi. Vale dal periodo dopo, le righe già disegnate non cambiano |

Sulla cascata il clic destro resta la frequenza TX, come in WSJT-X.

**La decodifica va oltre lo spettro.** Lo spettro mostra di serie 0-3000 Hz, ma la decodifica arriva **sempre almeno
fino a 4000 Hz** (o fino al bordo destro dello spettro, se è più in alto; lo spettro arriva al massimo a 5000 Hz). Vale
anche per la fase tardiva e per il secondo canale SDR. Il limite basso della decodifica segue invece **Inizio**.
Restano le eccezioni di sempre: l'Hound (fino a 1000 Hz), l'FST4 e il filtro RX della radio.

Se importi da WSJT-X, JTDX o MSHV un file con un **Inizio** sopra 0 Hz, NBMODES te lo dice: «Lo spettro e la decodifica
partiranno da … Hz (WideGraph/StartFreq nel file): si cambia con «Inizio» nella finestra Spettro.»

**Esempio.** Su un monitor 1280×1024 (4:3) con la vista JTDX, metti lo Spettro sotto la finestra principale, largo
1024 pixel: con Bins/Pixel 4 vedi tutta la banda FT8 da 0 a 3000 Hz.

### Consigli per i PC vecchi

- **Vista › Testo con FreeType (meno CPU, dal prossimo avvio)** (solo Windows) è accesa di serie: i caratteri vengono
  disegnati con FreeType, che sui PC vecchi usa molta meno CPU (le lettere sono un po' più chiare e larghe). Se la
  spegni si torna al disegno di Windows (GDI) dal prossimo avvio. Lasciala accesa sui PC lenti.
- Su uno schermo 1024×768 o 1366×768 prova **Schermo piccolo** e, se serve, **Bande e modi a destra** o la vista
  **JTDX**.
- Le schede della colonna di destra si possono chiudere con un clic sul titolo: chiuse occupano meno spazio e lasciano
  più righe alle altre.
- Dalla 1.14, sui PC con 4 GB di RAM o meno i pannelli delle decodifiche tengono le ultime **1000 righe** invece di 5000
  (2000 nella versione a 32 bit con più memoria), così la memoria non cresce nelle sessioni lunghe. Il registro dettagliato
  scrive all'avvio quante righe tiene.
- Con la finestra ridotta a icona NBMODES non aggiorna i comandi che non si vedono; quando la riapri si rimette in pari
  entro mezzo secondo.

## Scheda Stato

La scheda **Stato**, in cima alla colonna di destra, riassume lo stato dell'impianto. Una riga per voce, sempre nello
stesso ordine; le righe senza dati si nascondono.

| Riga | Cosa mostra |
|---|---|
| **Radio** | la radio e lo stato del CAT; durante la riconnessione «riconnessione: tentativo N, prossimo fra S s» |
| **TX** | il ritardo del PTT («ritardo … ms») e l'ALC, se la radio lo manda |
| **Potenza** | potenza in watt e ROS (solo se la radio li manda via CAT); il ROS diventa arancione sopra 1,5 e rosso sopra 2,0 |
| **Attività** | cosa sta facendo il programma (in rosso durante la trasmissione) ed eventuale watchdog |
| **Ultimo TX** | l'ultimo messaggio trasmesso |
| **Doppler** | la correzione Doppler, quando è in uso |
| **Rete** | PSK Reporter acceso o spento, quanti utenti LoTW sono caricati; gli errori di rete con l'ora e il collegamento **Riconnetti** |
| **Audio** | livello dell'audio in ingresso: ideale fra circa 20 e 45 dB a banda tranquilla; rosso se troppo basso o troppo alto |

**Riconnessione automatica.** Se il CAT si interrompe (la radio smette di rispondere), oppure se l'audio non arriva
per più di 5 secondi, l'avviso compare nel riquadro rosso e nella riga Radio o Audio, non in una finestra che blocca.
NBMODES riprova da solo:

- la scheda audio ogni 5 secondi (solo una scheda audio vera: non l'SDR);
- col TCI (dalla 1.11.0) richiede di nuovo l'audio RX se non arriva da 10 secondi, e se il programma dell'SDR non dà
  segni di vita per 20 secondi chiude il collegamento e si ricollega ogni 5 secondi (vedi «Quando il collegamento TCI
  si ferma»);
- il CAT ogni 5 secondi per il primo minuto, poi ogni 30 secondi (nella 1.10.0, per non riempire il registro quando la
  radio resta spenta a lungo);
- mai mentre trasmetti.

Il registro dettagliato tiene i primi tentativi e poi una riga al minuto. Dopo un guasto del CAT la trasmissione resta
spenta finché non la riabiliti tu; il collegamento «Impostazioni» nel riquadro rosso apre la scheda Radio, e il
collegamento **Dettagli** (dalla 1.11.0) apre la finestra «Errore di controllo rig» con gli ultimi messaggi di Hamlib
(gli stessi che finiscono nel registro dettagliato).

**Errore comune:** la porta COM della radio presa da un altro programma (per esempio un programma di log o di controllo
della radio). NBMODES continua a riprovare ma non riesce: chiudi l'altro programma oppure usa un server CAT condiviso
(vedi il capitolo «Impostazioni», «Più programmi sulla stessa radio»).

## Orologio e periodo

I modi digitali come FT8 vogliono l'orologio del PC giusto entro ±0,5 secondi.

- **Orologio UTC grande** (scheda dei comandi): l'ora UTC del PC.
- **Scarto NTP** (striscia in basso a destra, per esempio «NTP +0.03 s», scritto col punto): di quanto l'orologio del
  PC è avanti (+) o indietro (−) rispetto al server NTP (di serie `pool.ntp.org`; col tasto destro scegli un altro
  server). Diventa rosso oltre ±0,5 s (se usi la correzione descritta sotto, conta quello che resta dopo la
  correzione).
- **Barra del periodo**: «ora UTC · periodo · secondi che restano»; **verde** nel tuo periodo di trasmissione, **grigia**
  in ascolto, **rossa** mentre trasmetti. Con **Abilita TX** acceso resta verde anche mentre ricevi l'altra stazione.
- Riquadro **TX 00/30** (o **TX 15/45**): in quale parte del minuto trasmetti. **Un clic** lo cambia (primo o secondo
  periodo), come in JTDX.

### Correzione automatica dell'orologio

Dalla 1.11.0 NBMODES controlla l'orologio da solo e lo **corregge da solo** (voce 476):

- **Come misura:** col server NTP (di serie `pool.ntp.org`, con altri server di riserva). Se nessun server risponde da
  più di 30 minuti, usa il **DT medio** delle decodifiche FT8/FT4: la mediana degli ultimi 8 periodi con almeno 3
  stazioni (servono almeno 3 periodi così prima che conti).
- **Quando avvisa:** oltre ±0,5 s; con lo scarto NTP oltre ±1 s avvisa sempre, anche se il DT sembra buono. Se l'NTP è
  buono ma il DT è fuori, avvisa soltanto: il ritardo è probabilmente nell'audio.
- **Come corregge:** sposta i **propri** periodi (ricezione, trasmissione, ora UTC delle decodifiche, orologio grande),
  al massimo di ±3 s. Lo fa un passo per periodo, all'inizio del periodo, mai mentre trasmetti o accordi. L'orologio di
  Windows non viene toccato.

L'avviso è una piccola finestra in alto a destra della finestra principale. Non blocca niente, non prende la tastiera e
non suona. Per esempio:

- «⚠ Orologio avanti 0.72 s (NTP)» (i numeri sono scritti col punto), con il pulsante **Correggi … s**, il pulsante
  **Togli la correzione**, la **✕** e la casella **Correggi da solo**;
- dopo una correzione: «Orologio del PC avanti … s: corretto … s». La finestrella si chiude da sola dopo 30 secondi;
- se l'orologio è fuori di più di 3 s: «⚠ Orologio del PC avanti … s: NBMODES corregge 3 s, il massimo», con
  l'indicazione per sistemare l'ora di Windows (*Impostazioni › Data/ora › Sincronizza ora*; su Windows 7 *Data e ora ›
  Ora Internet › Aggiorna*).

Col **tasto destro sullo scarto NTP** nella striscia in basso trovi:

- **Correggi da solo**: accesa di serie; spenta, NBMODES avvisa e basta, e corregge solo se premi **Correggi**;
- **Togli la correzione (… s)**: torna all'orologio del PC così com'è;
- **Server NTP...**: per scegliere un altro server.

La correzione **non si salva**: a ogni avvio si riparte dall'orologio del PC.

> **Consiglio:** la correzione è un aiuto, non una cura. Meglio tenere Windows sincronizzato con un programma come
> Meinberg NTP.

Se un programma NTP rimette indietro l'orologio del PC mentre ricevi, il periodo in corso **non si perde** (voce 580):
ricomincia solo se l'ora torna indietro di oltre mezzo periodo. Nel registro resta una riga «OROLOGIO: ora del PC tornata
indietro…», al massimo una al minuto.

## Frequenza: clic e rotella

La frequenza grande si cambia col mouse, senza aprire menu. Vale nella scheda dei comandi della vista normale e, dalla
1.10.0, anche nella frequenza grande della fascia delle viste compatta e MSHV.

- **Rotella**, senza cliccare, col mouse sopra la frequenza: sopra una cifra cambia quella cifra; sulla frequenza ma
  fuori dalle cifre sposta di ±1 kHz a scatto. La frequenza nuova si vede
  subito e va alla radio 150 ms dopo l'ultimo scatto, una volta sola. Durante la trasmissione la rotella non fa nulla.
  Dalla 1.17.0, se la radio è lenta a rispondere, gli scatti non si perdono e la cifra non torna più indietro.
- **Clic sulla metà alta** di una cifra: la alza di uno. **Clic sulla metà bassa**: la abbassa di uno. Il **clic
  destro** la alza. Funziona anche col dito su uno schermo tattile. I clic veloci contano tutti: quattro clic rapidi sulla
  cifra dei kHz = 4 kHz.
- **Clic accanto alle cifre** (fuori dai numeri): si apre la finestra **«Frequenza di sintonia»** dove scrivi la frequenza
  in MHz (per esempio 14.074 o 14,074). Se scrivi per sbaglio i kHz (14074) e quel valore cade in una banda, viene capito
  come kHz. Se il numero non si capisce la frequenza non cambia; il messaggio «Frequenza non capita: …» compare nella
  barra di stato, che si vede solo nella vista JTDX.

**Col Doppler acceso (EME)**, dalla 1.17.0, il numero che scrivi è lo **sked**: scrivi la frequenza concordata, per esempio
`144.125`, e NBMODES aggiunge il Doppler. Prima si doveva scrivere la frequenza già corretta.

**Esempio.** Sei su 144,174 MHz in MSK144 nella vista MSHV e il corrispondente ti chiede un QSY a 144,360. Clic accanto
alle cifre, scrivi `144.360`, OK. Per tornare indietro di 10 kHz basta girare la rotella sopra la cifra delle decine di
kHz.

## Errori comuni nella finestra principale

- **«Non vedo più File, Vista, Decodifica…»:** dalla 1.11.0 stanno tutti dentro **☰ Menu** (o Ctrl+Maiusc+M), in
  tutte le viste.
- **«È sparito ☰ Menu»** (versioni fino alla 1.18.0, viste normale e JTDX): la casella **«Menù»** nella scheda dei comandi è
  spenta, rimetti la spunta. Dalla 1.19.0 quella casella non c'è più e il menu si vede sempre.
- **«Non vedo le pillole»:** sei nella vista compatta o MSHV. Ctrl+Maiusc+P esce dalla compatta, oppure **☰ › Vista ›
  Disposizione finestra › Vista normale**.
- **«Il volume cambia da solo»:** dalla 1.11.0 la rotella sui cursori dei volumi e della potenza funziona solo dopo un
  clic; se il volume cala ancora, guarda nel registro dettagliato la riga con la causa del cambio.
- **«Non vedo la scheda Stato»:** nelle viste compatta, MSHV e JTDX la colonna delle schede non c'è. Accendi **Schede
  Stato e Opzioni ascolto in una finestra separata**.
- **«Ho scelto una disposizione ma la finestra non cambia»:** non entra nella finestra e NBMODES ha scelto la più vicina
  (lo dice il registro), oppure sei in un'altra vista e la scelta vale al ritorno nella vista normale.
- **«Il carattere è cambiato ma non subito»:** schermo piccolo e FreeType valgono dal prossimo avvio.
- **«L'orologio è rosso»:** lo scarto dal server NTP supera ±0,5 s. Sincronizza Windows o usa **Correggi** nell'avviso.

# Impostazioni

Nelle Impostazioni dici a NBMODES chi sei (nominativo e locatore), quale radio usi, quale scheda audio, come deve comportarsi l'auto-sequenza e dove sta il tuo log. Di solito si regolano una volta sola, al primo avvio, e poi si ritoccano solo quando cambi radio o cavi.

**Come si aprono**

1. Menu **File › Impostazioni...**, oppure il tasto **F2**.
2. Si apre una finestra con le schede (linguette) in alto: Generale, Radio, Audio, Tx Macros, Segnalazione, Frequenze, QO-100, Notifiche, Registro e LoTW, Avanzate, Varie, CPU LOAD.
3. Cambia quello che ti serve e premi **OK** per salvare. **Annulla** chiude senza salvare niente.

Se apri le Impostazioni negli ultimi secondi di un periodo di ricezione, la finestra compare all'inizio del periodo dopo: così la decodifica finale del periodo in corso parte lo stesso e non perdi le righe. A finestra aperta le decodifiche continuano a comparire in Attività di banda.

**Cerca nelle impostazioni.** Sopra le schede c'è la casella **«Cerca nelle impostazioni (es. PTT, porta seriale, UDP)…»**. Scrivi una o più parole (per esempio `PTT` o `watchdog`): l'elenco mostra le impostazioni trovate; scegline una e NBMODES apre la scheda giusta e fa lampeggiare la casella. È il modo più veloce quando non ricordi in quale scheda sta un'opzione. L'idea viene da Decodium 4.0 Core Shannon (vedi «Varie»).

> **La rotella sui campi.** Una casella numerica o una tendina cambia valore con la rotella **solo dopo un clic sul campo**. Senza clic, la rotella fa scorrere la pagina: così non cambi niente per sbaglio mentre scorri.

**Aspetto.** Con un tema NBMODES (*Vista › Aspetto › Tema*, oppure **Tema:** in *Impostazioni › Generale › Grafica*) la finestra prende lo stile del resto del programma: linguette a pillola, riquadri con gli angoli tondi e **OK** col colore del tema. Le impostazioni sono le stesse e negli stessi posti. Col tema «WSJT-X classico» la finestra resta come in WSJT-X. Sugli schermi piccoli la finestra resta dentro lo schermo e ogni scheda scorre.

**Altri modi per riempire le impostazioni**

- **File › Importa impostazioni da WSJT-X / JTDX / MSHV…**: copia radio, audio e dati della stazione da un programma che usi già.
- **File › Riconfigurazione guidata…**: rifà i passi del primo avvio (vedi «Installazione e primo avvio»).
- **File › Esporta le impostazioni di NBMODES in un file…** e **File › Importa le impostazioni di NBMODES da un file…**: salvano e ricaricano tutte le impostazioni di NBMODES in un file, utile prima di un aggiornamento o per portarle su un altro PC.

## Le schede in breve

| Scheda | Cosa contiene | Dove se ne parla |
|---|---|---|
| **Generale** | nominativo, locatore, filtro del log, grafica (lingua, schermo, tema), comportamento dell'auto-sequenza, fine del QSO (73 dopo RR73, RR73 ai deboli), modi non ancora collaudati | qui sotto, «Generale: auto-sequenza» |
| **Radio** | radio e CAT, split, modo, pedale, PTT e blocco della TX fra istanze, Hamlib, ROS, ALC e potenza, taratura dell'ALC | qui sotto, «Radio (CAT)» |
| **Audio** | schede audio, audio via TCI, DAX dei Flex, livello di ricezione, cartelle, potenza per banda | qui sotto, «Audio» |
| **Tx Macros** | i messaggi liberi già pronti | — |
| **Segnalazione** | log automatico, copia giornaliera del log, PSK Reporter, UDP verso altri programmi e destinatari UDP in più, server TCI, rigctld e DX cluster, uscita ADIF | qui sotto e in «Log e servizi in rete» |
| **Frequenze** | frequenze di lavoro, bande mostrate, offset dei transverter, limiti TX per banda | qui sotto («Offset dei transverter») |
| **QO-100** | impostazioni del satellite QO-100 | «Satelliti e crossband» |
| **Notifiche** | colori e segni delle righe | «Colori, notifiche e filtri» |
| **Registro e LoTW** | già lavorati, fonti del log, utenti LoTW, TQSL e scarichi giornalieri, CTY e CALL3 | qui sotto |
| **Avanzate** | Best S+P, Cloudlog/Wavelog, invio del log a QRZ e Club Log, orologio, cascata, motori della fase tardiva, parametri JT65, eQSL, attività speciali (contest, Fox/Hound) | qui sotto, «Avanzate» |
| **Varie** | righe Modo e Banda, priorità sui PC lenti, rotore | qui sotto, «Varie» |
| **CPU LOAD** | tutte le opzioni che pesano su CPU e RAM in un posto solo, con il carico stimato e quello misurato; pulsante **Profilo leggero per PC vecchi…** | — |

Le caselle della linguetta **CPU LOAD** sono le stesse del loro posto di sempre: quello che cambi lì va al suo posto quando premi **OK**.

> **Menu e Impostazioni sono la stessa scelta.** Alcune voci di menu sono rimaste dove erano e comandano le stesse caselle delle Impostazioni: *Strumenti › Potenza TX e ROS*, *Strumenti › Blocco della TX fra istanze…*, *Strumenti › Server per altri programmi*, *Accessori › FT8/FT4 › Invia 73 dopo RR73*, *Vista › Aspetto › Tema*. Cambi da una parte e si vede anche dall'altra. Le voci del rotore (*Strumenti › Rotore (PstRotator o rotctld)…* e *Strumenti › HOT A/B del meteor scatter per il rotore…*) aprono direttamente le Impostazioni sul riquadro **Rotore** di **Varie**. Un **OK** senza aver cambiato niente non scrive niente nel file delle impostazioni.

> **Sottoprofili.** Se usi più nominativi (per esempio IC8TEM e IC8TEM/P) non serve cambiare ogni volta le Impostazioni: usa i **sottoprofili** (pillola del profilo nella barra blu, tendina o pulsante, secondo la vista), descritti in «Sottoprofili per nominativo» nel capitolo «Installazione e primo avvio». Se cambi nominativo o locatore qui nelle Impostazioni, il sottoprofilo attivo li segue. Se invece cambi radio o scheda audio a seconda dell'uso, fai un **profilo completo** per ciascuna: vedi «Profili completi: radio, audio e impostazioni» nello stesso capitolo.

## Radio (CAT)

Il **CAT** è il collegamento con cui NBMODES legge e cambia la frequenza della radio e la manda in trasmissione. Senza CAT puoi lavorare lo stesso (radio «None»), ma la frequenza la cambi tu a mano e il PTT deve arrivare in un altro modo (VOX, oppure DTR/RTS su una porta seriale).

### Scegliere la radio, passo per passo

1. Apri **Impostazioni › Radio**.
2. Nella tendina **Rig:** scegli la tua radio. Accanto a ogni nome c'è il **motore** che la comanda: «Hamlib», «CAT nativo» (comandi propri di NBMODES per Icom, Kenwood e Yaesu), «Icom LAN», «TCI», «OmniRig», «DX Lab», «HRD». Lo stesso compare nel fumetto, come «Motore: Hamlib». L'elenco riunisce i nomi usati da WSJT-X, JTDX e MSHV: se importi le impostazioni da uno di quei programmi la radio si ritrova senza doppioni.
3. In **Controllo CAT** scegli la **Porta Seriale:** (per esempio COM5). Con una radio di rete il campo si chiama **Server di rete:**, col TCI **Server TCI:**.
4. In **Parametri Porta Seriale** metti il **Baud Rate:** uguale a quello impostato nel menu della radio. Bit di dati, Bits di Stop e Handshake di solito restano su «Predefinito».
5. In **Metodo PTT** scegli come va in trasmissione la radio: **CAT** (il più comune con le radio moderne via USB), **DTR** o **RTS** (su una porta seriale) oppure **VOX**.
6. In **Modo** scegli **Data/Pkt** se la radio ha un modo dati (consigliato), **USB** altrimenti, **Nessuno** se non vuoi che NBMODES tocchi il modo.
7. In **Operazione in Split** scegli **Nessuno**, **Rig** o **Simula** (vedi più sotto).
8. Premi **Test CAT**: se il pulsante diventa verde la radio risponde. Se serve più di un secondo, sotto il pulsante leggi a che punto è il collegamento e alla fine quanto è durato. Poi **Test PTT**: la radio va in trasmissione finché non lo premi di nuovo.
9. Premi **OK**.

> **Prima di Test PTT** metti la radio su un carico fittizio o su un'antenna accordata, a bassa potenza: la radio trasmette davvero.

**Esempio.** IK0NHT ha una radio Icom collegata col cavo USB, che in Windows compare come COM5. Sceglie la radio nell'elenco, Porta Seriale COM5, la stessa velocità del menu CI-V della radio, PTT **CAT**, Modo **Data/Pkt**, Split **Simula**. Test CAT verde, Test PTT va in trasmissione: OK.

> **Hamlib 5: non usarla con NBMODES.** In rete, e dentro alcuni programmi, circolano librerie chiamate `libhamlib-5.dll`. Sono versioni di sviluppo compilate da terzi: il gruppo Hamlib, che è la fonte ufficiale, non ha ancora rilasciato la versione 5 (situazione al 14 dicembre 2026). NBMODES usa la **Hamlib 4.7.2**, l'ultima ufficiale, già compresa nell'installazione: non devi scaricare niente. Non copiare una `libhamlib-5.dll` nella cartella di NBMODES e non rinominarla `libhamlib-4.dll`: le due versioni non sono compatibili e il controllo della radio può sbagliare o bloccarsi. Passeremo alla 5 quando uscirà quella ufficiale e dopo averla provata.

> **«Aggiorna Hamlib» e consumo (dalla 1.13).** Su Windows, con la radio su una porta COM, la Hamlib di NBMODES aspetta la risposta della radio senza tenere occupato il processore. **Aggiorna Hamlib** mette al suo posto quella ufficiale, che non ha questa correzione: la radio funziona lo stesso, ma NBMODES usa più CPU. Per tornare a quella di NBMODES basta reinstallare NBMODES.

### Cerca impostazioni CAT

Se non sai quale porta o quale velocità usare, il pulsante **Cerca impostazioni CAT** (accanto a **Test CAT**) le prova per te.

1. Accendi la radio e collega il cavo. Chiudi gli altri programmi che usano la stessa porta.
2. Scegli la radio nella tendina **Rig:** e, se la conosci, la porta.
3. Premi **Cerca impostazioni CAT**. Una domanda ti dice quante combinazioni di velocità, handshake e RTS proverà su quella porta: rispondi **Sì**.
4. Una barra mostra la prova in corso («Prova 3 di 24:» seguita dalle impostazioni che sta provando). Puoi fermare in ogni momento con **Ferma**.
5. Quando la radio risponde compare «La radio ha risposto.» con le impostazioni trovate e la frequenza letta: premi **Sì** per usarle.

La ricerca non trasmette mai e chiude il controllo della radio finché lavora. Se sulla porta scelta la radio non risponde, ti chiede se provare le **altre porte seriali**: rispondi solo se sei sicuro, perché aprire una porta può muovere per un istante le sue linee RTS e DTR, e se una di quelle porte comanda il PTT di una radio questa potrebbe trasmettere per un attimo. Nel dubbio abbassa la potenza o metti il carico fittizio. Una porta già scelta per il PTT non viene mai provata.

La ricerca funziona solo con le radio comandate da **Hamlib su una porta seriale (COM)**. Si avvia anche dal riquadro rosso di errore della radio nella finestra principale (collegamento **Cerca impostazioni CAT...**).

### Operazione in Split: Nessuno, Rig o Simula

Nei modi digitali conviene trasmettere con il tono audio tra circa 1500 e 2000 Hz, dove il filtro della radio è più pulito. Lo «split» serve a questo: NBMODES sposta la frequenza della radio in trasmissione invece di trasmettere un tono molto alto o molto basso.

| Scelta | Cosa fa | Quando usarla |
|---|---|---|
| **Nessuno** | nessuno split: la radio resta sulla stessa frequenza in ricezione e in trasmissione | radio senza CAT, oppure quando non vuoi che NBMODES tocchi il secondo VFO |
| **Rig** | usa lo split della radio (VFO A per ricevere, VFO B per trasmettere) | radio che gestiscono bene lo split via CAT |
| **Simula** (in inglese *Fake It*) | NBMODES sposta il VFO della radio all'inizio della trasmissione e lo rimette a posto alla fine | la scelta più sicura con quasi tutte le radio; obbligatoria con il «CAT nativo» |

Cose da sapere nella 1.10.0:

- **Simula rimette a posto la frequenza.** Se a fine trasmissione la radio resta sulla frequenza di TX (per esempio per un comando CAT perso a causa del rientro di RF), NBMODES rimanda la frequenza di ricezione, fino a 3 volte. Non manda mai comandi a una radio che risulta ancora in trasmissione e non tocca niente se la radio è già tornata o se l'hai spostata tu. Nel registro dettagliato trovi le righe `FAKE IT: …`.
- **Frequenza non confermata.** In ricezione, se la radio non conferma una frequenza dopo 3 letture, NBMODES rimanda lo stesso comando (fino a 2 volte) prima di dare errore. In trasmissione invece non la rimanda: con le radio che rileggono la frequenza anche in TX (Hamlib) l'errore resta, il controllo della radio si chiude e il PTT si spegne.
- **Nessuno con l'IC-9700 (e radio simili).** Con «Nessuno» il VFO B letto all'apertura non diventa più la frequenza di trasmissione, e se la radio ha lo split rimasto acceso NBMODES lo spegne prima del PTT. Prima poteva succedere di chiamare su 144,360 e trasmettere su 144,277.
- **CAT nativo:** lo split della radio non c'è; se scegli «Rig» compare l'avviso «scegli Operazione split «Simula»».
- **ExpertSDR** (TCI) a volte riaccende lo split da solo cambiando banda: se NBMODES non l'ha chiesto lo rispegne subito.
- **ExpertSDR con split «Rig»** (dalla 1.13): cambiando banda ExpertSDR spegne lo split da solo. NBMODES lo riaccende e aspetta la conferma fino a mezzo secondo, con una seconda prova; prima chiudeva la radio con «Errore di controllo rig». Se la radio si chiude per un guasto proprio mentre NBMODES le stava dando il modo, alla riapertura il modo si rimette da solo (prima poteva restare in LSB, senza decodifiche).

Cose nuove nella 1.11.0:

- **Simula e VFO B.** Con «Simula» un VFO B rimasto da un altro uso (per esempio il CW) non diventa più la frequenza di
  trasmissione. Prima del PTT NBMODES controlla la frequenza di trasmissione della radio: se è fuori di più di 3 kHz la
  corregge; se non ci riesce **non trasmette** e scrive «TX non avviata: la dial di trasmissione …», con l'invito a
  controllare l'Operazione in Split e il VFO B della radio.
- **Senza CAT** (radio «None») alla chiusura si ricordano frequenza, modo e banda, e al prossimo avvio si riparte da lì.
  Prima si ripartiva da 144,174.
- **Pillola «23 cm».** In FT8 porta a 1296,174, in FT4 a 1296,170. Se dopo qualche secondo la radio è rimasta sulla
  banda di prima, la barra di stato lo dice; con IC-9700, IC-9100 e IC-910 consiglia di scambiare MAIN e SUB, perché le
  due non possono stare sulla stessa banda.

**Guardiano del PTT (dalla 1.19.0, solo Windows).** Se NBMODES cade o viene chiuso di forza mentre trasmette, un piccolo programma a parte (`nbm-ptt-guard.exe`) toglie il PTT alla radio. Parte da solo col PTT **CAT** e le radio Hamlib, CAT nativo, TCI, Ham Radio Deluxe e DX Lab Commander; non parte con PTT **DTR**, **RTS** o **VOX**, con OmniRig e con Icom LAN. Tieni comunque attivo il limite di tempo in TX della radio (menu TOT o Time-Out Timer), se c'è.

> **Errore comune:** Split «Rig» su una radio che non gestisce bene il VFO B via CAT. Sintomo: trasmetti su una frequenza diversa da quella che vedi. Prova **Simula**.

### Radio SDR con il TCI

Con le radio SDR che parlano **TCI** (ExpertSDR e SunSDR, Thetis e compatibili) CAT e audio passano tutti e due dalla rete, senza cavi audio.

1. In **Rig:** scegli **TCI-client1** (oppure **TCI-client2** se ti serve una seconda configurazione TCI: ognuna ricorda il suo indirizzo).
2. In **Server TCI:** scrivi indirizzo e porta. Vuoto vuol dire `localhost:40001`. ExpertSDR3 e SunSDR usano la porta 40001, Thetis la 50001. Aggiungi `#2` per il secondo ricevitore (per esempio `localhost:40001#2`).
3. In **Impostazioni › Audio** spunta **Audio RX via TCI** e **Audio TX via TCI**: non serve scegliere una scheda audio.
4. Premi **OK**.

Nel riquadro **Controllo CAT** c'è anche **AGC spento via CAT nei modi MS** (spenta di serie, dalla 1.13): entrando in MSK144, FSK441, JT6M, JTMS o ISCAT NBMODES manda alla radio il comando per spegnere l'AGC. È la stessa scelta del pulsante del promemoria (vedi «L'AGC della radio va spento»); prima, una volta accesa, si spegneva solo nel file `.ini`.

Con il TCI nel riquadro **Controllo CAT** compaiono altre opzioni:

- **Consenti a NBMODES di regolare l'AGC** (spenta di serie, proposta di IZ0JNY). NBMODES regola piano il guadagno di ricezione della radio perché il livello d'ingresso resti attorno a 30 dB sulla barretta del livello. Lavora solo in ricezione (i periodi con anche un istante di TX non contano), comincia a correggere oltre ±6 dB e smette entro ±3 dB, fa al massimo un passo di 3 dB ogni due periodi e non va mai più di 20 dB lontano dal valore trovato all'avvio. Se un picco va in sovraccarico scende comunque. Per tutta la sessione ricorda il guadagno di ogni banda: tornando su una banda già usata riparte da lì. Se cambi tu il guadagno (manopola o ExpertSDR), NBMODES lascia il tuo valore e smette di regolare finché non spegni l'opzione o richiudi la radio. Spegnendo l'opzione o chiudendo la radio il guadagno torna com'era.
- **Buffer audio TX:** il tempo di buffer dell'audio di trasmissione chiesto al programma SDR (da 0 a 500 ms). Di serie «valore dell'SDR»: NBMODES non manda niente e vale quello del programma SDR. Non usarlo per correggere il ritardo della ricezione: sbaglieresti il DT del tuo segnale.
- **Audio a 12 kHz** (spenta di serie): chiede al programma SDR l'audio a 12000 Hz invece che a 48000. Arrivano quattro volte meno dati e NBMODES non deve ricampionare: **consigliata sui PC vecchi**. Se l'SDR non la accetta si continua a 48000 come prima. Vale dalla prossima volta che parte l'audio TCI; alla chiusura l'SDR torna a 48000.

**Se cade il collegamento TCI** (il programma SDR si chiude o cade la rete) NBMODES riprova da solo ogni 5 s, senza finestre, e alla ripresa rimette audio e frequenza. Se il collegamento cade mentre trasmetti, la trasmissione si ferma e resta ferma finché non riabiliti tu la TX.

**Se il server TCI chiude subito il collegamento** (dalla 1.13). Al terzo tentativo di fila il riquadro rosso dice l'indirizzo e che cosa guardare: «Il server TCI su localhost:40001 accetta il collegamento e lo chiude subito: controlla la porta TCI in ExpertSDR/Thetis, o se un altro programma la sta usando». Se invece il programma SDR è aperto ma fermo, leggi «TCI: il programma SDR non è avviato (premi Start/Power in ExpertSDR/Thetis)». Con l'audio dal TCI, mentre il collegamento è giù non compare più un secondo riquadro «Nessun audio in ricezione»: in quello del guasto si aggiunge «Anche l'audio arriva dal TCI: torna da solo.».

**Quando il collegamento TCI si ferma** (dalla 1.11.0). A volte il programma SDR resta appeso con il collegamento ancora aperto (programma bloccato, SunSDR che perde la rete, PC che si riprende dalla sospensione). Ora NBMODES se ne accorge:

- dopo 5 secondi senza messaggi manda una prova al programma SDR;
- se l'audio RX non arriva da 10 secondi ma il collegamento risponde, richiede di nuovo l'audio (al massimo ogni 30 secondi);
- dopo 20 secondi senza segni di vita chiude il collegamento e si ricollega da solo ogni 5 secondi, mai mentre trasmetti.

Compare il riquadro **«Collegamento TCI perso»** con «Il programma SDR (ExpertSDR, Thetis...) ha smesso di rispondere con il collegamento TCI ancora aperto.» (oppure «…ha chiuso il collegamento TCI.») e «NBMODES si ricollega da solo ogni 5 s; non trasmette niente finché il collegamento non torna.». Nella barra di stato leggi «TCI: nessun collegamento con il programma SDR da … s» e, al ritorno, «TCI: di nuovo collegato al programma SDR dopo … s.»

> **Da dove vengono.** La ripresa del collegamento TCI prende l'idea da JTDX-VU di Manoj Kumar R, VU2CPL (GPLv3). **Buffer audio TX:**, **Audio a 12 kHz** e il guadagno ricordato per banda nell'AGC vengono da idee di JTDX 2.2.160 (squadra JTDX di UA3DJY ed ES1JA, GPLv3).

**Radio in TX senza NBMODES** (dalla 1.13, solo TCI). Se la radio trasmette ma NBMODES non glielo ha chiesto (MOX rimasto premuto, un altro programma, un comando perso), dopo **10 secondi** compare il riquadro rosso **«La radio è in TX ma NBMODES non trasmette»**. Dopo **20 secondi** NBMODES manda lo stop alla radio e lo scrive nel registro. Se la radio non obbedisce lo ripete altre due volte, poi ti dice di rimetterla in ricezione a mano. Un MOX breve a mano resta libero, e le trasmissioni di NBMODES (messaggi, Multi Answer, Tune, CW, JTTY) non vengono mai fermate da questo controllo. **Attenzione:** se trasmetti con un altro programma sullo stesso ricevitore dell'SDR per più di 20 secondi di fila (per esempio in WSPR o in fonia), NBMODES lo ferma: in quel caso chiudi NBMODES o usa l'altro ricevitore.

**Frequenza rifiutata.** Se l'SDR non accetta una frequenza compare: «L'SDR non ha accettato la frequenza via TCI. Il collegamento TCI resta aperto: scegli un'altra frequenza o banda.» La finestra torna da sola alla frequenza vera dell'SDR, così non decodifichi sulla banda sbagliata.

### Icom LAN

Con le Icom che hanno la presa di rete (IC-7300MK2, IC-705, IC-9700, IC-7610, IC-905) puoi scegliere la radio **Icom LAN**: CAT, PTT e audio a 48 kHz passano dal cavo di rete, senza cavo USB né scheda audio.

1. Sulla radio accendi **Network Control** e imposta utente e password di rete. Metti su **LAN** l'ingresso di
   modulazione del modo DATA che usi: sull'IC-7610 è *SET › Connectors › MOD Input › DATA1 MOD*, di fabbrica su ACC. Se
   resta così la radio va in trasmissione ma senza audio.
2. In **Rig:** scegli «Icom LAN». In **Server di rete:** scrivi l'indirizzo della radio (per esempio `192.168.1.50`).
3. Nel riquadro **Icom LAN** che compare scrivi **Utente:** e **Password:** (la password resta nel portachiavi del sistema, mai nel file delle impostazioni). **Porta CI-V:** e **Porta audio:** di solito restano 50002 e 50003.
4. La casella **Audio RX e TX in rete (48 kHz)** è spuntata di serie: l'audio passa dal cavo di rete e il PTT va via CAT. Toglila se preferisci l'audio dalla scheda audio.

Sull'IC-7610, in *SET › Connectors › LAN AF/IF Output*, lascia **Output Select** su AF e metti **AF SQL** su OFF (Open),
se no a squelch chiuso l'audio può fermarsi. Tieni spento il **Dualwatch** e scelta la banda **Main**.

Se accendi lo split sulla radio, NBMODES lo spegne prima di trasmettere. Il numero del DATA (D1, D2, D3) e il filtro che
hai scelto sulla radio restano i tuoi.

Il modello si riconosce da solo al collegamento. *Ancora da collaudare con tutte le radio.*

Il collegamento segue il protocollo Icom come lo documentano wfview (Elliott Liggett W6EL, Phil Taylor M0VSE e collaboratori, GPLv3) e kappanhang (Norbert Varga HA2NON, MIT); il nucleo viene da MSHV-IC8TEM di IC8TEM.

### Dati del RIG: potenza e ROS

- **Leggere e visualizzare PWR e SWR**: con le radio Hamlib che lo permettono, NBMODES legge potenza e ROS durante la trasmissione e li mostra.
- **Yaesu FT-847** (dalla 1.11.0, voce 504): spunta questa casella e metti il tasto **METER** della radio su **PO**: in
  trasmissione NBMODES mostra la potenza come JTDX (watt indicativi, dal misuratore della radio). La potenza dell'FT-847
  **non si imposta via CAT**: al posto del cursore **Potenza** c'è la scritta «Potenza: dalla radio».
- **Ferma la TX se il ROS resta sopra** [soglia] **per** [secondi]: spenta di serie. Serve la casella sopra (Hamlib) oppure una radio TCI. Se durante la trasmissione il ROS resta sopra la soglia (2,5 di serie) per i secondi scelti (2 di serie, da 0 a 10; con 0 la casella mostra «2 letture»: bastano due letture alte di fila), NBMODES ferma la TX, mostra un avviso e scrive il motivo nel registro dettagliato. Sulle bande con transverter non interviene. La soglia (da 1,2 a 5,0) è la stessa di *Strumenti › Potenza TX e ROS › Ferma la TX oltre il ROS*. L'idea (ROS sopra soglia per 2 s di fila, poi TX ferma) è di VU3EXH, dal firmware dell'sBITX.

> **Consiglio:** se il controllo si accende «a vuoto» con l'accordatore che lavora nei primi istanti, alza i secondi invece di alzare la soglia.

**Accendere e spegnere la radio (dalla 1.11.0, come in JTDX).** Nella stessa scheda ci sono due caselle, spente di
serie: **Accendi la radio all'avvio** e **Spegni la radio alla chiusura**. A mano: **☰ › Strumenti › Accensione della
radio › Accendi la radio** e **Spegni la radio…**. Lo spegnimento chiede sempre conferma e non avviene mai in
trasmissione o con Abilita TX acceso; dopo uno spegnimento a mano il CAT non si riapre da solo. Funziona con le radio
Hamlib che lo permettono e col CAT nativo Kenwood e Yaesu; con le Icom solo lo spegnimento, col TCI solo l'accensione.

**ALC e potenza.** Sotto il ROS, nello stesso riquadro **Dati del RIG**:

- **Abbassa Vol TX quando lavora l'ALC della radio** (accesa di serie): vedi «ALC e Vol TX» qui sotto.
- **Avvisa se l'ALC resta sopra metà scala** (spenta di serie): se in trasmissione l'ALC resta sopra il 50 % per 3
  secondi, la barra di stato avvisa una volta per trasmissione. Abbassa Vol TX: nei modi digitali l'ALC non deve lavorare.
- **Avvisa se la potenza scende sotto la metà** (spenta di serie): se in trasmissione la potenza letta resta per 3 secondi
  sotto la metà di quella della trasmissione precedente sulla stessa banda, la barra di stato avvisa una volta. Controlla
  antenna, amplificatore e cavi.

I due avvisi vogliono potenza e ROS letti dal CAT.

**Taratura dell'ALC col Tune › ALC voluto:** (riquadro sotto le caselle). È la lettura dell'ALC che vuoi alla fine della
taratura (da 5 a 25 %, di serie 20 %). La taratura si avvia da **Strumenti › Taratura dell'ALC col Tune…**: chiede
conferma, **trasmette una portante** (Accorda) per al massimo 25 s e muove Vol TX finché l'ALC della radio arriva al
valore voluto. Serve una radio che manda l'ALC via CAT. Resta sotto il 30 %: sopra, NBMODES abbassa Vol TX da solo
durante la trasmissione. Usa il carico fittizio o un'antenna accordata.

**ALC e Vol TX.** Con **Abbassa Vol TX quando lavora l'ALC della radio** (accesa di serie; è la stessa casella di
**☰ › Strumenti › Potenza TX e ROS**) NBMODES abbassa il Vol TX quando l'ALC della radio lavora troppo, al massimo di 6 dB sotto il valore che hai
scelto tu, e lo dice nella barra di stato. Dalla 1.11.0 quel limite resta fermo (prima scendeva un po' a ogni riavvio,
Tune o cambio di banda) e il Vol TX non cala più con le radio che mandano l'ALC solo come 0 o 100 % (per esempio
l'Elecraft K4). Il limite si azzera quando muovi tu il Vol TX o fai la taratura ALC.

### Quando il CAT si interrompe

Capita: la radio si spegne, il cavo USB si scollega, un altro programma prende la porta. NBMODES si comporta così:

- **Si ricollega da solo**, senza finestre: un tentativo ogni 5 s per il primo minuto, poi uno ogni 30 s. Mai durante la trasmissione, e non mentre le Impostazioni sono aperte.
- **Radio spenta all'avvio** (dalla 1.13): se la radio non risponde, dopo qualche secondo il **Monitor** si accende lo stesso: cascata e decodifiche funzionano. Finché la radio non risponde NBMODES non le manda nessun comando, non segnala spot e **non trasmette** (nemmeno Tune e JTTY): un riquadro dice che la radio non è collegata. Se scegli una frequenza, la radio ci va appena risponde; quando si collega torna tutto normale. Il Monitor resta spento se hai scelto «Monitor spento all'avvio» nelle Impostazioni, se l'audio arriva dal TCI, in Echo e in FreqCal, o se hai già premuto **Monitor** o **Stop**. Se provi a trasmettere, il riquadro rosso dice «Trasmissione non partita: radio non collegata».
- Nella finestra principale compare il riquadro rosso «Errore di controllo rig» con il motivo e la frase «NBMODES si ricollega da solo ogni 5 s; la trasmissione resta spenta finché non la riabiliti. Dopo il primo minuto riprova ogni 30 s.» Il riquadro ha i collegamenti **Impostazioni**, **Cerca impostazioni CAT...** e (dalla 1.11.0) **Dettagli**, che apre gli ultimi messaggi di Hamlib (anche nel registro dettagliato) oppure dice «Hamlib non ha dato altri dettagli.».
- Dalla 1.11.0 il riquadro mostra dell'errore di Hamlib solo la frase finale, quella che serve. Se la porta è occupata («Access denied» o porta già aperta) aggiunge: «La porta della radio è tenuta da un altro programma, o da una copia di NBMODES che non si è chiusa: stacca per qualche secondo il cavo USB della radio (oppure riavvia Windows).»
- **Radio ferma dentro il driver** (dalla 1.11.0): a volte il collegamento resta appeso dentro il driver della porta e la radio non riceve più i comandi. NBMODES controlla ogni 5 secondi; se dopo 45 secondi la radio non ha ancora risposto, compare il riquadro e un messaggio nella barra di stato: «La radio non risponde: il collegamento è fermo da … s dentro il driver della sua porta, quindi i cambi di banda e di frequenza non le arrivano. Stacca per qualche secondo il cavo USB della radio (oppure spegnila e riaccendila): NBMODES si ricollega da solo.» Quando torna: «La radio risponde di nuovo.»
- Se scegli una banda mentre la radio è ferma, la banda viene scelta lo stesso e la radio ci va appena risponde (fumetto «La radio non è collegata (NBMODES si sta ricollegando): … è scelta e la radio ci andrà appena risponde.»). La trasmissione invece non parte: «TX non avviata: la banda scelta non è ancora arrivata alla radio.»
- Se la radio non risponde proprio, il riquadro aggiunge: «La radio non risponde: è accesa? Il cavo e la porta sono giusti? Un altro programma (Ham Radio Deluxe, Log4OM, N1MM...) sta usando la porta della radio?»
- La **trasmissione resta spenta** finché non premi tu **Abilita TX**.
- Se una banda viene **rifiutata dalla radio** (per esempio i 144 MHz su una radio solo HF) compare subito un avviso che non blocca: puoi cambiare banda e la frequenza resta modificabile.

**Errori isolati del CI-V** (IC-7300 e simili): Hamlib riprova la lettura tre volte prima di chiudere il controllo. Consiglio: tieni spento *CI-V Transceive* nel menu della radio e non mettere altri programmi sulla stessa porta CI-V.

Per capire cosa non va:

- **Aiuto › Controllo della stazione…** fa un controllo che non cambia niente: porte COM, schede audio, altri programmi radio aperti, orologio di Windows, UDP verso il log, e cosa è cambiato rispetto a una sessione che funzionava.
- **File › Log verboso › CAT della radio in dettaglio (log più grande)** scrive nel registro dettagliato ogni scambio con la radio. Accendilo solo per cercare un problema e poi spegnilo: il file cresce in fretta.

**Chiusura e copia appesa** (dalla 1.11.0). Alla chiusura NBMODES aspetta la radio al massimo 10 secondi, poi salva ed esce anche se il driver della porta è fermo. Dopo la 1.12.0 (voce 652) vale anche per la scheda audio e per l'SDR (al massimo 5 secondi) e per tutta la chiusura (al massimo un minuto); QSO, log e impostazioni si salvano prima di queste attese. Solo un'importazione di QSO in corso si aspetta sempre, prima di quel minuto, per non lasciare il log a metà. Su Windows una copia ferma dentro il driver di una porta può restare in Gestione attività anche dopo: NBMODES riparte lo stesso. Se al prossimo avvio trova una copia di NBMODES rimasta aperta:

- se quella copia si sta ancora chiudendo, dice «La copia precedente di … si sta ancora chiudendo: aspetto che finisca...» (di solito pochi secondi, al massimo poco più di un minuto, con il pulsante **Non aspettare**);
- se dopo l'attesa si sta ancora chiudendo, dice che forse sta salvando i suoi file o finendo un'importazione di QSO: lascia **Annulla** e riprova dopo un minuto, perché chiuderla di forza può lasciare il log scritto a metà;
- se quella copia non risponde, dice «… è già in esecuzione, ma quella copia non risponde (forse si è bloccata durante la chiusura).» con il pulsante **Chiudi la copia bloccata e riparti normalmente**;
- se nemmeno Windows riesce a chiuderla, la copia è ferma dentro il driver della porta della radio: stacca per qualche secondo il cavo USB della radio;
- un blocco rimasto da una copia che non c'è più si toglie da solo, senza domande;
- se dice «… è già aperto», cerca prima quella copia nella barra delle applicazioni (sul Mac nel Dock): può essere solo ridotta a icona. Se non ha nessuna finestra, il messaggio spiega come chiuderla: da Gestione attività su Windows, con Opzione-Comando-Esc e **Uscita forzata** sul Mac.

Sul Mac il doppio clic su un NBMODES rimasto acceso senza finestre non mostra niente, nemmeno un messaggio: premi **Opzione-Comando-Esc**, scegli NBMODES, clicca **Uscita forzata** e aprilo di nuovo.

### Offset dei transverter

Con un transverter (per esempio radio a 144 MHz per lavorare a 10368 MHz) NBMODES deve sapere di quanto spostare la frequenza.

1. Apri **Impostazioni › Frequenze**, linguetta **Transverter e calibrazione**, riquadro **Informazioni Stazione**.
2. Aggiungi una riga per la banda e scrivi l'**Offset** = frequenza della radio − frequenza mostrata. Esempio: radio a 144 MHz per mostrare 10368 MHz → offset −10224 MHz.
3. Se in trasmissione l'offset è diverso (transverter con oscillatori separati), scrivilo nella colonna **Offset TX**; «= RX» vuol dire uguale alla ricezione. L'Offset TX si usa con Split **Rig** o **Simula**.
4. Seleziona la riga: sotto la tabella leggi dove andrà la radio, per esempio «3cm: per mostrare 10368,200 MHz la radio andrà a 144,200 MHz». Se il segno è sbagliato e la radio andrebbe sotto 0 Hz, te lo dice.

**Le tre linguette della scheda Frequenze.** **Frequenze di Lavoro** ha la tabella a tutta altezza, che si legge anche a 1024x768; sopra ci sono i filtri **Banda:** e **Modo:** e i pulsanti per inserire ed eliminare le righe. I filtri nascondono soltanto: le altre righe restano nell'elenco, e *Elimina* toglie solo quelle che vedi. **Bande e limiti TX** ha **Bande mostrate** e **Limiti TX per banda**. **Transverter e calibrazione** ha **Informazioni Stazione** e la calibrazione di frequenza.

Nella linguetta **Bande e limiti TX**, il riquadro **Bande mostrate** ti fa spegnere le bande che non usi, come in MSHV: spariscono dalle pillole e dagli elenchi delle bande, ma le loro frequenze restano nell'elenco.

**Limiti TX per banda.** Sotto **Bande mostrate** c'è il riquadro **Limiti TX per banda**: scegli la **Banda:** e scrivi i limiti **da** … **a** … in MHz. Di serie vale tutta la banda (ADIF); restringili alla tua licenza. **Banda di serie** torna a tutta la banda. Se stai per trasmettere fuori dai limiti, NBMODES lo chiede prima con la finestra «Trasmissione fuori dai limiti di banda»: **Annulla**, **Trasmetti comunque** oppure **Correggi limiti**. È solo un avviso: decidi tu.

### Pedale T/R

Il riquadro **Pedale T/R** (casella **Usa il pedale**, **Porta:** e **Ingresso:**) serve a passare in trasmissione con un pedale collegato a una linea di stato di una porta seriale, come Accorda ma senza tono. È pensato per l'EME in CW manuale con la correzione Doppler. Usa una porta che non serve né al CAT né al PTT; le trasmissioni col pedale si fermano dopo 3 minuti.

### Più programmi sulla stessa radio

Spesso il log (Log4OM, N1MM, un programma per il rotore…) vuole leggere la frequenza della radio mentre NBMODES la usa. Una porta seriale però la può aprire un solo programma. Invece di un ripartitore di porte (com0com e simili) usa i server di NBMODES:

- **Strumenti › Server per altri programmi › Server rigctld per altri programmi (127.0.0.1:4532)**: gli altri programmi scelgono la radio Hamlib «NET rigctl» (modello 2) con indirizzo `127.0.0.1:4532`. Leggono e impostano la frequenza di NBMODES senza aprire la porta CAT della radio. Il PTT resta a NBMODES.
- **Strumenti › Server per altri programmi › Server TCI per gli altri programmi (ws://127.0.0.1:41001)**: per i programmi che parlano TCI (log, pannelli, skimmer). Ricevono l'audio RX e lo stato CAT; la trasmissione resta a NBMODES. I dettagli sono in «Il server TCI per gli altri programmi», qui sotto.

Le due voci sono spente di serie; una spunta le accende e la scelta resta al prossimo avvio. Le stesse scelte sono in **Impostazioni › Segnalazione**: casella **Server TCI acceso** nel riquadro **Server TCI per gli altri programmi**, e **Server rigctld (Hamlib NET rigctl), porta** nel riquadro **Altri server per gli altri programmi**. Lì puoi cambiare la porta del server rigctld (di serie 4532): la porta nuova vale dal prossimo avvio di NBMODES. Se la porta è già occupata la voce si spegne e compare un avviso: per il server rigctld «La porta 4532 è già in uso (c'è un altro rigctld avviato?)», per il server TCI «La porta 41001 è già in uso».

**Esempio.** IZ7NLJ usa NBMODES e un programma di log sullo stesso PC. In NBMODES accende il server rigctld. Nel programma di log sceglie la radio Hamlib «NET rigctl», indirizzo `127.0.0.1:4532`. Ora il log segue la frequenza di NBMODES e nessuno dei due litiga per la porta COM.

**Perché è meglio di un ripartitore.** Con un ripartitore sulla porta CAT arrivano anche le risposte destinate all'altro programma. NBMODES le scarta, ma se per 8 volte di fila non riceve la risposta alla lettura di potenza e ROS mostra il riquadro **«CAT: risposte mancanti»**: frequenza e PTT continuano a funzionare, e l'avviso ti dice di collegare gli altri programmi al server rigctld.

#### Il server TCI per gli altri programmi

Il server TCI fa passare l'audio e il CAT di NBMODES ai programmi che parlano TCI, per esempio uno skimmer, un pannello o un log su questo PC o su un altro PC di casa.

**Come si accende.** Spunta **Strumenti › Server per altri programmi › Server TCI per gli altri programmi**, oppure **Server TCI acceso** in **Impostazioni › Segnalazione › Server TCI per gli altri programmi** (è lo stesso interruttore). Il testo della voce dice l'indirizzo vero a cui collegarsi, per esempio `ws://127.0.0.1:41001`, oppure `ws://192.168.1.10:41001` con la rete locale. Nel programma esterno scegli una radio TCI con quell'indirizzo.

**I parametri.** Si cambiano da **Strumenti › Server per altri programmi › Parametri del server TCI…**. Gli stessi campi sono anche in **Impostazioni › Segnalazione**, nel riquadro **Server TCI per gli altri programmi**. I due posti restano sempre allineati e la scelta si salva nel file di configurazione.

- **Porta**: di serie 41001. Non può essere quella del server TCI della radio (ExpertSDR 40001, Thetis 50001), né quella del server rigctld, né una già occupata. All'OK compare il motivo in rosso.
- **In ascolto su**: **Solo questo PC (127.0.0.1)**, la scelta di serie e la più sicura, oppure **Rete locale**. Con la rete locale può collegarsi ogni PC di casa, senza password. NBMODES rifiuta gli indirizzi pubblici e le pagine web aperte nel browser, ma non aprire mai questa porta sul router. Windows può chiedere di far passare NBMODES dal firewall: permettilo solo per le reti private.
- **Audio RX**: se è spuntato, i programmi che lo chiedono ricevono l'audio che NBMODES sta ricevendo, dalla scheda audio o dal TCI della radio. **Audio di serie** è il formato per chi non ne chiede uno: frequenza di campionamento (12000, 24000 o 48000 Hz), tipo di campioni e mono o stereo. Quasi tutti i programmi TCI scelgono da soli il loro formato.
- **CAT**: **Solo lettura** oppure **Lettura e cambio di frequenza**. In sola lettura i programmi vedono frequenza, modo, split e stato di trasmissione, ma non cambiano niente.

**Riparte da solo.** Se il server è acceso, all'OK riparte da solo con i parametri nuovi. Con porta, indirizzo o formato di serie nuovi i programmi collegati si scollegano e si ricollegano. Audio sì/no e CAT valgono subito, senza scollegare nessuno.

**Cosa passa:**

- l'audio RX, nel formato che il programma chiede;
- la frequenza, il modo reale della radio, il VFO di TX, lo split e lo stato di trasmissione, aggiornati appena cambiano;
- se scelto nei parametri, il cambio di frequenza dal programma esterno (non durante la trasmissione).

**Cosa resta bloccato:** trasmissione, audio TX, split e modo. Il PTT resta di NBMODES, con le sue protezioni sulla TX. Un altro programma non può mandare in aria NBMODES. Il modo e lo split li tiene NBMODES perché vanno con il modo digitale in uso. Se un log cambiasse il modo, NBMODES fermerebbe la TX e rifiuterebbe i cambi di frequenza. Con il modo non controllato, un segnale FT8 potrebbe uscire in CW o in AM.

#### Blocco della TX fra istanze

Se apri due o più NBMODES (avviati con `--rig-name`) che condividono un'antenna, un amplificatore o una banda, puoi impedire che trasmettano insieme.

1. In ogni istanza apri **Strumenti › Blocco della TX fra istanze…**, oppure **Impostazioni › Radio**, in fondo al riquadro **Metodo PTT** (è la stessa scelta).
2. Spunta **Blocca la TX se un'altra istanza sta trasmettendo**.
3. In **Gruppo di blocco:** scrivi lo stesso nome in tutte le istanze che si devono bloccare a vicenda (per esempio `antenna 1`; maiuscole e spazi ai lati non contano).
4. Premi **OK**.

Quando un'istanza del gruppo trasmette, le altre non partono: nella barra di stato leggi «TX bloccata: l'istanza «…» del gruppo di blocco «…» sta trasmettendo. La TX parte quando finisce, se è ancora in tempo, altrimenti nel prossimo periodo di TX.» Funziona solo sullo stesso PC, senza rete. Se un'istanza si chiude male il blocco si libera subito; se invece resta aperta ma bloccata, il blocco si libera dopo 20 s. È spento di serie. L'idea viene dal «transmit interlock» di WS-Hub di WA1HCO; il codice di NBMODES è scritto da capo.

#### Due NBMODES sulla stessa radio: solo ascolto

Dalla 1.11.0, se apri un secondo NBMODES con la **stessa radio** di uno già aperto, il secondo non si blocca contendendo la porta: parte **senza CAT, in solo ascolto**. Compare il riquadro **«Radio già in uso»**: «Un altro NBMODES comanda già la radio «…» (…). Questa copia parte senza CAT per questa sessione: riceve solo l'audio, non comanda la radio e non trasmette. Le impostazioni non cambiano: per comandare la radio da qui chiudi l'altro NBMODES e riavvia questo.»

- Abilita TX, Tune e CQ sono grigi; la riga TX dice «Solo ascolto: la radio è comandata da un altro NBMODES, niente TX.».
- **Test CAT** (*Impostazioni › Radio*) in questa copia resta **rosso** e il Test PTT resta spento: il messaggio «Radio
  già in uso» dice che da questa copia la prova non si può fare.
- Con l'audio via TCI la seconda copia non riceve nemmeno l'audio.
- Vale per la stessa porta COM o lo stesso TCI (stesso indirizzo, porta e ricevitore: RX1 e RX2 della stessa radio non si bloccano a vicenda). Non vale per None, rigctld, Omni-Rig, DX Lab, HRD e FLRig, che sanno già condividere la radio.
- Quando la radio torna libera compare «Questo NBMODES comanda di nuovo la radio.».

### Yaesu FTX-1: MAIN e SUB con due NBMODES

Con lo Yaesu FTX-1 si possono seguire due bande insieme (ricevitore MAIN e SUB) con **due NBMODES**, uno per ricevitore. Serve il proxy **ftx1_rigwrap** di Takeshi Mishima, JK1VUZ (github.com/takeshi-mishima/ftx1_rigwrap): non fa parte di NBMODES, va scaricato e avviato a parte seguendo le sue istruzioni.

1. Avvia il proxy. Parla con la radio attraverso `rigctld` di Hamlib (modello 1051, porta COM «Enhanced», di solito sulla porta 4534) e offre due porte: una per MAIN (di solito 4535) e una per SUB (di solito 4536). Controlla i numeri nella guida del proxy.
2. Avvia due istanze con nomi diversi: `nbmodes --rig-name=MAIN` e `nbmodes --rig-name=SUB`. Ognuna ha impostazioni, log e cartelle sue. Con **Vista › Colore dell'istanza…** puoi dare a ognuna un colore diverso, per non confonderle.
3. In ciascuna, **Impostazioni › Radio**: radio **Hamlib NET rigctl**, server `127.0.0.1:4535` (MAIN) oppure `127.0.0.1:4536` (SUB); PTT **CAT**; Modo **Data/Pkt**; Split **Nessuno** o **Simula** (mai «Rig»).
4. Audio: ogni istanza usa il suo canale. Il proxy porta lo strumento `ftx1_audio_swap` e la sua guida spiega come dividere i canali con Equalizer APO.

Trasmette solo l'istanza della banda operativa della radio; l'altra resta in ascolto. Non accendere **Abilita TX** in tutte e due. Per maggiore sicurezza accendi in tutte e due il **Blocco della TX fra istanze** con lo stesso gruppo.

> **PC vecchi:** due istanze di NBMODES vogliono il doppio di RAM e di CPU. Su un PC con 4 GB e 2 core usa la vista compatta e controlla in *Aiuto › Risorse (RAM e CPU)…* quanta RAM e CPU usano NBMODES e i suoi decoder.

## Audio

Nella scheda **Audio** scegli da dove arriva il suono della radio e dove va il suono da trasmettere.

1. Apri **Impostazioni › Audio**, riquadro **Scheda audio**.
2. In **Ingresso:** scegli la scheda che riceve l'audio della radio (per le radio con USB di solito si chiama «USB Audio CODEC» o simile). Accanto scegli il canale: **Mono**, **Sinistro** o **Destro**.
3. In **Uscita:** scegli la scheda che porta l'audio alla radio, con il suo canale.
4. Se hai appena collegato la radio e non la vedi nell'elenco, premi **Ricaricare**. **Ordina alfabeticamente** mette le schede in ordine di nome.
5. Premi **OK** e guarda la barretta del livello nella finestra principale: con la radio su una banda vuota deve stare attorno a 30 dB.

Altre caselle della scheda:

- **Audio RX via TCI** e **Audio TX via TCI**: con una radio TCI l'audio arriva e parte dalla rete (vedi «Radio SDR con il TCI»).
- **Ricorda le impostazioni di potenza per banda** › **Trasmetti** e **Accorda**: NBMODES ricorda il livello di Vol TX per ogni banda, separato per la trasmissione e per Accorda.
- **Cartella di salvataggio** e **Cartella AzEl**: dove vanno i file WAV e il file azel.dat.

**Livello di ricezione** (riquadro subito sotto **Scheda audio**):

- **Regola Vol RX da solo (livello vicino a 30 dB)** (spenta di serie): solo in ricezione, al massimo un passo di 3 dB del cursore Vol RX ogni due periodi, quando la media resta fuori da 24-36 dB. I periodi con trasmissione non contano. Non si usa insieme all'AGC del TCI.
- **Avvisa quando l'ingresso della scheda audio è saturo** (accesa di serie): un messaggio nella barra di stato (al massimo ogni 5 minuti) quando molti campioni arrivano a fondo scala prima di Vol RX. Vol RX non può rimediare: abbassa l'uscita USB/AF della radio o il livello di registrazione di Windows.

**Vol RX e Vol TX.** I due cursori del volume sono nella scheda dei comandi della finestra principale (dove esattamente dipende dalla vista e dalla larghezza della finestra). Il valore in dB si può anche scrivere a mano. Vol RX regola il livello che arriva al decoder; Vol TX il livello mandato alla radio. Regola Vol TX in modo che l'ALC della radio si muova appena, o niente.

**La spia dell'audio.** Nella scheda Stato una spia indica il livello di ingresso. Se in ricezione non arriva audio per più di 5 s compare il riquadro rosso **«Nessun audio in ricezione»**, che dice da dove doveva arrivare (la scheda audio, l'audio TCI della radio o l'SDR) e ti manda a controllare *Impostazioni › Audio*. La TX si ferma e **Abilita TX** si spegne: quando l'audio torna lo riaccendi tu. Con una normale scheda audio NBMODES la riavvia da solo ogni 5 s finché l'audio torna. La cerca per nome e non ne apre un'altra. Vale anche per la scheda dentro la radio, se la radio era spenta quando hai aperto NBMODES: quando la accendi l'audio parte da solo entro mezzo minuto, in ricezione e in trasmissione, senza passare dalle Impostazioni. Se manca la scheda di trasmissione la TX si ferma con un errore, invece di uscire da un'altra. Se invece l'audio arriva ma è tutto muto, la spia scrive «muto: radio spenta, ingresso sbagliato o silenziato?» e, dopo un periodo intero di ascolto (almeno 20 s), compare il riquadro **«Audio di ricezione muto»**.

**Potenza.** Accanto a Vol TX compare il cursore **Potenza** (0–100 %) solo se la radio, collegata via CAT con Hamlib, permette di leggere e cambiare la potenza RF. All'apertura della radio NBMODES legge la potenza e la mostra; la cambia soltanto quando muovi il cursore (un solo comando quando il cursore si ferma) e poi rilegge il valore preso davvero dalla radio. Con le radio che non la offrono (o con CAT «None», OmniRig, TCI) il cursore resta nascosto.

### FlexRadio: le DAX di SmartSDR

Con un FlexRadio l'audio passa dalle schede virtuali **DAX** di SmartSDR. Per Windows sono normali schede audio: si scelgono nello stesso elenco delle altre. NBMODES ti aiuta a sceglierle.

1. Avvia SmartSDR e DAX.
2. In **Impostazioni › Radio** scegli una radio Flex: «FlexRadio 6xxx» oppure «FlexRadio SmartSDR Slice A…H».
3. Apri **Impostazioni › Audio**. Sotto l'elenco delle schede compare la riga «Schede audio DAX di SmartSDR trovate: …» e il pulsante **Usa le DAX**.
4. Premi **Usa le DAX**: in **Ingresso:** va la «DAX RX» della tua slice (slice A = canale 1, B = 2, e così via) e in **Uscita:** la «DAX TX», tutte e due in Mono. Finché non premi il pulsante non cambia niente.
5. Premi **OK** per salvare (Annulla scarta la scelta).

Due regole: il canale DAX che SmartSDR assegna alla slice deve essere quello della scheda «DAX RX» scelta, e le DAX non devono essere la scheda audio predefinita di Windows. Se compare «FlexRadio: schede audio DAX non trovate. Avvia SmartSDR e DAX, poi premi «Ricaricare».», fai proprio questo. L'elenco delle schede si legge solo con una radio Flex scelta, così chi non ha un Flex non perde tempo all'apertura (utile sui PC lenti). *Ancora da collaudare con un Flex vero.*

## Generale: auto-sequenza

La scheda **Generale** contiene i dati della stazione e il comportamento dell'auto-sequenza, cioè di NBMODES quando porta avanti il QSO da solo.

**Dettagli Stazione.** Scrivi **Mio Nominativo:** e **Mio locatore:** (4 o 6 caratteri, per esempio JN70). **Locatore automatico** permette a un programma esterno di cambiare il locatore; **Regione IARU:** serve per le frequenze della tua regione. Questi dati vanno nei messaggi che trasmetti e nel log: controllali con cura.

**Grafica** (il riquadro che in WSJT-X si chiama «Display»). Oltre a lingua (serve il riavvio), caratteri e righe vuote, c'è **Schermo (dal prossimo avvio):**

- **Automatico (piccolo sotto 1600x900)**: decide il programma all'avvio (scelta di serie);
- **Schermo piccolo (es. 1440x900, 1366x768)**: pulsanti e campi più sottili, carattere di serie MS Shell Dlg 2 a 10 punti;
- **Schermo normale**.

Nello stesso riquadro:

- **Tema:** i colori di tutto il programma. Cambia subito, senza riavvio. È la stessa scelta di *Vista › Aspetto › Tema*.
- **Prefisso del paese accanto al nome** (spenta di serie): nelle righe decodificate scrive il prefisso prima del nome del paese (per esempio «IT9 Sicilia»).
- **Fumetti dei menu** (accesa di serie): mostra le spiegazioni quando il puntatore si ferma su una voce di menu.

**Modi non ancora collaudati in aria.** La casella **Abilita JTTY (sperimentale)** (dalla 1.12.0) è spenta di serie: JTTY non è ancora stato provato in aria con NBMODES. Spuntandola il modo si può scegliere; togliendo la spunta torna il blocco (e se stavi usando quel modo si torna a FT8 dopo OK). Q65 e JT65 sono sempre abilitati dalla 1.15.0.

### Comportamento: quando NBMODES smette di chiamare

Nel riquadro **Comportamento**, sulla riga del watchdog, ci sono le regole che fermano o cambiano la trasmissione automatica:

| Casella | Cosa fa | Di serie |
|---|---|---|
| **Tx watchdog:** | minuti di trasmissione senza che tu tocchi niente dopo i quali la TX si ferma. Lo stesso valore è anche nella finestra principale | come WSJT-X |
| **Ripetizioni senza risposta:** | dopo quante trasmissioni dello stesso messaggio senza risposta l'auto-sequenza si arrende («mai» = 0) | 4 |
| **poi CQ** | spenta: finite le ripetizioni la TX si ferma (Abilita TX spento, il nominativo DX resta). Accesa: il DX si cancella e si torna al CQ | spenta |
| **MS: rinuncia dopo:** | nei QSO random in meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), con Auto acceso, dopo quanti minuti senza un ping della stazione chiamata si torna al CQ | 10 min |
| **Ferma la TX senza operatore dopo:** | dopo tanti minuti senza mouse né tastiera su NBMODES finisce il QSO in corso, poi la TX si ferma e la riabiliti solo tu (dalla 1.19.0, vedi sotto) | mai |
| **Ferma la TX se il DX non è decodificato per:** | ferma la TX (il nominativo DX resta) quando la stazione che chiami non si decodifica proprio, nemmeno mentre parla con altri, per tanti periodi di fila. Valori: «mai», poi da 2 in su | mai |
| **poi attendi il DX e richiamalo appena è decodificato** | quando scatta lo stop di sopra, NBMODES si mette in attesa di quel DX (cornice arancione, come col tasto destro su Abilita TX) e lo richiama appena torna. La stessa regola vale a ogni richiamo: se sparisce di nuovo per tanti periodi, la TX si ferma e si torna in attesa (dalla 1.14; prima il richiamo durava quanto il Tx watchdog). Al massimo 3 richiami lunghi quanto il watchdog, o le TX equivalenti | spenta |
| **Pausa mentre il DX lavora un'altra stazione** | mentre chiami il DX (Tx1/Tx2) e lui lavora un altro, NBMODES non trasmette (Abilita TX resta acceso) e riprende quando quel QSO finisce, o dopo 4 periodi senza sentirlo | spenta |
| **Permetti la TX sulla stessa frequenza del DX** | FT8/FT4: se chiami il DX sulla sua frequenza e lui risponde a un altro, la TX continua. Spenta: la TX si ferma, come in WSJT-X e JTDX, per non coprire la stazione che il DX ha scelto (di solito trasmette proprio lì, nel tuo stesso periodo). Fox/Hound, contest, Caccia W&P+ e Multi Answer tengono lo stop. Chiesta da IK0NHT | accesa |
| **CQ direzionali solo se per me** | le risposte automatiche ai CQ (Wait and Pounce, «CQ:») saltano i CQ direzionali non per te: un altro continente (CQ NA dall'Europa), CQ DX dal tuo continente, CQ con una frequenza (CQ 145). Il doppio clic resta sempre libero | accesa |

Le ripetizioni e lo stop per DX non decodificato valgono in FT8, FT4 e FT2 con *Auto Seq* acceso; non con Multi Answer, Fox/Hound e contest. Eccezione: con la Multi Answer le ripetizioni valgono per le stazioni che clicchi tu. Lo stop per DX non decodificato viene da un'idea di JTDX 2.2.160; «poi attendi il DX…» è nato da una richiesta di IK0NHT.

**Esempio.** Chiami K1ABC con Ripetizioni senza risposta 4 e **poi CQ** spento. Dopo 4 chiamate intere senza risposta la TX si ferma, senza accendere la radio per la quinta, e K1ABC resta nel Nominativo DX: se lo senti di nuovo, premi Abilita TX. Se invece K1ABC sparisce del tutto dal waterfall (QSB, QRT), con **Ferma la TX se il DX non è decodificato per: 3** la TX si ferma già dopo 3 periodi in cui non lo decodifichi; con **poi attendi il DX…** spuntata NBMODES lo richiama da solo appena ricompare.

> **Ripetizioni o DX non decodificato?** «Ripetizioni senza risposta» conta le tue chiamate senza risposta, anche se il DX si sente benissimo. Le chiamate (Tx1 e Tx2) fatte mentre il DX lavora un'altra stazione non contano: riprendi il conto quando è libero, e il limite resta il watchdog. Contano invece se il watchdog è spento o se il DX lavora più stazioni insieme (Multi Answer, Fox). «Ferma la TX se il DX non è decodificato» si accorge invece di un DX che non si sente più.

**Ferma la TX senza operatore (dalla 1.19.0).** Il Tx watchdog riparte a ogni stazione nuova: con Multi Answer, Caccia W&P+, Wait and Pounce o CQ automatico la radio può trasmettere per ore senza nessuno davanti. Questa casella conta i minuti dall'ultima volta che hai toccato mouse o tastiera su NBMODES. Scaduto il tempo:

1. non parte nessun QSO nuovo e quello in corso si chiude: al massimo 8 periodi, mai meno di 3 minuti né più di 15, anche se l'altra stazione continua a ripetere;
2. la TX si ferma e un riquadro rosso dice perché;
3. la riaccendi solo tu, con **Abilita TX**.

Contano solo le finestre di NBMODES: usare altri programmi sullo stesso PC, o i comandi di JTAlert e GridTracker, non conta. Il Tx watchdog continua a funzionare come prima. In WSPR e FST4W il limite non vale.

Altre caselle utili del riquadro **Comportamento**:

- **Funzioni di attesa (Wait)** (questa sta più in basso, nel riquadro **Funzionalità aggiuntive**): deve essere accesa per usare il Wait and Pounce (vedi il manuale W&P, *Aiuto › Manuale NBMODES…*).
- **Disabilita Tx dopo l'invio 73**, **Il CQ forza la chiamata nel 1° periodo**, **Watchdog Accordo**: come in WSJT-X.

In fondo al riquadro **Comportamento** ci sono tre regole di NBMODES, tutte accese di serie:

- **FSK441 e JT6M: CW ID col 73, anche con «CW ID dopo 73» spento**: in FSK441 e JT6M il messaggio 73 porta il tuo nominativo in CW negli ultimi secondi del periodo. Spenta: il CW ID parte solo se è spuntato «ID CW dopo 73».
- **La frequenza RX segue il DX se si sposta (FT8, FT4, Q65)**: se la stazione in Nominativo DX trasmette lontano dalla frequenza RX, la frequenza RX va su di lei e la sua riga va nella finestra di destra. La frequenza TX non cambia.
- **FSK441 random: QSY fra 144,360 e 144,370**: entrando in FSK441 da MSK144 su 144,360 la radio va a 144,370, e torna a 144,360 quando torni a MSK144. Una frequenza diversa (uno sked) non si tocca mai (vedi «Meteor scatter»).

Il **FSK441: 2° decoder (N)** non sta più qui: è in **Impostazioni › Avanzate › Miscellanea** (vedi «Avanzate»).

**Fine del QSO (FT8, FT4, FT2).** È il riquadro subito sotto **Comportamento**.

- **Invia 73 dopo RR73** (accesa di serie): dopo il tuo RR73 l'auto-sequenza manda anche un 73, come WSJT-X. Spenta: il QSO finisce con l'RR73. È la stessa scelta di *Accessori › FT8/FT4 › Invia 73 dopo RR73* (vedi «Fare un QSO»).
- **Ripeti il mio RR73 quando il corrispondente è debole** (spenta di serie). Dopo il primo RR73 (o RRR) a una stazione a cui hai mandato un rapporto uguale o sotto la soglia (**Rapporto mandato uguale o sotto**, di serie −17 dB), Abilita TX resta acceso e l'RR73 si ripete (**RR73 in più:** da 1 a 3). Così un RR73 perso non lascia il QSO a metà. Si ferma subito se la stazione manda 73 o RR73, chiama un altro o fa CQ. Il QSO va nel log una volta sola, al primo RR73. Non con Multi Answer, Fox e Hound.

**Esempio.** Lavori IZ7NLJ che arriva a −20 dB e gli mandi −20. Con la casella accesa e la soglia a −17, dopo il tuo RR73 NBMODES lo ripete una volta al tuo turno di trasmissione successivo, a meno che nel frattempo IZ7NLJ non abbia già mandato il suo 73.

### Filtro del log

Sotto i dati della stazione c'è il riquadro **Filtro del log**, preso da JTDX. Serve a contare come «già lavorati» solo i QSO giusti.

- **Usa il nominativo attuale**: contano solo i QSO fatti con il tuo nominativo attuale (campi ADIF STATION_CALLSIGN o OPERATOR). I QSO senza questi campi contano lo stesso. Utile se nello stesso log hai QSO fatti come IC8TEM/P o con un nominativo speciale.
- **Filtra il log a partire da data/ora (AAAAMMGGHHMMSS)**: contano solo i QSO da quella data e ora UTC in poi; vuoto = tutto il log. Esempio: `20260101000000` per contare solo i QSO del 2026, per un diploma annuale.

## Segnalazione: UDP e programmi di log

La scheda **Segnalazione** dice a NBMODES cosa fare dopo un QSO e con quali altri programmi parlare. Log automatico e PSK Reporter sono spiegati in «Log e servizi in rete» (l'invio a Club Log e QRZ sta nella scheda **Avanzate**); qui le opzioni del collegamento **UDP** (riquadro **Connessioni alle applicazioni (UDP WSJT-X)**), quello usato da JTAlert, GridTracker e molti log.

1. In **Indirizzo dell'applicazione:** e **Porta:** scrivi dove ascolta l'altro programma (di solito `127.0.0.1` e 2237).
2. Spunta **Accetta richieste UDP** se vuoi che l'altro programma possa, per esempio, scegliere una stazione con un clic.
   Dalla 1.19.0 un altro programma non può più chiudere NBMODES: la richiesta di chiusura («Close») si ignora sempre.
3. Premi **OK**.

Opzioni di NBMODES:

- **Presentati come WSJT-X sulla UDP** (spenta di serie, chiesta da IW1DQS): i messaggi UDP partono col nome «WSJT-X» invece di «NBMODES-IC8TEM» (con lo stesso suffisso di `--rig-name`). Serve con i programmi di log che accettano solo WSJT-X: provala se il log non riceve niente da NBMODES. Non usarla se anche WSJT-X manda allo stesso programma: i due sembrerebbero uno solo.
- **Non mandare via UDP le decodifiche incerte (?)** (idea di JTDX): le righe con «?» restano solo nella finestra.
- **Manda via UDP solo i CQ e i messaggi per me**: meno traffico verso l'altro programma.
- **Uscita ADIF (UDP)**: è un riquadro a parte, con la casella **Abilita l'uscita ADIF** e un suo indirizzo. A ogni QSO registrato manda un record ADIF semplice al programma che lo aspetta; non manda decodifiche né stato.

**Destinatari UDP in più** (riquadro subito sotto quello del server UDP). Fino a 3 programmi in più che ricevono gli stessi messaggi UDP del server principale, senza multicast (per esempio JTAlert, GridTracker e un log insieme). Scrivi indirizzo numerico (o `localhost`), due punti e porta, separati da virgole: `127.0.0.1:2238, 192.168.1.20:2237`. Sotto la casella leggi quali verranno usati e quali sono scartati. Funzionano solo se il server UDP principale è impostato.

**Mettere a log i QSO di altri programmi** (stesso riquadro, dalla 1.17.0, spento di serie). Se fai QSO anche con un altro programma, può mandarli a NBMODES via UDP:

- accendi **Metti a log i QSO che altri programmi mandano qui, porta** e lascia la **2334**; nell'altro programma scrivi indirizzo 127.0.0.1 e la stessa porta. Va bene l'ADIF semplice o il messaggio «logged ADIF» di WSJT-X;
- i QSO ricevuti vanno nel log di NBMODES e contano come già lavorati. Un QSO già nel log (stesso nominativo, banda e modo entro 10 minuti) non si scrive due volte;
- **Anche dagli altri PC della rete**: accendila solo se l'altro programma sta su un altro computer;
- **Mandali anche all'uscita ADIF (UDP), insieme ai miei QSO** (accesa di serie): se l'**Uscita ADIF (UDP)** è abilitata, di solito sulla porta 2333, il programma di log riceve la somma dei due log.

Non usare per l'ingresso la porta dell'uscita ADIF. I QSO ricevuti non vanno a QRZ, Club Log,
Cloudlog o eQSL, perché di solito li manda già il programma che li ha fatti. Se non lo fa, accendi **Mandali anche a QRZ, Club Log,
Cloudlog ed eQSL** (spenta di serie): vanno solo ai servizi che hai acceso per i tuoi QSO.

**Altre caselle della scheda Segnalazione:**

- **Avvisa se chiami una stazione già collegata (banda e modo)** e **Copia giornaliera del log (ultimi 14 giorni)**, in fondo al riquadro **Registrazione**, accese di serie: sono le stesse voci del menu *File › Log* (vedi «Copie e controlli del log» nel capitolo «Log e servizi in rete»).
- **Server TCI acceso**, nel riquadro **Server TCI per gli altri programmi**: vedi «Il server TCI per gli altri programmi».
- Riquadro **Altri server per gli altri programmi**:
  - **Server rigctld (Hamlib NET rigctl), porta** (spenta di serie, porta 4532): vedi «Più programmi sulla stessa radio». Una porta nuova vale dal prossimo avvio.
  - **Server DX cluster (telnet), porta** (spenta di serie, porta 7300) e **anche dalla rete**: un piccolo cluster telnet con gli spot «DX de» delle stazioni decodificate. Collega N1MM+, DXLog, Log4OM… a 127.0.0.1 e a questa porta. Vedi «Invia agli altri programmi» in «Ascolto a banda larga HF».

### Usare JTAlert con NBMODES-IC8TEM

JTAlert non conosce ancora NBMODES-IC8TEM per nome. Quando si avvia cerca il programma WSJT-X (`wsjtx.exe`) e dalle sue
impostazioni prende la porta UDP. Dopo l'aggancio gli bastano i messaggi UDP. Per questo basta far partire WSJT-X
una volta sola, prima di NBMODES. Procedura provata da IC8TEM con JTAlert 2.100 o successivo.

1. In WSJT-X, in **Impostazioni › Segnalazione**, guarda «UDP Server» e la porta (di solito `127.0.0.1` e `2237`).
   Lascia acceso «Accetta richieste UDP».
2. In NBMODES, nella stessa scheda, metti **lo stesso indirizzo e la stessa porta**, accendi «Accetta richieste UDP»
   e accendi «Presentati come WSJT-X sulla UDP». Chiudi NBMODES.
3. Avvia WSJT-X. Avvia JTAlert e aspetta che si agganci (in alto compaiono banda e modo di WSJT-X).
4. Chiudi WSJT-X. **Non chiudere JTAlert.**
5. Apri NBMODES. Dopo pochi secondi JTAlert riceve le decodifiche, gli avvisi e i QSO registrati. Il doppio clic su
   un nominativo in JTAlert risponde in NBMODES.

Avvertenze:

- **Mai WSJT-X e NBMODES aperti insieme** sulla stessa porta UDP o sulla stessa radio (CAT e audio).
- La porta deve essere uguale nei due programmi. JTAlert la legge solo quando parte: se la cambi, chiudi tutto e rifai da capo.
- Se riavvii JTAlert, rifai i passi 3, 4 e 5.
- «Presentati come WSJT-X sulla UDP»: tienila accesa. Così NBMODES si presenta sulla UDP con lo stesso nome di WSJT-X
  («WSJT-X») e JTAlert non vede un programma diverso da quello a cui si è agganciato. Cambiala solo con JTAlert chiuso:
  quando cambia, NBMODES manda «chiuso» col nome vecchio.
- Se usi `--rig-name`, avvia WSJT-X e NBMODES con **lo stesso** `--rig-name`. Il nome UDP diventa «WSJT-X - <nome>» in tutti e due.
- Con JTAlert, GridTracker e un log insieme usa il multicast, impostato uguale nei due programmi, oppure i **Destinatari UDP in più** di NBMODES (qui sopra, nella stessa scheda).
- I modi che JTAlert non conosce (per esempio alcuni modi meteor scatter di NBMODES) possono comparire come modo sconosciuto.
- Le versioni di JTAlert dalla 2.100 in poi non girano su Windows 7 e 8 (vogliono .NET 10). Su Windows 7 si usa un JTAlert precedente,
  con la stessa procedura (non ancora provata da noi).

## Registro e LoTW

La scheda **Registro e LoTW** dice a NBMODES dove sono i tuoi QSO (per segnare i «già lavorati») e chi usa LoTW.

**Già lavorati.**

- **Fonti dello storico…** apre la finestra «Fonti dello storico dei già lavorati». In alto c'è il **Log di WSJT-X (qui si salvano i nuovi QSO):**, con **Cambia log...** e **Log predefinito**. Sotto puoi aggiungere altri file ADIF in **sola lettura** con **Aggiungi file...** o **Aggiungi cartella...** (con **Includi le sottocartelle**): servono solo a sapere chi hai già lavorato, i loro QSO non vengono copiati nel log. **Togli** toglie una fonte senza cancellare i file. Le modifiche valgono dopo **OK** nelle Impostazioni.
- **Rileggi il registro ADIF** rilegge subito il log; sotto leggi l'esito dell'ultima lettura.
- **Usa anche l'ADIF di un altro programma**, spenta di serie: spuntala e scegli il file con **Scegli il file…**. È la strada breve per aggiungere una fonte dello storico, e la trovi anche in **File › Log › ADIF di un altro programma…**, dove NBMODES propone da solo i log di WSJT-X, JTDX e MSHV che trova sul computer.
  - I QSO di quel file contano per il «già lavorato», i colori, i DXCC e i locatori nuovi, i filtri, la Multi Answer e la Caccia.
  - Il file viene **solo letto**, finché non accendi **Aggiungi anche lì i miei QSO nuovi** (qui sotto). I QSO dell'altro file non vengono mai spediti a Club Log, eQSL, LoTW o altri servizi.
  - Si leggono tutti i QSO, non solo quelli in FT8: banda e modo contano come hai scelto tu (**per banda** e **per modo** in **Notifiche «nuovo» e «già lavorato»**). Così un paese lavorato in CW non risulta nuovo, se non vuoi distinguere i modi.
  - Se l'altro programma aggiunge un QSO, NBMODES lo vede entro pochi secondi. Un QSO scritto in tutti e due i log conta una volta sola.
  - Se il file manca (per esempio la chiavetta è staccata) compare un avviso e si continua. I QSO già letti restano validi finché NBMODES è aperto, e il file si rilegge quando torna.
  - Se NBMODES parte con il log vuoto, la domanda compare da sola **una volta**: usarlo, importarlo o no.
- **Aggiungi anche lì i miei QSO nuovi** (dalla 1.17.0, spenta di serie): ogni QSO che fai con NBMODES va, dopo il log di NBMODES, anche in fondo al file scelto qui sopra. Così lo ritrovi in JTDX, WSJT-X o MSHV, che usano lo stesso formato ADIF.
  - **Quando si vedono nell'altro programma:** quando lo riavvii. Se è già aperto, non contare che li mostri subito: di solito il log si legge all'avvio. Puoi tenerlo aperto mentre NBMODES scrive.
  - **Quali QSO:** solo quelli fatti in NBMODES da quando la casella è accesa. Non quelli di prima, non quelli importati o scritti a mano nella finestra **Log**, non quelli della Multi Answer con il log diviso. Nemmeno quelli ricevuti via UDP da altri programmi: potrebbero venire proprio dal programma che tiene quel file, e li avrebbe due volte.
  - **Il file dell'altro programma è al sicuro:** NBMODES aggiunge soltanto in fondo e non cambia quello che c'è. Prima della prima scrittura, e poi una volta al giorno quando scrive, ne fa una copia in `log-copies/altro-programma` (**File › Log › Apri la cartella delle copie del log**) e tiene le ultime 5. Un QSO già presente non si ripete.
  - **Se il file è occupato, in sola lettura o su un disco staccato**, il QSO è già nel log di NBMODES e aspetta in una coda: si riprova da soli, anche dopo un riavvio. Se il file finisce con un QSO a metà, non è un ADIF o la copia non riesce, NBMODES non scrive niente e ti avvisa.
  - **Un nominativo, un file:** la scelta vale per il nominativo e il file con cui l'hai accesa. Se cambi file, profilo o nominativo la scrittura è spenta finché non la accendi anche lì. `/P` e simili contano come lo stesso nominativo.
  - **Correzioni:** se correggi o cancelli un QSO in NBMODES, l'altro file non cambia. Fallo anche nell'altro programma.
- **Solo Campi griglia ricercati**, **Includi entità WAE extra**, **Evidenziare anche i messaggi con 73 o RR73**, **Evidenzia in arancione:** / **Evidenzia in blu:** (con un elenco di nominativi, locatori, prefissi o CQ direzionali): regolano come si contano e si colorano le stazioni.

**Esempio.** Fino all'anno scorso usavi un altro programma di log e hai esportato tutto in `vecchio-log.adi`. Aggiungilo con **Aggiungi file...**: le stazioni lavorate allora compaiono come «già lavorate», ma i nuovi QSO continuano ad andare solo nel log di NBMODES.

**Utenti LoTW** (riquadro **Convalida dell'utente Logbook of the World**).

- L'elenco degli utenti si scarica dall'indirizzo scritto in **URL del file CSV degli utenti:** con **Scarica ora**. Per averlo sempre aggiornato accendi **Aggiorna CALL3.TXT e LoTW ogni giorno** (qui sotto, o in **File › Liste e database**).
- **Utente LoTW se ha caricato negli ultimi:** [365 giorni]: un nominativo conta come utente LoTW se ha caricato il log su LoTW da meno di quei giorni.
- **oppure dal** [data] (come in MSHV-IC8TEM): se la spunti, al posto dei giorni conta la data. Chi ha l'ultimo caricamento prima di quella data non conta come utente LoTW, e il campo dei giorni si spegne. Qui una data futura lascia solo chi carica oggi, cioè quasi nessuno: per una data futura usa **fino al**.
- **fino al** [data] (dalla versione dopo la 1.17.0, voce 827, DD0VF; spento di serie): conta come utente LoTW chi ha l'ultimo caricamento non dopo quella data, e il campo dei giorni si spegne. Con una **data futura**, per esempio 01/01/2030, conta ogni nominativo dell'elenco LoTW, anche se non carica da anni, e la scelta non scade fino a quel giorno. Insieme a **oppure dal**: solo chi ha l'ultimo caricamento fra le due date, comprese. Se anche **oppure dal** è nel futuro, conta solo **fino al**. Esempio: dal 01/12/2025 fino al 01/01/2030.
- Il rimando **Opzioni LoTW…** porta qui da ogni vista: vedi «Filtri».
- Il segno **● a fine riga** per gli utenti LoTW si accende o si spegne in **Vista › Aspetto › Già lavorato › Segno LoTW a fine riga** (acceso di serie).

**TQSL e scarichi giornalieri** (riquadro sotto **Convalida dell'utente Logbook of the World**).

- **Programma TQSL:** il file `tqsl.exe` che serve a mandare il log a LoTW. Vuoto: NBMODES lo cerca da solo («trovato da solo»); col pulsante **…** lo scegli tu.
- **Posizione stazione in TQSL:** il nome della Station Location di TQSL con cui firmare i QSO. Vuoto: te lo chiede al primo invio.
- **Aggiorna CALL3.TXT e LoTW ogni giorno** e **Completa i locatori mancanti da G7VRD** (accese di serie): sono le stesse voci di *File › Liste e database*.

L'invio a LoTW è spiegato in «Invio di molti QSO insieme (anche LoTW ed eQSL)»; CALL3.TXT e G7VRD in «CALL3.TXT, locatori e utenti LoTW».

**CTY e CALL3.** In fondo alla scheda ci sono **Scarica l'ultimo CTY.dat** (l'elenco dei paesi DXCC) e **Scarica CALL3.TXT per uso terrestre** / **Scarica CALL3.TXT per EME** (l'elenco dei nominativi attivi, che alcuni decoder usano per riconoscere i nominativi veri; la versione per EME va bene per la Deep Search del JT65).

## Avanzate

La scheda **Avanzate** raccoglie le opzioni che servono di rado. Oltre a quelle di WSJT-X (**Best S+P**, **Cloudlog o Wavelog**, **eQSL.cc**, spaziatura dei toni) ci sono queste:

- **Invio del log (QRZ, Club Log)**: **Invia ogni QSO al Logbook di QRZ** e **Invia ogni QSO a Club Log** (spente di serie). Appena salvi un QSO parte da solo. Sono le stesse caselle di *File › Log*: vedi «Invio automatico a QRZ Logbook e Club Log».
- **Miscellanea** (il riquadro «Miscellaneous» di WSJT-X):
  - **Server NTP:** il server con cui confrontare l'orologio del PC (di serie `pool.ntp.org`; lo stesso del tasto destro sull'orologio).
  - **Correggi da solo l'orologio usato da NBMODES** (accesa di serie): corregge l'ora usata da NBMODES, da NTP o dal DT delle decodifiche. L'orologio di Windows non cambia. Vedi «Correzione automatica dell'orologio».
  - **Disegno della cascata:** **Automatico (GPU se adatta)** (di serie), **Sempre con la GPU**, **Sempre con la CPU**. Cambialo solo se la cascata va a scatti (vedi «Vista › Aspetto»).
  - **FSK441: 2° decoder (N)** (acceso di serie dalla 1.18.0): vedi «Secondo decoder FSK441 (N)» nel capitolo «Meteor scatter».
  - **Fase tardiva: motore MSHV** (accesa di serie): si usa solo con la fase tardiva accesa (vedi «FT8 e FT4 in tre tempi»). Spegnerla fa risparmiare CPU sui PC vecchi.
- **Parametri di decodifica JT65 VHF/UHF/Microonde › JT65: massimo di decodifiche per periodo:** **Tutte** (di serie), 4, 8, 16 o 32. Il JT65 si ferma dopo tante decodifiche in un periodo, come «Max decoded signals» di MSHV: sui PC lenti il decoder finisce in tempo.
- **Attività operativa speciale**, in fondo: **Hound automatico quando si sente una Fox** (accesa di serie), **Avvisa se l'Hound è sulla frequenza di chiamata FT8** (accesa di serie, dalla 1.18.0) e **Riconosci SuperFox in FT8 normale** (accesa di serie solo sui PC con almeno 4 processori logici). Sono le stesse voci del menu DXpedition: vedi «Hound automatico e SuperFox».
  C'è anche **Hound: smetti di chiamare la Fox dopo** (dalla 1.19.0; da 1 a 30 minuti, 5 di serie, come prima): se la Fox non ti risponde, dopo quel tempo la trasmissione si ferma. Il tempo parte da **Abilita TX**: premilo di nuovo per continuare a chiamare. Negli ultimi due minuti compaiono **HWD:2m** e **HWD:1m**, poi **HWD:0m** quando la trasmissione è stata fermata (resta al massimo un minuto): nella scheda **Stato**, riga **Attività**; nella Vista JTDX in basso, in giallo e poi in rosso. Il **Tx watchdog** vale comunque: se è più corto, ferma lui.

> **PC vecchi:** se le decodifiche arrivano tardi, prova a spegnere la **Fase tardiva FT8/FT4** e **Riconosci SuperFox in FT8 normale**. Tutte le opzioni pesanti sono anche nella scheda **CPU LOAD**.

## Varie

Nella scheda **Varie** restano tre riquadri. In fondo la riga «Idee da Decodium 4.0 Core Shannon di IU8LMC (GPLv3).» ricorda da dove vengono alcune idee di NBMODES: il programma di Martino Merola IU8LMC (mantenuto con Salvatore Raccampo 9H1SR, licenza GPLv3).

**Finestra principale › Righe Modo e Banda:** le righe Modo e Banda sotto la barra blu in alto (vista normale). **Automatico (nascoste sotto 1100 px di larghezza della finestra)** (di serie), **Sempre mostrate** oppure **Sempre nascoste**. Nascoste, le decodifiche prendono l'altezza e la barra blu mostra al loro posto le tendine Modo e Banda.

**PC lento › Priorità più alta per NBMODES e i suoi decoder** (spenta di serie). NBMODES e il decoder girano a priorità «superiore al normale», la fase tardiva a «inferiore al normale». Così su un PC vecchio una scansione dell'antivirus o il browser non fanno arrivare tardi le decodifiche. Su un PC con 2 core o meno sale solo NBMODES e i decoder restano a priorità normale, perché i programmi CAT non restino senza CPU.

> **PC vecchi (Windows 7, 4 GB, 2 core):** questa è la prima casella da provare se le decodifiche arrivano tardi. Se il programma di log o il CAT diventano lenti, rispegnila.

**Rotore.** Tutte le scelte del rotore in un posto solo:

- **Gira l'antenna col doppio clic su una decodifica** (spenta di serie): il rotore gira l'antenna verso l'azimut della stazione.
- **Protocollo:** **PstRotator (UDP)** oppure **Hamlib rotctld (TCP)**; **Host:** (di serie `127.0.0.1`) e **Porta:** (di serie 12040 per PstRotator, 4533 per rotctld: cambia da sola col protocollo).
- **Lobo d'antenna (metà larghezza):** (di serie 25°): dopo la rotazione la barra di stato avvisa se la stazione è fuori dal lobo.
- **Meteor scatter: manda il rotore su HOT A o HOT B invece che sulla direzione diretta** (spenta di serie), con **Punto HOT:**, **Metodo:** (**Tabella AMS Bulletin 203 (come WSJT-X)** o **Geometrico: distanza dalla linea della tratta**), **Distanza dalla tratta:** (solo col metodo geometrico) e **Quota delle scie:**. Vedi «Rotore sui punti HOT A/B (meteor scatter)».

Dalla 1.13 le voci *Strumenti › Rotore (PstRotator o rotctld)…* e *Strumenti › HOT A/B del meteor scatter per il rotore…*, il pulsante **Impostazioni del rotore…** della finestra *Stazione* e quello della linguetta **Rotore** delle opzioni dell'aircraft scatter aprono le Impostazioni su questo riquadro; prima avevano finestrelle loro con le stesse scelte (vedi «Rotore» nel capitolo «VHF: tropo, aerei, chat e rotore»).

# Decodifica

Questo capitolo spiega come NBMODES trova i segnali nell'audio: quando decodifica, cosa fa per non perdere le stazioni deboli, come si adatta a un PC lento e come si difende dal rumore. Quasi tutto funziona da solo con le impostazioni di serie. Le voci si trovano in due posti:

- il menu **☰ › Decodifica** (uguale in tutte le viste);
- il **blocco di ascolto**, uguale in tutte le viste, con il pannello **Altro…**.

## Il blocco di ascolto

Nove comandi, sempre nello stesso ordine e in tutte le viste:

**Segnale:** [Profondità ▾] [AP] [NB2] [ZAP] [AGCc]  **Righe:** [Filtri] [Bypass] [CQ/73] [Altro…]

Dove sta: nella vista normale e classica nella scheda **Opzioni ascolto**; nella vista compatta sotto i pulsanti della colonna di destra; nella vista MSHV sopra **Abilita TX** (anche nella vista normale quando le schede sono in una finestra separata); nella vista JTDX sotto Frequenza RX.

- **Verde** = acceso (Bypass acceso è arancione).
- **Grigio tratteggiato** = in questo modo non fa niente; il fumetto dice in quali modi vale. Resta cliccabile.
- **Grigio con ✓** = acceso, ma in questo modo senza effetto.
- **AP** («a priori»: il decoder usa quello che sa già, vedi «Decodifiche a priori») accende e spegne **Abilita AP** (dalla 1.13.0). In FT8 e in JT65 è un interruttore. In FT4 l'AP è sempre
  acceso, tranne con la profondità Veloce (anche quando la abbassa da solo **Adatta il decoder alla potenza del PC**) e in Fox o Hound; anche in FT8 come Hound è sempre acceso: lì il pulsante è grigio e il fumetto dice
  che cosa fa il decoder. In JT65 serve una di queste: funzioni VHF, sottomodo B o C, «Sh». **Clic destro su AP**: il menu
  **AP e media di più periodi**, con **Parametri AP…**.
- **NB2** è un pulsante solo: in FT8, FT4 e Q65 è «NB2 con e senza», in MSK144 «NB2 che risparmia i ping».
- **Bypass** fa passare tutte le righe: accendendolo si spengono Filtri e CQ/73, e viceversa. Dalla 1.11.0 c'è anche
  un pulsante **Bypass** nella testata di **Attività di banda**, in tutte le viste e sempre visibile (vedi «Filtri»). Dalla versione
  dopo la 1.12.0 fa vedere subito anche le decodifiche a priori trattenute, in grigio con la marca **[BYP]** (vedi «Decodifiche a priori»).
- Il pulsante della profondità mostra la scelta in uso: **Veloce ▾**, **Normale ▾** o **Profondo ▾**.
- **Clic destro su Filtri**: Finestra Filtri…, Solo stazioni LoTW, Nascondi già lavorati, Lavorato = gruppo di bande (HF / VHF-up), Solo nuovi DXCC o quadrati sulla banda.
- **Altro (n)**: apre il pannello; **n** dice quante scelte del pannello sono diverse da quelle di serie.

**Nomi cambiati nella 1.13.0.** La stessa scelta aveva nomi diversi da un punto all'altro. Ora il nome è uno solo:

| Nome di adesso | Prima, in qualche punto, era |
|---|---|
| AP e media di più periodi | AP e media |
| Trattieni solo le AP più deboli di | Trattieni solo le decodifiche a priori più deboli di |
| Fase tardiva FT8/FT4 | Fase tardiva (terza decodifica) |
| Riduzione dei candidati FT8 (CL) | Riduzione dei candidati FT8 (PC lenti); Sfoltimento dei candidati FT8 |
| NB2 con e senza (FT8, FT4, Q65) | Noise blanker NB2 (con e senza) |
| AGCc, compensazione AGC (FT8) | Compensazione AGC FT8 |
| Finestra Filtri… | Filtri: DXCC, quadrati, continenti… |
| FSK441: 2° decoder (N) | Secondo decoder FSK441 (N), opzionale |
| Solo nuovi DXCC o quadrati sulla banda | Solo nuovi; solo nuovi (banda) |

Il pannello (**Opzioni ascolto**) ha tre colonne: **Decodifica** (profondità, **Parte JTDX rc9 (sperimentale)**, **WSJT-X b8 in aggiunta (sperimentale)**, fase tardiva, AP storico, filtro a priori, decodifiche false, recupero drift, adattamento al PC, riduzione dei candidati, 2° decoder FSK441, decoder MSK144, SWL, doppio ascolto SDR, filtro RX della radio), **Pulizia del segnale** (NB2 con e senza, AGCc, NB2 che risparmia i ping, ZAP portanti, No impulsi, noise blanker FST4) e **Righe da mostrare** (filtri, solo nuovi, Bypass, CQ/73, già lavorati, LoTW, gruppi di bande, doppioni FT8). Le stesse voci sono in **☰ › Decodifica**, nei sottomenu **Pulizia del segnale**, **Righe da mostrare** e **Meteor scatter**.

> **PC vecchio (Windows 7, 4 GB, 2 core)**: NB2, recupero drift e doppio ascolto pesano sulla CPU: accendili solo quando servono davvero (rumore impulsivo, VHF con drift, segnali al limite). Il decoder SD è sempre acceso.

## FT8 e FT4 in tre tempi

### A cosa serve

In FT8 un periodo dura 15 secondi. Se NBMODES aspettasse la fine del periodo per decodificare tutto, vedresti le righe tardi e avresti poco tempo per rispondere. Per questo lo stesso periodo viene decodificato in tre tempi.

### Come funziona

1. **Decodifiche anticipate** (FT8): verso **11,8** e **13,5** secondi dall'inizio del periodo il decoder guarda l'audio arrivato fin lì. I segnali forti compaiono subito in Attività di banda. Con il decoder FT8 multithread quali di queste decodifiche anticipate girano dipende dalla scelta in **Decodifica › Parametri › Avvio del decoder**.
2. **Decodifica finale**: verso **14 secondi** (fra 13,8 e 14,4 s, secondo **Decodifica › Parametri › Avvio del decoder**) il decoder lavora su tutto il periodo. È questa la decodifica che guida l'auto-sequenza.
3. **Fase tardiva**: durante il periodo successivo, mentre tu trasmetti o ascolti, lo stesso audio viene riletto da altri due decoder: **beta8** (il decoder di WSJT-X 3.3.0-beta8, a una passata) e **MSHV** (già dentro NBMODES). Le righe nuove trovate così arrivano qualche secondo dopo, con **(L)** nella colonna delle sigle AP (L = tardiva). Dalla 1.19.0, in FT8 multithread e con almeno 4 thread, beta8 cerca alla fine anche nell'audio ripulito, cioè senza i segnali già letti, il seguito dei QSO sentiti 30 secondi prima: escono come «a7 (L)». È automatico; serve **AP storico** acceso e la radio sulla stessa frequenza.

In FT4 (periodo di 7,5 s) la catena è la stessa: decodifica normale e poi fase tardiva sullo stesso audio.

**Segnali FT4 deboli** (dalla 1.19.0): alla fine della decodifica normale NBMODES ripulisce l'audio dalle righe già lette e riprova
quello che resta, seguendo il segnale passo per passo. Nelle prove simulate a −18 dB legge 87 segnali su 100 invece di 34. Le righe
di prima restano tutte. Lavora da solo con la decodifica **Deep** e si ferma dopo 0,4 secondi (0,2 sui PC con meno di 4 thread).

### Dove si accende

**Decodifica › Fase tardiva FT8/FT4**. È **accesa di serie**. Non gira sui file WAV aperti con **File › Apri**.

### Il filtro contro i falsi

Prima di mostrare una riga tardiva NBMODES controlla che sia credibile:

- il messaggio deve avere un formato normale: nominativi, locatore, rapporto, RR73/RRR/73, ma anche CQ direzionali («CQ DX», «CQ POTA»), righe doppie delle DXpedition («SP2LQR RR73; SP9IML <EA8ABC> -06») e scambi dei contest. Un CQ con un numero («CQ 253») si scarta;
- **ogni nominativo** deve essere noto: presente in ALLCALL7.TXT o CALL3.TXT, oppure sentito nell'ultima ora, oppure il tuo, oppure quello scritto nella casella **Nominativo DX** (anche nella forma base: se nella casella c'è IK0NHT/P vale anche IK0NHT, e viceversa);
- una riga con un nominativo non risolto («<...>») viene scartata. In una riga doppia può restare non risolto solo chi trasmette;
- una riga doppia con una parte **per te** passa sempre: l'altra stazione la sente la DXpedition e non tu, quindi può mancare dagli elenchi.

Le righe tardive passano poi dagli stessi filtri delle righe normali (vedi «Filtri» più avanti). Una riga tardiva **per te** nascosta da un filtro di visibilità (per esempio già lavorati o LoTW) resta nascosta solo in Attività di banda: arriva comunque alla finestra Frequenza RX e alla Multi Answer.

### Cosa si vede

Le righe tardive si cliccano come le altre: doppio clic per chiamare, clic destro per il menu. Non avviano mai da sole un QSO nuovo. C'è una sola eccezione: se la riga tardiva è **per te** e viene dal DX del QSO in corso (per esempio il suo RR73 trovato solo dalla fase tardiva, anche dentro la riga doppia di una DXpedition), guida l'auto-sequenza come una riga normale, così non continui a mandare il rapporto (nel registro: «FASE TARDIVA: riga per il QSO in corso, guida la sequenza»). In **Hound** (dalla 1.13.0) una riga tardiva della Fox che hai scelto vale come una normale: l'RR73 ferma la TX e registra il QSO, il rapporto fa partire Tx3. Se il rapporto arriva mentre stai già trasmettendo, Tx3 parte dal periodo dopo; se Abilita TX è spento, la riga si vede soltanto. In **Fox** una riga tardiva si vede soltanto. Con la **Multi Answer** accesa e la coda vuota, una chiamata per te trovata dalla fase tardiva nei primi secondi del periodo può essere servita subito, nello stesso periodo (dettagli nel capitolo «Multi Answer»).

Nelle righe deboli (−20 dB o meno) il mittente viene confrontato con PSK Reporter: se risulta attivo, a fine riga compare **✓PSK**. È solo una conferma: un mittente che non è su PSK Reporter non viene mai scartato per questo.

**Esempio.** Sei IZ7NLJ e chiami CQ in FT8 sui 20 m. K1ABC ti risponde molto debole. La decodifica finale non lo trova; nel periodo successivo, mentre stai di nuovo chiamando CQ, in Attività di banda compare la riga «IZ7NLJ K1ABC FN42» con **(L)**. Fai doppio clic e rispondi.

### Quando si salta da sola

La fase tardiva non deve mai rubare tempo alla decodifica principale. Si salta da sola, un periodo o più, quando:

| Situazione | Cosa fa |
|---|---|
| la decodifica finale ha impiegato più di 3,5 s | salta quel periodo |
| la fase tardiva del periodo prima non ha ancora finito | salta e fa una pausa di 2 periodi |
| la fase tardiva ha impiegato più di 10 s | pausa di 4 periodi |
| il processore ha un solo thread | la fase tardiva non parte mai |

Appena il PC torna in tempo riparte da sola. Nel registro dettagliato le righe **FASE TARDIVA** dicono ogni volta cosa è successo: «avviata», «saltata (…)», «nuova …», «scartata dal filtro anti-falsi (…)», «nascosta dai filtri», e un riepilogo con le righe nuove della sessione. Dalla 1.13 un periodo senza novità occupa una riga sola, quella di «avviata», che dice anche com'è finito il periodo prima: quali decoder non hanno trovato niente di nuovo e quanto ci hanno messo.

### Un aiuto in più per i PC lenti

Il decoder FT8 a un thread (quello che usi quando **Decodifica › Parametri › Utilizzare il decoder FT8 multithread** è spenta, e quello della fase tardiva) salta la terza passata quando la seconda non ha tolto nessun segnale: la terza darebbe le stesse righe. Le righe sono identiche, il PC lavora meno.

### Errori comuni

- «Non vedo mai righe (L)»: controlla che la voce del menu sia spuntata e guarda nel registro se compare «saltata (la decodifica finale ha impiegato …)». In quel caso il PC è al limite: vedi più avanti «PC lenti: il decoder si adatta da solo».
- «Una riga (L) di una stazione nuova non mi ha fatto partire la risposta»: è voluto, le righe tardive non avviano un QSO nuovo. Fai doppio clic tu.

## Audio perso

A volte qualche pezzo di audio non arriva: la scheda audio o l'USB perdono campioni, oppure il PC è troppo impegnato. NBMODES fa come JTDX:

- se al periodo FT8 mancano **pochi blocchi** (fino a 6 su 52; in FT4 in proporzione, 3) la decodifica parte lo stesso, con i blocchi mancanti riempiti di silenzio. Nella barra di stato compare «Audio perso: periodo decodificato lo stesso con 47 blocchi audio su 52 (quelli mancanti riempiti di silenzio)»; nel registro «Decodifica con 47/52 blocchi audio»;
- se ne mancano di più il periodo non si decodifica e la barra di stato dice «Audio perso: l'ultimo periodo è arrivato in ritardo e non è stato decodificato (…% ricevuto)», con le cause possibili.

Se l'avviso torna spesso: prova un'altra porta USB, chiudi i programmi pesanti (browser con molte schede, antivirus in scansione) e leggi il paragrafo sui PC lenti.

## PC lenti: il decoder si adatta da solo

### A cosa serve

Su un PC vecchio la decodifica finale può non finire in tempo. Se arriva tardi, perdi il momento giusto per rispondere. NBMODES misura quanto dura ogni decodifica e, se serve, la alleggerisce. Le tue impostazioni non vengono toccate: quando il PC ha di nuovo margine, il decoder torna da solo come l'avevi scelto.

### Dove si trova

**Decodifica › Potenza del PC**:

- **Decoder FT8 leggero o pieno…** (dalla 1.14): il leggero usa 1 ciclo e la sensibilità «Utilizzare soglie basse», cioè circa un quarto del lavoro, con circa il 5% di decodifiche in meno su una banda affollata (misurato su registrazioni). Il pieno è quello di serie. Alla prima installazione, sui PC con 2 core e 4 GB, NBMODES fa questa domanda da solo, una volta: se chiudi l'avviso resta il pieno. Chi aggiorna non vede la domanda, ma trova la voce qui.
- **Adatta il decoder alla potenza del PC**: accesa di serie. Lasciala accesa.
- **Riduzione dei candidati FT8 (CL)** ▸ **Automatica (solo quando il PC è al limite)** (di serie), **Spenta: tutti i candidati**, **60%**, **40%**, **25%**.

Nella vista JTDX la stessa riduzione c'è nella casella **CL** (CL Auto = automatica, oppure una percentuale fissa).

### Come funziona

**Il primo gradino è la banda** (dalla 1.11.0, voce 490). Sui PC che non ce la fanno, prima si decodifica fino a **3000 Hz
invece di 4000**; solo se a 3000 Hz il decoder è ancora in ritardo si passa ai gradini qui sotto (cicli e sensibilità e,
nell'FT8 multithread, i candidati). Quando il PC ha di nuovo margine per un po', la decodifica torna da sola fino a
4000 Hz. Nessuna finestra: nel registro dettagliato la riga «DECODIFICA: banda ridotta, limite alto 3000 Hz invece di
4000 Hz» dice quando succede. Non vale per l'Hound (resta a 1000 Hz), per il Q65 in EME e se hai scelto tu uno spettro
più largo di 4000 Hz.

Con il decoder FT8 multithread il regolatore scende a gradini:

1. prima **riduce i candidati FT8** al 60%, poi al 40%, poi al 25%. Si tengono i candidati con il sincronismo più forte e il DT più vicino a 0. Nelle prove il 40% ha tolto il 13% del tempo perdendo lo 0,2% delle righe; il 25% ha tolto il 26% del tempo perdendo lo 0,9%;
2. solo se non basta abbassa **sensibilità** e **cicli** di decodifica.

In FT4 e con il decoder FT8 a un thread abbassa invece la profondità (Profondo → Normale → Veloce). L'adattamento lavora in FT8, FT4 e Q65; negli altri modi non interviene. In Q65 toglie solo profondità e, se il PC resta al limite, ti suggerisce di guardare F Tol e Max Drift; in EME (con la decodifica dopo il ritardo EME) non riduce niente, perché lì la sensibilità conta di più. Le finestre strette di «Q65, FTOL multiplo» hanno un tempo massimo loro e si fermano da sole: il regolatore non conta il loro tempo e non toglie niente per colpa loro.

Se scegli una percentuale fissa, il regolatore salta i gradini dei candidati e usa sempre quella percentuale.

### Cosa si vede

Nella barra di stato:

- «PC al limite (decodifica 4,2 s su 4,0 s utili): decoder ridotto a cicli …, sensibilità …, candidati 60%» (in FT8 i secondi utili sono 4; al primo gradino cicli e sensibilità restano quelli che hai scelto tu);
- «C'è margine (decodifica 1,8 s): decoder rialzato a …»;
- «Decoder di nuovo alle tue impostazioni (ultima decodifica … s)».

Dalla 1.19.0, se in FT8 o FT4 il decoder è già al minimo e arriva ancora tardi (4 volte nelle ultime 6), il riquadro rosso **PC al limite** lo dice una volta per sessione. In FT8 da lì apri **Decoder FT8 leggero o pieno…**; in ogni caso chiudi i programmi che non ti servono.

Nel registro le righe **NBM decode load level** dicono il gradino (0 = le tue impostazioni).

**Esempio.** IK0NHT usa un portatile con Windows 7, 4 GB e due core. Sui 40 m la sera, con la banda piena, la barra di stato scrive «PC al limite… candidati 60%». Non deve fare niente: dopo qualche periodo più tranquillo compare «Decoder di nuovo alle tue impostazioni».

### Consigli per PC vecchi

- Lascia **Adatta il decoder alla potenza del PC** accesa e la riduzione dei candidati su **Automatica**.
- Tieni spenti noise blanker doppio e recupero drift quando non servono.
- In **Impostazioni › Varie** la casella **Priorità più alta per NBMODES e i suoi decoder** (spenta di serie) mette NBMODES e il decoder sopra il normale e la fase tardiva sotto il normale: una scansione dell'antivirus non fa più arrivare tardi le decodifiche. Su un PC con 2 core o meno sale solo NBMODES, così i programmi CAT non restano senza CPU.
- Con una radio TCI (SunSDR, ExpertSDR…) **Decodifica › FT8/FT4: decodifica solo dentro il filtro RX della radio** (spenta di serie) cerca i segnali solo dove il filtro della radio lascia passare qualcosa: meno CPU. Attenzione: con un filtro stretto le stazioni fuori non si decodificano. Senza un filtro comunicato dalla radio decodifica come prima.
- **Vista › Testo con FreeType (meno CPU, dal prossimo avvio)** (accesa di serie, solo Windows) alleggerisce anche il disegno della finestra.

### Errori comuni

- Spegnere l'adattamento «perché toglie righe»: senza adattamento, su un PC lento la decodifica arriva tardi e si perdono più QSO di quante righe si guadagnino.
- Fissare 25% su un PC veloce: perdi qualche riga senza motivo. Su un PC veloce lascia **Automatica**.

## Motore sensibile (FT4)

### A cosa serve

Riprova i segnali FT4 che gli altri decoder non sono riusciti a leggere, con una correzione degli errori più profonda. Nessuna riga di prima si perde.

### Dove si trova

Dalla 1.19 non c'è niente da accendere: gira da solo quando la profondità è **Profonda**, anche sui PC vecchi. Le voci **Motore sensibile (sperimentale)** e **Motore sensibile FT4: automatico** non ci sono più, e una scelta fatta prima non conta.

### Come funziona

- Alla fine della decodifica normale prende i **4 segnali più forti rimasti senza lettura** e riprova solo quelli. Prima rifaceva la ricerca su tutta la banda e costava molto di più.
- Vicino alla frequenza RX quella correzione profonda c'è già nella decodifica normale.
- Le sue righe escono con **«?»** e in grigio: sono decodifiche meno sicure, da controllare prima di rispondere.
- In FT8 non fa niente: lì ci sono la fase tardiva e il passaggio a fase seguita.

**Esempio.** IZ7NLJ lavora in FT4 sui 6 m durante un'apertura debole. Ogni tanto compare una riga in grigio con «?». Prima di rispondere guarda se la stessa stazione ricompare nei periodi seguenti.

## Due prove sperimentali: parte JTDX rc9 e WSJT-X b8 in aggiunta

Nella 1.11.0 il decoder FT8 multithread ha due scelte in più, **spente di serie** e pensate per le prove:

- **Parte JTDX rc9 (sperimentale)**: il fondo dello spettro e la sottrazione delle portanti di JTDX 2.2.160-rc9. È spenta
  perché nelle prove perdeva alcune righe vere e ne aggiungeva di false.
- **WSJT-X b8 in aggiunta (sperimentale)**: fa girare anche il decoder di WSJT-X 3.3.0-beta8 insieme al multithread. Vale
  solo per i file WAV aperti da disco: in aria il decoder beta8 lavora già nella fase tardiva.

Dove: **☰ › Decodifica** oppure il pannello **Altro…**, colonna **Decodifica**. Solo FT8, solo col decoder multithread.

> **PC vecchio:** lasciale spente. Non portano righe in più in aria e costano CPU.

## Drift (da 144 MHz)

### A cosa serve

In VHF e oltre alcuni segnali FT8 scivolano in frequenza durante il periodo (transverter freddi, oscillatori non stabilizzati, aircraft scatter). Il decoder normale li perde. Il recupero del drift (metodo MadModem di IZ6NNH) li cerca e li corregge.

### Dove si trova

- **Decodifica › Recupero drift (da 144 MHz)** (spento di serie);
- **Decodifica › Drift massimo cercato** ▸ da ±2 a ±6 Hz/s (di serie **±5 Hz/s**; le voci sono grigie se il recupero è spento);
- le stesse scelte sono nel pannello **Altro…** del blocco di ascolto (riga **Recupero drift**).

### Come funziona

Solo in FT8 e solo con la frequenza della radio a 144 MHz o più. Dopo la decodifica finale, se il DX scritto nella casella **Nominativo DX** non è stato decodificato (oppure, senza DX, se non c'è nessun segnale entro 10 Hz dalla tua frequenza RX), NBMODES cerca attorno alla tua frequenza RX un drift lineare fino al massimo scelto, lo corregge e decodifica di nuovo. Le righe recuperate così finiscono con **d**.

Un drift massimo più ampio recupera drift più veloci e costa un po' più di tempo dopo ogni periodo. ±2 era il limite delle versioni vecchie.

**Esempio.** Sui 2 m in tropo IZ7NLJ chiama IK0NHT su 144,174 MHz, ma IK0NHT ha un transverter che scivola mentre trasmette e la sua risposta non viene decodificata. Con **Recupero drift (da 144 MHz)** acceso e IK0NHT nella casella **Nominativo DX**, la risposta compare in Attività di banda con **d** a fine riga e il QSO va avanti.

### Errori comuni

- Accenderlo in HF: non fa niente (lavora solo da 144 MHz in su).
- Aspettarsi righe «d» lontano dalla frequenza RX: il recupero cerca solo attorno alla tua frequenza RX, con o senza DX nella casella. Metti la frequenza RX sul segnale che ti interessa.

## Decodifiche a priori (AP) e filtro a priori

### Cosa sono le decodifiche a priori

**AP** sta per «a priori», cioè «saputo prima». Esempio: hai chiamato K1ABC e aspetti la sua risposta. Il decoder sa già che nel messaggio ci saranno il tuo nominativo e il suo: gli resta da capire solo il rapporto, e ci riesce anche con un segnale più debole.

Una decodifica a priori (AP) usa quello che il decoder si aspetta di ricevere (il tuo nominativo, quello del DX, un CQ) per tirare fuori segnali molto deboli. Sono segnate a fine riga con una sigla: **a1…a9** in FT8/FT4, **q1…q3** in Q65. Sono le decodifiche più sensibili, ma anche quelle che sbagliano più spesso.

In **Q65** e **JT65**, con **Decodifica dopo il ritardo EME** accesa, accanto alle righe col ritardo della Luna (DT di circa 2,5 s) c'è scritto **EME**. Con un DT diverso non c'è nessun avviso: in tropo il DT vicino a zero è giusto.

**Quanti periodi sono sommati (dalla 1.19.0).** In Q65 il menu, accanto ad **Abilita Media**, dice quanti periodi sono già sommati, pari e
dispari separati («pari 3 · dispari 0»). Lo stesso conto è nella barra di stato. **Clear Avg** riparte da zero.

Le voci di base sono in **Decodifica › AP e media di più periodi**: **Abilita AP**, **Abilita AP per Nominativo DX**, **Nascondi informazioni AP**. In **Impostazioni › Notifiche › Segni** la casella **Nascondi la sigla di aiuto** toglie la sigla a1…a9 dalla riga (il «?» resta). **Abilita AP** vale per tutti e due i decoder FT8, anche per il multithread (dalla 1.12.0; prima il multithread faceva le AP sempre) ed è accesa di serie: anche chi aggiorna alla 1.12.0 la trova accesa una volta, poi resta come la lasci. Se la spegni i decoder principali non fanno righe a1…a9; le righe della fase tardiva («a7 (L)») possono uscire lo stesso. In Fox e in Hound la casella non si vede e le AP restano sempre accese.

**AP storico** (stesso menu, accesa di serie) vale per l'FT8: il decoder riprova i messaggi sentiti nel periodo pari o dispari di prima, vicino alla stessa frequenza e allo stesso DT. Se la spegni salta questo passaggio e perdi qualche riga debole. Fino alla 1.12.0 la casella non aveva effetto e il passaggio si faceva sempre: per questo chi aggiorna alla 1.13 la trova accesa una volta, anche se l'aveva spenta, poi resta come la lasci. Spegnerla di solito non alleggerisce il PC. Gli aiuti sul DX del QSO in corso restano sotto **Abilita AP**, e le righe della fase tardiva («a7 (L)») di MSHV non dipendono da questa casella; quelle di beta8 sull'audio ripulito (dalla 1.19.0) sì.

### Come funziona, passo per passo

Un messaggio FT8 o FT4 è fatto di 77 bit: 29 per il primo nominativo, 29 per il secondo, 19 per il resto (rapporto, locatore, RR73 e tipo di messaggio). Chi trasmette aggiunge 14 bit di controllo e 83 di correzione: in tutto 174. Il decoder lavora così:

1. Prova prima senza nessun aiuto. Se ci riesce, la riga esce senza sigla.
2. Se non ci riesce, suppone una parte del messaggio, per esempio i due nominativi, come se l'avesse ricevuta alla perfezione, e cerca solo il resto.
3. Controlla il risultato: deve andare d'accordo col segnale e coi 14 bit di controllo. Se non va, non esce niente. Il controllo può però sbagliare: a caso passa un tentativo su 16.384, e i tentativi sono tanti. Da qui vengono le righe false.
4. Se il controllo passa, la riga esce con la sigla dell'aiuto usato.

| AP | Bit supposti | Bit da leggere |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | nessuno: controlla solo se quel messaggio c'è |

Secondo gli autori di WSJT-X l'AP fa guadagnare fino a 4 dB, con qualche decodifica falsa in più. **a7** e **a8** lavorano in un altro modo: confrontano il segnale con un elenco di messaggi completi e tengono il più simile.

### Quali aiuti prova in ogni momento del QSO

Dipende dal messaggio che hai scelto (Tx1…Tx6), perché da quello il decoder capisce che risposta aspettarti:

| Messaggio scelto | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 e a6 vogliono il nominativo del DX nella sua casella. a7, a8 e a9 hanno regole loro, scritte nella tabella delle sigle.

### Quando l'AP non può aiutare

- **Casella del DX vuota o sbagliata.** Vuota: a3…a6 non si provano. Sbagliata: il decoder cerca la stazione sbagliata, e una riga falsa porterebbe proprio quel nominativo. Pulisci la casella a QSO finito.
- **Lontano dalla tua frequenza.** a3…a6 si cercano solo vicino alla tua frequenza RX (in FT8 anche TX): se il DX si è spostato, spostati anche tu.
- **Abilita AP spenta**, o nominativi composti: col decoder di WSJT-X alcuni aiuti non si provano.

### Come giudicare una riga AP

Guarda la parte **letta**, non quella supposta: in «IC8TEM K1ABC R-15 a3» il decoder ha letto solo «R-15». Fidati se la stazione era già lì, con frequenza e DT simili a prima, e se il messaggio è quello che ti aspetti a quel punto del QSO. Dubita di un nominativo mai sentito, di un locatore che non va col paese o di un DT strano. Nel dubbio aspetta un altro periodo: un messaggio vero di solito si ripete, uno falso quasi mai.

### Che cosa vuol dire ogni sigla

La sigla dice **che cosa il decoder ha dato per noto**: quella parte del messaggio non l'ha letta dal segnale, l'ha supposta. Il resto (i «???») l'ha letto davvero. Più parti date per note, più segnali deboli escono, ma più facile è che la riga sia sbagliata.

In FT8 lavorano due decoder: il **multithread** (di serie, viene da JTDX) e quello di **WSJT-X** (con il multithread spento). Cercano le stesse cose, con qualche differenza scritta nella tabella. Negli esempi tu sei IC8TEM e nella casella del DX c'è K1ABC (locatore FN42).

| Sigla | Cosa dà per noto | Quando compare | Quanto fidarsi, esempio |
|---|---|---|---|
| **a1** | «CQ ??? ???»: solo che è un CQ (nei contest «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | quando chiami CQ o non sei in QSO, e dopo il tuo 73; con il multithread anche quando chiami un DX o gli mandi il rapporto | abbastanza: nominativo e locatore sono letti dal segnale; un nominativo mai sentito controllalo. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: il tuo nominativo all'inizio | con il multithread solo nei 2 minuti dopo una tua trasmissione; con WSJT-X quando chiami CQ, chiami un DX, mandi il rapporto o il 73 | abbastanza: qualcuno chiama te, ma il suo nominativo è letto da un segnale debole: controllalo. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: il tuo nominativo e quello del DX | durante il QSO, con un nominativo normale (senza `/` strani) nella casella del DX, solo vicino alla tua frequenza RX o TX: entro 5 Hz in HF, 15 Hz su 6 e 4 m, 50 Hz da 144 MHz in su (con WSJT-X sempre 50 Hz) | buona: resta da leggere solo il rapporto, l'R o il locatore. `IC8TEM K1ABC R-15 a3` |
| **a4** | tutto il messaggio «IC8TEM K1ABC RRR» | dopo che hai mandato l'R e rapporto (Tx3) o RRR/RR73 (Tx4), alla stessa distanza dalla RX o TX di a3 | il decoder controlla solo che quel messaggio ci sia: di solito giusta, ma su un segnale debolissimo può essere un falso. `IC8TEM K1ABC RRR a4` |
| **a5** | tutto il messaggio «IC8TEM K1ABC 73» | come a4 | come a4. `IC8TEM K1ABC 73 a5` |
| **a6** | tutto il messaggio «IC8TEM K1ABC RR73» | come a4 | come a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | i due nominativi di una riga decodificata 30 s prima (stesso periodo, pari o dispari), alla stessa frequenza e allo stesso DT. Il decoder prova tutti i seguiti possibili (rapporto, R e rapporto, RRR, RR73, 73, locatore) e tiene il più chiaro; se la riga di prima era un CQ prova solo lo stesso CQ. Vale per tutte le stazioni, non solo per il tuo QSO | solo FT8. Di solito dalla fase tardiva (decoder MSHV), come «a7 (L)», anche con AP spento; nel decoder principale solo con il multithread spento, con AP acceso e non in Fox/Hound | media: se la stazione ha smesso o ha cambiato frequenza può essere un «fantasma» della riga di prima. Per il filtro a priori una a7 non conferma un'altra a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | un elenco di messaggi completi fra te e il DX: «IC8TEM K1ABC» da solo o con rapporto (da −30 a +30), R e rapporto, RRR, RR73, 73 o locatore, e «CQ K1ABC FN42» | solo FT8, solo sulla tua frequenza RX (±5 Hz), con nominativo **e** locatore del DX nelle caselle, AP acceso, non in Fox/Hound, e solo se in quel periodo non è uscita nessuna riga entro 3 Hz dalla tua frequenza RX | il decoder sceglie il messaggio dell'elenco più simile al segnale. Serve a chiudere un QSO difficile; con il «?» è poco sicura. `IC8TEM K1ABC R-18 a8` |
| **a9** | gli altri aiuti del multithread: il CQ del DX che segui con il suo locatore («CQ K1ABC FN42»), i suoi RR73 e 73 verso chiunque («??? K1ABC RR73»), anche con un nominativo composto; i messaggi del tuo QSO attesi vicino alla tua frequenza RX; gli aiuti in Hound. Anche le righe della banda larga (MSHV) con un tipo di AP da 9 in su | FT8, decoder multithread | la meno sicura: controllala sempre prima di rispondere. Fino alla 1.11.0 il multithread segnava a9 per sbaglio anche qualche decodifica normale. `W1XYZ K1ABC RR73 a9` |
| **aN d** | come aN (per esempio «a3 d»): riga recuperata col drift e trovata con quell'aiuto a priori | FT8, recupero del drift (da 144 MHz), con AP acceso | come la sigla aN; il filtro a priori la trattiene come le altre AP. `IC8TEM K1ABC -15 a3 d` |

In Q65 la sigla comincia con **q**:

| Sigla | Cosa dà per noto | Quanto fidarsi, esempio |
|---|---|---|
| **q0** | niente: decodifica normale, non a priori | come una riga senza sigla. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | come a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | come a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», oppure un elenco di messaggi completi fra te e il DX, come a8 | come a3 o a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», dopo che hai mandato l'R e rapporto | come a4 (rara) |
| **q5** | l'elenco di q3, cercando anche il drift del segnale | come a8 (rara) |

La cifra dopo la sigla Q65 conta i periodi sommati con la media («q32» = q3 su 2 periodi). Il «#» finale vuol dire che la stazione (in modo pile-up Q65) segnala di aver copiato l'ultima trasmissione del suo corrispondente. Il filtro a priori tratta q1…q5 come a1…a9; q0 no.

Altri segni nella stessa colonna:

- **?** dopo il messaggio, testo grigio: decodifica AP di qualità bassa (o trovata dal motore sensibile). Una a8 lo prende quando la somiglianza con il messaggio scelto è scarsa. Una a7 non lo ha mai.
- **(L)**: la riga viene dalla fase tardiva; può seguire una sigla («a7 (L)»). Da sola non è un aiuto a priori.
- **d**: riga recuperata col drift (vedi «Drift (da 144 MHz)»). Se è stata trovata con un aiuto a priori la sigla sta prima della «d» («a3 d», vedi la tabella) e il filtro a priori la trattiene come le altre righe AP.

Negli altri modi: **FT4** ha solo a1, a2, a3 e a6 (a3 e a6 solo entro 50 Hz dalla tua frequenza RX, niente AP in Fox/Hound); **FST4** ha a1, a2, a3 e a6; **JT65** con AP ha «aN», con una cifra in più se usa la media. In Hound e nei contest il contenuto di a1…a6 cambia un po' (per esempio a1 = «CQ TEST ???»), e il multithread in Hound segna a9 gran parte delle sue AP.

In JT65 con le funzioni VHF una riga con solo «#» o «##» e nessun testo non è una decodifica: dice che c'è un segnale di sincronismo JT65, ma il messaggio non si legge. È così anche in WSJT-X e MSHV. NBMODES non conta queste righe fra le decodifiche.

### Il filtro a priori

Il filtro trattiene le decodifiche AP più deboli finché non sono confermate. Si regola nella finestra **Strumenti › Prove e confronti › Benchmark a priori**:

- **Trattieni le AP deboli non confermate**: acceso di serie. La conferma è PSKReporter negli ultimi 5 minuti, o lo stesso messaggio in un periodo successivo;
- **Trattieni solo le AP più deboli di** [−22 dB di serie]: quelle più forti si mostrano subito; dalla 1.19.0, col valore di serie, le righe FT8 del decoder multithread si mostrano tutte subito, perché i loro dB sono diventati quelli di WSJT-X, più bassi sui segnali deboli (con un altro valore vale quello che scegli); 30 dB = trattienile tutte;
- **Anche dai 50 MHz in su (6 m, 4 m, 2 m e oltre)**: spenta di serie, quindi da 50 MHz in su le AP si mostrano subito come senza filtro.

Le prime due scelte sono anche nel pannello **Altro…** del blocco di ascolto: la riga **Trattieni le AP deboli non confermate** e la soglia accanto, da −30 a +30 dB. Nei modi senza AP, e dai 50 MHz in su se la terza scelta è spenta, la riga è grigia perché lì il filtro non fa niente: il fumetto dice il motivo.

### Cosa succede a una decodifica trattenuta

1. Va solo in ALL.TXT: non arriva ad Attività di banda, Frequenza RX, auto-sequenza, Multi Answer, spot.
2. Viene mostrata, con una marca dopo il messaggio, appena è confermata:
   - **[PSK]**: il mittente risulta attivo su PSK Reporter sulla banda negli ultimi 5 minuti;
   - **[BIS]**: lo stesso messaggio torna in un periodo successivo.
3. I messaggi **per te** della stazione con cui sei in QSO (e, con la Multi Answer o in **Fox**, delle stazioni negli slot) si mostrano **sempre subito**.
4. Con **Bypass** acceso si vede **subito**, in grigio con la marca **[BYP]** (dalla versione dopo la 1.12.0); se chiama te resta rossa, ma con **[BYP]**. È solo per leggerla: resta trattenuta, quindi niente auto-sequenza, Multi Answer e spot. Quando arriva la conferma, la riga trattenuta sparisce e resta solo quella confermata, con **[PSK]** o **[BIS]**. Fanno eccezione le righe a priori del secondo canale SDR, della banda larga SDR e del confronto QO-100: se non sono confermate non si vedono neanche con Bypass e non vanno nemmeno in ALL.TXT, solo nel registro dettagliato. In **Fox** la marca [BYP] non c'è: chi ti chiama è comunque nell'elenco a sinistra, e il rapporto (R-12) di chi è già in QSO con te passa sempre subito (dalla versione dopo la 1.13.0). Nell'elenco a sinistra non entrano più le righe confermate dopo né quelle tardive.
5. Se non c'è un elenco recente di PSK Reporter (senza rete, sito che non risponde, prima richiesta ancora in corso, banda appena cambiata), una riga trattenuta che chiama **te** si vede **subito**, in grigio con la marca **[?]** (dalla 1.19.0). È solo per leggerla: niente risposta automatica, Multi Answer, log, avvisi sonori né striscia di chi ti chiama. Se poi arriva la conferma, al suo posto compare la riga rossa con **[PSK]** o **[BIS]**; se non arriva resta grigia. In **Fox** non succede.
6. Una riga mostrata dopo, con qualunque marca, si aggiunge: non toglie dalla lista la riga che la stessa stazione ha già in quel periodo.

La stessa risposta di PSK Reporter, senza richieste in più, conferma anche le AP della banda larga SDR e le righe deboli (−20 dB o meno) della fase tardiva. È sempre e solo una conferma: un mittente assente non viene mai scartato per questo. Con `--test-mode` il programma non invia spot a PSK Reporter.

### La finestra Benchmark a priori

- **Statistiche dall'avvio**: per modo e sigla, quante AP sono state confermate subito o più tardi da PSK Reporter, dalla ripetizione, quante sono in attesa o dubbie; **Azzera statistiche**.
- **Decodifiche trattenute e dubbie** (con **Solo in attesa e dubbie**): selezioni una o più righe e
  - **Mostra le selezionate in Attività di banda**: escono con la marca **[MAN]** e non vanno mai all'auto-sequenza, all'Auto CQ o alla Multi Answer;
  - **Fidati sempre del mittente (questa sessione)**: le righe selezionate escono con la marca **[MAN]**, le altre dello stesso mittente ancora in attesa con **[FID]**; fino alla chiusura del programma le AP di quel mittente non vengono più trattenute.
- Spegnendo il filtro le righe ancora trattenute escono con la marca **[OFF]**.

**Esempio.** In FT8 sui 20 m arriva «CQ K1ABC FN42 a1» a −24 dB. Non la vedi subito: è in ALL.TXT. Due minuti dopo K1ABC risulta attivo su PSK Reporter e la riga compare in Attività di banda con **[PSK]**. Con **Bypass** acceso la vedi subito, grigia, con **[BYP]**.

### Errori comuni

- «Le righe AP arrivano in ritardo»: è il filtro. Se ti dà fastidio abbassa la soglia (per esempio −24 dB: ne trattiene meno) invece di spegnerlo.
- Rispondere a una riga **[PSK]**, **[MAN]**, **[FID]**, **[OFF]**, **[BYP]** o **[?]** aspettandosi l'auto-sequenza: queste righe si leggono soltanto, chiama tu.

## Nominativi composti e hash

Alcuni nominativi lunghi o speciali (DL50SANTA, 7O73T, 6W/IK2HKT) viaggiano come «hash»: se il decoder non li ha ancora sentiti per intero compaiono come «<...>». Nella 1.10.0:

- una riga con due nominativi fra «< >» entrambi risolti (per esempio «<DL50SANTA> <7O73T> -10») ora si vede anche sotto −12 dB;
- un «CQ» di un nominativo speciale con una cifra in fondo (per esempio «CQ TM2024») non viene più scartato, se quel nominativo è già stato sentito;
- la tabella degli hash si salva nel file `nbm_hashcalls.txt` (al massimo 1000 righe) e passa anche alla fase tardiva: dopo un riavvio una riga come «IZ7NLJ <7O73T> -10» esce già risolta;
- la fase tardiva considera noto il nominativo scritto nella casella **Nominativo DX**.

Nella 1.11.0 il decoder FT8 multithread ha una memoria in più per i **nominativi composti** e le righe con «< >»
(accesa di serie, senza voce di menu): su 15 minuti di audio vero ha dato 76 righe in più e 6 in meno della 1.10.0, con la
stessa CPU.

Fermando il mouse sopra **<...>** (voce 799, dalla 1.17, FT8 e FT4) un fumetto dice chi potrebbe essere: il nominativo lungo letto
per intero sulla stessa frequenza (entro 3 Hz) negli ultimi 5 minuti. Se i candidati sono due dice che non si può sapere chi è. È solo
un'indicazione: non cambia la riga e non si usa mai per chiamare o per il log.

Il filtro **nominativi <...>** (finestra Filtri, vedi più avanti) nasconde le righe con nominativi non risolti, a cui non potresti comunque rispondere.

## Rumore e disturbi

### Noise blanker NB2 «con e senza»

**A cosa serve.** Scintille, recinti elettrici, linee elettriche e accensioni delle auto fanno impulsi brevi e forti che coprono i segnali deboli.

**Dove.** Pulsante **NB2** del blocco di ascolto, oppure **☰ › Decodifica › Pulizia del segnale › NB2 con e senza (FT8, FT4, Q65)**. Spento di serie.

**Come funziona.** La decodifica normale resta com'è. Dopo, se nell'audio ci sono impulsi, NBMODES li azzera in una **copia** dell'audio e decodifica di nuovo la copia; si aggiungono solo i messaggi nuovi. Se non ci sono impulsi non succede niente e non costa niente.

- **FT8**: due passaggi. Il primo con gli impulsi azzerati; l'ultimo, di **riparazione**, gira dopo tutti gli altri motori (principale, multithread, NB2 e drift) e al posto dell'impulso mette una linea retta. Nelle prove su 12 casi con impulsi le righe sono passate da 57 a 112; senza impulsi le righe sono identiche.
- **FT4 e Q65** (nuovo nella 1.10.0): un secondo passaggio sulla copia senza impulsi. In FT4 con impulsi le righe sono passate da 10 a 18-19, senza false. Non vale con la media Q65 né con la ripetizione manuale.
- In aria i passaggi NB2 si fermano poco dopo la fine del periodo, per non ritardare la risposta. Da file WAV non c'è limite di tempo.

**Da dove viene.** Il nome e il modo di trovare gli impulsi vengono dal noise blanker **NB2 di WDSP** di Warren Pratt, **NR0V** (solo idea, GPLv2 o successiva); il secondo passaggio «con e senza» è un'idea di MSHV-IC8TEM (IC8TEM, su MSHV di LZ2HV); la riparazione a predizione lineare, facoltativa, segue il blanker di UHSDR di **Michael Wild, DL2FW**. Il codice è stato scritto per NBMODES (voce 467).

**Esempio.** IK0NHT ha un recinto elettrico del vicino che fa «tic» sul waterfall ogni secondo. Accende NB2: compaiono stazioni deboli che prima mancavano.

> **PC vecchio**: con molti impulsi i passaggi NB2 costano 1-2 secondi su un PC a 2 core. Accendilo solo quando hai davvero disturbi impulsivi.

### Compensazione AGC FT8

Pulsante **AGCc** del blocco di ascolto, oppure **☰ › Decodifica › Pulizia del segnale › AGCc, compensazione AGC (FT8)** (come «AGCc» di JTDX). Spenta di serie. Riequilibra l'inizio e la fine del periodo FT8 quando l'AGC della radio li ha abbassati: un segnale molto forte vicino, oppure la fine della tua trasmissione. Lasciala spenta se l'AGC della radio è spento.

### AGC: attenuazione RX software

Se la radio non lascia abbassare l'AGC via CAT, nella riga dei volumi della vista normale, accanto a **Vol RX**, c'è il cursore **AGC**: un'attenuazione dell'audio ricevuto da 0 a −80 dB, **salvata per banda**. Quando cambi banda il cursore torna al valore di quella banda. Puoi anche scrivere il valore nella casella accanto.

**Errore comune**: lasciare il cursore a −30 dB su una banda e poi non capire perché lì i segnali sono bassi. Controlla il cursore AGC quando cambi banda.

# Colori, notifiche e filtri

Questo capitolo spiega come leggere i colori delle righe in Attività di banda, come cambiarli, quali avvisi può darti NBMODES e come nascondere le righe che non ti interessano.

## Come leggere i colori

I colori seguono JTDX: **il colore riguarda sempre l'intera riga**.

- Il **testo** dice il tipo di messaggio: CQ e 73 nel colore «CQ», le righe del tuo DX con altre stazioni in grigio.
- **Chi ti chiama è sempre rosso** (dalla 1.11.0): ogni riga indirizzata al tuo nominativo (anche con /P o con un prefisso) ha **sfondo rosso e testo nero in grassetto**, prima di ogni altro colore (nuovo, già lavorato, evidenziazioni). Vale in tutte le viste e in tutte le finestre delle decodifiche: Attività di banda, Frequenza RX, ascolto a banda larga, lista dei ping MS, righe SuperFox. Non si regola.
- Lo **sfondo** dice che cosa è nuovo: DXCC, quadrato, prefisso, nominativo (anche zona CQ, zona ITU, stato), sia «in assoluto» sia «sulla banda/modo». La riga con una novità è anche in **grassetto**.
- **Già lavorato**: di serie la riga ha lo **sfondo verde** (colore «Già lavorato»); in **Vista › Aspetto › Già lavorato** puoi scegliere invece **Barrato** o **Sottolineato**.
  Dalla 1.19.0 il barrato (o il sottolineato) c'è su **ogni messaggio** di chi è già nel log sulla banda in uso, non solo su CQ e 73: anche locatore, rapporto e RRR, anche se la riga ha una novità (il suo colore resta) e anche se quella stazione chiama te (la riga resta rossa). Vale pure con **Colore su tutte le righe** spento.
- Di serie i colori valgono per tutte le righe, anche rapporti, R-xx, RRR e RR73. Per colorare solo le righe da lavorare (CQ, 73 e chi ti chiama) spegni **Vista › Aspetto › Già lavorato › Colore su tutte le righe (CQ, rapporti, RRR, 73)**: è la stessa scelta di **Evidenzia anche gli altri messaggi standard** in **Impostazioni › Notifiche**.

**Niente rosso sul DX e blu sul locatore** (dalla 1.11.0, voce 502). Le evidenze **rossa** (sul nominativo del DX) e
**blu** (sul suo locatore) che NBMODES ereditava da WSJT-X Improved non ci sono più, in nessuna vista: le due caselle
sono sparite dalle Impostazioni, così nessun colore copre quelli di NBMODES. Le evidenze che
JTAlert o GridTracker mandano via UDP restano.

Altri segni che puoi trovare sulla riga:

| Segno | Significato |
|---|---|
| ▮ rosso a fine riga | il messaggio è per te |
| ▮ blu a fine riga | viene dalla stazione del QSO in corso (solo con **blu = il tuo DX** acceso in Impostazioni › Notifiche › Segni; spento di serie) |
| ● | utente LoTW (**Vista › Aspetto › Già lavorato › Segno LoTW a fine riga**, acceso di serie) |
| sottolineato giallo | quella stazione ti ha ricevuto (PSK Reporter) |
| testo grigio con **?** | decodifica incerta (AP con «?» o motore sensibile) |
| testo grigio con **⚠** | decodifica dubbia; passa sopra il ⚠ col mouse per il fumetto |
| **⚠ locatore?** | FT8/FT4: il locatore è lontano dal paese del nominativo (dalla 1.18.0) |
| **(L)** | riga della fase tardiva |
| **d** a fine riga | recuperata col drift |
| **[PSK] [BIS] [MAN] [FID] [OFF]** | decodifica a priori confermata o mostrata a mano (vedi «Decodifiche a priori») |
| **[?]**, riga grigia | decodifica a priori ancora trattenuta che chiama te, senza un elenco recente di PSK Reporter per verificarla |
| **[BYP]**, riga grigia (rossa se chiama te) | decodifica a priori ancora trattenuta: la vedi solo perché è acceso Bypass |
| **✓PSK** | mittente confermato attivo su PSK Reporter |

Il **⚠** viene da una piccola rete che stima le decodifiche false. Il fumetto dice: «⚠ Decodifica dubbia: il controllo delle decodifiche false (N2) giudica questa riga probabilmente falsa…». Nei modi meteor scatter a testo il ⚠ segna una riga con meno di due nominativi, che spesso è rumore. La riga viene solo segnata, mai tolta: controllala prima di rispondere.

### Tema scuro: righe grigie e righe in grassetto

Nei temi scuri il testo normale è quasi bianco, per cui il grigio e il grassetto si notano di più che col tema chiaro. Non sono difetti: dicono che cosa è la riga.

- **Grigio** (colore «Altro messaggio standard», si cambia in Impostazioni › Notifiche):
  - il **tuo DX** (il nominativo nella casella DX) sta facendo QSO con un'altra stazione: le sue righe vanno in grigio, così vedi che è occupato e che non sono da cliccare;
  - con **Colore su tutte le righe** acceso, le righe di QSO fra altri (rapporti, R-xx, RR73) che non sono CQ o 73;
  - le **decodifiche incerte**, quelle dubbie col ⚠ e quelle a priori ancora trattenute, con **[BYP]** (queste hanno un grigio loro, non quello di «Altro messaggio standard»).
- **Grassetto**:
  - i messaggi **per te**, sempre su sfondo rosso con testo nero (dalla 1.11.0, in tutti i temi);
  - le righe con una **novità** (DXCC, quadrato, prefisso o nominativo nuovi): tutta la riga ha lo sfondo della novità.

**Esempio.** Hai K1ABC nella casella DX. K1ABC finisce il QSO con un'altra stazione: le sue righe sono grigie. Quando chiama di nuovo CQ la riga torna nel colore del CQ e puoi chiamarlo.

## Dove si cambiano i colori

### Impostazioni › Notifiche

Qui stanno i colori delle righe (la vecchia scheda Colori di WSJT-X oggi si chiama **Registro e LoTW** e contiene solo le opzioni del log).

1. Apri **File › Impostazioni...** (tasto F2) e la scheda **Notifiche**.
2. In **Serie di colori da modificare:** scegli **tema chiaro** o **tema scuro**. NBMODES usa da solo la serie del tema in uso; l'altra resta pronta per quando cambi tema.
3. Clicca un pulsante della tabella (**Messaggio trasmesso**, **CQ/73 nel messaggio**, **Mio nominativo nel messaggio**, **Altro messaggio standard**, le righe delle novità, **Già lavorato**) e scegli il colore. Accanto vedi l'anteprima su una riga «K1ABC».
4. **Colori predefiniti** riporta la serie scelta ai colori della prima installazione (**Annulla** scarta tutto).
5. Premi **OK**.

Dalla 1.11.0 le righe indirizzate a te sono sempre rosse con testo nero, qualunque sia il colore «Mio nominativo nel messaggio».

La casella **RR73/73** accanto alla tabella decide se anche le righe con RR73 o 73 hanno il colore del CQ (il pulsante diventa «CQ/73 nel messaggio» oppure «CQ nel messaggio»).

### Vista › Aspetto

- **Già lavorato** ▸ come segnare i già lavorati: **Sfondo verde** (di serie), **Barrato** o **Sottolineato**; **Sottolineato giallo: mi ha ricevuto (PSKReporter)** (di serie acceso) come linea gialla sottile, spessa o rombo giallo; **Segno LoTW a fine riga**; **Colore su tutte le righe (CQ, rapporti, RRR, 73)**.
- **Schema di evidenziazione del colore** apre una piccola finestra con la legenda dei colori in uso.
- **Tema** ▸ e **Usa lo stile scuro** cambiano il tema della finestra.
- **Disegno di waterfall e spettro** ▸ **Automatico (GPU se adatta)** (di serie), **Sempre con la GPU**, **Sempre con
  la CPU**: chi disegna la cascata. In Automatico, sotto 6 GB di RAM disegna sempre il processore. Dalla 1.11.0, se con
  la GPU la memoria continua a crescere (succede con alcuni driver), la cascata passa al processore fino alla chiusura e
  la barra di stato lo dice («Con la GPU il waterfall continuava a prendere memoria (… MB in più): ora lo disegna la
  CPU»); in Automatico quella scheda grafica resta col processore per 7 giorni, poi si riprova. Scegliere **Sempre con
  la GPU** cancella questo ricordo.
- **Prefisso accanto al paese** (dalla 1.11.0): accanto al nome del paese c'è il suo prefisso, per esempio «IT9 Sicily».
  Per le stazioni canadesi si vede anche la provincia ricavata dal nominativo (VE3 → ON, VO1/VO2 → NL, VY2 → PE…), alle
  stesse condizioni dello stato per le stazioni USA.

## Lavorato per gruppo di bande

**A cosa serve.** Chi lavora tanto in HF spesso vuole vedere «nuovo» solo chi non ha mai collegato su nessuna banda HF.

**Dove.** La voce **Lavorato = gruppo di bande (HF / VHF-up)**: nel pannello **Altro…**, in **☰ › Decodifica › Righe da mostrare** e nella riga **Lavorati:** della finestra Filtri. Spenta di serie.

**Come funziona.** Un nominativo lavorato su una banda del gruppo conta come lavorato su tutte le bande del gruppo. I gruppi sono **HF** (1,8–28 MHz) e **VHF-up** (da 50 MHz in su). Gli 8 m (40 MHz) restano banda per banda. Da 50 MHz in su una stazione che è un DXCC nuovo o un locatore nuovo **sulla banda** resta comunque da lavorare. Vale per «Nascondi/Ignora già lavorati» e per i colori dei nominativi nuovi.

**Esempio.** Hai lavorato K1ABC sui 20 m. Con la casella accesa, quando lo senti sui 17 m la riga è segnata come già lavorata (di serie con lo sfondo verde).

## Notifiche

### Le voci della scheda Notifiche

**Impostazioni › Notifiche** ha le voci di JTDX:

- **Notifiche «nuovo» e «già lavorato»**: una riga per ogni categoria (**Controlla ed evidenzia nuovo DXCC**, zona CQ, zona ITU, stato, quadrati, prefissi, nominativi), con **per banda** e **per modo**;
- **Evidenzia i già lavorati**: **barrato**, **sottolineato** oppure **non mostrarli**;
- **Mostra DX**: scrive il paese o il prefisso del DX nel messaggio, nel colore «Mio nominativo nel messaggio»;
- **Evidenzia anche gli altri messaggi standard** (controlla le novità anche su rapporti, RRR e 73) e **Inverti colore testo/sfondo**;
- **Segni**: **rosso = ti chiama**, **blu = il tuo DX**, **Nascondi la sigla di aiuto**, **Altri messaggi standard** (segno a fine riga invece del colore di sfondo). Di serie è acceso solo **rosso = ti chiama** (e il segno per gli altri messaggi standard); **blu = il tuo DX** è spento.

> **Bip e avvisi sonori: NBMODES non suona mai.**
>
> - Le caselle **anche bip**, **Bip col mio nominativo** e **Bip alla prima decodifica** di questa scheda **non ci sono più** (dalla versione dopo la 1.13.0): non suonavano mai. L'importazione da JTDX non porta più nemmeno quelle.
> - La scheda **Avvisi sonori** delle Impostazioni **non c'è più** (dalla versione dopo la 1.12.0): prometteva suoni che NBMODES non fa. Le scelte salvate in passato restano nel file delle impostazioni, senza effetto, e l'importazione da JTDX non porta più gli avvisi sonori. Le novità si vedono con i colori delle righe; per i DXCC nuovi c'è anche la notifica del desktop, senza suono (qui sotto). Per lo stesso motivo nella finestra **Filtri** non c'è più la pillola «avvisi sonori».

### Notifica del desktop per i DXCC

**A cosa serve.** Ti avvisa quando compare un paese che ti manca, anche se stai guardando un'altra finestra.

**Dove.** **Impostazioni › Notifiche**, caselle **Notifica del desktop: DXCC nuovo (ATNO)** e **Notifica del desktop: DXCC nuovo sulla banda**. Tutte e due spente di serie.

**Come funziona.**

1. Accendi una o tutte e due le caselle e premi **OK**.
2. Quando in Attività di banda compare una stazione di un paese mai lavorato nel log (ATNO), o mai lavorato sulla banda in uso, arriva una notifica di Windows **senza suono** (per 10 secondi) e un messaggio nella barra di stato, per esempio «ATNO K1ABC — …» con lo stato del paese: bande lavorate e se è confermato su LoTW.
3. La riga ha il colore «Nuovo DXCC» o «Nuovo DXCC in banda/modo».
4. Lo stesso paese sulla stessa banda si annuncia al massimo una volta ogni 10 minuti.

Lo stato viene dal log del PC. Se hai scaricato lo stato di Club Log (**File › Log › Caricamento del log (QRZ, Club Log) › Stato DXCC Club Log e avvisi Telegram…**) viene unito a quello del log, e lì puoi anche chiedere gli avvisi su Telegram (vedi il capitolo sul log).

## Filtri

### A cosa servono

Con la banda piena Attività di banda scorre troppo in fretta. I filtri nascondono le righe che non ti interessano (un continente, i già lavorati, i messaggi di contest…). Le righe filtrate **restano in ALL.TXT**: non perdi niente, semplicemente non le vedi.

### Accendere e spegnere i filtri

- In tutte le viste: pulsante **Bypass** nella testata di **Attività di banda** (dalla 1.11.0, sempre visibile, arancione quando è acceso). Bypass fa vedere tutto per un momento senza perdere le scelte dei filtri: accendendolo si spengono **Filtri** e **CQ/73**; accendendo uno dei due si spegne Bypass. Spegnendo Bypass, Filtri e CQ/73 **non** si riaccendono da soli. Se la testata è stretta, il pulsante «Cancella» accanto diventa «✕».
- In tutte le viste: pulsante **Filtri** del blocco di ascolto (verde = accesi). Clic: accende o spegne. **Clic destro**: **Finestra Filtri…**, **Solo stazioni LoTW**, **Nascondi già lavorati**, **Lavorato = gruppo di bande (HF / VHF-up)**, **Solo nuovi DXCC o quadrati sulla banda**.
- **Opzioni LoTW…** (dalla versione dopo la 1.17.0, voce 827) apre **Impostazioni › Registro e LoTW** sul riquadro degli utenti LoTW, dove si scelgono giorni, **oppure dal** e **fino al**. In tutte le viste: clic destro su **Filtri**, pannello **Altro…**, in fondo alla **Finestra Filtri** e in **☰ › Decodifica › Righe da mostrare**. Nel pannello **Altro…** e nella scheda **Opzioni ascolto** è il pulsante corto **LoTW…**.
- Menu: **☰ › Decodifica › Righe da mostrare**.
- **☰ › Decodifica › Righe da mostrare › Nascondi le TX interrotte** (dalla 1.11.0, come in JTDX): se cambi messaggio
  entro 2 secondi dall'inizio della trasmissione, la riga del messaggio lasciato a metà viene sostituita da quella
  nuova. Mai col Fox né con Accorda.

Nel pannello **Altro…** ci sono anche **Solo stazioni LoTW** e **Nascondi già lavorati** (stazioni già lavorate su questa banda).

### La finestra «Filtri: DXCC, quadrati, continenti»

In alto la pillola **Filtri accesi**. Poi:

1. **Si applica a**: **decodifiche**, **cluster**, **Wait and Pounce** (spenta di serie; dalla versione dopo la 1.12.0, se è accesa, il W&P, il Best S+P e la Caccia W&P+ non chiamano le stazioni nascoste da questi filtri; se è spenta possono chiamare anche una stazione che non vedi in Attività di banda; chi chiama te, il DX in corso, la coda della Caccia, i Ricercati, l'aggancio e le parole di **passa sempre** non cambiano); **solo nuovi (banda)**; la pillola **solo per W&P e CQ: il primo (si vede tutto)** usa i filtri solo per scegliere chi chiamare, mentre Attività di banda mostra comunque tutto (dalla versione dopo la 1.12.0 anche per paesi, quadrati e continenti, e anche per le righe tardive e per quelle a priori confermate dopo); la pillola **anche Frequenza RX** (dopo la 1.12.0, spenta di serie) toglie le righe nascoste anche da quella finestra. Nella riga **Lavorati:** c'è la pillola del gruppo di bande.
2. **Continenti**: una pillola per continente (accesa = si vede) e la pillola **nascondi il mio continente** (preso dal tuo nominativo, come in JTDX). Una stazione di cui NBMODES non conosce il paese (marittimo mobile `/MM`, aereo `/AM`, prefisso nuovo) non è di nessun continente: queste pillole non la nascondono (dalla versione dopo la 1.12.0). Se non la vuoi, accendi **DXCC sconosciuti** in **Nascondi messaggi**: con **Filtri accesi** e la pillola **cluster** vale anche per gli spot del cluster.
3. **DXCC** e **Quadrati**: per ognuno una riga **mostra solo** e una **nascondi**. DXCC per nome, per prefisso o col nome breve che si vede a destra della riga (dalla 1.11.0 «Germany» vale per «Fed. Rep. of Germany»; es. «Italy, OH, SP»). Dalla 1.13.0 vanno bene anche i nomi di più parole («San Marino», «EU Russia»), scritti per intero. Il prefisso funziona sempre (T7; K per gli Stati Uniti). Quadrati a 4 o 6 caratteri con `*` come jolly (es. «JN*, KN05, JO6*»; NBMODES ne guarda 4: una voce di 6 in **mostra solo** vale per tutto il suo quadrato, in **nascondi** non toglie niente). Dalla 1.11.0 tutte le caselle di testo dei filtri (DXCC, quadrati, parole chiave, territori) **non hanno limite di lunghezza**: prima si fermavano a 32767 caratteri senza avvisare.
4. **Parole chiave (nominativo o parole del messaggio)**: **nascondi**, **mostra solo**, **passa sempre**, parole separate da virgole (es. «TEST, /QRP»); **guarda solo il nominativo di chi chiama** guarda solo l'inizio del nominativo di chi trasmette, in tutte e tre le liste. Anche quando **nascondi** o **mostra solo** le tolgono da Attività di banda, le righe per te si vedono sempre e quelle del DX in corso arrivano sempre all'auto-sequenza: vedi «Cosa passa sempre». **passa sempre** vince sulle altre due liste, sui territori, su **lavorati prima**, **nominativi <...>**, **DXCC sconosciuti** e **solo CQ/RR73/73**; dalla versione dopo la 1.12.0 vince anche su paesi, quadrati, continenti e «solo nuovi», pure per gli spot del cluster (lì conta il nominativo). Non vince sull'elenco esclusi, su **lavorati oggi**, su **non su LoTW**, sui messaggi liberi, di contest e di telemetria, né su **CQ/73**. Non vale nei contest e in Fox/Hound. In **passa sempre** scrivi nominativi interi. Per un prefisso, per esempio 9A, accendi anche **guarda solo il nominativo di chi chiama**: senza, passa anche DL9ABC. Non scriverci parole come «CQ»: passerebbero tutte le righe che le contengono, anche quelle nascoste da paesi e continenti.
5. **Stazioni lavorate e ignorate**: una tabella con tre righe e tre colonne (**lavorati prima**, **lavorati oggi**, **elenco esclusi**):
   - **Nascondi**: la riga non si vede; in più la pillola **non su LoTW**;
   - **Ignora**: la riga si vede, ma la risposta automatica (W&P, «CQ:») non la sceglie. Vale in tutti i modi; dettagli nel manuale Wait and Pounce;
   - **Evidenzia**: la riga si vede evidenziata; in più la pillola **lista bianca**.
   Nell'**elenco esclusi** vale l'asterisco (voce 800, dalla 1.17): `K1*` esclude tutti i nominativi che cominciano per K1,
   `*XYZ` quelli che finiscono per XYZ. Servono almeno due lettere o cifre: una riga più larga viene segnalata e non esclude nessuno.
6. **Nascondi messaggi** (come JTDX): **liberi**, **contest** (CQ FD/RU/TEST e scambi di contest), **telemetria**; e nella riga sotto **nominativi <...>** (nominativo non risolto, non puoi rispondere), **DXCC sconosciuti** (spesso decodifiche false), **solo CQ/RR73/73** (chi è libero adesso o fra poco).
7. **lavorati oggi vale anche per ieri (UTC)**.
8. **Territori**: fino a quattro territori da nascondere o evidenziare. Scrivi il nome come si legge a destra della riga in Attività di banda («U.S.A.», «EU Russia», «Germany») o una sua parola. Dalla 1.13.0 le maiuscole non contano e vale anche il nome intero inglese («United States», «European Russia»).

In fondo: **Ripristina** (tutti i continenti visibili; caselle di DXCC, quadrati e parole chiave svuotate; parole chiave, «solo nuovi», «nascondi il mio continente» e «anche Frequenza RX» spenti), **Annulla** (scarta le modifiche, tranne le pillole dei punti 5, 6 e 8 e quella della riga **Lavorati:**, che valgono subito al clic), **OK**. L'elenco esclusi si modifica in **File › Liste e database › Modifica elenco esclusi...**. Dalla versione dopo la 1.12.0, sugli schermi bassi il contenuto si scorre con la rotella e questi pulsanti restano sempre in vista.

**Esempio.** Sei IZ7NLJ, in FT8 sui 20 m la sera, e cerchi solo il Nord America. Nella finestra Filtri lasci accesa solo la pillola NA, accendi **Filtri accesi** in alto a destra e premi **OK**. Le stazioni europee spariscono da Attività di banda ma restano in ALL.TXT. Se un'europea ti chiama, la sua riga si vede lo stesso.

> **Perché vedo ancora degli europei in Frequenza RX?** Di serie quella finestra mostra chi trasmette sulla tua frequenza RX (entro 10 Hz) anche se i filtri lo nascondono in Attività di banda, come in JTDX. È utile per vedere chi chiama sopra il DX. Se non vuoi queste righe, accendi **anche Frequenza RX** nella finestra Filtri: spariscono anche lì le righe nascoste dai filtri, da **CQ/73** e dalle scelte **Nascondi**. Restano le righe per te, quelle del DX (e, durante il QSO, di chi lo chiama) e, mentre hai un DX in corso, il testo libero (per esempio «TNX 73 GL», che non contiene nominativi). Le **parole chiave** valgono in tutte e due le finestre anche con la pillola spenta, con le stesse eccezioni. Per le righe arrivate in ritardo (L) è così anche per gli altri filtri, tranne **CQ/73**.

### Cosa passa sempre

- Le righe con una parola di **passa sempre**: vedi il punto 4 qui sopra.
- Le righe **per te** (anche col nominativo base: «IZ7NLJ» se usi «IZ7NLJ/P») e quelle che trasmette il **DX** della casella Nominativo DX passano sempre i filtri della finestra.
- Le righe di **chi chiama il DX** passano solo **durante il QSO** (Abilita TX accesa, QSO non ancora registrato), così vedi chi chiama sopra di lui. Dalla 1.17.0, a QSO finito, una stazione di un paese nascosto che chiama il DX appena lavorato resta nascosta (voce 803, DD0VF). Vale anche per **nominativi <...>**, **DXCC sconosciuti** e **solo CQ/RR73/73**, e per le righe arrivate in ritardo (L).
- Se una scelta **Nascondi** o una **parola chiave** toglie da Attività di banda una stazione che ti chiama (per esempio perché già lavorata), la vedi in Frequenza RX, e la ricevono anche l'auto-sequenza e la Multi Answer. Il W&P e «CQ: il primo» non la scelgono. Con il W&P armato quella finestra è ferma: allora la riga resta in Attività di banda (dalla versione dopo la 1.12.0; prima le parole chiave la buttavano via del tutto).
- Una riga del **DX in corso** che non è per te (per esempio quando risponde a un altro), tolta nello stesso modo, in FT8, FT4 e FST4 si vede in Frequenza RX, perché la frequenza RX segue il DX (se spegni **La frequenza RX segue il DX se si sposta**, solo quando lui è entro 10 Hz dalla tua frequenza RX). In JT65, JT4 e JT9 si vede solo entro 10 Hz e senza le funzioni VHF. In Q65, in Hound e con il W&P armato non si vede. L'auto-sequenza la riceve sempre.
- I filtri per tipo di messaggio non nascondono mai i messaggi col tuo nominativo.
- Il pulsante **Bypass** li scavalca tutti: con Bypass acceso non nascondono niente nemmeno Solo LoTW, Nascondi già lavorati, continenti, territori, parole chiave e ignorati, anche se restano spuntati. Si vedono anche le decodifiche a priori trattenute, in grigio con **[BYP]** (vedi «Decodifiche a priori»).
- Nei modi meteor scatter valgono solo i paesi (DXCC mostra solo/nascondi); continenti, quadrati, «solo nuovi» e «nascondi già lavorati» non tolgono righe.

### Solo stazioni LoTW

**Solo stazioni LoTW** (pannello Altro…) e la pillola **non su LoTW** (riga Nascondi della finestra Filtri) sono la stessa scelta, «Nascondi chi non usa LoTW». Nasconde i nominativi che non hanno caricato su LoTW entro i giorni o le date impostati in **Impostazioni › Registro e LoTW** (ci porta **Opzioni LoTW…**). Chi chiama te resta sempre visibile.

### Evidenzia nominativi, locatori e paesi (come JTDX)

**A cosa serve.** A far saltare all'occhio le stazioni che cerchi, senza nascondere niente. Le righe che corrispondono
alle tue liste si scrivono in **CORSIVO MAIUSCOLO** nel colore che scegli (di serie viola), in tutte le viste e anche
nelle righe SuperFox. È la funzione delle righe «callsign / grid / country» di JTDX, nuova nella 1.11.0.

**Dove.** **☰ › Decodifica › Righe da mostrare › Evidenzia nominativi, locatori, paesi…**. Si apre la finestra
«Evidenzia nominativi, locatori e paesi» con tre caselle (**Nominativi**, **Locatori**, **Paesi**: ognuna accende la sua
lista), i campi a più righe (senza limite di lunghezza) e il pulsante **Colore…** con l'esempio. Nella vista JTDX le
stesse liste stanno anche nelle tre righe sopra Frequenza RX (vedi sotto).

**Cosa si scrive.**

- **Nominativi**: esatti, oppure il nominativo base, che vale anche per le forme con prefisso o suffisso («IC8TEM» vale
  anche per IC8TEM/P ed EA8/IC8TEM), oppure con `*` (per esempio «3Y*», che vale anche per LA/3Y0J).
- **Locatori**: quello scritto nel messaggio; un locatore di 6 caratteri vale anche per il suo quadrato di 4.
- **Paesi**: nome, prefisso o nome breve che si vede a destra della riga («Germany» vale per «Fed. Rep. of Germany»).

**Esempio.** Scrivi «3Y*» nei Nominativi e «Bouvet» nei Paesi, accendi le due caselle e premi OK. Quando 3Y0J chiama CQ
la sua riga esce in corsivo maiuscolo viola: la vedi subito anche con la banda piena.

Le righe che chiamano te restano rosse (il rosso vince). Sulle righe grigie (dubbie, o del tuo DX che lavora un altro)
resta solo il corsivo maiuscolo.

### Vista JTDX: righe dell'evidenziazione e casella «Nascondi»

Nella vista JTDX, sopra **Frequenza RX**, ci sono tre righe come in JTDX: **nominativi:**, **locatori:** e **paesi:**.
**Dalla 1.11.0 evidenziano** le righe (prima nascondevano): sono una copia delle liste della finestra «Evidenzia
nominativi, locatori e paesi», e quello che scrivi qui lo trovi anche là. Ogni riga ha la sua casella **Lista accesa** e
il pulsante **Clr** che la svuota; accanto a **Ricercati** c'è il pulsante **Colore**.

Accanto a **Ricercati** c'è anche la casella **Nascondi**:

1. Spunta **Nascondi**: le tre righe spariscono e le decodifiche hanno più spazio.
2. L'evidenziazione **resta attiva**: si nasconde solo la riga per scriverla.
3. Per modificarla di nuovo togli la spunta.

La scelta resta fra un avvio e l'altro; di serie è spenta.

Nella stessa vista: **Risp. B4** acceso = rispondi anche alle stazioni già lavorate sulla banda (spento = «Ignora le stazioni lavorate prima sulla banda»); vale solo con W&P armato o TX accesa e con **Bypass** spento. La pillola **elenco esclusi** della riga **Ignora** (finestra Filtri), se è accesa, vince sempre su **Risp. B4**. Quella della riga **Nascondi** vince solo con **Bypass** spento e fuori dai modi meteor scatter. Di serie sono spente tutte e due.

### Filtri verso gli altri programmi (UDP)

JTAlert, GridTracker e gli altri programmi collegati via UDP ricevono le decodifiche di NBMODES. Se vuoi mandare loro meno righe, in **Impostazioni › Segnalazione** ci sono due caselle, spente di serie:

- **Non mandare via UDP le decodifiche incerte (?)**: le righe con «?» si vedono in NBMODES ma non partono via UDP;
- **Manda via UDP solo i CQ e i messaggi per me**: partono solo CQ (e QRZ) e i messaggi col tuo nominativo; le altre decodifiche restano in NBMODES.

Le righe che una scelta **Nascondi** o una **parola chiave** toglie da Attività di banda partono lo stesso via UDP (dalla 1.19.0): i filtri cambiano solo quello che vedi in NBMODES. Non partono quelle tolte da **Riduci decodifiche false**.

### Errori comuni

- «Non vedo più nessuno»: spesso è **Solo nuovi DXCC o quadrati sulla banda** acceso; con molti paesi lavorati nasconde quasi tutto. Spegnila dal clic destro sul pulsante **Filtri** del blocco di ascolto oppure con la pillola **Solo nuovi DXCC o quadrati sulla banda** della finestra Filtri.
- «Il W&P chiama stazioni che ho già lavorato»: accendi **Ignora › lavorati prima** nella finestra Filtri (oppure spegni **Risp. B4** nella vista JTDX).
- «Ho nascosto le righe dell'evidenziazione nella vista JTDX e non le ritrovo»: togli la spunta a **Nascondi** accanto a Ricercati, oppure usa **☰ › Decodifica › Righe da mostrare › Evidenzia nominativi, locatori, paesi…**.
- «Ho scritto dei paesi nelle righe della vista JTDX per nasconderli, e ora le righe si colorano»: dalla 1.11.0 quelle righe evidenziano. Per nascondere un paese usa la riga **DXCC › nascondi** della finestra Filtri.
- Cercare una riga nascosta: è in ALL.TXT (**File › Storico delle decodifiche (ALL.TXT)…**).

# Fare un QSO

Questo capitolo spiega un QSO completo in FT8 o FT4, dal primo clic alla registrazione nel log. Le basi sono quelle di WSJT-X: chi lo conosce si trova a casa. Qui sono descritte anche le regole che NBMODES aggiunge (quando parte la TX, chi segue l'auto-sequenza, quando il QSO va nel log).

> Il pulsante **W&P**, la tendina **«CQ:»**, l'aggancio (tasto destro su **Abilita TX**) e i Ricercati sono spiegati per esteso nel **[Manuale Wait and Pounce](manual_wp-it.html)**. Qui se ne parla solo dove servono per capire il QSO.

## Prima di cominciare

Controlla queste cose una volta sola:

1. In **File › Impostazioni... › Generale** ci sono il tuo **nominativo** e il tuo **locatore**. Senza nominativo i messaggi non si possono comporre.
2. **Monitor** è acceso e in **Attività di banda** compaiono decodifiche.
3. La casella **Auto Seq** è spuntata: così i messaggi avanzano da soli (Tx1, Tx2, Tx3...).
4. In **Impostazioni › Generale** c'è **Doppio clic sul nominativo: abilita il TX**. Se è spenta, dopo il doppio clic devi premere tu **Abilita TX**.
5. Il **Watchdog TX** (6 minuti di serie) ferma la trasmissione se non tocchi niente per quel tempo. Lascialo acceso.

## Rispondere a un CQ, passo per passo

Esempio: sei **IK0NHT** (JN61) e in 20 m FT8 senti `CQ K1ABC FN42`.

1. Fai **doppio clic** sulla riga `CQ K1ABC FN42` in Attività di banda.
2. NBMODES scrive `K1ABC` in **Nominativo DX** e `FN42` in **Griglia DX**, prepara i messaggi Tx1...Tx6 e sceglie il primo da mandare. Con le impostazioni di serie è il **Tx1**: `K1ABC IK0NHT JN61`.
3. **Abilita TX** si accende (se la casella del punto 4 qui sopra è accesa). La TX parte all'inizio del prossimo periodo giusto.
4. K1ABC risponde con il rapporto: `IK0NHT K1ABC -12`. L'auto-sequenza passa da sola al **Tx3**: `K1ABC IK0NHT R-09`.
5. K1ABC chiude con `IK0NHT K1ABC RR73`. L'auto-sequenza manda il **Tx5**: `K1ABC IK0NHT 73`.
6. Il QSO va nel log come in WSJT-X (vedi più sotto «Registrare il QSO»).

| Periodo | Chi trasmette | Messaggio | Che cos'è |
|---|---|---|---|
| 1 | K1ABC | `CQ K1ABC FN42` | chiamata generale |
| 2 | tu | `K1ABC IK0NHT JN61` | Tx1: nominativi e locatore |
| 3 | K1ABC | `IK0NHT K1ABC -12` | il suo rapporto per te |
| 4 | tu | `K1ABC IK0NHT R-09` | Tx3: «R» = ricevuto, più il tuo rapporto |
| 5 | K1ABC | `IK0NHT K1ABC RR73` | ricevuto, saluti |
| 6 | tu | `K1ABC IK0NHT 73` | Tx5: saluti finali |

**Invia 73 dopo RR73** (*Accessori › FT8/FT4*, accesa di serie; a video la voce può comparire in inglese, «Send 73 after RR73»). Accesa, dopo l'RR73 del DX parte un 73, come al solito. Spenta (come in MSHV) il QSO si registra all'RR73 e la trasmissione si ferma senza il 73. Vale in FT8, FT4, FT2 e Q65, non nelle attività speciali e non con la Multi Answer.

## Chi risponde al CQ: automatico o a mano

**Auto Seq** manda avanti un QSO già cominciato; chi risponde al tuo CQ lo decide la tendina **«CQ:»**, in ogni modo, anche in Q65. Con **«CQ: nessuno»** (di serie) lo scegli tu con un doppio clic. Con **«CQ: il primo»**, o una delle altre scelte, NBMODES risponde da solo. Se qualcuno ti chiama mentre fai CQ con «CQ: nessuno», dalla 1.19.0 il riquadro rosso te lo dice e resta finché ti chiama: sparisce quando rispondi, cambi la scelta, fermi la TX o non chiama più nessuno. NBMODES non risponde da solo.

## Q65: a QSO finito le caselle si vuotano da sole

Dalla 1.14.0, in Q65, quando il QSO è **nel log** e chiuso, nominativo, locatore e messaggi Tx1-Tx5 si vuotano da soli: subito se ricevi il 73 (dalla 1.16.0 anche col tuo CQ già in aria), altrimenti dopo un periodo di ascolto senza altre sue richieste. Se la stazione ripete **R+rapporto** non ha ricevuto il tuo messaggio finale: resta tutto com'è e lo puoi ripetere. Con la finestra Log QSO ancora aperta si aspetta il tuo OK. Si toglie da **☰ › Automatismi › Svuota nominativo DX e Tx1-Tx5 a fine QSO (Q65)**.

## Q65: restare in CQ dopo un QSO

Dopo un QSO Abilita TX si spegne. Con **☰ › Automatismi › Dopo un QSO torna al CQ da solo (Q65)** (dalla 1.14.0, spenta di serie), se stavi chiamando CQ si riaccende sul CQ: subito se ricevi il 73, altrimenti dopo un periodo di ascolto. **Trasmette da solo: resta alla radio.** Halt TX, il watchdog, un guasto o un cambio di frequenza lo fermano. Se il DX ripete R+rapporto non riparte: decidi tu.

## Togliere il DX: «Pulisci DX»

**Pulisci DX** è la **«×»** dentro la casella del nominativo DX, a destra, uguale in ogni vista (dalla 1.14.0; nella 1.13.0 era un pulsante sopra il locatore). Nella vista JTDX c'è anche fra i comandi. Svuota **nominativo**, **locatore**, **rapporti** e i messaggi **Tx1-Tx5** e si torna al CQ (Tx6; in Hound al Tx1). Non accende mai la trasmissione. Un Tx5 tenuto da te resta, a meno che non nomini la stazione tolta. Il tasto **F4** e il **clic destro su Nominativo DX** fanno lo stesso.

- **Se un QSO era in corso**, Abilita TX si spegne. Un messaggio già in aria finisce, non si taglia a metà. Per fermare subito la trasmissione c'è **Esc**, che pulisce anche il DX.
- **Con la Multi Answer a uno slot** la stazione viene lasciata e si passa alla prossima in coda; se ti richiama rientra come tutte. **Con più slot** i QSO negli slot vanno avanti: il pulsante svuota solo la casella.
- **Non è «Cancella»**, che pulisce la finestra Frequenza RX.

## Chiamare CQ, passo per passo

1. Fai clic sul pulsante del **Tx6** (il messaggio `CQ IK0NHT JN61`).
2. Premi **Abilita TX**. Il CQ parte al prossimo periodo.
3. K1ABC risponde: `IK0NHT K1ABC FN42`. L'auto-sequenza manda il **Tx2** con il rapporto: `K1ABC IK0NHT -10`.
4. K1ABC conferma: `IK0NHT K1ABC R-15`. Parte il **Tx4**: `K1ABC IK0NHT RR73`.
5. **Quando parte il tuo RR73 il QSO va subito nel log**, senza finestra di conferma (vedi «Registrare il QSO»).
6. Se poi K1ABC manda `73`, il QSO non si registra una seconda volta.

Se più stazioni rispondono al tuo CQ nello stesso periodo, la scelta la fa la tendina **«CQ:»** (vedi «Auto-sequenza: le regole in più»).

## Doppio clic: si parte dal Tx1 o dal rapporto?

Il doppio clic su una decodifica prepara il QSO. Puoi scegliere come partire:

- **dal Tx1** (nominativi e locatore): è la scelta di serie;
- **direttamente dal rapporto** (Tx2): si risparmia un periodo.

La scelta fissa si cambia con un **doppio clic sul pulsante del Tx1** (o sul suo pallino), come in WSJT-X, oppure con **☰ › Automatismi › Salta Tx1: i QSO partono dal rapporto**, che c'è in ogni vista. Nella vista JTDX lo stesso comando è la casella **SkipTx1**. Quando Tx1 è saltato si vede: la scritta «Tx1» sul pulsante è barrata, il messaggio ha il bordo tratteggiato e, se è vuoto, dice «saltato». Il fumetto del pulsante dice come è impostato adesso: «Adesso: i QSO iniziano col Tx1 (locatore).» oppure «Adesso: i QSO iniziano col rapporto (Tx2).».

**Tx1 saltato resta saltato** (dalla 1.13.0, come in JTDX): dopo **Esc**, dopo **F4** che svuota il DX, con un DX nuovo, a fine QSO, cambiando banda o modo e al riavvio, finché non lo rimetti tu. Vale anche nella Multi Answer. Dove Tx1 serve per forza (Hound, nominativo composto o non standard, contest EU VHF) si usa lo stesso; finita l'eccezione torna la tua scelta.

**Solo per un QSO.** Fai **clic destro** su una riga di Attività di banda o di Frequenza RX e scegli:

- **Chiama con il locatore (Tx1)**;
- **Chiama col rapporto (Tx2)**.

La scelta vale solo per quella stazione; la preferenza salvata non cambia. Le due voci non compaiono sulle righe indirizzate a te (lì si risponde comunque con Tx3 o Tx4). Sono grigie, con il motivo nel fumetto, in questi casi:

- con il **tuo** nominativo composto o non standard il Tx1 è obbligatorio («Con il tuo nominativo (composto o non standard) il Tx1 è obbligatorio: non si può saltare.»);
- in **Fox/Hound** i messaggi li decide il doppio clic;
- nei **contest** (NA VHF, Field Day, RTTY, WW Digi, ARRL Digi, Q65 Pile-up) si parte dal rapporto; nel contest EU VHF si parte dal Tx1;
- con la **Multi Answer** accesa il doppio clic chiama subito la stazione, o la mette in coda se c'è un QSO avviato (vedi il capitolo Multi Answer).

**Nominativi non standard.** Un nominativo composto (per esempio `PJ4/K1ABC`) o non standard si manda fra `< >`, come fa WSJT-X. Anche un QSO fra **due** nominativi non standard ora va fino in fondo, con la regola di MSHV (per esempio `IZ7NLJ/P` con `IK0NHT/QRP`): prima Tx1 e rapporto non si potevano comporre e il QSO si fermava. Vale fuori dai contest. Restano due limiti del protocollo, uguali in WSJT-X, MSHV e JTDX: un nominativo di più di 11 caratteri, e due nominativi entrambi non standard già di base quando uno dei due ha anche una barra (per esempio `/P`). In questi casi il QSO si ferma al rapporto.

## Quando parte la trasmissione

**In FT8 il tuo clic fa partire la TX subito**, a qualunque secondo, se è il tuo periodo di trasmissione: doppio clic su una stazione, un messaggio (Tx1–Tx6) o **Abilita TX**. Oltre i 4,5 s la barra di stato scrive «TX partita tardi, a … s dall'inizio del periodo»: fino a circa 5 s di solito si decodifica ancora, dopo no. Quel giro **non conta come trasmesso**: il messaggio intero si ripete al periodo dopo, e un RR73 o un 73 partito così tardi non mette il QSO nel log. La TX finisce sempre alla fine del periodo. Se ormai non resta tempo (oltre 11 s circa) la barra di stato dice che si parte al prossimo periodo di TX.

Le partenze **automatiche** (sequenza, Multi Answer, Caccia) e l'FT4 **non partono se è troppo tardi**: un messaggio tagliato all'inizio non si decodifica più. I limiti sono:

| Modo | La TX parte solo entro |
|---|---|
| FT8, partenza automatica | 4,5 s dall'inizio del periodo |
| FT4, sempre | 1,8 s dall'inizio del periodo |

Oltre questi limiti nella barra di stato compare «TX non avviata: a … s dall'inizio del periodo si taglierebbe l'inizio del messaggio; parte al prossimo periodo di TX». Non devi fare niente: il messaggio parte al giro dopo.

**Cambiare stazione o messaggio mentre stai già trasmettendo.** In FT8 e FT4 la tua scelta va in aria **subito**, a qualunque secondo del periodo: doppio clic su un'altra stazione oppure un altro messaggio (Tx1–Tx6). Lo vedi in tre punti: la barra di stato scrive «TX cambiata in corsa: ora va in aria «…»», la casella gialla mostra il messaggio nuovo e una riga gialla compare in Frequenza RX.

C'è un limite che nessun programma può togliere: i simboli già trasmessi portavano il messaggio vecchio. Se cambi nei primi 5 secondi circa la stazione che hai scelto di solito decodifica il messaggio nuovo; se cambi tardi (in FT8 più o meno da metà periodo) per quel giro non decodifica né il vecchio né il nuovo. In quel caso la barra di stato aggiunge «troppo tardi … il messaggio intero parte al prossimo periodo di TX»: non devi fare niente.

- Un **RR73** o un **73** messo in aria a periodo iniziato va nel log alla **fine del periodo di TX**.
- Se il messaggio si interrompe (premi **Ferma TX** o passi a un'altra stazione) conta la conferma del corrispondente. Se ti ha già mandato RR73, RRR o 73, il QSO è completo e si registra lo stesso, coi suoi dati. Se non ti ha ancora confermato, il tuo RR73 interrotto non si registra; se la conferma arriva nei 10 minuti dopo, si registra in quel momento.
- Se lo metti in aria troppo tardi per essere decodificato, il messaggio intero parte al periodo dopo e il QSO si registra allora.
- Se il corrispondente ha già chiuso con RR73 e il tuo 73 deve ancora partire, il QSO non si perde: se intanto scegli un'altra stazione si registra lo stesso, con la banda e il modo del QSO anche se li hai già cambiati. Lo stesso se chiudi NBMODES, scegli il CQ, cancelli il DX call o passano due minuti senza che il 73 parta; l'ora di fine è quella della sua conferma. Se subito dopo premi **Log QSO** per lo stesso QSO, NBMODES ti avvisa che è già nel log; premendo di nuovo lo registra lo stesso. La **Multi Answer** a uno slot manda prima il tuo 73 e poi passa al prossimo della coda.
- La scelta di una stazione in JTAlert o GridTracker vale come il doppio clic in NBMODES: nel tuo periodo di TX parte subito.
- Un RR73 partito a **inizio** periodo è già nel log (vedi «Registrare il QSO»): se passi a un'altra stazione prima che finisca, controlla se il corrispondente l'ha ricevuto.
- Con lo split («Rig» o «Fake It») la radio non cambia dial a metà trasmissione. Se la stazione nuova è troppo lontana in frequenza, per quel periodo resti sulla frequenza di prima e dal periodo dopo sei su quella giusta.
- Con la **Multi Answer**, se è in aria il CQ e non hai QSO in corso, il doppio clic risponde già in quella TX. Se stai chiamando uno che non ha mai risposto, passa subito alla stazione cliccata. Con un QSO già avviato la stazione va in coda.

**Messaggio cambiato da solo.** La fase tardiva (*Decodifica › Fase tardiva FT8/FT4*, accesa di serie) decodifica di nuovo l'audio durante il periodo dopo. A volte trova la risposta del DX quando la tua TX è già partita. NBMODES cambia da solo il messaggio in aria (per esempio dal rapporto all'RR73) solo se si decodifica ancora. Se è troppo tardi, nella barra di stato compare «Messaggio TX non cambiato: … parte al prossimo periodo di TX» e il messaggio nuovo va al giro dopo.

## Auto-sequenza: le regole in più

L'auto-sequenza funziona come in WSJT-X. NBMODES aggiunge queste regole.

**Segue chi risponde (W2, come JTDX).** Stai chiamando K1ABC, che non risponde. Intanto risponde **W9XYZ**, che avevi chiamato poco prima (al massimo 8 periodi fa: 2 minuti in FT8). L'auto-sequenza **lascia K1ABC e segue W9XYZ**, così il QSO con lui non va perso. Nel registro dettagliato compare una riga `W2 auto-sequenza: K1ABC non risponde, risponde W9XYZ che avevo chiamato prima: lo seguo`.

- Serve **Abilita TX** acceso, e solo mentre aspetti la risposta al Tx1 o al rapporto.
- L'interruttore è nelle **Opzioni Multi Answer…**: **L'auto-sequenza segue chi risponde dopo un cambio di chiamata (come JTDX)**, accesa di serie. Vale anche con la Multi Answer spenta.
- Non vale in Q65 e non con la Multi Answer a più slot.

**Ripetizioni senza risposta.** In *Impostazioni › Generale*, **Ripetizioni senza risposta** (4 di serie, 0 = mai): dopo tante trasmissioni dello stesso messaggio senza risposta l'auto-sequenza si ferma; con **poi CQ** spuntato torna al CQ. Con la Multi Answer vale solo per le stazioni che clicchi tu; non vale con Fox/Hound e contest. Dettagli nel capitolo Impostazioni.

**Più risposte al tuo CQ: «CQ: DXCC+Dist».** Nella tendina **«CQ:»** la voce **CQ: DXCC+Dist** sceglie, fra chi risponde al tuo CQ nello stesso periodo:

1. prima un **DXCC nuovo**;
2. poi un **DXCC nuovo su questa banda**;
3. poi un **nominativo non ancora lavorato su questa banda**;
4. a parità, la stazione **più lontana**.

Esempio: al tuo CQ rispondono G4ABC (già lavorato in 20 m, 1400 km circa) e W9XYZ (DXCC nuovo sulla banda). Con «CQ: DXCC+Dist» rispondi a W9XYZ. Con la Multi Answer accesa questa voce vale come **CQ: il primo** (decide la Multi Answer). Le altre voci della tendina («CQ: nessuno», «CQ: il primo», «CQ: distanza massima», «CQ: dB massimi», «CQ: dB minimi») sono spiegate nel manuale W&P.

## Registrare il QSO

**Il tuo RR73 registra subito.** Quando parte il tuo **RR73** (di solito quando sei tu a fare CQ), il QSO va nel log **subito**, senza aspettare il 73 dell'altro e **senza la finestra di conferma**, come fa il Fox. Succede anche con **Avvisami di registrare il QSO** e **Registra automaticamente** spenti (*Impostazioni › Segnalazione*). Nel registro dettagliato: `Parte il mio RR73 a K1ABC: QSO nel log senza finestra di conferma`.

**Quando mandi 73 o RRR** (di solito quando sei tu a rispondere a un CQ) resta tutto come in WSJT-X: con **Avvisami di registrare il QSO** si apre la finestra **Log QSO** da confermare; con **Registra automaticamente** (e **Solo in Contest** spento) si registra da solo. **Con tutte e due spente il QSO non va nel log**: premi tu **Log QSO**.

Fox, Hound e NCCC Sprint registrano come prima.

**Il messaggio nella barra (1.11.0).** Dopo ogni registrazione, anche col Log automatico e col pulsante Log QSO, la barra
di stato scrive «QSO con K1ABC registrato (20m FT8)». Così sai che il QSO è nel log e non premi Log QSO una seconda
volta. Se una finestra Log QSO è già aperta in attesa, il pulsante **Log QSO** la porta davanti invece di restare muto,
e la finestra del log, se è aperta, si aggiorna dopo ogni QSO.

**Frequenza RX e TX (1.11.0, idee di PA1HD per il QO-100).** La frequenza di ricezione del log (FREQ_RX) si calcola con
l'audio del cursore RX: giusta anche col QO-100, coi satelliti e con lo split. Nella finestra **Log QSO**, sotto
«Frequenza RX», c'è il campo **Frequenza TX** in sola lettura (in MHz con 6 decimali): è la frequenza di trasmissione
che va nel log (la salita, per i satelliti).

**Niente doppioni.** Lo stesso nominativo, sulla stessa banda e nello stesso modo, si registra in automatico **una volta sola in 10 minuti**. Nel registro dettagliato: `LOG QSO K1ABC 20m FT8 gia' registrato da meno di 10 minuti: niente seconda registrazione automatica`. Il pulsante **Log QSO** registra sempre: se vuoi davvero un secondo QSO, premilo tu.

## Ricercati e DXpedition

**Accessori › FT8/FT4 › Elenchi Ricercati (W&P) e DXpedition…** apre la finestra «Ricercati e DXpedition». Una voce per riga:

- un nominativo (`K1ABC`);
- un prefisso con l'asterisco (`3Y*`);
- un'entità DXCC fra virgolette (`"Bouvet"`);
- un locatore di 4 caratteri (`JN70`).

Le righe che corrispondono prendono il colore **Ricercato** o **DXpedition** (*Impostazioni › Registro e LoTW › Evidenziazione Decodifica*). Dalla 1.17.0 le righe dei **Ricercati** sono anche in **grassetto**, qualunque sia il messaggio (chiesto da IK4ICZ); restano normali se spegni il colore «Ricercato» o se la decodifica è dubbia. Nella stessa finestra:

- **Togli una voce dai Ricercati quando il suo QSO viene registrato nel log** (accesa di serie): un ricercato lavorato si toglie da solo; i prefissi con `*` restano. La barra di stato dice «Tolto dai Ricercati: …».
- **Chiama da solo un Ricercato quando fa CQ** (spenta di serie): NBMODES risponde da solo al CQ di un ricercato, come l'autocall di JTDX. Solo in FT8/FT4, solo con **Abilita TX** già acceso (non lo accende mai), senza QSO in corso, con Caccia W&P+ e Multi Answer spente. Se non risponde lo lascia e non lo richiama per 10 minuti. Le regole complete sono nel manuale W&P.
- **Mostra i Ricercati anche nella finestra Frequenza Rx (solo a video)** (dalla 1.17.0, spenta di serie): la riga di un ricercato resta in Attività di banda e compare anche in Frequenza RX, su qualunque frequenza sia, comprese le righe tardive «(L)». Se ci andava già per conto suo non si ripete. Non cambia nominativo DX, frequenze, sequenza automatica, Multi Answer, log e spot. Non si copiano le righe nascoste dai filtri, quelle dubbie in grigio e, con W&P armato o in Fox, nessuna.
- **DXpedition attive oggi (calendario NG3K, DXCAL)**: **Aggiungile all'elenco DXpedition**, **Scarica il calendario una volta al giorno (circa 12 KB)** e **Aggiorna ora**. Spente di serie.

## Hound automatico e SuperFox

**☰ › Automatismi › DXpedition (Fox/Hound) › Hound automatico quando si sente un Fox** (acceso di serie).

**Il menu DXpedition (dalla 1.11.0).** In tutte le viste c'è il sottomenu **DXpedition (Fox/Hound)**, in **☰ ›
Automatismi** e in **☰ › Decodifica › Modo**, con una sola scelta segnata: **Spento (FT8 normale)**, **Hound**,
**SuperHound**, **Fox**, **SuperFox**. Sotto ci sono **Hound automatico quando si sente un Fox** e **Riconosci il SuperFox
anche in FT8 normale**. Un pulsante in alto mostra lo stato ed è rosso quando Fox o Hound sono accesi: nelle viste
normale e JTDX si vede sempre, nelle viste compatta e MSHV solo quando sono accesi.

**I pulsanti H e SH (dalla 1.17.0).** **H** è Hound, **SH** è SuperHound: si vedono sempre, senza aprire menu. Un clic
accende (il pulsante si colora), un altro clic spegne. Sono la stessa scelta del menu DXpedition: valgono le stesse regole
e lo stato resta cambiando vista. Il tasto destro accende o spegne il SuperFox (da H a SH e viceversa). Fuori dall'FT8
restano in vista, spenti: un clic porta in FT8. Durante la trasmissione sono grigi. Dove si trovano:

- vista normale: nella barra blu, accanto al pulsante **Fox/Hound**, che nelle finestre strette si accorcia in **Fox**;
- viste compatta, 1024 e MSHV: a destra della barra dei secondi, sotto la fascia in alto;
- vista JTDX: fra i comandi, dove prima c'era il solo **H**.

- Ogni cambio spegne **Abilita TX**; durante la trasmissione non si cambia.
- Se c'è un QSO in corso, e prima di accendere Fox o SuperFox, il programma chiede conferma.
- **Spento (FT8 normale)** riporta all'FT8 normale.
- **Uscendo dall'FT8** (per esempio passando a FT4 o MSK144) Fox, SuperFox, Hound e SuperHound si spengono da soli, la
  coda del Fox si svuota e Abilita TX si spegne. La barra di stato lo dice.
- Col Fox o col SuperFox la Multi Answer si spegne (vedi il capitolo «Multi Answer»).

**L'avviso sulla frequenza di chiamata (dalla 1.18.0).** In FT8, accendere Hound o SuperHound non sposta la radio. Se resta sulla
normale frequenza di chiamata FT8 della banda (per esempio 14.074 MHz, a meno di 3 kHz), compare un messaggio: le DXpedition
in modo Fox/Hound lavorano di solito su altre frequenze. Compare anche quando ci arrivi con l'Hound già acceso, a radio
ferma. Da solo non cambia niente. I pulsanti:

- **OK**: lo chiude e tutto resta com'è;
- **Spegni Hound** (o **Spegni SuperHound**): come la voce **Spento** del menu;
- **Vai a … MHz**: porta la radio sulla frequenza per DXpedition della banda (3.567, 7.056, 10.131, 14.090, 18.095, 21.091,
  24.911 o 28.091 MHz). Nelle altre bande il pulsante non c'è. Se la DXpedition ne ha annunciata un'altra, vale la sua;
- **Non avvisare più**: l'avviso non torna. Si riaccende con **Avvisa se l'Hound è sulla frequenza di chiamata FT8**, nel menu
  **DXpedition (Fox/Hound)** o in **Impostazioni › Avanzate › Attività operativa speciale**.

Compare una volta sola, finché non spegni l'Hound o non cambi frequenza; se lo fai, si chiude da solo. Durante la trasmissione
aspetta la fine, e non si apre sopra **Halt TX**. Non compare quando l'Hound si accende perché un Fox si sente proprio lì:
con l'Hound automatico, o col doppio clic su una riga «SuperFox».

**A cosa serve.** In FT8 normale, quando si decodifica il **Fox** di una DXpedition (i messaggi composti con «RR73;» in due periodi diversi), NBMODES passa da solo in **Hound**:

1. la frequenza della radio **non cambia**;
2. la frequenza Rx va sul Fox;
3. il TX **resta spento**: per chiamare il Fox fai **doppio clic** sulla sua riga. La barra di stato dice «Si sente il Fox …: modo Hound automatico. Il TX resta spento: doppio clic sul Fox per chiamarlo.»

**La coda del Fox.** Finché sei in Hound compare una stima della **coda del Fox**: chi lo chiama nell'ultimo minuto, il tuo posto (da quando hai cominciato a chiamare), i QSO al minuto degli ultimi 5 minuti e l'attesa. Il Fox non manda la sua coda vera: è solo una stima dalle decodifiche. La scritta sta nel riquadro **Code e liste**; nella vista compatta in una riga sotto l'orologio; nella vista JTDX nella barra di stato.

**Il ritorno.** NBMODES torna da solo all'FT8 normale, con le frequenze Tx/Rx di prima, quando:

- il Fox ti manda RR73 («QSO col Fox … completato: ritorno all'FT8 normale.»);
- il Fox non si sente per 5 minuti («Il Fox … non si sente più: ritorno all'FT8 normale.»).

**Quando non parte.** Non passa in Hound se stai lavorando un'altra stazione o hai il TX acceso. Se togli l'Hound a mano, non ci riprova per 30 minuti. Senza il tuo nominativo nelle Impostazioni non parte.

**SuperFox.** **☰ › Automatismi › DXpedition (Fox/Hound) › Riconosci il SuperFox anche in FT8 normale**: nei periodi pari prova anche il decoder SuperFox. Le righe compaiono in Attività di banda marcate «SuperFox» e non si rispondono mai in FT8. Un doppio clic su una di queste righe passa in Hound SuperFox; oppure lo fa l'Hound automatico.

> **PC vecchi.** La prova SuperFox costa una decodifica in più ogni 30 secondi. Per questo è accesa di serie solo sui PC con almeno 4 processori logici (per esempio 4 nuclei, oppure 2 nuclei con Hyper-Threading); con meno è spenta. Su un PC con 2 nuclei accendila solo se aspetti un SuperFox.

## Errori comuni nei QSO

- **La TX non parte dopo il doppio clic.** Guarda la barra di stato: se dice «TX non avviata», eri oltre gli 11 s circa (FT8) o 1,8 s (FT4); parte al periodo dopo. Dalla 1.13, dopo un doppio clic arrivato troppo tardi, **Abilita TX** mostra «TX tra … s»: la chiamata è già prenotata, e un secondo doppio clic sulla stessa riga non cambia niente. Se non dice niente, controlla **Doppio clic sul nominativo: abilita il TX**.
- **Le voci Tx1/Tx2 del clic destro sono grigie.** Leggi il fumetto: nominativo non standard, Fox/Hound, contest o Multi Answer accesa.
- **Il QSO non è nel log.** Se hai mandato 73 (non RR73) con **Avvisami di registrare il QSO** e **Registra automaticamente** spenti, il QSO non si registra: premi **Log QSO**.
- **Un secondo QSO con la stessa stazione non si registra.** È la protezione dei 10 minuti: usa **Log QSO**.
- **L'auto-sequenza è passata a un'altra stazione.** È la regola W2: guarda le righe `W2` nel registro dettagliato. Se non la vuoi, spegnila nelle Opzioni Multi Answer.

## Consigli per PC vecchi

- Sui PC lenti la decodifica finisce più tardi. Fai il doppio clic appena compare la riga: in FT8 la TX parte subito, ma oltre circa 5 s quel giro difficilmente si decodifica e vale quello dopo.
- La fase tardiva si salta da sola quando il PC non ha tempo libero: non devi spegnerla a mano.
- Tieni acceso il **Watchdog TX**: con un PC che si blocca è la tua sicurezza.

# Multi Answer

## A cosa serve e quando usarla

La **Multi Answer** (protocollo «Multi Answer Auto Seq» di MSHV, di LZ2HV) serve quando **molte stazioni rispondono al tuo CQ**: per esempio quando attivi un locatore raro o fai un piccolo pile-up. Invece di rispondere a uno e perdere gli altri, NBMODES li mette **in coda** e li lavora uno dopo l'altro, **senza CQ in mezzo**.

Ci sono due modi di lavorare:

- **un solo slot (in fila)**: un QSO alla volta; finito uno, si risponde al primo della coda. Va in FT8, in FT4 e nel Q65 Pile-up;
- **più slot simultanei** (**FT8** e, dalla 1.19.0, **FT4** con la sua casella): fino a 5 QSO nello stesso periodo, ognuno sulla sua frequenza audio, come il Fox di WSJT-X. L'idea è uguale a quella di **Hristo, LZ2HV** in MSHV.
  Se porti gli slot a uno con dei QSO aperti (dalla 1.19.0), chi ti ha già confermato riceve prima il suo RR73, uno per trasmissione; gli altri tornano in coda.

Usala quando fai CQ. Per chiamare tu le stazioni (W&P) usa invece la **Caccia W&P+**: le due funzioni non stanno accese insieme.

## Dove si trova

- **☰ › Automatismi › Multi Answer**: accende e spegne. Dalla 1.19.0 NBMODES parte **sempre con la Multi Answer spenta**, anche dopo un aggiornamento o un cambio di configurazione: la accendi tu. Le sue opzioni restano salvate, e cambiando vista resta com'è.
- **☰ › Automatismi › Opzioni Multi Answer…**: le opzioni.
- Le stesse voci sono anche in **☰ › Accessori › FT8/FT4**. Nella vista compatta c'è anche una scheda **Multi Answer** con il suo interruttore.
- **Col Fox o col SuperFox la Multi Answer si spegne da sola** (dalla 1.11.0) e non si può riaccendere: il messaggio dice «La Multi Answer non funziona col Fox o col SuperFox: si riaccende con l'FT8 normale.». Tornando all'FT8 normale o in Hound si riaccende, con Abilita TX spento.
- Nella vista normale, a Multi Answer accesa, il riquadro **Code e liste** mostra lo stato, gli slot e la coda, con il pulsante **⚙** (Opzioni Multi Answer).

## Accenderla e partire, passo per passo

Esempio: sei **IK0NHT** in 20 m FT8 e vuoi lavorare chi ti risponde.

1. Apri **☰ › Automatismi › Opzioni Multi Answer…** e controlla **Slot TX al massimo** (1 di serie). Per cominciare lascia 1.
2. Accendi **☰ › Automatismi › Multi Answer**. Se era accesa la Caccia W&P+, si spegne.
3. Seleziona il **Tx6** (CQ) e premi **Abilita TX**.
4. Chi ti risponde entra in coda. Alla fine di ogni decodifica la Multi Answer risponde al primo della coda.
5. Finito un QSO (RR73 in aria), passa al prossimo. Se la coda è vuota torna al CQ **con la TX accesa**: il riquadro lo dice («Coda vuota: dopo l'RR73 segue il CQ (Halt per fermare)»).
6. Per smettere premi **Ferma TX** oppure spegni la Multi Answer dal menu.

## Cosa si vede sullo schermo

**La riga di stato** (riquadro Code e liste), per esempio:

- con uno slot: «**Multi Answer attivo** · in coda **3** · QSO in questa sessione 12 · 1 slot (limiti di LZ2HV, FT8 Activity o 1 scelto)»;
- con più slot: «**Multi Answer attivo** · 2 slot su 3 in uso · in coda **4** · QSO in questa sessione 27 · potenza per slot -6.0 dB».

**L'elenco**: in alto la stazione in QSO (▶), sotto la coda. Ogni riga della coda ha posizione, nominativo, dB, Hz, km e la novità (`nuovo DXCC`, `nuovo DXCC sulla banda`, `nuovo quadrato`, `non confermato su LoTW`). Esempio con uno slot:

```
▶ IZ7NLJ  slot 1 · prova 2/4
 1 K1ABC      -11 1210  7000 km
 2 W9XYZ      -15  640  7900 km nuovo DXCC sulla banda
 3 G4ABC       -3 1830  1400 km
```

(i km sono indicativi). Con più slot ogni slot ha la sua riga: `▶ slot 1 K1ABC      rapporto · prova 1/4`, `▶ slot 2 W9XYZ      RR73 · prova 1/4`.

**Le tacche sul waterfall**: ogni slot ha una tacca col colore del passo del QSO:

| Colore | Significa |
|---|---|
| blu | si manda il rapporto |
| verde | si manda RR73/73 |
| arancio | nessuna risposta, seconda prova o oltre |
| grigio | attesa di un periodo |
| grigio tratteggiato | stazione in coda (le prime 6) |

Passando col mouse su una tacca leggi il passo, le prove e l'ultimo messaggio mandato.

## La coda: chi entra e in che ordine

**Chi entra.** Entra in coda chi ti chiama con locatore o rapporto. **Non** entrano:

- chi ha già lavorato con te sulla banda, se è accesa **Salta chi è già lavorato sulla banda** (accesa di serie);
- chi manda RR73, 73 o RRR (sta chiudendo un QSO);
- un nominativo ancora sconosciuto `<...>`; entra quando arriva il nominativo vero;
- chi hai tolto tu (Ctrl+clic, «Togli dalla coda», «Chiudi lo slot»): finché la Multi Answer resta accesa non rientra, anche se ti richiama. Un tuo doppio clic su di lui lo riammette.

Con la Multi Answer accesa si accettano anche le decodifiche incerte, se sono indirizzate esattamente al tuo nominativo.

Chi non ti chiama più da **16 periodi** (4 minuti in FT8, al massimo 30 minuti) esce dalla coda.

**In che ordine.** La coda è divisa in quattro gruppi, sempre in quest'ordine:

1. le stazioni che hai promosso con **«Rispondi subito»**;
2. chi è **a metà QSO** (ti ha già mandato R+rapporto o RRR: gli manca solo il tuo RR73);
3. le stazioni che hai **cliccato tu**;
4. tutti gli altri, secondo **Ordine della coda** nelle opzioni.

Le tre scelte di **Ordine della coda**:

| Scelta | Chi va prima |
|---|---|
| **novità, poi il più lontano** (di serie) | DXCC nuovo, poi DXCC nuovo sulla banda, poi quadrato nuovo; a parità il più lontano |
| **il più forte** | il segnale più alto (le novità non contano) |
| **ordine di arrivo** | chi chiama da più tempo |

Altre spinte, tutte dentro lo stesso gruppo:

- **Prima i DXCC non confermati su LoTW** (spenta di serie): un DXCC mai confermato passa avanti. Le conferme si leggono dal log o dal rapporto LoTW; se il log non ne ha, non cambia niente.
- **A parità di punteggio: prima la tratta più aperta adesso** (accesa): solo spareggio, da ora UTC, banda, distanza e giorno/notte ai due capi. Non con «ordine di arrivo».
- **Nella coda, un piccolo bonus a chi sta salendo e un malus a chi sta calando** (accesa): dagli ultimi 4 passaggi, +3 dB o più sale, −3 dB o meno cala. Non con «ordine di arrivo».

### Esempio di coda

Fai CQ con un solo slot. In questo periodo ti chiamano:

| Stazione | Messaggio ricevuto | Novità |
|---|---|---|
| G4ABC | `IK0NHT G4ABC IO91` | nessuna |
| W9XYZ | `IK0NHT W9XYZ EN37` | DXCC nuovo sulla banda |
| K1ABC | `IK0NHT K1ABC R-11` | QSO a metà (l'avevi già cominciato) |
| IZ7NLJ | `IK0NHT IZ7NLJ JN81` | nessuna, ma tu fai «Rispondi subito» |

Con «novità, poi il più lontano» l'ordine è:

1. **IZ7NLJ** (rispondi subito);
2. **K1ABC** (a metà QSO: riceve subito il suo RR73);
3. **W9XYZ** (DXCC nuovo sulla banda);
4. **G4ABC**.

## Comandi sulla coda e sugli slot

| Dove | Azione | Effetto |
|---|---|---|
| Attività di banda | doppio clic su una riga | la stazione si chiama subito, o va in coda se c'è un QSO già avviato; se non ti stava chiamando (per esempio un CQ), il QSO parte dal **Tx1**, o dal rapporto se Tx1 è saltato |
| Attività di banda, con la TX ferma | doppio clic | vale come **Abilita TX** e azzera il watchdog |
| elenco Multi Answer / coda della vista compatta | doppio clic su una riga della coda | **rispondi subito** |
| elenco / coda | **Ctrl+clic** | la toglie dalla coda |
| tacca o riga della coda | tasto destro | **Rispondi subito a …**, **Togli dalla coda** |
| tacca o riga di uno slot | tasto destro | **Chiudi lo slot di …**, **Ripeti (le prove ripartono)**, **Rimetti in coda** |

Con un solo slot, «Rispondi subito» risponde subito a quella stazione. Con più slot la stazione va **in cima alla coda** e prende il primo slot libero.

**Quando clicchi tu** (dalla 1.13). Con la TX ferma la prima trasmissione va alla stazione cliccata, mai al CQ. Se la Multi Answer sta chiamando una stazione che non ha mai risposto, passa subito a quella cliccata; l'altra torna in coda se ti stava chiamando. Con più slot tutti occupati si libera quello di chi non ha mai risposto. Un QSO già avviato si finisce prima. Alla stazione cliccata si applicano le **Ripetizioni senza risposta** di *Impostazioni › Generale* (0 = mai): finite quelle la TX si ferma, oppure torna al CQ con **poi CQ** acceso. Se però aspetta un'altra stazione cliccata, o un QSO a metà, prima si serve quella; chi ti chiama e basta resta in coda. In Q65, nei contest e con *Auto Seq* spento restano le prove della Multi Answer.

**Chi non risponde mai** (dalla 1.11.0). Chi preso dalla coda non risponde mai viene lasciato dopo **3 chiamate**; chi ha già risposto segue **Prove per slot prima di lasciarlo**. Se richiama, torna in coda.

Con la Multi Answer il doppio clic mette in coda anche chi hai già lavorato: la regola «Salta chi è già lavorato» vale solo per chi ti chiama da solo.

**Prove.** **Prove per slot prima di lasciarlo** (4 di serie, da 1 a 20): dopo tante trasmissioni senza risposta la stazione si lascia e non si riprende per 10 minuti. Se però risponde di nuovo, si riprende.

**QSO cominciati a mano.** Se un QSO è partito dall'auto-sequenza normale e il DX ti ha già risposto, la Multi Answer lo prende in carico e lo conta.

## Uno slot o più slot

**Uno slot (in fila).** È il modo più sicuro: tutta la potenza va a una stazione. Dopo l'RR73 la Multi Answer aspetta la fine del periodo, poi risponde al prossimo.

**Più slot simultanei**. In FT4 (dalla 1.19.0) serve anche la casella **Più slot TX anche in FT4**, spenta di serie: stessi limiti, segnali a **100 Hz** l'uno dall'altro e niente SMSG. Con **Slot TX al massimo** da 2 a 5:

- ogni messaggio va sulla sua frequenza audio, **60 Hz** sopra il precedente (il primo sulla tua frequenza Tx, il secondo a +60 Hz e così via); con l'SMSG due slot stanno in un messaggio solo;
- i segnali sono sommati in un'onda sola, come il Fox: **la potenza si divide** fra gli slot. La riga di stato la mostra: 2 slot −6,0 dB per slot, 3 slot −9,5 dB, 4 slot −12,0 dB, 5 slot −14,0 dB;
- con **Messaggio composto SMSG (RR73 + rapporto, come il Fox)** (acceso di serie) a due stazioni si risponde in un messaggio solo: `K1ABC RR73; W9XYZ <IK0NHT> -10`. L'SMSG porta solo nominativi standard e rapporti pari; un nominativo non standard va da solo;
- con **CQ in uno slot libero (come MSHV)** (spento di serie), se ci sono meno QSO che slot uno slot libero chiama CQ;
- **l'ultimo messaggio** è `RR73` (Tx4) a chi ti manda `R-12`, che aspetta la tua conferma, e `73` (Tx5) a chi ha già chiuso lui con `RR73` o `73` (dalla 1.18). Il 73 parte da solo, mai dentro un SMSG, che porta soltanto l'RR73;
- **il QSO si registra quando parte il suo RR73 (o il 73)**, come nel Fox. Si apre la finestra **Log QSO**, salvo che sia acceso **Registra automaticamente** con **Solo in Contest** spento (*Impostazioni › Segnalazione*).

### Esempio con tre slot

Sei in FT8, lontano dalle frequenze standard (oppure con lo sblocco), con 3 slot e SMSG acceso, frequenza Tx 1200 Hz. I tre slot sono occupati da K1ABC, W9XYZ e G4ABC; grazie all'SMSG bastano due messaggi, che trasmetti insieme nello stesso periodo (ogni messaggio va 60 Hz sopra il precedente):

| Messaggio | Audio | Testo |
|---|---|---|
| 1 | 1200 Hz | `K1ABC RR73; W9XYZ <IK0NHT> -10` (chiude K1ABC e dà il rapporto a W9XYZ) |
| 2 | 1260 Hz | `G4ABC IK0NHT -07` |

K1ABC è già nel log. Nel periodo dopo, se W9XYZ manda `R-12`, riceve il suo RR73 e il primo della coda prende lo slot libero.

## Le opzioni

**Accessori › FT8/FT4 › Opzioni Multi Answer…** (o ⚙ nel riquadro Code e liste):

| Opzione | Di serie | Che cosa fa |
|---|---|---|
| **Slot TX al massimo** (1-5) | 1 | quanti QSO insieme; più di 1 solo in FT8 e con i limiti qui sotto |
| **Messaggio composto SMSG (RR73 + rapporto, come il Fox)** | acceso | RR73 a uno e rapporto a un altro nello stesso messaggio |
| **CQ in uno slot libero (come MSHV)** | spento | uno slot libero chiama CQ |
| **Protocollo** (standard / non standard) | standard | nella 1.10.0 questa scelta non cambia il comportamento |
| **Ordine della coda** | novità, poi il più lontano | vedi sopra |
| **A parità di punteggio: prima la tratta più aperta adesso** | acceso | spareggio |
| **Nella coda, un piccolo bonus a chi sta salendo…** | acceso | andamento dell'SNR |
| **Prove per slot prima di lasciarlo** (1-20) | 4 | trasmissioni senza risposta prima di passare oltre |
| **Salta chi è già lavorato sulla banda** | acceso | i già lavorati non entrano da soli in coda |
| **Prima i DXCC non confermati su LoTW** | spento | spinta in coda, mai una TX in più |
| **Sblocca gli slot TX (MSHV-IC8TEM)** | spento | toglie i limiti di LZ2HV |
| **L'auto-sequenza segue chi risponde dopo un cambio di chiamata (come JTDX)** | acceso | la regola W2 |
| **Registra in automatico i QSO della Multi Answer, senza la finestra Log QSO** | spento | ogni QSO va nel log quando finisce (RR73/73), anche con «Avvisami di registrare il QSO» acceso; il pulsante Log QSO premuto da te apre ancora la finestra |
| **Log della Multi Answer** (unito / in un file ADIF a parte) | unito | vedi sotto |

**Log unito o diviso.** *Unito*: i QSO della Multi Answer vanno nel log di sempre, in UDP e nei log in rete, come gli
altri. *Diviso*: vanno solo in un file ADIF loro, uno per sessione della Multi Answer (dall'accensione allo
spegnimento), nella cartella **MultiAnswer** accanto al log (per esempio `multianswer_20261222_192715Z.adi`, ora UTC del
primo QSO). Vale per FT8, FT4 e Q65 Pile-up, dove la Multi Answer lavora: negli altri modi, anche se resta accesa, i QSO
vanno nel log di sempre. Quelli divisi non vanno nel log di sempre, né in UDP, N1MM, Club Log, QRZ, Cloudlog o eQSL; contano lo stesso come
lavorati, anche dopo un riavvio e per le scelte «lavorate oggi». L'estratto ADIF della FT8 Activity li comprende. Quando
spegni la Multi Answer (o chiudi il programma con la Multi Answer accesa) una
finestra dice quanti QSO ci sono e dov'è il file, col pulsante **Apri cartella**: lo importi tu nel programma di log
quando vuoi. Se il file non si può scrivere, il QSO va nel log di sempre (non si perde). Quando chiudi NBMODES la finestra
esce per ultima, a trasmissione e radio già ferme. Se invece NBMODES lo chiude un altro programma, un aggiornamento, un
cambio di configurazione o lo spegnimento di Windows, nessuna finestra lo trattiene: te lo dice al prossimo avvio.

## Limiti e sblocco

Senza sblocco valgono i limiti di LZ2HV e resta **1 slot**:

- da **50 MHz in su** (VHF e oltre);
- **entro 4 kHz da una frequenza dell'elenco** (*Impostazioni › Frequenze*), cioè nelle sottobande HF di uso comune;
- in **FT4** con la sua casella spenta, e sempre nel **Q65 Pile-up**;
- con **FT8 Activity** accesa (anche niente SMSG).

La casella **Sblocca gli slot TX (MSHV-IC8TEM)** toglie i primi due limiti. **Non** toglie quelli di FT4, Q65 e FT8 Activity. Usala con giudizio: nelle sottobande affollate più segnali insieme disturbano gli altri.

## Fase tardiva e Multi Answer

- Se la fase tardiva trova **entro 3 s** dall'inizio del periodo (3,5 s se il CQ è già in aria; FT4: circa 1,5 s) una stazione che ti chiama, e la coda è vuota, le rispondi **nello stesso periodo**. Nel registro: `MULTI ANSWER K1ABC trovato a 2.2 s dall'inizio del periodo, coda vuota: gli rispondo in questo periodo`.
- Una risposta di uno slot trovata in ritardo (per esempio un R-04) fa passare lo slot all'RR73 al periodo dopo; con più slot, se c'è ancora tempo, l'RR73 entra subito nell'onda in aria (finché si decodifica: in FT8 circa 4-5 s dall'inizio del periodo, mai con un SMSG per quella stazione).
- Le decodifiche lente di periodi già passati vanno **sempre in coda** per il periodo dopo, senza cambiare gli slot.

## Quando la Multi Answer si ferma

La Multi Answer non riaccende mai la TX dopo **Ferma TX**, il **watchdog** o un **errore**. Il riquadro lo scrive in rosso: «TX ferma (Halt, watchdog o errore): premi Abilita TX per ripartire dal CQ». Con più slot, gli slot in corso si lasciano e si riparte dal CQ.

**Dalla 1.18.0 (voce 843, IZ0BTV)** la Multi Answer torna da sola al CQ in tre casi in cui la TX restava spenta senza motivo:

- l'altra stazione comincia un QSO con un altro sulla tua frequenza;
- mandi due RR73 di fila a stazioni diverse (il secondo QSO, prima, non andava nemmeno nel log);
- l'altra stazione ripete il rapporto dopo il tuo RR73, con **Salta chi è già lavorato sulla banda** spento.

Se la TX si spegne lo stesso, il registro dettagliato scrive perché, nella riga `MULTI ANSWER TX SPENTA, causa: …`: Arresta TX, tempo massimo,
audio di ricezione fermo, errore.

Per ripartire premi **Abilita TX**, oppure fai doppio clic su una stazione: vale come presenza alla radio e azzera il watchdog.

Se cambi banda o frequenza (più di 10 kHz) dopo un QSO, la TX non riparte da sola col CQ sulla frequenza nuova.

Se la banda la cambi dalla **manopola della radio** (la radio resta più di un secondo e mezzo su un'altra banda), la
Multi Answer e la Caccia W&P+ si fermano da sole e le code della banda vecchia si svuotano; la barra di stato lo dice. Una
frequenza diversa nella stessa banda non ferma niente.

Se cambi **sottoprofilo** (nominativo), coda e slot si azzerano: così non rispondi col nominativo nuovo a chi chiamava quello vecchio.

Ogni scelta è nel registro dettagliato, nelle righe `MULTI ANSWER` (in coda, rispondo a, lascio, registro, torno al CQ).

## Errori comuni

- **Ho messo 3 slot ma ne usa 1.** Controlla la riga di stato: «1 slot (limiti di LZ2HV, FT8 Activity o 1 scelto)». Sei in FT4, sopra 50 MHz, vicino a una frequenza dell'elenco o con FT8 Activity accesa.
- **Una stazione non entra in coda.** È già lavorata sulla banda, oppure l'hai tolta tu prima. Fai doppio clic sulla sua riga per metterla in coda a mano.
- **Il doppio clic non avvia il QSO.** C'è un QSO già avviato con un'altra stazione: quella cliccata aspetta che finisca. Per non aspettare usa «Rispondi subito».
- **Dopo Ferma TX non riparte più.** È voluto: premi **Abilita TX**.
- **Con più slot si apre una finestra Log QSO per ogni QSO.** Accendi **Registra automaticamente** e spegni **Solo in Contest**.
- **Con più slot i corrispondenti deboli non ti sentono.** La potenza si divide: torna a 1 o 2 slot.

## Consigli per PC vecchi

- Sui PC lenti la decodifica del periodo finisce tardi. La Multi Answer conta una prova solo quando il periodo della risposta è stato davvero decodificato, e lascia uno slot solo all'ultima passata: non perdi stazioni per colpa del PC.
- Con 2 nuclei comincia con **1 slot**: è il modo più semplice da seguire e manda tutta la potenza a una stazione.
- La fase tardiva si salta da sola se il PC non ha tempo: in quel caso non c'è la risposta «nello stesso periodo», ma la coda funziona lo stesso.

# Caccia W&P+

> Tutto il Wait and Pounce (pulsante W&P, «CQ:», aggancio, Ricercati e Caccia W&P+, con la tabella completa delle opzioni) è nel **[Manuale Wait and Pounce](manual_wp-it.html)**. Qui c'è un riassunto per cominciare.

## A cosa serve

La **Caccia W&P+** (idee di WSJT-Z e dei suoi fork, di SQ9FVE e collaboratori, e di F5UKW, riscritte per NBMODES) è il W&P «sempre acceso». Da sola:

- sceglie chi chiamare fra le stazioni che fanno CQ;
- lo chiama e porta avanti il QSO;
- risponde a chi chiama te;
- fa CQ quando non c'è nessuno da chiamare;
- conta i QSO e si ferma ai limiti che hai scelto.

Funziona solo in **FT8 e FT4**. È utile per cacciare DXCC, quadrati o bande nuove mentre sei alla radio.

## Accenderla, passo per passo

1. Premi **⚙** accanto al pulsante **Caccia W&P+** (o *☰ › Automatismi › Opzioni Caccia W&P+…*) e scegli i criteri. Di serie chiama **DXCC nuovi** e **quadrati o bande nuove**, con SNR minimo −18 dB. Dalla 1.17.0 (chiesto da Davide, IZ8ESX) puoi scegliere anche gli **stati USA** e i **quadrati**, mai lavorati o nuovi sulla banda, e scrivere un elenco (`WY, ND` o `JN63, KM71`) per cacciare solo quelli; i dettagli sono nel manuale W&P.
2. Accendi la **Caccia W&P+**: pulsante nella vista normale accanto a **W&P** (pallino verde = accesa), *☰ › Automatismi › Caccia W&P+* in tutte le viste, casella **Ricercati** nella vista JTDX. Se era accesa la Multi Answer, si spegne.
3. Una riga di stato dice il bersaglio, il criterio, i QSO della sessione, l'Auto CQ e l'ascolto.
4. Per mettere una stazione davanti a tutte: **Ctrl+doppio clic** sulla sua riga (coda di priorità, «▶ n» a fine riga). Nella finestra ⚙ un clic sul nominativo lo toglie.

## Un esempio

Sei IK0NHT in 15 m FT8 e hai lasciato i criteri di serie. Nello stesso periodo fanno CQ W9XYZ (DXCC nuovo, −14 dB) e G4ABC (già lavorato in 15 m, −2 dB):

1. la Caccia sceglie **W9XYZ** (DXCC nuovo), lo chiama e fa il QSO;
2. G4ABC non viene chiamato: non porta niente di nuovo;
3. se nessuno fa CQ, con **Auto CQ** fa CQ da sola (10 volte di serie, poi spegne la TX);
4. se K1ABC risponde al tuo CQ, viene subito dopo la coda di priorità.

## Le regole fisse

- Mai due volte la stessa stazione sulla banda (salvo «rispondi a tutti» per chi ti chiama).
- **Pounce**: resta sul bersaglio fino a 8 chiamate senza risposta (3 se spento), poi passa oltre e non lo richiama per 10 minuti.
- Prima chi ti riceve su PSK Reporter (📶), se l'opzione è accesa.
- Non riaccende mai una TX fermata da Ferma TX, watchdog o errore.
- Se stai chiamando tu una stazione scelta da te, non interviene.
- I CQ direzionali non per te li salta.
- **Caccia e Multi Answer non stanno accese insieme**: accenderne una spegne l'altra. Anche **FT8 Activity** spegne la Caccia.
- Ogni scelta è nel registro dettagliato (righe `CACCIA`).

## Errori comuni e PC vecchi

- **Non chiama nessuno.** Con i criteri di serie chiama solo chi porta una novità. Per chiamare anche gli altri accendi **Prima il più lontano**.
- **Si è spenta da sola.** Hai raggiunto **QSO per sessione** (20 di serie) oppure non hai toccato niente per 10 minuti (**Fermati se l'operatore non tocca nulla per**).
- **Sui PC lenti** la Caccia lavora a fine decodifica: se la decodifica arriva oltre 4,5 s nel periodo (FT8), la chiamata parte al periodo dopo. Tieni acceso il **Watchdog TX** e lo stop per inattività: se il PC si blocca, la TX non resta accesa.

# FT8 Activity del mercoledì

## A cosa serve

La **FT8 Activity** è la serata di attività VHF/UHF del mercoledì di **ft8activity.it** (FT8/FT4 su 144 e 432 MHz, modo libero su 1296 MHz). Con un solo comando NBMODES si prepara per la serata:

- conta come «già lavorato» **solo i QSO dall'inizio della serata**: chi hai lavorato la settimana scorsa torna «nuovo». **Il log non viene modificato**;
- la Multi Answer resta a **1 slot e senza SMSG**;
- la Caccia W&P+ si spegne;
- mostra un **tabellone** con QSO, moltiplicatori e punteggio;
- a fine serata ti offre l'**estratto ADIF** da inviare.

## Dove si trova

- **Accessori › FT8/FT4 › FT8 Activity**: accende e spegne.
- **Accessori › FT8/FT4 › Opzioni FT8 Activity…**: giorno, orario e fine automatica.

## Prima volta: giorno e orario

1. Apri **Opzioni FT8 Activity…**.
2. In alto c'è il consiglio: «Consigliato: mercoledì, 17:00–21:00 UTC (la serata FT8 Activity). Sono permessi anche altri giorni e orari.»
3. Scegli **Giorno**, **Inizio (UTC)** e **Fine (UTC)**. Di serie sono mercoledì, 17:00 e 21:00. Il pulsante **Consigliato: mercoledì 17:00–21:00 UTC** rimette questi valori. Gli orari sono **sempre in UTC**, non nell'ora di casa.
4. Se vuoi che si spenga da sola a fine serata, spunta **Ferma FT8 Activity da sola a fine orario** (spenta di serie).
5. Premi **OK**.

## La serata, passo per passo

1. Qualche minuto prima dell'inizio accendi **Accessori › FT8/FT4 › FT8 Activity**.
2. Si apre la finestra «Inizio della serata (UTC): i QSO precedenti non contano come già lavorati. Il log non viene modificato.» Controlla data e ora (per esempio `17:00 UTC`) e premi **OK**. Con **Annulla** la FT8 Activity resta spenta.
3. NBMODES controlla **CALL3.TXT** e avvia gli aggiornamenti: elenco utenti LoTW, CALL3.TXT (con un suo riepilogo quando finisce) e i locatori mancanti da G7VRD. Un riepilogo dice cosa è partito, a partire da «Già lavorato dalle … UTC».
4. Nella vista normale, nella colonna a destra, compare la scheda **FT8 Activity** (tabellone).
5. Lavora come al solito: CQ, W&P o Multi Answer a uno slot.
6. A fine orario arriva il riassunto (vedi «Fine serata»).

> **PC vecchi.** Gli aggiornamenti dell'accensione (LoTW, CALL3.TXT, G7VRD) scaricano dati e usano CPU e disco. Accendi la FT8 Activity **10-15 minuti prima** delle 17:00 UTC, così finiscono prima dei primi QSO. Gli aggiornamenti partono solo quando la accendi tu dal menu, non quando si riaccende da sola.

## Il tabellone

La scheda **FT8 Activity** mostra:

- **QSO n · Mult n · Punteggio n**: un punto per QSO; il punteggio è QSO × moltiplicatori;
- **Moltiplicatori: …**: i quadrati a 4 caratteri lavorati (per esempio `JN61 JN81 JN70`). Un QSO senza locatore valido conta come QSO ma non come moltiplicatore;
- **Ripristina**: azzera QSO e moltiplicatori;
- **Mostra tutte le stazioni**: spegne i filtri «Solo stazioni LoTW», «Filtri» e «Nascondi già lavorati», così ogni stazione compare e conta.

Esempio: 18 QSO in 7 quadrati diversi danno «QSO 18 · Mult 7 · Punteggio 126».

## Il locatore del QSO

Con la FT8 Activity accesa il locatore che va nel log viene dal **confronto delle fonti**, in quest'ordine:

1. le decodifiche;
2. la chat ON4KST (se sei collegato);
3. PSK Reporter;
4. il cluster DM4X.

Vince la fonte più alta che conosce il locatore. Una fonte più bassa può solo precisarlo a 6 caratteri nello stesso quadrato (per esempio da `JN81` a `JN81AB`). Il confronto è nel registro dettagliato, righe `FT8 Activity, locatore`.

## Fine serata ed estratto ADIF

A fine orario (entro 6 ore dalla fine, una volta per serata) compare «FT8 Activity terminata» con il riassunto, per esempio «FT8 Activity finita (17:00–21:00 UTC). Sessione: QSO 18 · Mult 7 · Punti 126.», e la domanda **«Vuoi l'estratto ADIF del log da inviare?»**.

1. Rispondi **Sì**.
2. Scegli dove salvare. Il nome proposto è `FT8Activity_<data>_<nominativo>.adi`, per esempio `FT8Activity_2026-12-16_IK0NHT.adi`, nella cartella Documenti (la volta dopo propone l'ultima cartella usata).
3. Il file si apre da solo: controllalo e invialo.

L'estratto contiene i QSO del log ADIF fatti nell'orario della serata, compresi quelli della Multi Answer col log diviso (cartella **MultiAnswer**); un QSO presente in tutti e due compare una volta sola. Se non ce ne sono, compare «Nel log non ci sono QSO della serata FT8 Activity.».

Se chiudi il programma con la FT8 Activity accesa, la stessa domanda è una casella della finestra di chiusura («Vuoi l'estratto ADIF del log da inviare (FT8 Activity)?»).

Con **Ferma FT8 Activity da sola a fine orario** la FT8 Activity si spegne per quella serata: torna il «già lavorato» di sempre e la Multi Answer riprende tutti i suoi slot.

## Accensione automatica

Se lasci la FT8 Activity accesa, NBMODES la gestisce da solo:

- nel giorno scelto si riaccende da sola; il «già lavorato» parte dall'inizio della serata delle Opzioni, senza chiedere;
- se all'avvio è accesa ma **non** è il giorno scelto, si spegne per quel giorno con l'avviso «FT8 Activity è un evento del mercoledì» e torna da sola la volta dopo. Il testo nomina il mercoledì anche se hai scelto un altro giorno.

Se la spegni tu dal menu, resta spenta.

## Errori comuni

- **Chi ho lavorato la settimana scorsa risulta già lavorato.** La FT8 Activity non è accesa, oppure l'ora d'inizio è sbagliata: spegnila e riaccendila dal menu e correggi l'ora (in UTC).
- **La Multi Answer usa un solo slot.** Con la FT8 Activity accesa è voluto.
- **Il tabellone non conta tutti i QSO.** Conta solo i QSO registrati con la FT8 Activity accesa; con **Ripristina** si azzera.
- **Non vedo alcune stazioni.** Premi **Mostra tutte le stazioni** nel tabellone.
- **L'estratto è vuoto.** Controlla giorno e orario nelle Opzioni: l'estratto prende solo i QSO di quell'orario UTC.

# Meteor scatter

Il meteor scatter (MS) usa le scie delle meteore come specchi: il segnale arriva a lampi brevi, i **ping**, da pochi
millisecondi a qualche secondo. In NBMODES la radio resta sempre in **MSK144**; gli altri modi MS (FSK441, JTMS, ISCAT,
JT6M, MSKMS) sono «modi del display MS» e usano decoder e generatori di MSHV dentro NBMODES.

## MSK144

### A cosa serve e quando usarlo

MSK144 è il modo MS più usato in 6 m e 2 m. Usalo per gli sked e i QSO random sulle frequenze MS (per esempio 144,360
in 2 m) e per la chat KST.

### Dove si trova e come partire

1. Scegli **MSK144** dalla pillola dei modi o da **Decodifica › Modo ▸ MSK144**.
2. Si apre da solo il **display MS** (al posto del Grafico veloce di WSJT-X). Se l'hai chiuso: **Vista › Display meteor
   scatter**.
3. La casella **T/R** si mette da sola secondo la banda: **30 s in 2 m**, **15 s in 6 m e 4 m**, 30 s sulle altre. Se
   la cambi, NBMODES ricorda il tuo valore per quella banda.
4. **F Tol** riparte sempre da **500 Hz** (il massimo) ogni volta che entri in MSK144. Se il PC non ce la fa, dalla 1.19.0
   un avviso suggerisce di scendere a 100 Hz: il decoder lavora molto meno, ma perde le stazioni più lontane in frequenza.
   NBMODES non cambia mai F Tol da solo.
5. La casella **Sh** (messaggi corti) è spenta di serie.
6. Ogni volta che passi a un modo MS da un modo non MS compare l'avviso **«Modi meteor scatter: AGC spento»** (vedi
   sotto), finché non spunti «Non mostrare più» o scegli lo spegnimento via CAT.

### L'AGC della radio va spento

L'AGC comprime i ping e alza il rumore. L'avviso offre tre strade:

- spegnerlo sulla radio (Icom: tieni premuto AGC e scegli OFF);
- premere **«Spegni l'AGC via CAT (anche le prossime volte)»**: NBMODES manda il comando via Hamlib (IC-7300, IC-9700,
  IC-7610 e le altre radio che lo accettano) e lo rifà da solo ogni volta che entri in un modo MS. È la casella **AGC
  spento via CAT nei modi MS** di *Impostazioni › Radio*, riquadro **Controllo CAT**: per smettere togli la spunta. L'IC-7610 lo spegne
  mettendo a zero la costante di tempo: l'AGC resta spento anche dopo, finché non tieni premuto **AGC** sulla radio e la
  rimetti. Con «CAT nativo» e «Icom LAN» il comando non c'è: spegnilo sulla radio;
- spuntare **«Non mostrare più»** se lo gestisci tu.

Poi regola **Vol RX** (o il volume della radio) finché il rumore sta sullo **0 dB della barretta** del livello.

### Quale decoder: menu Decodifica › Decoder MSK144

| Voce | Cosa fa |
|---|---|
| **Automatico (WSJT-X + MSHV)** | di serie: fa girare sempre tutti e due i decoder, anche sui PC lenti |
| **WSJT-X + MSHV (doppia decodifica)** | lo stesso, scelto a mano |
| **Solo WSJT-X** | solo il decoder di WSJT-X |
| **Solo MSHV** | solo il decoder di MSHV (il decoder in tempo reale di WSJT-X non gira) |
| **Somma delle trame dentro il ping** | acceso di serie: i decoder provano anche la somma di 2-7 trame ripetute dello stesso ping; non fa mai medie fra ping o periodi diversi |

Con due decoder ogni riga in Attività di banda porta un segno vicino al pallino LoTW: **(W)** = trovata da WSJT-X,
**(M)** = da MSHV, **(WM)** = da tutti e due (una riga sola, non due). I dB di MSHV sono riportati sulla scala di WSJT-X,
così i numeri si confrontano.

**Fase mobile** (dalla 1.18.0): in un ping la fase del segnale può scivolare mentre la trama arriva, per esempio quando la
frequenza si sposta, e allora il decoder di WSJT-X non legge. Quando in un tratto non ha trovato niente, NBMODES riprova le
stesse trame lasciando la fase libera di muoversi piano. È sempre attiva e solo in aggiunta: le righe di prima restano
uguali; quelle in più hanno lo stesso segno **(W)** ed escono un secondo e mezzo dopo, solo se nessun altro decoder ha letto quel ping. Aiuta sui ping vicini alla soglia; su quelli forti non cambia nulla. Nel
tempo reale non lavora con la profondità **Veloce** né con **Solo MSHV**, e si ferma da sola se il PC non tiene il passo: in
questi casi resta nella lettura del ping, automatica o col clic. Dalla 1.19.0 i tratti migliori rimasti non letti hanno anche un
tentativo di correzione più profondo: legge altri ping deboli e mostra la riga solo se spiega l'audio molto meglio del rumore.

**Aiuto coi due nominativi noti** (dalla 1.19): quando hai scelto un corrispondente, NBMODES sa quali messaggi può mandarti:
la chiamata, i rapporti, RRR, RR73 e 73. Se un tratto di ping non si legge, lo confronta con quei messaggi e lo mostra solo se
uno somiglia molto e stacca bene gli altri. La riga porta la sigla **a2**, come negli altri modi. Non vale per i nominativi
composti.

**Segnale sotto un altro** (dalla 1.19): quando due stazioni arrivano nello stesso ping, il decoder legge la più forte.
NBMODES ora la toglie dall'audio e cerca quella rimasta sotto. È sempre attivo e solo in aggiunta: la riga di prima resta
uguale, quella in più esce un secondo e mezzo dopo.

> **PC vecchi**: se le decodifiche arrivano tardi, prova **Solo MSHV** o **Solo WSJT-X**: un decoder solo lavora meno.

### Ricevere in un solo periodo

Nelle zone affollate una stazione forte vicina può coprire tutto. Accanto alla casella **«Tx pari/1º»** (nella barra
delle altre viste accanto al pulsante dei secondi di TX) c'è una tendina, visibile solo in MSK144 e FSK441:

- **RX: entrambi i periodi** (di serie);
- **RX: solo 1° (dispari)**;
- **RX: solo 2° (pari)**.

Vale per MSK144 e FSK441 ed è salvata per ogni modo. Quando è attiva il controllo diventa color ambra. Nel periodo escluso
non si decodifica niente (tempo reale, ping automatici, fine periodo di MSHV) e niente va in Attività di banda, ALL.TXT o
PSK Reporter. Il display MS mostra quel periodo velato di grigio con **«RX escluso»**: un **clic** sul display lo
decodifica lo stesso. Con **Abilita TX** acceso la scelta non vale: decide la sequenza, e il periodo del corrispondente si
riceve sempre. Nel registro verboso trovi «RX periodo escluso … saltato».

**Esempio**: IK0NHT abita vicino a una stazione che trasmette sempre nel 2° periodo. Sceglie «RX: solo 1° (dispari)» e
resta in ascolto pulito; quando chiama qualcuno con Abilita TX la sequenza riprende il controllo.

### Salvare l'audio dei ping

Con **File › Salva ▸ Salva l'audio dei periodi decodificati**, in MSK144 NBMODES non salva il periodo intero ma un **WAV
corto per ogni ping decodificato**: 1 s prima e 4 s dopo la decodifica (5 s in tutto; vicino al bordo del periodo la
finestra si sposta per restare di 5 s). Due righe dello stesso ping finiscono in un solo file. **Salva tutto l'audio**
salva ancora il periodo intero. I nomi usano l'orologio corretto di NBMODES.

### Pulizia del segnale: ZAP e NB2

Due scelte, spente di serie, lavorano prima del decoder MSK144. Sono i pulsanti **ZAP** e **NB2** del blocco di ascolto (in MSK144); fuori dalla vista MSHV ci sono anche come caselle nel display MS:

- **ZAP portanti**: trova le portanti fisse (birdie, spurie) dallo spettro medio e le toglie con notch stretti;
- **NB2 (risparmia i ping)**: azzera solo gli impulsi brevi (fino a circa 8 ms) molto sopra il rumore; un aumento lungo
  come un ping non si tocca.

Accendile se vedi righe verticali fisse sulla cascata (ZAP) o scariche dei motori e dei termostati (NB2).

Dalla 1.19.0 **ZAP e NB2 anche in FSK441** (blocco di ascolto, *Pulizia del segnale*; di serie spento) usa gli stessi due filtri anche
prima dei decoder FSK441, a fine periodo e quando clicchi un ping. Da solo non fa niente: serve almeno uno dei due acceso.

**Da dove vengono.** Lo ZAP segue lo ZAP del vecchio **WSJT** di **Joe Taylor, K1JT**, e del WSJT Development Group (solo idea); l'NB2 segue il noise blanker NB2 di WDSP di **Warren Pratt, NR0V**. Il codice è scritto per NBMODES. Vedi «Provenienza del codice: chi ha fatto cosa».

### Ping forti di un altro modo

**Decodifica › Meteor scatter: prova i ping forti non letti negli altri modi** (dalla 1.19.0, di serie spento): un ping forte che
nessun decoder ha letto può venire da chi trasmette in un altro modo. NBMODES lo riprova in MSK144, FSK441, JTMS, ISCAT e JT6M,
al massimo tre ping per periodo, quando il decoder principale è fermo. La riga esce col nome del suo modo, un periodo dopo, solo se
ha due nominativi (o CQ e uno). Non cambia il tuo modo e non muove la sequenza.

### Riga per i periodi vuoti

**Decodifica › Meteor scatter: riga per i periodi senza decodifiche** (a video la voce può uscire in inglese, «Meteor
scatter: line for periods without decodes»): accesa di serie, mette in Attività di banda una riga tratteggiata
«nessuna decodifica» per ogni periodo di ricezione senza righe, come MSHV. Non vale nei periodi di TX né in quelli
esclusi.

### Righe sospette

Nei modi MS a testo (FSK441, JTMS, ISCAT, JT6M) una riga con meno di due nominativi è spesso rumore: esce grigia col segno
**⚠**. Passa il mouse sul segno per leggere il perché. La riga non viene tolta: controllala prima di rispondere.

In **FSK441**, dalla 1.19.0, una riga senza **niente di riconoscibile** (nessun nominativo, rapporto, locatore, CQ, RRR o 73,
e nessun pezzo del tuo nominativo o di quello del DX) è sempre grigia col segno **?**, anche
nelle righe ★. Non viene mai tolta: un ping debole può portare un pezzo che solo tu sai leggere.

### Rientro sulla frequenza di CQ

**La casella «Tx CQ nnn».** La frequenza CQ accanto si può scrivere solo con «Tx CQ» acceso (dalla 1.11.0; prima
tornava attiva a ogni cambio di modo). Con un **nominativo composto** fuori dalla lista corta «Tx CQ» è grigio, e dalla
1.11.0 lo diventa subito: anche quando chiudi le Impostazioni o cambi sottoprofilo, non solo al cambio di modo.

Accanto alla casella **«Tx CQ nnn»** (si vede in MSK144 e nei modi VHF) c'è il pulsante **«Rientro CQ»**. Quando parte la
TX di un CQ (la prima TX su quel dial), NBMODES si segna dial, frequenze audio, modo e banda. Dopo uno sked o una QSY, un clic sul pulsante ti
riporta lì. Non trasmette mai e non cambia né banda né modo. È spento se non c'è un CQ memorizzato, durante
TX/Accorda/PTT, con Abilita TX acceso, se sei su un'altra banda o in un altro modo rispetto al CQ (cambiali prima), o se
sei già sul punto del CQ. Il fumetto dice frequenza, modo e audio del CQ.

**Esempio**: chiami CQ su 144,360; in chat KST IZ7NLJ ti propone uno sked su 144,325. Fai il QSO, poi un clic su «Rientro
CQ» e sei di nuovo su 144,360 con lo stesso audio.

### Errori comuni

- **AGC acceso**: i ping si schiacciano e si decodifica meno. Spegnilo.
- **Rumore troppo alto sulla barretta**: con il rumore sopra lo 0 dB il decoder lavora peggio. Abbassa Vol RX.
- **«Non decodifica più niente in un periodo»**: controlla la tendina RX: forse è su «solo 1°» o «solo 2°».

## Il display MS

### A cosa serve

Mostra tutto il periodo come cascata con la **curva di potenza bianca**: vedi a occhio i ping e puoi farli decodificare
con un clic. È uguale per tutti i modi MS, come in MSHV. Il disegno è di MSHV (LZ2HV).

### Come appare

Ci sono due modi di vederlo:

- **finestra a sé** (**☰ › Vista › Display meteor scatter**, oppure il pulsante **Apri display MS**): dalla 1.11.0 si apre
  piccola (circa 820×570) e si stringe fino a circa 560×450 con le scritte della stessa grandezza; la riga dei comandi
  va a capo, «Periodo precedente» e «Finestra principale» restano a destra; misura e posizione si salvano da sole. In alto il titolo, le pillole dei modi MS, **ZAP portanti**,
  **NB2 (risparmia i ping)**, **Auto (rete neurale)**, il pulsante **«Periodo precedente»** e il pulsante **«Finestra
  principale»** (riporta davanti la finestra principale). Sotto il **«Livello della riga bianca»**, i due pannelli
  **«Periodo intero»** e **«Periodo precedente»**, e in fondo la statistica della sessione;
- **dentro la Vista MSHV** (Vista › Disposizione finestra › Vista MSHV): il display fa parte della finestra, con più
  comandi (vedi la tabella sotto). Qui la statistica non si vede.

Il **secondo display MS** (quello del secondo canale SDR) ha le **impostazioni sue** (tono, contrasto, livello della riga
bianca, velocità, inizio, larghezza, 2D/1D, D1/D2, tavolozza, riga Rx, Tempo reale, «Anche MSK144»): la prima volta
copia quelle del primo, poi le sue scelte non cambiano più il primo (dalla 1.11.0).

Sopra ogni pannello c'è il promemoria: **clic sinistro: finestra stretta**, **clic destro: finestra doppia**. Le linee
rosse segnano le decodifiche.

### Decodificare un ping a mano

1. Guarda la cascata: un ping è una macchia breve con un picco nella curva bianca.
2. **Clic sinistro** sul ping: decodifica stretta attorno al punto.
3. Se non esce niente, **clic destro**: decodifica più larga.
4. Puoi cliccare anche sul pannello **«Periodo precedente»**: si decodifica quel periodo.

La decodifica del clic usa sempre la profondità massima e gira in un thread tutto suo: la finestra non si blocca. Se
clicchi molte volte di fila contano solo gli ultimi 3 clic, e nessuna decodifica parte nel secondo prima e dopo il
cambio di periodo. In MSK144 il tratto cliccato va anche a MSHV, così la riga può uscire (M) o diventare (WM). Se il
clic è ancora in lavorazione quando finisce il periodo, MSHV decodifica prima il periodo e poi riprende il clic.

### Decodifica automatica

- **Tempo reale** (Vista MSHV, acceso di serie): in MSK144 ogni ping sopra il rumore si decodifica appena finisce, senza
  aspettare la fine del periodo.
- **Auto (rete neurale)** nella finestra a sé, oppure **Decodifica tutto** nella Vista MSHV (sono lo stesso
  interruttore, spento di serie): alla fine di ogni periodo una piccola rete neurale (N1) trova i ping di meteore e di
  aerei (non le scintille né le portanti) e li decodifica da sola, come con un clic sinistro. Tutte le reti neurali
  insieme hanno un tetto di CPU del 5 %.
- **Un ping, una decodifica** (1.11.0): in MSK144 il ping appena finito non si decodifica una seconda volta se la
  decodifica in tempo reale ha già la sua riga: niente più righe doppie. Il tuo clic sul ping decodifica sempre.

### Statistica della sessione

Sotto i pannelli (finestra a sé) una riga dice per esempio: «Sessione: 12 periodi con ping · 40 ping, 25 decodificati
(62%) · 30 righe · media 180 ms, il più lungo 1400 ms · migliore +12 dB». Serve a capire se la notte rende e se la tua
stazione sente bene.

### Comandi della Vista MSHV

| Comando | Dove | Cosa fa |
|---|---|---|
| **Tono · Contrasto** | colonna a destra | cascata più chiara o più scura; quanto in fretta i deboli diventano gialli (solo il disegno) |
| **2D / 1D** e **D1 / D2** | colonna a destra | due pannelli uno sotto l'altro, oppure uno solo alto il doppio (D1 = periodo corrente, D2 = precedente) |
| Tavolozza **Blu / Grigi / Classica** | colonna a destra | colori del display (solo il disegno) |
| **Rx** | colonna a destra | riga verde della frequenza audio Rx (centro della finestra F Tol) |
| **Velocità** (1-9) | riga sotto | ogni quanto si ridisegna il display; 1 = il più lento, meno CPU |
| **Inizio** e **Banda** | riga sotto | frequenza audio più bassa e larghezza mostrata |
| **Non letti: N** | riga sotto | gli ultimi 20 ping che nessun decoder ha letto, col loro audio: scegline uno per rileggerlo col modo e le impostazioni di adesso. La riga esce in **Attività di banda** e accanto al ping nel menu; non muove mai la sequenza |
| **Salva 1** / **Salva 2** | riga sotto | salva il periodo corrente o il precedente come WAV nella cartella Save |
| **Livello della riga bianca** e **0 dB** | riga sotto | alza o abbassa solo il disegno della curva bianca; il pulsante la riporta a zero |
| **ZAP portanti**, **NB2 (risparmia i ping)** | riga sotto | come sopra |
| riquadro del modo, **Decodifica tutto**, **Tempo reale**, **TX:** | riga del modo | modo in ricezione, decodifiche automatiche, messaggio in trasmissione |

> **PC vecchi**: abbassa **Velocità** (per esempio a 3): il display si aggiorna meno spesso e la CPU respira. Tieni
> spenta **Auto (rete neurale)** se il PC è già al limite.

## FSK441, JTMS, ISCAT, JT6M e MSKMS

### Cosa sono e da dove vengono

- **FSK441** (2001), **JT6M** (2003), **JTMS** e **ISCAT** (2010) sono modi di K1JT, nati in WSJT, senza correzione
  d'errore: il testo arriva lettera per lettera nei ping.
- **MSKMS** viene da MSHV: è la prima versione di MSK144 con i rapporti in dB del meteor scatter.
- In NBMODES ricezione e trasmissione usano i **decoder e i generatori di MSHV**, riscritti in C++ da Hrisimir Hristov
  LZ2HV.
- **FSK315** (FSK441 a 315 baud per i 10 m) è dentro il motore di MSHV ma non ha una pillola: nella finestra principale
  non si sceglie.

### Come si sceglie il modo

1. Clicca la pillola **MSKMS**, **FSK441**, **JTMS**, **ISCAT** o **JT6M** nella fascia dei modi (oppure nella riga in
  alto del display MS, o in **Decodifica › Modo ▸**).
2. La radio resta in MSK144 (stesse frequenze e stesse impostazioni); il riquadro del modo nel display MS mostra il modo
   scelto. ISCAT è ISCAT-B.
3. Le righe vanno in Attività di banda e in ALL.TXT col nome del modo vero; anche l'intestazione del periodo lo porta.

### Periodo T/R e frequenza in FSK441

- FSK441 ha un periodo suo, separato da MSK144: **30 s in 2 m, 15 s in 6 m e 4 m**. Puoi scegliere 15 o 30 s; NBMODES lo
  ricorda per banda.
- Passando da MSK144 a FSK441 con la radio vicino a **144,360**, il dial va da solo su **144,370** (frequenza random di
  FSK441); tornando a MSK144 torna su 144,360. Non succede durante uno sked o se hai scelto tu un'altra frequenza.
- Un CQ con un numero, per esempio **«CQ 375 K1ABC»**, vuol dire che K1ABC ascolta le risposte su 144,375: col doppio
  clic su quella riga la radio va lì per rispondere; tornando al CQ (Tx6) si torna alla frequenza di prima.

### Comandi della riga FSK441 (display MS, solo in FSK441)

| Comando | Di serie | Cosa fa |
|---|---|---|
| **Soglia** (da -2 a +6 dB, o **Auto**) | -1 dB | forza minima del ping per decodificarlo (MSHV usa +1 dB). Più bassa = più ping deboli, ma anche più righe false. **Auto** (sotto -2 dB, dalla 1.19.0): resta a -1 dB col rumore fermo e sale da sola, periodo per periodo, quando il rumore va su e giù e riempirebbe la finestra di righe false |
| **Parziali** | acceso | anche i ping corti (fino a 120 ms) mostrano il pezzo di messaggio che portano |
| **2° decoder (N)** | acceso | secondo decoder FSK441 (vedi sotto) |
| **Sked** e minuti (5-240) | 60 min | durante lo sked il periodo di TX (1st/2nd) resta quello scelto; finiti i minuti la TX si disabilita da sola |
| **No impulsi** | acceso | scarta i clic a larga banda più corti di circa 25 ms senza i 4 toni FSK441 |

Per **JTMS, ISCAT e JT6M** al posto della riga FSK441 c'è **S Limit** (in ISCAT si chiama **Sync**): la forza minima del
ping, salvata a parte per ogni modo.

La casella **Anche MSK144** (in FSK441, JTMS e ISCAT) fa girare anche il decoder MSK144 di WSJT-X sullo stesso audio.
Spenta = meno CPU, si decodifica solo il modo scelto. In JT6M non gira mai.

> **PC vecchi**: lascia **Anche MSK144** spenta in FSK441, JTMS e ISCAT. Su un PC vecchio il decoder MSK144 di sottofondo
> è la parte che pesa di più.

### Secondo decoder FSK441 (N)

Acceso di serie dalla 1.18.0 (chi aggiorna lo trova acceso una volta; se lo spegni resta spento). Si accende e si spegne con la casella **2° decoder (N)** nella riga FSK441 del display MS, oppure in
**Impostazioni › Avanzate › Miscellanea › FSK441: 2° decoder (N)** (sono la stessa impostazione).

- Lavora dopo MSHV sullo stesso audio, cerca i ping solo sui 4 toni e scarta gli impulsi a larga banda.
- Le righe che trova solo lui escono con **(N)** nella colonna delle annotazioni; quelle già date da MSHV non si
  ripetono.
- Le righe (N) si vedono e vanno nel registro. **Fanno avanzare l'auto-sequenza solo se sono intere**: tutto il
  messaggio, dal DX del QSO per te, coi due nominativi giusti (per esempio `IC8TEM K1ABC 26 26`). Una riga tagliata, con un
  nominativo sbagliato, con due rapporti diversi o arrivata troppo tardi si vede soltanto. `RRR` e `73` da soli non hanno i
  nominativi: dal decoder (N) non bastano.
- CPU: circa 20 ms per periodo da 30 s su un PC recente, qualche volta di più su uno vecchio.
- Nel registro verboso: «FSK441-N periodo …: righe MSHV x, righe N y (nuove z, doppioni w)».
- Idee prese da wstools (G4KLX), FSK441-PLUS e M1GEO.

### Altre righe speciali di FSK441

- **★ (somma dei ping deboli)**: quando nessun ping da solo basta, NBMODES somma più ping deboli, con il vincolo del QSO in
  corso. La riga col segno ★ è una stima: si vede e la puoi usare col doppio clic, ma non guida l'auto-sequenza. In
  ALL.TXT si scrive «[somma]» al posto della stella. Idea di FSK441-PLUS di GW4WND.
- **Rapporto automatico**: il rapporto FSK441 (per esempio «26») si calcola dai ping del corrispondente (il più lungo e il
  più forte) e resta fisso per tutto il QSO.
- **CW ID**: in FSK441 e JT6M il messaggio di 73 porta il tuo nominativo in CW negli ultimi 5 s del periodo.
- **PSK Reporter** (se l'invio a PSK Reporter è acceso): le righe FSK441 pulite (nominativo ripetuto o messaggio intero) vanno a PSK Reporter, al massimo uno
  spot per nominativo ogni 2 minuti. Il tuo nominativo non si spotta mai. In ISCAT niente spot.
- **Durata e tipo del ping**: in FSK441 e JTMS la riga in Attività di banda porta anche la durata del ping e il tipo, per
  esempio «240 ms corto» oppure «1400 ms lungo» (lungo = da 1 s in su).

### Macro come in MSHV

Dalla 1.11.0 le macro Tx1–Tx7 come in MSHV stanno nella scheda **Tx Macros** delle Impostazioni (il nome della scheda è
in inglese anche in italiano), sopra le frasi libere di sempre. **☰ › Strumenti › Macro MS (come MSHV)…** e il pulsante
**Macro** del display MS aprono quella scheda.

- **Unità di distanza** e **Macro per regione** (Regione 1, 2, 3 IARU): le stesse scelte della scheda Generale.
- **Opzione per JTMS, FSK441, ISCAT, JT6M**: **Rapporto**, **Locatore** o **RSQ e numero progressivo** (un gruppo a parte
  per MSKMS).
- **Opzione per MSK144, FT8, FT4, Q65, JT65**, con **Tipo di attività** (Standard, contest VHF, Field Day, Roundup, WW
  Digi, EME…): la stessa scelta della scheda Avanzate.
- **Segnaposto**: %M (mio nominativo), %T (suo), %R (rapporto), %G4 / %G6 (locatore), %QRG (le 3 cifre dei kHz dove
  ascolti, per esempio 370), %N (numero progressivo), più %O, %H, %SO, %SH come in MSHV.
- **Genera i messaggi** rifà subito le righe Tx; accanto a ogni riga un segno dice se il messaggio si può codificare.
- Una riga fuori formato ha il **bordo rosso** e, quando accendi la TX, NBMODES chiede conferma.

Le macro di serie danno esattamente i messaggi di prima: se non tocchi niente non cambia niente. I casi speciali restano
al programma (nominativi non standard, messaggi brevi MSK144, EME, Fox/Hound, Multi Answer). Nei modi FSK441, JTMS,
ISCAT, JT6M e MSKMS il CQ con la frequenza («CQ 370 …») è la macro **Tx7**, e la casella «Tx CQ» è grigia.

L'auto-sequenza segue i messaggi di queste macro.

**Esempio**: IZ7NLJ lavora in FSK441 in Regione 1 con il tipo «Rapporto». Chiama «CQ 370 IZ7NLJ»; K1ABC risponde, NBMODES
calcola il rapporto dai suoi ping e prepara «K1ABC IZ7NLJ 26».

### Errori comuni

- **Righe piene di lettere a caso**: è il rumore. Alza la **Soglia** (FSK441) o **S Limit**, oppure accendi **No
  impulsi**.
- **«Non sento le stazioni MSK144 mentre sono in FSK441»**: accendi **Anche MSK144**.
- **Periodo sbagliato dopo un cambio di banda**: controlla la casella T/R; FSK441 tiene il suo periodo per banda.

## Hot spot

Nei modi MS, sulle righe con un locatore, NBMODES aggiunge dopo distanza e azimut gli angoli degli hot spot, per esempio
**«HOT A 47° B 73°»**. Sono i due punti ai lati della tratta dove le scie rendono meglio: punta l'antenna all'azimut
diretto meno δ (A) o più δ (B). δ viene dalla tabella AMS: 13° fino a 1000 km, 11° a 1250 km, 10° da 1500 km in su
(metodo di J. Richardson riportato da DJ5HG, come in YA-MS e MSHV).

Per vederli accendi in **Impostazioni › Generale** almeno una fra **«Distanza nei messaggi con locatore»** e **«Azimut
nei messaggi con locatore»**.

**Esempio**: da JN70 verso una stazione a 1200 km con azimut diretto 60°, la riga mostra circa «HOT A 49° B 71°». Prova
prima uno dei due lati e guarda la statistica dei ping. Dalla 1.11.0 il rotore può andare da solo sul punto HOT: vedi
«Rotore sui punti HOT A/B (meteor scatter)» nel capitolo **VHF: tropo, aerei, chat e rotore**.

# JTTY: tastiera libera come in RTTY (sperimentale)

> **JTTY è spento di serie** (dalla 1.12.0, come Q65 e JT65): non è ancora stato collaudato in aria con NBMODES. Il
> pulsante **JTTY** (riga dei modi, pillole della barra blu, tendina Modo, menu Modo) si vede grigio e con un lucchetto;
> al clic una finestra offre **Abilita comunque (sperimentale)**. Lo sblocco resta salvato e si toglie o rimette in
> **Impostazioni › Generale › Modi non ancora collaudati in aria**. Le prove in aria sono benvenute: scrivi a
> ic8tem@gmail.com.

JTTY è un modo nuovo del WSJT Development Team (K1JT e altri), uscito con WSJT-X 3.2.0-rc1 il 23/9/2026. In NBMODES
c'era già dalla prima versione, nascosto; dalla 1.12.0 torna su richiesta di IZ5MMT e I2SVA. Si usa come l'RTTY: **non
ci sono periodi a tempo**, si trasmette quando si vuole e si scrive dalla tastiera. Ogni trasmissione è fatta di
«frame» di 1,9 secondi; quando non trasmetti NBMODES resta in ascolto.

**Il segnale.** Quattro toni smussati (4-GFSK) a 31,25 baud, largo circa 127 Hz, con correzione degli errori e controllo
(CRC): copia segnali molto più deboli dell'RTTY a 45,45 baud. Un frame porta 5 caratteri di testo libero (circa 30
parole al minuto); CQ, nominativi e scambi da contest hanno forme compatte (un frame per «CQ IC8TEM CQ», circa 60 parole
al minuto).

**Frequenze.** Il punto d'incontro principale è **14,090 MHz USB** (dial). Le altre, preliminari come in WSJT-X:
1,839 · 3,572 · 7,078 · 10,140 · 18,104 · 21,090 · 24,920 · 28,090 · 50,160 · 144,160 MHz. Al primo avvio della 1.12.0
NBMODES le aggiunge una volta sola anche all'elenco delle frequenze già salvato. Audio Rx e Tx intorno a 1500 Hz.

**Ricevere.** Ogni messaggio va su una riga nuova con l'ora UTC e cresce un frame alla volta mentre arriva. A sinistra
ci sono tutti i segnali della banda, a destra quelli entro **F Tol** dalla frequenza Rx e le tue trasmissioni. Un clic
sul waterfall sposta la frequenza Rx; **F11** e **F12** la spostano di 1 Hz. Sopra lo spettro compaiono i **nominativi**
delle stazioni ascoltate: un clic su un nominativo lo mette nel DX Call. Con la casella **Tx sul nominativo** sposta
anche la frequenza Tx; la casella sta fra i comandi dello spettro (casella **Comandi** nella testata dello spettro, o
**☰ › Vista › Comandi dello spettro**). Rosso: chi chiama te; giallo: il tuo segnale; verde: chi fa CQ.

**Trasmettere.** Quello che scrivi va nella casella del messaggio Tx in basso a destra, anche senza cliccarci sopra.
- **F9** accende il PTT: il testo parte subito, un frame alla volta, e puoi continuare a scrivere; se la casella si
  svuota, frame di riempimento («diddle») tengono viva la trasmissione. **F9** di nuovo: finisce il testo e poi il PTT
  si spegne.
- **Invia messaggio** manda quello che c'è e torna in ricezione. **Esc** ferma subito la trasmissione.
- Il riquadro grande sopra **Invia messaggio** dice lo stato: **Tx** (rosso), **Diddle** (arancio), **Tx -> Rx**
  (rosa), **Rx** (verde).
- **F1-F8** e **Maiusc+F1-F8** mandano le macro, uguali alla griglia di pulsanti 4x4. Tre gruppi: **Run** e **S&P** per
  i contest, **Chat** per i QSO a chiacchiera; si sceglie con i pulsanti Run / S&P / Chat, e **Modifica macro...** le
  cambia. Con **Chat** e la casella **Prefisso MyCall** spuntata, davanti a un messaggio che non contiene il tuo
  nominativo NBMODES mette «TUONOMINATIVO: », una volta per ogni passaggio, così chi legge sa chi trasmette. Nelle macro: %M il mio nominativo, %H il suo, %E lo scambio, %N il numero, %G il locatore, %R il rapporto,
  %[ accende il PTT, %] manda tutto e spegne, %L scrive il QSO nel log.

**N1MM Logger+.** JTTY parla con N1MM Logger+ 1.0.11449 o successivo con un'interfaccia come MMTTY: scrivendo JTTY nel
campo nominativo di N1MM si apre NBMODES in JTTY (se JTTY è sbloccato).

**Cosa non c'è in JTTY.** Multi Answer, Caccia e Auto Seq lavorano per periodi e in JTTY non si usano. Il registro
ALL.TXT riceve una riga per ogni messaggio ricevuto o trasmesso.

**PC vecchi.** In JTTY il decoder lavora sempre, non a fine periodo. Misura del 20/12: 48 secondi di audio costano
circa 7 secondi di CPU, anche con un core solo, e tutti i messaggi arrivano. Su un PC con 2 core lenti tieni stretta
la larghezza del waterfall (meno Hz da cercare). Se la finestra scatta o compare «JTTY receive audio was lost», manda
il registro verboso a ic8tem@gmail.com.

# EME

> **Q65 e JT65 sono sempre abilitati** (dalla 1.15.0): si scelgono come ogni altro modo. Fino alla 1.14.0 andavano prima
> sbloccati. I riscontri dall'aria sono benvenuti: scrivi a ic8tem@gmail.com o sostieni il progetto su
> [Ko-fi](https://ko-fi.com/ic8tem).

Q65 è di K1JT, G4WJS, K9AN e Nico Palermo IV3NWV (codici QRA); JT65 è di K1JT (2003).

## La pillola EME

Nella fascia dei modi c'è la pillola **EME**. Un clic lascia solo i pulsanti **Q65** e **JT65** e spegne l'aircraft
scatter; un altro clic torna come prima. Se Q65 e JT65 sono ancora bloccati, la vista EME resta spenta e la barra di stato
dice come sbloccarli.

## Preimpostazioni Q65 per uso

**Decodifica › Preimpostazioni Q65 per uso ▸** (in fondo al menu) mette periodo e sottomodo giusti in un clic, per
esempio **EME 6 m e 2 m (60A)**, **EME 70 cm (60B)**, **EME 23 cm (60C)**, **EME 3 cm (60D)**, **EME 1,25 cm (60E)**,
oltre a ionoscatter, TEP, rain scatter e **Aircraft scatter (15B, Max Drift 50)**. NBMODES avvisa se qualcosa non torna,
per esempio «In EME i periodi da 15 s sono sconsigliati: usa 60 s».

> **PC vecchi**: una **F Tol** larga allunga la decodifica Q65. NBMODES lo dice: «di solito bastano 100-200 Hz».
> Per ascoltare tutta la banda a finestre strette vedi «Q65, FTOL multiplo» più sotto.

Il Q65 legge anche i segnali **sopra i 3000 Hz** audio e i sottomodi larghi che ci arrivano coi toni alti (voce 780): basta
che il **filtro RX della radio** li faccia passare. Oltre i 4000 Hz allarga anche lo **spettro**, fino a 5000 Hz.

## Q65 Pile-up (DXpedition EME)

Serve a chi fa la DXpedition EME e riceve molti chiamanti.

1. **Decodifica › Q65 Pile-up (DXpedition EME)** (in WSJT-X era Ctrl+clic destro sul pulsante Q65).
2. La scheda **«Code e liste»** prende il titolo **«Q65 Pile-up»** e mostra i chiamanti.
3. **Clic** su un chiamante = rispondi con Tx3 (R + locatore); **Ctrl+clic** = togli dall'elenco; **#** = ti ha ricevuto.

Per sentire più chiamanti deboli insieme accendi anche «Q65, FTOL multiplo», qui sotto.

## Q65, FTOL multiplo (finestre strette)

È un'idea di IC8TEM (voce 564), utile soprattutto nel **Q65 Pile-up**. Di solito il Q65 cerca prima il segnale più forte
entro **F Tol** dalla frequenza RX, poi prova i picchi più forti del resto della banda: un segnale debole, o coperto da uno
vicino, può restare fuori. Per questo W7GJ nelle sue guide EME consiglia una F Tol stretta.

Con questa scelta NBMODES taglia la banda in tante finestre strette, una accanto all'altra, e cerca in ognuna per conto
suo. Comincia da chi aspetti: il DX che stai lavorando e i chiamanti già in elenco, attorno alla loro ultima frequenza.
Un segnale già letto viene tolto, così si vede anche chi gli sta sotto o accanto.

**Come si accende.** **Decodifica › Q65, FTOL multiplo (finestre strette)**, in fondo al menu. Di serie è spento, e da
spento il Q65 lavora come sempre. Si può accendere anche da un altro modo: vale solo in Q65.

**Cosa si vede.**
- Sulla cascata, finestre azzurre tratteggiate sulla frequenza RX e, nel Pile-up, sui chiamanti dell'elenco (al massimo
  24, i più recenti). Il decoder cerca comunque su tutta la banda della cascata, fra 100 e 4900 Hz: si disegnano solo le
  finestre che contano.
- Nella scheda **«Code e liste»** la scritta **«FTOL multiplo ±N Hz»**: N è la mezza larghezza delle finestre e dipende
  da periodo e sottomodo. Con la scelta spenta c'è «FTOL ±N Hz», con la tua F Tol.

**Quanto si guadagna.** Prove con segnali simulati: 60A, 8 chiamanti insieme (4 già in elenco), 128 messaggi trasmessi.

| Livello | Messaggi letti di solito | Con le finestre strette |
|---|---|---|
| −24 dB | 114 | 127 |
| −27 dB | 84 | 113 |
| −30 dB | 38 | 67 |

Guadagnano anche gli altri periodi e sottomodi, e il QSO normale: una sola stazione a −30 dB si legge in 88 periodi su
120, di solito in 17. Un segnale debole a 20-90 Hz da uno forte di solito non si legge mai: con le finestre strette sì.
Messaggi falsi: nessuno in più di 2000 periodi di solo rumore. In aria i numeri possono cambiare.

**Quanto costa.** A fine periodo la decodifica può durare di più, ma le finestre hanno un tempo massimo. Se poi puoi dover
trasmettere (**Abilita TX** acceso, oppure Multi Answer, Aggancio o attese W&R e W&P, che la riaccendono da sole) si
fermano in tempo: 1-3 secondi, secondo il periodo. In solo ascolto hanno più tempo (4-12 secondi). Su un PC lento si
saltano le ultime: le finestre non fanno tardare la risposta. Nel registro dettagliato ogni periodo ha la sua riga: «Q65
finestre strette: provate N, saltate M per il tempo, T ms». La RAM non cresce. Con tanti segnali deboli il calcolo è più
corto di prima (nelle prove a −27 dB da 11 a 4 secondi di CPU per periodo), con segnali forti o una stazione sola dura 1-3
secondi in più.

**Se il PC non ci sta dietro** (dalla 1.17.0): se in 3 degli ultimi 5 periodi la decodifica finisce quando il periodo dopo è già
iniziato, un avviso te lo dice, una volta sola. NBMODES non riduce niente: decidi tu se spegnere la scelta.

**Quanto sono larghe.** Mezza larghezza delle finestre in Hz, secondo periodo e sottomodo:

| Periodo | A | B | C | D | E |
|---|---|---|---|---|---|
| 15 s | 20 | 20 | 50 | 100 | 200 |
| 30 s | 10 | 10 | 20 | 50 | 100 |
| 60 s | 5 | 5 | 10 | 20 | 50 |
| 120 s | 5 | 5 | 5 | 10 | 20 |
| 300 s | 5 | 5 | 5 | 5 | 10 |

Sono il minimo che contiene il segnale: almeno 5 Hz, tre volte la velocità dei simboli e una volta e mezza la distanza fra i
toni. Due finestre vicine si sovrappongono un poco, così nessun segnale cade sul bordo.

**Limiti.**
- Non lavora con **Decodifica singola** (Impostazioni › Generale) né quando chiedi tu la decodifica con il pulsante
  **Decodifica**. Un file WAV aperto a mano invece usa le finestre, e senza limite di tempo.
- Se la media si cancella da sola dopo la decodifica, si cancella solo quella del segnale letto: gli altri chiamanti
  tengono la loro.
- Come tutto il Q65 di NBMODES, è da provare in aria: scrivi com'è andata a ic8tem@gmail.com.

## Q65, metrica di Bessel (segnali stretti)

È un secondo modo di leggere i toni del Q65 (voce 716), acceso di serie. Il decoder di solito parte dall'idea che il segnale
sia un po' allargato dall'effetto Doppler. La metrica di Bessel suppone invece un tono stretto e fermo: la si prova per
prima, e se non basta si continua come sempre.

**Come si spegne.** Togli la spunta a **Decodifica › Q65, metrica di Bessel (segnali stretti)**, in fondo al menu. Vale
dalla decodifica dopo, solo in Q65, e la scelta resta salvata.

**Cosa si vede.** Le righe lette così portano **(B)** dopo la sigla, per esempio `q0 (B)`. Vuol dire «letta con la metrica di
Bessel»: un segnale forte l'avrebbe letto anche il metodo normale.

**Quando serve.** Segnali deboli e stretti, di stazioni che non hai messo come DX. Prove con segnali simulati, 200 periodi
per riga, senza nominativi:

| Segnale | Letti di solito | Con la metrica di Bessel |
|---|---|---|
| 60A, −27 dB | 126 | 188 |
| 60A, −28 dB | 20 | 87 |
| 30A, −25 dB | 46 | 85 |
| 60B con 5 Hz di allargamento Doppler, −25 dB | 167 | 169 |

Con il DX già impostato non cambia quasi niente: lì lavora la ricerca con i nominativi (q3), che resta quella di prima. Le
finestre strette di «Q65, FTOL multiplo» non usano questa metrica.

**Quanto costa.** Circa un secondo di calcolo in più per periodo quando non si decodifica niente, di più su un PC lento:
se lì le decodifiche arrivano tardi, spegnila.

## Echo: SNR più giusto con echi forti

Nel modo **Echo** l'SNR degli echi forti ora è molto più vicino al vero. Prima si leggeva troppo basso: con echi stretti
circa 1 dB in meno a 0 dB e circa 6 dB in meno a +10 dB. Se il valore letto è sotto −12 dB non cambia niente. Con echi
forti è quindi normale leggere un valore più alto di prima. Usa un filtro della radio largo: se è stretto quanto
l'allargamento dell'eco (colonna Width), l'SNR si legge troppo alto, anche più di prima.

## Finestra EME

**Accessori › EME › Finestra EME…** (dai 50 MHz in su; in HF dice «L'EME è per i 50 MHz e oltre»). Il titolo è
«EME – finestra lunare comune».

- È una tabella delle stazioni spottate dal **DX cluster** negli ultimi 30 minuti in 6 m, 2 m, 70 cm e 23 cm, con il
  locatore.
- Colonne: **Nominativo**, **Loc**, **Az°** ed **El°** della Luna da casa tua, **DX El°** (elevazione della Luna dal DX),
  **Luna** con il segno **✓** verde quando la Luna è visibile da tutte e due le stazioni.
- **Doppio clic** su una riga = il nominativo va in DX call.
- Pulsanti **Apri la chat EME (Edge)** e **Aggiorna**; la tabella si aggiorna da sola ogni minuto.
- Il **Dgrd** non è in questa tabella: resta nella finestra **Accessori › EME › Dati Astronomici**.

Gli spot arrivano dal DX cluster: collegalo prima (vedi «DX cluster» più avanti), altrimenti la tabella resta vuota.

**Avvisi di fine finestra (dalla 1.19.0).** In Q65 EME, col nominativo e il locatore del DX nelle caselle, un avviso dice quando
mancano **10, 3 e 1 minuto** alla fine della finestra comune della Luna. Il nuovo prende il posto di quello prima; finita la finestra, o
cambiato il DX, sparisce da solo. Niente suoni.

## Chat EME

**Accessori › EME › Apri la chat EME (emechat.com)** apre nel browser Edge la pagina di emechat.com della banda su cui
sei (per esempio 144, 432 o 1296 MHz). emechat.com raccoglie le chat EME testuali. Se Edge manca si apre il browser
predefinito.

Se Windows dice che non trova msedge, usa **Accessori › EME › Ripara Edge / WebView2…**: reinstalla il runtime WebView2 e
controlla Edge. Chiede i diritti di amministratore e gira in una finestra a parte.

## Temperature di rumore

**Accessori › EME › Temperature di rumore EME…**: la temperatura di rumore del sistema (Trx, in kelvin) per banda.
Di serie 80 K, come in WSJT-X e MSHV (60 K sui 70 cm, 40 K sui 23 cm). Alzala sulle bande più alte per avere un Dgrd più preciso nella finestra Dati
Astronomici.

## Log per il contest ARRL EME

**File › Log ▸ Esporta il log Cabrillo ARRL EME ...** prepara il Cabrillo del contest: unisce più log ADIF (un QSO
presente due volte conta una volta), sceglie i giorni del contest, chiede i locatori mancanti e i dati della
partecipazione. I log ADIF vengono solo letti, mai cambiati.

# VHF: tropo, aerei, chat e rotore

## Aircraft scatter

### A cosa serve

Un aereo che passa nel «volume comune» fra te e il DX riflette il segnale per qualche decina di secondi. NBMODES legge le
posizioni degli aerei e ti avvisa un po' prima che si apra la finestra.

### Come si usa

1. Metti il **nominativo** e il **locatore** del DX nelle caselle DX.
2. Stai dai **2 metri (144 MHz) in su**. Sotto e su **QO-100** il calcolo è in pausa.
3. Accendi **Accessori › Aircraft scatter ▸ Aircraft scatter (finestre ADS-B verso il DX)**.
4. Ogni 30 secondi NBMODES legge gli aerei da **adsb.fi**; se non risponde per 2 minuti passa a **OpenSky**
   (anonimo, con limiti ridotti; con **«Inserisci credenziali OpenSky»** metti client ID e secret, salvati solo nel
   portachiavi di sistema).
5. Quando un aereo sta per entrare nel volume comune si apre **«Aircraft scatter: finestra in arrivo»**.

### Quando va in pausa da solo (1.13)

Il calcolo degli aerei è facoltativo e di serie è spento. Se lo accendi lavora solo dai 2 metri in su, QO-100 escluso.
Quando passi su un'altra banda si ferma da solo: niente richieste in rete, niente calcolo, niente avvisi né pallini nella
chat KST. Quando torni dai 2 metri in su riparte da solo e dopo un secondo rilegge gli aerei. La tua scelta non cambia: se
l'hai spento resta spento. La voce del menu dice quando è in pausa e perché. In **6 e 4 metri** fino alla 1.12.0 calcolava:
dalla 1.13 no.

### Cosa si vede nell'avviso

- «Tra 45 s · AZA123 (A320, medio) · FL350 (~10668 m)»: tempo, volo, tipo, taglia e quota;
- «Attraversa il volume comune IK0NHT – K1ABC (FN42)»;
- «Inizio 21:14:30 durata ~25 s»;
- Doppler a 144 e a 432 MHz;
- deriva a 144 e a 432 MHz, cioè di quanti Hz al secondo si sposta il segnale (dalla 1.15.0). In Q65 anche lo spostamento
  in una trasmissione e il **Max Drift consigliato**, con un pulsante per impostarlo;
- azimut ed elevazione per il rotore.

Pulsanti: **Punta il rotore** (azimut ed elevazione verso l'aereo), **Ignora**, **Zitto 10 min**.

### Opzioni (Accessori › Aircraft scatter ▸ Opzioni aircraft scatter…)

| Opzione | Di serie | Cosa fa |
|---|---|---|
| **Angolo di arrivo ottimale (miglior scatter)** | 3° | angolo dove lo scatter rende di più |
| **Scarta se l'angolo di arrivo è >** | 8° | scarta gli aerei troppo alti sopra la tratta (0 = nessun limite) |
| **Maschera dell'orizzonte** | accesa | scarta gli aerei sotto il tuo orizzonte |
| **Altitudine massima degli aerei** | nessun limite | scarta gli aerei oltre un livello di volo |
| **Corridoio di Fresnel** | 25 km | larghezza della fascia attorno all'asse fra te e il DX |
| **Anticipo della finestra** | 60 s | quanto prima arriva l'avviso |

La seconda linguetta, **Rotore**, dice dove si imposta il rotore: il pulsante **Impostazioni del rotore…** salva le opzioni
dell'aircraft scatter e apre *Impostazioni › Varie*, riquadro **Rotore** (vedi «Rotore»).

Se hai LIVETROPOVHF, NBMODES chiede se può leggerne i dati (solo lettura) per usare terreno e rifrazione al posto della
terra liscia 4/3.

### Da dove arrivano gli aerei e la finestra «Dati aerei» (1.11.0)

Le posizioni degli aerei si chiedono, nell'ordine, ad **adsb.fi**, alla fonte di riserva **VHF e Superiori** e a
**OpenSky**; ogni richiesta aspetta al massimo 20 secondi. Le richieste partono solo con l'aircraft scatter acceso, da
144 MHz in su (QO-100 escluso) e con i due locatori (il tuo e quello del DX).

- **☰ › Accessori › Aircraft scatter › Dati aerei (scambio con i servizi)…** mostra ogni scambio con i servizi: colonne
  Servizio, Richiesta, HTTP, Tempo, Byte, Limite rimasto ed Errore, e le schede **Tabella di controllo** (per ogni aereo:
  usato o scartato, e perché), **Testo ricevuto** e **Richiesta**. Le caselle **Solo usati** e **Ferma** aiutano a
  leggere. Se la finestra è vuota dice perché. Token e password non si vedono mai.
- **☰ › Accessori › Aircraft scatter › Fonte VHF e Superiori (file .feed)…** (o il pulsante nella finestra Dati aerei)
  imposta la fonte di riserva, un file .feed di Virtual Radar Server; le credenziali vanno nel portachiavi di sistema.

Serve quando non arrivano avvisi e vuoi capire se il problema è il servizio, la rete o i filtri sugli aerei.

### Mandare le finestre al DX

**Accessori › Aircraft scatter ▸ Aircraft scatter: invio finestre al DX (KST)…** prepara un messaggio per la chat ON4KST
dei 144 MHz con le prossime finestre (con la casella **«includi la frequenza e il periodo»**). **Invia** copia il testo:
incollalo tu nella chat KST con Ctrl+V. **Modifica** lo rende scrivibile. Se non ci sono finestre nei prossimi 15 minuti
NBMODES lo dice.

### Q65 per l'aircraft scatter

**Accessori › Aircraft scatter ▸ Q65 per aircraft scatter (15B, Max Drift 50)** prepara Q65 in un clic.

**Accessori › Aircraft scatter ▸ Aircraft scatter: deriva dei passaggi (Q65)…** (dalla 1.15.0) elenca i passaggi dei prossimi
15 minuti: volo, inizio, durata, Doppler, deriva in Hz/s sulla tua banda, spostamento in una trasmissione e Max Drift. Scegli
una riga e premi **Imposta Max Drift**: NBMODES non lo cambia mai da solo.

Max Drift non si legge in Hz/s, per questo il programma fa il conto. La regola viene da prove al simulatore, non in aria:

| Deriva in Q65-15B | Dove capita | Max Drift |
|---|---|---|
| fino a circa 1 Hz/s | quasi sempre in 144 MHz, spesso in 432 | **0**: si legge meglio e si vedono anche le altre stazioni in banda |
| oltre 1 Hz/s | 432 MHz con l'aereo vicino a una stazione, 1296 MHz e oltre | **50**: cerca la deriva, ma solo attorno alla tua frequenza RX (F Tol), e usa più CPU |

In 144 MHz, dopo «Q65 per aircraft scatter», conviene quindi rimettere Max Drift a 0.

> **PC vecchi**: il calcolo degli aerei per gli utenti della chat KST gira in un thread a parte, a bassa priorità, un
> lotto alla volta. Spegni l'aircraft scatter quando non ti serve: si fermano la lettura dalla rete e quel calcolo.

## Chat KST

### A cosa serve

La chat ON4KST è il punto d'incontro VHF per sked e QSO MS, tropo ed EME. NBMODES ha un client suo.

### Primo collegamento

1. **Accessori › Chat & Cluster ▸ Impostazioni chat KST…**: **Server** (di serie www.on4kst.info:23000), **Stanza della
   chat**, **Comando elenco utenti**, **Nome**, **Password**.
2. La password resta solo nel portachiavi di sistema (se manca, vale solo per questa sessione).
3. Apri **Accessori › Chat & Cluster ▸ Chat KST…**.

La stanza scelta vale dai 50 MHz in su; su **160 e 80 m** la chat va da sola nella stanza **Low Band**. Sulle altre bande
HF la chat resta spenta per risparmiare risorse.

### Come è fatta la finestra

- **Messaggi**: colonne UTC, Da, A, Loc, km, Messaggio. I messaggi per te hanno lo sfondo arancione, quelli della stazione del
  QSO lo sfondo giallo. Filtri: **Tutti**, **Per me**, **Solo QRV in questo modo**, **Nascondi lavorati**, e la distanza
  («qualsiasi distanza» o «entro … km»).
- **Utenti**: pallino verde (presente) o rosso (assente), Nominativo, Nome, Loc, km, Az°, **✈** (aereo), **PSK**,
  **Lavorato** (bande già lavorate), Ultimo. C'è anche la casella «cerca nominativo o locatore».
- **Scrittura**: «Messaggio, o comando che inizia con /». **Invia** (o Invio) lo manda; **A tutti** toglie il
  destinatario.

Segni nella colonna **✈**: **viola** = aereo ora nel volume comune, **rosso** = entro 3 minuti, **arancio** = aereo
allineato col percorso ma non abbastanza alto. Il **quadrato verde** nella colonna PSK = quella stazione ti sente su PSK
Reporter.

### Azioni su una stazione

**Clic** su un nominativo = apre la conversazione. **Doppio clic** = nominativo e locatore vanno in DX call. Sotto la
conversazione ci sono i pulsanti: **Metti in DX call**, **Sked?** (prepara una richiesta di sked sulla tua frequenza e
modo), **QRV qui**, **Punta il rotore**, **Aircraft scatter** (finestre verso quella stazione), **Lavorato**, **Salta**
(la mette in grigio per questa sessione).

Se l'ultimo messaggio della stazione scelta contiene una richiesta di sked (per esempio «sked 144.370 FSK441 1st»),
accanto ai pulsanti compare il pulsante arancione **«Sked: …»**: un clic mette in NBMODES DX call, frequenza, modo e
periodo di TX e avvia lo sked. Nella chat non parte niente: i messaggi preparati si mandano solo quando premi Invia.

**Esempio**: K1ABC scrive «pse sked 370 fsk u 2nd». Clicchi il pulsante «Sked: …»: NBMODES va su 144,370 in FSK441, ti
mette nel 2° periodo e accende lo sked del display MS.

## DX cluster

### Collegarsi

1. **Accessori › Chat & Cluster ▸ Impostazioni DX cluster…**: **Server** (computer:porta, con **Aggiungi server…**),
   **SSID** (dalla 1.17.0, vedi sotto), **Password** (solo nel portachiavi di sistema), **Comandi all'avvio**, **riconnessione automatica**,
   **server di riserva se il primo non risponde**, **Abilita gli spot su DXSummit**. **Prova collegamento** dice se il
   server risponde. Dalla 1.18.0 queste impostazioni sono un riquadro della finestra **Telnet cluster**.
2. Apri **Accessori › Chat & Cluster ▸ DX cluster…** (finestra separata).

**Con quale nominativo** (dalla 1.17.0). Nel cluster entri sempre col nominativo del **profilo in uso**: nella finestra delle
impostazioni si legge soltanto. Se carichi un altro profilo leggero (nome, nominativo e locatore), o cambi nominativo nelle
Impostazioni, NBMODES chiude il collegamento e dopo circa 3 secondi rientra col nominativo nuovo: gli spot escono a nome
dell'operatore che ha caricato il profilo. Se il cluster era spento, resta spento.

- Uno spot che aspettava ancora il collegamento parte dopo il nuovo accesso, col nominativo nuovo.
- **SSID**: il numero dopo il nominativo, per esempio 2 per IC8TEM-2. Serve solo se un altro programma usa lo stesso nominativo
  sullo stesso cluster. Vale per tutti i profili leggeri; quello che avevi già scritto resta.
- La **password** è del nominativo (con il suo SSID) con cui l'hai salvata: a un altro nominativo non viene mandata. Se serve,
  carica il profilo e scrivila una volta per ognuno.
- I **Comandi all'avvio** valgono per tutti, tranne password, nome, QTH, locatore e posta (`set/password`, `set/name`, `set/qra`…):
  quelli partono solo col nominativo di chi li ha scritti.

**Se il server non risponde** (dalla 1.13). Un server che accetta il collegamento e poi tace vale come uno che non
risponde. NBMODES riprova dopo 1, 2, 4, 8 e poi ogni 15 minuti, mai in trasmissione; appena il server risponde si
riparte da capo.

- Con un **server di riserva**, dopo due tentativi falliti si passa a quello. Il principale si riprova ogni 15 minuti e,
  quando risponde, si torna lì da soli. Se il principale blocca gli accessi per un po’, si passa subito alla riserva.
- Di serie la riserva è **dxmaps.com:7300** (DXMAPS): si cambia o si toglie nelle Impostazioni DX cluster. La password
  salvata non le viene mandata.
- Dopo 10 minuti senza dati NBMODES manda una riga vuota; se in 2 minuti non arriva niente, chiude e si ricollega.
- La riga **Rete** del riquadro Stato dice la causa: **rosso** per cluster principale, PSK Reporter, UDP, TCI e rigctld;
  **arancione** per gli altri servizi (per esempio DM4X) e quando lavora la riserva. **Riconnetti** riprova subito,
  anche DM4X.

### La finestra

- Filtri **Bande** (HF, 6 m, 4 m, 2 m, 70 cm, 23 cm) e **Modi** (FT8, MSK144, Q65, CW/SSB); casella **solo nuovi
  quadrati/DXCC**.
- Pulsante **POTA** (spento di serie): legge gli attivatori Parks on the Air ogni 90 s, solo con la finestra aperta; le
  righe POTA hanno lo sfondo verde.
- **Clic** su uno spot = QSY e DX call; **doppio clic** = QSY e chiamata. Con uno spot in CW o SSB il doppio clic fa solo
  QSY e nominativo, mai la TX automatica.
- Col doppio clic «Abilita TX» si accende solo quando la radio ha confermato la frequenza. Halt TX o un altro clic annullano
  la chiamata in attesa.
- In **FT8** e **FT4** la radio va sulla frequenza di lavoro e la nota RX sul DX: per uno spot a 14.075,3 kHz, dial 14.074 e
  nota 1300. Fuori dalle frequenze di lavoro il DX resta comunque nella banda audio; uno spot a kHz tondo si prende come
  dial. La nota TX non cambia. In Fox/Hound la radio va sulla frequenza dello spot e le note non cambiano.
- Se lo spot dice **FT4** e sei in FT8 (o il contrario), anche con un solo clic cambiano insieme frequenza e modo, e la
  trasmissione resta spenta: per chiamare scegli Tx1 e accendi Abilita TX. Con uno spot di un altro modo ancora (per esempio Q65)
  cambia solo la frequenza e la trasmissione non parte. In Fox/Hound il modo non cambia e la radio non si muove.
- Pulsanti **Spot manuale…**, **Comando cluster…**, **Impostazioni**, **Collega/Scollega** e (dalla 1.11.0)
  **Telnet / comandi…**.

### La finestra Telnet del cluster (1.11.0)

**☰ › Accessori › Chat & Cluster › Telnet cluster…** (o il pulsante **Telnet / comandi…**) mostra il testo del server
così come arriva, sulla stessa connessione della tabella: utile per dare comandi come `sh/dx 20` e leggerne la risposta.

- **Impostazioni** (dalla 1.18.0) apre accanto al testo le impostazioni del cluster; **Salva** e **Annulla** le richiudono. Non
  c'è più una finestra a parte: ci portano anche il menu e il pulsante **Impostazioni** della tabella.
- **Carattere…** (dalla 1.18.0): di serie Courier New, a larghezza fissa, così le colonne sono allineate. Si può cambiare e resta
  ricordato.
- Casella **Comando:** con la storia dei comandi dati, pulsante **Invia**.
- **Ferma scorrimento**, **Copia**, **Pulisci**, **Connetti**/**Scollega**; restano le ultime 1000 righe.
- Doppio clic su una riga «DX de»: QSY e nominativo, mai la trasmissione. Fra FT8 e FT4 cambia anche il modo.
- La password non compare mai. La password salvata parte solo quando il server la chiede davvero; una riga segreta
  scritta senza collegamento non parte e lo dice («(non inviata: non collegato)»).

### Mandare uno spot

Tasto destro su una decodifica: **Spot al DX cluster…** (e **Spot su DXSummit…** se l'hai abilitato). Si apre sempre una
finestra di conferma con frequenza, nominativo e commento modificabili (per DXSummit anche l'anteprima del testo) e la
casella **«aggiungi il segnale (… dB)»**; parte solo con **Invia spot**. Funziona anche con le righe FSK441 e JT6M.

**Spot automatico** (dalla 1.18.0, spento di serie). Nelle impostazioni del cluster accendi **spot automatico di ogni QSO messo
a log**: quando un QSO va a log, la stazione collegata viene segnalata col tuo nominativo, con frequenza, locatore, modo e
segnale. **Lo vedono tutti**, e non c'è conferma.

- Parte solo se il cluster è già collegato: se non lo è, lo spot si perde e non resta in attesa.
- La stessa stazione sulla stessa banda va una volta sola finché il programma resta aperto, contando anche gli spot fatti a mano.
- Non parte per i QSO via satellite e QO-100, per quelli finiti da più di 10 minuti, se la radio non risponde o ha già cambiato
  frequenza, con le decodifiche da un file WAV e per i QSO importati o aggiunti a mano nella finestra Log.
- Con la **Multi Answer** parte uno spot per ogni stazione registrata (nessuno col log diviso): con molte chiamate tienilo spento.

> **PC vecchi**: la tabella si ridisegna al massimo ogni 1,5 s anche se arrivano molti spot. Tieni accese solo le bande
> che ti servono.

### Cluster DM4X

Il cluster **DM4X** (dm4x.ddns.net:8500) inoltra gli spot di PSK Reporter. NBMODES si collega da solo quando è accesa
**Vista › Aspetto › Già lavorato ▸ Sottolineato giallo: mi ha ricevuto (PSKReporter)** (accesa di serie), col tuo
nominativo e «-7».

- Chi ti spotta viene **sottolineato in giallo subito**, per 30 minuti.
- Il locatore a 6 caratteri che chi spotta dichiara di sé corregge CALL3.TXT.
- Collegamento atteso fino a 60 s; nuovi tentativi dopo 1, 2, 4, 8 e poi ogni 15 minuti (dalla 1.13). Se DM4X tace, le
  sottolineature gialle arrivano solo da PSK Reporter.
- **Avviso «DM4X (chi ti riceve, da PSK Reporter): non collegato»** (dalla 1.17.0): non è un guasto e non devi fare niente.
  DM4X serve solo a sapere subito chi ti riceve; senza, lo sai da PSK Reporter, ogni 10 minuti. NBMODES riprova da solo e la
  riga si toglie quando il collegamento torna. L’avviso è **rosso** solo se un altro programma usa lo stesso nominativo su DM4X.

## Chi mi sente e avviso tropo/Es

### Chi mi ascolta

**Accessori › Finestre ▸ Chi mi ascolta (PSK Reporter)…**: i paesi che ti hanno ricevuto negli ultimi 30 minuti, per
banda (tendina con «tutte le bande»). Colonne: **Paese**, **Stazioni**, **Distanza massima**, **SNR medio**, **Azimut**.
Si aggiorna ogni 5 minuti («Aggiornato alle … UTC»).

**Strumenti › Mappa PSK Reporter** (in fondo al menu) apre invece nel browser la mappa di chi ha sentito il tuo nominativo
negli ultimi 15 minuti, sulla banda e sul modo attuali.

### Avviso tropo/Es

Funziona da solo, senza rete: usa solo le tue decodifiche FT8 e FT4 con il locatore.

- Soglie: oltre **800 km** in 2 m, 1,25 m, 70 cm, 23 cm (tropo); oltre **1500 km** in 6 m e 4 m (Es).
- Servono almeno **due stazioni diverse** nell'ultima mezz'ora nella stessa direzione (settori di 30°).
- La barra di stato scrive, per esempio, «TROPO apertura verso 300° su 2M: …» con le stazioni, la distanza e i dB.
- La stessa apertura non si ripete per mezz'ora.

## Rotore

### Rotore automatico sul DX

1. Avvia il server del rotore: **rotctld** di Hamlib (di solito porta 4533) oppure **PstRotator** con il controllo UDP
   (porta 12040).
2. Apri **☰ › Strumenti › Rotore (PstRotator o rotctld)…**: dalla 1.13 apre *Impostazioni › Varie*, riquadro
   **Rotore**. Scegli il **Protocollo:** (**PstRotator (UDP)**, di serie, o **Hamlib rotctld (TCP)**), **Host:** e
   **Porta:**.
3. Spunta **Gira l'antenna col doppio clic su una decodifica** e premi **OK**. Togliendo la spunta il rotore si spegne.
4. Da qui in poi, quando scegli un DX col doppio clic e il suo locatore è noto, l'antenna gira verso di lui. Se il DX è
   fuori dal lobo (25°) la barra di stato scrive «K1ABC è fuori dal lobo dell'antenna (antenna 40°, DX 75°)».

**Punta il rotore** c'è anche nell'avviso dell'aircraft scatter (azimut ed elevazione) e nel menu della chat KST.

> **Attenzione**: se l'antenna non gira, controlla che il protocollo sia quello del tuo server (PstRotator o rotctld).

### La finestra «Stazione»: rotore e wattmetro

**☰ › Strumenti › Stazione (rotore, potenza, ROS)…** (nuova nella 1.11.0) apre una finestra che puoi tenere aperta
accanto alla principale:

- riquadro **Rotore** (se il rotore è acceso): la posizione **Adesso**, la casella **Azimut** col pulsante **Gira**,
  **Stop**, **Al DX** e **Percorso lungo** (con i gradi). A rotore spento dice «Rotore spento.» e offre **Impostazioni del
  rotore…**, che apre il riquadro **Rotore** delle Impostazioni;
- riquadro **Wattmetro (dalla radio)**: **Potenza**, **ROS** e **ALC** letti dalla radio, solo in trasmissione, con le
  stesse soglie di colore della barra di stato.

A finestra chiusa non chiede niente al rotore e alla radio: non pesa sul PC. Amplificatore e commutatore d'antenna
arriveranno in una fase successiva.

### Rotore sui punti HOT A/B (meteor scatter)

**A cosa serve.** In meteor scatter le scie rendono meglio puntando un po' a lato della tratta (vedi «Hot spot» nel
capitolo «Meteor scatter»). Dalla 1.11.0 il rotore può andare da solo su quei punti invece che sulla direzione diretta.

**Dove.** **☰ › Strumenti › HOT A/B del meteor scatter per il rotore…** apre *Impostazioni › Varie*, riquadro **Rotore**
(dalla 1.13; prima era una finestra a parte). Le scelte HOT:

- **Meteor scatter: manda il rotore su HOT A o HOT B invece che sulla direzione diretta** (spenta di serie);
- **Punto HOT**: **Automatico** (il lato migliore adesso per le meteore sporadiche), **HOT A** (a sinistra della tratta)
  o **HOT B** (a destra);
- **Metodo**: la tabella dell'AMS (come WSJT-X) oppure il calcolo geometrico, con **Distanza dalla tratta** e **Quota
  delle scie** (la quota cambia solo l'elevazione).

**Come funziona.** Vale in MSK144, FSK441, JT6M, JTMS e ISCAT (l'aircraft scatter usa sempre la direzione diretta).
Con la casella accesa il rotore (doppio clic sul DX, chat KST) e l'etichetta dell'azimut usano l'azimut HOT. Con
**Automatico** il lato si sceglie **all'inizio dello sked** e resta quello finché non cambi DX: a metà sked l'antenna
non si muove, anche se con l'ora il lato migliore cambia.

**Esempio.** Fai uno sked in MSK144 con IK0ABC a 900 km. Con la casella accesa e «Automatico», al doppio clic sul suo
nominativo il rotore va sul lato migliore in quel momento (per esempio HOT A) e ci resta per tutto lo sked.

### File di stato per i programmi del rotore (YA-ROT e simili)

NBMODES scrive `nbmodes_status.txt` e `wsjtx_status.txt` nella cartella temporanea dell'istanza:
`%TEMP%\NBMODES-IC8TEM` (con più istanze, avviate con `--rig-name=<nome>`, `%TEMP%\NBMODES-IC8TEM - <nome>`). Non è la
cartella di **File › Log ▸ Apri la cartella del log**, e si cancella alla chiusura del programma.

- Una sola riga, campi separati da `;`, come `mshv_status.txt` di MSHV: frequenza RX in MHz col punto; modo; nominativo
  DX; rapporto; modo TX; locatore DX (`n/a` se manca).
- Esempio: `144.174;FT8;K1ABC;-15;FT8;FN42`.
- Il file si aggiorna appena cambiano frequenza, modo, rapporto, nominativo o locatore DX, ed è sostituito in un colpo
  solo: chi lo legge non lo trova mai a metà.
- **Punti HOT (dalla 1.11.0).** Con la casella HOT accesa e un modo meteor scatter, solo `nbmodes_status.txt` ha tre
  campi in più in fondo: l'azimut HOT in gradi interi, la lettera A o B e il lato sul terreno (N, E, S o W). Esempio:
  `144.36;MSK144;IK0ABC;26;MSK144;JN61;262;A;S`. `wsjtx_status.txt` resta sempre di sei campi, uguale a WSJT-X, così
  i programmi che leggono il file di WSJT-X non trovano campi sconosciuti. YA-ROT dalla 1.0.4 legge i punti HOT.

# Satelliti e crossband

## A cosa serve

**Strumenti › Crossband RX/TX (satelliti, split)...** serve quando ricevi su una frequenza e trasmetti su un'altra banda
o molto lontano:

- **QO-100 FT8** (TX 2400,040 / RX 10489,540) e **QO-100 FT4** (TX 2400,044 / RX 10489,544), trasponder non invertente;
- **RS-44** (TX 145,935-145,995 / RX 435,610-435,670), invertente;
- **160 m Asia** (TX 1840 / RX 1908 kHz);
- **Coppia personale**.

## Prima di cominciare

1. **Impostazioni › Radio › Operazione in Split**: **«Rig»** o **«Simula»**. RX e TX vanno alla radio separatamente. Su
   QO-100 e RS-44 lo split lo accende il programma, anche se qui c'è «Nessuno».
2. Con transverter, upconverter o LNB: gli oscillatori locali vanno in **Impostazioni › Frequenze › Informazioni
   Stazione**: l'offset RX sulla banda di discesa, l'offset TX sulla banda di salita. Per RS-44 le righe sono 70cm e 2m.
3. Con un trasponder invertente si trasmette in LSB, altrimenti i toni arrivano capovolti. Su **RS-44** ci pensa il
   programma. Con una coppia personale invertente: **Impostazioni › Radio › Modo** su «Nessuno» e VFO di TX in LSB/LSB-D
   sulla radio, altrimenti la TX è rifiutata.

## Passi

1. Apri **Strumenti › Crossband RX/TX (satelliti, split)...**.
2. Scegli la **Coppia RX/TX:** dalla tendina (o **Spento** per tornare normale).
3. Per una **Coppia personale**: **Trasponder:** non invertente (TX = RX + scostamento) o invertente (TX = somma − RX);
   **Dial RX:**; **Scostamento TX da RX:** oppure **Somma salita + discesa:**; **Salita da:** / **Salita fino a:** (fuori
   da questo tratto la TX è rifiutata; 0 = non controllare); **Satellite (SAT_NAME nel log):**, per esempio AO-7 (vuoto =
   non è un satellite).
4. **Correzione RX (deriva LNB):** si somma alla frequenza di ricezione mandata alla radio (quella mostrata non cambia).
   Regolala finché il beacon o il tuo segnale cadono dove devono.
5. Leggi la riga di prova: «Dial RX 10489,540 MHz → TX su 2400,040 MHz con l'audio a 1500 Hz (non invertente)». Se la
   TX non è valida compare un avviso.
6. Premi **OK e vai alla frequenza RX**.

## Cosa si vede e come trasmette

- La coppia è attiva solo quando il dial RX è vicino alla sua frequenza; altrove tutto funziona come sempre.
- Sotto la frequenza compare **«⇄ TX … MHz»** con il nome della coppia, **arancione** se la TX sarebbe rifiutata. Il
  fumetto dice RX, TX e dial mandato alla radio.
- La **trasmissione non è mai automatica** ed è rifiutata se la radio non è sulla frequenza di TX calcolata, se la salita
  è fuori dal trasponder o se l'Operazione in Split è spenta. Il motivo esce in una finestra «Crossband: trasmissione
  rifiutata».

## Split libero (radio solo per il PTT)

Casella **«Split libero: la radio serve solo per il PTT»**: per chi non ha il CAT sulla radio di salita.

- **Impostazioni › Radio › Rig** su **«None»** con il PTT **DTR** o **RTS** sulla porta COM della radio (o il VOX), e
  **Operazione in Split** su **«Nessuno»**.
- NBMODES non manda nessuna frequenza di TX: regoli tu la radio. Esempio QO-100: radio a 432,040 MHz con un up-converter
  da 1968 MHz = salita 2400,040 MHz.
- Con una radio via CAT la TX è rifiutata con un avviso che spiega cosa cambiare.

## Il log

Il QSO va nel log come lo vuole LoTW: salita in FREQ/BAND, discesa in FREQ_RX/BAND_RX, **PROP_MODE SAT** e **SAT_NAME**
(per QO-100: salita 13cm, discesa 3cm, SAT_NAME QO-100). Già lavorati e avvisi di banda nuova usano la banda di salita.
Dalla 1.13.0 c'è anche il modo del satellite, **SAT_MODE**: VU per RS-44, SX per QO-100, le sigle di eQSL.
Con QO-100 i campi satellite si scrivono anche a coppia spenta, se il dial è nel tratto di discesa (10489,500-10490,000)
o di salita (2400,000-2400,500).

Nella finestra **Log QSO** questi campi sono già compilati; tranne **Frequenza TX** si possono cambiare prima di OK. Dopo il
QSO tornano le tue scelte: un QSO in HF non resta segnato SAT. Con una coppia personale fra due bande senza sigla **Modalità
Sat** resta vuota.

Per **RS-44**: salita 2m, discesa 70cm, SAT_NAME RS-44, con le frequenze del satellite senza Doppler. LoTW conferma un QSO
via satellite se combaciano nominativi, banda, modo, satellite, PROP_MODE e ora (entro 30 minuti): la frequenza esatta non
conta.

**Esempio**: IT9FTP riceve QO-100 con un LNB e trasmette con una radio a 432 MHz e un up-converter. Sceglie «QO-100 FT8»
e Split libero; il QSO con IK0NHT va nel log come 13cm/3cm SAT, non come 70 cm.

## QO-100 con un clic (1.13.0)

La pillola **QO-100** della riga Banda fa tutto: mette la coppia di frequenze, manda la radio in salita, riceve dall'SDR o
dalla radio e, in FT8 e FT4, accende il **full duplex**. La coppia scelta in *Strumenti › Crossband* per un'altra banda
non si tocca. Una volta sola controlla gli oscillatori dei convertitori. Nella **vista JTDX**, che non ha le pillole, scegli
la riga con **(QO-100)** nella tendina delle frequenze: fa le stesse cose.

**Esempi per tipo di stazione**

- **SDR sull'LNB e radio a 432 MHz con up-converter** (la più comune): l'SDR riceve, la radio sta sempre sulla salita. In
  **Impostazioni › Frequenze › Informazioni Stazione** metti l'offset TX del convertitore sulla riga **13cm** (per 432 →
  2400 MHz: −1968 MHz) e in **Impostazioni › QO-100** l'oscillatore dell'LNB (di solito 9750 MHz). Lo split può restare
  spento. Trasmetti e sul waterfall vedi tornare il tuo segnale: è la prova che va tutto.
- **Una radio sola con LNB e up-converter**: servono i due offset, RX sulla riga **QO-100** (o 3cm) e TX sulla riga
  **13cm**, e **Operazione in Split** su «Rig» o «Simula». Se la radio non riceve mentre trasmette, in TX la cascata resta vuota: è
  normale, il resto funziona come sempre. Con IC-9700, IC-9100 e IC-910H, split su «Rig» e i due convertitori su bande
  diverse (per esempio 144 e 432 MHz), la radio va da sola in modalità satellite e riceve anche in TX.
- **Radio senza CAT** (solo PTT): usa lo **Split libero** descritto sopra. Il full duplex vale lo stesso, con l'SDR.
- **Stazione già regolata a mano** (offset TX messo da te nella riga di stazione, linguetta QO-100 spenta): NBMODES non
  cambia niente, accende solo il full duplex.

**Che cosa si vede in full duplex**

- La tua trasmissione che torna dal satellite è la riga con **«mia eco»**. I Hz accanto sono lo scarto di tutta la catena:
  se crescono, è la deriva dell'LNB (aggancio al beacon o **Correzione RX**).
- Le righe delle altre stazioni arrivano anche nei tuoi periodi di trasmissione. Le risposte automatiche, la Multi Answer
  e la caccia guardano solo i periodi in cui ascolti.
- L'avviso «Audio di ricezione muto» e il riavvio della scheda aspettano la fine della trasmissione: molte radio in TX
  sono mute per costruzione.
- Sul QO-100 il DT delle righe non corregge l'orologio: il segnale arriva sempre un quarto di secondo dopo (circa 76.000 km
  fra salita e discesa).

> **PC vecchi**: in full duplex si decodifica in ogni periodo, anche mentre trasmetti. Su un PC a 2 core scegli **solo
> FT8** (o solo FT4) in **Impostazioni › QO-100**.

## RS-44 con un clic (1.13.0)

La pillola **RS-44** della riga Banda mette FT4 su 435,612 MHz in USB (discesa) e 145,993 MHz in LSB (salita). Il
trasponder è invertente: se alzi il dial di ricezione, la salita si abbassa (salita = 581,605 MHz − discesa). Nella
**vista JTDX**, che non ha le pillole, scegli la riga con **(RS-44)** nella tendina delle frequenze: fa le stesse cose.

**Una volta sola**: scrivi il locatore a **6 caratteri** in **Impostazioni › Generale** e controlla che l'orologio del PC
sia giusto: la posizione del satellite dipende da tutti e due. I dati orbitali arrivano da soli al primo clic.

**Esempi per tipo di stazione**

- **Una radio sola che riceve mentre trasmette** (IC-9700, IC-9100, IC-910H, FT-847): **Operazione in Split** su «Rig». La
  radio va da sola in modalità satellite; sulle Icom Main riceve a 435 MHz e Sub trasmette a 145 MHz. Sul waterfall vedi
  tornare il tuo segnale. Quando esci da RS-44 (o da QO-100) NBMODES la spegne, anche se l'avevi accesa tu: sulle altre
  bande la radio trasmetterebbe dal Sub, cioè su una frequenza diversa da quella che leggi.
- **Una radio sola che non riceve mentre trasmette** (TS-2000, IC-7100, FT-991, FT-857, FT-818): **Operazione in Split** su
  «Simula». A ogni trasmissione la radio passa a 145 MHz in LSB, poi torna a 435 MHz in USB. In TX la cascata resta
  vuota: è normale. Sulla TS-2000 tieni spento **SAT**: NBMODES non usa la sua modalità satellite.
- **Radio in salita e SDR in ricezione**: l'SDR ascolta a 435 MHz e la radio sta sempre sulla salita in LSB, quindi basta
  anche una radio per i soli 2 metri. Se quell'SDR di solito sta sull'LNB del QO-100, nella finestra del satellite scegli
  «L'SDR, con l'antenna dei 70 cm attaccata diretta (senza convertitore)».
- **Radio senza CAT** (Rig «None», PTT su DTR, RTS o VOX): la riga del satellite dice quali frequenze mettere a mano, col
  Doppler già contato: «metti RX 435,618 000 · metti TX 145,991 000». Cambiano circa una volta al minuto. Metti tu la
  ricezione in USB e la trasmissione in LSB.

**Che cosa si vede**

- La riga del satellite, in ogni vista: «RS-44 · el 34° az 212° · Doppler RX +5,9 TX -2,0 kHz · fino alle 18:42 UTC ·
  massimo 56°». Col satellite sotto l'orizzonte dice l'ora del prossimo passaggio e da quale azimut sorge. È arancione se
  il satellite è sotto l'orizzonte, se i dati orbitali hanno più di 14 giorni o se la trasmissione sarebbe rifiutata.
- Un clic sulla riga (o **Strumenti › Satellite RS-44…**) apre i prossimi sei passaggi, i dati orbitali con **Aggiorna
  ora** e **Incolla…**, la scelta **Chi riceve RS-44** e **Lascia RS-44**.
- Il dial a video non si muove: è la frequenza del satellite. La radio si sposta fra un periodo e l'altro; durante il
  periodo il programma corregge l'audio, in ricezione e in trasmissione.

**Quando trasmetti**

- Mai fuori da 145,935-145,995 MHz, Doppler compreso. Con la frequenza audio di TX sopra i 1100 Hz non succede; se
  succede, la finestra dice quali valori usare.
- Satellite sotto l'orizzonte: CQ, Multi Answer e Caccia si fermano e non ripartono da soli al passaggio dopo.
- Senza locatore o senza dati orbitali si trasmette senza Doppler: la riga lo dice in arancione.

**Esempio**: alle 17:05 UTC clicchi **RS-44**. La riga dice «RS-44 sotto l'orizzonte · prossimo passaggio 17:20-17:38 UTC,
fino a 41°, da azimut 190°»: punti l'antenna a sud. Alle 17:21 compaiono i primi CQ: doppio clic e rispondi, come su ogni
altra banda. Alle 17:38 il satellite tramonta e, se stavi chiamando CQ, il CQ si ferma.

## QO-100 con l'SDR (linguetta QO-100)

Se ricevi QO-100 con un SDR sull'illuminatore, c'è la linguetta **Impostazioni › QO-100** (dopo Frequenze).

1. Spunta **«Usa QO-100 (trasponder a banda stretta)»**: NBMODES sceglie da solo la coppia crossband QO-100 e mostra il
   pulsante di banda **QO-100**. Se togli la spunta il pulsante sparisce.
2. Nella tendina **Dial di partenza:** scegli cosa usare: «FT8 e FT4», «solo FT8» o «solo FT4».
3. **LO dell'LNB:** (di solito 9750 MHz; è lo stesso offset del transverter di **File › Sorgente SDR in ricezione…**).
   La salita è sempre la discesa − 8089,500 MHz.
4. **Allineamento col beacon**: **«Aggancio automatico continuo al beacon PSK»**, con **Ricerca entro:**, **Correzione
   attuale:**, **Senza beacon:** «tieni l'ultima correzione» o «torna a zero», e il pulsante **Azzera la correzione**.
5. **Ricevi dall'SDR:** acceso, con le stesse opzioni e le stesse sorgenti di **File › Sorgente SDR in ricezione…**.
   Quello che non tocchi qui resta come l'hai scelto là.

Nella finestra principale, con «FT8 + FT4», ci sono **due liste** sulla stessa frequenza: FT8 sempre a sinistra, FT4 a
destra. La lista del modo di TX ha la scritta **«TX qui»**; l'altra decodifica in parallelo col decoder di MSHV e dice
«solo ascolto · doppio clic per trasmettere in …». Il doppio clic su una riga dell'altra lista passa a quel modo (a TX
finita) e risponde. Sotto la frequenza la riga dice TX, radio e beacon.

**Apri la vista larga…** apre **«Vista larga QO-100 (dall'SDR)»**: tutto il trasponder, il segmento digitale o la zona
attorno al beacon. Clic nello spettro = sposta il dial RX lì (solo nel segmento digitale); rotella = zoom; trascina =
scorri. In alto lo stato del beacon («Beacon agganciato», «Cerco il beacon»), lo scarto dell'LNB e il S/N.

> **PC vecchi**: la seconda lista fa girare un decoder in più. Su un PC a 2 core scegli **solo FT8** (o solo FT4).

## Errori comuni

- **«La TX è rifiutata»**: la radio non è sulla frequenza di TX della coppia, oppure l'Operazione in Split è su «Nessuno»
  senza Split libero. Leggi il motivo nella finestra.
- **QSO a 70 cm nel log invece che via satellite**: la coppia era spenta e il dial era fuori dal tratto QO-100. Accendi la
  coppia giusta.
- **«RS-44 · niente Doppler»**: manca il locatore, oppure i dati orbitali non sono arrivati. Clicca sulla riga e premi
  **Aggiorna ora**; senza Internet incolla le due righe di RS-44 prese da celestrak.org con un altro computer.
- **RS-44: una stazione scivola in frequenza**: non corregge il suo Doppler, e a metà passaggio può non decodificarsi. Se
  scivolano tutte, controlla l'orologio del PC e il locatore.
- **RS-44: «La radio non ha accettato…» durante il passaggio**: un comando CAT è andato perso. NBMODES riprova da solo una
  volta, dopo 2 secondi; se vedi l'avviso premi **Riprova**. Poi riaccendi **Abilita TX**, che resta spento.
- **I segnali scivolano**: è la deriva dell'LNB. Usa l'aggancio al beacon o la **Correzione RX**.

# SDR e ascolto a banda larga

Un SDR (ricevitore software) riceve un pezzo intero di banda, non un solo canale. NBMODES lo può usare in quattro modi:

| Uso | A cosa serve | Dove si accende |
|---|---|---|
| **Ricezione dall'SDR** | l'SDR prende il posto della scheda audio; la TX resta sempre sulla radio | File › Sorgente SDR in ricezione… |
| **Doppio ascolto** | radio e SDR ascoltano insieme, sulla stessa frequenza o su due frequenze diverse | File › Sorgente SDR in ricezione… e pannello «Altro…» del blocco di ascolto |
| **Ascolto a banda larga HF** | decodifica molti canali FT8/FT4/FT2 insieme per scoprire dove lavorano i DX | Strumenti › Ascolto a banda larga HF (SDR)… |
| **MAP65 e QMAP** | manda l'I/Q ai due programmi per l'EME a larga banda e li apre già pronti | Strumenti › MAP65 / QMAP / MSKMAP dall'SDR… |

Nessuna di queste funzioni trasmette: con l'SDR si riceve soltanto.

## Sorgenti SDR

### Dove si trova

**File › Sorgente SDR in ricezione…** apre la finestra **«Sorgente SDR in ricezione»**. Qui scegli l'SDR, la frequenza
centrale e tutte le opzioni di questo capitolo. Le scelte valgono dopo **OK**.

### Le sorgenti

Nella tendina **Sorgente** trovi:

| Sorgente (inizio del nome a video) | Cosa scrivere in «File o DLL» | Note |
|---|---|---|
| **File WAV I/Q (I a sinistra, Q a destra)** | il file WAV (pulsante **Sfoglia…**) | per provare senza SDR, con una registrazione |
| **DLL ExtIO** | la DLL ExtIO | solo Windows; a 32 o a 64 bit (vedi sotto) |
| **SDRplay RSP (API SDRplay 3.x)** | niente | serve l'API di SDRplay, da installare a parte; sotto ci sono **Stato LNA**, **riduzione di guadagno** e **AGC** |
| **TCI I/Q (ExpertSDR, SunSDR…)** | l'indirizzo, per esempio `localhost:40001` | vuoto = lo stesso server TCI della radio |
| **IC-7610 (automatico)** (1.18.0) | niente; oppure la `ExtIO_IC7610.dll` o la FTD3XX.dll | solo Windows; NBMODES sceglie da solo fra la DLL di Icom e la FTD3XX.dll (vedi [NBMODES con l'IC-7610 come SDR, passo per passo](#nbmodes-con-lic-7610-come-sdr-passo-per-passo)) |
| **IC-7610 diretto, porta I/Q [USB 2]** (Linux e macOS; in Windows se l'avevi già salvata) | niente (ricerca automatica), oppure la FTD3XX.dll o la sua cartella | serve il driver FTDI D3XX e una **FTD3XX.dll della stessa larghezza di NBMODES** (64 o 32 bit, vedi sotto) |
| **I/Q da scheda audio stereo (FUNcube, Softrock, FiFi-SDR)** | il nome della scheda audio | |
| **SDRangel (tutti gli altri SDR)** | il programma SDRangel o il suo script di avvio | API su 127.0.0.1:8091, I/Q su UDP 9998 |
| **RTL-SDR via rete (rtl_tcp)** | indirizzo e opzioni, per esempio `192.168.1.20:1234 gain=30` | vuoto = 127.0.0.1:1234 |
| **SpyServer (Airspy, HF+, RTL-SDR via rete, solo ricezione…)** (1.11.0) | indirizzo e opzioni, per esempio `192.168.1.20:5555 rate=48000 gain=10` | vuoto = 127.0.0.1:5555; il campionamento lo decide `rate=` (di serie 48000), non la tendina; `gain=` vale solo se il server lascia comandare |
| **KiwiSDR I/Q (ricevitore HF via rete…)** (1.11.0) | indirizzo e opzioni, per esempio `kiwi.example.org:8073 pwd=segreto ritardo=0,8` | 0-30 MHz; segue la frequenza della radio; il DT si corregge con l'ora GPS del KiwiSDR |
| **KiwiSDR audio (USB demodulata dal ricevitore…)** (1.11.0) | come sopra, per esempio `kiwi.example.org:8073 ritardo=1 comp=0` | la più leggera per la rete; il secondo canale solo sulla frequenza della radio, niente banda larga |
| **RTL-SDR, Airspy R2 e Mini, Airspy HF+, HackRF su USB** | il numero di serie | vuoto = il primo trovato; serve la libreria del ricevitore, a 64 o 32 bit come NBMODES |
| **SoapySDR (Lime, Pluto, USRP, bladeRF…)** | per esempio `driver=lime` | vuoto = il primo trovato; serve SoapySDR col modulo del ricevitore |
| **HPSDR protocollo 1 (Hermes-Lite 2, ANAN, Red Pitaya)** | l'indirizzo IP | vuoto = ricerca automatica; NBMODES riceve soltanto |

Gli SDR dell'elenco li comanda direttamente NBMODES. **Tutti gli altri SDR si comandano con SDRangel**, che è un programma
a parte e non è incluso. Anche l'API SDRplay e le DLL ExtIO non sono incluse: si installano dai siti dei costruttori. Per l'IC-7610
vedi più sotto quello che c'è nell'installatore (1.12.0).

**Chi ha fatto cosa.** La lettura diretta dell'IC-7610 dalla porta [USB 2] viene da **ic7610ftdi** di Christoph Berg
DF7CB (licenza MIT). **SDRangel** è di Edouard Griffiths F4EXB (GPLv3): è un programma a parte, NBMODES lo comanda da
fuori.

**Ricevitori in rete (1.11.0): KiwiSDR e SpyServer.** Servono solo a ricevere: la trasmissione resta sempre sulla
radio e la frequenza segue quella della radio. `ritardo=` (in secondi) compensa il ritardo della rete; sopra 2 secondi
compare un avviso. Gli errori (per esempio «KiwiSDR: troppi utenti, tutti i canali sono occupati»)
compaiono in rosso nella barra di stato, senza finestre. Se è il gestore del KiwiSDR a chiudere (posti pieni, password, minuti
del giorno finiti, inattività, indirizzo escluso) NBMODES si ferma, lo dice in un riquadro e non riprova da solo, nemmeno se
lo chiudi e lo riapri coi minuti del giorno finiti: premi **OK** in **File › Sorgente SDR
in ricezione** quando vuoi riprovare. Se cade la rete riprova da solo, sempre più di rado e al massimo quattro volte, poi si
ferma e lo dice. Nel doppio ascolto queste
sorgenti contano sempre come **ricevitore remoto** (vedi «Doppio ascolto»). Con il KiwiSDR il pulsante **Calibra…** non
usa la correzione ppm. Nessuna delle tre è ancora stata provata con un server vero: segnala a IC8TEM come va.

**Ascoltare un KiwiSDR online e decodificare l'FT8, passo per passo (1.18.0).**

1. Modo **FT8**, e scegli la banda, per esempio 20 m. **La frequenza del KiwiSDR è quella di NBMODES**: con la radio collegata segue la
   radio; senza radio metti **None** come radio in **File › Impostazioni › Radio** e scegli la banda nella finestra principale.
2. **File › Sorgente SDR in ricezione…**, spunta **Ricevi dall'SDR al posto della scheda audio** e scegli la sorgente **KiwiSDR I/Q**.
   Corregge da sola il ritardo della rete, se il ricevitore ha l'ora GPS.
3. **Elenco pubblico…** apre nel tuo browser l'elenco dei KiwiSDR. Scegline uno con un posto libero, copia l'indirizzo della sua
   pagina e **chiudi la pagina**, perché occupa un posto.
4. Incolla l'indirizzo così com'è, anche con `http://`, frequenza e modo: NBMODES tiene solo quello che serve e mostra accanto a ✓
   l'indirizzo capito. La frequenza scritta nell'indirizzo non conta. Dopo uno spazio puoi aggiungere `pwd=segreto` o `ritardo=1`.
5. L'**Offset del transverter** deve essere 0. Premi **OK**. Se hai la radio, alla domanda sul doppio ascolto **Una fonte sola** decodifica solo
   il KiwiSDR.
6. **Monitor** acceso e **Abilita TX** spento: le decodifiche arrivano alla fine del periodo.

Quando riceve il KiwiSDR le decodifiche **non vanno a PSK Reporter né a LiveCQ** (dalla 1.19.0): le ha sentite la sua antenna, non la tua.
Vale anche per la banda larga e per l'ultimo periodo dopo averlo spento.

I ricevitori usati restano nella tendina **Ricevitori usati e preferiti**: ★ tiene un ricevitore in cima, ✕ lo toglie. La password di un
ricevitore resta scritta in chiaro nelle impostazioni, come l'indirizzo. Quando hai finito togli la spunta del punto 2: molti ricevitori
hanno pochi posti e un limite di minuti al giorno. Senti con l'antenna di un altro: se non vuoi che le stazioni risultino ricevute dal
tuo locatore, togli l'invio a PSK Reporter in **File › Impostazioni › Segnalazione**.

**Altri ricevitori online (WebSDR, OpenWebRX).** NBMODES non ci si collega: servono il tuo browser e un cavo audio virtuale, per esempio
VB-CABLE. Manda il suono del browser a **CABLE Input**, e in NBMODES scegli **CABLE Output** come ingresso in **File › Impostazioni ›
Audio**. Nella pagina scegli USB e un filtro largo, e in NBMODES la stessa banda. Se il **DT** è alto per tutte le stazioni, è il ritardo della
pagina: oltre 1 secondo e mezzo le decodifiche si perdono. Spegni la cascata della pagina, che pesa sul processore.

**DLL ExtIO a 32 e a 64 bit (1.13.0).** Quasi tutte le ExtIO fatte per HDSDR sono a 32 bit. NBMODES a 64 bit le apre con un suo
piccolo programma, `extio32\nbm-extio32.exe`, che parte e si chiude da solo; quelle a 64 bit con `nbm-extio64.exe`. Non devi
scegliere niente: scrivi la DLL in **File o DLL** e NBMODES guarda di che tipo è. NBMODES a 32 bit apre solo le DLL a 32 bit.
Lascia la DLL nella sua cartella: spesso ha bisogno dei file che le stanno accanto. Se la DLL si blocca o si chiude, NBMODES
resta aperto e lo dice nella barra di stato; se non risponde, dopo 30 secondi. Con la DLL a 32 bit di Icom e una
IC-7610 vera funziona (vedi [NBMODES con l'IC-7610 come SDR, passo per passo](#nbmodes-con-lic-7610-come-sdr-passo-per-passo)); con le altre
DLL non è ancora stato provato: segnala a IC8TEM come va.

**IC-7610 diretto: la FTD3XX.dll deve avere la stessa larghezza di NBMODES (1.12.0).** Il pacchetto USB I/Q di Icom è
fatto per HDSDR, che è a 32 bit: mette una FTD3XX.dll **a 32 bit** nella cartella di HDSDR. NBMODES a 64 bit non può
usarla. Cosa fare con NBMODES a 64 bit:

1. controlla che la radio abbia il **firmware 1.20 o successivo**. Spegnila e lascia **staccato** il cavo della porta
   [USB 2]: Icom chiede di non collegarla prima di avere installato il driver. Poi avvia il pacchetto di Icom, che è nella
   cartella `drivers\icom-ic7610-usb-iq` di NBMODES: `setup64.exe` se Windows è a 64 bit, `setup32.exe` se è a 32 bit.
   Alla fine collega la [USB 2] a una porta USB 3 del PC, con un cavo USB 3 corto e senza hub, e accendi la radio. In
   *Gestione dispositivi*, sotto i controller USB, deve comparire **IC-7610 I/Q OUT Port**. HDSDR a NBMODES non serve;
2. dal sito FTDI, pagina **D3XX Drivers**, scarica il pacchetto per Windows e prendi la **FTD3XX.dll a 64 bit**
   (cartella x64 o amd64 del pacchetto);
3. copiala nella cartella `bin` di NBMODES, quella di `nbmodes.exe` (il messaggio di NBMODES la scrive per intero);
   oppure lasciala dove vuoi e scrivi in **File o DLL** della **Sorgente SDR in ricezione** il suo percorso (pulsante
   **Sfoglia…**) o la sua cartella. Una DLL con un altro nome (per esempio una ExtIO rimasta da prima) viene ignorata;
   dalla 1.18.0, se è la `ExtIO_IC7610.dll` di Icom, NBMODES passa da solo alla scelta automatica.

Con NBMODES a 32 bit va bene la FTD3XX.dll a 32 bit di HDSDR: la trova da solo. NBMODES cerca la DLL in quest'ordine:
il percorso scritto in **File o DLL**, la cartella di `nbmodes.exe`, `System32`, le cartelle HDSDR e FTDI in Program
Files (64 e 32 bit), le cartelle Icom e FTDI, la cartella del driver D3XX in Windows (DriverStore), e per ultimo la
ricerca di Windows (PATH). Prima di caricare una DLL guarda se è a 32 o a 64 bit. Se trova solo quella dell'altra
larghezza lo dice, con il percorso: per esempio «Trovata FTD3XX.dll a 32 bit in C:\Program Files (x86)\HDSDR\FTD3XX.dll:
questo NBMODES è a 64 bit e ha bisogno della FTD3XX.dll a 64 bit…». Nel registro verboso (`NBMODES-verbose.log`) c'è
una riga per ogni percorso provato, con l'esito: non trovata, 32 bit, 64 bit, caricata, non caricata (con l'errore di
Windows), funzioni mancanti.

**Uso dell'IC-7610 diretto.** L'I/Q è quello della banda **Main**, largo circa ±830 kHz attorno alla sua frequenza: il
secondo canale e la banda larga ricevono solo lì dentro. Tieni scelta la banda Main sulla radio. HDSDR deve essere chiuso:
la porta la usa un programma per volta. Se la radio è spenta o stacchi il cavo, NBMODES avvisa e riprova da solo ogni 5
secondi. Se il messaggio dice che Windows non vede la radio, controlla cavo e porta; se dice che manca il driver, installa
il pacchetto di Icom come sopra. Nel registro verboso, una volta al minuto, c'è quanta parte dell'I/Q è arrivata: deve
essere vicina al 100 %. *Questa sorgente è ancora da provare con la radio vera; la
strada già provata, con la DLL ExtIO di Icom, è in [NBMODES con l'IC-7610 come SDR, passo per passo](#nbmodes-con-lic-7610-come-sdr-passo-per-passo).*

**Cosa c'è nell'installatore (1.12.0).** Accanto a `nbmodes.exe` c'è la **FTD3XXWU.dll** di FTDI (D3XX 1.4.0.6 per il
driver **WinUSB** di Windows) della stessa larghezza di NBMODES; nella cartella `drivers` di NBMODES ci sono il
pacchetto **USB I/Q di Icom** per l'IC-7610 (`icom-ic7610-usb-iq\setup64.exe` e `setup32.exe`), il driver **CP210x** della
porta seriale (CAT) delle radio Icom (`icom-cp210x\Win7_81_10` per Windows 7 e 8.1, `icom-cp210x\Win10` per Windows
10 e 11) e le licenze. Dalla 1.13.0 l'installatore a 64 bit ha solo i driver a 64 bit; quello a 32 bit li ha tutti e due.
NBMODES non li installa da solo: avvia tu il programma di installazione che ti serve. Attenzione:

- con il driver del pacchetto Icom (il caso normale) serve la FTD3XX.dll classica, come spiegato sopra: la FTD3XXWU.dll
  è fatta per il driver WinUSB di FTDI, che di serie non riconosce l'IC-7610; con l'IC-7610 non è stata provata.
  NBMODES prova prima la FTD3XX.dll e poi la FTD3XXWU.dll;
- la FTD3XXWU.dll non funziona su Windows 7 (le serve Windows 8.1 o successivo).

Su **Linux** il pacchetto .deb, quello per Arch, l'AppImage e l'archivio tar.gz hanno la **libftd3xx.so** di FTDI (1.1.8)
nella cartella `lib`; NBMODES usa prima una libftd3xx già installata nel sistema, poi questa. Per Arch vale solo il
pacchetto x86_64. Per usare la radio senza essere root serve una regola udev: il pacchetto .deb e quello per Arch la
installano da soli, basta ricollegare il cavo. Con l'AppImage e l'archivio tar.gz crea a mano il file
`/etc/udev/rules.d/99-icom-ic7610-d3xx.rules` con questa riga:

```
SUBSYSTEM=="usb", ATTRS{idVendor}=="0c26", ATTRS{idProduct}=="0029", MODE="0666"
```

poi `sudo udevadm control --reload-rules` e ricollega il cavo. Senza la regola NBMODES dice «nessun dispositivo D3XX» e
ricorda la regola udev.

Su **macOS** la libreria di FTDI non è inclusa: scaricala dal sito FTDI, pagina **D3XX Drivers**, e copia
`libftd3xx.dylib` in `/usr/local/lib`, oppure scrivi il suo percorso in **File o DLL**.

Le licenze di FTDI e di Silicon Labs riservano la ridistribuzione a chi vende il dispositivo: IC8TEM ha scelto di
includerli lo stesso per comodità di chi usa l'IC-7610 (`contrib/drivers/LEGGIMI.md` nel codice sorgente).

Per **rtl_tcp** il campo «File o DLL» accetta, oltre all'indirizzo, queste parole: `gain=` (da 0 a 60 dB, oppure `auto`),
`ppm=` (correzione del quarzo), `agc=0` o `agc=1`, `direct=0`, `1` o `2` (campionamento diretto, per l'HF con le chiavette
che lo permettono). Se scrivi una parola sbagliata, il messaggio d'errore mostra un esempio corretto.

### Gli altri campi

- **Ricevi dall'SDR al posto della scheda audio (la TX resta sulla radio)**: la casella principale.
- **Frequenza centrale (FI)**: il centro della banda ricevuta dall'SDR.
- **Campionamento (S/s)**: da 48000 a 2048000 campioni al secondo (di serie 192000). Più è alto, più banda vedi, ma più
  CPU serve. Con la sorgente **TCI I/Q** valgono solo 48000, 96000, 192000 e 384000: un valore più alto diventa 384000,
  e una nota sotto il campo lo dice. Col TCI il centro è il DDS della radio, che NBMODES non sposta.
- **Offset del transverter (RF − FI)**: con un transverter o un upconverter davanti all'SDR.
- **Guadagno audio**: da −40 a +40 dB.

### Passi: ricevere dall'SDR

1. Apri **File › Sorgente SDR in ricezione…**.
2. Scegli la **Sorgente** e, se serve, scrivi il campo **File o DLL**.
3. Scrivi la **Frequenza centrale (FI)** e il **Campionamento**.
4. Spunta **Ricevi dall'SDR al posto della scheda audio**.
5. Premi **OK**.
6. Se hai anche una radio collegata via CAT, compare la finestra **«Doppio ascolto disponibile»** (vedi più avanti): scegli
   **Una fonte sola** se vuoi ricevere solo dall'SDR.

**Esempio.** Ricevi i 144 MHz con un SDR dietro un transverter a 28 MHz: **Frequenza centrale (FI)** 28,350 MHz,
**Offset del transverter** 116 MHz. È lo stesso esempio scritto in fondo alla finestra.

> **PC vecchi.** Tieni il campionamento basso (192000 basta per il segmento FT8 di una banda). Valori come 2048000 servono
> per la banda larga o per l'uscita I/Q, e costano molta più CPU.

### La riga SDR nel riquadro Stato

Quando l'SDR è aperto (o non si è potuto aprire), nel riquadro **Stato** compare la riga **SDR**. Si aggiorna ogni
2 secondi e ha un pallino colorato:

- **verde**: i campioni arrivano alla frequenza giusta e dal centro giusto;
- **giallo**: l'SDR sta partendo, aspetta il centro (dds) dal server, oppure il flusso arriva a singhiozzo;
- **rosso**: l'SDR non si sta ricevendo (per esempio «non aperto: …» con il motivo).

La riga dice anche a cosa serve l'SDR in quel momento (audio di ricezione, doppio ascolto, secondo canale, banda larga o
uscita I/Q), il campionamento e il centro, e quanti kS/s arrivano davvero. Durante la tua trasmissione il flusso non si
controlla, così non compaiono rossi falsi.

### Errori comuni

- **«Ricevi dall'SDR» non ha effetto con l'audio TCI.** Se in *Impostazioni › Audio* è spuntato **Audio RX via TCI**,
  l'audio arriva dalla radio, non dall'SDR. Un riquadro rosso lo dice e propone tre strade: **Attiva doppio ascolto**,
  *Strumenti › Ascolto a banda larga HF (SDR)* oppure togliere la spunta a «Audio RX via TCI».
- **ExtIO a 64 bit con NBMODES a 32 bit**: non si può aprire. Installa il NBMODES a 64 bit, oppure usa la DLL a 32 bit.
- **«Errore della sorgente SDR»**: l'SDR non si è aperto. Il riquadro rosso dice il motivo e aggiunge «Controlla File ›
  Sorgente SDR in ricezione. La scheda audio non c'entra.»
- **Nessun audio**: dopo 5 secondi senza dati compare il riquadro **«Nessun audio in ricezione»**, che dice da quale
  sorgente manca (per esempio «l'SDR»).

<!-- scheda ic7610: inizio -->

## NBMODES con l'IC-7610 come SDR, passo per passo

Suggerita da Francesco, IK0XBX.
<!-- solo nel manuale -->C'è anche come scheda a parte da stampare:
**[IC-7610 come SDR](manual_ic7610-it.html)** (pulsante **Apri il PDF**).<!-- fine -->

Con questo collegamento **NBMODES riceve direttamente dall'IC-7610 un pezzo intero di banda**, circa 830 kHz sotto e sopra la
frequenza della banda **Main**, invece del solo canale audio. Lo fa dalla porta **[USB 2]**, da solo, senza altri programmi SDR.
La trasmissione resta sulla radio, come sempre.

### Che cosa puoi fare in NBMODES

| Vuoi… | In NBMODES apri | Che cosa ottieni |
|---|---|---|
| sentire molte frequenze insieme | *Strumenti › Ascolto a banda larga HF (SDR)…* | decodifiche FT8, FT4 e FT2 di più canali, mentre lavori sul tuo |
| un secondo canale | *File › Sorgente SDR in ricezione…*, poi il blocco «Altro…» | un'altra frequenza decodificata accanto a quella della radio |
| lavorare coi programmi EME | *Strumenti › MAP65 / QMAP / MSKMAP dall'SDR…* | NBMODES passa loro l'I/Q (sopra i 50 MHz serve un transverter) |

Per il normale FT8 su **una** frequenza non serve: basta l'audio della [USB 1]. La stessa antenna sente le stesse stazioni: nel
registro di un tester, in 40 e 80 metri, le righe lette solo dall'I/Q erano al massimo l'1&nbsp;%. Sui **PC vecchi** (2 core, 4 GB) usa
pochi canali: il doppio ascolto raddoppia circa il lavoro della CPU.

### I due cavi

| Porta della radio | Che cosa passa | Che cosa serve sul PC |
|---|---|---|
| **[USB 1]** | comandi (CAT), PTT e audio | driver CP210x di Icom |
| **[USB 2]** | solo l'I/Q | pacchetto USB I/Q di Icom, porta USB 3, cavo USB 3 corto, senza hub |

Servono tutti e due: la [USB 2] non trasmette e non sostituisce il CAT. Al posto della [USB 1] va bene anche la rete
(**Icom LAN**).

### 32 o 64 bit: che cosa scegliere

Le cose da guardare sono due, e non vanno confuse:

- il **driver** segue **Windows**: `setup64.exe` con Windows a 64 bit, `setup32.exe` con Windows a 32 bit;
- la **DLL** di Icom, `ExtIO_IC7610.dll`, è **a 32 bit** anche su Windows a 64 bit. **Va bene così**: NBMODES a 64 bit la apre
  da solo con il suo programma `nbm-extio32.exe`. Non devi cercare una DLL a 64 bit.

| Il tuo Windows | NBMODES da installare | Pacchetto USB I/Q di Icom |
|---|---|---|
| **64 bit** (di solito) | `…-windows-x64-setup.exe` | `setup64.exe` |
| 64 bit, ma vuoi NBMODES a 32 bit | `…-windows-x86-setup.exe` | `setup64.exe` |
| **32 bit** | `…-windows-x86-setup.exe` | `setup32.exe` |

In tutti e tre i casi in **Sorgente** scegli **IC-7610 (automatico)** e lascia vuoto **File o DLL**: NBMODES trova la DLL da solo.

Per sapere se Windows è a 64 bit: *Impostazioni di Windows › Sistema › Informazioni sul sistema*, riga **Tipo sistema**; in
Windows 7 tasto destro su *Computer › Proprietà*.

> **Che cosa è stato provato.** La prima riga lavora con una IC-7610 vera (Windows 11, NBMODES a 64 bit, DLL a 32 bit): I/Q
> completo per ore. Le altre due sono provate solo con una DLL finta, e su Windows 7 il pacchetto di Icom non è stato provato:
> scrivi a IC8TEM com'è andata.

### Prima di cominciare

1. Usa **NBMODES 1.18.0 o successivo**, che ha la voce **IC-7610 (automatico)**. Le versioni prima della 1.13.0 non aprono la DLL a 32 bit; dalla 1.13.0 alla 1.16.0, cambiando
   banda, NBMODES poteva spostare la radio di 30 kHz.
2. La radio deve avere il **firmware 1.20 o successivo**.
3. Il CAT e l'audio dalla [USB 1] devono già funzionare: in *Impostazioni › Radio* scegli l'IC-7610 e la sua porta COM. Se la
   porta COM non compare, il driver è nella cartella `drivers\icom-cp210x` di NBMODES: `Win10` per Windows 10 e 11, `Win7_81_10` per Windows 7 e 8.1;
   il file finisce in `x64` per Windows a 64 bit, in `x86` per Windows a 32 bit. Con l'audio della [USB 1], sulla radio
   *SET › Connectors › MOD Input › DATA1 MOD* deve stare su **USB**.

### Installare il pacchetto di Icom (una volta sola)

1. Spegni la radio e **stacca il cavo della [USB 2]**: si collega solo dopo.
2. Apri la cartella `drivers\icom-ic7610-usb-iq` dentro la cartella di NBMODES e avvia `setup64.exe` o `setup32.exe`,
   secondo **Windows** (con NBMODES a 64 bit trovi solo `setup64.exe`: è quello giusto).
3. Collega la [USB 2] a una porta USB 3 del PC e accendi la radio.
4. In *Gestione dispositivi*, sotto i controller USB, deve comparire **IC-7610 I/Q OUT Port**.
5. Il pacchetto mette la DLL di Icom, `ExtIO_IC7610.dll`, di solito nella cartella `C:\Program Files (x86)\HDSDR`
   (`C:\Program Files\HDSDR` con Windows a 32 bit). È solo il nome della cartella: **NBMODES non usa HDSDR**, né prima né dopo.
   Lascia la DLL dov'è: ha bisogno dei file che le stanno accanto.

### I passi in NBMODES

Sulla radio scegli la banda **Main** e chiudi gli altri programmi che usano l'I/Q: la [USB 2] ne serve uno per volta. Poi apri
*File › Sorgente SDR in ricezione…* e compila la finestra così:

| Nella finestra di NBMODES | Metti |
|---|---|
| **Sorgente** | **IC-7610 (automatico)** |
| **File o DLL** | lascialo vuoto. Se la DLL è in una cartella insolita, premi **Sfoglia…** e scegli `ExtIO_IC7610.dll` |
| **Offset del transverter (RF − FI)** | 0 in HF e in 50 MHz |
| **Ricevi dall'SDR al posto della scheda audio** | **senza spunta** per la banda larga; **con la spunta** per ricevere dall'I/Q |

Frequenza centrale, campionamento e guadagno non compaiono: li decide la radio. Premi **OK**, tieni acceso **Monitor**, e poi:

- **banda larga** (senza spunta): apri *Strumenti › Ascolto a banda larga HF (SDR)…* e tieni aperta quella finestra. I canali devono
  stare entro circa 830 kHz dalla frequenza della radio: oltre, i segnali possono mancare senza avviso;
- **ricezione dall'I/Q** (con la spunta): NBMODES chiede «Doppio ascolto disponibile». Scegli **Una fonte sola** (consigliato sui PC
  vecchi) oppure **Attiva doppio ascolto** per sentire insieme radio e I/Q in FT8, FT4 e MSK144.

### Che cosa fa «IC-7610 (automatico)»

Le strade per l'I/Q sono due: la DLL di Icom (`ExtIO_IC7610.dll`) e la `FTD3XX.dll` di FTDI. NBMODES prova prima il file che hai
indicato, poi la DLL di Icom nelle cartelle dove si trova di solito, poi la `FTD3XX.dll` con i bit giusti. Se una strada non si apre
passa da solo all'altra, **una per volta**; se non va nessuna delle due si ferma e ti dice la prima cosa da fare. La riga **SDR** del
riquadro **Stato** dice quale usa: «IC-7610 (ExtIO)» o «IC-7610 (FTD3XX)».

- NBMODES **non sposta la radio**: la DLL di Icom si apre dov'è già sintonizzata la banda Main. Per questo serve il CAT: se la radio
  non risponde, quella DLL non viene aperta.
- In trasmissione non si apre niente; se accendi la radio dopo NBMODES, la ricezione parte da sola.
- Se avevi già salvato **DLL ExtIO** o **IC-7610 diretto** e funziona, non devi cambiare niente.

### Controllare che funzioni

- In ricezione, dopo qualche secondo, la riga **SDR** del riquadro **Stato** ha il pallino **verde** e dice «arrivano 1920 kS/s».
- Gira la manopola: il centro deve seguire la radio.
- Se i kS/s sono molti meno di 1920, controlla cavo e porta USB 3.
- Per chi vuole il dettaglio: con la banda larga o il doppio ascolto il registro `NBMODES-verbose.log` scrive ogni 10 minuti i
  campioni ricevuti; devono essere circa 115 milioni in 60 secondi.

### Se qualcosa non va

| Che cosa vedi | Che cosa fare |
|---|---|
| «questa DLL ExtIO è a 32 bit e NBMODES è a 64 bit» | NBMODES è più vecchio della 1.13.0: aggiornalo |
| «manca il ponte a 32 bit…» o «il ponte a 32 bit… non è partito» | guarda se l'antivirus ha bloccato `nbm-extio32.exe`; reinstalla NBMODES |
| «la DLL ExtIO non risponde» | controlla che la radio sia accesa, il cavo collegato e che nessun altro programma stia usando l'I/Q |
| «Trovata FTD3XX.dll a 32 bit…» con **IC-7610 diretto** e il file `ExtIO_IC7610.dll` | sono due strade mescolate. Dalla 1.18.0 NBMODES usa da solo quella giusta; con una versione più vecchia aggiorna, o scegli **DLL ExtIO** |
| «manca il driver dell'IC-7610» | spegni la radio, stacca il cavo [USB 2], avvia il `setup` che il messaggio indica nella cartella `drivers\icom-ic7610-usb-iq`, ricollega |
| «l'IC-7610 è collegato ma non dà il suo I/Q» | un altro programma lo sta usando: chiudilo, poi spegni e riaccendi la radio |
| «la radio non risponde (CAT)…» | controlla *Impostazioni › Radio* e il cavo della [USB 1], poi riapri la sorgente SDR |
| «InitHW: dispositivo non trovato» o «OpenHW: apertura non riuscita» | radio accesa? cavo nella [USB 2] e in una porta USB 3? un altro programma sta usando l'I/Q? |
| «DLL ExtIO non caricata» | la DLL è stata spostata, o le manca un file accanto: ripeti il pacchetto di Icom |
| non trovi `ExtIO_IC7610.dll` | ripeti il pacchetto di Icom |
| **IC-7610 I/Q OUT Port** non compare | stacca il cavo, ripeti il pacchetto giusto per Windows, ricollega |
| riceve ma la frequenza è sbagliata | banda **Main** scelta sulla radio, offset del transverter a 0, CAT collegato |
| la radio si sposta da sola | aggiorna alla 1.17.0 o successiva: ferma la trasmissione, ti avvisa e, se la sposta l'SDR, riporta la radio dov'era |

### L'altra strada: la FTD3XX.dll

La seconda strada non usa la DLL di Icom ma la `FTD3XX.dll` di FTDI, che deve avere **gli stessi bit di NBMODES**: con NBMODES a
64 bit quella a 32 bit messa da Icom non basta. Su **Linux** e **macOS** è l'unica, e in **Sorgente** si chiama **IC-7610 diretto,
porta I/Q [USB 2]**. Finora questa strada, e il passaggio automatico dall'una all'altra, sono stati provati solo con una radio finta. I dettagli sono nel manuale di
NBMODES, capitolo **SDR e ascolto a banda larga**, paragrafo **Sorgenti SDR**; per **MAP65 e QMAP** vedi
**MAP65 / QMAP / MSKMAP dall'SDR**.

<!-- scheda ic7610: fine -->

## Correzione di frequenza (ppm)

### A cosa serve

Il quarzo di molti SDR sbaglia di qualche parte per milione (ppm). Sui 144 MHz bastano pochi ppm per spostare i segnali di
centinaia di Hz. La **Correzione di frequenza** rimette a posto l'errore. L'idea viene da **JTSkimmer** di VE3NEA
(GPLv3), riscritta senza copiarne il codice.

### Dove si trova

Finestra «Sorgente SDR in ricezione», riga **Correzione di frequenza**: casella in ppm (da −500 a +500) e pulsante
**Calibra…**.

### Passi: calibrare con un segnale noto

1. Sintonizza un segnale di cui conosci la frequenza vera: un beacon, una portante, o una stazione che senti nello stesso
   momento con la radio.
2. Premi **Calibra…**. Si apre **«Calibrazione di frequenza dell'SDR»**.
3. In **Frequenza di sintonia** controlla la frequenza (di serie quella della radio).
4. In **Nota mostrata dall'SDR** scrivi a quanti Hz audio l'SDR mostra il segnale.
5. In **Nota vera** scrivi a quanti Hz audio dovrebbe stare (per esempio quella che vedi con la radio).
6. Premi **OK**: la casella ppm si riempie col valore calcolato. Premi **OK** anche nella finestra della sorgente.

**Esempio.** Senti un beacon a 1500 Hz con la radio; l'SDR lo mostra a 1620 Hz. Scrivi 1620 in «Nota mostrata» e 1500
in «Nota vera»: NBMODES calcola il ppm.

### Quando non si usa

- Con il **QO-100**: lo corregge il beacon.
- Con **IC-7610** e **TCI**: si calibra la radio.
- Con **rtl_tcp** se l'indirizzo ha già `ppm=`.

Con IC-7610, TCI e rtl_tcp con `ppm=`, il pulsante **Calibra…** risponde «Con questa sorgente la correzione non si
usa».

### Errori comuni

Se il risultato supera 50 ppm, NBMODES chiede se hai **scambiato «mostrata» e «vera»**. Di solito è così: rispondi no e
riprova.

## Pausa dei canali SDR durante la trasmissione

### A cosa serve

Se l'SDR e la radio usano la stessa antenna (o due antenne vicine), durante la tua TX l'SDR sente solo il tuo segnale,
fortissimo. Decodificare quei periodi costa CPU e produce righe false. Con la pausa quei periodi si saltano. L'idea
viene da **JTSkimmer** di VE3NEA; lì la pausa è spenta di serie e ferma tutto, qui è accesa e ferma solo la banda della
radio.

### Dove si trova

Finestra «Sorgente SDR in ricezione», casella **Pausa dei canali SDR sulla banda della radio durante la trasmissione**.
È **accesa di serie**.

### Come funziona

- Durante la tua TX, e per mezzo secondo dopo, i canali SDR **sulla banda della radio** ricevono silenzio.
- Un periodo coperto per più di metà dal silenzio non va al decoder e non conta fra i «periodi saltati».
- Vanno in pausa solo i canali della banda larga, il secondo canale (anche quello del doppio ascolto) e l'uscita I/Q per
  QMAP/MAP65, quando stanno sulla banda della radio. Quelli su altre bande continuano.
- Con il QO-100 la pausa non scatta mai.

**Esempio.** Trasmetti in FT8 su 14,074 e intanto la banda larga ascolta 14,074, 14,090 e 21,074. Durante la tua TX i
due canali dei 20 m si fermano; quello dei 15 m continua a decodificare.

## NB-smart (noise blanker sull'I/Q)

### A cosa serve

Toglie i **disturbi impulsivi** (accensioni dei motori, scariche, recinti elettrici) prima di ricavare l'audio. Funziona
alla maniera del blanker di **Linrad** (SM5BSZ): sul flusso I/Q a banda larga un impulso dura pochi campioni ed è molto
più alto del rumore; dopo il filtro stretto sarebbe già «spalmato» sul segnale.

### Dove si trova

Finestra «Sorgente SDR in ricezione», riga **Noise blanker**: casella **NB-smart: togli i disturbi impulsivi brevi
dall'I/Q (stile Linrad)** e, accanto, la **soglia** in dB. È **spento di serie**; la soglia di serie è **14 dB**.
La casella della soglia in questa finestra (prima si cambiava solo nel file delle impostazioni) è un'idea presa da
**JTSkimmer** di VE3NEA.

### Come funziona

- Il programma stima il **fondo** (rumore più i segnali presenti nella banda dell'SDR).
- È un impulso solo un tratto **breve** (fino a 1 ms) che supera il fondo di almeno la **soglia**.
- Il tratto colpito **non viene azzerato**: è sostituito con un raccordo fra il campione buono prima e quello dopo, così
  non nascono «clic» nuovi.
- Un segnale forte che si accende (un FT8 vicino, una portante, il CW) dura più di 1 ms e **non viene toccato**. Senza
  impulsi l'audio resta identico.

### Passi

1. Spunta **NB-smart** e lascia la soglia a 14 dB.
2. Premi **OK** e guarda la cascata: le strisce brevi degli impulsi, che attraversano tutta la larghezza, devono calare.
3. Se restano molti impulsi, abbassa la soglia di 1-2 dB alla volta (da 6 a 30 dB).

> **Attenzione.** Una soglia troppo bassa toglie anche i picchi dei segnali forti. Scendi solo se serve.

Nel registro dettagliato compaiono, ogni minuto, gli impulsi tolti.

## Doppio ascolto

Dallo stesso SDR NBMODES può ascoltare **due cose insieme**. La trasmissione resta una sola, dalla radio. Il doppio
ascolto ha due forme.

### Stessa frequenza: SDR + radio

**A cosa serve.** Radio e SDR ascoltano la **stessa frequenza** con due antenne o due ricevitori diversi. Una stazione
debole sentita da uno solo dei due non si perde. Vale in **FT8, FT4 e MSK144**.

**Dove si trova.**

- Quando spunti «Ricevi dall'SDR» con una radio collegata, la finestra **«Doppio ascolto disponibile»** chiede: «Vuoi
  decodificare entrambe le fonti insieme?». Rispondi **Attiva doppio ascolto** oppure **Una fonte sola**.
- Puoi accenderlo e spegnerlo anche dal pannello **«Altro…»** del blocco di ascolto, voce **Doppio ascolto
  SDR + radio**. Se non hai ancora scelto l'SDR, si apre prima la finestra della sorgente.

**Cosa si vede.**

- Le righe della radio restano come sempre.
- Le righe che **solo l'SDR** ha decodificato hanno il segno **«[S]»** in Attività di banda, accanto al
  paese. Se la radio trova la stessa riga più tardi, il segno diventa «[S+R]».
- Una riga che hanno letto tutte e due (nello stesso periodo o in quello accanto, anche in FT4) compare una volta sola,
  come riga della radio: è una «S+R».
- La riga **SDR** del riquadro **Stato** conta le righe del blocco di 15 minuti in corso (00, 15, 30, 45) sulla banda
  della radio: per esempio «S+R 120 · solo S 14 · solo R 30 (40m, dalle 10:30 UTC)». «Solo R» sono le righe che ha
  solo la radio. I periodi si contano quando sono finiti. Un «solo R» vale solo nei periodi che l'SDR ha ricevuto quasi
  interi, quindi non quando trasmetti o quando l'SDR è fermo. Più ping MSK144 dello stesso messaggio contano una volta.
  Il fumetto mostra il blocco precedente, i totali dall'avvio e la differenza media di dB fra SDR e radio sulle righe
  S+R. Il registro dettagliato ha una riga per periodo («DIVERSITA' periodo …») e una riga ogni 15 minuti («DIVERSITA'
  15 minuti 10:30-10:45 UTC 40m: …»). Servono a confrontare due antenne: una sulla radio e una sull'SDR, scambiate a
  blocchi di 15 minuti.
- Nella finestra **«Doppio ascolto disponibile»** ci sono due caselle, spente di serie. La prima mette un segno in fondo
  alle righe della radio: «[S+R]» se l'ha sentita anche l'SDR, «[S+R, S +3 dB]» se l'SDR l'ha sentita 3 dB meglio, «[R]»
  se l'ha sentita solo la radio. Doppio clic, risposta e log non cambiano. **Una riga senza segno** è una riga della radio:
  o la casella è spenta, o il periodo non è ancora contato (l'«[R]» arriva dopo circa tre periodi), o l'SDR non ha
  ricevuto almeno l'80% di quel periodo, o il periodo è stato saltato perché trasmettevi. La seconda salva l'audio dell'SDR di ogni
  periodo accanto al WAV della radio, come «aammgg_hhmmss_S.wav». Vale solo con File › Salva › «Salva tutto l'audio».
- **Ricevitore remoto.** Se il secondo canale viene da un ricevitore lontano, le righe «solo S» non fanno partire
  **niente di automatico**: funzioni Wait, W&P e risposta al CQ. Lo stesso vale per le risposte che arrivano da altri
  programmi via UDP: un Reply su una di quelle righe (ricordate per 15 minuti), oppure un Free Text o un DX call
  (Configure) verso una stazione che negli ultimi 3 minuti si è sentita solo in quelle righe e che la radio non ha
  sentito negli ultimi 15. Quella stazione forse da casa non si sente. Le righe vanno comunque agli altri programmi
  (spot e mappe). Il tuo doppio clic resta libero. Il registro dettagliato dice ogni risposta fermata e la barra di
  stato lo dice per quelle via UDP. Sono lontani: **KiwiSDR** (I/Q e audio) e **SpyServer**, sempre. **rtl_tcp**,
  **TCI** e **SDRangel** sono lontani se l'indirizzo non è questo PC né la rete di casa. Rete di casa vuol dire
  127.x.x.x, 10.x.x.x, 172.16-31.x.x, 192.168.x.x, 169.254.x.x, gli indirizzi IPv6 locali, o un nome senza dominio
  («raspberrypi») o che finisce in .local, .lan, .home, .internal. Anche un nome corto di Tailscale conta come casa.
  Con un SDR di casa non cambia niente.
- In un modo diverso da FT8, FT4 e MSK144 la riga SDR dice «doppio ascolto fermo: il secondo canale si decodifica solo
  in MSK144, FT8 e FT4».
- Se la radio sta ancora decodificando (sui PC lenti la passata finale arriva tardi), la riga dell'SDR aspetta fino alla
  fine della decodifica prima di decidere.
- La tua trasmissione sentita dall'SDR viene scartata. Un periodo in cui hai trasmesso per più di metà non va al secondo
  decoder.

**Esempio.** Il tuo nominativo è IK0NHT e usi un SunSDR via TCI accanto alla radio. Con il doppio ascolto in Attività di
banda compare «K1ABC IK0NHT -18» con il segno «[S]»: quella risposta l'ha decodificata solo l'SDR.

> **PC vecchi.** Il carico della CPU è **circa doppio**. Su un PC a 2 core con 4 GB provalo prima in FT8 e guarda
> *Aiuto › Risorse (RAM e CPU)…*.

### Due frequenze: secondo canale

**A cosa serve.** In meteor scatter ascolti due frequenze insieme, per esempio **MSK144 a 144,360** con la radio e
**FSK441 a 144,370** con l'SDR, con due decoder e due display MS.

**Dove si trova.** Finestra «Sorgente SDR in ricezione», riga **Doppio ascolto**: casella **Secondo canale (doppio
ascolto; anche con la radio come ricevitore principale)**, la frequenza (di serie 144,370 MHz) e il modo (FSK441, MSK144,
JTMS, FSK315, ISCAT-A, ISCAT-B, JT6M).

**Cosa si vede.** Si apre un secondo display, **«Display MS, secondo canale: 144.370 MHz FSK441»**, con i ping cliccabili.
Le decodifiche entrano in Attività di banda e in ALL.TXT con il loro modo e la loro frequenza, ma non comandano la TX. Il
modo del secondo canale si cambia solo nella finestra della sorgente. Se chiudi il display, lo riapri con **Vista ›
Display MS, secondo canale**.

## Ascolto a banda larga HF

### A cosa serve

Decodifica **molti canali insieme** su una o più bande HF, per scoprire dove lavorano le spedizioni anche fuori dalle
frequenze solite. Le idee di questa versione (colori, avvisi, uscite per altri programmi) vengono da **JTSkimmer** di
VE3NEA, riscritte da zero. Il decoder dei canali è quello di **MSHV** (LZ2HV).

### Dove si trova

**Strumenti › Ascolto a banda larga HF (SDR)…** apre la finestra **«Ascolto a banda larga HF (FT8/FT4 dall'SDR)»**. Se
non hai mai scelto un SDR, un avviso dice: «Prima scegli l'SDR: File › Sorgente SDR in ricezione.»

La finestra usa l'SDR scelto in *File › Sorgente SDR in ricezione…*. Funziona anche con una radio TCI: in quel caso l'I/Q
usa lo stesso server e lo stesso ricevitore del controllo, se il campo «File o DLL» è vuoto.

### Le linguette: HF e 50 MHz, VHF con transverter, MAP65 e QMAP

*Dalla 1.18.0 (voce 829, chiesta da IK0NHT).* In alto ci sono tre linguette. **Ascolta solo quella aperta**, e solo finché
la finestra è aperta (ridotta a icona continua; chiusa si ferma). Ogni linguetta ha i suoi canali e i suoi modi.

| Linguetta | A che cosa serve | Transverter |
|---|---|---|
| **HF e 50 MHz** | FT8, FT4 e FT2 fino a 60 MHz | mai: quello scritto altrove qui non conta (un upconverter sì, cioè un offset sotto zero nella sorgente SDR) |
| **VHF e oltre, con transverter** | gli stessi modi da 70 MHz in su, con le frequenze vere (144,174); anche i 50 MHz, se hanno un transverter (offset 22 MHz, da 50 a 28) | il suo: **Offset del transverter (RF − FI)**, per esempio 116 MHz da 144 a 28 MHz; 0 = l'SDR arriva da solo a quelle frequenze |
| **MAP65 / QMAP** | dice se ricevono e da quale ricevitore, e apre la loro finestra | si scrive nella loro finestra |

Le frequenze che avevi prima si dividono da sole fra le prime due linguette. Se in una linguetta scrivi una frequenza
dell'altra, non entra e la riga di stato lo dice: «per l'altra linguetta: 144.174».

Il ricevitore è uno solo. Quando un altro uso lo occupa, la linguetta **non riceve niente** e un riquadro rosso dice il
motivo e che cosa fare. NBMODES non sposta niente di nascosto.

| Il riquadro dice | Che cosa fare |
|---|---|
| Il ricevitore è occupato da MAP65 o QMAP | chiudili: hanno sempre la precedenza. Se usano lo stesso ricevitore e lo stesso offset si ascolta insieme, ma il centro resta il loro |
| Il ricevitore è dietro un convertitore | in *File › Sorgente SDR in ricezione…* c'è un offset: se ora l'SDR è sull'antenna HF, mettilo a 0 (e spegni QO-100) |
| La radio è dietro un transverter | con la DLL ExtIO dell'IC-7610 scrivi qui il suo offset e premi **Applica** |
| Lo stesso ricevitore serve alla ricezione con un altro offset | scrivi lo stesso offset in tutti e due i posti, oppure togli la spunta a *Ricevi dall'SDR* |
| L'I/Q segue la radio, che è su … | con l'**IC-7610** il centro è sempre la banda Main e NBMODES non sposta la radio: portala tu sulla banda della linguetta |

**IC-7610 con transverter:** scrivi il transverter in *Impostazioni › Frequenze*. Così la radio su 28,174 si legge 144,174,
e NBMODES sa che non è più in HF.

A PSK Reporter vanno solo le righe della linguetta HF, da 1,8 a 30 MHz: in VHF la casella è grigia.

### Passi

1. Nel campo **Frequenze (MHz)** scrivi le frequenze separate da virgole. Dopo una frequenza puoi scrivere i suoi modi:
   `14.074, 14.080 FT4, 14.090 FT8+FT4, 50.260 MSK144`.
2. Nella tendina a destra scegli il modo dei canali senza modo proprio: **FT8**, **FT4**, **FT2**, **FT8+FT4** o
   **FT8+FT4+FT2**.
3. Premi **Applica**.
4. Oppure, per un segmento intero: in **Segmento intero** scegli la banda (da 160 m a 10 m; 160 e 80 m dalla 1.19.0), premi **Riempi** (un canale
   ogni 2,8 kHz) e poi **Applica**.
5. Per l'FT2: nella tendina **FT2** accanto scegli la banda e premi **Aggiungi**; la frequenza entra nel campo con il
   modo FT2 (es. «14.084 FT2»), poi **Applica**. Frequenze di chiamata FT2 (dial USB, quelle di serie di Decodium e
   MSHV; nessun band plan IARU le riporta ancora): 1,843 · 3,578 · 5,360 · 7,052 o 7,062 (sul 40 m sono in uso tutte e
   due) · 10,144 · 14,084 · 18,108 · 21,144 · 24,923 · 28,184 · 50,316 · 70,157 · 144,177 · 222,177 · 432,177 ·
   1296,177 MHz.

Tutte le frequenze devono cadere dentro la banda dell'SDR. Quelle fuori sono segnalate da un riquadro rosso con «⚠». Se
nel campo scrivi qualcosa che non è una frequenza né un modo, la riga di stato dice «non capito: …».

### Cosa si vede

- Scheda **Tutte le decodifiche**: colonne UTC, MHz, dB, Hz audio, Messaggio, DXCC, Modo. I CQ sono in grassetto.
  Colori: **rosso** = una chiamata a te, **arancio** = un Ricercato, **viola** = un DXCC nuovo.
- Scheda **DX sentiti**: un rigo per nominativo e banda, il più recente in cima, con il numero di volte (**Volte**) e, in
  **Nuovo**, «DXCC» (paese nuovo) o «banda» (paese già lavorato, ma non su questa banda).
- Scheda **Segnalazioni DX** (nuova nella 1.11.0): un rigo per ogni DX che vale la pena chiamare, con tutte le bande e i
  modi in cui lo senti (per esempio «20m FT8, 17m FT4»). Colonne **Perché**, **Nominativo**, **DXCC**, **Sentito su**,
  **dB**, **UTC**, **CQ**. In cima vanno i DXCC nuovi, poi le bande nuove, i modi nuovi (solo FT8/FT4), le spedizioni e
  i Ricercati. Un rigo sparisce dopo 15 minuti senza ascolto o appena il QSO è a log (al massimo 300 righe). Doppio clic:
  la radio va sul DX nel suo modo (FT8 o FT4), mai in trasmissione; con Abilita TX acceso o in Fox/Hound non si muove e
  lo dice. Tasto destro: spot, sempre con la finestra di conferma. Niente suoni e niente spot automatici. Nella colonna
  **Nuovo** dei DX sentiti ora può comparire anche «modo».
- **DX in FT4 mentre sei in FT8** (nuovo nella 1.14.0): non serve tenere aperta questa finestra. Se una stazione che ti
  interessa (DXCC nuovo, banda nuova, spedizione, Ricercato) si sente in FT4, sopra le decodifiche compare una riga con
  nominativo, banda e motivo. Arriva da questo ascolto o dal DX cluster: del cluster contano solo gli spot che dicono FT4,
  sulle bande scelte nella sua finestra. **Un clic** cambia insieme frequenza e modo; non trasmette e non accende **Abilita
  TX**. A metà QSO non si muove niente e te lo dice. **Tasto destro**: nasconde quella stazione per 30 minuti. Si spegne in
  Accessori › Chat & Cluster › **DX in FT4 mentre si è in FT8**.
- **Doppio clic** su una riga: la radio va su quella frequenza e il nominativo va in **Nominativo DX**. Se **Abilita TX**
  è acceso, dalla 1.11.0 il cambio di banda lo spegne («Spot …: Abilita TX spento prima del QSY»): così non parte il
  messaggio vecchio sulla banda nuova. Se un messaggio è già in aria finisce il suo periodo, poi si cambia banda. Vale
  anche per gli spot del DX cluster e della finestra Telnet.
- **Tasto destro**: **Spot di K1ABC al DX cluster…**, **Spot di K1ABC a DXSummit…** (se DXSummit è acceso), **Porta la
  radio lì**. Lo spot chiede **sempre** conferma.
- In basso: la riga di stato («14 canali, FT8 · 120 decodifiche · ultima K1ABC su 14.090 MHz»), le caselle **Avvisi** e
  **Segnala queste decodifiche a PSK Reporter**, il pulsante **Pulisci** (svuota i due elenchi).
- Se il flusso I/Q ha problemi, un riquadro giallo (rosso se il flusso si è fermato) dice cosa succede («Flusso I/Q: non collegato, si riconnette da solo…»,
  «campioni tutti a zero (il ricevitore dell'SDR è acceso?)»). NBMODES prova a riconnettersi da solo; se dopo vari
  tentativi non ci riesce, chiudi e riapri la finestra.

Una piccola rete neurale guarda lo spettro di ogni canale e decodifica prima quelli con segnale. Se il PC resta indietro,
salta i canali quasi certamente vuoti.

**Esempio.** Riempi il segmento dei 20 m (14,070-14,100). Dopo due periodi in **DX sentiti** compare «K1ABC 20m FT8
14.0905» con «DXCC» su sfondo viola: è un paese nuovo. Doppio clic, e la radio è già sulla frequenza giusta.

### Avvisi

La casella **Avvisi** (accesa di serie) fa da sentinella anche per questi canali:

- **DXCC nuovo**: notifica del desktop e di Telegram, con le stesse regole di *Impostazioni › Notifiche* (al massimo una
  volta ogni 10 minuti per paese e banda, insieme ad Attività di banda);
- **Ricercato**: messaggio nella barra di stato, per esempio «Ricercato K1ABC sentito su 14.090 MHz FT8 (ascolto a
  banda larga HF)», al massimo una volta ogni 10 minuti per stazione e banda.

Gli avvisi non trasmettono mai. Se le regole DXCC sono spente e l'elenco dei Ricercati è vuoto, non c'è niente da avvisare.

### PSK Reporter

**Segnala queste decodifiche a PSK Reporter** (spenta di serie) manda le decodifiche con un locatore o un CQ, sulla loro
frequenza vera, solo da 1,8 a 30 MHz. Serve anche **Abilita rilevamento PSK Reporter** in *Impostazioni › Segnalazione*.
Le righe incerte («?» o a priori) non partono.

> **Attenzione.** Accendila solo se la frequenza dell'SDR è esatta (vedi «Correzione di frequenza»): gli spot sono
> pubblici e sarebbero sbagliati.

### Invia agli altri programmi

Nella riga **Invia agli altri programmi:** ci sono tre uscite, tutte **spente di serie**:

| Casella | Cosa fa | Per chi |
|---|---|---|
| **Server cluster DX, porta** (di serie 7300) | un piccolo cluster telnet: spot «DX de» delle stazioni decodificate qui **e dalla radio**; la stessa stazione sulla stessa banda al massimo ogni 5 minuti | N1MM+, DXLog, Log4OM…: collegali a 127.0.0.1 e a quella porta |
| **anche dalla rete** | permette il collegamento anche agli altri PC della rete di casa (Windows può chiedere il permesso del firewall) | un secondo PC |
| **UDP** | manda le decodifiche al server UDP di *Impostazioni › Segnalazione*, in formato WSJT-X, come client a parte «… - WIDE» con la frequenza del canale | GridTracker e i programmi di log |
| **File ALL_WIDE** | scrive le decodifiche in `ALL_WIDE_aaaammgg.TXT` (un file al giorno) accanto ad ALL.TXT; i file più vecchi di 30 giorni si cancellano | archivio e statistiche |

Il server cluster resta acceso anche a finestra chiusa (spot delle decodifiche della radio) e non annuncia le righe
incerte. UDP e ALL_WIDE riguardano solo le righe della banda larga. I **Destinatari UDP in più** di *Impostazioni › Segnalazione* non
ricevono queste righe.

**Esempio.** Usi Log4OM: spunta **Server cluster DX, porta** 7300 e in Log4OM aggiungi un cluster su 127.0.0.1 porta
7300. Gli spot di NBMODES arrivano nella finestra del cluster di Log4OM.

**Errori comuni.**

- «Server cluster DX non avviato sulla porta 7300»: la porta è già usata da un altro programma. Scegline un'altra.
- «Banda larga verso UDP: imposta il server UDP in Impostazioni › Segnalazione»: la casella UDP non fa niente finché il
  server non è scritto.
- Con molti canali il file ALL_WIDE arriva a 100 MB al giorno: accendilo solo se ti serve.

### Quanti canali?

| PC | FT8 o FT4 | FT2 | FT8+FT4 |
|---|---|---|---|
| vecchio (2 core, 4 GB) | circa 8 | circa 4 | circa 4 |
| recente (i5/i7 dal 2017) | fino a 20 | circa 8 | — |

Con due o tre modi ogni canale è decodificato in ciascuno: il carico si somma, e FT2 costa circa il doppio di FT8. Se il PC
non sta al passo, la riga di stato dice «N periodi saltati: troppi canali per questo PC». Togli qualche canale, oppure
passa da FT8+FT4 a un solo modo.

## MAP65 / QMAP / MSKMAP dall'SDR

### A cosa serve

**MAP65** e **QMAP** sono i due programmi di WSJT-X per l'EME a larga banda: decodificano insieme tutte le stazioni in 90 kHz.
MAP65 legge JT65 e Q65, QMAP legge Q65. NBMODES riceve l'I/Q dal tuo SDR e lo passa a loro, senza Linrad. I ricevitori sono
nella tabella qui sotto. **Linrad** continua a funzionare come prima. L'idea viene da **JTSkimmer** di VE3NEA, il formato di rete è
quello di **Linrad** (SM5BSZ).

MAP65 e QMAP sono in tutti gli installatori di NBMODES: Windows a 64 e a 32 bit, Linux e Mac. Su Windows a 32 bit, Linux e Mac
QMAP è una novità di questa versione: chi lo usa ci scriva com'è andata.

### Quali ricevitori

| Ricevitore | Che cosa serve | Due antenne |
|---|---|---|
| **SDRplay** (tutti gli RSP) | API SDRplay 3.x | sì, con l'RSPduo |
| **RTL-SDR** su USB | libreria rtlsdr e driver WinUSB (Zadig) | no |
| **Airspy R2, Mini, HF+** | libreria airspy o airspyhf | no |
| **HackRF** (solo ricezione) | libreria hackrf | no |
| **SoapySDR**: Lime, Pluto, USRP, bladeRF e altri | SoapySDR col modulo del ricevitore | sì, se ha due ingressi |
| **Hermes-Lite 2, ANAN, Red Pitaya** (HPSDR protocollo 1) | solo la rete | sì, coi modelli a due ingressi |
| **DLL ExtIO** (solo Windows) | la DLL del costruttore, a 32 o 64 bit | no |
| **IC-7610** ([USB 2]) | pacchetto USB I/Q di Icom | no |
| **TCI** (SunSDR), **rtl_tcp**, **SpyServer** | solo la rete | no |
| **Scheda audio** da almeno 96 kS/s | niente | sì, con 4 ingressi |
| **Linrad** o un altro programma | la rete, come prima | sì |

Le librerie si installano col programma del ricevitore: NBMODES non le include e non le scarica. Devono essere a 64 bit con NBMODES a
64 bit, a 32 bit con quello a 32. I ricevitori nuovi sono stati provati solo con ricevitori finti: chi li usa ci scriva com'è andata.

### Fonte e polarizzazione all'avvio

Quando si aprono, MAP65 e QMAP mostrano una piccola finestra con due scelte.

- **Fonte**: Linrad (di serie), la scheda audio (solo MAP65) o uno dei ricevitori della tabella. Se il programma l'hai aperto da
  NBMODES la fonte è già scritta e non si cambia.
- **Polarizzazione**. In MAP65: un'antenna, due antenne orizzontale e verticale (+), due a 45° e 135° (×), e quale delle due sta sul primo
  canale. In QMAP, quando arrivano due canali: il primo, il secondo, oppure la loro somma o differenza, cioè 45° e 135°. Per somma e
  differenza i due cavi devono avere la stessa lunghezza.

Premendo **Start** senza toccare niente, tutto resta come l'ultima volta; la prima volta è Linrad, con le porte di sempre. Per non vederla
più togli **Show at every start**: si riapre da *File › Source and polarization…*, dove si vedono anche lo stato e i guadagni del
ricevitore. Cambiando fonte o numero di antenne, chiudi e riapri il programma. La finestra è in inglese, come MAP65 e QMAP.

Così MAP65 e QMAP funzionano col tuo SDR anche a NBMODES chiuso. Un ricevitore scelto lì lo possono usare tutti e due insieme. L'IC-7610
no: la sua frequenza la sa solo NBMODES, quindi si apre da qui.

### Due antenne

Se il ricevitore ha due ingressi, nella finestra di NBMODES compare **Due antenne, una per ogni polarizzazione**. MAP65 decodifica le due
insieme e trova da solo la polarizzazione di ogni stazione; QMAP usa quella scelta all'avvio. Se in MAP65 i due cavi sono diversi, la fase
si trova con *Tools › Find Delta Phi*.

### Dove si trova

**Strumenti › MAP65 / QMAP / MSKMAP dall'SDR…** Si apre anche dal pulsante **MAP65 / QMAP…** di *File › Sorgente SDR in
ricezione…*. È tutto in una finestra: ricevitore, banda e i due pulsanti che aprono i programmi già pronti.

Quello che scegli qui vale solo per MAP65 e QMAP: la ricezione normale di NBMODES resta com'è. NBMODES però apre un ricevitore
alla volta: se ricevi già da un SDR, finché MAP65 o QMAP è aperto si usa quello scelto qui.

### Passi

1. In **Ricevitore** scegli il tuo. Sotto c'è scritto se manca qualcosa (la API SDRplay, la DLL, il driver) e dove si
   prende: NBMODES non scarica e non installa niente da solo.
2. Lascia il **Campionamento** proposto: è il più basso che basta.
3. In **Banda** scegli la banda e controlla il **Centro**: MAP65 e QMAP ricevono circa 43 kHz sotto e sopra. Con un
   transverter scrivi il suo oscillatore (per esempio 116 MHz per il 144/28): ogni banda ricorda il suo.
4. Premi **Apri MAP65** o **Apri QMAP**. Il ricevitore si apre insieme al programma e in basso compare «In funzione». Se
   NBMODES sta trasmettendo, si apre appena finisce.
5. La prima volta scrivi il tuo nominativo e il tuo locatore: in MAP65 *Setup › Options*, in QMAP *File › Settings*.
6. Se MAP65 e QMAP li usavi già, porta **Span** a **90** nella loro cascata: decodificano solo la banda che mostrano.

MAP65 e QMAP mostrano la frequenza vera, anche col transverter: lascia a 0 il loro offset. Il ricevitore resta acceso finché
uno dei due programmi è aperto, anche con questa finestra chiusa o con *Monitor* spento, e si spegne da solo circa 10 secondi
dopo. Per non mandare più niente togli la spunta a **Manda l'I/Q**.

### SDRplay

1. Installa la **API SDRplay 3.x** dal sito sdrplay.com. Chiudi SDRuno e gli altri programmi che usano il ricevitore.
2. Scegli **SDRplay RSP**, 192 kS/s. L'SDRplay arriva da solo ai 144, 432 e 1296 MHz: il transverter resta a 0.
3. Se la riga in basso dice «Rumore troppo basso» o «troppo alto», cambia LNA e riduzione di guadagno in *File ›
   Sorgente SDR in ricezione…*: valgono appena premi OK.

### Ricevitori con DLL ExtIO (solo Windows)

1. Scegli **DLL ExtIO** e con **Sfoglia…** indica la DLL del costruttore (per esempio `ExtIO_….dll` di HDSDR). Lasciala
   nella sua cartella: spesso ha bisogno dei file che le stanno accanto.
2. Vanno bene **sia le DLL a 32 bit sia quelle a 64 bit**. Quasi tutte sono a 32 bit: NBMODES a 64 bit le apre con un suo
   piccolo programma, `nbm-extio32.exe`, senza che tu debba fare niente.
3. Con **Finestra della DLL** si apre la sua finestra, dove si regolano guadagno e antenna. Se la DLL lo permette, attenuatore e AGC si
   regolano anche dalla finestra di NBMODES.
4. NBMODES conserva le regolazioni della DLL e gliele rimette alla prossima apertura.

### SDR collegato all'uscita IF della radio

Se il tuo SDR non è sull'antenna ma sull'uscita IF della radio (come panadapter), dillo una volta sola: dalla 1.18.0 c'è la scelta **Il
ricevitore è collegato a**, nella finestra di NBMODES e in quella che MAP65 e QMAP mostrano all'avvio.

1. Scegli **Uscita IF della radio** e scrivi la **IF** in MHz: la trovi nel manuale della radio.
2. Se una stazione che sale di frequenza la vedi scendere, metti la spunta a **Spettro invertito**.

NBMODES ricorda la risposta per quella DLL o quel ricevitore. L'SDR resta fermo sulla IF e MAP65 e QMAP seguono la radio quando giri la
manopola o cambi banda: non devi fermare né confermare niente. Se la sposti di molto a metà periodo, quello ricevuto prima si scarta,
perché avrebbe la frequenza sbagliata.

Sotto la scelta una riga dice che cosa NBMODES ha letto: dove sta il ricevitore, se copre la IF e se la radio risponde. Dove va il cavo e
se lo spettro è invertito non si può leggere: controlla con una stazione di cui conosci la frequenza. Inoltre:

- serve il **CAT** collegato. Se la radio non risponde si continua con l'ultima frequenza, e la riga lo dice: in quel caso le frequenze,
  e gli spot che MAP65 manda a PSK Reporter, possono essere sbagliati;
- aprendo MAP65 o QMAP **senza NBMODES** la frequenza della radio la scrivi tu, e va cambiata quando ti sposti;
- ricevi solo quello che passa dai filtri della radio, spesso meno di 90 kHz;
- finché MAP65 o QMAP è aperto, NBMODES non riceve dallo stesso SDR: usa l'audio della radio.

Non è ancora stato provato con una radio vera: chi lo usa ci scriva com'è andata.

### IC-7610

1. Installa il pacchetto USB I/Q di Icom e la FTD3XX.dll giusta, come spiegato in **Sorgenti SDR**. HDSDR deve essere chiuso.
2. Scegli **IC-7610 (porta [USB 2])**. Il campionamento è fisso.
3. L'IC-7610 riceve solo HF e 50 MHz. Per i 50 MHz non serve altro. Per i **144 MHz e oltre serve il transverter**: scrivi
   il suo oscillatore (se è già nelle *Impostazioni* di NBMODES lo trovi scritto). NBMODES può stare sulla frequenza della radio
   (28 MHz) o su quella vera (144 MHz): MAP65 e QMAP mostrano sempre quella vera.
4. Tieni la banda **Main** della radio vicina al centro: la finestra dice quale frequenza e quanto puoi spostarti (circa
   900 kHz sotto e sopra). Se esci, la finestra lo scrive in rosso. La correzione Doppler che NBMODES dà alla radio è già nel
   conto.
5. Il **CAT** deve essere collegato: solo da lì NBMODES sa dove sta la radio. Finché la radio non risponde MAP65 e QMAP non
   ricevono niente, e la finestra lo dice in rosso: le frequenze sarebbero sbagliate, e anche gli spot che MAP65 manda da solo
   a PSK Reporter. Senza CAT (radio **None**) conta la frequenza scritta in NBMODES: la radio deve stare lì.

### Radio TCI

Il centro è quello della radio (DDS) e NBMODES non lo sposta. A 192 kS/s il DDS può stare fino a 50 kHz dal centro, a 384
kS/s fino a 146 kHz. A 96 kS/s deve stare sul centro.

### MSKMAP: l'MSK144 su tutta la banda

**MSKMAP** è un programma a parte, come MAP65 e QMAP, ma per l'**MSK144**. Decodifica insieme tutte le stazioni in circa 88 kHz, anche
quelle fuori dalla frequenza di chiamata o da quella dove sta la radio. Serve un SDR: con l'audio della radio si sente una frequenza sola.

1. In questa stessa finestra scegli ricevitore e banda e premi **Apri MSKMAP**. Se MAP65 e QMAP sono chiusi il ricevitore va da solo
   dove si usa l'MSK144: centro 144,350 in 2 m e 50,270 in 6 m. Puoi cambiarlo, e si ricorda a parte. MSKMAP riparte sempre dai **2 m**:
   per un'altra banda sceglila qui prima di premere.
2. In alto scorre la banda, coi nominativi sulla loro frequenza. Sotto ci sono i ping, a sinistra, e le stazioni, a destra.
3. **Doppio clic** su una stazione, su un ping o sulla banda: NBMODES va su quella frequenza in MSK144, scrive nominativo e locatore e
   prepara il Tx1. *Abilita TX* lo accendi tu: **non trasmette mai da solo**, e
   se stai trasmettendo, hai *Abilita TX* acceso o una chiamata automatica pronta (per esempio W&P) non si sposta: MSKMAP lo scrive in rosso.
4. **Decode from … to** restringe il tratto da decodificare: su un PC lento consuma meno. **All** lo riporta tutto. **Only CQ** mostra
   solo i CQ.

Quando MSKMAP sente una stazione fuori dalla tua frequenza, NBMODES lo scrive fra gli avvisi brevi, per esempio «MSKMAP: I1ABC JN45
144.362 MHz, DF +300, 5 dB». Un avviso per stazione, e uno nuovo se cambia frequenza o torna dopo dieci minuti. Restano in *Aiuto ›
Ultimi avvisi*.

**Radio MHz** è la frequenza da mettere sulla radio, sul kHz intero. **DF** dice di quanti Hz il segnale è lontano dai 1500 Hz audio: è il
Doppler, più l'errore delle due radio. Per esempio, un segnale col centro a 144,3487 è radio su 144,347 con DF +200. Il doppio clic va sul
kHz intero e non insegue il Doppler. MSKMAP cerca fino a 500 Hz per lato, come *F Tol* al massimo: se in NBMODES
l'hai stretta, un segnale con DF più grande lì non si decodifica.

I ping finiscono anche in un file, *File › Open the log folder*. Mentre NBMODES
trasmette MSKMAP non riceve. Si può aprire anche da solo, a NBMODES chiuso, scegliendo il ricevitore nella finestra d'avvio; con Linrad
ascolta la porta 50006. La finestra è in inglese.

### Quello che torna a NBMODES

- **QMAP**: con NBMODES nel modo **Q65** le stazioni compaiono in *Accessori › Finestre › Stazioni Attive*; un clic porta la
  radio sulla stazione, anche se il transverter l'hai scritto solo qui. Gli spot a PSK Reporter hanno la frequenza dell'I/Q, anche se la radio è su un'altra banda. Il Q65 è
  spento di serie: si accende in *Impostazioni › Generale › Modi non ancora collaudati in aria*.
- **QMAP, segnali stretti (dalla 1.18).** Quando un segnale Q65-60C, D, E o Q65-30C, D non si legge, QMAP lo riprova da solo
  cercando un tono stretto, quasi fermo. In simulazione si leggono circa 980 segnali invece di 768, senza perderne nessuno. In aria
  non è ancora stato provato. Non c'è niente da accendere.
- **MAP65** non rimanda niente a NBMODES: le sue righe si leggono nelle sue finestre.

### Livello

NBMODES tiene il rumore sempre allo stesso livello, quello con cui MAP65 e QMAP lavorano meglio. Per misurare il rumore di
Sole e Luna spunta **Livello fermo**: il guadagno resta quello del momento e i misuratori dei due programmi seguono il
rumore vero.

### Un altro PC

In **Computer** scegli **Un altro, indirizzo IP:** e scrivi l'indirizzo (per esempio 192.168.1.20, non il nome del PC). Su
quel PC apri tu i programmi e scegli l'ingresso dalla rete a 96000 Hz: porta **50004** per QMAP, **50005** per MAP65. Qui
NBMODES non può sapere se là sono aperti e manda sempre: alla fine togli la spunta a **Manda l'I/Q**.

> **PC vecchi.** NBMODES per l'uscita I/Q usa poca CPU (su un i7 circa il 2 % di un core a 192 kS/s, il 6 % con
> l'IC-7610). Pesano MAP65 e QMAP:
> MAP65 occupa circa 1,3 GB di RAM, QMAP 0,85 GB, e ognuno usa un core intero mentre decodifica. Con 4 GB di RAM o due soli
> core aprine **uno alla volta**.

### Errori comuni

- **«Fuori banda»**: il ricevitore è lontano dalla banda scelta. Con l'IC-7610 e col TCI sposta la radio; con gli altri
  vuol dire che NBMODES lo sta usando per la ricezione principale o per la banda larga.
- **«Pronto: il ricevitore si apre insieme a MAP65 o QMAP»**: non è un errore, manca solo il programma.
- **Un errore del ricevitore in rosso**: sistema il cavo, la DLL o il driver e premi di nuovo **Apri MAP65** o **Apri QMAP**, anche se il
  programma è già aperto: NBMODES riprova. Vale anche se il ricevitore si ferma mentre lavora, per esempio se si stacca il cavo.
- **«MAP65 è già aperto, ma non da qui»**: ne hai già aperto uno a mano. Due insieme si rovinano le decodifiche: chiudilo e premi
  di nuovo il pulsante.
- **Il pulsante Apri MAP65 o Apri QMAP è spento**: l'oscillatore scritto è troppo alto per la banda, oppure il programma manca dalla
  cartella di NBMODES e la riga accanto lo dice: reinstalla NBMODES.
- **MAP65 o QMAP aperti ma cascata ferma**: controlla la riga in basso della finestra e, se li hai aperti a mano, che
  l'ingresso sia dalla rete e la porta quella giusta: **50004** per QMAP, **50005** per MAP65. Con un'altra porta NBMODES non
  apre il ricevitore.
- **«… non trovata: arriva col programma del ricevitore»**: installa il programma del ricevitore, a 64 bit se NBMODES è a 64 bit. Tra
  parentesi c'è dove NBMODES l'ha cercata.
- **Usi anche Linrad**: togli la spunta a **Manda l'I/Q**, altrimenti appena apri QMAP è NBMODES a prendersi il ricevitore.

Le guide di QMAP e MAP65 sono in *Aiuto › Guide rapide*.

# Log e servizi in rete

## Il log di NBMODES

Il log è un file **ADIF**, come in WSJT-X. Il «già lavorato» si legge direttamente da lì. La finestra del log viene dal
registro di **MSHV** (LZ2HV), adattata.

### La finestra del log

**File › Log › Log…** (oppure **Ctrl+Maiusc+G**) apre **«Log NBMODES-IC8TEM»**.

- In alto: il pulsante **☰ Menu**, la casella **Trova:** (nominativo, locatore, commento…) e **Azzeramento fittizio del
  log (UTC):** con una data `AAAAMMGGhhmmss`. Con l'azzeramento fittizio contano come «lavorati» solo i QSO da quella data;
  il log non cambia. Se la data non è valida diventa rossa e non filtra niente.
- La tabella: Data, Inizio, Fine, Nominativo, Locatore, Inv., Ric., Modo, Banda, Freq kHz, Prop, Distanza, Commento.
  Clic su un titolo per ordinare; **doppio clic** su una riga per modificarla.
- In basso: **Modifica QSO**, **Aggiungi QSO a mano**, **Elimina selezionati**, **Ordine predefinito**, **Non inviati** (dalla 1.19), **Chiudi**.
- Dalla 1.18.0 la tabella è in ordine di **data e ora insieme**, col QSO più recente in alto. Un clic su **Data**, **Inizio** o
  **Fine** ordina per data e ora e non mescola i giorni. Cambia solo la vista: il file ADIF resta com'è.

Il **☰ Menu** contiene: **Crea log nuovo (con copia del vecchio)**, **Crea copia del log**, **Aggiungi ADIF al log
(senza doppioni)…**, **Aggiungi da QLog / Log4OM / CQRLOG / KLog…**, le esportazioni (**Esporta selezionati in ADIF…**,
**Esporta tutto in ADIF…**, **Esporta in Cabrillo…**, **Esporta in EDI (contest VHF/UHF)…**), **Estratto per una
stazione (OQRS)…**, **Invia i QSO selezionati a**, **Trova ed elimina QSO doppi…**, **Completa gli stati USA mancanti…**, **Statistica del log per banda e
modo**.

**Stati USA per banda… (dalla 1.19.0).** La tabella dei 50 stati, una colonna per banda: **L** = lavorato, **C** = confermato (LoTW o
cartolina). In alto quanti ne hai su 50, in fondo quanti QSO sono senza uno stato sicuro: per quelli c'è la voce qui sotto.

**Completa gli stati USA mancanti… (dalla 1.18.0, voce 858).** Scrive il campo STATE nei QSO con stazioni USA che non ce l'hanno.
Lo stato viene dal locatore del QSO; se il quadrato è a cavallo di più stati (EN91: Ohio o Pennsylvania) vale il locatore di
CALL3, solo se è nello stesso quadrato. Se non basta il campo resta vuoto. Prima vedi quanti QSO cambiano e i primi esempi, poi
confermi. Uno stato già scritto non cambia mai, e del log resta una copia. CALL3 indovina circa 98 volte su 100.

> **Protezione.** Se in un'esportazione scegli per sbaglio il nome del file del log, NBMODES rifiuta: «Questo è il file del
> log: scegli un altro nome.»

### Quanti QSO e quanti quadrati nel modo in uso

Dalla 1.18.0 una scritta piccola dice quanti QSO e quanti quadrati diversi hai fatto nel modo in uso, per esempio
**«FT8: 36 QSO · 21 quadrati»** (idea di PA1HD). Cambia da sola col modo, e si aggiorna quando registri, correggi, importi o
elimini un QSO.

- **Dove sta.** In uno spazio già vuoto: la riga in basso nella vista compatta, la barra di stato nella vista JTDX, la legenda
  dei colori o la barra dei menu nella vista normale, la fascia in alto nelle viste MSHV e 1024. Non copre pulsanti e non
  allarga la finestra. Se il posto è poco diventa **«36 · 21»**, e se non basta sparisce. A 1024x768 la compatta la mostra
  intera, la normale e la 1024 di solito corta, la JTDX intera ma non sempre, la MSHV quasi mai. I numeri si leggono sempre
  nella finestra del contatore.
- **Col mouse sopra** vedi il totale di tutti i modi e la data di partenza. **Un clic** apre la finestra delle scelte.
- **File › Log › Contatore dei QSO e dei quadrati…** apre la stessa finestra: acceso o spento (di serie è acceso), **Tutto il
  log** oppure **Dal (UTC)** con data e ora. **Da adesso** fa partire il conto da questo minuto, per esempio all'inizio di un
  contest. Le scelte restano al prossimo avvio.
- **I quadrati** si contano dai primi 4 caratteri del locatore: JO32cg e JO32 sono lo stesso quadrato. Un QSO senza locatore
  conta come QSO e non come quadrato.

Conta solo il log di NBMODES (compreso quello della Multi Answer, se lo tieni a parte), non il log di un altro programma usato
per il «già lavorato». L'azzeramento fittizio del log non lo cambia: ha la sua data. I QSO senza data si contano solo con
**Tutto il log**. In WSPR, FST4W, Echo e FreqCal la scritta non c'è.

### Copie e controlli del log

Nel menu **File › Log** ci sono anche alcune voci prese da MSHV:

| Voce (italiano) | In inglese | Cosa fa |
|---|---|---|
| Avvisa se chiami una stazione già collegata (banda e modo) | Warn when calling a station already worked (band and mode) | dopo un doppio clic la barra di stato dice se il nominativo è già nel log su quella banda e quel modo; solo un avviso, la chiamata parte lo stesso. Accesa di serie |
| Copia giornaliera del log (ultimi 14 giorni) | Daily copy of the log (last 14 days) | ogni giorno, e poi ogni ora, copia il log ADIF e wsjtx.log nella cartella `log-copies` (una cartella al giorno, si tengono le ultime 14). Accesa di serie |
| Apri la cartella delle copie del log | Open the log copies folder | apre `log-copies` |
| Apri la cartella dei rapporti di crash | Open the crash reports folder | apre `CrashReports` |

Per importare un log intero da un altro programma usa **File › Log › Importa QSO**. L'importazione lavora in sottofondo: la decodifica e la TX vanno avanti, il menu resta spento e la barra di stato dice da dove si sta importando finché non arriva il riepilogo. Con un QSO in corso o **Abilita TX** acceso NBMODES chiede prima. Un QSO registrato intanto resta nel log; se chiudi il programma (o cambi configurazione) a metà, l'importazione si ferma senza scrivere niente e NBMODES te lo dice al prossimo avvio: rifalla.

La protezione dal QSO doppio (stesso nominativo, banda e modo registrati in automatico una volta sola in 10 minuti) vale anche dopo un riavvio: all'avvio NBMODES legge solo la fine del log (anche del file della Multi Answer col log diviso) e ritrova i QSO degli ultimi 10 minuti.

### Opzioni del QSO registrato

In *Impostazioni › Segnalazione*, riquadro **Registrazione**:

- **Registra automaticamente**: il QSO va a log senza la finestra Log QSO;
- **Distanza nei commenti** (presa da JTDX): aggiunge al commento la distanza fra il tuo locatore e quello del DX; se
  manca un locatore non aggiunge niente;
- **Registra la frequenza del dial (senza audio)** (spenta di serie, idea di DK5EW): nel log va la frequenza del dial di
  ricezione (per esempio 144,174 MHz) invece di dial + audio TX (144,1762 MHz). Lo stesso valore va nel log ADIF, in UDP
  e nei log in rete. I QSO via satellite e crossband restano con le loro frequenze di salita e discesa.

## Estratto per una stazione (OQRS)

### A cosa serve

Molte spedizioni chiedono la QSL con un modulo in rete (**OQRS**) dove scrivere data, ora, banda e modo di ogni QSO. Questo
estratto li prepara tutti in un colpo, così non sbagli a copiarli.

### Dove si trova

Finestra del log (*File › Log › Log…*), **☰ Menu › Estratto per una stazione (OQRS)…**.

### Passi

1. Se vuoi, seleziona prima una riga della stazione: il nominativo viene proposto da solo.
2. Scegli **Estratto per una stazione (OQRS)…** e conferma o scrivi il nominativo.
3. Si apre **«QSO con K1ABC (per l'OQRS)»** con tutti i QSO con quella stazione, dal più vecchio: data, ora UTC,
   nominativo, banda, MHz, modo, rapporti.
4. Premi **Copia** e incolla le righe nel modulo OQRS, oppure **Salva ADIF…** o **Salva CSV…** se il modulo accetta un
   file.

Sono compresi anche **/P**, **/M** e **/QRP**. Con un altro prefisso o suffisso (per esempio EA8/K1ABC) l'estratto prende
solo quel nominativo esatto.

**Esempio.** Hai lavorato K1ABC tre volte, in FT8 su 20 e 15 m e in FT4 su 17 m. Nell'estratto vedi tre righe, premi
**Copia** e le incolli nel modulo OQRS del QSL manager.

## Invio automatico a QRZ Logbook, Club Log ed eQSL

### A cosa serve

A ogni QSO registrato NBMODES lo manda da solo a **QRZ Logbook** e/o a **Club Log**, senza aprire altri programmi.

### Dove si trova

**File › Log › Caricamento del log (QRZ, Club Log)**:

- **Carica ogni QSO su QRZ Logbook**;
- **Chiave API di QRZ Logbook…** (voce 835, dalla 1.18): per scrivere o cambiare la chiave quando vuoi;
- **Carica ogni QSO su Club Log**;
- **Token di Club Log…** (voce 796, dalla 1.17);
- **Manda i QSO a LoTW da solo (TQSL)** (voce 797, dalla 1.17);
- **Stato DXCC Club Log e avvisi Telegram…** (vedi più avanti).

### Passi

1. Spunta **Carica ogni QSO su Club Log**.
2. NBMODES chiede **E-mail di Club Log**, **Password di Club Log** e **Chiave API dell'applicazione Club Log**. Per QRZ
   chiede solo la **Chiave API di QRZ Logbook**.
3. Le credenziali restano nel **portachiavi del sistema** (su Windows, Gestione credenziali), mai nel file delle
   impostazioni. Senza portachiavi valgono solo per la sessione.
4. Da quel momento ogni QSO registrato parte da solo. La barra di stato dice l'esito («Caricamento del log su Club Log:
   ok»).

### La chiave di QRZ.com

- La chiave API **non è la password** di QRZ. Su qrz.com apri *My Logbook*, scegli il log del tuo nominativo, poi *Settings*:
  la chiave è lì. Ogni log ha la sua.
- Per l'invio dei QSO da un programma QRZ chiede l'**abbonamento XML** a pagamento (o superiore). Senza, rifiuta anche una chiave
  giusta.
- Dalla 1.18 gli spazi copiati insieme alla chiave si tolgono da soli. Con le versioni di prima copiala senza spazi davanti e
  in fondo.

### Club Log con il token

Club Log mostra il token **una volta sola**, quando lo crei. Se lo hai perso non serve ritrovarlo: creane uno nuovo.

Al posto di e-mail, password e chiave API puoi usare un **token** (voce 796). Su clublog.org apri *Settings › API* e crealo
(comincia per `cl_`), poi incollalo in **Token di Club Log…**. Sta nel portachiavi del sistema. Per toglierlo riapri la voce,
lascia vuota la casella e premi OK: tornano e-mail, password e chiave API. Un token «Test mode» non registra niente: NBMODES
se ne accorge, si ferma e te lo dice.

È lo stesso token dello **Stato DXCC Club Log**: se lo hai già messo lì, i QSO partono già col token. Se quel token non può
mandare QSO ma ci sono e-mail, password e chiave API, NBMODES usa quelle. Se Club Log chiede di aspettare, la coda aspetta
tutto il tempo che dice.

### eQSL

**eQSL** si accende in *Impostazioni › Avanzate*, riquadro **eQSL.cc**, con utente, password e, se hai più di una posizione, il
**QTH**. Dalla 1.19 (voce 939) passa dalla stessa coda di QRZ e Club Log: senza rete i QSO aspettano e partono da soli, anche dopo un
riavvio. NBMODES legge la risposta di eQSL:

- un QSO già presente vale come mandato;
- se eQSL rifiuta utente, password o posizione l'invio si ferma e compare **un solo** avviso. I QSO restano in coda e partono appena
  correggi il riquadro e premi OK;
- ogni QSO parte con la posizione (QTH) che avevi quando lo hai fatto.

Dalla 1.19 (voce 942) la **password di eQSL** sta nel **portachiavi del sistema** (su Windows, Gestione credenziali) e non più in chiaro nel
file delle impostazioni. È una sola per l'invio automatico e per **Invia i QSO selezionati a › eQSL**; ogni profilo completo ha la sua.

- Il passaggio avviene da solo al primo avvio, per tutti i profili. NBMODES toglie la password dal file solo dopo averla riletta dal
  portachiavi. Se il portachiavi non funziona resta nel file, come prima, e NBMODES riprova il giorno dopo.
- La stessa password viene tolta anche dalle copie di sicurezza delle impostazioni: se ne rimetti una, NBMODES la ritrova nel portachiavi.
  Una password **diversa**, di prima, resta nelle copie dei giorni vecchi, che si cancellano da sole dopo 7 giorni d'uso.
- Per toglierla del tutto svuota la casella in *Impostazioni › Avanzate* e premi OK.
- Un profilo completo eliminato e poi ripreso da una copia dei giorni scorsi torna senza password: va riscritta.
- Se torni a una versione prima della 1.19, o porti le impostazioni su un altro PC, devi riscriverla.

### LoTW da solo

Con **Manda i QSO a LoTW da solo (TQSL)** (voce 797, spenta di serie; c'è anche in *Impostazioni › Registro e LoTW*) i QSO
nuovi partono da soli per LoTW:

- serve TQSL già installato, col certificato. Quando accendi la voce NBMODES chiede la posizione di stazione di TQSL;
- partono insieme, al massimo una volta ogni 30 minuti, e l'invio non comincia mai durante la TX o la decodifica; quelli in attesa stanno in `lotw-in-coda.adi` e non si perdono se
  chiudi il programma;
- se l'invio non riesce compare un avviso che non blocca la finestra. Senza rete NBMODES riprova da solo; se TQSL rifiuta,
  la coda resta ferma finché non spegni e riaccendi la voce, o al prossimo avvio;
- la posizione vale per un nominativo solo: i QSO fatti con un altro (per esempio /P) non partono, e la barra di stato lo dice;
- se il certificato ha una password TQSL la chiede ogni volta: dopo 5 minuti senza risposta NBMODES rinuncia e avvisa;
- i QSO che TQSL salta (già mandati, o fuori dalle date del certificato) restano copiati in `lotw-saltati.adi` e li trovi in **Non inviati**.

### Come lavora la coda

Le regole vengono da **Club Log Universal Listener** di IK2JUB, riscritte:

- ogni QSO entra prima in una coda su disco (`uploads-in-coda.adi` nella cartella dei dati), così non si perde se manca la
  rete o chiudi il programma;
- fra due invii passano almeno 5 secondi; con 20 o più QSO in coda Club Log li riceve a blocchi, al massimo uno ogni 5
  minuti;
- senza rete, o con il servizio occupato, la coda riprova da sola con attese crescenti (10, 20, 40… secondi, poi ogni 5
  minuti);
- un QSO che il servizio rifiuta per sempre va in `uploads-rifiutati.adi`, accanto alla coda, e lo trovi in **Non inviati**;
- all'avvio la coda rimasta riparte dopo 30 secondi, non mentre il programma si apre.

Con i **sottoprofili** ogni QSO parte col suo nominativo (STATION_CALLSIGN); vedi «Sottoprofili per nominativo».

### QSO non inviati

Nella finestra del log il pulsante **Non inviati** (col numero), o **☰ Menu › QSO non inviati…**, apre l'elenco dei QSO rifiutati da
QRZ, Club Log o eQSL e di quelli saltati da TQSL, col motivo (voce 941, dalla 1.19). Ci sono anche quelli messi da parte dalle versioni
di prima.

- **Rimanda** rimette in coda i QSO scelti. Da solo non parte niente. Il servizio deve essere acceso, se no NBMODES te lo dice.
- Un QSO esce dall'elenco quando il servizio lo accetta; se lo rifiuta di nuovo resta, col motivo nuovo. TQSL salta nello stesso modo i QSO
  già mandati a LoTW e quelli fuori dalle date del certificato: quelli che sai già su LoTW toglili tu dall'elenco.
- L'elenco è uno per tutti i profili completi. Se un QSO è stato fatto con un altro nominativo NBMODES chiede conferma prima di rimandarlo.
- **Togli dall'elenco** lo toglie solo da qui: nel log resta.
- Se il QSO è sbagliato, prima correggilo nel log: si corregge anche nell'elenco.

### QSO corretto nel log

Quando correggi un QSO nella finestra del log (voce 940, dalla 1.19):

- se è ancora in una coda di invio si corregge anche lì, e la versione sbagliata non parte;
- per gli altri servizi accesi NBMODES chiede una volta sola se rimandarlo. La domanda non blocca il programma;
- NBMODES non cancella niente online: la versione sbagliata toglila **a mano** dal sito **prima** di rispondere Sì. Su LoTW i QSO non si
  possono togliere: quello sbagliato resta senza conferma.

Con **Completa gli stati USA mancanti…** la domanda è una sola per tutti i QSO, e la risposta proposta è No.

### Errori comuni

- **Credenziali rifiutate**: l'invio si ferma e compare **un solo** avviso, che non blocca la finestra (puoi essere in
  aria). I QSO restano in coda. Per scrivere le credenziali nuove **spegni e riaccendi** la voce del menu.
- **«Club Log ha rifiutato i QSO di K1ABC/P»**: quel nominativo non è nel tuo account Club Log. Aggiungilo su Club Log o
  controlla le credenziali.
- **«3 QSO rifiutati di fila»**: di solito nominativo o impostazioni sbagliati; l'invio si ferma per non svuotare la coda.

### Stato DXCC Club Log e avvisi Telegram

**File › Log › Caricamento del log (QRZ, Club Log) › Stato DXCC Club Log e avvisi Telegram…** apre una finestra con due
riquadri:

- **Stato DXCC da Club Log**: **Scarica lo stato DXCC da Club Log (all'avvio e ogni 6 ore)**. Porta in NBMODES i DXCC
  lavorati e confermati per banda, comprese le QSL cartacee e i QSO fatti con altri programmi, uniti al log del PC per gli
  avvisi ATNO e banda nuova. Usa le credenziali dell'invio del log (**Credenziali Club Log…**) oppure un token API. Pulsante
  **Scarica ora**.
- **Avvisi su Telegram**: **Invia gli avvisi DXCC su Telegram**, con **DXCC nuovo (ATNO)** e **DXCC nuovo sulla banda**.
  Crea un bot con @BotFather, mandagli un messaggio una volta e scrivi **Token del bot:** e **Chat ID:** (il tuo numero
  utente di Telegram). Premi **Prova** per ricevere un messaggio di prova. Il token resta solo nel portachiavi; **Dimentica il token** lo cancella.

Come appaiono gli avvisi è spiegato in «Colori, notifiche e filtri».

## Invio di molti QSO insieme (anche LoTW ed eQSL)

### A cosa serve

Per mandare in una volta QSO vecchi, o un gruppo scelto, a **Club Log**, **QRZ Logbook**, **eQSL** o **LoTW**.

### Passi

1. Apri il log (*File › Log › Log…*) e seleziona i QSO (Ctrl+clic o Maiusc+clic). Senza selezione NBMODES chiede se
   mandare tutto il log.
2. **☰ Menu › Invia i QSO selezionati a** e scegli **Club Log**, **QRZ Logbook**, **eQSL** o **LoTW (TQSL)**.
3. Rispondi alle richieste delle credenziali (la prima volta).

Per **LoTW** serve **TQSL** (TrustedQSL dell'ARRL) installato: NBMODES lo cerca da solo e, se non lo trova, chiede
«Dov'è TQSL (TrustedQSL)?». La prima volta chiede anche il **Nome della posizione di stazione in TQSL**, che deve essere
scritto come in TQSL. TQSL firma e manda i QSO senza finestre; quelli già su LoTW vengono saltati («tutti i QSO erano già
su LoTW»).

**Esempio.** Hai fatto 40 QSO a un field day. Selezioni quelle righe e scegli **LoTW (TQSL)**: alla fine la barra di
stato dice «firmati e inviati».

## Wavelog e Cloudlog

### Dove si trova

*Impostazioni › Avanzate*, riquadro **Cloudlog o Wavelog**:

1. Spunta **Carica i QSO su Cloudlog o Wavelog**.
2. Scrivi **URL API:**, **Chiave API:** e scegli il **Profilo della stazione:**.
3. Premi **Verifica connessione**: verde = può caricare, arancione = chiave valida ma solo in lettura, rosso = qualcosa non
   va.
4. Se vuoi, spunta **Segnala lo stato della radio in tempo reale** e scrivi un **Nome della radio:** diverso per ogni
   istanza.

### Cosa aggiunge NBMODES

L'invio è quello di WSJT-X; NBMODES ci mette una **coda su disco** (`wavelog-in-coda.adi`): un QSO alla volta, nuovi
tentativi a tempo, niente finestra a ogni errore. La barra di stato dice «Wavelog: QSO inviato, 2 ancora in coda» oppure
«Wavelog: invio non riuscito, 1 QSO in coda — …». I QSO rimasti dalla volta prima ripartono 20 secondi dopo l'avvio. La
chiave non compare mai nei messaggi.

> **Attenzione.** Se usi già **WaveLogGate** per caricare i QSO o lo stato della radio, lascia spente queste caselle:
> altrimenti i QSO arrivano due volte.

## PSK Reporter

- **Segnalare chi senti**: *Impostazioni › Segnalazione*, **Abilita rilevamento PSK Reporter**. Con `--test-mode` non
  parte nessuno spot. Se usi il CAT, gli spot partono solo quando la radio ha risposto e ha dato la sua frequenza: con
  la radio spenta o scollegata NBMODES non segnala nulla, per non mandare la frequenza dell'ultima volta. Appena la
  radio si collega può saltare circa un periodo. Vale anche per WSPRnet. Senza CAT (radio **None**) conta la banda che
  scegli tu. Con l'I/Q diretto dell'IC-7610 l'ascolto a banda larga aspetta che la radio risponda da almeno **30
  secondi** (dalla 1.13). Se il PC è senza rete, dalla 1.13 gli spot aspettano (gli ultimi 2048) e partono quando
  torna: NBMODES riprova ogni 30-60 secondi, o subito con **Riconnetti** nella riga **Rete** della scheda Stato. Se
  intanto cambi nominativo o locatore, quelli in attesa si scartano: li aveva sentiti la stazione di prima. Con il
  router acceso ma senza Internet NBMODES non se ne accorge e quegli spot si perdono; con **Usa la connessione
  TCP/IP** (dal prossimo avvio) se ne accorge in qualche minuto.
- **Mappa PSK Reporter** (in fondo al menu **Strumenti**): apre nel browser la mappa di chi ha ascoltato il tuo
  nominativo negli ultimi 15 minuti, sulla banda e sul modo attuali. Serve il nominativo nelle Impostazioni.
- **Accessori › Finestre › Chi mi ascolta (PSK Reporter)…**: la tabella dei paesi che ti hanno ricevuto nell'ultima mezz'ora;
  è spiegata in «Chi mi sente e avviso tropo/Es».
- La banda larga può segnalare anche le sue decodifiche (vedi «Ascolto a banda larga HF»).

### LiveCQ di N6NU: le decodifiche EME sul sito

[LiveCQ di N6NU](https://livecq.n6nu.org) è una pagina pubblica che mostra dal vivo chi si sta sentendo in EME.
Accendi *Impostazioni › Segnalazione*, **Manda le decodifiche Q65 e JT65 a LiveCQ (N6NU)** (spenta di serie; non serve
registrarsi).

- **Che cosa parte**: le decodifiche in **Q65** su ogni banda e in **JT65** da 50 MHz in su. FT8, FT4 e gli altri modi non
  partono: il sito non è fatto per quelli. Al massimo una riga per stazione in ogni periodo, più la fine del QSO.
- **Quali dati**: il tuo nominativo e il tuo locatore, il nominativo e il locatore ricevuti, la stazione chiamata,
  frequenza, modo, ora, dB e DT. **Sul sito li vede chiunque.**
- **Quando no**: mai dalle registrazioni, mai le righe dubbie (con «?»), mai con `--test-mode`, e con il CAT solo dopo che
  la radio ha dato la sua frequenza.
- **Senza disturbare**: gli invii aspettano la fine della decodifica e della trasmissione. Senza rete non esce nessun
  avviso: NBMODES riprova da solo sempre più di rado (da 30 secondi a 5 minuti) e lascia perdere gli spot più vecchi di 15
  minuti. Il primo errore è scritto nel registro.
- **MAP65 e QMAP** mandano le loro decodifiche per conto proprio, con le loro impostazioni: questa casella non le cambia.

**Leggere chi si sta sentendo.** **☰ › Accessori › Chat & Cluster › LiveCQ (N6NU)…** apre una finestra con le decodifiche
dell'ultima ora di tutte le stazioni che le mandano al sito, sulla banda in uso (al massimo le 100 più recenti): ora,
nominativo, locatore, modo, messaggio, dB, DT, frequenza, chi ha ricevuto e con quale programma.

- La lettura è **spenta di serie**: accendi **Leggi dal sito una volta al minuto** in alto nella finestra.
- Legge solo con la finestra aperta, al massimo una volta al minuto, mai durante la decodifica o la trasmissione. Il tuo
  nominativo non viene mandato.
- **Doppio clic** su una riga: nominativo, locatore e frequenza del DX. Modo e periodo restano i tuoi: guarda la colonna
  *Modo* e cambiali se serve. **La TX non parte mai**; se *Abilita TX* era acceso si spegne, come con il cluster.
- Se il sito non risponde lo dice la riga in alto, e NBMODES riprova sempre più di rado (fino a 15 minuti).
- Mandare e leggere sono due scelte separate: puoi accendere solo l'una o solo l'altra.

## CALL3.TXT, locatori e utenti LoTW

**File › Liste e database** contiene:

- **Aggiorna CALL3.TXT adesso** e **Aggiorna CALL3.TXT e LoTW ogni giorno** (acceso di serie): scarica CALL3.TXT e l'elenco
  degli utenti LoTW. CALL3.TXT nasce dall'unione, nell'ordine, del CALL3 di **WSJT-X Improved** (DG2YCB), di quello EME di
  **W7GJ** e dei dati di **JTDX**. Il file precedente resta in `CALL3.bak`.
- **Completa i locatori mancanti con G7VRD** (acceso di serie): per i nominativi decodificati che mancano in CALL3.TXT, o
  hanno solo 4 caratteri, chiede il locatore a 6 caratteri al servizio pubblico **G7VRD** (al massimo 40 al minuto, una
  volta al giorno per nominativo) e lo scrive in CALL3.TXT.

Il CALL3.TXT installato col programma contiene già i locatori fissi dei log di IC8TEM (blocco `// [NBMODES-FISSI]`),
vhf.csv e il call3 di JTDX. Quando una versione nuova porta locatori fissi aggiornati, il tuo CALL3.TXT si riscrive una
volta da solo, anche con l'aggiornamento giornaliero spento; le tue voci a mano restano sopra tutto.

**Locatori cambiati.** Quando una stazione trasmette un locatore diverso da CALL3 per almeno 3 periodi in 2 minuti diversi,
NBMODES lo aggiorna (stazione spostata o in portatile). Una piccola rete impara dagli esiti veri e può solo diventare più
severa.

**Salvataggio e velocità** (dalla 1.11.0). CALL3.TXT si legge in una frazione di secondo (prima servivano alcuni secondi
sui PC lenti) e la fase tardiva usa lo stesso elenco, senza tenerne una seconda copia in memoria. I locatori imparati si
scrivono nel file **al massimo una volta l'ora** e sempre alla chiusura, in sottofondo: con uno spegnimento improvviso
si perde al più un'ora di locatori imparati. Se chiudi NBMODES mentre scarica l'aggiornamento quotidiano, lo
scaricamento si ferma e si rifà al prossimo avvio. Mentre NBMODES rilegge l'elenco dei nominativi (se ci mette più di
un secondo) la barra di stato mostra **«Elenco nominativi…»**.

Le opzioni degli utenti LoTW (giorni, data, segno a fine riga) sono in «Registro e LoTW» del capitolo Impostazioni.

## Bande programmate FT8

**Accessori › FT8/FT4 › Bande programmate FT8** accende il cambio di banda a orario; **Tabella bande programmate FT8…**
apre la tabella di 24 ore UTC, con una banda (o **Nessun cambio**) per ogni ora. All'inizio di ogni ora NBMODES passa sulla
banda scelta, ma **mai** mentre trasmetti, con **Abilita TX** acceso, durante un QSO, con Multi Answer o Caccia
attivi, o con Monitor spento: in quel caso riprova ogni minuto e la barra di stato dice «Bande programmate: passaggio a
… rinviato». L'idea
viene dal «Band scheduler» di JTDX.

**Esempio.** Di notte 40 m, dalle 07 alle 12 UTC 20 m, dalle 12 alle 16 UTC 15 m: lasci NBMODES in ascolto e trovi in
Attività di banda le bande aperte.

# Strumenti di controllo

Questi strumenti servono quando qualcosa non va, o per controllare che tutto sia a posto. **Nessuno trasmette da solo.**

## Registro dettagliato

### A cosa serve

`NBMODES-verbose.log` racconta tutto quello che fa il programma, con orari in **UTC**: caratteristiche del PC, ogni
decodifica, ogni scelta di auto-sequenza, Multi Answer, Caccia e fase tardiva, ogni opzione cambiata (prima → dopo), le
misure di risorse. È **la prima cosa da mandare** quando qualcosa non va: senza registro è difficile capire cosa è
successo in aria.

### Dove si trova

Nella cartella dei dati (`%LOCALAPPDATA%\NBMODES-IC8TEM`; con `--rig-name` la cartella ha anche quel nome). Il modo più
semplice: **File › Log verboso › Apri la cartella del log verboso**.

### Le opzioni (File › Log verboso)

| Voce | Scelte | Di serie |
|---|---|---|
| **Tieni nel file attuale** | 1 giorno (le righe più vecchie vanno in archivio), 3 giorni, 7 giorni | 1 giorno |
| **Tieni nell'archivio** | 30 giorni, 90 giorni, Per sempre | 30 giorni |
| **CAT della radio in dettaglio (log più grande)** | acceso / spento | spento |
| **Apri la cartella del log verboso**, **Apri la cartella dell'archivio** | — | — |

Le righe vecchie vanno nella cartella `verbose-archive`, un file per giorno (`NBMODES-verbose-AAAA-MM-GG.log`). Le scelte
valgono **dal prossimo avvio**. Dalla 1.11.0 i file d'archivio più vecchi di **Tieni nell'archivio** si cancellano
davvero, all'avvio e al massimo una volta al giorno; il file attuale `NBMODES-verbose.log` non si cancella mai. Dalla 1.11.0 i registri verbosi (file attuale e archivio
insieme) **non superano 200 MB in tutto**.

Dopo la 1.12.0 (voce 549) un registro molto grande non rallenta più l'avvio: la parte più vecchia va in archivio in un
file solo. Un file d'archivio troppo grande per il tetto dei 200 MB si accorcia, tenendone la fine, invece di sparire
intero. Su **macOS e Linux** fino alla 1.12.0 il registro si comportava come se «CAT della radio in dettaglio» fosse
sempre acceso: ora la scelta vale come su Windows. Gli errori del CAT si scrivono sempre.

Dalla 1.13 il registro è più leggero. Lo stato della radio si scrive solo quando cambia qualcosa (frequenza, modo, split,
PTT…); potenza, ROS e ALC stanno in una riga sola a fine trasmissione. Gli spot per PSK Reporter stanno in una riga per
ogni invio. Su Windows e Mac, se la memoria sale di oltre 50 MB mentre si registra un QSO, si rilegge la finestra Log o si
aggiorna CALL3.TXT, una riga `MEMORIA` lo dice.

> **PC vecchi.** Lascia spento «CAT della radio in dettaglio»: scrive ogni domanda alla radio e il file cresce in fretta.
> Accendilo solo per studiare un problema della radio, poi spegnilo.

**Come usarlo.** Se un problema capita in aria alle 13:11 italiane d'inverno, nel registro cerca 12:11 (UTC). Righe utili:
`MULTI ANSWER`, `LOG QSO`, `FASE TARDIVA`, `TX:`, `RISORSE`, `COLLAUDO`.

## Segnala problema

### A cosa serve

Prepara in un clic uno zip con tutto quello che serve a IC8TEM per capire un problema.

### Dove si trova

**Aiuto › Segnala problema…**, oppure il pulsante **⚑ Segnala problema** nella striscia in basso della finestra (accanto
alla legenda dei colori).

### Passi

1. Appena succede il problema, premi **Segnala problema**: si apre una piccola finestra.
2. Scrivi in breve cosa è successo (facoltativo) e premi **OK**. Subito dopo NBMODES fa la schermata di ogni finestra
   aperta, così come sono in quel momento, e poi prepara lo zip. Con **Annulla** non si fa niente.
3. Il messaggio finale dice dove è lo zip; **Apri cartella** lo mostra.
4. Manda lo zip a IC8TEM. **Non viene inviato niente da solo.**

### Cosa contiene

- il registro dettagliato degli **ultimi 15 minuti**;
- la fine della **sessione precedente** (ultime 300 righe): la scheda dice se NBMODES si era chiuso bene o di colpo;
- i **rapporti di crash** degli ultimi 3 giorni; sul Mac anche quelli che scrive macOS, nella cartella
  `~/Library/Logs/DiagnosticReports`;
- le ultime righe di ALL.TXT;
- una schermata di ogni finestra aperta;
- una scheda con versione, sistema, nominativo, radio, modo, frequenza e stato di Abilita TX, Caccia e Multi Answer.

Lo zip va nella cartella **Documenti › NBMODES-segnalazioni**, con data e ora nel nome.

## Crea pacchetto per l'assistenza

**Aiuto › Crea pacchetto per l'assistenza…** (a video in inglese: **«Create support package…»**; anche
`nbmodes --support-bundle`). Prepara un .zip per IC8TEM con il registro dettagliato, le impostazioni **senza password,
chiavi API, token e indirizzi e-mail**, le opzioni del registro e la descrizione del PC (versione, Windows, RAM, CPU,
schermi, schede audio, radio e porte). Dalla 1.11.0 il file si chiama sempre `NBMODES-support-AAAAMMGG-hhmmssZ.zip`.

Dalla 1.13 contiene anche i **rapporti di crash** degli ultimi 7 giorni, al massimo 5 (sul Mac anche quelli di macOS), e
su Windows la copia della memoria più recente fra quelle sotto i 4 MB (di solito è dell'ultimo crash): serve a capire in
che punto si è chiuso il programma. È l'unico file che non si può filtrare: NBMODES ci copre solo il nome della tua
cartella utente, e può contenere pezzi di quello che c'era in memoria, password comprese. Se non vuoi mandarla, togli la
spunta a **Includi la copia della memoria del crash (può contenere password)**, sotto l'elenco. Nel pacchetto che NBMODES
prepara da solo quando non risponde non c'è mai.

Dalla 1.19.0 la voce è anche **in fondo al menu ☰**, in ogni vista, e nel pacchetto c'è la **foto della finestra** di NBMODES, com'era
prima di aprire questa. Se non la vuoi mandare togli la spunta a **Includi la foto della finestra**.

1. La finestra **«Pacchetto per l'assistenza»** elenca cosa entrerà nello zip.
2. Con **Cambia cartella…** scegli dove salvarlo.
3. Premi **Crea pacchetto**.

**Non** entrano: log ADIF, registrazioni WAV, ALL.TXT, database, password e chiavi. La tua cartella utente è scritta come
`%USERPROFILE%`. Anche qui non viene inviato nulla: il file lo mandi tu.

**Quale scegliere?** «Segnala problema» per un fatto appena successo (contano gli ultimi 15 minuti e le schermate);
«Crea pacchetto per l'assistenza» per un problema di configurazione o di avvio.

## Quando NBMODES non risponde

Dalla 1.11.0 NBMODES sorveglia la propria finestra. Se resta ferma per **60 secondi** (3 minuti nei primi 3 minuti
dopo l'avvio o con una finestra di dialogo aperta, 10 minuti durante le operazioni lunghe come le Impostazioni o
l'import di un ADIF):

1. prepara da solo il pacchetto per l'assistenza e lo salva sul **Desktop** (o in Documenti) con un nome come
   `NBMODES-support-AAAAMMGG-hhmmssZ.zip`;
2. apre una finestra di Windows **«NBMODES non risponde»**: «NBMODES non risponde da … s.» e dove ha messo il pacchetto,
   da mandare a IC8TEM «con due parole su cosa stavi facendo». Se alla radio era stato chiesto di trasmettere, la
   finestra lo dice con un **ATTENZIONE**;
3. scegli **Aspetta** (di serie: gli dai altro tempo, e se NBMODES si riprende la finestra sparisce da sola) oppure
   **Chiudi** (NBMODES si chiude subito).

NBMODES non si chiude mai da solo. Se il pacchetto non si riesce a preparare, la finestra lo dice: crealo da **☰ ›
Aiuto › Crea pacchetto per l'assistenza…** quando NBMODES funziona di nuovo.

## Cosa fa NBMODES da solo quando qualcosa si ferma

Dalla 1.11.0 NBMODES si accorge di molti guasti e rimedia da solo, senza finestre che bloccano. Quello che segue è
l'elenco, con le voci dei lavori fra parentesi.

### Trasmissione e audio

- **Programma bloccato mentre trasmette** (voce 494). Se NBMODES resta bloccato per più di **15 secondi** mentre
  trasmette, toglie da solo PTT e audio e spegne **Abilita TX**: la trasmissione non riparte finché non la riaccendi tu.
- **Audio fermo** (voce 495). Se l'audio si ferma compare un avviso dopo 5 secondi e NBMODES riprova ad aprirlo.
- **Dopo lo standby** (voce 495). Quando il PC si risveglia dallo standby NBMODES spegne **Abilita TX** e riconnette radio e
  audio. Una correzione dell'ora del PC non è uno standby e non fa niente di tutto questo.
- **PC sveglio col Monitor acceso** (dalla 1.19.0, Windows). Finché **Monitor** è acceso, o si trasmette, il PC non va in standby da
  solo; lo schermo può spegnersi. A Monitor spento torna tutto come nelle impostazioni di Windows. Lo standby che chiedi tu (menu
  Start, coperchio, pulsante) funziona sempre. Su Linux e Mac decide il sistema.
- **Porta UDP già occupata** (voce 495). Se un altro programma tiene la porta UDP, compare una finestra che propone
  porte nuove oppure ne cerca altre libere.
- **Porta COM del CAT sparita** (voce 499). Se la porta della radio sparisce (per esempio il cavo USB staccato),
  NBMODES chiude il CAT e ferma la TX; quando la porta torna si ricollega da solo. La TX resta spenta finché non la
  riaccendi tu.
- **Banda cambiata dalla manopola** (voce 499). Se la radio resta su un'altra banda, Multi Answer e Caccia W&P+ si
  fermano.
- **Radio fuori da tutte le bande** (voce 511). Se la radio resta per 10 secondi su una frequenza fuori dalle bande
  radioamatoriali, per esempio 14,400 MHz, si fermano la trasmissione, Multi Answer e Caccia W&P+, con un avviso. Un
  passaggio veloce sul bordo della banda non conta. Torna su una banda e riaccendile. Nel modo FreqCal, che lavora fuori
  banda di proposito, si ferma solo la trasmissione: Multi Answer e Caccia W&P+ restano accese. Finita la
  taratura scegli una banda in NBMODES e premi **Abilita TX**.

### Decoder, file e finestre

- **Il decoder si chiude** (voce 496): riparte da solo.
- **Il decoder non riparte** (voce 929, dalla 1.19.0): NBMODES riprova dopo 5, 15 e 60 secondi, anche su Windows, e al
  primo tentativo fallito ferma la TX. Se non basta resta aperto: log e radio funzionano, ma non decodifica e non
  trasmette. Solo MSK144 continua a ricevere e a trasmettere, perché decodifica senza quel programma; se passi a un
  altro modo la TX si ferma. Premi **Riprova** nella finestra o nel riquadro rosso. Quando il decoder è ripartito un
  riquadro te lo dice, e **Abilita TX** lo riaccendi tu.
- **Decoder rimasto acceso** (voce 549, dopo la 1.12.0): se NBMODES si chiude di colpo, anche su macOS e Linux il decoder
  finisce da solo in pochi secondi. Se all'avvio dopo ce n'è ancora uno, NBMODES parte lo stesso e non chiude i programmi
  degli altri (WSJT-X, JTDX, un altro NBMODES).
- **Log ADIF bloccato** (voce 496): NBMODES scrive in un file di riserva e riprova.
- **Finestre fuori schermo** (voce 496): tornano sullo schermo.
- **Antivirus** (voce 496). Se l'antivirus mette in quarantena il decoder o una sua DLL, NBMODES non si chiude: un avviso
  dice quale file manca, come ripristinarlo (o reinstallare) e c'è **Riprova**. Finché il file manca, una scritta rossa
  fissa lo ricorda e cliccandola si riapre l'avviso. Sul Mac e su Linux l'avviso dice di installare di nuovo NBMODES.
- **Decoder WSPR guasto o mancante** (voce 928, dalla 1.19.0). NBMODES resta aperto: ferma TX e beacon, lo dice una volta sola in
  un riquadro rosso (se manca un file spiega come rimetterlo) e riprova a ogni periodo. Quando il decoder funziona di nuovo il
  riquadro lo dice; la TX la riaccendi tu con **Abilita TX**. Gli altri modi continuano.
- **Messaggi di guasto e trasmissione** (voce 651, dopo la 1.12.0). Se il decoder manca o non riesce a partire, se la scheda
  audio di trasmissione va in errore, o se la radio cade con le Impostazioni aperte, prima di aprire il messaggio NBMODES
  ferma trasmissione, Tune, Multi Answer, Caccia e aggancio. Finché il messaggio è aperto niente li riaccende, nemmeno
  JTAlert o il pedale. Se il messaggio finisce con «Ora NBMODES si chiude.», dopo l'OK NBMODES si chiude. Se la radio cade
  con le Impostazioni chiuse non si apre nessun messaggio: c'è il riquadro rosso e NBMODES si ricollega da solo.
- **Chi riaccende la trasmissione dopo un guasto** (voce 651, dopo la 1.12.0). Se la trasmissione era accesa e l'ha spenta
  un guasto (scheda audio, radio, audio di ricezione fermo, finestra bloccata) o lo standby, **Abilita TX** lo riaccendi tu.
  Fino ad allora le funzioni di attesa (Wait), il modo Hound e l'aggancio non rispondono da soli, e una risposta di JTAlert
  o di GridTracker sceglie il nominativo senza trasmettere. Lo dice il riquadro rosso **Trasmissione fermata**: «La TX resta
  spenta finché non premi Abilita TX: l'aveva fermata un guasto o lo standby». Se dopo il guasto armi l'aggancio o
  **Nominativo DX** (Wait & Call), NBMODES torna a rispondere da solo come sempre.
- **Copia di sicurezza del .ini** (voce 499): NBMODES tiene una copia dell'ultimo file delle impostazioni sano
  (`.ini.lastgood`). Se all'avvio il file è vuoto, tagliato o rovinato, rimette la copia, tiene quello rovinato con un
  nome che finisce in `.rovinato-<data>` e avvisa. Dalla 1.19.0, se è rovinata anche la copia, rimette le impostazioni
  dell'ultimo giorno con una copia buona (voce 930) e ti dice di che giorno sono. Controlla radio e audio: quello che hai
  cambiato dopo manca.
- **Ultimi 10 minuti di audio** (dalla 1.19.0, spento di serie): con **☰ › File › Tieni gli ultimi 10 minuti di audio** NBMODES
  conserva su disco l'audio appena ricevuto, circa 15 MB. **Decodifica di nuovo gli ultimi 10 minuti** lo rilegge nella cascata e
  nel decoder, per esempio dopo aver cambiato le opzioni di decodifica: spegne la TX, e alla fine torna in ascolto. Mentre rilegge non
  si riceve. **Cartella degli ultimi 10 minuti** serve per riascoltarli. Se cambi banda o modo si ricomincia da capo.
- **Impostazioni dei giorni scorsi** (voce 739, dalla 1.14): NBMODES tiene una copia delle impostazioni per ognuno degli
  ultimi 7 giorni in cui l'hai usato. Con **☰ › File › Impostazioni dei giorni scorsi…** scegli il giorno e premi **Torna a
  questo giorno…**: NBMODES si chiude, e quando lo riapri trovi radio, audio, profili e opzioni di quel giorno. Il log e
  ALL.TXT non si toccano. Quelle che avevi prima restano nello stesso elenco, così puoi tornare anche a quelle.
- **Copia completa in un file** (voce 798, dalla 1.17), per cambiare PC: **☰ › File › Copia completa in un file…** mette
  impostazioni, log e liste in un file `.zip`. Sull'altro PC installa NBMODES e scegli **Rimetti una copia completa…**: il
  programma si chiude, e quando lo riapri trovi tutto. I QSO che c'erano solo su quel PC restano nel log, e i file di prima
  vanno in una cartella `prima-della-copia-<data>`. Prima di trasmettere controlla radio, porte e scheda audio. Password,
  chiavi e token non sono nella copia: vanno rimessi. Il file contiene dati personali (nominativo, locatore, contatti, log):
  non darlo ad altri. ALL.TXT e i WAV non ci sono.

### Memoria, radio e log

- **Versione a 32 bit con poca memoria** (voce 497): libera memoria e avvisa una volta sola.
- **Modo della radio sbagliato** (voce 497): NBMODES lo rimette a posto da solo.
- **Radio in USB con DATA nelle Impostazioni** (voce 510): con Abilita TX acceso NBMODES rimette la radio in DATA, al
  massimo due volte in 10 minuti; poi ferma la trasmissione e avvisa. Se la tua radio non ha il modo DATA, scegli USB in
  **Impostazioni, Radio**. Per andare in fonia spegni prima Abilita TX.
- **ALL.TXT** (voce 497): un file al mese.
- **QSO doppio** (voce 497): si registra lo stesso, con un avviso.
- **Disco quasi pieno** (voce 494): con meno di 500 MB liberi NBMODES cancella i WAV salvati più vecchi di un giorno
  (mai quelli dell'ultimo giorno); i registri verbosi non superano 200 MB in tutto.

### Prove con --test-mode

Nelle prove (`--test-mode`) NBMODES **non scarica niente da internet**: né CALL3, LoTW, cty.dat, Hamlib, i campioni o il
calendario delle DXpedition. I locatori imparati vanno in `CALL3-in-attesa.txt` e in `CALL3.TXT` alla chiusura. Un
`CALL3.TXT` con blocchi doppi in fondo si ripulisce da solo senza perdere voci; le voci a mano, fisse e del cluster non
cambiano più con gli spot.

## Risorse (RAM e CPU)

### A cosa serve

Mostra quanta RAM e quanta CPU usa NBMODES, processo per processo. Serve soprattutto sui PC vecchi.

### Dove si trova

**Aiuto › Risorse (RAM e CPU)…**. La tabella si aggiorna ogni 2 secondi.

### Cosa si vede

| Colonna | Significato |
|---|---|
| Processo | NBMODES e i suoi decoder |
| RAM in uso, Impegnata | memoria in MB |
| RAM % del PC | quota della RAM totale del PC |
| CPU ora (1 nucleo) | percentuale di **un** nucleo negli ultimi 2 s |
| CPU % del PC | quota di **tutti** i nuclei insieme |
| CPU totale, Thread | secondi di CPU usati e numero di thread |

L'ultima riga, **Totale**, somma tutto. Dal **30 %** il valore diventa **rosso**: nella tabella basta un picco breve dei
decoder. L'avviso vero invece usa la **media degli ultimi 60 secondi**: compare nella barra di stato e nel registro (riga
`RISORSE ALLARME`) solo se il carico dura, e rientra sotto il 25 %. Ogni 5 minuti le stesse misure vanno nel registro come
righe `RISORSE`, utili per confrontare prima e dopo una modifica.

**Esempio.** Su un PC con 2 core accendi il doppio ascolto e vedi «CPU % del PC» stabile sopra il 30 % in rosso: torna a
una fonte sola.

## Aggiornamenti automatici

### Dove si trova

**☰ › Aiuto › Aggiornamenti automatici…** (solo Windows; su Linux la finestra dice soltanto chi aggiorna NBMODES, vedi «Aggiornamenti su Linux dal gestore della distribuzione»).

### Come funziona

- NBMODES controlla GitHub circa 90 secondi dopo **ogni avvio** e poi, se resta acceso, **ogni 24 ore** (fino alla
  1.12.0 solo all'avvio e al massimo una volta al giorno: l'avviso poteva arrivare il giorno dopo). Se GitHub non
  risponde non mostra finestre e riprova dopo **un'ora**. «Controlla ora» si può usare sempre.
- Guarda solo le **versioni ufficiali** pubblicate su GitHub, mai le versioni di prova.
- La versione nuova si scarica da sola e si controlla con la sua impronta **SHA-256**: se non torna, il file si scarta.
  Durante la trasmissione lo scaricamento e il controllo si fermano e riprendono a TX finita. Il pacchetto si scompatta
  **una volta sola** nella cartella dei file temporanei (`%TEMP%\NBMODES-IC8TEM-update`, circa 250 MB); le copie vecchie si
  cancellano da sole. Se la rete o il disco danno un errore, NBMODES riprova più tardi.
- Poi NBMODES chiede **«Installo ora?»** (finestra «Aggiornamento di NBMODES»). La domanda non compare mai durante la
  trasmissione né sopra un'altra finestra di dialogo, e non prende la tastiera: un Invio battuto durante un QSO non
  installa niente.
  - **Installa ora**: a stazione ferma NBMODES si chiude e si riavvia **subito** (prima aspettava due minuti con mouse e
    tastiera fermi). Se trasmetti, se **Abilita TX** è acceso o se c'è un'altra finestra aperta, un avviso dice che cosa
    fare: spegni **Abilita TX**, chiudi le finestre e premi **Installa ora** in **Aiuto › Aggiornamenti automatici…**
    Se invece lasci stare, l'aggiornamento parte da solo dopo 2 minuti con stazione, mouse e tastiera fermi, con un
    avviso un minuto prima.
    Se **MAP65** o **QMAP** sono aperti dalla cartella di NBMODES, l'aggiornamento aspetta che tu li chiuda. Poi NBMODES si riavvia con la stessa radio e
    gli stessi parametri. Prima di copiare, i file che vengono sostituiti si mettono da parte nella cartella
    `.nbm-old` dentro l'installazione: se la copia si ferma a metà (per esempio un antivirus blocca un file), si rimette
    la versione di prima e NBMODES riparte com'era. La copia di riserva si cancella da sola al primo avvio riuscito della
    versione nuova. Se sul disco non c'è abbastanza spazio, l'aggiornamento non parte e la
    barra di stato dice quanti MB servono.
  - La cartella `.nbm-old` resta **fino al primo avvio riuscito** della versione nuova: quando NBMODES è aperto da
    almeno un minuto con la finestra principale e senza messaggi di errore, la cancella da solo. Se la versione nuova non
    parte, la strada più sicura per tornare indietro è reinstallare la versione di prima dalla pagina delle release. In
    emergenza puoi anche chiudere NBMODES e copiare tutto il contenuto di `.nbm-old` nella cartella di installazione,
    sovrascrivendo: i file che esistono solo nella versione nuova restano lì, ma la versione di prima non li usa. In tutti
    e due i casi, quando NBMODES ti richiede «Installo ora?» per la stessa versione, rispondi **Più tardi** e segnala il
    problema.
  - **Più tardi**: NBMODES lo richiede al prossimo avvio, senza scaricarlo di nuovo.
  - Se dopo 4 minuti il NBMODES vecchio è ancora aperto (per esempio la chiusura è bloccata dal CAT), l'installazione
    rinuncia: non copia niente e non avvia una seconda copia. Ci riprova la volta dopo.
  - **Le tue impostazioni sono al sicuro** (dalla 1.13, quindi dal prossimo aggiornamento): NBMODES le mette da parte
    prima di aggiornare. Se al primo avvio mancano, sono rovinate o senza nominativo, le rimette da solo.

### Le opzioni

- **Controlla, scarica e verifica da solo, poi chiede prima di installare**: accesa di serie; spenta, NBMODES non
  controlla più da solo.
- **Controlla ora** fa subito un controllo; se avevi risposto «Più tardi», rifà la domanda. In basso si leggono la
  versione installata e lo stato.
- Nella finestra non ci sono più **Token GitHub** e **Versioni**: nessun utente deve creare o scrivere un token,
  NBMODES legge solo le release ufficiali, senza autenticazione. Un token scritto in passato viene tolto
  dal portachiavi al primo avvio di questa versione (riga `AGGIORNAMENTO` nel registro verboso); se ne avevi creato uno
  su github.com, revocalo da lì (Settings › Developer settings).

> **Dalla 1.9.0 o dalla 1.10.0.** Queste versioni non vedono il pacchetto di aggiornamento nuovo (`.nbmpkg2`): per
> passare alla versione successiva scarica e installa **una volta a mano** l'installatore dalla pagina delle release
> (64 bit o 32 bit, come quello che avevi). Dopo, gli aggiornamenti tornano automatici. Il cambio di nome protegge chi
> ha la versione a 32 bit, che prima avrebbe preso il pacchetto a 64 bit e non sarebbe più partita.

> **In aria.** Se fai un QSO lungo con Abilita TX acceso, l'aggiornamento aspetta: non interrompe mai una trasmissione.

## File salvati e pulizia della cartella

NBMODES può salvare l'audio dei periodi (**☰ › File › Salva**) e, per non riempire il disco, cancellare i file vecchi.
Le pulizie sono:

- **☰ › File › Salva › Conserva i WAV salvati** › 1, 3, 7, 14, 30 giorni o Per sempre (**7 giorni** di serie, scelti al
  primo avvio insieme a «Salva tutto l'audio»);
- **☰ › File › Salva › Spazio massimo per i WAV salvati** › Nessun limite, 1, 2, 5, 10, 20, 50 o 100 GB (dalla 1.19.0,
  **5 GB** di serie): oltre quello spazio si cancellano i più vecchi, anche se hai scelto «Per sempre»;
- **☰ › File › Salva › Rimuovi i file salvati dopo 30 giorni** (spenta di serie).

**Se hai già più di 5 GB**, la prima volta NBMODES non cancella niente: il riquadro rosso **WAV salvati** dice quanto occupano
e da che giorno comincia, tre giorni dopo. Per tenerli tutti scegli **Nessun limite**. Se cambi il limite o la cartella dei
salvati, l'avviso e i tre giorni ripartono.
I WAV dell'ultima ora e quelli di sola lettura non si toccano.

**Dalla 1.11.0 cancellano solo i file che il programma stesso ha salvato**, riconosciuti dal nome: `aammgg_hhmmss.wav`,
`aammgg_hhmm.wav` e `aammgg_hhmm.c2`, `aammgg_hhmmss_S.wav` (doppio ascolto) e, per i giorni e per lo spazio massimo, gli spezzoni dei ping
MSK144 (`aammgg_hhmmss_ss.ss.wav`). Ogni altro file della cartella resta dov'è. Prima «Rimuovi i file salvati dopo 30
giorni» cancellava **tutti** i file vecchi della cartella, anche quelli messi lì da te.

Il controllo parte un minuto dopo l'avvio e poi ogni ora (ogni 6 ore prima della 1.19.0); il registro dettagliato dice quanti file ha cancellato e
quanti ne ha lasciati.

> **Consiglio:** non tenere registrazioni tue nella cartella dei file salvati. Ora sono al sicuro, ma una cartella a
> parte è più facile da ritrovare.

## Collaudi e controllo della stazione

### Test di collaudo

**Strumenti › Prove e confronti › Test di collaudo** controlla cartelle scrivibili, CALL3.TXT, decoder, schede audio
(48 kHz 16 bit), radio scelta e rete (LoTW, PSK Reporter, elenco dei paesi). Parte da solo anche al primo avvio di ogni
versione nuova. Il risultato dice «Test di collaudo: N OK, N avvisi»; i dettagli sono nel registro (righe `COLLAUDO`).
Non cambia niente: legge e prova soltanto.

### Controllo della stazione

**Aiuto › Controllo della stazione…** (anche `nbmodes --check`) legge soltanto, senza cambiare impostazioni, aprire porte
o chiudere programmi. Dà righe verdi, gialle e rosse con un rimedio breve, divise in **Radio e porte**, **Schede audio**,
**Altri programmi radio**, **Orologio**, **UDP verso i programmi di log** e **Cosa è cambiato?**.

1. Quando la stazione funziona bene, premi **Usa le impostazioni di adesso come riferimento** (si salvano radio, porte,
   audio e UDP, mai le password).
2. Il giorno che qualcosa non va, apri il controllo: **Cosa è cambiato?** mostra le differenze dal riferimento.
3. **Ricontrolla** rifà le prove; **Copia il resoconto** copia il testo da mandare.

Se non hai mai premuto il pulsante, alla prima chiusura regolare NBMODES salva da solo un riferimento. Durante una
trasmissione il controllo non parte (legge porte e schede audio, e sui PC vecchi può fermare la finestra per qualche
secondo): finita la TX premi **Ricontrolla**. L'idea viene da **Shack-Doctor** di KF0OZX; il codice è scritto da zero.

### Collaudo guidato IC-7300 (HF)

**Strumenti › Collaudo guidato IC-7300 (HF)…** (in fondo al menu) è un collaudo **in aria**, passo per passo, per chi usa
un IC-7300 in HF.

- I passi: CAT via USB, lettura e scrittura della frequenza, modo USB-D, PTT via CAT, potenza RF, livello audio RX, Accorda
  a bassa potenza sul carico fittizio, ALC a zero, decodifiche FT8 su 14,074, DT delle decodifiche, QSO FT8 completo con
  Auto Seq, watchdog di TX, tasto destro su Abilita TX (aggancio), Split / Simula, frequenza dopo il cambio banda.
- Per ogni passo la finestra dice **Cosa fare** ed **Esito atteso**; tu premi **Riuscito**, **Non riuscito** o **Salta** e
  puoi scrivere una nota.
- Il collaudo **non comanda la radio e non trasmette mai**: quando un passo richiede la TX, ti dice quale pulsante premere
  nella finestra principale. Usa un carico fittizio o un'antenna accordata e bassa potenza.
- Alla fine il rapporto si salva da solo; **Salva rapporto** lo salva quando vuoi.

Esiste anche una versione a parte, **NBMODES-COLLAUDO-ARIA**, per il collaudo in aria RX/TX guidato con IC-7300 e
microHAM: si installa accanto a quella normale. Nella versione normale non c'è.

### Collaudo automatico completo

**Strumenti › Prove e confronti › Collaudo automatico completo…** gira da solo per qualche minuto, **senza radio e senza
mai trasmettere** (Abilita TX viene spento): decoder (anche contro JTDX), dati di LIVETROPOVHF, aggiornamenti, finestre
con le schermate. Alla fine prepara un rapporto e uno zip.

## Benchmark dei decoder FT8

### A cosa serve

Mostra, per ogni periodo FT8, **quale decoder** ha trovato ogni riga. Serve a capire quanto rende ogni motore sulla tua
stazione.

### Dove si trova

**Strumenti › Prove e confronti › Benchmark dei decoder FT8…**

### Cosa si vede

| Colonna | Significato |
|---|---|
| Data UTC, Ora UTC, Banda, MHz, Modo | il periodo |
| Decoder | *beta8* (decoder a un thread) o *multithread* |
| Totale | tutte le righe del periodo |
| b8 passata 1, 2, 3 e b8 totale | le tre passate del decoder FT8 di WSJT-X 3.3.0-beta8 |
| SD | il decoder SD (di MSHV) |
| BP+OSD | l'LDPC normale del multithread (di JTDX) |
| FT8S | il decoder FT8S (di JTDX), solo in QSO |
| Altre | recupero del drift, NB2, a7, a8 |

Le colonne seguono l'ordine in cui intervengono i decoder. Quelle del decoder non in uso stanno a destra con «—». In fondo
alla finestra ci sono i totali («N periodi · …»). I pulsanti: **Aggiorna**, **Apri il CSV**, **Chiudi**.

Gli stessi dati vanno nel file **NBMODES-decoder-benchmark.csv** (accanto ad ALL.TXT, si apre con Excel o LibreOffice) e
nel registro dettagliato (righe `BENCHMARK DECODER`). Le decodifiche della fase tardiva non sono contate qui: hanno le loro
righe `FASE TARDIVA`.

Nello stesso sottomenu c'è anche **Benchmark a priori**, per il filtro delle decodifiche AP (vedi «Decodifiche a priori
(AP) e filtro a priori»).

## JTDX e MSHV in parallelo

### A cosa serve

Per confrontare NBMODES con JTDX o MSHV **sullo stesso segnale**, periodo per periodo, senza toccare le loro impostazioni.

### Dove si trova

**Strumenti › Prove e confronti › JTDX in parallelo (confronto)** e **MSHV in parallelo (confronto)**. Sono voci con la
spunta.

### Come funziona

- **JTDX**: NBMODES avvia JTDX con un nome d'istanza suo e una **copia** della configurazione, con CAT spento, PTT VOX
  (nessuna porta aperta), UDP e PSK Reporter spenti. Il tuo JTDX.ini non viene mai toccato. La prima volta, se non trova
  JTDX, chiede «Dov'è jtdx.exe?».
- **MSHV**: NBMODES avvia una copia dell'MSHV installato, con CAT e PTT a None; con più MSHV sul PC chiede quale.
- Le righe dell'altro programma finiscono nel registro dettagliato, confrontate con quelle di NBMODES.
- Togliendo la spunta, o chiudendo l'altro programma, tutto torna come prima e la copia si cancella. Se lasci la spunta,
  il confronto riparte al prossimo avvio.

> **PC vecchi.** Due programmi che decodificano insieme vogliono il doppio della CPU. Fai il confronto per poco tempo, non
> durante un QSO importante.

# Problemi frequenti

Questo capitolo raccoglie i problemi che capitano più spesso, presi dai registri mandati dai tester. Per ognuno trovi cosa si vede sullo schermo, cosa controllare e come rimediare. Se il tuo caso non c'è, vai in fondo: «Il programma si chiude o si blocca» spiega come preparare il materiale da mandare a IC8TEM.

## Prima di tutto: dove guardare

NBMODES non apre quasi mai finestre che bloccano il lavoro. Quando qualcosa non va lo dice in tre posti:

1. **Il riquadro rosso** sopra Attività di banda: l'ora, un titolo in grassetto (per esempio «Nessun audio in ricezione» o «Errore di controllo rig») e una o due frasi su cosa controllare. A volte ha dei collegamenti, come «Impostazioni» o «Cerca impostazioni CAT...». Resta finché non premi «chiudi»; quelli dell'audio e del CAT spariscono da soli quando il problema è risolto.
2. **La scheda Stato** nella colonna di destra: righe Radio, TX, Attività, Rete e Audio (più Potenza, Ultimo TX e Doppler quando ci sono i dati). Nella riga Radio si vedono anche i tentativi automatici di ricollegamento e quanto manca al prossimo.
3. **Il registro dettagliato** (`NBMODES-verbose.log`, orari in UTC): si apre con **File › Log verboso › Apri la cartella del log verboso**. È la prima cosa da mandare quando chiedi aiuto.

> **La barra di stato.** La barra di stato di WSJT-X, in fondo alla finestra, si vede solo nella **Vista JTDX**: nelle altre viste è nascosta. I messaggi brevi che finiscono lì (per esempio «Audio perso…») in quelle viste non si vedono: guarda il riquadro rosso, la scheda Stato e il registro dettagliato.

C'è poi un controllo che fa tutto da solo: **Aiuto › Controllo della stazione…** (in fondo al menu).

1. Apri **Aiuto › Controllo della stazione…**.
2. La finestra mostra cinque gruppi: **Radio e porte**, **Schede audio**, **Altri programmi radio**, **Orologio**, **UDP verso i programmi di log**, più **Cosa è cambiato?**.
3. Ogni riga è verde, gialla o rossa; quelle gialle e rosse hanno accanto il rimedio in poche parole. In basso c'è il riepilogo, per esempio «12 verdi, 1 gialli, 0 rossi».
4. **Ricontrolla** rifà la prova (per esempio dopo aver chiuso un altro programma); **Copia il resoconto** copia tutto il testo da incollare in un messaggio.

Il controllo legge soltanto: non cambia impostazioni, non apre porte e non chiude programmi. **Cosa è cambiato?** confronta radio, porte, audio e UDP di adesso con quelli di una sessione andata bene (salvati alla prima chiusura regolare, o col pulsante **Usa le impostazioni di adesso come riferimento**). È utile quando «ieri andava e oggi no»: per esempio ti dice che la porta CAT è passata da COM3 a COM5 dopo aver cambiato presa USB. Le password non vengono mai lette né salvate.

> Lo stesso controllo si avvia senza aprire il programma: `nbmodes.exe --check` (con `--rig-name=nome` per un'altra istanza). Con `nbmodes.exe --view-cfg` vedi invece dove stanno impostazioni, log, rapporti di crash e CALL3.TXT.

## Tabella rapida

| Cosa succede | Dove guardare | Paragrafo |
|---|---|---|
| Nessuna decodifica, cascata vuota o nera | scheda Stato, riga Audio; riquadro «Nessun audio in ricezione» o «Audio di ricezione muto» | Audio assente |
| Ricezione che si abbassa da sola, anche con altri programmi | scheda Stato, riga Audio | Ricezione che si abbassa da sola |
| Poche decodifiche, DT tutti spostati | scritta «NTP» rossa in basso a destra; avviso «⚠ Orologio avanti/indietro…» | Orologio fuori tempo |
| «Errore di controllo rig», frequenza che non cambia | riquadro rosso, scheda Stato, riga Radio | La radio non risponde (CAT) |
| «CAT: risposte mancanti» in trasmissione | riquadro rosso | Più programmi sulla stessa radio |
| «Banda non accettata dalla radio» | finestrella d'avviso | Banda non accettata |
| La TX esce sulla frequenza sbagliata in split | registro, righe `FAKE IT` | Split e frequenza di TX |
| Decodifiche in ritardo, periodi persi, «Audio perso» | registro dettagliato, Aiuto › Risorse | PC lento |
| Abilita TX acceso ma non si trasmette | riquadro rosso, registro dettagliato, casella «Watchdog TX» | La TX non parte o si ferma da sola |
| Righe con «?», «⚠», «(L)» o che arrivano dopo | colonna delle annotazioni | Righe strane o in ritardo |
| Pulsanti tagliati, finestra più grande dello schermo | Vista › Disposizione finestra | Finestra che non entra nello schermo |
| Club Log fermo, log esterno che non riceve | finestrella «Caricamento del log», registro | Log e servizi in rete |
| Il programma si chiude o resta fermo | Aiuto › Segnala problema… | Il programma si chiude o si blocca |

## Audio assente: nessuna decodifica

**Cosa si vede.** Dopo 5 secondi di ricezione senza audio compare il riquadro rosso **«Nessun audio in ricezione»**, per esempio: «Da 6 s non arriva audio (sorgente: scheda audio «USB Audio CODEC»). Controlla in Impostazioni › Audio l'ingresso e che la radio o il cavo virtuale stiano inviando audio.» Se la sorgente è una scheda audio normale, sotto c'è anche «NBMODES riavvia da solo la scheda audio ogni 5 s.» (mai mentre trasmetti). La TX si ferma e **Abilita TX** si spegne: quando l'audio torna lo riaccendi tu.

**Audio muto.** A volte la scheda funziona e manda dati, ma dentro non c'è nessun suono: la radio è spenta o ha lo squelch chiuso, il cavo è staccato, il canale virtuale è quello sbagliato o vuoto, l'ingresso è silenziato in Windows, oppure Vol RX o AGC sono al minimo. Succede anche se Windows 10 o 11 non lascia usare il microfono ai programmi (Impostazioni di Windows, *Privacy › Microfono*: le app desktop devono poterlo usare). In questo caso compare il riquadro **«Audio di ricezione muto»**, con la sorgente e da quanti secondi dura. Arriva dopo un periodo intero di ascolto senza suoni, mai prima di 20 s (65 s con i periodi da un minuto); il tempo in cui trasmetti, o in cui la radio trasmette per un altro programma, non conta. La TX non viene fermata. Se nel riquadro c'è già un errore più importante, per esempio quello del CAT, l'avviso aspetta: compare quando quello si risolve o lo chiudi, se l'audio è ancora muto. Intanto il suo titolo si legge fermando il mouse sul riquadro. Quando il suono torna l'avviso sparisce da solo; se lo chiudi tu, non ricompare fino al silenzio seguente. Il caso è venuto dal registro di IK0NHT.

**Cosa controllare, in ordine:**

1. **Monitor** deve essere acceso (pulsante verde). Senza Monitor non si riceve.
2. **Impostazioni › Audio**: l'ingresso giusto. Con un cavo USB della radio il nome è spesso «USB Audio CODEC»; dopo aver cambiato presa USB Windows può dargli un altro numero.
3. **La spia del livello** nella scheda Stato, riga Audio. Mostra un pallino colorato, i dB e un consiglio:

   | Livello medio | Consiglio a video |
   |---|---|
   | 0 dB, nessun suono | «muto: radio spenta, ingresso sbagliato o silenziato?» |
   | sotto 10 dB | «troppo basso: alza il livello del ricevitore o della scheda audio» |
   | 10-20 dB | «basso: un po' più di livello aiuterebbe» |
   | 20-45 dB | «OK» |
   | 45-65 dB | «alto: abbassalo un poco» |
   | oltre 65 dB (o picchi a fondo scala) | «troppo alto: saturazione, abbassa il livello» |

   Se l'ingresso arriva a fondo scala compare anche l'avviso «Ingresso della scheda audio saturo (… campioni a fondo scala): abbassa il livello USB/AF della radio o il livello di registrazione di Windows».
4. **Windows**: nelle impostazioni audio di Windows il microfono della radio non deve essere disattivato né «in uso esclusivo» da un altro programma.

**Con un SDR o col TCI.** Se usi l'audio TCI della radio (Impostazioni › Audio, «Audio RX via TCI») e accendi anche «Ricevi dall'SDR al posto della scheda audio» in **File › Sorgente SDR in ricezione…**, la seconda scelta non ha effetto. Il riquadro rosso «Sorgente SDR in ricezione» lo dice e propone tre strade: «Attiva doppio ascolto», **Strumenti › Ascolto a banda larga HF (SDR)…**, oppure togliere la spunta a «Audio RX via TCI». Il caso è venuto da un tester con SunSDR via TCI, che non capiva da quale fonte stesse ricevendo davvero.

**Audio perso.** Se a un periodo FT8/FT4 mancano pochi blocchi audio (persi dalla scheda, dall'USB o perché il PC era impegnato) la decodifica parte lo stesso: nel registro dettagliato trovi la riga «Decodifica con … blocchi audio (… mancanti riempiti di silenzio…)» e, nella Vista JTDX, la barra di stato scrive «Audio perso: periodo decodificato lo stesso con … blocchi audio su …». Se l'audio del periodo arriva troppo tardi il periodo salta: nel registro c'è la riga «Periodo perso: …» e il messaggio a video indica le cause: «scheda audio o USB, PC troppo carico, oppure cambio di modo/periodo». Se succede spesso, leggi «PC lento» più sotto.

> **Errore comune.** Abbassare il volume delle cuffie della radio invece del livello USB: su molte radio sono due regolazioni diverse. Il livello che conta per NBMODES è quello dell'uscita USB/DATA (o ACC).

## Ricezione che si abbassa da sola

**Cosa si vede.** Il livello nella scheda Stato, riga Audio, scende dopo qualche minuto o qualche ora (per esempio da «OK» a «basso») senza che tu abbia toccato niente. Se succede anche con un altro programma (MSHV, JTDX, WSJT-X) sullo stesso PC, la causa è Windows o la scheda audio, non NBMODES. Il caso è venuto da IK5AEQ, che lo vedeva sia con NBMODES sia con MSHV.

**Cosa controllare, in ordine:**

1. **Livello di registrazione fisso.** Pannello di controllo › Audio › scheda **Registrazione** › la scheda della radio (spesso «USB Audio CODEC») › **Proprietà** › **Livelli**: un valore fisso (per esempio 50) e l'«Amplificazione microfono», se c'è, a 0 dB.
2. **Miglioramenti spenti.** Nella stessa finestra, scheda **Miglioramenti** (o **Avanzate**): spegni tutti gli effetti (soppressione del rumore, controllo automatico del guadagno) e togli la spunta a «Consenti alle applicazioni di assumere il controllo esclusivo del dispositivo». Un altro programma (Teams, Skype, Zoom, il browser) non deve poter cambiare il livello da solo.
3. **Risparmio energetico USB spento.** Gestione dispositivi › **Controller USB (Universal Serial Bus)** › ogni «Hub USB radice» › **Risparmio energia**: togli la spunta a «Consenti al computer di spegnere il dispositivo per risparmiare energia». Poi Opzioni risparmio energia › Modifica impostazioni combinazione › Impostazioni avanzate › **Impostazioni USB** › «Sospensione selettiva USB»: **Disattivata**.

Su due PC diversi (per esempio un portatile e un mini PC) le stesse regolazioni possono dare risultati diversi: vanno fatte su ciascuno. Dopo le modifiche, scollega e ricollega il cavo USB della radio, oppure riavvia il PC.

## Orologio fuori tempo

FT8 e FT4 vogliono l'orologio del PC giusto entro mezzo secondo. Con l'orologio sbagliato le decodifiche calano, i DT sono tutti spostati dalla stessa parte e i corrispondenti non ti rispondono.

**Cosa si vede:**

- nella vista normale, in basso a destra, la scritta **«NTP +0.12 s»** mostra lo scarto dal server NTP (di serie `pool.ntp.org`, si cambia col tasto destro sulla scritta) e diventa rossa quando lo scarto, tolta la correzione in uso, supera 0,5 s; l'orologio UTC grande della scheda del QSO mostra solo l'ora;
- sotto la testata di Attività di banda compare l'avviso rosso **«⚠ Orologio avanti 1.20 s (NTP)»** o **«⚠ Orologio indietro … s (DT medio)»**. Tra parentesi c'è la fonte della misura: il server NTP oppure il DT medio delle tue decodifiche FT8/FT4.

**Come rimediare, passo per passo:**

1. Premi **Correggi … s** nell'avviso. NBMODES sposta i propri periodi (ricezione, trasmissione, ora delle decodifiche) della correzione proposta, fino a ±3 s. L'orologio di Windows non viene toccato.
2. Al posto dell'avviso resta la scritta «⏱ corretto … s» col pulsante **Togli**, che rimette l'orologio del PC com'è.
3. Se non vuoi vedere l'avviso adesso, premi **✕**: si nasconde finché la misura non cambia.
4. Col tasto destro sull'avviso scegli **Correggi da solo**: la correzione si applica appena l'orologio sbaglia di più di 0,5 s.

La correzione non si salva: a ogni avvio si riparte dall'orologio del PC. La cura vera è tenere Windows sincronizzato, per esempio con Meinberg NTP o con un programma simile.

**Esempio.** IZ7NLJ accende la stazione in portatile senza rete: l'orologio del PC è indietro di 2 s, NTP non risponde, ma dopo tre periodi con decodifiche l'avviso dice «⚠ Orologio indietro 2.00 s (DT medio)». Un clic su Correggi e i QSO ripartono.

> **PC vecchi.** Su Windows 7 il servizio orario di serie si sincronizza di rado, e fra una sincronizzazione e l'altra l'orologio può uscire dal mezzo secondo. Un programma NTP che sincronizza spesso è la soluzione più semplice.

## La radio non risponde (CAT)

**Cosa si vede.** Il riquadro rosso **«Errore di controllo rig»** con la causa. Se la radio non risponde proprio (tempo scaduto) c'è anche la domanda: «La radio non risponde: è accesa? Il cavo e la porta sono giusti? Un altro programma (Ham Radio Deluxe, Log4OM, N1MM...) sta usando la porta della radio?». Sotto: «NBMODES si ricollega da solo ogni 5 s; la trasmissione resta spenta finché non la riabiliti. Dopo il primo minuto riprova ogni 30 s.» Nel riquadro ci sono i collegamenti **Impostazioni** (apre la scheda Radio) e **Cerca impostazioni CAT...**.

**Cosa fare:**

1. Controlla che la radio sia accesa e che il cavo sia nella presa giusta.
2. Chiudi gli altri programmi che usano la stessa porta COM (programmi di log, Ham Radio Deluxe, un altro WSJT-X o JTDX). Una porta seriale la può aprire un programma solo.
3. Se non sai porta e velocità, usa **Cerca impostazioni CAT...** (anche in Impostazioni › Radio): prova da sola porta, velocità, handshake e RTS, e non trasmette mai.
4. Quando la radio torna, NBMODES si ricollega da solo e il riquadro sparisce. **Abilita TX** resta spento: riaccendilo tu, così non parte una trasmissione a sorpresa.

### Più programmi sulla stessa radio

Se il programma di log deve leggere la frequenza mentre NBMODES comanda la radio, non usare un ripartitore di porte: accendi **Strumenti › Server per altri programmi › Server rigctld per altri programmi (127.0.0.1:4532)** e nel programma di log scegli la radio Hamlib «NET rigctl» (modello 2) su quell'indirizzo. Il log legge e cambia la frequenza di NBMODES senza aprire la porta CAT; il PTT resta a NBMODES.

Con un ripartitore, in trasmissione può comparire **«CAT: risposte mancanti»**: la radio non risponde alle letture di potenza e ROS, e il testo dice quante risposte destinate a un altro programma sono arrivate sulla stessa porta. Frequenza e PTT continuano a funzionare, ma la soluzione è il server rigctld. Se l'avviso non parla di un altro programma, controlla il cavo CAT e le impostazioni CAT della radio.

### La radio si sposta da sola (dalla 1.17.0)

NBMODES controlla che la radio stia sulla frequenza che le ha chiesto. Se la radio si sposta senza che né tu né NBMODES lo abbiate chiesto, compare la finestra **«La radio si è spostata da sola»**, con la frequenza di prima e quella di dopo. La manopola resta tua: girarla non fa scattare l'avviso.

**Quando scatta:**

- il driver dell'SDR ha portato la radio sulla frequenza dell'SDR: basta una volta;
- la radio scappa per tre volte, con lo stesso salto, subito dopo un comando di NBMODES;
- la radio rimbalza più volte da una banda all'altra in pochi secondi.

**Cosa fa NBMODES:** ferma la trasmissione, la Caccia e gli altri automatismi. Se la colpa è del driver dell'SDR, smette di spostare l'SDR (anche ai prossimi avvii, con quel driver) e, quando può, riporta la radio sulla frequenza giusta. Poi salva il pacchetto per l'assistenza e scrive dove si trova.

**I pulsanti:**

- **Segnala…** apre un'e-mail già scritta per IC8TEM: allega il pacchetto e spediscila tu. NBMODES non manda niente da solo.
- **Torna a … MHz** riporta la radio dov'era.
- **Non fermarmi più** spegne questo controllo fino alla chiusura di NBMODES. Usalo se è un altro tuo programma a spostare la radio. Non c'è quando la colpa è del driver dell'SDR.

**Cosa controllare:** se un altro programma comanda la radio, chiudilo o collegalo al server rigctld. Se la sposta il driver dell'SDR, spegni il **Doppio ascolto SDR + radio**.

> Se il driver ha già spostato la radio prima che NBMODES ne legga la frequenza la prima volta, l'avviso arriva solo allo spostamento dopo.

### La radio è rimasta in un modo sbagliato (dalla 1.18.0)

Se un altro programma ha lasciato la radio in LSB, USB o CW, fai clic sul modo in uso, per esempio **FT8**: NBMODES la riporta una volta
nel modo scelto in *Impostazioni › Radio › Modo* (voce 842, IK0NHT). Non la forza di continuo: se poi passi in SSB o CW per un
po', ci resta. Non lo fa mai in trasmissione, né con **Modo** su **Nessuno**. Vale per i modi digitali e WSPR.

### Banda non accettata dalla radio

Se scegli una banda che la radio non ha (per esempio i 144 MHz su un apparato solo HF) compare la finestrella **«Banda non accettata dalla radio»**, che non blocca il resto. Dice quale frequenza è stata rifiutata e offre: **Torna a … MHz** (l'ultima frequenza accettata), **Riprova … MHz**, **Impostazioni radio** e **Chiudi**. Puoi anche cambiare subito banda: il controllo della radio riparte da solo con la nuova frequenza. Se usi un transverter, metti l'offset in **Impostazioni › Frequenze** (vedi «Impostazioni»).

### Split e frequenza di TX

Due casi veri, corretti nella 1.10.0:

- **«Simula» (Fake It) e radio rimasta sulla frequenza di TX.** Con Impostazioni › Radio › Operazione in Split › **«Simula»**, a volte (rientro di RF, pacchetti CAT persi) la radio restava sulla frequenza di trasmissione dopo la TX. Ora NBMODES se ne accorge e rimanda la frequenza di ricezione, mai a una radio ancora in trasmissione. Nel registro trovi le righe `FAKE IT: …`.
- **IC-9700 con Split «Nessuno».** Il VFO B letto all'apertura diventava la frequenza di TX: il CQ partiva su 144,277 invece che su 144,360. Il difetto c'era già in WSJT-X 3.3.0-beta8. Ora la frequenza del VFO B non si usa senza split e, al PTT, uno split rimasto acceso sulla radio si spegne.

Se la radio non conferma una frequenza mandata via CAT (succedeva con lo split «Rig», per un pacchetto perso o per il rientro di RF), in ricezione NBMODES rimanda lo stesso comando prima di dare errore; in trasmissione dà errore come prima e spegne il PTT.

## PC lento: decodifiche in ritardo, periodi persi

Sui PC vecchi (Windows 7, 4 GB di RAM, 2 core) i sintomi tipici sono: decodifiche che arrivano a periodo già iniziato, risposte che partono un periodo dopo, avvisi «Audio perso» e cascata che scatta.

**Cosa fa NBMODES da solo.** Con **Decodifica › Potenza del PC › Adatta il decoder alla potenza del PC** acceso, se la decodifica non sta nel tempo il programma la alleggerisce a gradini: prima riduce i candidati FT8 (60 %, 40 %, 25 %) perdendo pochissime righe, poi, solo se serve ancora, abbassa sensibilità e cicli. Nel registro le righe `NBM decode load level` dicono a che gradino sei. Anche la fase tardiva si spegne da sola quando il PC è al limite e torna quando c'è tempo.

**Cosa puoi fare tu:**

1. Lascia **Decodifica › Potenza del PC › Riduzione dei candidati FT8 (CL) › Automatica (solo quando il PC è al limite)**. Su un PC molto lento puoi fissare 40 % (sulle prove: 13 % di tempo in meno per lo 0,2 % di righe in meno).
2. Il **Motore sensibile** dell'FT4 non va né acceso né spento: dalla 1.19 riprova solo i 4 segnali migliori rimasti senza lettura e pesa pochissimo.
3. Lascia accesa **Vista › Testo con FreeType (meno CPU, dal prossimo avvio)** (solo Windows, accesa di serie): disegna i caratteri con molta meno CPU.
4. Chiudi le finestre che non usi (cluster, chat, mappe, ascolto a banda larga) e gli altri programmi pesanti, come il browser con molte schede.
5. Con una radio TCI prova **Impostazioni › Radio › «Audio a 12 kHz»**: l'SDR manda un quarto dei dati.
6. Apri **Aiuto › Adattamento a questo computer...**: mostra processore, memoria e scheda grafica trovati e cosa NBMODES ha scelto di conseguenza (versione del decoder, numero di thread, cascata con GPU o CPU). Se la RAM libera scende sotto 500 MB il programma fa da solo un passo indietro: prima la cascata torna alla CPU, poi il decoder FT8 passa a un solo thread, infine si mette in pausa G7VRD.
7. Guarda **Aiuto › Risorse (RAM e CPU)…**: RAM e CPU di ogni processo in percentuale del PC. Se NBMODES e i suoi decoder superano il 30 % della RAM o della CPU del PC in media per un minuto, nel registro compare la riga `RISORSE ALLARME` (nella Vista JTDX anche un avviso nella barra di stato).

## La TX non parte o si ferma da sola

Controlla queste cause, dalla più frequente:

| Causa | Cosa si vede | Rimedio |
|---|---|---|
| **Troppo tardi nel periodo** | Abilita TX acceso, ma si trasmette solo al periodo dopo | normale: una partenza automatica in FT8 oltre 4,5 s (in FT4 sempre oltre 1,8 s) non si decodificherebbe più, quindi si aspetta il prossimo periodo di TX. In FT8 il tuo clic invece parte subito |
| **Watchdog scaduto** | TX ferma, riga `WATCHDOG: TX fermata dopo …` nel registro (nella Vista JTDX anche «Watchdog contro TX incontrollata» nella barra di stato) | dopo i minuti impostati senza un tuo intervento la TX si ferma: i minuti sono nella casella **«Watchdog TX»** della finestra principale (lo stesso valore di Impostazioni › Generale, «Tx watchdog:»); riaccendi Abilita TX |
| **Il DX non si sente più** | TX ferma dopo qualche chiamata | è **«Ferma la TX se il DX non è decodificato per:»** (Impostazioni › Generale). Con **«poi attendi il DX e richiamalo appena è decodificato»** la TX invece resta in attesa e riparte da sola |
| **ROS alta** | TX fermata, avviso sul ROS | dopo uno stop per ROS (Strumenti › Potenza TX e ROS › Ferma la TX oltre il ROS) niente la riaccende da solo, nemmeno un clic in un programma esterno collegato via UDP: serve **Abilita TX** premuto da te |
| **Dopo un errore del CAT** | radio ricollegata, TX spenta | riaccendi Abilita TX (vedi sopra) |
| **Crossband o QO-100** | riquadro «Crossband: trasmissione rifiutata» | il testo dice cosa manca: per esempio «Operazione in Split» spenta con una coppia crossband, oppure «Split libero» con una radio via CAT invece di Rig «None» |
| **Blocco fra istanze** | riga `TX BLOCCATA DA ISTANZA` nel registro (nella Vista JTDX anche la barra di stato) | con **Strumenti › Blocco della TX fra istanze…** acceso, un altro NBMODES dello stesso gruppo sta trasmettendo: la TX parte appena l'altro finisce |
| **JTTY** | pulsante grigio col lucchetto | modo non ancora collaudato in aria, spento di serie: al clic scegli «Abilita comunque (sperimentale)», oppure Impostazioni › Generale › «Modi non ancora collaudati in aria» |

> **Errore comune.** Pensare che la TX sia «bloccata» quando è solo in attesa dell'aggancio: col tasto destro su **Abilita TX** (cornice arancione) NBMODES aspetta che il DX venga decodificato e solo allora chiama. Il **Manuale Wait and Pounce** spiega bene la differenza.

**Profili.** Anche il cambio di sottoprofilo può essere rifiutato, con una finestrella «Profili» che dice perché: «Ferma la trasmissione prima di cambiare profilo», «Spegni Abilita TX e Tune prima di cambiare profilo», «C'è un QSO in corso: chiudilo o svuota il nominativo DX prima di cambiare profilo», «Chiudi la finestra Log QSO prima di cambiare profilo», «Registra il QSO finito prima di cambiare profilo». Un profilo completo (radio, audio e impostazioni) aspetta anche l'accordatore, la Multi Answer, la Caccia W&P+, l'Aggancio e un'importazione di QSO.

## Righe strane o in ritardo

- **Righe AP che compaiono dopo.** È il filtro a priori: le decodifiche AP più deboli della soglia (di serie −22 dB) restano in ALL.TXT finché una conferma (PSK Reporter o lo stesso messaggio ripetuto) non le fa vedere con **[PSK]** o **[BIS]**. Per vedere subito quelle nuove accendi **Bypass**: escono in grigio con **[BYP]**. Quelle già trattenute si mostrano dalla finestra Benchmark a priori. Le righe per te della stazione del QSO in corso escono sempre subito. Soglia e statistiche in **Strumenti › Prove e confronti › Benchmark a priori**.
- **Righe con «(L)».** Vengono dalla fase tardiva, che rilegge l'audio durante il periodo dopo. Si cliccano come le altre.
- **Righe con «?» in grigio.** In FT8/FT4 vengono dal Motore sensibile (FT4) e dalla fase tardiva: sono segnali che gli altri decoder non hanno letto. Un RR73, RRR o 73 col solo «?» chiude il QSO soltanto se è della stazione che stai lavorando e diretto a te. Se fai doppio clic tu su una riga con «?», NBMODES la tratta come una riga sicura; le scelte automatiche la ignorano. Nei modi meteor scatter come FSK441 le righe incerte escono grigie con «?» o «⚠» e non comandano l'auto-sequenza. Controllale prima di rispondere.
- **Righe con «(L)» e «?» (dalla 1.19.0).** La fase tardiva ha letto un nominativo che non è negli elenchi e che non hai sentito nell'ultima ora. Prima la riga si buttava; ora si vede in grigio se il messaggio è di quelli di tutti i giorni, il paese esiste e il locatore sta in quel paese. Può essere una stazione nuova o una decodifica falsa: aspetta di rivederla prima di chiamare. Non fa partire risposte automatiche e non va a PSK Reporter.
- **Quanto è sicura una riga (dalla 1.19.0).** Ferma il mouse su una riga FT8 o FT4: il fumetto dice **sicura** (letta per intero dal decoder principale), **buona** (letta dalla fase tardiva, «(L)», o con l'aiuto di quello che già si sapeva, «a1», «a2»…) o **al limite** («?» o «⚠»: controlla prima di rispondere).
- **I dB dell'FT8 (dalla 1.19.0).** Il decoder multithread mostra gli stessi dB di WSJT-X, entro circa 1 dB fino a +15 e 2 dB sopra. Prima i segnali forti uscivano molto più bassi (un +20 si leggeva intorno allo zero) e i deboli più alti: i rapporti che mandi cambiano di conseguenza.
- **Righe con «⚠».** Col mouse sopra, il fumetto spiega: in FT8/FT4 il controllo delle decodifiche false giudica la riga probabilmente falsa; nei modi meteor scatter a testo una riga con meno di due nominativi spesso è rumore. La riga viene solo segnata, mai tolta.

## Finestra che non entra nello schermo

1. Scegli **Vista › Disposizione finestra › Automatica**: NBMODES sceglie la disposizione in base a larghezza e altezza della finestra. Se invece ne scegli una a mano e non entra, NBMODES usa la più vicina che entra.
2. Sotto 1600×900, in **Impostazioni › Generale**, riquadro Grafica, imposta **«Schermo (dal prossimo avvio):»** su **«Schermo piccolo (es. 1440x900, 1366x768)»**: pulsanti e campi più sottili, carattere MS Shell Dlg 2 a 10 punti. Con «Automatico (piccolo sotto 1600x900)» decide il programma. Vale dal prossimo avvio.
3. Per guadagnare spazio prova la **Vista compatta** (Ctrl+Maiusc+P) o **Vista › Disposizione finestra › Schede Stato e Opzioni ascolto in una finestra separata**.

Nella 1.10.0 la vista normale si stringe da sola fino a circa 600 px di scheda dei comandi, e a 1024×768 non si taglia nulla, anche in tedesco.

## Log e servizi in rete

- **Club Log si ferma.** Se Club Log rifiuta i QSO (errore HTTP 403) l'invio si ferma e non riprova da solo, per non farsi bloccare. Si apre la finestrella **«Caricamento del log»** (non blocca il resto): «Invio automatico a Club Log fermato: Club Log ha rifiutato i QSO di …: controlla che il nominativo sia nel tuo account o le credenziali…». Succede spesso con un nominativo /P o di un club che non è nel tuo account Club Log. Sistema l'account o le credenziali, poi spegni e riaccendi **File › Log › Caricamento del log (QRZ, Club Log) › Carica ogni QSO su Club Log**: la coda riparte (riparte anche al prossimo avvio). I QSO restano in coda, non si perdono.
- **QSO rifiutato uno per uno.** Va da parte nel file `uploads-rifiutati.adi` e la coda prosegue. Se i rifiuti di fila sono troppi, l'invio si ferma e chiede di controllare nominativo e impostazioni.
- **Il programma di log non riceve i QSO via UDP.** Alcuni log (per esempio EasyLog) accettano solo il nome «WSJT-X»: accendi **Impostazioni › Segnalazione › «Presentati come WSJT-X sulla UDP»**.

## Windows 7 e PC vecchi

- **L'installatore avvisa che manca la Universal C Runtime.** Su Windows 7 SP1 o 8.1 installa l'aggiornamento KB2999226 da Windows Update, oppure il «Visual C++ Redistributable 2015-2022 x64» di Microsoft, poi rilancia l'installazione. Senza, NBMODES non parte. Su Windows a 32 bit usa l'installatore a 32 bit.
- **Lo zip di «Segnala problema» non si crea.** Lo zip si fa con PowerShell, che su Windows 7 spesso è troppo vecchio: il messaggio finale allora indica la cartella con i file. Manda la cartella compressa a mano, oppure usa **Crea pacchetto per l'assistenza…**, che fa lo zip da solo anche su Windows 7.

## Voci di menu in inglese

Le voci di menu e le finestre nuove della 1.11.0 (per esempio **Automatismi**, **DXpedition (Fox/Hound)**, i fumetti dei
menu) sono tradotte in italiano; nelle altre lingue escono in inglese finché non si fa il giro delle traduzioni. La
posizione nel menu ☰ è la stessa: cercale con l'aiuto di questo manuale o passa un momento all'inglese con
`nbmodes.exe --language en`.


## Il programma si chiude o si blocca

1. **Decoder fermo** (il pulsante «Decodifica» resta acceso e non arrivano più righe): premi **Alt+Z**, che fa ripartire il decoder bloccato.
2. **Il programma si chiude o si blocca**: alla riapertura usa **Aiuto › Segnala problema…** (oppure, nella vista normale, il pulsante **⚑ Segnala problema** nella fascia in basso). Scrivi due righe su cosa è successo; lo zip contiene il registro dettagliato degli ultimi 15 minuti, le ultime righe di ALL.TXT, una schermata di ogni finestra aperta e una scheda con versione, Windows, radio e modo. Viene salvato in Documenti, cartella `NBMODES-segnalazioni`. Non viene inviato niente da solo: lo mandi tu.
3. **Per un problema che dura da giorni** usa **Aiuto › Crea pacchetto per l'assistenza…** (a video «Create support package…»). Prima ti mostra cosa conterrà: registro dettagliato (quello attuale e quelli degli ultimi due giorni), impostazioni senza password, chiavi, token ed e-mail, i rapporti di crash degli ultimi 7 giorni e una descrizione del PC. Non contiene log ADIF, WAV né ALL.TXT. Lo zip va sul Desktop (puoi cambiare cartella). Si crea anche senza aprire il programma: `nbmodes.exe --support-bundle`.
4. I rapporti dei crash si trovano con **File › Log › Apri la cartella dei rapporti di crash** (a video «Open the crash reports folder»).
5. **«Il decodificatore della sessione precedente è ancora in funzione»** all'avvio: NBMODES si è chiuso di colpo più volte e i decoder di prima non sono ancora usciti. Aspetta un minuto e riaprilo; se succede ancora, riavvia il computer.

> **Quando scrivi a IC8TEM**, indica l'ora UTC in cui è successo il problema: il registro dettagliato è in UTC e così si trova subito il punto giusto.

# Scorciatoie utili

Le scorciatoie fanno risparmiare tempo soprattutto durante un pile-up. L'elenco completo di WSJT-X è in **Aiuto › Scorciatoie da tastiera** (tasto **F3**); i comandi del mouse sono in **Aiuto › Comandi speciali mouse** (tasto **F5**).

## Tasti funzione

| Tasto | Cosa fa |
|---|---|
| F1 | Questo manuale, nella finestra con la ricerca. La guida di WSJT-X è in **☰ › Aiuto** |
| Maiusc+F1 | Avviso sul copyright |
| F2 | Impostazioni (se sei a fine periodo, si aprono all'inizio del periodo dopo) |
| F3 | Scorciatoie da tastiera |
| F4 | Pulisci DX: svuota Nominativo DX, Locatore DX, i rapporti e i messaggi Tx1-Tx4 |
| F5 | Comandi speciali mouse |
| F6 / Maiusc+F6 | Apre il file WAV successivo / decodifica tutti i file rimasti nella cartella |

**Tasti F1-F6 alternativi.** Con **Impostazioni › Generale › «Tasti F1-F6 alternativi»** i tasti cambiano funzione: F1 accende Abilita TX e trasmette Tx6 (il CQ), F2…F5 trasmettono Tx2…Tx5, F6 cambia la scelta della tendina «CQ:». È comodo per chi viene da altri programmi e lavora solo da tastiera.

## Trasmissione e QSO

| Tasto | Cosa fa |
|---|---|
| Esc | Ferma la TX, interrompe il QSO e svuota la prossima chiamata |
| Alt+H | Arresta Tx. Dalla versione dopo la 1.12.0 vale sempre: in ogni lingua, vista e finestra di NBMODES, anche mentre scrivi in un campo (prima in inglese, tedesco, spagnolo e altre lingue apriva un menu, e con il cursore in un campo ci scriveva una «h»). Fanno eccezione le finestre di Windows per scegliere un file o una cartella, e una finestra che blocca il programma e usa la H per sé, come Impostazioni › Radio (scelta «Hardware») |
| Alt+1 … Alt+6 | Passa subito al messaggio Tx1…Tx6 |
| Ctrl+1 … Ctrl+6 | Sceglie il messaggio Tx1…Tx6 per la prossima trasmissione |
| Alt+G | Genera i messaggi standard |
| Alt+R / Ctrl+R | Tx4 con RR73 / con RRR (RRR non in FT4). In italiano Alt+R preme il pulsante **Ricerca**, se si vede: per RR73 fai doppio clic su Tx4 |
| Ctrl+E / Maiusc+E | Accende / spegne «Tx pari/1º» (non in Fox e Hound) |
| Alt+C | Cambia la scelta della tendina «CQ:». In italiano preme il pulsante **Cancella**, se si vede: usa la tendina |
| Alt+B | Accende o spegne Best S+P (solo FT4) |
| Ctrl+F | Va al messaggio libero (Tx5) e lo svuota, nella scheda dei messaggi standard |
| Ctrl+L | Cerca il nominativo nel database e genera i messaggi (dalla 1.11.0 trova il locatore anche oltre il milione di righe di CALL3.TXT) |
| Ctrl+I | Aggiunge il Nominativo DX all'elenco esclusi |
| Alt+O | Cambia operatore |

**Esempio.** Chiami CQ, K1ABC risponde e ti manda R+rapporto, ma il QSO si impunta: K1ABC ripete R+rapporto perché non ha ricevuto il tuo RRR. Fai doppio clic su Tx4 per avere RR73 al posto di RRR, poi premi Alt+4 per trasmetterlo subito.

## Frequenze

| Tasto | Cosa fa |
|---|---|
| F11 / F12 | Frequenza RX giù / su di 1 Hz |
| Ctrl+F11 / Ctrl+F12 | RX e TX insieme giù / su di 1 Hz (se sono uguali) |
| Maiusc+F11 / Maiusc+F12 | Frequenza TX giù / su di 60 Hz in FT8, 90 Hz in FT4 |
| Ctrl+Maiusc+F11 / Ctrl+Maiusc+F12 | Frequenza della radio giù / su di 1 kHz |
| Ctrl+Maiusc+T | TX nel buco libero più largo (a video «TX in the widest free gap»): porta la frequenza TX al centro del tratto libero più largo fra 250 e 2950 Hz, guardando le decodifiche degli ultimi 4 periodi (FT8, FT4) |

## Finestre, viste e file

| Tasto | Cosa fa |
|---|---|
| Ctrl+Maiusc+P | Vista compatta (accende e spegne) |
| Ctrl+Maiusc+M | Apre il menu ☰ (in tutte le viste dalla 1.11.0) |
| Ctrl+Maiusc+G | Finestra del log (File › Log › Log…) |
| Maiusc+D | Decodifica di nuovo tutto il periodo |
| Alt+Z | Fa ripartire il decoder bloccato |
| Ctrl+O | Apre un file WAV |
| Ctrl+X / Alt+X | File successivo nella cartella / decodifica i file rimasti |
| Alt+F, Alt+V, Alt+D, Alt+A, Alt+P | Con la barra in alto (viste normale e JTDX) aprono File, Vista, Decodifica, Accessori, Profili |

**Se la lettera di un menu è anche di un comando o di un pulsante, il menu la lascia a loro** (dalla versione dopo la 1.12.0, in tutte le lingue). Fra due menu con la stessa lettera vale il primo. In italiano Alt+S è il pulsante Stop e Alt+A apre Accessori: Strumenti e Aiuto si aprono da ☰. In Q65 Alt+A svuota l'elenco delle stazioni attive.

Nella finestra del manuale (**Aiuto › Manuale NBMODES…**): **Ctrl+F** va alla riga di ricerca, **Esc** chiude l'elenco dei risultati e poi la finestra.

## Mouse

I comandi più usati (l'elenco completo è in **Aiuto › Comandi speciali mouse**):

- **cascata**: clic = frequenza RX; tasto destro = frequenza TX; doppio clic destro = tutte e due; tasto destro sulla testata
  dello Spettro = linee e ora;
- **riga decodificata**: doppio clic = risponde alla stazione; con **Alt** premuto il doppio clic non accende la TX;
- **Abilita TX**: tasto destro = aggancio (W&P), la stazione nel Nominativo DX viene chiamata appena è decodificata;
- **Nominativo DX** (il pulsante): tasto destro = Pulisci DX, come il tasto F4.


# Provenienza del codice: chi ha fatto cosa

NBMODES-IC8TEM non nasce dal nulla. È una versione modificata di WSJT-X e contiene pezzi, o idee, di molti altri
programmi per radioamatori. IC8TEM ha chiesto di scrivere nel manuale «le ricerche su chi ha realizzato cosa», per
tutti i codici che ha dato da studiare e da compilare. Questo capitolo lo fa, programma per programma.

Serve a tre cose:

- **dare il giusto merito** a chi ha scritto il codice o ha avuto l'idea;
- **rispettare le licenze**: quasi tutto è GNU GPL versione 3, come NBMODES;
- **far capire all'operatore** da dove viene una funzione e a chi segnalare un problema.

> **Importante.** NBMODES-IC8TEM **non è il WSJT-X ufficiale** e non è approvato né supportato dal WSJT Development
> Team. I problemi di NBMODES si segnalano a IC8TEM, **mai** agli autori di WSJT-X, JTDX, MSHV o degli altri
> programmi citati qui.

## Come leggere questo capitolo

Per ogni programma trovi: gli autori (con il nominativo, se c'è), la licenza, l'indirizzo del progetto (solo se è
scritto nei documenti di NBMODES), che cosa è stato preso e dove si trova in NBMODES, e che cosa è stato studiato ma
**non** preso, con il motivo.

Le parole usate per dire «quanto» è stato preso:

| Parola | Che cosa vuol dire |
|---|---|
| **Codice copiato** | i file dell'altro programma sono dentro NBMODES, uguali o con piccole correzioni per compilarli |
| **Codice portato** | l'algoritmo è stato tradotto da un altro linguaggio o adattato a NBMODES riga per riga, con gli stessi numeri |
| **Solo idea** | si è guardato che cosa fa l'altro programma e lo si è riscritto da capo per NBMODES: nessuna riga copiata |
| **Già nella beta8** | il pezzo era già dentro WSJT-X 3.3.0-beta8, la base di NBMODES; IC8TEM non l'ha aggiunto |
| **Studiato, non preso** | letto e valutato, ma lasciato fuori (di solito per i PC vecchi, per Windows 7 o per le regole dei modi FT8/FT4) |

## Dove vedere i crediti nel programma

1. Apri **Aiuto › Informazioni su NBMODES-IC8TEM**.
2. Scorri la finestra con la rotella (il testo è lungo; la finestra è alta al massimo l'85% dello schermo).
3. Trovi, in quest'ordine:
   - **«Basato su WSJT-X 3.3.0-beta8»**, con gli autori di WSJT-X;
   - per ogni modo digitale, chi ha fatto il protocollo, il codice di correzione e il decoder;
   - **«Codice e idee presi da altri programmi, con i loro autori e licenze»**;
   - **«Librerie, dati e servizi»**;
   - **«Lavoro di IC8TEM»**;
   - **«Grazie ai beta tester»**.

L'elenco completo, file per file, è nel documento `docs/PROVENIENZA.md` del sorgente, installato anche nella cartella
della documentazione del programma.

### Come riconoscere sullo schermo chi ha decodificato una riga

Alcune righe di **Attività di Banda** portano un segno che dice quale pezzo le ha trovate:

| Segno | Da dove viene la riga |
|---|---|
| **«d»** in fondo (colonna delle annotazioni AP) | recupero del drift, solo FT8, metodo di MadModem (IZ6NNH); il fumetto di **Decodifica › Recupero drift (da 144 MHz)** finisce con «Metodo di MadModem di IZ6NNH» |
| **«(L)»** nella colonna delle annotazioni AP | fase tardiva FT8/FT4 (due fonti: beta8 e MSHV) |
| **«?»** in grigio | Motore sensibile, solo FT4: i segnali migliori non letti riprovati con l'OSD |
| **★** | FSK441: somma dei ping deboli, idea di FSK441-PLUS (GW4WND) |
| **(W)**, **(M)**, **(WM)** | MSK144 (il segno c'è sempre, qualunque sia la scelta in **Decodifica › Decoder MSK144**): riga trovata dal decoder di WSJT-X, da quello di MSHV o da tutti e due |

**Esempio.** Sei su 144,174 MHz in FT8, hai acceso **Decodifica › Recupero drift (da 144 MHz)** (di serie è spento) e
stai chiamando K1ABC, che è nella casella del DX. K1ABC arriva con un forte drift e la riga finisce con una «d», per
esempio `IC8TEM K1ABC FN42 d`. La «d» dice che la riga non l'ha trovata il decoder normale di WSJT-X, ma il recupero del
drift portato da MadModem.

### Come riconoscere i pezzi nel sorgente

Per chi legge il codice:

- le parti di IC8TEM sono segnate `NBMODES-IC8TEM`, `NBMODES` o `IC8TEM` (spesso `IC8TEM-Claude (data, …)`);
- i file presi da altri hanno in testa una riga «Provenienza: …», oppure c'è un file `ORIGINE.txt` o `LEGGIMI.md` nella
  loro cartella (`lib/ft8var/ORIGINE.txt`, `mshv/LEGGIMI.md`);
- quello che non è segnato viene da WSJT-X 3.3.0-beta8 così com'era.

## Il programma di partenza: WSJT-X 3.3.0-beta8

**Autori:** Joe Taylor K1JT, Bill Somerville G4WJS, Steve Franke K9AN e il WSJT Development Group. Nella finestra
Informazioni ci sono anche Nico Palermo IV3NWV, Uwe Risse DG2YCB, Brian Moran N9ADG, Roger Rehr W3SZ, John Nelson G4KLA,
Charlie Suckling DL3WDG, Terrell Deppe KJ5HST, David Christle KD0BTO e un lungo elenco di collaboratori.
**Licenza:** GPLv3. **Indirizzo:** <https://github.com/WSJTX/wsjtx>.

**Che cosa è stato preso:** tutto il programma di partenza (**codice copiato**): interfaccia, decoder ed encoder di
tutti i modi, Fox/Hound, SuperFox, MAP65 e QMAP. IC8TEM lavora su questa base dal 26 novembre 2026.

**Che cosa ha cambiato IC8TEM:** il nome, le impostazioni e il registro propri, e tutte le funzioni nuove descritte in
questo manuale.

Due conseguenze pratiche:

- **WSJT-X™, MAP65™ e QMAP™ sono marchi** del WSJT Development Team. Per questo il programma, gli eseguibili
  (`nbmodes`, `nbmodes-decoder`, `nbmodes-wsprd`) e l'installatore si chiamano NBMODES-IC8TEM. Le regole sono in
  **Aiuto › Regole sul marchio**.
- Gli installatori di NBMODES **non** sono firmati con il certificato del progetto WSJT-X (SignPath): quella firma vale
  solo per le versioni ufficiali di WSJT-X.

> **Le regole sull'uso dei nomi «FT8» e «FT4».** Gli autori (K9AN, G4WJS, K1JT, QEX luglio/agosto 2020) chiedono a chi
> usa questi nomi di rispettare il protocollo, di non fare QSO senza operatore, di trasmettere più segnali insieme solo
> entro le regole del modo DXpedition, e di non usare i tipi di messaggio non assegnati. In NBMODES l'encoder in aria è
> quello di WSJT-X e non ci sono tipi di messaggio nuovi. Il confronto, funzione per funzione (Multi Answer a slot,
> Caccia W&P+, aggancio), è in `docs/PROVENIENZA.md`, punto 9: alcune funzioni sono segnate come «dubbio» e la decisione
> resta a IC8TEM.

### Chi ha fatto i modi digitali

Ricerca del 12/12/2026, con le fonti scritte (articoli QEX e QST, guide rapide, intestazioni dei file). Le stesse righe,
in breve, sono nella finestra Informazioni.

| Modo | Protocollo | Codice di correzione | Decoder |
|---|---|---|---|
| FT8 (2017), FT4 (2019) | K9AN, G4WJS, K1JT | LDPC(174,91) con CRC-14, progettato per FT8/FT4 | BP + OSD di WSJT-X (con la preelaborazione di Wu e Hadjicostis) |
| JT65 (2003) | K1JT | Reed-Solomon (63,12); codificatore e decoder Berlekamp-Massey di Phil Karn KA9Q | Franke-Taylor (K9AN e K1JT), open source, al posto del vecchio `kvasd` chiuso |
| JT4 (2007), WSPR (2008), JT9 (2012) | K1JT | convoluzionale K=32, r=1/2, portato nel radiantismo da KA9Q | Fano di KA9Q; `wsprd` in gran parte di K9AN |
| QRA64 (2016), Q65 (2021) | K1JT, G4WJS, K9AN, Nico Palermo IV3NWV | codici QRA di IV3NWV | decoder di IV3NWV (`lib/qra/`), sincronismo e medie di K1JT |
| FST4, FST4W (2020) | K9AN, G4WJS, K1JT | LDPC (240,101) e (240,74) con CRC-24 | BP + OSD |
| MSK144 (2016) | K9AN e K1JT | LDPC (128,90) con CRC-13 di K9AN; LDPC (32,16) dei messaggi brevi | belief propagation di K9AN |
| SuperFox (2024) | K1JT e K9AN | codice polare (127,50) di IV3NWV | codifica e decodifica di IV3NWV (`lib/superfox/qpc/`) |
| Eco | K1JT | — | ampliato in WSJT-X 2.6 da KA1GT, DL3WDG e K1JT |
| FSK441 (2001), JT6M (2003), JTMS e ISCAT (2010) | K1JT (WSJT) | nessuno | in NBMODES: decoder di MSHV, riscritti in C++ da LZ2HV |
| FSK315 (2015) | ND0B: FSK441 a 315 baud per i 10 m | nessuno | decoder FSK441 di MSHV |
| MSKMS | prima versione di MSK144, con rapporti in dB del meteor scatter, da MSHV | LDPC (128,80) di K9AN e K1JT | `decodermsk144.cpp` di MSHV |
| PI4 (radiofari) | Bo Hansen OZ2M (Next Generation Beacons); vettore di sincronismo di Klaus DJ5HG | convoluzionale di JT4 | Fano di KA9Q; decoder di MSHV |
| FT2 (2026) | Martino Merola IU8LMC, ARI Caserta | LDPC(174,91) di FT8/FT4 | in NBMODES `decoderft2.cpp` di MSHV (LZ2HV) |

### Che cosa c'era già nella beta8, venuto da altri

Questi pezzi **non** li ha aggiunti IC8TEM: erano già dentro WSJT-X 3.3.0-beta8.

- il decoder FT8 multithread `lib/ft8var`, di JTDX (vedi più avanti);
- QCustomPlot (grafici) e QDarkStyleSheet (tema scuro di base), vedi «Librerie»;
- `ALLCALL7.TXT` (elenco di nominativi, di JTDX) e `Network/eqsl.cpp` (invio a eQSL, da JTDX);
- il collegamento TCI (`Transceiver/TCITransceiver.*`);
- la cartella `contrib/`: effemeridi del JPL, codice LDPC, licenza OpenSSL.

### Studiato e non preso

La **guida utente di WSJT-X** (`doc/user_guide/`) ha la licenza CC BY-ND 4.0, che non permette versioni modificate. Per
questo le funzioni di NBMODES sono descritte in questo manuale e non nella guida di WSJT-X. Due file della guida
erano stati ritoccati: è un dubbio aperto (vedi «Dubbi ancora aperti»).

## Decoder e LDPC

Questa è la parte più delicata: qui lavorano insieme codice di WSJT-X, di JTDX, di MSHV e di MadModem.

### Il codice LDPC(174,91) di FT8 e FT4

**Autori:** Steve Franke K9AN, Bill Somerville G4WJS, Joe Taylor K1JT («The FT4 and FT8 Communication Protocols», QEX
luglio/agosto 2020). **Licenza:** GPLv3 (codice di WSJT-X).

Sono loro il codice LDPC(174,91) progettato apposta per FT8 e FT4, il controllo CRC-14 e il decoder «ibrido» BP+OSD:
prima la belief propagation (BP), poi, se non basta, la ricerca OSD. Nel loro OSD ci sono le regole di preelaborazione
di Yingquan Wu e Christoforos N. Hadjicostis (IEEE, 2007). I metodi alla base vengono dalla letteratura: i codici LDPC
di Robert Gallager (1962), il min-sum normalizzato di Chen e Fossorier, l'OSD di Fossorier e Lin.

**In NBMODES:** **codice copiato**, già nella beta8. I file del codice e del decoder (`bpdecode174_91`, `osd174_91` e le
tabelle `ldpc_174_91_*` in `lib/ft8/`, con le loro copie in `lib/ft8var/`) sono **invariati**: IC8TEM ha aggiunto
passaggi intorno, non ha toccato il codice. Le onde che vanno in aria sono sempre quelle di WSJT-X.

### Il decoder FT8 multithread di JTDX (ft8var)

**Autori:** Igor Chernikov UA3DJY, Arvo Jarve ES1JA e il team JTDX. **Licenza:** GPLv3.
**Indirizzo:** <https://sourceforge.net/projects/jtdx/>.

**In NBMODES:** **già nella beta8** (`lib/ft8var`). È il decoder FT8 che NBMODES usa di serie (**Decodifica › Parametri ›
Utilizzare il decoder FT8 multithread**, acceso di serie). Dentro c'è anche il decoder «SD» (ft8s/ft8sd di
JTDX, lo stesso che MSHV ha portato in C++): nel pannello **«Altro…»** del blocco di ascolto si chiama
**«Decoder SD (MSHV)»** e gira da solo nel QSO col DX, sempre acceso. Anche la voce **«Filtro false decodifiche»** dello
stesso pulsante usa le regole di JTDX.

**Aggiunte di IC8TEM:** `nbm_apchk.f90` (controllo di coerenza delle decodifiche AP).

### Decodium: tolto da FT8 e FT4 dalla 1.14

Fino alla 1.13.0 NBMODES usava due parti di Decodium 4.0 Core Shannon (Martino Merola IU8LMC e Salvatore Raccampo 9H1SR,
GPL-3.0): il decoder superldpc dentro il decoder FT8 multithread e il programma `jt9` come terza fonte della fase tardiva.
Dalla 1.14 non ci sono più, per scelta di IC8TEM. Di Decodium restano solo alcune idee, vedi «Decodium (idee per
l'interfaccia)».

### Il recupero del drift (MadModem)

**Autore:** Lucian-Ioan Papadopol IZ6NNH. **Licenza:** GPL-3.0 (verificata il 10/12).
**Indirizzo:** <https://github.com/l-papadopol/MM>.

**Che cosa è stato preso:** **codice portato**. L'algoritmo, i parametri e le routine DSP di `Ft8RxDecoder.cpp` e
`FtSyncCompute.cpp` sono stati riscritti in C++ per la sola CPU, passando prima da MSHV-IC8TEM
(`lib/nbm_ftdrift.hpp`, `lib/nbm_ft8drift.cpp`). Grazie a IZ6NNH anche per lo scambio di idee.

**Dove si vede:** **Decodifica › Recupero drift (da 144 MHz)** e **Drift massimo cercato**; nel pannello «Altro…» la
riga **«Recupero drift (MadModem)»**. È spento di serie e lavora solo in FT8, da 144 MHz in su, quando il DX (o, senza
nominativo DX, un segnale vicino alla frequenza RX) non è stato decodificato. Cerca un drift lineare fino al valore di
**Drift massimo cercato** (da ±2 a ±6 Hz/s, di serie ±5) e segna le righe recuperate con «d».

> **PC vecchi.** Un drift massimo più ampio recupera i drift più veloci ma chiede un po' più di tempo dopo ogni
> periodo. Se il PC è lento, scegli ±2 Hz/s (il limite di prima).

### ft8_lib

**Autore:** Karlis Goba YL3JG. **Licenza:** MIT.

**Che cosa è stato preso:** niente codice. Fino alla 1.13.0 `constants.c` di ft8_lib era servito a controllare le tabelle LDPC di
superldpc.

### Studi sul codice LDPC fatti per NBMODES

Due studi, tutti e due su banco, senza cambiare niente in aria di nascosto:

1. **LDPC(128,90) di MSK144 contro LDPC(174,91) di FT8/FT4** (8/12, `docs/LDPC-128-90-vs-174-91.md`). Si sono fatti
   girare i decoder veri di WSJT-X su parole di prova (messaggio `K1ABC RR73; W9XYZ <KH1/KH7Z> -12`). Risultato: il
   (174,91) è migliore di 0,3-0,5 dB a parità di energia per bit e di circa 1,7 dB a parità di potenza (il frame dura
   di più); il (128,90) con l'OSD dà più decodifiche false. **Non preso:** nessun codice nuovo per MSK144. Il (128,90)
   resta quello di WSJT-X, MSHV e JTDX, così NBMODES resta compatibile (decisione di IC8TEM, 8/12).
2. **Parametri di LDPC e superldpc** (voce 391, 12/12). Si sono provati numeri diversi per FT8, FT4 e MSK144 su WAV
   sintetici e veri. Risultato: di serie **niente cambia**. Da qui è nato il **Motore sensibile (sperimentale)**,
   nel pannello **«Altro…»** del blocco di ascolto. Riprova solo ciò che gli altri
   decoder non hanno trovato: in FT4 con un giro in più dell'OSD (fino alla 1.13.0 anche in FT8, con superldpc). Le sue righe
   escono con «?». Dalla 1.19 riprova solo i 4 segnali migliori non
   letti ed è sempre acceso, senza interruttore. Il codice del motore è di
   IC8TEM. **Non preso:** l'OSD su MSK144 (dava righe false sui ping veri), più
   iterazioni BP (nessun guadagno), scale diverse degli LLR (più righe vere, ma anche righe false nuove).

### Nominativi composti: studio su JTDX e MSHV

IC8TEM ha chiesto perché MSHV decodifica nominativi come 6W/IK2HKT, 7O73T o DL50SANTA e JTDX no. Sono stati letti il
sorgente di JTDX 2.2.159 (quello della rc9 non è pubblico) e quello di MSHV già dentro NBMODES.

- **Risultato dello studio:** non è il «suono» del segnale. JTDX scarta di più dopo la decodifica (filtri anti-falsi),
  conosce gli hash più tardi e in NBMODES alcuni AP erano spenti.
- **Che cosa è entrato (voce 395, codice di IC8TEM):** rapporti con due hash risolti non più nascosti, «CQ» con
  nominativo che finisce con una cifra non scartato se già sentito, tabella degli hash salvata su disco, AP di ricerca
  del DX non standard.
- **Da MSHV, come regola (voce 261):** il QSO fra due nominativi non standard segue la regola di MSHV 2.76
  (`widgets/NbmTwoNonStd.hpp`): **solo idea**, codice di IC8TEM.

## Meteor scatter

### MSHV e MSHV-IC8TEM

**Autori:** MSHV è di **Hrisimir Hristov LZ2HV**. MSHV-IC8TEM è la versione di MSHV curata da IC8TEM.
**Licenza:** GPLv3 (`mshv/COPYING-MSHV.txt`, `mshv/LEGGIMI.md`).
**Indirizzi:** <https://sourceforge.net/projects/mshv/> e <https://github.com/ic8tem/MSHV-IC8TEM>.

**Che cosa è stato preso (codice copiato):** la cartella `mshv/`, dai sorgenti di MSHV-IC8TEM 34 (cioè MSHV 2.76.7 di
LZ2HV con le modifiche di IC8TEM):

- decoder e generatori dei modi meteor scatter JTMS, FSK441, FSK315, ISCAT e JT6M;
- decoder MSK144 di MSHV (anche MSKMS), Q65, e FT8/FT4/FT2 per i canali dell'SDR;
- impacchettamento dei messaggi e display del meteor scatter.

Sono compilati in una libreria a parte, `mshvms`. IC8TEM ha corretto quanto serviva per compilarli (clang, ARM64) e ha
estratto da MSHV, senza le finestre, il calcolo astronomico (`nbm_mshv_astro.cpp`) e il generatore TX
(`nbm_ms_txgen.*`). Dentro `mshv/` ci sono anche lookup3 di Bob Jenkins (`nhash.cpp`, pubblico dominio) e un pezzo di
Boost arrivato con MSHV.

**Solo idee, riscritte per NBMODES:** il display dei ping, le sequenze FSK441 e JT6M, il registro (dalla finestra
HvLogW di MSHV-IC8TEM), il Tx Shift dell'eco, l'importazione delle impostazioni di MSHV, e soprattutto l'idea e i limiti
del **Multi Answer** (il codice del Multi Answer di NBMODES è di IC8TEM).

**Dove si vede:**

- **Decodifica › Modo**: FSK441, JTMS, ISCAT, JT6M, MSKMS;
- **Vista › Display meteor scatter** e **Vista › Disposizione finestra › Vista MSHV**;
- **Decodifica › Decoder MSK144** (Automatico (WSJT-X + MSHV), WSJT-X + MSHV (doppia decodifica), Solo WSJT-X, Solo
  MSHV);
- **Strumenti › Macro MS (come MSHV)…**;
- **File › Importa impostazioni da WSJT-X / JTDX / MSHV…**;
- **Strumenti › Prove e confronti › MSHV in parallelo (confronto)**: fa girare accanto l'MSHV già installato
  sul PC (non è incluso in NBMODES).

**Impostazioni di MSHV riprese come idea (studio dell'11/12):** soglie dei ping per modo («S Limit» per JTMS, ISCAT e
JT6M, voce 220), riga per i periodi senza decodifiche (222), copia giornaliera del log ed esportazione delle impostazioni
(223), avvisi ALC e potenza (224), «Invia 73 dopo RR73» facoltativo (225), avviso «QSO già fatto» (229).

**Studiato e non preso:**

- «riaccendi la TX quando il nominativo torna»: riaccende la TX senza l'operatore (regole di FT8/FT4);
- equalizzazione RX del MSK144 (voce 221): tolta dopo la revisione, perché MSHV la usa solo nella decodifica in tempo
  reale;
- latenza e buffer della scheda audio, correzione software del livello d'ingresso: NBMODES usa l'audio di Qt, nessun
  vantaggio;
- **audio nativo FlexRadio** (VITA-49, scritto per MSHV da VU2CPL): si è scelto di usare le DAX di SmartSDR come
  normali schede (vedi «SDR e radio»); il collegamento diretto si farà solo se un tester con un Flex lo prova.

**Esempio.** In un QSO FSK441 su 144 MHz fra IZ7NLJ e IK0NHT, i ping sono decodificati dal decoder FSK441 di LZ2HV
(codice copiato); il display dei ping è di IC8TEM su idea di MSHV; la riga con ★ viene dalla somma dei ping deboli,
idea di FSK441-PLUS.

### Strumenti contro il rumore dell'MSK144 (UHSDR e WDSP)

Sono in `mshv/HvDecoderMs/hvmsknoise.h`, scritti per MSHV-IC8TEM e arrivati con la cartella `mshv/`.

- **Blanker a predizione lineare:** **codice portato** da `alt_noise_blanking()` del firmware UHSDR (mcHF) di
  **Michael Wild DL2FW**, licenza GPLv3. IC8TEM l'ha riscritto in doppia precisione, in C++ semplice e con una soglia
  robusta.
- **Blanker d'impulsi:** **solo idea**, dal NB2 di WDSP di **Warren Pratt NR0V**, licenza GPLv2 o successiva.

### Filtri ZAP e NB2 della riga «Segnale»

Sono i pulsanti **ZAP** e **NB2** del blocco di ascolto (voce 467). Il codice è scritto per NBMODES (`lib/nbm_blank.f90`, `lib/ft8_decode.f90`, `lib/nbm_mscleaner.cpp`); da altri programmi sono presi solo nomi e idee:

- **NB2** (azzera gli impulsi, in FT8, FT4, Q65 e MSK144): **solo idea**, dal noise blanker NB2 di WDSP di **Warren Pratt NR0V**, licenza GPLv2 o successiva. Il secondo passaggio «con e senza» in FT8, FT4 e Q65 è un'idea di MSHV-IC8TEM (di IC8TEM, su MSHV di **Hrisimir Hristov LZ2HV**). La riparazione a predizione lineare, facoltativa, segue il blanker di UHSDR di **Michael Wild DL2FW**, GPLv3 (nel blanker MSK144 di sopra c'è il suo codice portato).
- **ZAP** (toglie le portanti fisse, in MSK144): **solo idea**, dallo ZAP del vecchio WSJT di **Joe Taylor K1JT** e del WSJT Development Group, licenza GPLv3.

### FSK441-PLUS

**Autore:** Nythbran23 / GW4WND. **Licenza:** MIT. **Indirizzo:** <https://github.com/Nythbran23/FSK441-PLUS>.

**Che cosa è stato preso:** **solo idee** (voce 150, da `accumulator.rs` e `demod.rs`), riscritte in C++ in
`widgets/NbmFsk441Accum.hpp`, con allineamento e soglie rifatti per il decoder FSK441 di MSHV:

1. **somma dei ping deboli**: più ping brevi della stessa stazione nello stesso periodo si sommano; la riga esce con ★;
2. **vincolo del QSO**: se sono noti il mio nominativo e quello del DX, si favoriscono i caratteri dei messaggi del QSO
   (i pesi 2,5 e 0,15 sono quelli di FSK441-PLUS).

La somma è accesa di serie.

## SDR e radio

### VU2CPL: JTDX-VU e mshv-macos-port

**Autore:** Manoj Kumar R VU2CPL. **Licenza:** GPLv3.

**Che cosa è stato preso:** **solo idee**. Il collegamento TCI di NBMODES riprende la connessione da solo come in JTDX-VU
(«TCI robusto», `Transceiver/TCITransceiver.cpp`, `Transceiver/NbmTciLink.hpp`), più altre funzioni di base. Due file
di MSHV per macOS (`mshv/mac_complex_shim.h`, `mshv/mshv_thread_helper.h`) vengono probabilmente dal suo port per
macOS: non hanno né autore né licenza scritti (è un dubbio aperto).

### Icom IC-7610: I/Q dalla porta [USB 2] (ic7610ftdi)

**Autore:** Christoph Berg DF7CB. **Licenza:** MIT. **Indirizzo:** <https://github.com/df7cb/ic7610ftdi>.

**Che cosa è stato preso:** **il protocollo** (comandi CI-V sulla pipe USB), riscritto in `Audio/NbmSdrIcomD3xx.cpp`.
Dalla 1.12.0 l'installatore contiene la FTD3XXWU.dll di FTDI, il pacchetto USB I/Q di Icom e, su Linux, la
libftd3xx.so; con il driver di Icom e NBMODES a 64 bit serve comunque la FTD3XX.dll a 64 bit (vedi «IC-7610 diretto: la
FTD3XX.dll deve avere la stessa larghezza di NBMODES»).

**Studio dell'IC-7610 sui 6 m (12/12):** ascolto doppio (50,313 e 50,323 FT8) e triplo (anche 50,280 MSK144) da un solo
flusso I/Q. Si può già fare con la banda larga e il secondo canale; resta da provarlo con la radio vera e da alleggerire la CPU sui
PC vecchi.
Nessun codice preso da altri programmi.

### Icom LAN (wfview e kappanhang)

**Autori del materiale consultato:** wfview di Elliott Liggett W6EL, Phil Taylor M0VSE e collaboratori (GPLv3);
kappanhang di Norbert Varga HA2NON (MIT).

**Che cosa è stato preso:** **nessun codice**. Il formato dei pacchetti di rete delle radio Icom non è documentato da
Icom: si è usato come lo descrivono questi due progetti liberi. L'intestazione di `Audio/NbmIcomLan.hpp` ringrazia anche
AetherSDR (la sua parte IcomProtocol, GPLv3) e, per le note sull'IC-7300MK2, PiRO / IC7300MK2_Lan_Splitter di Simon
S53ZO e collaboratori. Il nucleo di `Audio/NbmIcomLan.*` viene da MSHV-IC8TEM, scritto da IC8TEM.

### Linrad

**Autore:** Leif Åsbrink SM5BSZ.

**Che cosa è stato preso:** **solo l'idea** del noise blanker: lavorare sull'I/Q largo, prima del filtro di canale,
dove un impulso è ancora corto e molto più alto del fondo. Il codice (`Audio/NbmSmartBlanker.hpp`) è di IC8TEM.

**Dove si vede:** **File › Sorgente SDR in ricezione…**, casella **«NB-smart: togli i disturbi impulsivi brevi
dall'I/Q (stile Linrad)»**.

Anche l'**uscita I/Q per QMAP/MAP65** usa il formato dei pacchetti UDP di Linrad, lo stesso che QMAP e MAP65 di
WSJT-X già sanno ricevere (`Network/LinradPacket.hpp`).

### JTSkimmer

**Autore:** Alex Shovkoplyas VE3NEA. **Licenza:** GPL-3.0. **Indirizzo:** <https://github.com/VE3NEA/JTSkimmer>.

**Che cosa è stato preso:** **solo idee**, riscritte in C++ senza copiare righe (voci 392-394, scelte da IC8TEM il
12/12). JTSkimmer è scritto in C# per .NET 7 e gira solo su Windows 10/11 con OpenGL 3.3: per questo il codice non si
poteva prendere così com'è.

| Idea di JTSkimmer | Dove è in NBMODES |
|---|---|
| pausa delle decodifiche SDR durante la propria TX | **File › Sorgente SDR in ricezione…**, «Pausa dei canali SDR sulla banda della radio durante la trasmissione» (accesa di serie) |
| correzione in ppm, calcolata dalla nota mostrata e da quella vera di un segnale | stessa finestra, **«Correzione di frequenza»** e **«Calibra…»** (`Audio/NbmSdrCal.hpp`) |
| soglia del noise blanker | stessa finestra, «Noise blanker» … «soglia» |
| colonna del modo, colori e avvisi della banda larga | **Strumenti › Ascolto a banda larga HF (SDR)…** |
| server cluster DX, UDP e file delle decodifiche | stessa finestra, **«Invia agli altri programmi:»** (`widgets/NbmSpotFormat.hpp`, `widgets/NbmWideFeeds.hpp`) |
| MAP65 / QMAP / MSKMAP dall'SDR | **Strumenti › MAP65 / QMAP / MSKMAP dall'SDR…** (`widgets/NbmMap65Window.cpp`, `Audio/NbmIqOut.hpp`) |
| MSK144 sui canali della banda larga | frequenze della banda larga, per esempio «50.260 MSK144» (decoder di MSHV) |

Anche la **voce 380** (13/12, TCI I/Q a 96 kHz) ha preso JTSkimmer come spunto: il secondo canale e i canali della
banda larga escono già a 12 kHz, filtrati, e l'ora del periodo si prende all'arrivo dei blocchi I/Q. Solo idee, codice
di IC8TEM (`Audio/NbmSdrInput.cpp`, `Audio/NbmTciIq.cpp`).

**Studiato e non preso**, con il motivo:

- SDR Airspy e RTL-SDR via USB: servono DLL e driver nuovi e molta CPU (l'RTL-SDR si usa già con rtl_tcp);
- pannelli agganciabili: rifarebbero tutte le viste;
- cascata in OpenGL 3.3: le schede video dei PC vecchi spesso non lo hanno;
- un processo `jt9.exe` per ogni canale: troppa RAM su 4 GB (NBMODES usa i decoder di MSHV già dentro il programma).

### FlexRadio: le DAX (studio di MSHV)

Lo studio (voce 280) ha guardato come MSHV gestisce le schede audio FlexRadio. **Scelta:** niente voci finte
nell'elenco delle schede. In **Impostazioni › Audio**, con una radio FlexRadio di SmartSDR scelta, compare il pulsante
**«Usa le DAX»**: se lo premi, sceglie la DAX RX della slice e la DAX TX. Da solo il programma non cambia niente (codice
di IC8TEM, `widgets/NbmFlexDaxLogic.hpp`). Non è mai stata provata con
un Flex vero.

### Altri programmi SDR usati da NBMODES (non inclusi)

| Programma | Autore | Licenza | Come lo usa NBMODES |
|---|---|---|---|
| SDRangel | Edouard Griffiths F4EXB (<https://github.com/f4exb/sdrangel>) | GPLv3 | programma a parte, comandato con la sua API |
| rtl_tcp | osmocom (rtl-sdr) | GPLv2 | programma a parte, NBMODES riceve il flusso in rete |
| API SDRplay, DLL ExtIO | i costruttori | le loro | non inclusi, caricati solo se installati |
| FTD3XXWU.dll e libftd3xx.so (FTDI D3XX), pacchetti Icom USB I/Q e CP210x | FTDI, Icom, Silicon Labs | le loro (proprietarie) | inclusi dalla 1.12.0 accanto al programma, vedi «IC-7610 diretto» |

## Log e rete

### Club Log Universal Listener

**Autore:** IK2JUB. **Licenza:** MIT.
**Indirizzo:** <https://github.com/ik2jub/Club-Log-Universal-Listener>.

**Che cosa è stato preso:** **solo idee** (voce 152, dalla classe Uploader di `clublog_listener.pyw`), riscritte in
C++/Qt in `widgets/NbmLogUpload.*` e `widgets/NbmLogUploadPolicy.hpp`:

- se Club Log rifiuta le credenziali, l'invio si ferma con un solo avviso e la coda resta su disco;
- almeno 5 secondi fra due invii;
- con 20 o più QSO in coda si manda a blocchi, con almeno 5 minuti fra due blocchi (IK2JUB arriva a 5000 QSO per
  blocco, NBMODES si ferma a 1000 per le linee lente);
- dopo un errore del server si riprova con un'attesa che cresce.

**Dove si vede:** **File › Log › Caricamento del log (QRZ, Club Log) › Carica ogni QSO su Club Log**.

### WaveLogGate (Wavelog)

**Che cosa è stato preso:** **solo l'idea** (voce 203, 10/12): i QSO per Wavelog/Cloudlog restano in coda su disco
(file `wavelog-in-coda.adi`) e si riprovano da soli quando la rete o il server tornano. Codice di IC8TEM
(`widgets/NbmWavelogQueue.hpp`); l'invio vero è quello di `Network/Cloudlog.cpp`.

### AetherSDR (due idee)

**Autore:** KK7GWY. **Licenza:** GPLv3.

**Che cosa è stato preso:** **solo idee** (voci 153 e 154, 10/12), codice di IC8TEM:

- **pacchetto per l'assistenza** (`widgets/NbmSupportBundle.*`): **Aiuto › Crea pacchetto per l'assistenza…** prepara
  un file .zip con il registro verboso, il file .ini senza password, chiavi ed e-mail, e le informazioni sul PC, da
  mandare a IC8TEM quando c'è un problema. Prima di creare lo zip mostra l'elenco di cosa contiene;
- **spot POTA** (`widgets/NbmPota.*`): nella finestra **DX cluster** il pulsante **«POTA»** (spento di serie) aggiunge
  gli attivatori dei parchi, su sfondo verde.

### Registro di NBMODES

Il registro (**File › Log › Log…**) è di IC8TEM, sull'idea della finestra del log di MSHV-IC8TEM (HvLogW).

### Servizi in rete usati (non inclusi)

PSKReporter (Philip Gladstone N1DQ), Club Log, QRZ.com (XML e Logbook), HamQTH, DX Summit, cluster DM4X e altri DX
cluster (DXSpider, AR-Cluster, CC Cluster), chat ON4KST, LoTW (ARRL), eQSL, locatori G7VRD, dati degli aerei di
adsb.fi (con OpenSky di riserva), calendario delle DXpedition (DXCAL di KK7DS, dagli annunci di NG3K). Ognuno ha le sue condizioni d'uso;
le credenziali le mette l'operatore.

## Interfaccia e modo di lavorare

### JTDX (comportamenti e traduzioni)

**Autori:** UA3DJY, ES1JA e il team JTDX. **Licenza:** GPLv3. **Indirizzo:** <https://sourceforge.net/projects/jtdx/>.

**Che cosa è stato preso:**

- **solo idee, riscritte** (nessun file copiato): colori e filtri delle decodifiche, notifiche, regole
  dell'auto-sequenza, finestra dei locatori, orario delle bande, spot su DX Summit, importazione delle impostazioni e dei
  colori (`widgets/NbmNotify*`, `NbmJtdx*`, `NbmGridWindow`, `NbmBandSchedule`, `NbmDxSummit`, `NbmWantedCall`,
  `logbook/NbmLists.hpp`, `logbook/NbmFilters.hpp`, `models/DecodeHighlightingModel.cpp`);
- **traduzioni copiate**: le voci dei file `translations/wsjtx_*.ts` con il commento «JTDX 2.2.160-rc9» vengono dai
  traduttori di JTDX (francese, portoghese, portoghese del Brasile, svedese, turco, estone, croato, lettone e parte
  delle altre lingue), importate con `tools/import-jtdx-translations.py`.

**Dove si vede:** **Vista › Disposizione finestra › Vista JTDX**; **File › Importa impostazioni da WSJT-X / JTDX /
MSHV…**; **Strumenti › Prove e confronti › JTDX in parallelo (confronto)**, che fa girare accanto il JTDX già
installato sul PC.

**Impostazioni di JTDX 2.2.160 riprese come idea (studio dell'11/12).** I sorgenti della 2.2.160 non sono pubblici
(su GitHub ci si ferma alla 2.2.159). Si sono confrontati i nomi delle impostazioni e i testi del programma rc9 con il
sorgente della 159. Entrate in NBMODES, riscritte:

- **«Ferma la TX se il DX non è decodificato per:»** (Impostazioni › Generale, voce 250);
- limiti del sequenziatore, attesa se il DX risponde a un altro, CQ direzionali (251);
- filtri: nominativi «<...>», DXCC sconosciuto, solo CQ e RR73 (252);
- **Decodifica › FT8/FT4: decodifica solo dentro il filtro RX della radio** (253);
- TCI: ritardo dell'audio TX (254) e **«Audio a 12 kHz»** (dalla rc8);
- stato USA nel log (255), AGC salvato per banda col TCI (256);
- **Strumenti › Messaggio QSY...** (260), QSO fra due nominativi non standard (261), **Strumenti › Mappa PSK Reporter**
  (262).

**Studiato e non preso:**

- chiamata automatica dei CQ con priorità: farebbe QSO senza operatore (regole di FT8/FT4);
- decoder JT65 di JTDX: modo raro, già escluso;
- S-meter in unità S: NBMODES non legge lo S-meter;
- decoder FT4 di JTDX: provato e scartato (voce 53).

### WSJT-Z

**Autori:** SQ9FVE e collaboratori (SpudGunMan, sblanchard, alanmimms). **Licenza:** GPL-3.0 (verificata il 10/12).
**Indirizzo:** <https://github.com/sq9fve/wsjt-z>.

**Che cosa è stato preso:** **solo idee**, riscritte in `widgets/NbmHunt.*`: Pounce, coda di priorità, Auto CQ, Auto
Answer, Auto Call Next, priorità PSKReporter, alternanza, limiti di sessione, RR73 rapido; Info nominativo; il colore
«Malva» del tema.

**Dove si vede:** pulsante **«Caccia W&P+»** e **Vista › Aspetto › Tema › Malva**. Le regole sono spiegate nel capitolo
«Caccia W&P+» e nel manuale W&P a parte (**Aiuto › Manuale NBMODES…**).

> **Attenzione.** Per Auto Call Next e Auto CQ della Caccia c'è un «dubbio forte» rispetto alle regole di FT8/FT4: il
> QSO può partire senza che l'operatore lo inizi. NBMODES ha delle protezioni (stop per inattività, limite di QSO,
> watchdog), ma la decisione finale è di IC8TEM.

### Decodium (idee per l'interfaccia)

Dallo **studio di Decodium** (11/12) sono entrate alcune **idee**, riscritte da IC8TEM per Qt 5 e
Windows 7 (`widgets/mainwindow_decodium.cpp`, `widgets/NbmDecodiumIdeas.hpp`):

- **Strumenti › Taratura dell'ALC col Tune…** (voce 230);
- volume RX automatico e avviso di ingresso saturo (231);
- **«Priorità più alta per NBMODES e i suoi decoder»** in **Impostazioni › Varie** (232);
- **«Cerca nelle impostazioni (es. PTT, porta seriale, UDP)…»**, casella della finestra **Impostazioni** (233);
- **File › Storico delle decodifiche (ALL.TXT)…** (234);
- calendario delle DXpedition del giorno (235), destinatari UDP in più (236), RR73 ripetuto al corrispondente debole
  (237).

**Studiato e non preso:** l'interfaccia QML con Qt 6.11 (non va su Windows 7), la mappa animata su GPU, SSTV e HamDRM,
i pannelli per FlexRadio, amplificatori e accordatori, l'Auto CQ (QSO senza operatore), «Neural Sync / Turbo Feedback»
(sono OSD e più iterazioni LDPC: NBMODES ha già l'OSD), la telemetria meteo, i comandi TX da remoto.

> **PC vecchi.** Decodium vuole Qt 6.11 e quindi almeno Windows 10. Per questo da Decodium si sono prese solo le idee,
> riscritte per Qt 5.15: così funziona anche su Windows 7 con 4 GB.

### sBITX di VU3EXH (cinque idee)

**Autore:** VU3EXH (firmware sBITX, pagina delle funzioni del suo repository). **Licenza:** non chiara: per questo si
sono prese **solo le idee** e il codice è scritto da zero da IC8TEM (voci 181-185, 10/12, `widgets/mainwindow_sbitx.cpp`).

- **Strumenti › TX nel buco libero più largo** (anche Ctrl+Maiusc+T e il pulsante ◀▶ accanto a ▲▼): sposta la
  frequenza Tx al centro del tratto libero più largo fra 250 e 2950 Hz, guardando le decodifiche degli ultimi 4 periodi
  (FT8 e FT4). Solo quando lo chiedi tu, mai da solo;
- andamento dell'SNR nella coda del Multi Answer e della Caccia W&P+;
- finestra **Accessori › Finestre › CQ persi…**: chi ha chiamato CQ e non è nel log su quella banda;
- protezione dal ROS: in **Impostazioni › Radio**, casella **«Ferma la TX se il ROS resta sopra»** con la soglia e i
  secondi (spenta di serie);
- **Vista › Aspetto › Disegno di waterfall e spettro › Nascondi le portanti fisse (maschera imparata)**: solo disegno,
  spenta di serie.


**Studiato e non preso:** la modalità ROBO/HUNT, che fa QSO senza operatore (regole di FT8/FT4).

## Librerie

| Libreria | Autori | Licenza | Come è usata |
|---|---|---|---|
| Qt 5.15 | The Qt Company | LGPLv3 | librerie dinamiche installate accanto al programma |
| Traduzioni di Qt (`translations/qtbase/`) | The Qt Company e traduttori | LGPLv3 / GPLv2+ | file copiati |
| Hamlib 4.7.2 | The Hamlib Group (<https://hamlib.github.io>) | LGPL 2.1 o successiva | libreria dinamica per il CAT delle radio |
| FFTW 3 | Matteo Frigo e Steven G. Johnson | GPLv2 o successiva | calcolo delle FFT |
| Boost | vari autori | Boost Software License 1.0 | libreria statica |
| QCustomPlot | Emanuel Eichhammer | GPLv3 | grafici, già nella beta8 |
| QDarkStyleSheet | Colin Duquesnoy e collaboratori | MIT; immagini CC BY 4.0 | tema scuro di base, già nella beta8 |
| Caratteri Inter | The Inter Project Authors (Rasmus Andersson) | SIL Open Font License 1.1 | caratteri dentro il programma; il testo della licenza (`fonts/LICENSE-Inter.txt`) è installato nella cartella della documentazione |

## Dati

| Dato | Da chi | Note |
|---|---|---|
| `CALL3.TXT` | versione NBMODES di IC8TEM, unione di CALL3 di WSJT-X Improved (DG2YCB), W7GJ (EME) e JTDX, con i locatori G7VRD | **File › Liste e database › Aggiorna CALL3.TXT adesso** |
| `ALLCALL7.TXT` | JTDX | già nella beta8 |
| `cty.dat` | Country Files di Jim Reisert AD1C | condizioni in `cty.dat_copyright.txt` |
| `state_data.bin` | team JTDX | stati USA per locatore, GPLv3 |
| elenco utenti LoTW | ARRL | **File › Liste e database › Aggiorna CALL3.TXT e LoTW ogni giorno** |
| locatori G7VRD | G7VRD | **File › Liste e database › Completa i locatori mancanti con G7VRD** |
| report PSKReporter | Philip Gladstone N1DQ | servizio in rete |

Questi dati restano dei rispettivi autori.

## Dubbi ancora aperti

Sono punti scritti in `docs/PROVENIENZA.md`, punto 8, che IC8TEM deve ancora decidere. Nessun codice è stato cambiato
per questi motivi.

1. **Guida utente di WSJT-X** (CC BY-ND 4.0): due file ritoccati per NBMODES; si possono rimettere come nella beta8.
2. **`mshv/Hv_Lib_DirectX90c/dsound.h`**: intestazione di Microsoft arrivata con MSHV, non usata: conviene toglierla.
3. **File per macOS** di `mshv/`: senza autore né licenza, probabilmente di VU2CPL.
4. **Stile «YA-NEC»** (`style/*.png`) e **YA-GT** (dove stanno i file degli altri programmi, `NbmSettingsImport`):
   origine non scritta.
5. **ft8_lib**: se le tabelle LDPC fossero state anche copiate (e non solo verificate), servirebbe l'avviso MIT di YL3JG.
6. **Club Log**: conviene che NBMODES abbia una sua chiave API.
7. **SuperFox**: le tabelle del codice polare di IV3NWV dicono di essere concesse solo per WSJT-X. NBMODES le usa come
   fa MSHV (decisione di IC8TEM del 12/12); se IV3NWV lo chiede, si tolgono.

## Tabella riassuntiva

| Programma o codice | Autori | Licenza | Che cosa | Dove in NBMODES |
|---|---|---|---|---|
| WSJT-X 3.3.0-beta8 | K1JT, G4WJS, K9AN e WSJT Development Group | GPLv3 | codice copiato: tutto il programma di partenza | ovunque |
| Codice LDPC(174,91), CRC-14, BP+OSD | K9AN, G4WJS, K1JT | GPLv3 | codice copiato, invariato | `lib/ft8/`, `lib/ft8var/` |
| JTDX (ft8var, ALLCALL7, eQSL, state_data.bin) | UA3DJY, ES1JA, team JTDX | GPLv3 | già nella beta8 (ft8var, ALLCALL7, eQSL); state_data.bin: dati copiati | decoder FT8 multithread, stati USA |
| JTDX (comportamenti, rc9) | UA3DJY, ES1JA, team JTDX | GPLv3 | solo idee | colori, filtri, auto-sequenza, vista JTDX, voci 250-262 |
| Traduzioni di JTDX 2.2.160-rc9 | traduttori di JTDX | GPLv3 | codice copiato (testi) | `translations/` |
| JTDX-VU, mshv-macos-port | VU2CPL | GPLv3 | solo idee | TCI robusto |
| MSHV / MSHV-IC8TEM | LZ2HV / IC8TEM | GPLv3 | codice copiato | `mshv/`: modi MS, MSK144 di MSHV, decoder dei canali SDR |
| MSHV (comportamenti) | LZ2HV | GPLv3 | solo idee | Multi Answer, display dei ping, registro, voci 220-229 |
| Decodium (idee) | IU8LMC | GPL-3.0 | solo idee | voci 230-237 |
| MadModem | IZ6NNH | GPL-3.0 | codice portato | recupero del drift |
| ft8_lib | YL3JG | MIT | solo verifica delle tabelle | — |
| UHSDR | DL2FW | GPLv3 | codice portato | blanker MSK144 |
| WDSP | NR0V | GPLv2+ | solo idea | blanker MSK144 e pulsante NB2 |
| WSJT (ZAP) | K1JT e WSJT Development Group | GPLv3 | solo idea | pulsante ZAP |
| WSJT-Z | SQ9FVE e collaboratori | GPL-3.0 | solo idee | Caccia W&P+, tema Malva |
| F5UKW | F5UKW | — | solo idee | Caccia W&P+ |
| JTSkimmer | VE3NEA | GPL-3.0 | solo idee | voci 380 e 392-394, banda larga e SDR |
| AetherSDR | KK7GWY | GPLv3 | solo idee | pacchetto per l'assistenza, spot POTA |
| sBITX (firmware) | VU3EXH | non chiara | solo idee | voci 181-185: TX nel buco libero, CQ persi, ROS, maschera delle portanti |
| Linrad | SM5BSZ | — | solo idea (e formato UDP) | NB-smart, uscita I/Q |
| ic7610ftdi | DF7CB | MIT | protocollo | I/Q dell'IC-7610 |
| wfview, kappanhang (anche AetherSDR, S53ZO) | W6EL, M0VSE e coll.; HA2NON | GPLv3; MIT | protocollo come documentato | Icom LAN |
| FSK441-PLUS | GW4WND | MIT | solo idee | somma dei ping FSK441 (★) |
| Club Log Universal Listener | IK2JUB | MIT | solo idee | invio a Club Log |
| WaveLogGate | progetto Wavelog | — | solo idea | coda dei QSO per Wavelog/Cloudlog |
| SDRangel, rtl_tcp | F4EXB; osmocom | GPLv3; GPLv2 | programmi a parte, non inclusi | sorgenti SDR |
| Hamlib, Qt, FFTW, Boost | vedi «Librerie» | LGPL / GPLv2+ / BSL | librerie | — |
| QCustomPlot, QDarkStyleSheet | Eichhammer; Duquesnoy | GPLv3; MIT | già nella beta8 | grafici, tema scuro |
| Caratteri Inter | Rasmus Andersson e autori di Inter | SIL OFL 1.1 | caratteri inclusi | interfaccia |
| CALL3, cty.dat, LoTW, G7VRD, PSKReporter | DG2YCB, W7GJ, JTDX, AD1C, ARRL, G7VRD, N1DQ | dati | dati e servizi | liste e database |

## Tutto il resto è lavoro di IC8TEM

Tutto ciò che non è in questo capitolo è lavoro di **IC8TEM** (licenza GPLv3), scritto dal 26 novembre 2026 con l'aiuto
di Claude (Anthropic). Fra le parti principali: il Multi Answer a slot simultanei, la fase tardiva, la Caccia W&P+
(codice suo su idee di WSJT-Z), l'aggancio, l'Hound automatico, le viste e le disposizioni, i temi, i filtri, il TCI,
la ricezione da SDR e l'ascolto a banda larga, FT8 Activity, il Motore sensibile, i sottoprofili, l'adattamento ai PC
vecchi e le traduzioni.

L'elenco completo, file per file, con le licenze, i dubbi e il confronto con le regole sui nomi FT8 e FT4 è nel
documento **`docs/PROVENIENZA.md`** del sorgente.

> **Se trovi un tuo lavoro in NBMODES senza il giusto riconoscimento**, scrivi a IC8TEM: verrà corretto.

# Crediti

NBMODES-IC8TEM è un programma libero (GPL-3.0) di **IC8TEM**, basato su **WSJT-X 3.3.0-beta8** di K1JT, K9AN, G4WJS e del WSJT Development Group. Contiene codice e idee di altri programmi liberi, fra cui JTDX, MSHV, Decodium, MadModem, WSJT-Z e JTSkimmer, oltre a librerie e dati come Qt, Hamlib, FFTW, cty.dat (AD1C) e CALL3.TXT.

Chi ha realizzato cosa, per ogni modo digitale e per ogni pezzo preso da altri programmi, con autori e licenze, è spiegato nel capitolo «Provenienza del codice: chi ha fatto cosa». Lo stesso elenco è in **Aiuto › Informazioni su NBMODES-IC8TEM** e, file per file, in `docs/PROVENIENZA.md` del sorgente.

Tutto il resto è lavoro di **IC8TEM**, scritto con l'aiuto di Claude (Anthropic): fra l'altro Multi Answer a slot simultanei (idea uguale a quella di Hristo, LZ2HV), fase tardiva, Caccia W&P+, viste, filtri, TCI, temi, ricezione da SDR, FT8 Activity, Hound automatico e aggancio.

**Autori dei filtri della riga «Segnale»** (voce 467): per **NB2**, Warren Pratt, NR0V (WDSP), Hrisimir Hristov, LZ2HV (MSHV), Michael Wild, DL2FW (UHSDR); per **ZAP**, Joe Taylor, K1JT, e il WSJT Development Group (WSJT). Solo idee: il codice è scritto per NBMODES.

**Un grazie speciale** a Pierluigi, IK0NHT (ex IU0DHV); Giuseppe, IK7FPV; Johan, IW2DNI; Fabio, IZ7NLJ.

**Grazie ai tester**: Davide, IU2SLB; Erwin, DK5EW; Davide, IW1DQS; Tamara, IU1TKT; Ivan, IZ0JNY; Cristian, IU6PPX; Giuseppe, IT9FTP; Luigi, IZ8DSX; Simona, IU5HIU (prove e programmi su Linux); Giacobbe, IC8FAX; Claudio, IU8RYQ; Mario, IU1DOF; Mauro, IK0CHU; Emiliano, IK3BNO; Luca, IK5AEQ; Simone, IZ0BTV; Angelo, IK3JLT; Francesco, IZ7AUH; Carmelo, IT9RWB; Maurizio, IU1MJS; Claudio, IV3DXW; Paolo, IW1ACL; Fabrizio, IZ1DNQ; Gaetano, IK0LYL; Gianni, IU8MHG; Stefano, IK2JUG; Salvo, IT9SVJ; Oreste, IZ8EDJ; Luca, IZ5MMT; I2SVA; Rick, DV6YDG; Carlo, IZ1KGY; Massimo, I5MZY; Felipe, CE3SX; Paolino, IK6BFH; IK4ICZ; Steffen, DD0VF; Davide, IZ8ESX; Francesco, IK0XBX; Andrea, IW0QOX; Mario, IC8AIK.

**Idee per il QO-100**: PA1HD (frequenza RX nel log calcolata con l'audio RX, frequenza TX nella finestra Log QSO, contatore dei QSO e dei quadrati per modo; idee riscritte per NBMODES).

E a tutti i radioamatori che provano le versioni di collaudo e mandano i loro registri.
