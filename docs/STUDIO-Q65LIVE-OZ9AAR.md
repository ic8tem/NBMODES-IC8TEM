# Studio di Q65Live (OZ9AAR)

Richiesta di IC8TEM, 24/12/2026: «apri sessione per indagine sul programma q65live di oz9aar carsten, che non condivide codici».
Solo studio: codice di NBMODES non toccato. Col sì di IC8TEM ho scaricato e letto i sorgenti 0.1.3 [7]: solo lettura, niente
compilato, avviato o copiato. Letti il decoder, la media, la lista, l'Echo e la sessione dal vivo; non la grafica né la trasmissione.
Pagine consultate il 24/12/2026.

## In breve

- **I sorgenti adesso ci sono.** Fino al 23/12 c'era solo il programma; dalla 0.1.2 (23/12) la pagina offre anche i sorgenti
  completi, con licenza GPL-3.0 [1].
- Il motore è il Q65 di WSJT-X portato in C#, con ricerche in più. Vicino alla frequenza RX legge **circa l'1% in più** di
  WSJT-X; su tutta la banda di un contest l'8% in più [2]. Non c'è una sensibilità nuova.
- Il suo punto forte sono i pile-up: cerca anche **sotto** le stazioni già lette. NBMODES lo fa già con «FTOL multiplo», spento
  di serie.
- **Trovati tre limiti anche nostri**, ereditati da WSJT-X: l'Echo legge troppo basso gli echi forti (idea 1, simulato); nel Q65 la
  lista ha messaggi doppi che si bloccano a vicenda, e il 120F parte con larghezze da segnale stretto (idea 2, letti nel codice).
- Vuole Windows 10 o 11, .NET 8, almeno 4 core e 8 GB [1]: sui PC vecchi dei nostri utenti non gira.

> **Aggiunta del 24/12 (sessione generale), idea 2 provata.** I messaggi doppi della lista Q65 non si bloccano a vicenda:
> `q65_decode_fullaplist` tiene il primo a pari punteggio (`llh>maxllh`) e la riga esce. Il limite del 120F invece era vero ed è
> corretto con la voce 777: partire solo dalle larghezze di C, D ed E perdeva i segnali stretti, quindi si sommano.

### Cosa prendiamo (25/12)

Solo idee: il codice si scrive da zero e OZ9AAR è citato nel README, in `PROVENIENZA.md` e in `COLLABORATORI.md`.

| Voce | Idea | Stato |
|---|---|---|
| 777 | Q65-120F: larghezze anche per i segnali larghi | fatta, nella 1.15.0; provata al simulatore, non in aria |
| 778 | Echo: SNR giusto anche con echi forti | fatta il 25/12, dopo la 1.15.0; provata al simulatore, non in aria |
| 779 | Banco del Q65 con registrazioni vere | fatta il 25/12 (`docs/BANCO-Q65.md`) |
| 780 | Q65 anche sopra i 3000 Hz | fatta il 25/12, dopo la 1.15.0; provata al simulatore, non in aria |
| 781 | «FTOL multiplo» consigliato in EME | CHIUSA il 25/12 senza consiglio: +6,7% di righe, ma su un PC lento simulato a volte finisce tardi (`docs/MISURA-Q65-FTOL-EME.md`) |
| — | Messaggi doppi della lista Q65 | chiusa: da noi non è un difetto |

Che cosa resta fuori, e perché, è in fondo alla sezione 4.

## 1. Scheda

| Voce | Dato | Fonte |
|---|---|---|
| Nome | Q65Live (programma), Q65Lib (motore) | [1] |
| Autore | Carsten Grøn, OZ9AAR; codice e prove fatti con l'aiuto di Claude, come scrive lui | [1] |
| Versioni | 0.1.0 il 22/12/2026, 0.1.2 il 23/12, 0.1.3 il 24/12 («non ancora provata su un passaggio di Luna vero») | [1] |
| Origine | da WSJT-X, passando per mfsk-core di JL1NIE (Rust) | [1] |
| Licenza | GPL-3.0-only, con l'avviso di copyright di WSJT-X. Il resto del sito è CC BY-NC 4.0 | [1] |
| Sistemi | Windows 10/11 a 64 bit con .NET 8 | [3] |
| PC | minimo 4 core del 2018 e 8 GB; consigliati 6-8 core del 2020 e 16 GB | [1] [3] |
| File | exe 7,4 MB; sorgenti 6,1 MB | [1] |

## 2. Che cosa fa e come

«Dichiarato» = scritto dall'autore nei documenti. «Nei sorgenti» = controllato nel codice 0.1.3 [7].

| Funzione | Dichiarato | Nei sorgenti |
|---|---|---|
| **Decodifica dal vivo** | Parte quando partirebbe WSJT-X (a 56,4 s nei 60 s). Prima un giro veloce, poi la ricerca completa; ogni riga esce appena trovata [2] [3] | Confermato: **nessuna decodifica a metà periodo** in Q65. Il giro veloce è a profondità minima, senza deriva né ricerca sotto i segnali |
| **Somma dei periodi** | Solo vicino a RX; non ripete i messaggi vecchi [1] [2] | Stessi pesi di WSJT-X (il nuovo entra con 1/n, mai meno di 1/4), massimo 16 periodi. In più la media suggerisce fino a 3 frequenze da provare sul periodo singolo |
| **Sotto i segnali letti** | Pile-up KA6U: 9 stazioni contro 2 [1] [2] | Non sottrae il segnale: copre i suoi toni col livello del rumore e cerca di nuovo, fino a 3 giri con pochi candidati. Lontano da RX cerca la seconda stazione sulla stessa frequenza solo se il sincronismo è almeno 1,6 volte i dati |
| **Banda** | WSJT-X vede solo 0-3000 Hz [2] | Il taglio c'è solo nel modo «come WSJT-X». Vero anche da noi, vedi idea 4 |
| **Informazioni a priori** | q1 CQ, q2 mio nominativo, q3 mio e del DX, più la lista, come WSJT-X [2] [3] | Se l'altro nominativo è sconosciuto, la somiglianza deve valere almeno −215 invece di −260. Soglia presa da poche decine di righe vere e false |
| **Liste** | CALL3.TXT per il locatore e per i nominativi noti [3] | Confermato: niente lista AP con tutto CALL3. Toglie i messaggi doppi, vedi idea 2 |
| **DX finder** | Curva dove i messaggi del DX combaciano meglio [3] | È la prova della lista su tutta la banda. «Very likely» da 12 sigma. Nel programma **mostra e basta**, non decodifica |
| **Metrica** | | Quella di WSJT-X (Lorentz). Niente di simile alla nostra metrica di Bessel |
| **Ripetizioni** | Provate vicino a RX [2] | Deriva di 1-2 passi in più o in meno e filtro più stretto. Salta le portanti fisse |
| **Doppler** | I metodi di WSJT-X (CFOM, Full Doppler, Own Echo, On DX Echo, Call DX), una correzione al secondo [3] | |
| **SDR** | Sperimentale: circa 95 kHz da SDRconnect o RSPduo, o file I/Q [3]. In un messaggio del 24/12 l'autore parla di 125 kHz e di 9 segnali generati in laboratorio | 125 kS/s è il campionamento, 95 kHz la parte utile |
| **Altri programmi** | UDP di WSJT-X sulla porta 2237: logger, JTAlert, GridTracker. All'inizio girava accanto a WSJT-X sullo stesso audio [1] [3] | |
| **Cluster o chat** | Nella guida non ci sono | |
| **CPU** | Periodo normale 5-7 s su 8 core (WSJT-X 0,3 s). Periodo vuoto e disturbato: 35,8 s con un core, 29,5 con due (WSJT-X 15,5). Pile-up con Max Drift: fino a 78 s su 8 core [2] | PC del 2024: su un vecchio 2 core molto di più |
| **RAM** | Mai misurata, solo i requisiti | Non si ricava dai sorgenti |
| **Echo e CW** | Echo con misura propria, avvisi e PDF. CW che riconosce nominativi e rapporti attesi [3] [4] | |

**Quanto valgono i suoi numeri.** Il confronto è con ciò che WSJT-X ha letto davvero in stazione, dai file ALL.TXT:

| Prova [2] | WSJT-X | Q65Lib |
|---|---:|---:|
| NC1I 432 MHz, vicino a RX | 6559 | 6613 (+0,8%) |
| NC1I 1296 MHz, registrazioni mai usate per lo sviluppo | 8410 | 8541 (+1,6%) |
| LB6B, contest ARRL EME, tutta la banda | 542 | 586 (+8,1%) |
| Righe che sembrano false | 5 | 11 |

Il metodo è serio, ma chi misura è l'autore e molte impostazioni di WSJT-X sono state ricostruite. Lo scrive lui stesso.

## 3. NBMODES a confronto

| Argomento | NBMODES oggi | Esito |
|---|---|---|
| Stazioni perse con la media accesa | Corretto con la voce 717, dalla 1.14 (`merge_candidates` in `lib/q65_decode.f90`) | pari |
| Sotto i segnali letti | Con «FTOL multiplo» (voce 564) il segnale letto si toglie dagli spettri (`q65_remove_signal`). A opzione spenta la banda di 65 toni sopra una riga letta si salta (`hidden`) | c'è, ma spento di serie |
| Media per ogni chiamante | Ogni frequenza ha il suo conto dei periodi, con «FTOL multiplo» | più di lui: la sua media è solo attorno a RX |
| Segnali deboli e stretti | Metrica di Bessel (voce 716), accesa di serie | lui non ce l'ha |
| Q65 Pile-up, coda dei chiamanti | C'è, con la Multi Answer | lui segnala solo chi ti ha copiato |
| Banda larga | MAP65 e QMAP nei pacchetti, con SDRplay, ExtIO, IC-7610, TCI | più di lui |
| Tempo massimo sui PC lenti | C'è per le finestre strette | lui ferma tutto all'inizio del periodo dopo |
| Dati del QSO nei WAV | Campi di WSJT-X (`Audio/WavFile.cpp`) | lui salva anche Luna, Doppler e decodifiche |
| Più core per il Q65 | No, un filo solo | manca |
| Segnali oltre 3000 Hz | Solo con la lista | manca in parte |
| Messaggi doppi nella lista | Restano, come in WSJT-X | manca, idea 2 |
| Larghezze del 120F | Non previsto in `lib/q65_decode.f90`: vale quella del sottomodo A | manca, idea 2 |
| Nominativi sconosciuti con q1 e q2 | Stessa soglia per tutti (−260) | manca, idea 3 |
| DX finder | No, ci sono le due curve di sincronismo | manca |
| Echo forte | Formula di WSJT-X | legge basso |
| Prove in aria | **Q65 mai collaudato in aria** | manca: è la differenza più seria |

Le voci 760-763 riguardano solo l'FT8: non si applicano al Q65.

## 4. Cinque idee, dalla più utile

**Approvate tutte e cinque da IC8TEM il 24/12/2026.** Secondo lui difficilmente entrano nella 1.15: da programmare dopo.
I numeri di voce li dà la sessione generale. Si scrivono da zero.

### 1. Echo: SNR giusto anche con echi forti

Oggi (`lib/avecho.f90`, `lib/echo_snr.f90`) il segnale si misura senza finestra e il rumore si prende subito accanto. Una parte
dell'eco finisce nel rumore e il valore scende. L'ho rifatto con un programma a parte: 40 serie da 10 echi simulati per riga,
stessa formula nostra.

| Eco vero, allargato di 15 Hz | Errore di oggi | Con finestra e rumore preso più lontano | OZ9AAR sulla formula di WSJT-X [4] |
|---:|---:|---:|---:|
| −20 dB | −0,2 | −0,1 | −0,5 |
| 0 dB | −1,4 | −0,1 | −1,5 |
| +6 dB | −3,7 | −0,1 | −4,0 |
| +10 dB | −6,6 | −0,1 | −6,7 |

Con 30 Hz di allargamento l'errore è già −5,0 dB a 0 dB. Proposta: mostrare il valore corretto **accanto** a quello di oggi.

- **Costo:** CPU e RAM quasi nulli. Lavoro piccolo.
- **Punti deboli:** (1) serve solo a chi ha echi sopra circa −5 dB, cioè stazioni grandi; (2) prendere il rumore più lontano
  sbaglia se il filtro della radio non è piatto: un 5% di differenza finge un eco a −31 dB. Lui lo corregge adattando una curva al
  rumore, e servirebbe anche a noi.
- **Obiezione più forte:** il numero di oggi si può confrontare con quello di tutti gli utenti WSJT-X; due numeri confondono.

### 2. Due piccole correzioni al Q65

**Messaggi doppi.** La lista accetta il messaggio migliore solo se supera il secondo del 10% (`q65_ccf_85`). Se due voci sono
uguali, pareggiano sempre e il messaggio viene scartato. Da noi (`q65_set_list.f90`) succede in tre casi: DX senza locatore
(«mio suo» c'è due volte), DX con nominativo speciale (idem), DX con /P o /R senza locatore («CQ suo»). Riguarda i sottomodi A, B e
C. Rimedio: ignorare i doppioni nel confronto.

**Q65-120F.** Le larghezze di partenza sono scritte da A a E; F ricade su quelle di A, circa 2-45 Hz, mentre serve per segnali
molto larghi. Lui usa quelle di C, D ed E: a 150 Hz e −21 dB legge 15 file su 15 invece di 6, secondo le sue prove [7].

- **Costo:** nullo su CPU e RAM. Poche righe, più una prova per ciascuna.
- **Punti deboli:** (1) i casi sono rari: di solito il locatore c'è e il 120F si usa poco; (2) l'ho letto nel codice, non provato.
- **Obiezione più forte:** quei messaggi possono uscire lo stesso senza lista, se il segnale è un po' più forte: il guadagno vero
  può essere minimo.

### 3. Banco del Q65 con registrazioni vere

Il metodo che gli ha reso di più: WAV salvati in stazione più ALL.TXT, ogni differenza guardata, nessuna modifica tenuta se perde
una riga vera. Bastano i WAV e l'ALL.TXT di qualche nostro tester EME. I nostri numeri del Q65 vengono quasi tutti da segnali
simulati, e dalla 1.15 il Q65 è aperto a tutti. Primo uso utile: tarare una soglia più severa per i nominativi sconosciuti, come fa
lui contro le righe false.

- **Costo:** nullo per gli utenti. Lavoro medio, più lo spazio su disco (circa 1,4 MB a periodo da 60 s).
- **Punti deboli:** (1) i WAV salvati contengono quasi solo periodi dove WSJT-X ha già letto; (2) poche stazioni non
  rappresentano tutte le bande.
- **Obiezione più forte:** non dà niente di visibile all'utente e non sostituisce un QSO vero.

### 4. Q65 anche sopra i 3000 Hz

Il segnale per la ricerca normale è tagliato a 3000 Hz (`q65_analytic` in `lib/qra/q65/q65.f90`), mentre il sincronismo si cerca
fino a 4900. Un segnale largo perde i toni alti: in 60C se sta sopra circa 2570 Hz, in 60D sopra 2130, in 60E già a 1500. La
lista usa altri spettri e non ha questo limite. Rimedio: spostare in basso il segnale prima del taglio, solo quando serve.

- **Costo:** zero per chi sta sotto; una trasformata in più per i candidati alti. Lavoro medio.
- **Punti deboli:** (1) molte radio in SSB tagliano già a 2700-3000 Hz; (2) tocca il cuore del decoder, quindi serve il confronto
  riga per riga.
- **Obiezione più forte:** chi vuole tutta la banda EME usa già QMAP o MAP65.

### 5. «FTOL multiplo» consigliato in EME

La ricerca sotto i segnali letti ce l'abbiamo già. Nelle nostre prove simulate le righe passano da 923 a 1666, senza perderne.
Proposta: misurarlo col banco dell'idea 3 e su un PC a 2 core e, se regge, proporlo quando si sceglie l'EME.

- **Costo:** fino a 3 s in più coi segnali forti sul PC di sviluppo; in vari casi deboli meno di oggi. RAM uguale.
- **Punti deboli:** (1) mai provato in aria; (2) quando è finito il tempo salta delle finestre, quindi un PC lento guadagna meno.
- **Obiezione più forte:** nei suoi dati veri vicino a RX il guadagno è solo dell'1%. Il +80% dei simulati viene da scene costruite
  con molti chiamanti.

**Lasciate fuori:** la curva «Dov'è il DX» (nei sorgenti prova circa 200 messaggi su tutta la banda a ogni periodo: pesante su 2 core,
e non decodifica niente in più); più core per il Q65 (lavoro grande, poco utile su 2 core); cascata da scorrere all'indietro per 30 minuti (RAM);
CW a parole note (interessante, ma è un modo nuovo); modalità «uguale a WSJT-X» (il nostro motore nasce già da lì).

## 5. DOVE POTREI SBAGLIARE

- **Sorgenti letti, non provati.** So che cosa il codice dice di fare, non quanto rende. Non ho letto tutti i file.
- **Doppioni e 120F.** Dedotti leggendo il nostro codice: prima di correggere serve una prova che mostri la riga persa.
- **Programma giovane.** Tre versioni in tre giorni: numeri e funzioni possono cambiare presto.
- **Simulazione dell'Echo.** Usa la nostra formula riscritta in Python, non il programma compilato, con rumore piatto e un eco
  ideale. Coincide bene con la sua tabella, ma nessun eco vero è stato misurato da noi.
- **Taglio a 3000 Hz.** Letto nel codice, non provato con un file. Con «FTOL multiplo» acceso o con la fusione dei bin una parte
  di quei segnali potrebbe passare da un'altra strada.
- **«Più di lui».** Confronto le funzioni leggendo il codice, non i risultati sugli stessi file.
- **Ordine delle idee.** Ho messo prima ciò che costa poco. Se il Q65 conta più dell'Echo, la prima è la 3.
- **Licenza.** Lui è GPL-3.0 e NBMODES pure, quindi un riuso citando l'autore sembra possibile. Qui resta la regola di IC8TEM: si
  riscrive da zero.

## Fonti

1. OZ9AAR, pagina di Q65Live e Q65Lib, aggiornata il 24/12/2026: <https://www.moonbounce.dk/hamradio/q65lib>. Schema animato del
   decoder: <https://www.moonbounce.dk/onewebmedia/q65lib-pipeline.html>
2. OZ9AAR, rapporto di confronto con WSJT-X, 21/12/2026: <https://www.moonbounce.dk/onewebmedia/Q65_CSharp_vs_WSJT-X_final.pdf>
3. OZ9AAR, guida utente 0.1.3, 24/12/2026: <https://www.moonbounce.dk/onewebmedia/Q65Live_User_Guide.pdf>
4. OZ9AAR, nota sull'SNR in Echo, 24/12/2026: <https://www.moonbounce.dk/onewebmedia/Echo_SNR_in_Q65Live.pdf>
5. JL1NIE, mfsk-core, citato da OZ9AAR come base: <https://github.com/jl1nie/mfsk-core>
6. Messaggio di Carsten OZ9AAR agli utenti, fornito da IC8TEM il 24/12/2026.
7. OZ9AAR, sorgenti `Q65Live-0.1.3-source.zip`, 24/12/2026, 5,8 MB, SHA-256 che comincia con `6553de58dbebf56c`: soprattutto
   `Q65Decoder.cs`, `Q65Averager.cs`, `Q65ListDecoder.cs`, `EchoAnalyzer.cs`, `DecodeSession.cs` e `README.md`.

Nei motori di ricerca, il 24/12, Q65Live non compare ancora: non ho trovato pareri indipendenti su forum o liste EME. Non ho
guardato i due video della pagina né la presentazione dell'autore a EME2026.
