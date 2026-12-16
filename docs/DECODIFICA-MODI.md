# Come NBMODES decodifica i modi digitali

Documento tecnico, 16/12/2026. Descrive la **1.10.0** (commit `fd9ff586d`, ramo `rel1100`). Tutti i numeri di riga
si riferiscono a quel commit.

## Come leggere questo documento

- Ogni capitolo e ogni scheda **cominciano con poche righe in parole semplici**. Chi vuole solo l'idea legge quelle e salta
  il resto.
- Sotto c'è la parte per i tecnici: numeri, passaggi e la **fonte** di ogni fatto, nella forma `file:riga (funzione)`.
- I fatti senza segno sono **letti nel codice eseguibile**. Gli altri hanno un segno:
  - **[commento]**: lo dice solo un commento nel codice, non il codice stesso;
  - **[calcolo]**: un numero ricavato da noi dalle costanti del codice (per esempio 12000/1920 = 6,25 baud);
  - **[misura]**: una misura fatta da noi, con il documento dove è scritta;
  - **[doc]**: preso da un nostro documento (manuale, `docs/`), non ricontrollato nel codice.
- Niente qui è scritto a memoria. Dove il codice non dice una cosa, c'è scritto **«non trovato»**.
- Testi e figure degli articoli originali non sono copiati. Chi ha inventato i modi e i codici è nel capitolo 14 e in
  `docs/PROVENIENZA.md`.

### Modi trattati e modi lasciati fuori

| Gruppo | Modi con una scheda |
|---|---|
| Veloci HF | FT8 (con SuperFox), FT4, FT2 |
| Segnali deboli ed EME | Q65, JT65 |
| Propagazione | WSPR |
| Meteor scatter | MSK144, MSKMS, FSK441, FSK315, JTMS, ISCAT-A/B, JT6M |
| Altri | Echo; PI4 solo con una nota |

**Fuori:** JTTY, FST4, FST4W, QRA64, JT4 e JT9 sono nascosti dal 29/11 (voce D6 di `docs/REQUISITI-IC8TEM.md`; codice a
`widgets/mainwindow.cpp:1293-1299`). IC8TEM il 14/12: JTTY, FST4, QRA64 e JS8Call «non mi interessano». Il loro codice
arriva da WSJT-X e resta nei sorgenti, ma qui non si descrive.

**Attenzione a tre modi:**
- **Q65 e JT65** sono **spenti di serie**, perché non sono mai stati collaudati in aria. L'operatore li sblocca con un
  avviso: `widgets/NbmExperimentalModes.hpp:36-40` (struttura `Unlocked`, tutti e due `false`).
- **FT2** non si sceglie dalla barra dei modi: il pulsante è grigio (`widgets/mainwindow.cpp:2499`,
  `widgets/NbmStrips.cpp:190-196`). Si usa solo nell'ascolto a banda larga (`widgets/NbmWideWatch.cpp:64`).

---

## 1. Dall'antenna al testo

**In parole semplici.** La radio dà un suono. NBMODES lo registra per tutto il periodo (15 s in FT8), poi cerca dentro i
segnali, li «ascolta» tono per tono, trasforma i toni in bit, corregge gli errori e controlla che il risultato sia
giusto. Se è giusto, il messaggio compare sullo schermo. Poi toglie quel segnale dall'audio e ricomincia, per trovare i
segnali più deboli che c'erano sotto.

```
 audio della radio
       |
       v
 [1] campioni a 12000 al secondo, in memoria  ---- tutto il periodo
       |
       v
 [2] spettro: dove c'è energia, a quale frequenza, quando
       |
       v
 [3] sincronismo: cerco i toni fissi che ogni segnale porta con sé
       |            -> candidati (frequenza, istante di inizio)
       v
 [4] demodulazione: per ogni simbolo, quale tono? -> «quanto sono sicuro» di ogni bit
       |
       v
 [5] correzione d'errore (LDPC, Reed-Solomon, ...) e controllo CRC
       |
       v
 [6] messaggio a 77 bit -> testo («CQ IC8TEM JN70»)
       |
       v
 [7] sottraggo il segnale decodificato e rifaccio [2]-[6] (passate)
```

### 1.1 L'audio

- L'audio arriva ai decoder a **12000 campioni al secondo**, interi a 16 bit, in un'area condivisa che tiene fino a 30
  minuti: `commons.h:5-6, 19-31` (struttura `dec_data`, `RX_SAMPLE_RATE` 12000).
- La finestra accumula l'audio e lo passa al decoder: `widgets/mainwindow.cpp:3596`
  (`m_decoderBackend->acceptAudio`).
- Il decoder principale è un **programma a parte**, `nbmodes-decoder` (il `jt9` di WSJT-X rinominato,
  `CMakeLists.txt:2152`). Legge l'audio dalla memoria condivisa: `ShmemDecoderBackend.hpp:13-15` [commento].
- Non passano dal programma a parte: WSPR, JTTY, MSK144 e JT9 veloce (`widgets/mainwindow.cpp:8421-8425`,
  `usesJt9Process`). WSPR ha un suo programma (capitolo 7); MSK144 si decodifica dentro NBMODES.
- I decoder di MSHV (meteor scatter, FT2, PI4) girano **dentro** NBMODES (`widgets/NbmMshvEngine.cpp:77`,
  `new DecoderMs`). MSK144, MSKMS, FT8, FT4 e FT2 ricevono i 12000 campioni; gli altri modi di MSHV lavorano a 11025 e
  NBMODES ricampiona l'audio (`widgets/NbmMshvEngine.cpp:287-320`, `resample12kTo11025`, `decodePeriod`).

### 1.2 Quando parte la decodifica

- La finestra conta i «mezzi simboli» ricevuti e chiama il decoder a punti fissi: `widgets/mainwindow.cpp:3718-3722`.
  La chiamata vera è `MainWindow::decode()` (`widgets/mainwindow.cpp:7148`).
- Dentro il decoder, il modo sceglie il ramo: `lib/jt9a.f90:172-196` e `lib/decoder.f90:59-67`
  (`multimode_decoder_core`). I numeri dei modi sono in `lib/decoder_engine_types.f90:13-26` (FT8=8, FT4=5, JT65=65,
  Q65=66, WSPR=243).

### 1.3 Spettro e sincronismo

**In parole semplici.** Ogni modo manda, in punti fissi del messaggio, alcuni toni sempre uguali: il **sincronismo**. Il
decoder li cerca in tutto lo spettro. Dove li trova, c'è un segnale: sa a che frequenza è e quando è cominciato.

Il sincronismo cambia molto da modo a modo:

| Modo | Sincronismo | Scheda |
|---|---|---|
| FT8 | 3 gruppi di 7 toni (Costas 7×7) | 2 |
| FT4, FT2 | 4 gruppi di 4 toni (Costas 4×4) | 3, 4 |
| Q65 | 22 simboli sul tono più basso | 5 |
| JT65 | tono più basso, nei simboli scelti da una sequenza pseudocasuale di 126 posti | 6 |
| WSPR | un bit di sincronismo dentro ogni simbolo | 7 |
| MSK144 | 8 bit fissi, due volte per trama | 8 |
| FSK441, JTMS, ISCAT, JT6M | prima si cerca un **ping**, poi il sincronismo dentro il ping | 10, 11 |

### 1.4 Demodulazione

**In parole semplici.** Per ogni simbolo il decoder misura quanta energia c'è su ciascun tono possibile. Non decide
subito «è un 1» o «è uno 0»: dà a ogni bit un numero che dice **quanto è sicuro**. Questi numeri (in inglese *soft
bits*, o LLR) aiutano molto la correzione d'errore.

### 1.5 Correzione d'errore e CRC

**In parole semplici.** Il messaggio viaggia con molti bit in più, calcolati in modo che si possano ricostruire i bit
sbagliati. Dopo la correzione, un piccolo controllo (il **CRC**) dice se il risultato è davvero un messaggio o solo
rumore che «sembra» un messaggio.

| Codice | Modi | Come si decodifica in NBMODES |
|---|---|---|
| LDPC (174,91) + CRC-14 | FT8, FT4, FT2 | BP (propagazione delle probabilità) poi OSD; in FT8 multithread anche superldpc |
| LDPC (128,90) + CRC-13 | MSK144 | solo BP, 10 iterazioni |
| LDPC (32,16) | MSK144 messaggi brevi (Sh) | BP |
| LDPC (128,80) + hash a 8 bit | MSKMS | BP di MSHV |
| QRA (15,65) su GF(64), CRC-12 non trasmesso | Q65 | scambio di messaggi, poi lista |
| Reed-Solomon (63,12) | JT65 | Franke-Taylor, a decisione morbida |
| convoluzionale K=32, r=1/2 | WSPR, PI4 | Fano |
| polare Q-ario (127,50) su GF(128) | SuperFox | decoder polare di IV3NWV |
| nessuno | FSK441, FSK315, JTMS, ISCAT, JT6M | carattere per carattere, il tono più forte |

Le fonti sono nelle schede.

### 1.6 Il messaggio a 77 bit

**In parole semplici.** FT8, FT4, FT2, Q65 e MSK144 mandano sempre **77 bit**. Gli ultimi 3 bit (i3) e i 3 prima
(n3) dicono il tipo di messaggio. Un nominativo lungo o strano viaggia come un **hash**, un numero corto: il programma
lo ritrova solo se ha già sentito quel nominativo.

- Spacchettamento: `lib/77bit/packjt77.f90:1032` (`unpack77`) e `:1920-1931` (`unpack77_core`, smista i3 da 0 a 5;
  i3 da 6 in su fallisce).
- Sottotipi con i3=0 [commento]: 0.0 testo libero (`:1959`), 0.1 DXpedition (`:1972`), 0.3 e 0.4 Field Day
  (`:2003-2004`), 0.5 telemetria (`:2036`). Il tipo 3 è RTTY contest, il tipo 5 EU VHF (`:2196-2325`).
- Hash dei nominativi: `ihashcall` (`:491-545`); tabelle da 10, 12 e 22 bit (`save_hash_call_core`, `:562-598`).
- JT65 usa il formato vecchio a **72 bit** (`lib/extract.f90:222`, `unpackmsg`); WSPR un formato suo a **50 bit**
  (`lib/wsprd/wspr_decoder.c:1171-1192`); PI4 8 caratteri in **42 bit** (`mshv/HvDecoderMs/decoderpi4.cpp:723-744`).

### 1.7 A priori (AP)

**In parole semplici.** Durante un QSO il programma **sa già** buona parte di quello che arriverà: il mio nominativo,
quello del DX, forse «RR73». Allora fissa quei bit come certi e lascia al decoder solo il resto. Così si decodificano
segnali più deboli. Il rischio: con quasi tutti i bit fissati, anche il rumore può «sembrare» il messaggio atteso. Per
questo NBMODES ha il **filtro a priori** (capitolo 2.3, punto D).

### 1.8 Sottrazione e passate

**In parole semplici.** Un segnale forte copre quelli deboli vicini. Quando il decoder ha decodificato un segnale, lo
**ricostruisce** e lo **toglie** dall'audio. Poi ricomincia sull'audio «pulito» (una nuova **passata**).

---

## 2. FT8

**In parole semplici.** Un messaggio FT8 dura circa 12,6 secondi, usa 8 toni a 6,25 Hz l'uno dall'altro e porta 3
gruppi di toni fissi (all'inizio, a metà e alla fine) per farsi trovare. NBMODES lo decodifica con più motori, uno dopo
l'altro: il decoder multithread di JTDX, superldpc di Decodium, il motore sensibile e la fase tardiva (MSHV, Decodium,
WSJT-X beta8). Ogni motore cerca quello che il precedente non ha trovato.

### 2.1 Il segnale

| | Valore | Fonte |
|---|---|---|
| Simboli | 79 = 58 dati + 21 sincronismo (3 Costas 7×7) | `lib/ft8/ft8_params.f90:2-5` |
| Toni | 8, con codice Gray `0,1,3,2,5,6,4,7` | `lib/ft8/ft8b.f90:18, 56` |
| Campioni per simbolo | 1920 a 12000 Hz | `ft8_params.f90:6` |
| Velocità | 6,25 baud [calcolo] | `lib/ft8/ft8_downsample.f90:31` |
| Durata del segnale | 12,64 s [calcolo] | `ft8_params.f90:7` (NZ=151680) |
| Periodo | 15 s (NMAX = 15·12000) | `ft8_params.f90:8` |
| Banda | non c'è una costante; il filtro tiene da f0−1,5·baud a f0+8,5·baud | `ft8_downsample.f90:33-36` |
| Codice | LDPC (174,91): 77 bit + CRC-14 | `ft8_params.f90:2` [commento]; CRC `lib/crc.f90:7, 131` |

### 2.2 Il decoder di WSJT-X, passo per passo

Funzioni: `lib/ft8_decode.f90` (`decode`), `lib/ft8/sync8.f90` (`sync8`), `lib/ft8/ft8b.f90` (`ft8b`).

1. **Spettri.** FFT di 3840 punti ogni quarto di simbolo: risoluzione 3,125 Hz [calcolo] (`sync8.f90:31-46`). La linea
   di base del rumore: `get_spectrum_baseline` (`sync8.f90:47`).
2. **Candidati.** Correlazione con i tre gruppi Costas `3,1,4,0,6,5,2` ai simboli 0, 36 e 72; si prende il migliore fra
   «tutti e tre» e «gli ultimi due» (`sync8.f90:26, 65-86`). Tempo cercato: ±2,5 s intorno a 0,5 s [commento]
   (`sync8.f90:5-7, 92-101`). Normalizzazione al 40° percentile (`:104-119`).
   - Soglia: 1,3; con profondità 1 o 2 sale a 2,1 (`ft8_decode.f90:288-289`).
   - Al massimo 1000 candidati (`ft8_decode.f90:145`). Doppioni entro 4 Hz e 0,04 s: resta il migliore
     (`sync8.f90:152-164`). I candidati entro 10 Hz dalla frequenza RX vanno per primi (`:171-179`).
   - Modifica NBMODES: si esaminano tutti i bin; oltre il millesimo candidato la soglia sale a 1,6 (`sync8.f90:120-133`).
3. **Discesa di frequenza.** Il segnale si sposta a banda base e si ricampiona a 200 Hz, cioè 32 campioni per simbolo
   (`ft8_downsample.f90:6, 27, 46`; `ft8b.f90:111`).
4. **Ritocco di tempo e frequenza.** Tempo ±10 campioni (`ft8b.f90:121-129`, `sync8d`), frequenza ±2,5 Hz a passi di
   0,5 Hz (`:133-154`), poi tempo fine ±4 campioni (`:157-164`).
5. **Controllo del sincronismo.** Sui 21 toni di sincronismo ne servono più di 6 giusti (7 con la seconda metrica, 8
   con profondità bassa), altrimenti il candidato si scarta (`ft8b.f90:177-196`).
6. **Bit «morbidi».** Il decoder guarda 1, 2 o 3 simboli insieme e ricava 5 serie di metriche (`ft8b.f90:198-269`). Sono
   le passate 1-5 senza a priori (`:271-307`).
7. **LDPC.** `decode174_91` (`lib/ft8/decode174_91.f90`): fino a 30 iterazioni di BP (`:27`), con arresto anticipato se
   non migliora (`:100-103`); il CRC-14 si controlla quando le parità tornano (`:74-88`). Se BP non basta, **OSD**
   (ricerca delle parole di codice più vicine) fino a 2 volte, ordine 2 (`ft8b.f90:442-453`;
   `lib/ft8/osd174_91.f90:21-25`). Con profondità 1 solo BP (`ft8b.f90:443-444`).
8. **Scarti contro i falsi.** Si scarta se gli errori corretti sono più di 36, se la parola è tutta a zero, se i3/n3 non
   hanno senso, se il testo non si spacchetta, se ha /R o «TU;» fuori dai contest, o se il sincronismo è scarso e l'SNR
   sotto −25 dB (`ft8b.f90:459-501`).
9. **A priori.** Tipi da 1 a 6 secondo il punto del QSO (`ft8b.f90:80-94` [commento]). Bit fissati: tipo 1 e 2 i bit
   1-29 e 75-77; tipo 3 i bit 1-58 e 75-77; tipi 4-6 tutti i 77 (RRR, 73, RR73) (`:337-437`). Niente AP lontano dalla
   frequenza RX/TX per i tipi più forti, in Fox, in Hound sopra 950 Hz, o se manca il nominativo (`:330-335`).
10. **Sottrazione e passate.** 3 passate (2 con profondità 1) (`ft8_decode.f90:283-285`). Ogni segnale decodificato si
    ricostruisce e si toglie: `subtractft8` (`lib/ft8/subtractft8.f90:11, 49-63`). Modifica NBMODES (voce 1): la terza
    passata si salta se la seconda non ha tolto niente (`ft8_decode.f90:305-308`).

**Decodifiche anticipate.** Il decoder di WSJT-X può partire prima della fine del periodo, a 41 e 47 mezzi simboli
(circa 11,8 e 13,5 s [calcolo]) (`widgets/mainwindow.h:1332`; `widgets/mainwindow.cpp:3535-3537`). **Ma con il
multithread acceso e l'«Avvio del decoder» di serie (3) le anticipate non partono**: la condizione è a
`widgets/mainwindow.cpp:3719-3723`, il valore di serie a `widgets/mainwindow_settings.cpp:613`. In quel caso la
decodifica finale è a 49 mezzi simboli, circa 14,1 s [calcolo] (`widgets/mainwindow.cpp:3533`).

### 2.3 I motori di NBMODES, in ordine

```
 fine periodo (circa 14,1 s)
   |
   v
 [A] FT8 multithread di JTDX (ft8var), acceso di serie
   |   per ogni candidato:  BP -> OSD -> superldpc -> (motore sensibile, solo ultima passata)
   v
 [B] a8, NB2, recupero drift, riparazione impulsi, prova SuperFox   (stesso programma)
   |
   v
 righe sullo schermo
   |
   v
 [C] fase tardiva, se il PC ha tempo:  MSHV  +  Decodium  +  WSJT-X beta8   -> righe «(L)»
   |
   v
 [D] filtro a priori: le righe AP deboli aspettano una conferma
```

**[A] Multithread di JTDX (ft8var).** Acceso di serie (`widgets/mainwindow_settings.cpp:573`,
`MultithreadedFT8decoder`). Fa 3, 6 o 9 passate secondo i cicli 1, 2 o 3 (`lib/ft8var/ft8_decodevar.f90:177-186`).
- Thread: «Auto» secondo la RAM, 2 thread fino a 4,7 GB, 4 fino a 8,7 GB (`widgets/NbmHostDialogs.cpp:139-146`,
  `autoFt8Threads`); se resta 0 decide il decoder dai core (`lib/ft8_engine_kernel.f90:345-356`); con poca RAM libera,
  un thread solo (`widgets/mainwindow.cpp:7406`).
- Per ogni candidato (`lib/ft8var/ft8bvar.f90:2212-2264`, `ft8bvar`):
  1. **BP**, e se fallisce **OSD** con profondità 3, 4 vicino al QSO, 5 col «decodifica ancora» (`:2216-2235`);
  2. **superldpc** (Decodium, IU8LMC) solo sui candidati falliti: modo 2, di serie (`:2237-2240`;
     `lib/superldpc/nbm_sldpc.cpp:30-33`). Versione AVX2+FMA o SSE2 scelta all'avvio (`nbm_sldpc.cpp:20-29`); su
     processori non x86 non decodifica (`:52-55`). **Gira solo qui**, nel FT8 multithread;
  3. **motore sensibile**, solo se anche superldpc ha fallito, solo nell'ultima passata: superldpc più profondo,
     norder 6 invece di 2 (`ft8bvar.f90:2247-2252`; `nbm_sldpc.cpp:86-104`). Spento di serie
     (`widgets/mainwindow_nbmlayout.cpp:13498-13511`). La sua riga si usa solo se nessun altro motore ha trovato quel
     segnale (`ft8bvar.f90:2241-2246` [commento], `:2491`); sullo schermo porta un «?»
     (`lib/decoder_callbacks.f90:525-526`).
- Doppioni fra i thread: stesso messaggio entro 45 Hz, vince il primo (`ft8_decodevar.f90:254-285`, `find_dupes`).

**[B] Dopo il multithread**, nello stesso programma (`lib/ft8_engine_kernel.f90`): passata a8 (`:455`), NB2 se acceso
(`:561-569`), recupero del drift da 144 MHz in su se il DX manca (`:570-587`), riparazione degli impulsi (`:599-608`),
prova SuperFox (`:615-632`, scheda 2.5).

Se il multithread è spento, al posto di [A] gira il decoder di WSJT-X del capitolo 2.2 (`ft8_engine_kernel.f90:508`).

**[C] Fase tardiva** (`widgets/mainwindow_late.cpp`). Parte solo dopo la finale (`widgets/mainwindow.cpp:9744`,
`nbmLateMaybeStart`) sull'audio copiato (`mainwindow_late.cpp:102-122`). **Si salta** se il regolatore del carico
chiede una pausa, se la tardiva precedente non ha finito, se la finale ha impiegato più di 3,5 s, o se il processore ha
un solo thread (`:135-143`). Tre fonti:
- **MSHV**, dentro NBMODES (`:155-186`);
- **Decodium**, programma esterno `nbmodes-decodium` (`:202-293`). Non parte prima di Windows 10, perché è compilato
  con Qt6 (`:188-199`). Pausa di 4 periodi se impiega più di 12 s in FT8 (`:254-258`); spento per la sessione dopo 3
  errori di fila (`:240-245`);
- **WSJT-X beta8**, `nbmodes-decoder` con profondità 3 e senza multithread (`:309-337`). Pausa di 4 periodi oltre 10 s
  (`:348-352`).

Le righe nuove portano «(L)» (`Decoder/DecoderAnnotations.hpp:32`). Doppioni: confronto sulle prime 3 parole
(`mainwindow_late.cpp:52-61`), memoria di 2 minuti (`:467-494`). Anti-falsi: ogni nominativo deve essere in
ALLCALL7/CALL3, sentito nell'ultima ora, il mio o quello del DX (`:498-549`).

**[D] Filtro a priori.** Acceso di serie, trattiene le righe AP sotto −22 dB finché non arriva una conferma; di serie
non vale da 50 MHz in su (`widgets/NbmApBenchmark.cpp:286-288`, `:89-91`). Conferma da PSK Reporter valida 5 minuti
(`widgets/NbmApFilter.hpp:151`). Anche le righe tardive passano da qui (`mainwindow_late.cpp:414-419`).

**Rete N2.** Giudica le righe FT8/FT4 dubbie: le segna in grigio con ⚠, **non le toglie mai**
(`widgets/displaytext.cpp:1790-1820`). Tutte le reti leggere hanno un tetto del 5% della CPU
(`widgets/NbmNetLearn.hpp:32-35`).

### 2.4 PC lenti

**In parole semplici.** Se la decodifica impiega troppo, NBMODES alleggerisce il lavoro un gradino alla volta, e lo
riprende quando il PC torna libero.

- Tempo disponibile per la finale: 4 s in FT8, 2 s in FT4 (`widgets/NbmDecodeLoad.hpp:163-168`,
  `decode_budget_ms`).
- Si sale di un gradino oltre il tempo, di due oltre il 175%; si scende dopo 6-48 decodifiche sotto il 45%
  (`NbmDecodeLoad.hpp:129-150`, `observe`).
- Gradini del FT8 multithread (`NbmDecodeLoad.hpp:22, 31-43`, `ft8_work_at`): candidati al 60, 40 e 25%; sensibilità
  da 3 a 2; un ciclo in meno alla volta; sensibilità da 2 a 1.
- Con poca RAM libera: FT8 a un thread e G7VRD in pausa (`widgets/mainwindow.cpp:21004-21022`, `nbmRamWatchdog`).

### 2.5 SuperFox

**In parole semplici.** Il SuperFox è una DXpedition che trasmette un solo segnale largo, con molti messaggi dentro,
protetti da un codice diverso da quello di FT8.

- Codice polare Q-ario (127,50): `lib/superfox/sfrx_sub.f90:32` (`sfox_init(7,127,50,…)`), decodifica
  `qpc_decode2` (`:60`).
- In Hound: `sfrx_decode` nei periodi pari (`lib/ft8_engine_kernel.f90:250-254`).
- In FT8 normale: voce «Riconosci il SuperFox anche in FT8 normale», accesa di serie se il PC ha almeno 4 CPU logiche
  (`widgets/mainwindow_superfox.cpp:41-45, 62-65`). Solo nei periodi pari, se la finale ha finito entro 16 s
  (`ft8_engine_kernel.f90:615-627`); ricerca a 750 ± 200 Hz (`lib/nbm_sfprobe.f90:1-11, 21-22`).

### 2.6 Limiti, soglie e costo

- [misura] Banco del 9/12 su WAV simulati, profondità 3: tutti decodificati fino a −19 dB, 12 su 20 a −21 dB, nessuno a
  −23 dB; 1,0-1,4 s per WAV; nessuna decodifica falsa. Su WAV veri 3,4-4,2 s per WAV. PC carico di compilazioni,
  modello non scritto (`docs/BENCHMARK-FINE-PROGETTO.md:26-41, 101-107`).
- [misura] PC a 8 thread logici, carico: 1,36 s di CPU per WAV, picco di 31 MB, 4 thread (`docs/V89-RISORSE.md:54-59`).
- [misura] Candidati ridotti, su 40 WAV, PC non scritto: al 40% −13% di tempo; al 25% −26% di tempo e −0,9% di righe
  (`widgets/NbmDecodeLoad.hpp:18-20` [commento]).
- [misura] Fase tardiva su 350 periodi: beta8 +4-5% di righe, MSHV +2,1% (`widgets/mainwindow_late.cpp:5-6, 153-154`
  [commento]).
- [doc] Motore sensibile: FT8 +3 righe su 50 periodi e circa +4% di CPU (`manual/manuale-it.md:1689`).
- **Non misurato** su un PC vecchio vero (Windows 7, 2 core, 4 GB) per la catena completa A-B-C.

### 2.7 In prova: voce 439 (non nella 1.10.0)

**In parole semplici.** Nel decoder FT8 multithread ci sono tre aggiunte nuove: pezzi del JTDX più recente (rc9), il
decoder di WSJT-X b8 che cerca righe in più dopo il multithread, e la memoria FT8SD anche per i nominativi composti.
Sono state misurate. **rc9 e b8 di serie sono spente**: perdono decodifiche vere o ne aggiungono di false rispetto
alla 1.10.0, e restano per le prove. **La memoria FT8SD dei composti è accesa di serie** (IC8TEM, 16/12:
«Accendila»): su 15 minuti veri trova 76 righe in più e ne perde 6.

Codice, al 16/12 (ramo della sessione della voce 439, commit `76d7cb61e`):
- **rc9** (`lib/ft8var/ft8var_rc9.f90`, parti in `ft8_downsamplevar.f90` e `ft8bvar.f90`): ricostruita dal binario
  `jtdxjt9` di JTDX 2.2.160-rc9, che non ha un sorgente pubblico (vedi `docs/PROVENIENZA.md`). Tre parti, che si
  accendono con la maschera `NBM_RC9`: 1 tolta delle portanti, 2 ricerca fine in frequenza a passi di 0,5 Hz, 4 coda
  delle decodifiche anticipate. Dal menu Decodifica, «Parte JTDX rc9 (sperimentale)», si accende tutta.
- **WSJT-X b8 in aggiunta** (`run_b8_extra` in `lib/ft8_engine_kernel.f90`, modo extra in `lib/ft8_decode.f90`): dopo
  il multithread, prima sul residuo e poi sull'audio originale; aggiunge solo le righe nuove, passate dal filtro di
  plausibilità `lib/nbm_plaus.f90` (prefisso in `cty.dat`, locatore a non più di 4500 km dal paese, niente P5).
  Gira per ultimo nella finale, dopo NB2, la riparazione degli impulsi e la prova SuperFox. Modi (`NBM_B8ADD` o
  `nbm_b8add.cfg`): 0 spento (di serie), 1 anche in aria (ritarda la fine della finale fino a 16 s, solo per le
  prove), 2 solo quando si decodificano file. La voce del menu «WSJT-X b8 in aggiunta (sperimentale)» scrive 2.
  In aria il decoder della beta8 c'è già, nella fase tardiva (§ 2.3).
- **FT8SD dei nominativi composti** (`lib/ft8var/ft8_decodevar.f90`, `tonesdvar.f90`, `genft8var.f90`): la memoria dei
  periodi prima tiene anche i messaggi con `<nominativo>` e con `/`. Di serie accesa (`NFT8SDC_DEFAULT=1`); con
  `NBM_FT8SDC=0` torna come nella 1.10.0. Non ha una voce di menu.
- Correzioni della revisione avversaria della voce 439: tabelle dei modelli FT8SD una per thread (prima i thread
  potevano scriversi addosso; `!$omp threadprivate` con gfortran/MinGW non funziona e perdeva circa 200 righe su
  r15), residuo cooperativo che si rimette a posto dopo la sottrazione di rc9, tabelle a7 e degli hash rimesse com'erano
  dopo b8, b8 che non si spegne per sempre dopo un'interruzione.

[misura] Prove da disco con `nbmodes-decoder`, 2 thread. C, DN e N sono sintetici (vere su 667 e su 488; N è solo
rumore); r15 sono 15 minuti veri del 15/12 (7154 righe con la 1.10.0).

| Prova | C | DN | N | r15 rispetto alla 1.10.0 |
|---|---|---|---|---|
| 1.10.0 | 415 | 286 | 1 falsa | — |
| **Di serie, voce 439** (con i composti) | 415 | 286 | la stessa 1 falsa | **+76 / −6** |
| Voce 439 senza i composti (`NBM_FT8SDC=0`) | 415 | 286 | la stessa 1 falsa | +0 / −0 |
| rc9 tutta (`NBM_RC9=7`) | 419 | 285 e la falsa «CQ RP7LJR NP02» | 0 | −81 / +81 |
| rc9 solo parte 1 | 420 | 285 e la stessa falsa | 0 | −78 / +78 |
| rc9 solo parte 2 | 414 | 286 | 1 | −13 / +2 |
| b8 in aggiunta, prima del filtro | 452 | 343 | 1 | +273, con almeno 10 false sicure |
| b8 in aggiunta con il filtro | 424 | 297 | 1 | +330 / −4, false rimaste come «IC8TEM 4G1CYL R AL43», «IW1FWJ F1PBZ R+47» |

- Sui sintetici il filtro di b8 scarta anche righe vere: i nominativi e i locatori sono casuali. Conta r15.
- Le 4 righe perse con b8 vengono dalle sue righe messe nella storia FT8SD: «F4HSB 5Z4VJ KI88», trovata da b8,
  viene ritrovata dal multithread (a9) nei periodi dopo sopra «SQ9BSA VO1BE R-13», che era vera.
- Delle 6 perse con i composti, 5 sono collisioni: una riga composta vera (a9) si prende il posto di un segnale
  vicino. La sesta è «IW2DNI EP2AES -18», una a9 a −17 dB.
- Anche sugli 81 WAV del 15/12 (22:48-23:15) confrontati con l'ALL.TXT di NBMODES ufficiale la rc9 accesa ritrova
  l'1% in meno (sotto −20 dB dal 92 all'87%).
- [misura] CPU su 2 core (affinità 0-1), 1.10.0 e voce 439 alternate due volte. Senza i composti: C 125,4 / 124,9 s
  e 125,1 / 123,8 s; DN 67,1 / 67,2 s e 65,5 / 67,1 s. Con i composti accesi (macchina più carica, quindi più
  rumore): C 142,1 / 138,3 s e 133,1 / 141,7 s; DN 82,1 / 73,5 s e 68,6 / 77,9 s; su r15, nello stesso giro,
  755 s con i composti e 762 s senza. Uguale entro il rumore. In aria, di serie, nella decodifica finale non gira
  niente in più: finisce dove finisce con la 1.10.0 (circa 14,1 s col multithread).
- b8 in aggiunta costa circa +45% di CPU da disco (r15: 1028 s contro 707). Il tempo quasi doppio sui 5 WAV del
  commit `2457dad9c` (da 11,3 a 23,4 s) va con questo; in aria, col modo 1, finirebbe fino a 16 s.
- **FT4**: nessuna modifica.

**Deciso** da IC8TEM il 16/12: l'FT8SD dei composti è accesa di serie («Accendila»), con le 6 righe perse su r15
messe in conto.

---

## 3. FT4

**In parole semplici.** FT4 è un FT8 più veloce per i contest: periodo di 7,5 s, 4 toni, segnale di circa 6 s. Stesso
codice LDPC di FT8, ma serve un segnale più forte.

| | Valore | Fonte |
|---|---|---|
| Simboli | 103 = 87 dati + 16 sincronismo (4 Costas 4×4), 105 con le rampe | `lib/ft4/ft4_params.f90:5-8` |
| Toni | 4, Gray `0,1,3,2` | `lib/ft4/get_ft4_bitmetrics.f90:22, 40` |
| Campioni per simbolo | 576 a 12000 Hz, cioè 20,8 baud [calcolo] | `ft4_params.f90:9` |
| Audio decodificato | 72576 campioni, circa 6,05 s [calcolo] | `ft4_params.f90:12` |

Passi (`lib/ft4_decode.f90`, `decode`):
1. **Candidati dai picchi dello spettro**, non dalla correlazione Costas come in FT8: finestra Nuttall, media su 15 bin,
   divisione per la linea di base (`lib/ft4/getcandidates4.f90:22-50`); soglia 1,18, banda 200-4910 Hz, al massimo
   200 candidati (`ft4_decode.f90:50, 213`; `getcandidates4.f90:44-47, 61`).
2. Discesa a circa 666,7 Hz (`ft4_decode.f90:113`); tempo in 3 tratti, frequenza ±12 Hz a passi di 3 poi ±4 a passi di
   1 (`:265-308`). Scarto se il sincronismo è sotto 1,2 o i bit di sincronismo giusti sono meno di 20
   (`:311, 333-339`).
3. Metriche con 1, 2 e 4 simboli (`get_ft4_bitmetrics.f90:68-71`); bit rimescolati con un vettore fisso
   (`ft4_decode.f90:100-102, 474`).
4. LDPC (174,91) con `decode174_91` (30 iterazioni), OSD di ordine 2, 3 entro 50 Hz dalla RX
   (`ft4_decode.f90:446-452`).
5. A priori tipi 1-6 (`:133-158`); niente AP in Fox/Hound (`:359`).
6. Fino a 3 giri di sottrazione (`:212-246`; `lib/ft4/subtractft4.f90:12`).

Differenze da FT8: niente decodifiche anticipate; candidati dallo spettro; non c'è il limite di 36 errori corretti né lo
scarto i3/n3 di FT8, solo quello del messaggio tutto a zero (`ft4_decode.f90:472`).

In NBMODES: fase tardiva come FT8 (Decodium con `-5 -p 7.5`, pausa oltre 6 s, `mainwindow_late.cpp:202-258`); motore
sensibile con un giro OSD in più fuori dalla finestra RX (`ft4_decode.f90:226-233, 455-466`). **superldpc non gira in
FT4** (capitolo 13).

[misura] Banco del 9/12: pieno fino a −15 dB, 14 su 20 a −17 dB, 6 su 20 a −19 dB; 0,2-0,3 s per WAV
(`docs/BENCHMARK-FINE-PROGETTO.md:26-41`). PC a 8 thread: 0,37 s di CPU, 24 MB (`docs/V89-RISORSE.md:54-59`). [doc]
Motore sensibile in FT4: circa +45% di CPU (`manual/manuale-it.md:1689`).

---

## 4. FT2

**In parole semplici.** FT2 (IU8LMC, 2026) è ancora più veloce: periodo di 3,75 s. Stesso codice di FT8 e FT4. In
NBMODES si usa solo nell'**ascolto a banda larga**, con il decoder di MSHV.

| | Valore | Fonte |
|---|---|---|
| Periodo | 3,75 s | `widgets/NbmMshvEngine.cpp:66`; `widgets/NbmWideModes.hpp:225` |
| Simboli | 103, 288 campioni a 12000 Hz, circa 41,7 baud [calcolo] | `mshv/HvDecoderMs/decoderft2.cpp:141-145, 614, 724` |
| Sincronismo | 4 toni, 4 gruppi Costas da 4 (simboli 1-4, 34-37, 67-70, 100-103) | `decoderft2.cpp:736-753` |
| Codice | LDPC (174,91) [doc, `manual/manuale-it.md:4398`], decodificato da MSHV | `decoderft2.cpp:1914` (`pomFt.decode174_91`) |

- MSHV decodifica i periodi in coda, uno alla volta (`widgets/NbmWideWatch.cpp:534`, `decodeNext`). Un solo thread
  (`mshv/HvDecoderMs/decoderms.cpp:693-694` [commento]).
- La rete N6 salta i canali che probabilmente sono vuoti (`widgets/NbmWideWatch.cpp:490-545`).
- [misura] 5/12, i7-7700 limitato a 2 core logici: circa 4,4% della CPU per canale FT2, contro circa 2% per FT8 o
  FT4; a 20 canali FT2 si salta il 38% dei periodi (`docs/REQUISITI-IC8TEM.md:270-305`).

---

## 5. Q65 (spento di serie)

**In parole semplici.** Q65 è fatto per segnali molto deboli e distorti: EME, scatter, alte frequenze. Usa 65 toni e un
codice di IV3NWV. Può fare la media di più periodi. In NBMODES è **bloccato di serie** perché non è mai stato provato
in aria.

| | Valore | Fonte |
|---|---|---|
| Periodi | 15, 30, 60, 120, 300 s | `lib/q65_decode.f90:421-432` |
| Velocità | 6,67 / 3,33 / 1,67 / 0,75 / 0,29 baud [calcolo] | idem (nsps 1800…41472) |
| Sottomodi | A-E: spaziatura dei toni ×1, 2, 4, 8, 16 | `q65_decode.f90:385`; `widgets/mainwindow.cpp:15622-15634` |
| Simboli | 85: 22 di sincronismo sul tono 0, 63 di dati sui toni 1-64 (65 toni in tutto) | `lib/qra/q65/genq65.f90:63-69`; `q65.f90:23-24` |
| Codice | QRA (15,65) su GF(64); 2 simboli di CRC-12 non trasmessi, quindi 63 in aria [calcolo] | `lib/qra/q65/qra15_65_64_irr_e23.c:2-31, 532`; `q65.c:153-179` |

Passi:
1. Spettri a 8 passi per simbolo (`lib/qra/q65/q65.f90:695`, `q65_symspec`).
2. Prima prova con tutti gli 85 simboli (`q65_ccf_85`, `q65.f90:526, 844`); altrimenti correlazione sui 22 di
   sincronismo (`q65_ccf_22`, `:541, 919`). Tempo ±1 s, fino a 5,5 s in EME (`:488-492`).
3. Decodifica a scambio di messaggi, 40, 60 o 100 iterazioni secondo la profondità, poi controllo del CRC
   (`q65.c:585-602`; `q65_decode.f90:362, 457-462`).
4. **Decodifica a lista**: confronto con i messaggi attesi (`q65_dec_fullaplist`, `q65.f90:1098-1099`) e a priori tipi
   1-6 (`lib/qra/q65/q65_ap.f90:24-54`).
5. **Media fra periodi**, pari e dispari separati, solo con almeno 2 periodi (`q65_decode.f90:364, 413, 538`;
   `q65.f90:748-750`).

Costo: **non misurato** in NBMODES. Il regolatore dei PC lenti non toglie niente in EME
(`widgets/NbmDecodeLoad.hpp:71-74, 94`).

---

## 6. JT65 (spento di serie)

**In parole semplici.** JT65 è il modo classico dell'EME, del 2003. Periodo di un minuto, 65 toni, un messaggio corto
protetto da un codice Reed-Solomon. In NBMODES è **bloccato di serie** come Q65.

| | Valore | Fonte |
|---|---|---|
| Periodo | 60 s | `widgets/mainwindow_modes.cpp:655` |
| Simboli | 126, lunghi 4096/11025 s | `lib/sync65.f90:37`; `widgets/mainwindow.cpp:15540-15545` |
| Spaziatura | 11025/4096 Hz, ×1, ×2, ×4 per A, B, C | idem |
| Sincronismo | tono 0 secondo una sequenza pseudocasuale di 126 posti | `lib/setup65.f90:7-23` |
| Codice | Reed-Solomon (63,12), simboli da 6 bit | `lib/ftrsd/ftrsd2.c:4, 55` |
| Messaggio | 72 bit, formato vecchio | `lib/extract.f90:222` |

Passi: correlazione con la sequenza ogni quarto di simbolo, ritardi da circa −3 a +7,6 s [calcolo]
(`lib/sync65.f90:35-36, 83`; `lib/xcor.f90`); al massimo 50 candidati per passata (`lib/jt65_decode.f90:334`); stima
fine di frequenza, deriva e tempo (`lib/decode65a.f90:31-62`); demodulazione con il primo e il secondo simbolo più
probabile (`extract.f90:126-150`); **Franke-Taylor** a decisione morbida, 100 o 1000 prove (`extract.f90:170`;
`jt65_decode.f90:268-277`). A priori tipi 1-7 (`extract.f90:46-63`). Media fino a 64 periodi
(`jt65_decode.f90:414-427`).

Costo: **non misurato** in NBMODES.

---

## 7. WSPR

**In parole semplici.** WSPR serve a vedere la propagazione con poca potenza. Ogni 2 minuti, un messaggio con
nominativo, locatore e potenza, in 4 toni lentissimi. In NBMODES lo decodifica un programma a parte.

| | Valore | Fonte |
|---|---|---|
| Periodo | 120 s | `widgets/mainwindow.cpp:3910` |
| Simboli | 162 da 8192 campioni a 12000 Hz | `widgets/mainwindow.cpp:15696-15703` |
| Toni | 4, a 1,4648 Hz [calcolo]: tono = sincronismo + 2·bit | `lib/wsprd/wspr_decoder.c:88, 324` |
| Codice | convoluzionale K=32, r=1/2, decodifica Fano | `lib/wsprd/fano.c:6, 19, 25` |
| Messaggio | 50 bit + 31 di coda = 81 [calcolo] | `wspr_decoder.c:760` |

- Sincronismo: vettore fisso di 162 bit (`wspr_decoder.c:64`), ricerca in frequenza, tempo e deriva
  (`:955-962`), poi affinamento (`:1017-1066`).
- In alternativa a Fano il decoder a pila (`wsprd.c:100`); OSD con l'opzione `-o` (`wspr_decoder.c:1151-1156`).
  Sottrazione e più passate (`:793-801, 1237`). Media fra periodi: non trovata.
- In NBMODES: programma esterno `nbmodes-wsprd` (`CMakeLists.txt:148-154`), lanciato da `MainWindow::startP1`
  (`widgets/mainwindow.cpp:3950`). Profondità 1: `-qB`; 2: `-C 500 -o 4`; 3: in più `-d`
  (`widgets/mainwindow.cpp:3917-3933`).

---

## 8. MSK144

**In parole semplici.** MSK144 è il modo del meteor scatter moderno. Il messaggio è una trama brevissima (72 ms) ripetuta
di continuo: basta un **ping** di una meteora che ne porti una o due. NBMODES usa insieme il decoder di WSJT-X e quello
di MSHV.

| | Valore | Fonte |
|---|---|---|
| Trama | 144 bit in 864 campioni a 12000 Hz: 72 ms, 2000 bit/s [calcolo] | `lib/msk144decodeframe.f90:4, 26, 62-67` |
| Toni | 1000 e 2000 Hz [calcolo] | `lib/msk144spd.f90:78-79` |
| Sincronismo | 8 bit `0,1,1,1,0,0,1,0`, ai bit 1-8 e 57-64 | `msk144decodeframe.f90:19, 77-78` |
| Codice | LDPC (128,90) + CRC-13 | `lib/bpdecode128_90.f90:61` |
| Periodo T/R | lo sceglie l'operatore (casella T/R) | `widgets/mainwindow_modes.cpp:902` |

Passi nel decoder di WSJT-X:
1. **Rivelatore di ping**: finestre di una trama a passi di 18 ms; candidato se la metrica supera 3,0 (o 12,0 sulla
   seconda metrica se i candidati sono pochi), al massimo 5 (`msk144spd.f90:74, 92, 137-168`).
2. Sincronismo fine con la forma d'onda del sincronismo (`lib/msk144sync.f90`; `msk144spd.f90:186-206`). Si scarta la
   trama con più di 4 bit di sincronismo sbagliati (`msk144decodeframe.f90:80`).
3. **Solo BP, 10 iterazioni**; si accetta con meno di 18 errori corretti, i3/n3 validi e testo spacchettato
   (`msk144decodeframe.f90:90-108`).
4. **Somma di trame**: nel ping 1, 2 o 3 trame (`msk144spd.f90:40-46`); se non basta, 4, 5 o 7 trame su 8
   (`lib/mskrtd.f90:55-59, 166-193`).
5. **Messaggi brevi (Sh)**: LDPC (32,16), 12 bit di hash + 4 di rapporto; solo se MSK144 non ha decodificato
   (`lib/msk40decodeframe.f90:25, 117-137`; `mskrtd.f90:150-153`).

Il decoder di MSHV (`mshv/HvDecoderMs/decodermsk144.cpp`) fa lo stesso lavoro con soglie diverse: 2,6 in tempo reale
(`:2160`, «tested» [commento]), 3,5 e fino a 16 candidati sul periodo (`:656, 816`), media di 7 trame sul clic
(`:2869`).

**In NBMODES:**
- «Automatico», di serie, vuol dire **sempre tutti e due** i decoder (`widgets/NbmMskDecoders.hpp:44-49`); menu
  Decodifica › Decoder MSK144 (`widgets/mainwindow_nbmlayout.cpp:5127-5151`).
- «Somma delle trame nel ping» accesa di serie (`mainwindow_nbmlayout.cpp:5152-5171`).
- MSK144 si decodifica dentro NBMODES, non nel programma esterno (`widgets/mainwindow.cpp:8421-8425`).

[misura] Banco del codice su canale ideale (`docs/LDPC-128-90-vs-174-91.md:42, 61-65, 79`): soglia al 50% con BP a
Eb/N0 2,48 dB per il (128,90) contro 2,07 dB per il (174,91) di FT8; nessuna decodifica falsa con BP su 50000 parole di
rumore; 375 µs per parola. Sono differenze fra codici, non soglie in aria.

---

## 9. MSKMS

**In parole semplici.** La prima versione di MSK144, con i rapporti in dB del meteor scatter, ripresa da MSHV.

- Sincronismo diverso: `0,1,0,0,1,1,1,0` (`mshv/HvDecoderMs/decodermsk144.cpp:27-30, 78-79`).
- Codice LDPC (128,80): 72 bit di messaggio + 8 bit di hash; si accetta solo se l'hash torna
  (`mshv/HvMsPlayer/libsound/HvGenMsk/genmesage_msk.cpp:148-151, 316`; `decodermsk144.cpp:1545-1567, 1728-1742`).
- Costo: non misurato.

---

## 10. FSK441 e FSK315

**In parole semplici.** I modi del meteor scatter «storico», senza correzione d'errore: ogni carattere è fatto di 3
toni, e il decoder sceglie, carattere per carattere, il tono più forte. Un ping corto dà un pezzo di messaggio;
l'operatore mette insieme i pezzi.

| | FSK441 | FSK315 | Fonte |
|---|---|---|---|
| Velocità | 441 baud (25 campioni a 11025 Hz) [calcolo] | 315 baud (35 campioni) [calcolo] | `mshv/config_msg_all.h:36-47` |
| Toni | 882, 1323, 1764, 2205 Hz [calcolo] | 945, 1260, 1575, 1890 Hz [calcolo] | `mshv/HvDecoderMs/decoderfsk441.cpp:413-416` |
| Carattere | 3 toni, alfabeto di 48 caratteri | uguale | `decoderfsk441.cpp:537`; `config_msg_all.h:57-60` |
| Codice | nessuno | nessuno | `decoderfsk441.cpp:486-548` |

Passi (`mshv/HvDecoderMs/decoderms.cpp`, `decoderfsk441.cpp`):
1. **Ping**: potenza su blocchi di circa 20 ms, divisa per il rumore; il ping comincia sopra la soglia e finisce sotto
   una soglia più bassa; almeno 40 ms (20 in FSK); al massimo 100 ping (`decoderms.cpp:888-932, 1316-1425`).
2. Frequenza dallo spettro del ping (`decoderfsk441.cpp:242-298, 362-404`); fase del simbolo dalla componente a 441 Hz
   (`:176-189`); inizio del carattere (`:482-505`).
3. Controllo: rapporto toni/fondo almeno 3,0 (2,1 sul clic) e somiglianza con lo spazio almeno 0,75 (0,60 sul clic)
   (`decoderfsk441.cpp:675-680, 772-799`).

**In NBMODES:**
- Soglia del ping da −2 a +6, di serie −1 (MSHV usa +1) (`widgets/NbmFsk441Rx.hpp:87-94`).
- **Somma dei ping deboli** (★): fino a 24 ping per periodo (`decoderms.cpp:1566-1588, 1658-1688`).
- **Secondo decoder FSK441 (N)**, scritto per NBMODES (`widgets/NbmFsk441N.hpp:35-50`): ping che comincia sopra 5 volte
  il rumore e finisce sotto 2,5; fiducia media dei simboli almeno 0,6; ±400 Hz. Le righe trovate solo da lui portano
  «(N)» e non fanno avanzare la sequenza automatica [doc] (`manual/manuale-it.md:2742-2753`).
- **FSK315** è nel motore (`widgets/NbmMshvEngine.cpp:56`) ma non si sceglie dalla finestra principale [doc]
  (`manual/manuale-it.md:2701-2704`).
- Periodo: 30 s in 2 m, 15 s in 6 m e 4 m [doc] (`manual/manuale-it.md:2716`).

---

## 11. JTMS, ISCAT, JT6M

**In parole semplici.** Altri tre modi meteor scatter senza correzione d'errore, tutti dai decoder di MSHV. JTMS è
velocissimo (2 toni); ISCAT e JT6M sono lenti e sommano più ripetizioni del messaggio.

| | JTMS | ISCAT-A / B | JT6M |
|---|---|---|---|
| Velocità | 1378 baud [calcolo] | 21,5 / 43,1 baud [calcolo] | 21,5 baud [calcolo] |
| Toni | 2: 1155,47 e 1844,53 Hz | 4 di sincronismo + dati | sincronismo a 1076,66 Hz + dati |
| Carattere | 6 bit + 1 di parità (non controllata) | blocco: 4 sync + 2 lunghezza + 18 dati | un simbolo su 3 è di sincronismo |
| Lunghezza del messaggio | dall'autocorrelazione | dai simboli di lunghezza | dall'autocorrelazione |
| Decisione | carattere per carattere, somma per piegatura | media piegata, bin più forte | media piegata |
| Fonte | `decoderjtms.cpp:24-64, 225-420, 576-611` | `decoderiscat.cpp:20-85, 222-323, 427-656`; `config_msg_all.h:130-132` | `decoder6m.cpp:37-122, 445-506, 539-883` |

(Tutti in `mshv/HvDecoderMs/`.)

In NBMODES la soglia «S Limit» si salva a parte per ognuno: JTMS da −3 a 10, ISCAT e JT6M da −30 a 10, di serie 1
(`widgets/NbmMshvSettings.hpp:36-39`; `widgets/NbmMshvEngine.cpp:24-45`). In JTMS il valore usato non scende sotto −2
(`decoderms.cpp:1329-1330`). Periodo T/R di questi modi: non trovato nel codice letto.

**Contro i falsi nei modi a testo** (JTMS, FSK441, FSK315, ISCAT, JT6M): la riga è sospetta se ha meno di 2
nominativi, o nessuno ma una parola chiave o un rapporto da 26 a 39; RRR e 73 da soli no
(`widgets/NbmFalseDecode.cpp:280-327`). Le righe si **segnano, non si tolgono** (`widgets/NbmFalseDecode.hpp:52-56`
[commento]).

**A priori MS** (`widgets/NbmMsPriori.cpp`): regressione logistica con 8 ingressi, soglia 0,5
(`:309-310, 600-604`; `NbmMsPriori.hpp:121`); completa i pezzi con un nominativo noto, peso 0,4 se da CALL3, 0,6 se dal
QSO o da PSK Reporter (`:579-589`); impara dalle conferme entro 10 minuti (`:613-622`).

**Decodifica a mano di un ping**: clic sinistro circa 1,2 s, clic destro circa 4,8 s
(`widgets/NbmPingDisplay.cpp:397-401`); almeno 0,2 s (`widgets/NbmMshvEngine.cpp:388`).

Costo: non misurato.

---

## 12. Echo e PI4

### Echo

**In parole semplici.** Echo non decodifica messaggi: trasmette un tono, ascolta la propria eco dalla Luna e misura
quanto è forte, quanto è spostata in frequenza e quanto è larga.

- Trasmissione: 6·4096 campioni a 1500 Hz, con un piccolo spostamento casuale di ±10 Hz se acceso
  (`widgets/mainwindow.cpp:15708-15722`).
- Analisi: FFT di 32768 punti (0,366 Hz [calcolo]), spettri sommati su più cicli (`lib/avecho.f90:4-5, 69, 96-103`);
  SNR in 2500 Hz, spostamento e larghezza (`lib/echo_snr.f90:11-30`); qualità da 0 a 10 (`avecho.f90:107-110`).
- Solo in «Echo Call» si ricostruisce un nominativo di 6 caratteri dalle eco (`lib/decode_echo.f90:27-61`).

### PI4 (non selezionabile)

Il decoder PI4 di MSHV (radiofari, codice convoluzionale e Fano, 146 simboli, messaggio di 8 caratteri,
`mshv/HvDecoderMs/decoderpi4.cpp`) viene compilato, ma **non si può scegliere**: il pulsante non ha azione
(`widgets/mainwindow.cpp:2513`), è grigio con «arriverà nelle prossime versioni» (`widgets/NbmStrips.cpp:190-198`), e
PI4 non è fra i modi del motore MSHV (`widgets/NbmMshvEngine.cpp:56-68`).

---

## 13. Differenze trovate fra manuale e codice

Trovate scrivendo questo documento. **Da decidere** se correggere il manuale o il codice.

1. **superldpc.** Il manuale dice «FT8/FT4/FT2» (`manual/manuale-it.md:1540-1542`). Nel codice gira solo nel FT8
   multithread (`lib/ft8var/ft8bvar.f90:2212-2240`); FT2 usa il LDPC di MSHV (`decoderft2.cpp:1914`).
2. **Decodifiche anticipate.** Il manuale dice 11,8 e 13,5 s (`manual/manuale-it.md:1559`). Con il multithread e
   l'avvio di serie non partono, e la finale è a circa 14,1 s (capitolo 2.2).
3. **Motore sensibile.** Il manuale dice che non è nel menu Decodifica (`manual/manuale-it.md:1681`); un commento del
   codice dice «se scelto nel menu Decodifica» (`widgets/mainwindow_nbmlayout.cpp:13504`). Da guardare nel programma.
4. **Commento sbagliato in FT8.** `lib/ft8_decode.f90:277` dice «1 pass», ma il codice ne fa 2 con profondità 1
   (`:283-285`).
5. **Parametri non usati.** `max_iterations=30` in `ft8b.f90:109` e `=40` in `ft4_decode.f90:211` non arrivano a
   `decode174_91`, che usa sempre 30 (`decode174_91.f90:27`).
6. **WSPR.** L'aiuto di `wsprd` dice che `-B` spegne la demodulazione a blocchi (`lib/wsprd/wsprd.c:44`); il codice
   imposta solo 2 passate (`wsprd.c:78-80`). NBMODES lo usa con la profondità 1 (`widgets/mainwindow.cpp:3917-3933`).

---

## 14. Chi ha fatto cosa

Fonte: `docs/PROVENIENZA.md` e il capitolo «Chi ha fatto i modi digitali» del manuale, ricerca del 12/12/2026.

- **FT8, FT4**: K9AN, G4WJS, K1JT; LDPC (174,91), CRC-14 e BP+OSD degli stessi autori.
- **Decoder FT8 multithread (ft8var)**: JTDX. **superldpc**: Decodium, IU8LMC (unità AVX2 e versione NEON con 9H1SR).
- **FT2**: Martino Merola IU8LMC (ARI Caserta); decoder di MSHV, LZ2HV.
- **Q65**: K1JT, G4WJS, K9AN, Nico Palermo IV3NWV (codici QRA e decoder di IV3NWV).
- **JT65**: K1JT; Reed-Solomon di KA9Q; decoder Franke-Taylor di K9AN e K1JT.
- **WSPR**: K1JT; Fano di KA9Q; `wsprd` in gran parte di K9AN.
- **MSK144**: K9AN e K1JT. **MSKMS**: dal decoder di MSHV.
- **FSK441, JT6M, JTMS, ISCAT**: K1JT (WSJT); in NBMODES i decoder C++ di MSHV, LZ2HV. **FSK315**: ND0B.
- **SuperFox**: K1JT e K9AN; codice polare e decoder di IV3NWV.
- **Echo**: K1JT, ampliato da KA1GT, DL3WDG e K1JT.
- **PI4**: Bo Hansen OZ2M; decoder di MSHV.
- **Motori NBMODES** (fase tardiva, motore sensibile, filtro a priori, reti leggere, secondo decoder FSK441, a priori MS):
  IC8TEM con Claude.

Per approfondire i protocolli: gli articoli QEX e le guide di K1JT, K9AN e G4WJS elencati in `docs/PROVENIENZA.md`.

---

## 15. Cosa manca

- **Misure su un PC vecchio vero** (Windows 7, 2 core, 4 GB) per la catena FT8 completa, per Q65, JT65 e per i modi
  meteor scatter.
- Soglie in aria dei modi meteor scatter: non ci sono misure nostre.
- Periodo T/R di JTMS, ISCAT e JT6M: non trovato nel codice letto.
- Schemi a blocchi in grafica (qui sono in testo) e la versione HTML/PDF come il manuale.
- Traduzione inglese, dopo l'approvazione di questa versione.
