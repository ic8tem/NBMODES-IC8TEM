# Voce 542: velocità delle decodifiche, CPU, GPU e RAM (19-20/12)

IC8TEM, 19/12: «puoi studiare velocizzazione delle decodifiche ed ulteriori ottimizzazioni di cpu gpu ram?»

Base: rel1100 cce5026a8 (la 1.12.0 in preparazione). Metro: i PC degli utenti (Windows 7, 4 GB, 2 core lenti, spesso
senza una GPU utile), non il PC di sviluppo (i7-7700, 8 thread, 32 GB). Già fatti e non ripetuti: voci 160, 390, 397,
447, 462, 473, 481, 487, 490 (vedi i loro studi in `docs/`).

Segni: **[misura]** numero misurato qui; **[stima]** conto da verificare sul PC vecchio.

## In breve

- **Dove va la CPU.** Il caso più caro è il **multithread di serie** (3 cicli, sensibilità 3): 5,4 s di CPU a periodo
  FT8 sull'i7 con 2 core. Sui PC vecchi diventano 11-16 s [stima], troppi per i 4 s utili di un periodo. L'80% del
  tempo è la decodifica LDPC (OSD, BP, superldpc); le FFT sono il 2%. beta8 costa 3,3 s, FT4 0,5 s a periodo.
- **RAM.** Il decoder resta fermo (24-54 MB in uso, 187-217 MB impegnati) e non cresce. **La GUI cresce** di 11-49 MB
  l'ora di memoria impegnata nelle sessioni lunghe del registro verboso: è la cosa da cercare per i PC da 4 GB.
- **GPU.** Per la decodifica non conviene (driver su Windows 7, lotti piccoli, LDPC piena di salti). Serve solo per la
  cascata, come oggi.
- **Fatte tre correzioni sicure** (sezione 3), con le stesse righe decodificate:
  1. i file `nbm_*.cfg` si riscrivono solo quando cambiano (−88% del tempo nella GUI a ogni decodifica);
  2. il timer di WSJT-X costa il 93% in meno a chiamata (17.500 chiamate a periodo in beta8);
  3. senza GPU, il mouse sulla cascata ridisegna solo le strisce delle linee bianche invece di tutta la cascata
     (−97% a movimento: 1,4-1,7 ms → 0,03-0,05 ms).
- **Da decidere con IC8TEM** (sezione 4). Le più utili: **D1**, multithread di serie più leggero sui PC a 2 core da
  4 GB (−76% di CPU, −4,6% di righe in banda affollata); **D2**, bilanciare i due thread (oggi 71% e 29%); **G1**,
  cercare la memoria che cresce nella GUI.

## 1. Come si è misurato

- **Decoder da solo** (`nbmodes-decoder.exe`, una COPIA nella scratchpad, mai l'exe della cartella di build) sui 40
  periodi FT8 affollati e sul WAV FT4 del banco (`NBMODES-build\banco-registrazioni`, FT4 ripetuto 20 volte).
  PC vecchio simulato: **affinità ai processori 0 e 1, `OMP_NUM_THREADS=2`**, multithread con 2 thread (`-N 2`: è quello
  che NBMODES sceglie da solo sui PC fino a 4,7 GB, `nbm::autoFt8Threads`). Prima di ogni corsa si scrivono i file
  `nbm_*.cfg` come li scrive la GUI dal vivo (motore sensibile, rc9, drift, NB2, b8 in aggiunta spento).
  Script: `dec542.ps1` (scratchpad della voce 542). Si contano il **tempo di CPU del processo** (con il PC carico
  conta più del tempo d'orologio), il picco di memoria (working set e privata, letti ogni 50 ms), i thread e le righe.
- **PC molto carico**: per tutta la sera giravano le build di tre altre sessioni (carico totale 100%). Il tempo
  d'orologio è quindi rumoroso; il tempo di CPU meno, ma anche lui cresce un po' con la contesa (cache, hyperthreading).
  A priorità «sotto la normale» il decoder restava quasi fermo (4 s di CPU in 5 minuti): le corse sono a priorità
  normale.
- **Profilo a campioni** del decoder multithread (campionatore di pile della 462, ogni 10 ms, nomi dalle tabelle `nm`).
- **Banchi piccoli** per le singole correzioni (costo di una chiamata, di un file scritto, di un ridisegno).
- **Lettura del codice** di decoder, GUI e fase tardiva (due agenti in sola lettura, poi verifica a mano dei punti).

## 2. Misure «prima» (rel1100, decoder da solo, 2 core)

### 2.1 FT8, 40 periodi affollati (1053-1116 righe); FT4, 20 periodi

CPU = tempo di CPU del processo per tutti i 40 periodi (FT4: 20). «A periodo» = CPU divisa per i periodi.
Memoria del decoder: picco del working set e memoria privata (impegnata).

| Caso | CPU totale | CPU a periodo | righe | picco in uso | privata | thread |
|---|---|---|---|---|---|---|
| beta8 (un thread, profondità 3) | 130,9 s | **3,3 s** | 1053 | 37 MB | 198 MB | 4 |
| multithread, 3 cicli, sensibilità 3 (**di serie**) | 216,0 s | **5,4 s** | 1110 | 51 MB | 212 MB | 5 |
| multithread, 1 ciclo, sensibilità 2 | 51,4 s | **1,3 s** | 1059 | 46 MB | 207 MB | 5 |
| multithread di serie + motore sensibile | 209,3 s | 5,2 s | 1110 | 51 MB | 211 MB | 4 |
| multithread di serie + drift e NB2 | 215,8 s | 5,4 s | 1116 | 52 MB | 212 MB | 4 |
| multithread di serie + rc9 di JTDX | 211,3 s | 5,3 s | 1100 | 54 MB | 217 MB | 5 |
| FT4 (profondità 3) | 10,3 s | **0,51 s** | 380 | 24 MB | 187 MB | 4 |
| FT4 + motore sensibile | 12,4 s | 0,62 s | 380 | 24 MB | 187 MB | 3 |

Che cosa dicono [misura]:

- **Il multithread di serie è il caso più caro**: 5,4 s di CPU a periodo FT8 sull'i7. Con 1 ciclo e sensibilità 2 costa
  **4,2 volte meno** (1,3 s) e trova il **4,6% di righe in meno** (1059 contro 1110) su questa banda affollata.
- Su un PC vecchio a 2 core, 2-3 volte più lento per core [stima], i 5,4 s diventano 11-16 s di CPU a periodo, cioè
  5,5-8 s d'orologio con due thread: **oltre i 4 s utili** di FT8. Oggi ci pensa il regolatore del carico (prima la
  banda a 3000 Hz, poi cicli e sensibilità), ma solo dopo alcune decodifiche in ritardo (proposta D1).
- Motore sensibile, drift/NB2 e rc9 costano poco qui (dentro il rumore): +0, +6, −10 righe. rc9 dà 10 righe in
  meno (righe diverse, non solo meno: per esempio `CQ 3D2USU` esce con −11 invece di −10 dB).
- **FT4** costa poco (0,5 s a periodo da 7,5 s); il motore sensibile +21% di CPU, nessuna riga in più qui.
- **RAM del decoder**: 24-54 MB in uso, 187-217 MB impegnati (soprattutto le tabelle fisse dell'audio); non cresce
  da un periodo all'altro (picco uguale in tutte le corse, 10 o 40 periodi).

### 2.2 Dove va il tempo del multithread (profilo a campioni, 90 s, 10.658 campioni)

| Funzione (inclusiva) | quota |
|---|---|
| OSD della LDPC (`osd174_91var_core_`) | 41% |
| BP della LDPC (`bpdecode174_91var_`, con `tanhf` della libreria C 8%) | 20% |
| superldpc di Decodium (`MinSumV3`, `OsdFast`) | 21% |
| sottrazione dei segnali (`subtractft8var_`, `mtd_commit_subtraction`) | 3% |
| `cabsf`/`hypot` della libreria C | 4% |
| sincronismo (`sync8var_`, `sync8dvar_`) | 4% |
| FFT (`libfftw3f`) | 2% |

- **L'80% è decodifica LDPC** (OSD + BP + superldpc): è il prezzo della sensibilità. Le FFT sono il 2%.
- **I due thread non sono bilanciati**: il thread principale fa il **71%** del lavoro, il secondo il 29%. Su 2 core il
  tempo d'orologio lo decide il thread principale: con 2 thread si va solo 1,4 volte più veloci di uno (proposta D2).
- Nel multithread il timer di WSJT-X non pesa (una sola chiamata a periodo); in beta8 sì (sotto, correzione 2).

### 2.3 beta8 e FT4: il timer di WSJT-X

`timer.out` del banco (beta8, 40 periodi): `ft8b` 96.821 chiamate, `ft8_down` 193.642, `dec174_9` 57.155, più le
altre: circa **17.500 chiamate al timer a periodo**, ognuna dentro una sezione critica e con `secnds(0.0)`, che legge
l'ora locale. FT4: circa 1.500 a periodo (`sync4d` 6.800 su 20 periodi).

### 2.4 Programma vero: memoria nelle ore (registro verboso di IC8TEM, copia, 1.10.0 in aria, i7 32 GB)

Dalle righe RISORSE (ogni 5 minuti), per sessione:

| Sessione | ore | GUI impegnata | crescita | picco | decoder in uso | CPU media del PC (di cui decoder) |
|---|---|---|---|---|---|---|
| 15/12 07:40, FT8 e MSK144 | 15,6 | 442 → 618 MB | **+11 MB/h** | 755 MB | 93 → 86 MB | 12,5% (5,6%) |
| 16/12 19:26, FT8 | 3,3 | 422 → 568 MB | **+44 MB/h** | 671 MB | 93 → 90 MB | 11,3% (5,9%) |
| 17/12 05:07, FT8 | 1,6 | 479 → 496 MB | +11 MB/h | 539 MB | 92 → 84 MB | 9,2% (4,4%) |
| 17/12 16:37, FT8 | 5,5 | 431 → 593 MB | **+30 MB/h** | 709 MB | 81 → 84 MB | 9,9% (4,9%) |
| 18/12 13:43, FT8 | 1,1 | 431 → 487 MB | +49 MB/h | 488 MB | 93 → 89 MB | 11,1% (6,2%) |

- Il **decoder resta piatto**; la **GUI cresce di 11-49 MB l'ora** di memoria impegnata (in uso scende, perché
  Windows toglie pagine). In 24 ore su un PC da 4 GB sarebbero da 250 MB a oltre 1 GB [stima]. La voce 390 aveva visto
  +22 MB/h in 45 minuti (candidato A14). Il PC di IC8TEM ha la cascata su GPU (32 GB): sui PC sotto i 6 GB la cascata è
  sulla CPU e la crescita può essere diversa. Vedi la proposta G1.

## 3. Correzioni fatte (sicure, misurate, stesse decodifiche)

Tutte e tre lasciano uguali le righe decodificate e quello che si vede. Sui 10 periodi del giro di confronto (beta8,
FT4, multithread a 1 ciclo, 2 giri ciascuno) le righe hanno lo **stesso md5** prima e dopo: beta8 253, FT4 380,
multithread 252. 

Sui **40 periodi** (giro intero, un caso alla volta):

| Caso | righe prima | righe dopo | confronto | CPU prima | CPU dopo |
|---|---|---|---|---|---|
| beta8 | 1053 | 1053 | **identiche** (md5) | 130,9 s | 111,3 s |
| FT4 | 380 | 380 | **identiche** | 10,3 s | 10,4 s |
| FT4 + motore sensibile | 380 | 380 | **identiche** | 12,4 s | 10,7 s |
| multithread di serie | 1110 | 1110 | stessi messaggi, 1 riga con 1 dB in meno | 216,0 s | 213,6 s |
| + motore sensibile | 1110 | 1110 | stessi messaggi, 2 righe con 1 dB/1 Hz | 209,3 s | 222,0 s |
| + drift e NB2 | 1116 | 1116 | stessi messaggi, 1 riga con 1 dB/1 Hz | 215,8 s | 223,0 s |
| + rc9 | 1100 | 1100 | stessi messaggi, 2 righe con 1 dB/1 Hz | 211,3 s | 226,3 s |
| multithread 1 ciclo | 1059 | 1059 | stessi messaggi, 1 riga con 1 dB | 51,4 s | 51,2 s |

Le piccole differenze del multithread **non vengono dalla voce 542**: due corse dello **stesso decoder di prima**
(«prima1» e quella del profilo) danno anche loro una riga diversa di 1 dB e 1 Hz. È sempre la stessa stazione, a
2098 Hz, vicina a un'altra: con 2 thread l'ordine delle sottrazioni dipende da chi finisce prima, e il resto del
segnale cambia di poco. I casi a un thread (beta8, FT4) sono identici byte per byte. Le differenze di CPU fra
«prima» e «dopo» sui 40 periodi sono il rumore del PC carico (le build di altre sessioni giravano in contemporanea):
il guadagno vero si legge nei banchi qui sotto.

### 3.1 I file `nbm_*.cfg` si riscrivono solo quando cambiano

**Prima.** A ogni decodifica la GUI (`MainWindow::nbmWriteDriftConfig`, nel thread della finestra, proprio quando parte
il decoder) riscriveva tutti e quattro i file `nbm_drift.cfg`, `nbm_sens.cfg`, `nbm_rc9.cfg` e `nbm_b8add.cfg`, anche
quando il contenuto era lo stesso. Il contenuto cambia di rado: impostazioni, frequenza, regolatore del carico.

**Dopo.** Nuovo `widgets/NbmCfgWrite.hpp`. Ricorda l'ultimo testo scritto per ogni file e riscrive il file solo se il
testo è cambiato, se il file non c'è più (per esempio se qualcuno ha svuotato la cartella temporanea) o se qualcun altro
l'ha riscritto (dimensione o data diverse da quelle lasciate da NBMODES: lo ha chiesto la revisione). Se una scrittura
fallisce, riprova alla decodifica dopo. I byte scritti sono gli stessi di prima: lo controlla la prova
`test_nbm_cfg_write`. Il decoder li legge come prima a ogni decodifica e trova lo stesso testo.

**Misura** [misura], banco Qt con il codice vecchio e quello nuovo, 200 decodifiche × 3 giri sull'i7 con l'antivirus:
**da 2,3-2,8 ms a 0,26-0,33 ms a decodifica (−88%)**. Sui PC vecchi con disco meccanico e antivirus il guadagno è
maggiore [stima]: ogni file riscritto passa per l'antivirus. In più, quattro scritture in meno sul disco a ogni periodo
(5.760 l'ora in FT8).

### 3.2 Il timer di WSJT-X costa il 93% in meno a chiamata

**Prima.** `lib/timer_impl.f90` è il cronometro interno di WSJT-X: scrive `timer.out` e la GUI lo usa per i tempi
delle passate. A ogni chiamata leggeva l'ora con `secnds(0.0)`, che passa per l'ora locale, e chiudeva con un `flush`
del file. Tutto questo dentro la sezione critica di OpenMP, quindi un thread alla volta. In beta8 le chiamate sono
circa **17.500 a periodo** FT8; in FT4 circa 1.500.

**Dopo.** Una nuova funzione `nbm_now()` legge il contatore del sistema (`system_clock`, intero a 64 bit: niente
ora locale, nessuna API nuova; come `secnds` riparte ogni 24 ore, così la precisione resta di qualche ms anche con il
decoder acceso per giorni). Il `flush` a ogni chiamata resta solo con la traccia accesa (`limtrace>0`, spenta di
serie). Il `flush` delle statistiche finali c'è ancora, quindi `timer.out` è completo come prima. Il timer non tocca i
dati del decoder: misura solo i tempi.

**Misura** [misura], micro-banco con 1 milione di chiamate, 3 giri:

| | a chiamata | 17.500 chiamate (un periodo beta8) |
|---|---|---|
| prima (`secnds` + `flush`) | 1,06-1,95 µs | 19-34 ms |
| senza `flush` | 0,53-0,98 µs | 9-17 ms |
| **dopo** (`system_clock`, senza `flush`) | **0,055-0,15 µs** | **1-2,6 ms** |

Sul decoder intero è circa l'1% della CPU di beta8. Nel giro di confronto resta dentro il rumore del PC carico (CPU
28,0/27,9 s prima, 28,6/27,7 s dopo): il guadagno è vero ma piccolo. Conta di più sui PC vecchi, dove la sezione
critica blocca anche l'altro thread.

### 3.3 Il mouse sulla cascata ridisegna solo le strisce delle linee bianche

**Prima.** Nella cascata (CPlotter) le linee bianche che seguono il mouse facevano ridisegnare **tutto il widget** a ogni
movimento del mouse (`refresh ()` → `update ()`). Il movimento arriva fino a 60-125 volte al secondo. Su un PC senza
GPU utile la cascata si disegna sulla CPU: sotto i 6 GB di RAM NBMODES non usa la GPU per la cascata.

**Dopo.** `CPlotter::refreshHover ()` chiede il ridisegno solo di due strisce larghe pochi pixel: quella dove le linee
erano e quella dove vanno adesso. Il disegno (`paintTo`) è lo stesso, e Qt ritaglia tutto il resto. Con la cascata su
GPU (`m_glView`) non cambia niente: si ridisegna tutto come prima. Come prima, l'uscita del mouse non ridisegna: le linee
vecchie si cancellano alla riga nuova della cascata o al rientro del mouse. La cascata ricorda sia dove ha disegnato le
linee sia dove le ha chieste l'ultima volta, così le cancella anche se nel frattempo una foto della finestra (`grab ()`)
ha rifatto il disegno fuori schermo (caso trovato dalla revisione).

**Prova** `test_plotter_hover` (offscreen): copia nello «schermo» solo la regione chiesta da un ridisegno intero e
controlla che il risultato sia **identico pixel per pixel** a un ridisegno intero. Lo fa per movimenti piccoli e
grandi, per l'uscita e il rientro del mouse, per due movimenti con un solo ridisegno, per una foto della finestra fatta
dopo l'uscita e per le barre spente.

**Misura** [misura], cascata 1600×400 sulla CPU: a ogni movimento del mouse il ridisegno intero costa
**1,40-1,73 ms**, quello delle sole strisce **0,034-0,051 ms (−97%)** (3 corse, 200 movimenti ciascuna, disegno in
un'immagine sull'i7). Con il mouse che si muove (60-125 movimenti al secondo) erano 85-215 ms di CPU al secondo, cioè
l'8-21% di un core dell'i7; ora 2-6 ms al secondo. Sui PC vecchi, 2-3 volte più lenti [stima], la cascata poteva
prendere metà di un core solo per seguire il mouse.

## 4. Proposte da decidere con IC8TEM (non fatte)

Guadagno sui PC vecchi (2 core, 4 GB) e rischio. Le prime tre sono quelle che contano di più.

| # | Proposta | Guadagno | Rischio | Perché non è stata fatta |
|---|---|---|---|---|
| **D1** | Multithread di serie sui PC a 2 core e 4 GB: partire con 1-2 cicli e sensibilità 2, oppure con il regolatore del carico già al livello 1, invece di aspettare le decodifiche in ritardo | **molto alto**: 5,4 → 1,3 s di CPU a periodo (−76%) | **medio**: −4,6% di righe sulla banda affollata del banco (1059 contro 1110); in banda tranquilla quasi niente [stima] | cambia le decodifiche: decide IC8TEM |
| **D2** | Bilanciare i 2 thread del multithread (oggi 71% e 29%): dividere i candidati a metà invece che a blocchi | alto: fino a −30% di tempo d'orologio su 2 core [stima] | medio: l'ordine delle sottrazioni cambia; righe forse diverse | va provato sui 40 periodi e in aria |
| **D3** | `tanhf` e `hypot` più veloci nella BP della LDPC (8% + 4% del multithread) | 5-10% di CPU [stima] | alto: cambiano gli ultimi bit e alcune decodifiche al limite | i bit diversi danno righe diverse |
| D4 | Il decoder rilegge a ogni decodifica i quattro file `nbm_*.cfg`: tenerli in memoria e rileggerli solo se cambia la data del file, o usare un file solo | piccolo: circa 1 ms a decodifica [stima] | basso | tocca il protocollo fra GUI e decoder: meglio in una voce sua |
| D5 | La tabella degli hash (`nbm_hash_end`) si scrive prima di consegnare le righe: 7 ms con l'antivirus | piccolo: 7 ms di ritardo in meno a periodo | basso | ordine delle cose alla fine della decodifica: da provare |
| D6 | La «wisdom» di FFTW si salva solo all'uscita; la fase tardiva beta8 la importa e la esporta a ogni processo | piccolo | basso | va toccata con la D7 |
| **D7** | Fase tardiva: oggi un processo nuovo a ogni periodo (150-400 ms solo per partire sui PC vecchi [stima]) → un processo che resta acceso | alto per chi usa la fase tardiva | medio: processo in più da sorvegliare | lavoro grande. **Misurata il 24/12 (voce 744) e non fatta**: circa 0,1 s di CPU a periodo in meno, contro 24-32 MB di RAM sempre occupati |
| D8 | NB2 ridecodifica tutto due volte (con e senza): farlo solo dove serve | medio con NB2 acceso | medio | cambia le decodifiche con NB2 |
| D9 | beta8 tardiva su tre stadi → solo lo stadio 50 | medio | medio | cambia le righe tardive |
| D10 | `ft8_a8d` fa circa 24.000 FFT dentro una sezione critica (percorso beta8) | medio su 2 core | medio | va riscritto con piani FFTW per thread |
| **G1** | **La memoria della GUI cresce di 11-49 MB l'ora** (vedi 2.4): cercare chi trattiene memoria (righe delle decodifiche, mappe, cache delle icone, `QPixmap` della cascata) | **alto** sui PC da 4 GB accesi tutto il giorno | basso da cercare, medio da correggere | serve una corsa lunga del programma vero, che stasera era aperto per IC8TEM |
| G2 | Lo strato dei marcatori della cascata si fonde su tutto il widget a ogni riga nuova: limitarlo al rettangolo che serve | medio senza GPU [stima] | basso | va misurato dal vivo |
| G3 | `nbmFitMainArrangement` ogni 2 s anche se non cambia niente | piccolo-medio | basso | tocca la disposizione (voci 536 e 538 appena unite) |
| G4 | `statusAudio` riscritto ogni 2 s con lo stesso testo rifà la disposizione: scrivere solo se il testo cambia | piccolo | basso | idem |
| G5 | Piccole cose nei timer della GUI: `findChild` ogni 400 ms in `nbmWaitPounceSync`; `setToolTip` di `cbCQonly` 10 volte al secondo; `QFile(txboth).exists` 10 volte al secondo; `QSettings` `NBM/HoldWhenDxBusy` a ogni giro; espressioni regolari non statiche (`verified_call_regex` per ogni riga di ALL.TXT, `mainwindow_late.cpp` righe 390 e 683); `nbmNoteRadioDecode` che legge `QSettings` per ogni riga; `m_2DPixmap` copiato a ogni riga; timer che girano anche con la finestra ridotta a icona | piccolo ognuna, insieme medio | basso | molti file della GUI toccati anche da altre voci: meglio un giro a parte dopo la 1.12.0 |
| G6 | Registro verboso scritto in modo sincrono | piccolo | — | già studiato nella voce 487 |
| G7 | `symspec` (spettro per la cascata) gira nel thread della GUI | medio sui PC lenti | medio | lavoro grande |
| G8 | Il riquadro delle decodifiche tiene 2000 righe (`QTextEdit`): 500-1000 basterebbero sui PC da 4 GB | piccolo in RAM, medio nello scorrimento | basso | è una scelta di IC8TEM |

## 5. Che cosa NON conviene fare, e perché

- **`-ffast-math` e `-march=native`**: cambiano i calcoli in virgola mobile (righe diverse). `-march=native` darebbe
  poi un programma che va solo su processori uguali a quello della build: sui PC vecchi si chiuderebbe subito.
- **Decodifica sulla GPU (OpenCL, Vulkan, CUDA)**: su Windows 7 i driver adatti spesso non ci sono. I lotti di FT8
  sono piccoli (qualche centinaio di candidati), quindi la copia verso la GPU costa quanto il calcolo. Inoltre l'80% del
  tempo è LDPC con molti salti, che sulla GPU va male. La GPU resta utile solo per disegnare la cascata, come oggi (dai
  6 GB in su).
- **Più thread su 2 core**: il multithread usa già 2 thread sui PC da 4 GB. Con 3 thread su 2 core i thread si
  rubano il processore a vicenda e anche la GUI e l'audio ne soffrono.
- **`FFTW_ESTIMATE` al posto dei piani misurati**: piani diversi danno ultimi bit diversi, quindi righe diverse.
- **Registro verboso asincrono**: se il programma si chiude male, si perdono proprio le righe che servono a capire
  perché (voce 487).
- **Togliere del tutto il timer di WSJT-X**: le prove cercano `timer.out`, e dopo la correzione 3.2 costa
  pochissimo.
- **Rendering Qt con OpenGL o ANGLE per tutta la finestra**: NBMODES disegna i widget sulla CPU (raster), e sui PC
  vecchi è la scelta più sicura. Con driver vecchi OpenGL dà finestre nere. ANGLE serve a Qt Quick, non ai widget.
  La cascata usa già la GPU dove conviene.

## 6. Che cosa non è stato provato

- **Il programma vero con la finestra**: stasera, dalle 23:27, IC8TEM usava il programma installato. Per non
  disturbarlo non è stata aperta nessuna finestra di prova, e comunque prima delle 24 vale la regola di niente
  grafica di giorno. La correzione della cascata è provata solo offscreen (`test_plotter_hover`, pixel per pixel).
- **Un PC vecchio vero**: i 2 core sono simulati con l'affinità sull'i7. I numeri «sul PC vecchio» sono stime.
- **La fase tardiva MSHV** non è stata misurata a parte: il banco `nbm_ft8_late_bench` c'è, se serve.

**Da provare (IC8TEM):** in aria, passare il mouse sulla cascata (con e senza GPU) e guardare che le linee bianche si
muovano e si cancellino bene, anche uscendo dalla finestra; controllare che `timer.out` si scriva ancora; lasciare il
programma acceso qualche ora e confrontare le righe RISORSE (proposta G1).
