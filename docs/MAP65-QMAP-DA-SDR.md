# MAP65 e QMAP da un ricevitore SDR (voce 565)

IC8TEM, 22/12: «poi ho ancora sempre da inserire sdrplay, le extio, ic7610 per uso di map65 e qmap».

NBMODES riceve l'I/Q dal ricevitore, ne prende 96 kHz attorno alla frequenza scelta e li manda a MAP65 e a QMAP nel formato
di rete di Linrad. Tutto si sceglie da un posto solo: *Strumenti › MAP65 / QMAP dall'SDR…*.

Quella finestra ha le sue impostazioni (`NBM/Map65/*`): la sorgente SDR della ricezione normale (`NBM/Sdr/*`) non cambia mai. Il
ricevitore si apre quando MAP65 o QMAP è aperto e si chiude circa 10 secondi dopo che sono stati chiusi tutti e due; la scheda
audio della radio intanto non si ferma. NBMODES apre un ricevitore alla volta: chi riceve già da un SDR, mentre MAP65 o QMAP è
aperto usa quello scelto nella finestra.

**Nessun ricevitore vero è stato collegato.** «Provato» vuol dire: ricevitore finto (con le DLL o i server finti dei test),
segnali Q65 e JT65 generati, motore vero di NBMODES, rete vera, programmi veri. Lo si è fatto solo su Windows a 64 bit; sugli
altri sistemi il codice è lo stesso, ma la prova la devono fare i tester.

## Voce 813 (29/12): più ricevitori, finestra all'avvio, due polarizzazioni

IC8TEM: «voglio implementare quanti più sdr in map65 e qmap», «sia in map65, sia in qmap deve partire un popup con la fonte scelta e
l'assegnazione della polarizzazione», «devi mantenere la compatibilità con linrad».

- **Ricevitori nuovi**: RTL-SDR, Airspy R2 e Mini, Airspy HF+ e HackRF con la libreria del produttore; SoapySDR (Lime, Pluto, USRP, bladeRF);
  HPSDR protocollo 1 (Hermes-Lite 2, ANAN, Red Pitaya). Le librerie si caricano se ci sono: nei pacchetti non entra niente di nuovo.
- **Due canali** sullo stesso orologio: RSPduo, SoapySDR, HPSDR, scheda audio a 4 ingressi. Escono nel formato di Linrad a due ricevitori
  (`userx_no` = -2, 87 campioni per pacchetto, un solo guadagno per i due). Il flusso a un canale non è cambiato.
- **Finestra all'avvio** (`widgets/NbmIqSource.*`), uguale nei due programmi. Di serie è la rete, cioè Linrad: Start e si parte come prima.
  `--no-popup` la salta, per le prove.
- **Senza NBMODES aperto** il ricevitore lo tiene `nbmodes --iq-source` (`Audio/NbmIqSourceServer.*`), senza finestre: uno solo per i due
  programmi, sulle porte 50024 (QMAP) e 50025 (MAP65), chiuso 3 secondi dopo l'ultimo programma. NBMODES resta su 50004 e 50005.
- **Polarizzazione in ricezione** (`Network/LinradPolarization.hpp`): MAP65 può scambiare i due canali, QMAP prende il primo, il secondo, la
  somma o la differenza. Vale anche per Linrad a due canali. I pacchetti a un canale passano intatti.
- **ExtIO**: regolazioni conservate da NBMODES (un file per DLL), attenuatore, guadagno e AGC dalla nostra finestra se la DLL li offre, errori
  della DLL nella nostra finestra, DLL a 64 bit fuori dal processo con `nbm-extio64.exe`.

**Nessun ricevitore vero collegato**, nemmeno qui: solo librerie, schede e server finti. Da provare coi tester:

1. Ogni ricevitore nuovo: si apre, frequenza di una stazione nota, livello del rumore, cavo staccato e riattaccato.
2. **HPSDR**: il verso dello spettro. Viene da descrizioni pubbliche, non da una scheda vera. Le uscite dei filtri N2ADR della Hermes-Lite 2
   restano a 0, perché possono comandare un lineare: guardare se così si riceve bene.
3. **RSPduo** e due antenne vere, con «Find Delta Phi». Con SoapySDR e Red Pitaya la fase è stabile solo se i due ingressi hanno lo stesso
   oscillatore, e NBMODES non può saperlo: sulla Red Pitaya può cambiare a ogni cambio di frequenza.
4. **RTL-SDR Blog V4**: può volere la librtlsdr del suo produttore.
5. PC con 2 core: togliere campioni costa sul PC di prova (i7-7700) il 3 % di un core a 2,5 MS/s e il 13,5 % a 10 MS/s.
6. **Bias-tee**: NBMODES non lo accende mai. Rifiuta gli argomenti SoapySDR che lo nominano, e delle DLL ExtIO non conserva né rimette le
   regolazioni la cui descrizione parla di «bias» o di alimentazione dell'antenna. Se una DLL lo riaccende da sé, o se un altro programma
   lo ha lasciato acceso su una RTL-SDR, NBMODES non lo tocca.
7. Compilazione su Linux, Mac e Windows a 32 bit prima di pubblicare: il popup è in comune fra MAP65 e QMAP, quindi se non si compila si
   ferma il pacchetto, e saltare QMAP non basta.

## La tabella vera

| Ricevitore | Windows 64 bit (provato) | Windows 32 bit (da provare) | Linux (da provare) | macOS (da provare) |
|---|---|---|---|---|
| **SDRplay** (tutta la famiglia RSP) | MAP65 sì, QMAP sì. Serve la API SDRplay 3.x | MAP65 sì, QMAP sì, con la API a 32 bit | MAP65 sì, QMAP sì, con la API 3.x per Linux | MAP65 sì, QMAP sì, con la API 3.x per Mac |
| **DLL ExtIO** | MAP65 sì, QMAP sì. DLL a 64 bit col ponte `nbm-extio64.exe`, a 32 bit con `nbm-extio32.exe` | MAP65 sì, QMAP sì, DLL a 32 bit col ponte | no: le ExtIO sono DLL di Windows | no |
| **IC-7610** ([USB 2]) | MAP65 sì, QMAP sì. Serve il pacchetto USB I/Q di Icom | MAP65 sì, QMAP sì, stesso pacchetto | MAP65 sì, QMAP sì, solo PC x86_64 | MAP65 sì, QMAP sì, con la libreria del sito FTDI |
| **TCI** (SunSDR, ExpertSDR) | MAP65 sì, QMAP sì | MAP65 sì, QMAP sì | MAP65 sì, QMAP sì | MAP65 sì, QMAP sì |

- **MAP65 e QMAP** sono in tutti gli installatori, accanto a NBMODES. Fino alla 1.12.0 QMAP c'era solo in quello di Windows a 64
  bit: gli altri lo saltavano (`WSJT_SKIP_QMAP=ON`) dalla prima versione, senza un motivo scritto. Vedi «QMAP in tutti i pacchetti».
- Prima della voce 565 i due programmi si potevano aprire solo dalla cartella di installazione, senza un collegamento.
- Per la stessa strada passano anche rtl_tcp (chiavette RTL-SDR), SpyServer e le schede audio stereo, da 96 kS/s in su.
  KiwiSDR e SDRangel no: sono troppo stretti.

## QMAP in tutti i pacchetti (voce 706)

IC8TEM ha chiesto QMAP anche nei pacchetti di Windows a 32 bit, Linux, Arch e Mac. Non c'era un ostacolo: WSJT-X lo compila già per
Linux e Mac. Solo a 32 bit su Windows non risulta provato da nessuno. **Quei pacchetti si compilano solo su GitHub, il giorno della
pubblicazione**: fino ad allora vale quello che si è potuto controllare qui, su Windows.

| Dubbio | Controllo fatto il 22/12 | Esito |
|---|---|---|
| Codice a 32 bit | compilati a 32 bit i 61 file Fortran e i 31 C++ di QMAP | nessun errore e nessun avviso |
| Memoria in comune fra C++ e Fortran, e con NBMODES (`mem_qmap`) | confrontati i posti dei dati a 32 e a 64 bit | uguali |
| 850 MB di RAM in un programma a 32 bit | programma di prova a 32 bit con gli stessi 679 MB fissi, più altri 170 | parte, e avanzano 1,2 GB di indirizzi (3,3 su Windows a 64 bit) |
| Decoder senza OpenMP: in quei pacchetti QMAP usa quella variante, in quello a 64 bit no | `test_nbm_iq_qmap` rifatto con la variante senza OpenMP, cinque ricevitori finti, a 64 bit | 15 messaggi su 15. Manca il blocco di OpenMP sulla preparazione delle FFT, ma non serve: la cascata prepara le sue al primo spettro, prima che parta il decoder |
| Avvio | QMAP coi sorgenti di adesso aperto come fa NBMODES, su Windows a 64 bit e senza schermo | in ascolto dopo un secondo |
| Pila del decoder: il Mac dà 512 KB, Windows 2 MB | decoder provato con pile sempre più piccole | gliene bastano 208 KB. Ora ne ha 16 MB, come NBMODES (voce 551) |
| Librerie | elenco di quelle che usa | nessuna nuova: sono già nei pacchetti per NBMODES e MAP65 |

**Di quanto crescono.** Stima: QMAP per Windows a 64 bit compresso col metodo di ogni pacchetto; per Linux e Mac in proporzione a MAP65
nei pacchetti della 1.9.0. La misura vera esce dalla run.

| Pacchetto | QMAP in più |
|---|---|
| Windows 64 bit, installatore e aggiornamento | niente: c'era già |
| Windows 32 bit, installatore (104,5 MB nella 1.12.0) | 0,6 MB |
| Windows 32 bit, aggiornamento (126,8 MB; limite 209,7) | 0,8 MB |
| Linux .deb / AppImage | 0,4 / 0,5 MB |
| Arch .pkg.tar.zst / portatile | 0,4 / 0,5 MB |
| Mac .dmg | 0,5 MB |

**Da guardare nelle run**, il giorno della pubblicazione. I pacchetti si caricano prima delle prove: ci sono anche se una prova è rossa.

1. In cima alla run, gli avvisi. «Pacchetto SENZA QMAP» vuol dire che QMAP non si è compilato e che NBMODES è uscito senza: gli errori sono
   nel registro della compilazione. Se manca MAP65, invece, la run si ferma prima di fare il pacchetto.
2. Passi «Prove di QMAP su Linux» e «Prove di QMAP sul Mac»; per la 32 bit la fine di «Prove a 32 bit con Wine». Il QMAP del pacchetto si
   apre come fa NBMODES e deve mettersi in ascolto (`.github/scripts/prova-avvio-qmap.sh`); poi cinque ricevitori finti fino al suo
   decoder vero, pacchetti di rete persi, opzioni di avvio e memoria in comune. Per Arch c'è solo la compilazione.
3. Se nella 32 bit manca solo «W1AW W9XYZ» e il registro dice «decoder» oltre 16000 ms, non è un guasto: QMAP dopo 16 secondi smette di
   cercare, e quella macchina è lenta.

**Se QMAP non si compila** su un sistema, lo script riprova da solo senza (`.github/scripts/compila-qmap.sh`) e il pacchetto di NBMODES esce
lo stesso. Su 32 bit, Linux e Mac il passo delle prove di QMAP resta rosso, per farlo vedere; su Arch c'è solo l'avviso.

**Se si compila ma non funziona**, si spegne con una riga sola, in cima allo script di quel sistema: `WSJT_SKIP_QMAP: 'ON'` nei tre workflow
(`nbmodes-win32.yml`, `nbmodes-linux.yml`, `nbmodes-macos.yml`), `_skip_qmap=ON` nei due PKGBUILD. Controlli e prove si regolano da soli.

In tutti e due i casi vanno corretti la tabella qui sopra e il manuale. La finestra no: senza il programma il pulsante resta spento.

**PC vecchi (Windows 7 a 32 bit, 4 GB, 2 core).** QMAP occupa circa 850 MB quando lavora e 85 appena aperto; se non lo si apre, niente. A
32 bit i conti tornano (tabella qui sopra), quindi resta nel pacchetto. Ma la prova è stata fatta su Windows 10 a 64 bit: su un Windows 7 a
32 bit vero non l'ha provato nessuno, e nemmeno la velocità del decoder su un processore così (oltre i 16 secondi salta dei segnali). Con
4 GB conviene non aprire MAP65 e QMAP insieme.

## Cosa non andava prima

L'uscita I/Q esisteva dalla voce 394, ma non era mai stata provata con i decoder veri. Il verso dello spettro era giusto per
tutti e due i programmi. Non andavano:

| Difetto | Effetto | Ora |
|---|---|---|
| Guadagno fisso | con un ricevitore dal rumore basso (IC-7610, TCI) MAP65 perdeva tutti i Q65 e i misuratori stavano a 0 dB | livello automatico sul rumore, fermo durante il minuto |
| Tempi | ricevitore fermo o pacchetti persi spostavano tutto il resto del minuto: nessuna decodifica | si resta in passo con l'orologio e quello che manca è silenzio. Lo fanno anche MAP65 e QMAP quando perdono pacchetti |
| Centro non a kHz interi | MAP65 e QMAP mostravano le stazioni fino a 500 Hz fuori posto | centro sempre al kHz intero |
| Riga dello zero dell'SDR | cadeva in mezzo alle stazioni | il ricevitore si mette da solo con lo zero fuori dai 90 kHz |
| Campionamento a 96 kS/s | bastava un centro non al kHz intero per restare «fuori banda» | tolleranza di 2 kHz |
| Una porta sola | con due programmi aperti i pacchetti arrivavano a uno solo | due porte: 50004 per QMAP, 50005 per MAP65 |
| Monitor spento | l'uscita si fermava | continua |
| Correzione Doppler (IC-7610) | la radio si sposta e MAP65 e QMAP mostravano le stazioni spostate della correzione | se ne tiene conto |
| Ritorno da QMAP | i MHz si prendevano dalla radio: con la radio su un'altra banda, spot e clic sbagliati | si prendono dall'uscita I/Q |

## Quanto si vede

Aperti da NBMODES per la prima volta, MAP65 e QMAP mostrano 90 kHz. Decodificano solo la banda che mostrano: se «Span» era già
salvato più stretto (di serie è 60 kHz) resta com'era, e va portato a 90 a mano.

NBMODES manda la banda intera fino a 46 kHz dal centro. MAP65 ha decodificato segnali fino a ±43,6 kHz. QMAP ne decodifica da
−44 a +43 kHz: è un limite suo, uguale con Linrad.

## Transverter

L'IC-7610 riceve fino a 60 MHz: per i 144 MHz e oltre serve il transverter. L'SDRplay ci arriva diretto. L'oscillatore del
transverter (frequenza vera − frequenza della radio, per esempio 116 MHz per il 144/28) si scrive nella finestra, una volta
per banda; se è già nelle Impostazioni di NBMODES si riempie da solo. MAP65 e QMAP ricevono la frequenza vera. Con l'IC-7610
NBMODES può stare sui 28 MHz della radio, sui 144 MHz col transverter nelle Impostazioni, o sui 144 MHz detti dalla radio stessa:
provati tutti e tre, la frequenza esce giusta.

Se nella finestra c'è un ricevitore diverso da quello di «Sorgente SDR in ricezione», finché MAP65 o QMAP è aperto vale per tutto
NBMODES anche l'oscillatore della finestra (voce 636): con quello dell'altro ricevitore si restava sordi e «Fuori banda». Mentre
NBMODES trasmette, a MAP65 e QMAP arriva silenzio al posto del proprio segnale, anche col transverter scritto solo nella finestra
(voce 635).

## L'SDR sull'uscita IF della radio (voce 821)

IC8TEM, 29/12: «dove usi una EXTIO che si collega ad un SDR che viene dichiarato come sintonizzato sulla IF della radio, questo lo
accerti nel popup iniziale», e «lo stesso si muoverà con la sintonia della radio: non creiamo imbarazzi, ma seguiamo senza fare
intoppi».

Si sceglie con «Il ricevitore è collegato a»: antenna o transverter, oppure uscita IF della radio, con la IF in MHz e lo spettro
invertito. La risposta vale per quella DLL o quel ricevitore e non si chiede più (`NbmSource/IfTap/*` e `NBM/Map65/IfTap/*`).

- **L'SDR sta fermo sulla IF** e non va mai sulla banda. La frequenza al centro è quella della radio, dal CAT, col transverter e la
  correzione Doppler. Conti in `Audio/NbmIfTap.hpp`.
- **La radio si sposta di poco** (2-5 kHz, secondo il campionamento): il centro resta e lo scarto si recupera da solo. **Di più**: centro
  nuovo subito, al massimo quattro volte al secondo. MAP65 e QMAP mettono a silenzio quello che avevano già ricevuto in quel periodo, che
  era di un'altra frequenza (`Network/LinradCentre.hpp`). Con Linrad non cambia niente.
- **Che cosa si accerta**: dove sta davvero il ricevitore, se lo dice (`GetHWLO` delle DLL), se la IF ci sta dentro, se la radio risponde.
  **Che cosa no**: dove va il cavo e se lo spettro è invertito. La finestra lo scrive.
- **La radio non risponde**: si continua con l'ultima frequenza e si scrive nella finestra. Qui, al contrario dell'IC-7610, l'invio non si
  ferma: MAP65 può mandare a PSK Reporter spot sbagliati finché il CAT non torna.
- **Senza NBMODES** la frequenza della radio si scrive a mano nel popup, e la trasmissione non si vede.
- Ricezione principale, secondo canale e banda larga dallo stesso SDR si spengono finché MAP65 o QMAP è aperto: lo sposterebbero.
- **Limite**: la frequenza arriva dal CAT, fino a circa un secondo dopo. L'I/Q di quel momento ha ancora la frequenza di prima.

Da provare con una radio e un SDR veri: stazione nota al suo posto, verso dello spettro, manopola girata a metà periodo.

## L'IC-7610 e il CAT

Dove sta l'IC-7610 NBMODES lo sa solo dal CAT. Finché la radio non risponde NBMODES non manda niente a MAP65 e QMAP e la finestra lo
dice in rosso: MAP65 segnala da solo a PSK Reporter, di serie, e gli spot uscirebbero sulla frequenza sbagliata (è la regola della
voce 579). Il ricevitore resta aperto e l'invio riparte da solo quando la radio risponde. Con la radio «None» vale la frequenza
scritta in NBMODES: si manda, e la finestra avvisa che può essere sbagliata. Col TCI il centro lo dice il server (`dds`): si aspetta
che arrivi.

## Le DLL ExtIO a 32 bit: il ponte

Quasi tutte le DLL ExtIO sono a 32 bit, e un programma a 64 bit non le può caricare. NBMODES a 64 bit le apre con un piccolo
programma a 32 bit, `extio32\nbm-extio32.exe` (16 KB, scritto per NBMODES), che gli passa l'I/Q in locale, senza rete e senza file.
Non c'è niente da scegliere: NBMODES guarda la DLL e decide da solo.

- Se la DLL va in errore si chiude solo il ponte: NBMODES resta aperto e lo dice. Per riprovare si preme di nuovo «Apri MAP65» o «Apri
  QMAP», anche se il programma è già aperto.
- La DLL si apre e si chiude in secondo piano, anche quella a 64 bit: la ricezione di NBMODES non aspetta. Se dopo 30 secondi non
  ha risposto NBMODES lo dice.
- Se NBMODES si chiude, il ponte si chiude da solo entro mezzo secondo (al massimo 4 secondi se la DLL è bloccata).
- Una DLL **a 64 bit** ha dal 29/12 (voce 813) il suo ponte, `extio64\nbm-extio64.exe`. Se manca o non parte la DLL si apre dentro
  NBMODES, come prima: se allora si blocca, per riaprirla si riavvia NBMODES.
- A 2 MS/s il ponte usa meno dell'1 % di un core (i7-7700) e 7 MB di RAM. In prova nessun campione perso o fuori posto.
- Formati: interi a 8, 16, 24 e 32 bit e virgola mobile a 32 bit. I tipi 1, 2 e 4 (le ExtIO che usano la scheda audio) no: per quelle
  si sceglie «Scheda audio stereo».
- Le regolazioni della DLL le conserva NBMODES (voce 813), se la DLL le sa dare con `ExtIoGetSetting`.
- È un programma piccolo e senza firma: un antivirus può bloccarlo. NBMODES in quel caso dice che il ponte non è partito.

## Quando si apre il ricevitore

- **Solo se c'è chi ascolta** (voce 640): QMAP sulla porta 50004 o MAP65 sulla 50005, le porte con cui li apre la finestra. NBMODES
  guarda quale programma tiene la porta: Windows può darle anche ad altri. MAP65 aperto a mano per Linrad sta di serie sulla 50004 e
  non conta. QMAP sta sulla 50004 anche con Linrad: chi torna a Linrad toglie la spunta a «Manda l'I/Q». Chi ha acceso l'uscita nella
  1.12 e non ha mai usato la finestra li apre a mano come prima, su una porta qualsiasi delle due. Su Linux e Mac non si può sapere di
  chi è la porta: basta che sia occupata.
- **Mai mentre NBMODES trasmette** (voce 634): si apre o si chiude appena finisce, e la finestra lo dice.
- **In ricezione l'audio della radio non si ferma** (voce 707): SDRplay, IC-7610 e DLL ExtIO si aprono e si chiudono in secondo piano,
  anche se ci mettono qualche secondo. Prima l'audio si fermava con loro, e il periodo in corso si poteva perdere. Chi riapre subito
  aspetta che la chiusura di prima sia finita.
- **Se il ricevitore non risponde** NBMODES lo dice dopo 30 secondi. Chiudendo NBMODES lo si aspetta al massimo 3 secondi e mezzo.
- **Se il ricevitore si ferma** (voce 632: DLL caduta, cavo dell'SDRplay staccato) la finestra dice il motivo in rosso. «Apri MAP65» o
  «Apri QMAP» lo riapre, anche a programma già aperto.
- **Un MAP65 solo** (voce 639, Windows): se ce n'è già uno aperto a mano su un'altra porta il pulsante non ne apre un secondo. I due
  si rovinerebbero le decodifiche a vicenda, perché usano lo stesso blocco di memoria.
- MAP65 e QMAP aperti da qui non si tengono più la porta seriale della radio (Linux) né il registro di NBMODES (Windows): voce 641.

## Quello che torna a NBMODES

QMAP scrive le sue decodifiche nella memoria condivisa `mem_qmap`: NBMODES le legge nel modo Q65 e le mostra in «Stazioni Attive».
Provato coi programmi veri fino alla memoria condivisa: tutte le decodifiche di QMAP ci arrivano con la frequenza giusta (errore fra −2
e +1 Hz). La riga in «Stazioni Attive» resta da guardare con NBMODES aperto. MAP65 non rimanda niente a NBMODES.

Il clic su una stazione e Ctrl+clic nella cascata di QMAP portano la radio sulla frequenza giusta anche se NBMODES sta sui 28 MHz del
transverter e l'oscillatore è scritto solo nella finestra (voci 633 e 638). Il secondo clic accende la TX solo se la radio ha
accettato la frequenza (voce 637).

## Quanto campionamento, CPU e RAM

I due programmi usano 90 kHz: 192 kS/s bastano e lasciano fuori la riga dello zero. La finestra propone il valore più basso che
basta. Lavoro dell'uscita I/Q di NBMODES su un i7-7700, un solo core:

| Campionamento | CPU dell'uscita I/Q |
|---|---|
| 96 kS/s | 1,8 % |
| 192 kS/s | 2,3 % |
| 384 kS/s | 2,7 % |
| 1,92 MS/s (IC-7610, fisso) | 5,9 % |
| 2,4 MS/s | 7,4 % |

A 192 kS/s la fetta per i due programmi sta fra +2 e +92 kHz dal centro del ricevitore, che arriva a ±96. Se il filtro del ricevitore
taglia prima del bordo, le stazioni da quella parte arrivano più deboli: in quel caso basta scegliere 384 kS/s.

**Catena intera coi programmi veri**: ricevitore finto, NBMODES, rete, MAP65 e QMAP aperti insieme. PC di prova i7-7700 tenuto al 100 %
da altre compilazioni; CPU media in percentuale di un solo core.

| Catena | MAP65 | QMAP | NBMODES |
|---|---|---|---|
| TCI a 192 kS/s | 6 messaggi su 6, 14 % | 6 su 6, 17 % | 2,5 % |
| TCI a 384 kS/s | 9 su 9, 13 % | 9 su 9, 16 % | 5,6 % |
| 1,92 MS/s, due soli core per tutti | 12 su 12, 15 % | 9 su 9, 23 % | 8 % |
| 1,92 MS/s, due soli core occupati anche da altri programmi | 8 su 8, 12 % | **4 su 6**, 19 % | 8 % |

- Nessun pacchetto perso (185.763 nelle due prove TCI).
- **RAM**: MAP65 1,27 GB, QMAP 0,85 GB, la parte di NBMODES 38 MB.
- **Decodifica**: MAP65 usa un core intero per 10-15 secondi, dal secondo 52; QMAP da 1 a 6 secondi, quattro volte al minuto.
- QMAP smette di decodificare dopo un certo tempo di orologio: se i processori sono già pieni perde stazioni (ultima riga).

**PC con 2 core e 4 GB: un programma alla volta.** Un processore di 10 anni fa fa lo stesso lavoro nel doppio del tempo o più: è un conto,
non una prova fatta su quel PC.

## Due polarizzazioni con l'RSPduo (FATTA con la voce 813)

Questa era la valutazione, prima di farla. L'RSPduo in «dual tuner» dà due flussi sullo stesso orologio, fino a 2 MS/s per ricevitore, e MAP65 sa già leggere due
ricevitori dalla rete di Linrad e trovare la fase («Find Delta Phi»). Mancano: il modo doppio nel motore SDRplay, un secondo flusso
fino all'uscita I/Q (stesso guadagno per i due canali) e una casella nella finestra; QMAP deve continuare a riceverne uno solo.
Stima: 2-3 giorni di lavoro, più la prova con un RSPduo e un'antenna a due polarizzazioni.

## Da provare con i ricevitori veri

Nessuna di queste prove trasmette. Per ognuna: aprire MAP65 o QMAP dalla finestra, guardare la riga in basso («In funzione», rumore,
pacchetti al secondo: devono essere circa 552) e confrontare la frequenza di una stazione nota.

**IC8TEM**

1. **QMAP e Stazioni Attive**: NBMODES in Q65 e QMAP aperto dalla finestra; la stazione compare in *Accessori › Finestre › Stazioni
   Attive*, con un clic solo la radio va sulla frequenza giusta. Il secondo clic trasmette.
2. **SDRplay RSP1** sui 144 MHz (diretto e dopo il transverter 144/28): livello del rumore, riga dello zero fuori dalla cascata, nessun
   segnale doppio, rumore uguale fino al bordo della cascata a 192 kS/s, CPU del servizio SDRplay. NBMODES adesso chiede alla API i filtri
   per segnali larghi (`wideBandSignal = 1`), come fa SoapySDRPlay3: vale per tutti gli usi dell'SDRplay, anche la ricezione normale.
   Poi staccare il cavo USB con MAP65 aperto: la finestra lo dice in rosso; riattaccato, «Apri MAP65» lo riapre.
3. **SunSDR in TCI** a 192 e 384 kS/s: spostare il DDS e guardare che la finestra avvisi quando il centro non basta più.
4. **Una DLL ExtIO a 32 bit** qualsiasi col suo ricevitore: apertura (certe DLL caricano prima il firmware), casella «Finestra della
   DLL», livello del rumore, cambio di campionamento, chiusura e riapertura (il driver non deve restare occupato), e NBMODES che resta
   aperto se si stacca il cavo. Se si può, anche su Windows 7 e con la versione a 32 bit di NBMODES.
5. **MAP65 e QMAP insieme** su un PC vecchio: i processori non devono restare al 100 % per tutto il minuto.
6. **L'audio della radio** (voce 707): mentre si riceve in FT8, aprire e chiudere MAP65 un paio di volte (il ricevitore si chiude dieci
   secondi dopo). Il periodo in corso si deve decodificare come gli altri. Il registro dice quanto ci ha messo il ricevitore: «SDR:
   sdrplay aperto in … ms» e «chiuso in … ms».

**Chi ha Windows a 32 bit, Linux o Mac** (voce 706)

1. **Apri QMAP** dalla finestra: si apre e la riga accanto dice «Aperto», la cascata si muove, le stazioni si decodificano e, con NBMODES in
   Q65, compaiono in *Stazioni Attive*. Guardare anche la RAM: circa 850 MB.

**IK0NHT**

1. **IC-7610 dalla [USB 2]** in 50 MHz: MAP65 e QMAP aperti, frequenza di un beacon o di un generatore, percentuale di I/Q ricevuta nel registro.
2. **IC-7610 col transverter**: scrivere l'oscillatore e controllare la frequenza mostrata.
3. **Sintonia**: spostare il Main di qualche centinaio di kHz (la frequenza mostrata non cambia), poi di oltre 914 kHz (avviso in rosso).
4. **Doppler**: con la correzione di NBMODES accesa, la stazione resta ferma nella cascata di MAP65.
5. **CAT scollegato**: MAP65 e QMAP non ricevono più niente e la finestra lo dice in rosso; ricollegato, riparte da solo.
