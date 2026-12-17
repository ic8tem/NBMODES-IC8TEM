# Voce 462 — nuove ottimizzazioni CPU, GPU e RAM (studio e misure, 17/12)

IC8TEM, 17/12: «apri una sessione per valutare nuove ottimizzazioni cpu gpu ram». Base: rel1100 (3c0c49cfd, la
1.10.0). Riferimento: i PC degli utenti (Windows 7, 4 GB, 2 core lenti, grafica integrata vecchia).

Già fatte e non ripetute qui: voci 160, 390 (A1, A2, B1, B5), 397 (C1-C10, D1-D6), 447 (A1-A7).

Segni: **[misura]** numero misurato qui; **[stima]** conto, da verificare sul PC vecchio.

## 1. Come si è misurato

- Copia di exe e DLL della build 1.10.0 nella scratchpad (la cartella di build non si tocca); avvio sempre con
  `avvia-prova.sh <copia> --test-mode --rig-name=laytest-v462`, Rig = None. La configurazione di prova si crea da una
  copia e alla fine si toglie (prima non c'era).
- Audio vero da registrazioni WAV mandate al cavo virtuale (VB-Cable): FT8 (40 periodi affollati), FT4, MSK144 (ping
  densi), Q65-30A.
- Affinità a 2 core (processore 0 e 1) e `OMP_NUM_THREADS=2`: l'affinità arriva dopo l'avvio e senza la variabile
  OpenMP conterebbe 8 thread (con 8 thread su 2 core MSK144 arrivava all'86% di un core, artefatto).
- Monitor PowerShell ogni secondo: CPU per processo e per thread, working set, memoria privata, page fault al secondo
  (indice delle allocazioni grandi: ogni pagina nuova azzerata è un page fault), GDI/USER, tempo della finestra.
  Profilo con campionatore di pile (10 ms) e simboli di `nm`.
- Il PC di sviluppo (i7-7700, 8 thread, 32 GB, Intel HD 630) era carico al 95-100% dalle build delle altre
  sessioni: i numeri assoluti sono rumorosi, i confronti si fanno a coppie prima/dopo nelle stesse condizioni.
- Schermo già al 100% (96 DPI): la prova «scala Windows al 100%» coincide con quella normale.

## 2. Misure «prima» (1.10.0, 2 core)

CPU in % di un core (su 2 core il massimo è 200%). RAM in MB. pf/s = page fault al secondo del processo grafico.

| Caso | GUI % (picco) | decoder % (picco) | WS GUI | privata GUI | WS decoder | pf/s | thread | righe |
|---|---|---|---|---|---|---|---|---|
| FT8 a riposo, nessun audio | 1,4 (5,7) | 2,5 | 138 | 317 | 17 | 243 | 16 | 0 |
| FT8 vista normale | 6,1 (45) | 20,1 (74) | 194 | 323 | 45 | 988 | 23 | 207 |
| FT8 vista compatta | 4,6 (43) | 34,8 (196) | 155 | 328 | 91 | 1022 | 22 | 234 |
| FT8 vista JTDX | 9,5 (45) | 28,5 (181) | 154 | 327 | 80 | 2012 | 24 | 247 |
| FT8 vista MSHV | 9,8 (89) | 16,4 (103) | 154 | 325 | 30 | 1641 | 24 | 243 |
| FT8 tutti gli 8 thread | 4,9 (57) | 34,0 (183) | 152 | 324 | 93 | 899 | 24 | 217 |
| FT8 10 minuti | 6,6 (81) | 19,0 (93) | 155 | 327 | 44 | 1344 | 24 | 901 |
| FT4 | 1,5 (7,6) | 1,6 | 127 | 302 | 24 | 188 | 16 | 62 |
| MSK144 (ping densi) | **64,5 (98)** | 0,0 | 133 | 235 | 13 | 210 | 20 | 8 |
| Q65-30A | 1,2 (4,5) | 3,2 (45) | 119 | 206 | 36 | 153 | 19 | 0 |

- Avvio (finestra visibile): 2,1-5,3 s con il PC carico, CPU dell'avvio 3,6-4,2 s; primo avvio della giornata 8,2 s.
- 10 minuti di FT8: working set 151 → 155 MB, privata 323 → 326 MB (+0,4 MB al minuto, liste di righe): niente
  perdite vere. Il decoder resta a 41-47 MB.
- GDI 75-89, USER 69-78 oggetti: stabili.

## 3. Dove va la CPU (profili)

- **A riposo (Rig None, nessun audio)**: il processo grafico usa solo l'1,3-1,5% di un core; di questo il thread CAT
  (`HamlibTransceiver::do_poll`) è il 18-54% (0,2-0,6 s di CPU ogni 40 s). Hamlib è a livello TRACE: ogni chiamata
  formatta e salva i suoi messaggi (`rig_debug`, `add2debugmsgsave`) e poi la `debug_callback` li riformatta.
- **FT8**: la fase tardiva MSHV (thread `DecoderMs::ThreadDecode`, dentro il processo grafico) è il **45-55%** dei
  campioni del processo. Dentro: `subtractft8` 10-21%, `gen_ft8cwaveRx` 1-4%. Ogni segnale sottratto allocava e
  liberava ~9 MB (cref 2,4 MB, cfilt 2,9 MB, dphi 1,2 MB, xdd e cx 2,8 MB): pagine nuove azzerate a ogni segnale,
  da qui i 1000-2000 page fault al secondo con FT8.
- **Prima fase tardiva**: costruzione dei sotto-decoder (`DecoderFt8::DecoderFt8`, nel thread grafico) e piani
  FFTW `FFTW_ESTIMATE_PATIENT` (`setup_c2c_d2c_`/`mkplan`): 22-25% dei campioni nei 2 minuti in cui capita,
  **~1,1-1,3 s di CPU** una volta sola (e dopo ogni cambio di modo, che distrugge i piani).
- **MSK144**: due decodifiche dello stesso audio. `mskrtd` in tempo reale nel thread principale (`fastSink` →
  `hspec`), 36% dei campioni, e di nuovo `nbm_msk144_pick` a profondità 3 sul ping appena finito (`nbmPingPick`,
  «decodifica automatica del ping»), 37,5%. Il resto sono i thread OpenMP di `msk144_freq_search` (46% dei campioni
  foglia, più `tweak1` 16%).
- Vista normale e vista MSHV: il ridisegno pesa poco (`DisplayText::paintEvent` 1,2%, `CPlotter` 0,9%). La cascata
  va con la CPU sui PC sotto i 6 GB (voce 160) e non è stata toccata (voce 463).
- Timer a vuoto trovati leggendo il codice: tutti sotto 1 ms al secondo (vedi tabella, righe 9-11).

## 4. Proposta, in ordine di guadagno atteso sui PC vecchi

| # | Punto | Misura prima | Guadagno atteso (PC vecchio, 2 core) | Rischio | File | Stato |
|---|---|---|---|---|---|---|
| 1 | MSK144: il ping appena finito si ridecodifica a profondità 3 (`nbmPingPick`) | 37,5% dei campioni del processo con ping densi; processo grafico 64% di un core su i7 a 2 core | **fatto come voce 473** (ping decodificato una volta sola): le doppie che ritrovavano la riga di mskrtd si saltano, ma la CPU non scende in modo misurabile: delle 12 decodifiche automatiche della misura solo 4 erano doppioni, le altre cadono su ping che nessun decoder decodifica (anche le giunture fra le registrazioni da 15 s). Stima di prima (20-35% di un core) **sbagliata** | basso | `widgets/NbmPingDisplay.cpp`, `widgets/NbmPingOnce.hpp` | fatto (voce 473) |
| 2 | Hamlib a livello TRACE (`rig_set_debug (RIG_DEBUG_TRACE)`): Hamlib formatta e salva ogni messaggio, poi la `debug_callback` lo riformatta | thread CAT 0,2-0,6 s di CPU ogni 40 s a riposo (0,5-1,5% di un core) | 0,5-1% di un core sempre [stima]; di più con le radio che rispondono molto | medio: abbassare il livello di Hamlib quando il registro non tiene le righe di debug toglie anche il testo che Hamlib aggiunge ai messaggi di errore (`add2debugmsgsave`); provato solo il salto della formattazione nella callback: **nessun guadagno misurato**, annullato | `Transceiver/HamlibTransceiver.cpp` | proposta |
| 3 | Fase tardiva FT8: ~9 MB allocati e liberati per ogni segnale sottratto | 1000-2200 pf/s nel processo grafico; banco: 1.322.000 page fault su 40 periodi | **page fault -93% (banco), -83% (programma)**; CPU uguale entro il rumore sull'i7; sul PC vecchio meno lavoro del sistema per azzerare pagine e meno pressione sulla RAM da 4 GB [stima: piccolo guadagno di CPU] | basso: buffer riusati per istanza (un thread per istanza), ogni lettura trova gli stessi valori di prima; +11 MB fissi per istanza usata | `mshv/HvDecoderMs/decoderft8.cpp`, `decoderms.h` | **fatto** |
| 4 | Sonda GPU a ogni avvio solo per il nome della scheda nella chiave del profilo del PC | secondo `nbmodes.exe --nbm-gpu-probe`: 0,7-0,9 s di finestra ferma, 0,3-0,4 s di CPU, picco 75 MB; DXGI dà lo stesso nome in 12-14 ms 0,7-0,9 s (i7, 2 core) di finestra ferma in meno all'avvio, 2-3 s sui PC sotto i 6 GB [stima] | basso: stesso nome, stessa chiave; se DXGI non risponde si torna alla sonda | `widgets/NbmGpu.cpp/.hpp`, `widgets/NbmHostDialogs.cpp` | **fatto** |
| 5 | Prima fase tardiva: piani FFTW `FFTW_ESTIMATE_PATIENT` e sotto-decoder costruiti nel thread grafico | ~1,1-1,3 s di CPU su i7 una volta (e a ogni cambio di modo) | 3-4 s di CPU in meno al primo periodo [stima] | medio: con `FFTW_ESTIMATE` l'algoritmo FFT cambia e i bit dei risultati pure: le decodifiche vanno confrontate | `mshv/HvDecoderMs/decoderpom.cpp`, `widgets/NbmMshvEngine.cpp` | proposta |
| 6 | `nbmWriteDriftConfig` riscrive 4 file `nbm_*.cfg` a ogni periodo e il decoder li rilegge | 4 scritture + 4 letture per periodo | 3-30 ms a periodo su disco lento [stima] | basso: scrivere solo se il contenuto cambia | `widgets/mainwindow_nbmlayout.cpp` | proposta (file vietato) |
| 7 | `nbmDivNoteRadio` legge 3 valori di QSettings per ogni riga anche col doppio ascolto spento | 3 letture per riga | 1-2 ms a periodo [stima] | basso | `widgets/mainwindow_v450.cpp` | proposta (doppio ascolto vietato) |
| 8 | Fase tardiva FT8: `sync2d` (2,3 MB) e `s_` (6,3 MB) allocati a ogni periodo; in `BestIdtft8` il buffer `t_dd` sullo stack resta in parte non scritto con dt > 2,35 s (difetto vecchio di MSHV: valori a caso nella FFT; da azzerare) | pagine nuove a ogni periodo | 2-5 ms a periodo [stima] | basso-medio: da verificare che ogni cella letta sia scritta prima | `mshv/HvDecoderMs/decoderft8.cpp` | proposta |
| 9 | `syncOneRow` ogni 500 ms nella vista normale a una riga, anche a finestra ridotta a icona | 0,2-0,8 ms al secondo | <0,1% di un core | basso | `widgets/NbmStrips.cpp`, `mainwindow_nbmlayout.cpp` | proposta |
| 10 | `pillsNeed` ogni 2 s sempre | 0,1-0,25 ms al secondo | trascurabile | basso | `widgets/NbmStrips.cpp`, `mainwindow_nbmlayout.cpp` | proposta |
| 11 | `g19CmdTimer` ogni 500 ms | 0,1-0,3 ms al secondo | trascurabile | basso | `widgets/mainwindow_nbmlayout.cpp` | proposta |

Niente da fare (guardati e trovati a posto): liste senza limite (nessuna), file letti più volte (solo il punto 6),
QRegularExpression nei cicli (nessuna nei percorsi caldi), GPU: oltre alla cascata solo un `QGraphicsOpacityEffect`
nei dialoghi del profilo del PC, immagini già in cache.

## 5. Correzioni fatte (misura prima e dopo)

Ramo `claude/v462-ottimizzazioni` (da rel1100). Prima = 1.10.0, dopo = build 1.10.0-v462; casi alternati prima/dopo
nelle stesse condizioni (2 core, `OMP_NUM_THREADS=2`, PC carico).

**Fase tardiva FT8, buffer riusati** (commit 7712204ff). Banco nuovo `nbm_ft8_late_bench` (fuori da «all»): passa i 40
WAV FT8 al motore MSHV della fase tardiva come fa il programma e scrive righe, millisecondi e page fault per periodo.

| | prima (3 giri) | dopo (2 giri) |
|---|---|---|
| righe (740) | identiche (stessa impronta in tutti i giri) | identiche |
| tempo totale | 51,4-56,9 s | 52,0-52,6 s |
| page fault | 1.321.000-1.323.000 | 93.500-94.100 (**-93%**) |
| picco di memoria del banco | 48,1-48,5 MB | 50,8-50,9 MB |

Programma vero, FT8 vista normale con le registrazioni: page fault del processo grafico 2.198 → 379 al secondo
(**-83%**), CPU 10,6 → 10,2% di un core (uguale), memoria privata 323 → 331 MB, decoder uguale. Le righe dal vivo
(208 e 213) non si confrontano una per una (l'audio dal cavo non arriva sempre allo stesso istante): il confronto vero
è quello del banco.

**Nome della scheda video senza sonda** (commit 2004cdd04). In `--test-mode` la finestra di adattamento al PC non
si apre, quindi si è misurato a parte: `nbmodes.exe --nbm-gpu-probe` 668-881 ms, 281-391 ms di CPU, picco 75 MB (2
core); DXGI nello stesso processo 12-14 ms, stesso nome. La chiave del profilo resta identica (DXGI viene prima anche
in `detectGpu`). Sotto i 6 GB in «Auto» la sonda non gira più: nel registro verboso manca la riga «GPU: sonda …».

**Hamlib** (commit bcb9df7f7, annullato da 82618cf4b): saltare la formattazione nella `debug_callback` quando il
registro non tiene la riga non ha dato un guadagno misurabile (thread CAT 0,2-0,6 s ogni 40 s in tutte e due le
versioni, il tempo resta dentro Hamlib). Resta come proposta 2.

Revisione avversaria delle correzioni: nessun problema grave; corretti il commento rimasto vecchio in
`gpuWaterfallWanted`, il banco solo su Windows e un `#include`.

## 6. Cosa propongo a IC8TEM

1. **MSK144** (punto 1): fatto come voce 473, senza guadagno misurabile di CPU (vedi la tabella). Per ridurre davvero
   il costo servirebbe limitare le decodifiche automatiche sui ping che mskrtd non decodifica: è una scelta di IC8TEM.
2. **Piani FFTW della prima fase tardiva** (punto 5): provare `FFTW_ESTIMATE` sul banco `nbm_ft8_late_bench` (righe
   identiche o no, tempo del primo periodo).
3. **File di drift** (punto 6) e **QSettings per riga** (punto 7): piccoli e sicuri, nelle sessioni dei loro file.
4. Hamlib (punto 2) solo se si accetta di perdere il testo di debug di Hamlib nei messaggi di errore della radio.
