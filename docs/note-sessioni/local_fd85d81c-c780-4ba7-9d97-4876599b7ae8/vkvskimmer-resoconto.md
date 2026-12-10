# VKVSkimmer di F5VKV: resoconto per IC8TEM (5/12/2026)

Ricerca solo in rete, nessun programma scaricato o installato, niente scritto su siti. Pagine lette il 5/12/2026; elenco delle fonti in fondo.

## 1. In breve

- **Cos'è**: due skimmer gratuiti e in tempo reale, uno per il **CW** (`VKVSkimmer_CW.exe`) e uno per l'**RTTY** (`VKVSkimmer_RTTY.exe`). Decodificano tutti i segnali della banda ricevuta e pubblicano come spot i nominativi che sentono. L'autore è Fabio Roccatagliata, F5VKV (Beausoleil, Francia).
- **Sistema e licenza**: solo Windows a 64 bit, interfaccia nel browser. Niente licenza, registrazione o scadenza; si sostiene con donazioni su Ko-fi. Il programma non è firmato digitalmente e la FAQ avverte che gli antivirus possono segnalarlo.
- **Età**: è giovanissimo. La prima versione pubblica, la 1.5.18, è del 17/11/2026; l'ultima, la 1.5.26, è dell'1/12/2026. Sono 8 versioni in due settimane.
- **Modi**: soltanto CW e RTTY (FSK con più segnali, polarità normale e inversa). **Niente FT8/FT4 né altri modi digitali.** Si può anche ascoltare in USB/LSB/AM/FM, ma solo per l'audio: questo non produce spot.
- **Comunità**: non ho trovato discussioni su groups.io, Reddit, QRZ forums o eHam, né video su YouTube. Fuori dal sito dell'autore c'è solo l'articolo di rtl-sdr.com (novembre 2026, zero commenti). Le prove sul campo fatte da altri, quindi, ancora non esistono.

## 2. Come funziona

### Ricevitori
- **Icom IC-7610 e IC-7760**: I/Q diretto via USB 3 a 64 bit, con il driver FTDI D3XX del pacchetto Icom «USB I/Q Package for HDSDR» (`FTD3XX.dll` è incluso). Non servono ExtIO, HDSDR o cavo audio virtuale. Il programma copre circa 1,9 MHz di «Whole IQ», sintonizza con il CI-V, usa i ricevitori MAIN e SUB e ha una protezione durante la trasmissione. L'IC-7610 richiede il firmware 1.20 o successivo. CW e RTTY non possono usare insieme lo stesso Icom.
- **Uscita IF degli Icom** tramite il codec audio USB della radio, circa 15 kHz attorno alla sintonia (IC-7300, IC-7610, IC-9700, IC-705).
- **RTL-SDR** con rtl_tcp e campionamento diretto in HF; **SDRplay** con API 3 (RSP1/1A/1B/2/dx/duo).
- **SunSDR/ExpertSDR3** come client TCI (beta, dalla 1.5.26): 192 kHz di campionamento danno circa 160 kHz di banda.
- **Scheda audio**: audio di qualsiasi radio oppure I/Q stereo.
- **CAT con Hamlib** tramite rigctld su 127.0.0.1:4532 (dalla 1.5.26, solo per gli ingressi da scheda audio). Il sito dice che il programma «never transmits».
- La banda analizzata è divisa in segmenti, impostati nel file INI (per esempio `20m = 14000-14070`).

### Decoder e reti neurali
- **CW**: il decoder principale è una rete neurale della famiglia **DeepCW** di VE3NEA (licenza MIT, eseguita con ONNX Runtime). Un **decoder Viterbi** classico dà un **secondo parere**. Per correggere un nominativo servono tre cose insieme: ripetizione, accordo fra i due decoder e confidenza sui caratteri diversi.
- **Profili di CPU**: AUTO, LIGHT e MAXIMUM. Il profilo LIGHT è consigliato per i PC vecchi. Fra le opzioni avanzate ci sono le modalità di prova DEEPCW, DEEPCWN, NORMAL, STRONG, AGGRESSIVE e LUDICROUS.
- I filtri NR e NB agiscono solo sull'audio d'ascolto, non sulla decodifica.
- Il sito non indica requisiti minimi di CPU o RAM. La guida PDF (2,5 MB) ne parla forse, ma qui non sono riuscito a estrarne il testo.

### Controllo dei nominativi
Il percorso dichiarato ha sei passi: I/Q → rilevamento → decodifica → **convalida** → **controllo incrociato** → spot.
- **Convalida**: struttura del nominativo, prefisso in **cty.dat**, **Super Check Partial** (MASTER.SCP) e ruolo della stazione. cty.dat e MASTER.SCP si **aggiornano da soli ogni giorno** se c'è internet.
- **Portatili**: il prefisso deve esistere davvero. `XYZ/F5VKV` viene bloccato, non corretto; suffissi come `/P` sono accettati.
- **Ruolo della stazione**: CQ, TEST, UP oppure QSO, ricavato da ciò che la stazione trasmette. Con il valore predefinito `spot_mode = cq` si segnalano solo le stazioni sentite chiamare negli ultimi 3 minuti, non chi sta solo rispondendo in un QSO. Il ruolo CQ/TEST resta valido fino a 10 minuti.
- **RBN come riferimento** (facoltativo, `rbn_reference = yes`): il programma legge gli spot della RBN e così **conferma, trattiene o scarta** un candidato locale, ma **non crea né riscrive mai** un nominativo. Le regole:
  - un nominativo sentito da almeno 2 skimmer RBN sulla stessa frequenza esce subito;
  - un nominativo troncato viene scartato se la RBN conferma bene uno simile (F5VK scartato quando la RBN sente F5VKV);
  - senza conferma RBN il nominativo aspetta fino a `rbn_reference_hold_sec` (5 s);
  - nella finestra RUN il controllo con la RBN non si fa.
- **Limite alle ripetizioni**: la stessa stazione si risegnala al massimo ogni 5 minuti se resta sulla stessa frequenza (CW entro 200 Hz, RTTY entro 300 Hz), prima se cambia ruolo. Verso la RBN si ripete dopo 10 minuti (da 1 a 120).
- **SNR** (dalla 1.5.26): misurato solo mentre il tasto è abbassato, rispetto al rumore in 500 Hz. Lo spot riporta la mediana delle ultime misure (circa 45 s), come fanno CW Skimmer e la RBN.
- Mentre il nominativo non è ancora pubblicato, nella lista compare un'etichetta grigia con «?».

### Cluster telnet locale, RBN e integrazioni
- **Il programma fa da cluster** con tre flussi su porte separate:

  | Programma | Spot | Flusso HEARD (tutti i nominativi confermati) | RUNNER (solo per il log) |
  |---|---|---|---|
  | CW | 7300 | 7310 | 7320 |
  | RTTY | 7301 | 7311 | 7320 o 7321 (il sito non è coerente) |

  Le righe hanno il formato standard: `DX de F5VKV-#: 14021.1 F5VKV CW 37 dB 25 WPM CQ 1417Z`. C'è il prompt `login:` e i programmi di log entrano da soli (dalla 1.5.23). I filtri `spot_mode` sono `cq` (predefinito), `runner`, `runner_unknown` e `all`.
- **N1MM Logger+**: riceve gli spot dal cluster telnet e lo **spettro via UDP sulla porta 13064** («External source», circa 50 Hz per punto).
- **DXLog**: si collega al cluster indicando host e porta. **QLog non è mai citato**: l'integrazione con QLog è un'idea nostra di T4, non di F5VKV.
- **RBN**: in uscita c'è una porta compatibile con Skimmer Server per l'RBN Aggregator (spenta di serie; servono nominativo e locatore). Escono solo CQ/TEST/UP e beacon.
- **Log ADIF** (`VKVSkimmer_CW.adi`): si scrive con un doppio clic su una stazione. Il «dupe marker» rilegge questo file ogni 15 s e mette una **D rossa** sui nominativi già lavorati nella stessa banda. Il pulsante NEW LOG FILE rinomina il log senza cancellare nulla.

### Interfaccia
- GUI nel browser con spettro, waterfall, lista degli spot ordinabile, lista dei segnali e decoder dal vivo in fondo (nominativi in grassetto, 5NN in ambra, CQ/TEST/TU in verde). C'è una versione per il **telefono**. La GUI non ha password, quindi va usata solo in una rete locale fidata.
- **RUNNER** (sei tu a chiamare CQ): chi ti chiama compare attorno alla tua frequenza. **CHASER** (sei tu a chiamare un DX): vedi chi chiama il DX, e un clic su uno di loro porta la tua TX lì in split; la stazione che il DX sta lavorando è in rosso.
- **Bands Scheduling**: il programma gira da solo fra le bande, a minuti oppure a fasce orarie UTC o locali. **Si ferma da solo** se l'operatore sintonizza, cambia banda, gira la manopola o trasmette.
- Altre funzioni: modifica dei segmenti trascinandoli (con Undo), oscillatore locale del transverter, manopola Icom RC-28. Le impostazioni si salvano a ogni campo, con una copia di riserva prima di ripristinare i valori predefiniti.
- Per le segnalazioni di errore c'è un file `_with_logs.bat` che prepara uno ZIP con i log da mandare.

### Versioni (dal changelog pubblico)
| Versione | Data | Novità |
|---|---|---|
| 1.5.18 | 17/11 | prima versione pubblica |
| 1.5.19 | 18/11 | meno nominativi falsi attorno ai pile-up |
| 1.5.20-21 | 20/11 | interfaccia per telefono, NR/NB |
| 1.5.22 | 23/11 | ricezione pulita dopo la TX, RUNNER, CHASER, porta 7320 |
| 1.5.23 | 23/11 | split in CHASER, `login:` |
| 1.5.24 | 24/11 | transverter, passi di sintonia |
| 1.5.25 | 27/11 | Edit bands, rotazione delle bande, RC-28, regola dei 10 min verso la RBN |
| 1.5.26 | 1/12 | TCI per SunSDR, CAT con Hamlib, Bands Scheduling, dupe marker, SNR alla CW Skimmer, lista ordinabile |

## 3. Cosa c'è già in NBMODES e cosa aggiunge VKVSkimmer

Il requisito **T4** del 29/11 contiene già queste idee:
- controllo con cty.dat e Super Check Partial oltre a CALL3;
- decoder neurale con un secondo parere classico;
- cluster telnet locale per N1MM, DXLog e QLog;
- niente invio alla RBN.

Altre voci collegate: **T3** (segnalazione multimodo HF), **N1** (rete neurale dei ping MSK144), **N2** (rete delle decodifiche dubbie, ora scritte solo nel registro), **S5** (I/Q dell'IC-7610, con D3XX diretto previsto), **T2** (ascolto a banda larga), **#9/C8** (PSK Reporter in sola lettura), **R7/S2** (server rigctld e TCI I/Q).

Rispetto a questo, VKVSkimmer porta soprattutto **regole precise** dove T4 indica solo una direzione.

## 4. Idee da riprendere in NBMODES-IC8TEM

| # | Idea | Nuova o già prevista | Note per NBMODES |
|---|---|---|---|
| 1 | **Fonte esterna come riferimento che conferma, trattiene o scarta, ma non crea né riscrive mai** un nominativo. Regole: «≥2 conferme = subito», «troncato scartato se c'è un simile confermato», «attesa massima N secondi». | **NUOVA come regola**, su una base già fatta: PSK Reporter in sola lettura c'è (#9, C8) | Per T3/T2 e N2: usare PSK Reporter (e la RBN in lettura per il CW, se mai servisse) per decidere se uno spot esce subito o aspetta. Ha senso soprattutto per gli spot automatici di T3. Resta valido «niente invio alla RBN» di T4. |
| 2 | **Ruolo della stazione** (CQ, TEST, UP, QSO) e **spot solo di chi chiama CQ** come scelta predefinita; il ruolo resta valido 10 minuti. | **NUOVA** (rafforza T3) | Con FT8/FT4 il ruolo si legge direttamente dal messaggio (`CQ`, `CQ TEST`, `CQ UP`, risposte). È quindi più semplice e più affidabile che nel CW. |
| 3 | **Regole contro gli spot ripetuti**: stessa stazione non prima di 5 minuti se resta sulla stessa frequenza, subito se cambia ruolo; tempo di ripetizione impostabile. | **NUOVA** (dettaglio di T3 e del cluster di T4) | Evita di inondare N1MM o DXLog con le stazioni FT8 che si sentono a ogni periodo da 15 s. |
| 4 | **Cluster locale con più flussi su porte diverse**: SPOT (filtrati), HEARD (tutti i confermati), RUNNER (chi chiama me); formato `DX de` standard, prompt `login:`, filtro `spot_mode`. | **GIÀ PREVISTA** (T4 «cluster telnet locale»), ma la **divisione in flussi è nuova** | Il flusso HEARD andrebbe bene anche per QLog o per una mappa. Va detto che QLog non è un'integrazione di F5VKV. |
| 5 | **Controllo del prefisso dei portatili** (`XYZ/CALL` bloccato, non corretto) e **aggiornamento automatico giornaliero** di cty.dat e MASTER.SCP. | Controllo con cty.dat e SCP **già previsto** (T4); **nuovi** il caso dei portatili e l'aggiornamento automatico | Per N2: oggi i «/» non vengono giudicati, e questo controllo si potrebbe aggiungere senza rete neurale. L'aggiornamento automatico deve fallire in silenzio, con una riga nel log verboso (V4). |
| 6 | **Rete neurale con secondo parere**, accettando la correzione solo con **ripetizione + accordo + confidenza**. | **GIÀ PREVISTA** (T4, N1/N2) | Aggiunge il criterio esatto. Per N2: una riga «dubbia» potrebbe diventare «buona» se lo stesso nominativo torna in un altro periodo o è su PSK Reporter. |
| 7 | **Profili di CPU AUTO, LIGHT e MAXIMUM** visibili all'utente, con LIGHT consigliato per i PC vecchi. | **NUOVA** (si lega a T1 e ai PC con Windows 7 e 4 GB) | Un solo selettore che regola insieme profondità di decodifica, numero di canali di T2/T3 e waterfall. AUTO sceglierebbe in base alle misure di Aiuto › Risorse. |
| 8 | **Rotazione delle bande a minuti o a fasce orarie** che **si ferma da sola** se l'operatore tocca la radio o trasmette. | **NUOVA** (per T2/T3) | Utile per chi ha un solo ricevitore: ad esempio 20 m di giorno, 40 m la sera. Fermarsi da solo è una protezione indispensabile. |
| 9 | **Spettro verso N1MM via UDP 13064** («External source»). | **NUOVA** | Bassa priorità, solo per chi lavora in contest con N1MM. |
| 10 | **SNR come mediana delle ultime misure** (~45 s), uguale a quello della RBN. | NUOVA, **poco utile** | In FT8 l'SNR del decoder è già standard. Potrebbe servire solo per uno spot T3 che riassume più periodi. |
| 11 | **CHASER**: vedere chi chiama il DX e mettersi in split con un clic; la stazione lavorata dal DX in rosso. | In gran parte **già in WSJT-X** (Hold Tx Freq, colori) | Si potrebbe riprendere solo il «chi sta lavorando il DX in rosso» nella finestra della banda. |
| 12 | **Dupe marker dall'ADIF** con D rossa, riletto ogni 15 s; **NEW LOG FILE** che rinomina senza cancellare. | **GIÀ in WSJT-X** (colori «già lavorato») | Nulla da aggiungere, salvo forse NEW LOG FILE per i contest. |
| 13 | **I/Q diretto dell'IC-7610/7760 con FTD3XX** e firmware minimo dichiarato (IC-7610 1.20). | **GIÀ PREVISTA** (S5: D3XX diretto e IC-7760 dopo) | Conferma che la strada funziona senza ExtIO. Il limite «un solo programma per volta sullo stesso Icom» va detto all'utente. |
| 14 | **TCI client per SunSDR** e **CAT con Hamlib/rigctld**. | **GIÀ FATTO** (R1, R7, S2) | Nulla da riprendere. |
| 15 | **GUI nel browser e versione per telefono**. | NUOVA, **sconsigliata ora** | Pesa sui PC vecchi e apre problemi di sicurezza (F5VKV non ha password). Al massimo una pagina in sola lettura con gli spot di T3. |
| 16 | **ZIP dei log con un clic** per le segnalazioni di errore. | **NUOVA** (piccola) | Un comando in Aiuto che comprime log verboso, INI e versione renderebbe più facile ricevere il NBMODES-verbose.log dagli utenti. |

## 5. Le 5 idee migliori, in ordine
1. **Riferimento esterno che conferma, trattiene o scarta senza mai creare nominativi** (n. 1): con PSK Reporter, che è già nel programma, per gli spot automatici di T3 e per N2.
2. **Ruolo della stazione e spot solo dei CQ** (n. 2): in FT8 si legge dal messaggio, quindi costa quasi niente e toglie molti spot inutili.
3. **Regole contro gli spot ripetuti** (n. 3): 5 minuti sulla stessa frequenza, subito se cambia ruolo. Senza queste, il cluster locale di T4 sarebbe inutilizzabile in FT8.
4. **Cluster locale con flussi SPOT / HEARD / RUNNER** (n. 4) e **controllo dei portatili con aggiornamento automatico di cty.dat e SCP** (n. 5): completano T4.
5. **Profili di CPU LIGHT/AUTO/MAXIMUM** (n. 7): un solo comando semplice per i PC con Windows 7 e 4 GB, legato alle misure di T1.

## 6. Limiti di questa ricerca
- Tutte le informazioni tecniche vengono dal sito dell'autore. Non ci sono prove o recensioni indipendenti: la sola fonte esterna, rtl-sdr.com, riassume quanto detto dall'autore.
- La guida PDF non è stata letta: su questo PC non c'è uno strumento per estrarne il testo. Restano quindi sconosciuti i requisiti di CPU e RAM ed eventuali dettagli dell'INI.
- La pagina docs.html era troppo lunga: le ultime sezioni (Display, SNR, Troubleshooting) le ho viste solo in forma riassunta.
- Nessun video, nessun thread su forum o gruppi trovato (cercati groups.io, Reddit, QRZ, eHam, YouTube).

## Fonti
- Sito ufficiale: https://vkvskimmer.com/
- Funzioni: https://vkvskimmer.com/features.html
- Documentazione: https://vkvskimmer.com/docs.html
- Download (requisiti): https://vkvskimmer.com/download.html
- FAQ: https://vkvskimmer.com/faq.html
- Beta: https://vkvskimmer.com/beta.html
- Screenshot: https://vkvskimmer.com/screenshots.html
- Changelog: https://vkvskimmer.com/downloads/CHANGELOG_PUBLIC.md
- Guida PDF (non letta nel testo): https://vkvskimmer.com/downloads/VKVSkimmer_User_Guide.pdf
- Articolo rtl-sdr.com: https://www.rtl-sdr.com/vkvskimmer-a-free-cw-and-rtty-skimmer-for-rtl-sdr-sdrplay-and-icom-ic-7610-ic-7760/
- Profilo dell'autore: https://www.qrz.com/db/F5VKV
- Requisiti del progetto: `docs/REQUISITI-IC8TEM.md` (T2, T3, T4, N1, N2, S5, R7, S2, #9, C8, V4)
