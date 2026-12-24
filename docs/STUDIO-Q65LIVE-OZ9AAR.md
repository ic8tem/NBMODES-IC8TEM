# Studio di Q65Live (OZ9AAR)

Richiesta di IC8TEM, 24/12/2026: «apri sessione per indagine sul programma q65live di oz9aar carsten, che non condivide codici».
Solo studio: codice di NBMODES non toccato. Q65Live non è stato scaricato né avviato, e i suoi sorgenti non sono stati letti.
Pagine consultate il 24/12/2026.

## In breve

- **I sorgenti adesso ci sono.** Fino al 23/12 c'era solo il programma; dalla 0.1.2 (23/12) la pagina offre anche i sorgenti
  completi, con licenza GPL-3.0 [1].
- Il motore è il Q65 di WSJT-X portato in C#, con ricerche in più. Vicino alla frequenza RX legge **circa l'1% in più** di
  WSJT-X; su tutta la banda di un contest l'8% in più [2]. Non c'è una sensibilità nuova.
- Il suo punto forte sono i pile-up: cerca anche **sotto** le stazioni già lette. NBMODES lo fa già con «FTOL multiplo», spento
  di serie.
- **Trovato un limite anche nostro**: l'Echo legge troppo basso gli echi forti. Verificato con una simulazione (idea 1).
- Vuole Windows 10 o 11, .NET 8, almeno 4 core e 8 GB [1]: sui PC vecchi dei nostri utenti non gira.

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

«Dichiarato» = scritto dall'autore. «Ipotesi» = mia, con il modo di verificarla.

| Funzione | Dichiarato | Ipotesi e verifica |
|---|---|---|
| **Decodifica dal vivo** | Il periodo parte quando partirebbe WSJT-X (a 56,4 s nei 60 s). Prima un giro veloce uguale a WSJT-X, poi la ricerca completa; ogni riga esce appena trovata, la prima dopo 0,5-1 s [2] [3] | «Live» vuol dire questo: in Q65 **non** risulta una decodifica a metà periodo. Quella c'è solo nel CW. Verifica: sorgenti |
| **Somma dei periodi** | La media si usa solo vicino a RX; il resto della banda si legge sempre dal periodo singolo. Non ripete i messaggi vecchi [1] [2] | Pesi e durata della media non sono detti. Verifica: sorgenti |
| **Sotto i segnali letti** | Cerca sotto le stazioni decodificate e una seconda sulla stessa frequenza. Pile-up KA6U: 9 stazioni contro 2 [1] [2] | Ipotesi: toglie il segnale letto dagli spettri, o ne esclude i toni. Verifica: sorgenti |
| **Banda** | 200-4007 Hz nelle prove. Scrive che il decoder di WSJT-X vede solo 0-3000 Hz [2] | Vero anche da noi, vedi idea 3 |
| **Informazioni a priori** | q1 CQ, q2 mio nominativo, q3 mio e del DX, più la lista col locatore, come WSJT-X. Se l'altro nominativo è sconosciuto, il segnale deve combaciare meglio [2] [3] | La soglia non è detta. Verifica: sorgenti |
| **Liste** | CALL3.TXT serve per il locatore e per giudicare se un nominativo è noto [3] | Non risulta una lista AP fatta con tutto CALL3 |
| **DX finder** | Curva che mostra dove i messaggi attesi del DX combaciano meglio, con la scritta «very likely» [3] | Ipotesi: la stessa prova della lista, su ogni frequenza. Verifica: sorgenti |
| **Doppler** | I metodi di WSJT-X (CFOM, Full Doppler, Own Echo, On DX Echo, Call DX), una correzione al secondo [3] | |
| **SDR** | Sperimentale: circa 95 kHz da SDRconnect o RSPduo, o file I/Q [3]. In un messaggio del 24/12 l'autore parla di 125 kHz e di 9 segnali generati in laboratorio | 125 kS/s è il campionamento, 95 kHz la parte utile |
| **Altri programmi** | UDP di WSJT-X sulla porta 2237: logger, JTAlert, GridTracker. All'inizio girava accanto a WSJT-X sullo stesso audio [1] [3] | |
| **Cluster o chat** | Nella guida non ci sono | |
| **CPU** | Periodo normale 5-7 s su 8 core (WSJT-X 0,3 s). Periodo vuoto e disturbato: 35,8 s con un core, 29,5 con due (WSJT-X 15,5). Pile-up con Max Drift: fino a 78 s su 8 core [2] | PC del 2024: su un vecchio 2 core molto di più |
| **RAM** | Mai misurata, solo i requisiti | Verifica: provando il programma |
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
| Media per ogni chiamante | Ogni frequenza ha il suo conto dei periodi, con «FTOL multiplo» | più di lui, dai documenti |
| Segnali deboli e stretti | Metrica di Bessel (voce 716), accesa di serie | lui non ne parla |
| Q65 Pile-up, coda dei chiamanti | C'è, con la Multi Answer | lui segnala solo chi ti ha copiato |
| Banda larga | MAP65 e QMAP nei pacchetti, con SDRplay, ExtIO, IC-7610, TCI | più di lui |
| Tempo massimo sui PC lenti | C'è per le finestre strette | lui ferma tutto all'inizio del periodo dopo |
| Dati del QSO nei WAV | Campi di WSJT-X (`Audio/WavFile.cpp`) | lui salva anche Luna, Doppler e decodifiche |
| Più core per il Q65 | No, un filo solo | manca |
| Segnali oltre 3000 Hz | Solo con la lista | manca in parte |
| DX finder | No, ci sono le due curve di sincronismo | manca |
| Echo forte | Formula di WSJT-X | legge basso |
| Prove in aria | **Q65 mai collaudato in aria** | manca: è la differenza più seria |

Le voci 760-763 riguardano solo l'FT8: non si applicano al Q65.

## 4. Cinque idee, dalla più utile

Sono proposte: decide IC8TEM, e i numeri di voce li dà la sessione generale. Si scrivono da zero.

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
  sbaglia se il filtro della radio non è piatto.
- **Obiezione più forte:** il numero di oggi si può confrontare con quello di tutti gli utenti WSJT-X; due numeri confondono.

### 2. Banco del Q65 con registrazioni vere

Il metodo che gli ha reso di più: WAV salvati in stazione più ALL.TXT, ogni differenza guardata, nessuna modifica tenuta se perde
una riga vera. Bastano i WAV e l'ALL.TXT di qualche nostro tester EME. I nostri numeri del Q65 vengono quasi tutti da segnali
simulati, e dalla 1.15 il Q65 è aperto a tutti.

- **Costo:** nullo per gli utenti. Lavoro medio, più lo spazio su disco (circa 1,4 MB a periodo da 60 s).
- **Punti deboli:** (1) i WAV salvati contengono quasi solo periodi dove WSJT-X ha già letto; (2) poche stazioni non
  rappresentano tutte le bande.
- **Obiezione più forte:** non dà niente di visibile all'utente e non sostituisce un QSO vero.

### 3. Q65 anche sopra i 3000 Hz

Il segnale per la ricerca normale è tagliato a 3000 Hz (`q65_analytic` in `lib/qra/q65/q65.f90`), mentre il sincronismo si cerca
fino a 4900. Un segnale largo perde i toni alti: in 60C se sta sopra circa 2570 Hz, in 60D sopra 2130, in 60E già a 1500. La
lista usa altri spettri e non ha questo limite. Rimedio: spostare in basso il segnale prima del taglio, solo quando serve.

- **Costo:** zero per chi sta sotto; una trasformata in più per i candidati alti. Lavoro medio.
- **Punti deboli:** (1) molte radio in SSB tagliano già a 2700-3000 Hz; (2) tocca il cuore del decoder, quindi serve il confronto
  riga per riga.
- **Obiezione più forte:** chi vuole tutta la banda EME usa già QMAP o MAP65.

### 4. «FTOL multiplo» consigliato in EME

La ricerca sotto i segnali letti ce l'abbiamo già. Nelle nostre prove simulate le righe passano da 923 a 1666, senza perderne.
Proposta: misurarlo col banco dell'idea 2 e su un PC a 2 core e, se regge, proporlo quando si sceglie l'EME.

- **Costo:** fino a 3 s in più coi segnali forti sul PC di sviluppo; in vari casi deboli meno di oggi. RAM uguale.
- **Punti deboli:** (1) mai provato in aria; (2) quando è finito il tempo salta delle finestre, quindi un PC lento guadagna meno.
- **Obiezione più forte:** nei suoi dati veri vicino a RX il guadagno è solo dell'1%. Il +80% dei simulati viene da scene costruite
  con molti chiamanti.

### 5. «Dov'è il DX»: curva dei messaggi attesi

Una terza curva sotto la cascata: per ogni frequenza, quanto il segnale somiglia ai messaggi attesi dal DX impostato. Un clic sul
picco porta lì la RX. Le finestre strette fanno già un conto simile (`q65_window_list`).

- **Costo:** CPU da misurare, solo col DX impostato. Lavoro medio, con disegno e traduzioni.
- **Punti deboli:** (1) un picco dal rumore può far spostare la RX sul posto sbagliato; (2) nei PC piccoli lo schermo è già pieno.
- **Obiezione più forte:** se somiglia abbastanza, la lista lo decodifica già; se non basta, la curva mostra un forse.

**Lasciate fuori:** più core per il Q65 (lavoro grande, poco utile su 2 core); cascata da scorrere all'indietro per 30 minuti (RAM);
CW a parole note (interessante, ma è un modo nuovo); modalità «uguale a WSJT-X» (il nostro motore nasce già da lì).

## 5. DOVE POTREI SBAGLIARE

- **Sorgenti non letti.** Tutto il «come» viene da ciò che l'autore scrive. Le ipotesi possono essere sbagliate.
- **Programma giovane.** Tre versioni in tre giorni: numeri e funzioni possono cambiare presto.
- **Simulazione dell'Echo.** Usa la nostra formula riscritta in Python, non il programma compilato, con rumore piatto e un eco
  ideale. Coincide bene con la sua tabella, ma nessun eco vero è stato misurato da noi.
- **Taglio a 3000 Hz.** Letto nel codice, non provato con un file. Con «FTOL multiplo» acceso o con la fusione dei bin una parte
  di quei segnali potrebbe passare da un'altra strada.
- **«Più di lui».** Confronto le nostre funzioni coi suoi documenti: può avere cose che non ha scritto.
- **Ordine delle idee.** Ho messo prima ciò che costa poco. Se il Q65 conta più dell'Echo, la prima è la 2.
- **Licenza.** La GPL-3.0 permetterebbe anche di riusare codice, citando l'autore. Qui resta la regola di IC8TEM: si riscrive da
  zero. Prima di un eventuale riuso va controllata la compatibilità esatta delle licenze.

## 6. Passo possibile

Per trasformare le ipotesi in fatti basta leggere i sorgenti: `Q65Live-0.1.3-source.zip`, dal sito dell'autore, 6.092.319 byte
(circa 6 MB). Serve il sì di IC8TEM. Non serve avviare il programma.

## Fonti

1. OZ9AAR, pagina di Q65Live e Q65Lib, aggiornata il 24/12/2026: <https://www.moonbounce.dk/hamradio/q65lib>. Schema animato del
   decoder: <https://www.moonbounce.dk/onewebmedia/q65lib-pipeline.html>
2. OZ9AAR, rapporto di confronto con WSJT-X, 21/12/2026: <https://www.moonbounce.dk/onewebmedia/Q65_CSharp_vs_WSJT-X_final.pdf>
3. OZ9AAR, guida utente 0.1.3, 24/12/2026: <https://www.moonbounce.dk/onewebmedia/Q65Live_User_Guide.pdf>
4. OZ9AAR, nota sull'SNR in Echo, 24/12/2026: <https://www.moonbounce.dk/onewebmedia/Echo_SNR_in_Q65Live.pdf>
5. JL1NIE, mfsk-core, citato da OZ9AAR come base: <https://github.com/jl1nie/mfsk-core>
6. Messaggio di Carsten OZ9AAR agli utenti, fornito da IC8TEM il 24/12/2026.

Nei motori di ricerca, il 24/12, Q65Live non compare ancora: non ho trovato pareri indipendenti su forum o liste EME. Non ho
guardato i due video della pagina né la presentazione dell'autore a EME2026.
