# Voce 490: ultimo giro di CPU, GPU e RAM sulla 1.11.0 completa (18/12)

IC8TEM, 17/12: «a fine dei commit serve nuova sessione di ottimizzazioni, poi aggiornamento manuale, poi
pubblicazioni». Versione misurata: rel1100 a3ff378b8 (1.11.0 con tutti i commit e i manuali), build di
`wsjtx-build-1100` delle 03:22.

## In breve

- **Nessun peggioramento** di CPU, RAM o tempi di decodifica rispetto al riferimento del secondo giro della 481.
  Nessuna correzione al codice.
- **Decodifica fino a 4000 Hz** (483/461): il decoder da solo, a profondità fissa e su 2 core, costa
  **l’11% di CPU in più in FT8**, il 14% in Q65 e il 18-27% in FT4 (tabella 2). Nel programma vero non si vede: il regolatore del carico già presente (livelli 0-6)
  riduce il lavoro quando il PC è al limite. Decisione di IC8TEM non toccata.
- **Memoria**: uguale senza CALL3 (impegnata da −2 a +1 MB); **con il CALL3 vero −19 MB impegnati** (heap 52 → 43 MB),
  grazie all’indice unico della 486. Lettura dell’indice di CALL3 all’avvio **16,7 s → 2,0 s** (PC carico), CPU
  dell’avvio 18,4 → 5,2 s.
- **Fase tardiva**: più CPU media della GUI (6,2 → 10,6%), ma perché la nuova l'ha fatta girare in 14 periodi
  invece di 6; il tempo di ogni passata è sceso (MSHV 7,4 → 4,8 s, beta8 11,3 → 7,6 s).

## Base del confronto: attenzione

Il «1.10.0» dei giri precedenti **non era la 1.10.0**:
- nel secondo giro della 481 (`docs/studio-481-ram.md`) la copia «q1100» scrive nel registro
  «BUILD commit f6c4fabf2 ramo rel1100 del 2026-12-17 19:49 UTC»: era rel1100 prima della A9;
- nella 462 la base 3c0c49cfd viene dopo il tag v1.10.0 (contiene la voce 412).

Sul PC non c'è più un `nbmodes.exe` della 1.10.0 fuori dall'installatore (tutte le copie nelle scratchpad e
`wsjtx-build-1100` sono di rel1100). Ricompilarla da capo voleva 30-40 minuti di build con il PC già occupato
da tre build di altre sessioni. Ho quindi confrontato la 1.11.0 con **a9 = 5b68f39e8** (rel1100 con A14 e A9,
il «dopo» del secondo giro della 481, 17/12 22:39): la differenza fra le due sono proprio le voci nuove da
misurare (483/461, 485, 486, 487, 478/479/489). La catena 1.10.0 → f6c4fabf2 → a9 è quella delle 462 e 481.

## Come si è misurato

- Banco della 481 (script `caso481.sh`, monitor `mon462.ps1`, `mappa.exe`), rifatto nella scratchpad della 490:
  copie di exe e DLL, `--test-mode --rig-name=laytest-v490`, configurazione di prova creata da una copia e tolta
  alla fine, registrazioni d'esempio sul cavo virtuale, **2 core** (affinità 0-1, `OMP_NUM_THREADS=2`), 45 s di
  riscaldamento e 240 s di misura, coppie alternate.
- **PC molto carico**: durante quasi tutte le prove giravano tre build di altre sessioni (v491, v492, v494, 9
  thread su 8): carico totale 72-100%. Il regolatore del carico del decoder FT8 è salito fino al livello 6 in
  tutte e due le versioni: i numeri del decoder nel programma vero sono rumorosi (la stessa versione, nelle due
  coppie FT8, va dal 9,5 al 29,6%). Per questo il costo dei 4000 Hz l'ho misurato anche con il decoder da solo,
  a profondità fissa, contando il tempo di CPU (tabella 2).
- Le registrazioni FT4 e Q65 della 481 non ci sono più (cartelle cancellate): le coppie FT4 e Q65 nel programma
  vero sono «a vuoto», senza segnali. Per FT4 e Q65 vale la tabella 2 (un WAV FT4 di prova e 6 WAV Q65 simulati).
- Fine della decodifica dopo il periodo: ora dell'ultima riga «DECODIFICA FT8» del periodo meno la fine del
  periodo, mediana dopo i primi 3 periodi.

## 1. Programma vero, 2 core: a9 → 1.11.0

CPU in % di un core; memoria della GUI in MB (in uso = working set, impegnata = memoria privata).

| Caso | CPU GUI | CPU decoder | in uso GUI | impegnata GUI | fine decodifica (mediana) | righe |
|---|---|---|---|---|---|---|
| FT8, coppia 1 | 2,4 → 2,2 | 15,6 → 9,5 | 125 → 121 | 132 → 131 | 2,3 → 1,5 s | 370 → 345 |
| FT8, coppia 2 | 2,0 → 1,9 | 32,0 → 29,6 | 124 → 125 | 132 → 133 | 1,4 → 1,2 s | 401 → 402 |
| FT8, cascata su GPU | 2,2 → 2,6 | 25,6 → 14,2 | 174 → 218 (*) | 159 → 159 | 1,1 → 1,1 s | 377 → 371 |
| FT8 con la fase tardiva | 6,2 → 10,6 (picco 47 → 88) | 16,4 → 24,6 | 208 → 160 (*) | 256 → 255 | 1,2 → 1,3 s | 374 → 394 |
| MSK144, ping densi | 42,6 → 34,4 | 0,0 → 0,0 | 135 → 133 | 153 → 151 | — | 2 → 10 |
| FT4 a vuoto | 0,7 → 1,2 | 0,1 → 0,0 | 119 → 119 | 130 → 130 | — | 0 → 0 |
| Q65-30A a vuoto | 1,2 → 1,1 | 8,7 → 12,7 | 124 → 119 | 132 → 130 | — | 0 → 0 |
| FT8 con fase tardiva e CALL3 vero (copia di quello di IC8TEM, 1.271.292 nominativi; coppia da sola) | 4,4 → 7,2 (picco 37 → 52) | 22,2 → 23,3 | 244 → 226 | **295 → 276** | 3,4 → 1,3 s | 338 → 389 |

(*) La differenza di «in uso» è tutta nelle pagine di file mappati (17 → 62 MB con la GPU, 49 → 5 MB con la
fase tardiva: una volta in una versione, una volta nell'altra). La dimensione mappata è la stessa (131 e 119 MB);
sono pagine di file che Windows riprende quando serve, non memoria del programma. Memoria impegnata più immagini
(mappa): 455/454, 585/585, 566/570, 475/474, 454/453 MB.

Fase tardiva, dal registro:

| | a9 | 1.11.0 |
|---|---|---|
| periodi con la fase tardiva | 6 | 14 |
| saltata o in pausa (PC al limite) | 11 | 5 |
| MSHV, tempo medio a passata | 7,4 s | 4,8 s |
| beta8, tempo medio a passata | 11,3 s | 7,6 s |

Con il CALL3 vero: a9 1 passata (MSHV 26,8 s, beta8 18,4 s), 1.11.0 8 passate (MSHV 3,7 s, beta8 6,1 s di media).
Nella 1.11.0 il registro scrive «database dei nominativi caricato, 0 nominativi»: è giusto, dalla 486 quel
database contiene solo ALLCALL7 (assente nella cartella di prova) e CALL3 si chiede all’indice dei locatori
(`G7Locator::call3Known`, «T1 CALL3: indice riletto da capo in 1979 ms, 1271292 voci»). La riga del registro
potrebbe dirlo meglio («solo ALLCALL7»): ritocco da poco, non fatto oggi.

La CPU della GUI più alta con la fase tardiva viene dal numero di passate, non dal costo di ognuna: con il PC al
100% la a9 ha saltato la fase tardiva in 11 periodi, la nuova in 5.

## 2. Decoder da solo: fino a 3000 Hz contro fino a 4000 Hz

`nbmodes-decoder.exe` della 1.11.0, profondità 3 fissa, 2 thread sui processori 0-1, tempo di CPU del processo
(con il PC carico conta meno del tempo d'orologio).

| Modo e file | CPU fino a 3000 Hz | CPU fino a 4000 Hz | differenza | righe 3000 → 4000 |
|---|---|---|---|---|
| FT8, 10 periodi affollati (registrazioni del banco) | 24,6 s | 27,2 s | **+11%** | 253 → 253 |
| FT4, un WAV di gara ripetuto 30 volte (due corse) | 11,0 / 11,6 s | 14,0 / 13,6 s | **+27% / +18%** | 480 → 570 (60 sopra 3000 Hz) |
| Q65-60A, 6 WAV simulati | 1,25 s | 1,42 s | **+14%** | 6 → 6 |

- In FT8 sono circa **0,26 s di CPU in più a periodo** sull’i7 (2,5 → 2,7 s divisi su 2 thread). Su un PC vecchio
  a 2 core, 2-3 volte più lento per core, **circa 0,5-0,8 s di CPU a periodo** in più [stima].
- Su tutte le 40 registrazioni FT8 del banco, fino a 4000 Hz, le righe sopra 3000 Hz sono 8 su 1053: in queste
  registrazioni la banda alta è quasi vuota. Nel WAV FT4 di gara invece ci sono 60 righe sopra 3000 Hz su 570.
- Le corse FT8 e FT4 sono state fatte con il PC carico (e in parte insieme fra loro, per un mio errore di
  sequenza: tempo di CPU sì, tempo d’orologio no). Il confronto fra 3000 e 4000 è nelle stesse condizioni.
- Nel programma vero il costo non si vede (tabella 1): il regolatore del carico del decoder FT8 (livelli 0-6,
  budget 4 s) toglie lavoro quando la decodifica supera il tempo, come prima della 483.

## 3. Cose nuove guardate nel codice

- Cane da guardia della finestra (487): un QTimer da 1 s e un thread che dorme 1 s: costo trascurabile.
- Sorveglianza del TCI (485): un timer da 5 s solo con il TCI e solo quando il collegamento manca; blocco della
  radio fra istanze: un QLockFile all'apertura della radio.
- CALL3-imparati a gruppi (487), salvataggio di CALL3 ogni ora (486), pulizie dei registri all'avvio in un thread
  (487): niente nel periodo di decodifica. CPU dell'avvio uguale (4,6/4,6 s con la GPU, 4,2/4,4 s in Q65).

## Proposte (decide IC8TEM)

1. **Registrazioni del banco in un posto fisso** (per esempio `NBMODES-build\bench-wav\`, FT8, FT4, Q65-30A, MSK144):
   quelle della 481 nelle scratchpad sono già sparite, e oggi FT4 e Q65 si sono potuti misurare solo a vuoto.
2. **Una copia della 1.10.0 vera** (exe e DLL estratti dall'installatore, o build del tag v1.10.0) accanto al banco,
   per i confronti con la versione pubblicata.
3. **Rifare il giro corto dopo le voci 491-497** (domanda di IC8TEM del 18/12): FT8, FT8 con fase tardiva e
   CALL3, decoder da solo, a PC fermo (senza build delle altre sessioni), sulla build con le voci unite.
4. ~~**4000 Hz sui PC a 2 core**~~ decisa e fatta, vedi sotto (prima proposta: solo se IC8TEM vuole): quando il regolatore del carico
   sale, prima di togliere cicli e sensibilità potrebbe riportare il limite alto a 3000 Hz (−10% di CPU in FT8).
   Cambia le decodifiche sopra 3000 Hz solo sui PC al limite. La decisione «Decodifica sempre fino a 4000 Hz»
   resta com’è finché IC8TEM non dice altro.

## 4. Fatto dopo: 3000 Hz solo se il PC non ce la fa (18/12)

IC8TEM, 18/12, sui 4000 Hz: «Ridurre solo se non ce la fa». Le misure dicono che serve: sui 2 core la decodifica
finale FT8 ha superato il tempo utile (4 s) in molti periodi, e su un PC vecchio 2-3 volte più lento per core il
costo dei 4000 Hz (+0,5-0,8 s di CPU a periodo) arriva proprio sul limite.

- `nbm::decodeband::BandGuard` (widgets/NbmDecodeBand.hpp), funzione pura: guarda la stessa misura del regolatore
  del carico (durata della decodifica finale dal vivo contro il tempo utile: 4 s FT8, 2 s FT4, quello del Q65).
  - **riduce** quando 2 delle ultime 3 decodifiche sono oltre il tempo (una sola lenta non basta; anche un PC a
    cavallo del limite viene ridotto); le prime 2 dopo l’avvio, un nuovo modo o un cambio delle impostazioni non
    contano (la prima dopo l’avvio durava 7-17 s anche sull’i7);
  - **torna a 4000 Hz** dopo 20 decodifiche di fila sotto il 60% del tempo (misurate a 3000 Hz: con il +11-27% dei
    4000 Hz restano sotto l’80%); se ricade entro 40 decodifiche dal ritorno l’attesa raddoppia (40, 80, al massimo
    160: 40 minuti in FT8);
  - nuovo modo o periodo, impostazioni del decoder cambiate, adattamento acceso o spento: di nuovo 4000 Hz.
- Il limite ridotto vale per il decoder principale, la fase tardiva (MSHV e beta8 ricevono lo stesso `nfb`), il
  secondo canale SDR e QO-100. Hound resta a 1000 Hz; uno spettro più largo di 4000 Hz scelto dall’operatore vince.
- Solo con «Adatta il decoder alla potenza del PC» acceso (di serie acceso) e mai nelle decodifiche da file.
- Registro verboso: «DECODIFICA: banda ridotta, limite alto 3000 Hz invece di 4000 Hz: il decoder non finisce in
  tempo (… ms su … utili, 2 decodifiche di fila, FT8); si torna a 4000 Hz dopo 20 decodifiche …» e «DECODIFICA:
  banda di nuovo fino a 4000 Hz (…)». Nessun messaggio nella finestra.
- Prova `test_nbm_decode_band`: 15 PASS (10 casi nuovi: avvio, una lenta non basta, 2 su 3, PC a cavallo del limite,
  PC veloce mai ridotto, ritorno dopo 20 veloci, una oltre il 60% azzera il conto, raddoppio fino a 160, ricaduta
  lontana senza raddoppio, reset, valori non validi).
- Revisione avversaria, corretti: (1) il limite ridotto entrava nell’identità della finale FT8 in coda
  (`DecodeOperatingContext::decodeHighFrequency`) e la riduzione la faceva scartare come «obsoleta», perdendo proprio
  il periodo del PC in ritardo: ora l’identità usa il limite pieno; (2) registro falso con lo spettro oltre 4000 Hz;
  (3) «2 di fila» non scattava su un PC a cavallo del limite: ora 2 su 3; (4) falso positivo all’avvio; (5) Hound a
  1000 Hz contava. Lasciati: la prova dal vivo (LiveAudioTestController) accetta 3000 o 4000; l’attesa raddoppiata
  vale per tutti i modi della sessione.
- Ordine con il regolatore del carico: la banda e il regolatore guardano le stesse decodifiche. Il regolatore sale già
  alla prima in ritardo, la banda alla seconda su tre: se il primo gradino del regolatore basta, la banda resta a
  4000 Hz. Da far confermare a IC8TEM (l’alternativa è ridurre prima la banda e poi cicli e sensibilità).

Prova nel programma vero (build `wsjtx-build-v490` di 6be47b294, `--test-mode`, FT8 con la fase tardiva, 300 s
dopo 45 s di riscaldamento). Per stare peggio di un PC a 2 core l’ho fatta girare su **un solo processore logico**
(affinità 1, 8 thread OpenMP), con il PC al 100% per le build di altre sessioni:

- in ritardo solo 2 decodifiche finali su 22: la prima del giro (5,3 s, ignorata come avvio) e una a 10,4 s dopo un
  blocco di 38 s del PC. Il regolatore è salito 0 → 1 → 3 e da lì le finali sono finite in 1,9-2,9 s su 4 s;
- quindi mai 2 su 3: **nessuna riga «DECODIFICA: banda ridotta»**, la banda è rimasta a 4000 Hz, come vuole «Ridurre
  solo se non ce la fa» (qui ce la fa, con il regolatore);
- nessuna finale FT8 scartata («Canceling obsolete pending FT8 final decode»: 0); 5 fasi tardive saltate perché la
  finale era in ritardo, come prima;
- GUI 8,9% di un core, decoder 30%, privata 257 MB (GUI) e 255 MB (decoder), righe in linea con le prove a 2 core.

Il passaggio a 3000 Hz e il ritorno a 4000 Hz sono provati solo dal test `test_nbm_decode_band` (15 su 15, compilato
a mano: nella build locale i test sono spenti, `WSJT_ENABLE_TESTS`). Nel programma vero non sono riuscito a
provocarlo: il regolatore rimette in tempo il decoder prima che la banda arrivi a 2 ritardi su 3.

## Come rifare le misure

Script nella scratchpad della 490 (`m490`): `caso490.sh` (un caso), `giro490*.sh` (le coppie), `tabella.cjs`
(tabella dai CSV del monitor), `fine.cjs` (fine della decodifica dal registro verboso), `conf.cjs` (messaggi
in comune fra due ALL.TXT), `dec4000.ps1` (decoder da solo, `-Modo ft8|ft4|q65 -Highs 3000,4000`).
