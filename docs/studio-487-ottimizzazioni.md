# Voce 487 — fonti di blocco della finestra, cane da guardia, ottimizzazioni (17/12)

IC8TEM, 17/12: «cerca prima eventuali fonti di blocco del programma e prova a correggerle. poi se comunque dovesse
bloccarsi, puoi proporre un popup in cui annunci la chiusura per blocco e se riesci a preparare lo zip per
l'assistenza. poi a ruota studia le ottimizzazioni di cpu-gpu-ram».

Base: rel1100 (1010dd453). Riferimento: PC degli utenti (Windows 7, 4 GB, 2 core). Già fatte e non ripetute: voci 479
(thread della radio), 481 (RAM della cascata su GPU), 462/473 (vedi `docs/studio-462-ottimizzazioni.md`), 484, e il
TCI con ExpertSDR3 (voce 485).

Segni: **[misura]** numero misurato qui; **[registro]** letto nel registro verboso di IC8TEM (copia, 16/12 19:26 →
17/12 22:34, ore UTC); **[stima]** conto da verificare sul PC vecchio.

## 1. Fonti di blocco del thread della finestra

Ricerca in tutto il codice di rel1100 (attese sincrone, I/O nel thread della finestra, rete, mutex, modali, liste,
memoria condivisa, kill del decoder, chiusura). Il registro verboso non ha un battito della finestra: i buchi fra le
righe sono quasi tutti silenzi normali fra due periodi FT8. Le righe utili sono quelle con le fasi (PERF) e i
caricamenti a durata nota.

### Corretti nella parte 1

| # | Punto | Prova | Correzione |
|---|---|---|---|
| 1 | Chiusura ferma 3,4-5,1 s: `G7Locator::flushNow` riscrive CALL3.TXT (20 MB) in `closeEvent` | [registro] 17/12 06:44:35.98 «RETI: apprendimento salvato» → 06:44:41.09 decoder.shutdown; uguale alle 06:52:32 → 06:52:37 e il 16/12 22:47:54 → 22:47:57 | `flushAtClose`: in sottofondo (QSaveFile); fasi nuove nel registro |
| 2 | Database della fase tardiva (1,28 milioni di nominativi) caricato nella finestra alla prima riga tardiva | [registro] ~3 s a ogni avvio sull'i7: 16/12 19:26:31.76 → 34.62; 17/12 05:07:48.15 → 51.47; 06:49:01.10 → 04.50 | caricato in sottofondo all'avvio della prima fase tardiva |
| 3 | Semaforo di sistema «mem_qmap» preso 20 volte al secondo in `guiUpdate` anche senza QMAP; stessa chiave per tutte le istanze, `QSharedMemory::lock` senza limite | codice; un processo che muore tenendolo (chiusura forzata della 479) ferma per sempre l'altra istanza | lock solo se QMAP ha scritto qualcosa |
| 4 | Kill del decoder: `waitForFinished (5000)` nel timer | codice | riprova ogni 500 ms, finestra viva |
| 5 | Avvisi modali impilati: ALL.TXT non apribile (uno per riga decodificata), registro TX, errore WAV a ogni periodo, errori SSL di ogni richiesta HTTPS automatica | codice | uno alla volta, gli altri nel registro |

Revisione avversaria della parte 1 (corretti): la scrittura di chiusura di CALL3.TXT si aspetta (al massimo 30 s, decisione di IC8TEM «Fino a 30 s», poi si esce con il file di prima intatto;
finestra già sparita) prima di togliere il blocco dell'istanza, 10 s nell'uscita forzata della 479 e 30 s nella
finestra nuova del cambio di configurazione (`G7Locator::waitCloseWrite`); il database della fase tardiva parte già
alla prima decodifica (anche col primo periodo a metà), con un errore del thread che non si ripete a ogni riga; i
segni «avviso aperto» si azzerano in `~MainWindow`; la richiesta HTTPS scartata con una domanda SSL già aperta va nel
registro. Restano possibili blocchi di «mem_qmap» nel modo Q65 (spento di serie).

### Lasciati per dopo (non sicuri da cambiare stanotte)

| Punto | Perché resta |
|---|---|
| `~MainWindow`: `m_audioThread.wait ()` e attese dei WAV senza limite | con un limite il QThread verrebbe distrutto mentre gira (chiusura con errore); va fatto come nella 479 (salvare e uscire) |
| `lookup ()`: `Call3Index::scan` legge tutto CALL3.TXT nel doppio clic quando l'indice non è pronto (0,3-1 s sull'i7) | serve decidere cosa mostrare mentre l'indice si rilegge |
| Registro verboso: `synchronous_sink` con `auto_flush` per ogni riga (`WSJTXLogging.cpp`) | [registro] fino a 26.800 righe l'ora, ~125 per periodo FT8 a raffica dopo la decodifica; un sink asincrono sposta il costo, ma in caso di arresto si perderebbero le ultime righe, che sono proprio quelle che servono |
| `QSharedMemory` «mem_qmap» con chiave uguale per tutte le istanze anche nel modo Q65 | Q65 spento di serie; cambiare la chiave tocca QMAP |
| Fase tardiva: `nbmLatePlausible` e `lookup` ok; JTDX/MSHV in parallelo `waitForStarted (8000)` | azione dell'utente, limitata |

## 2. Cane da guardia della finestra (parte 2)

Vedi `widgets/NbmGuiWatch.hpp`. Soglia 60 s su tutti i PC (IC8TEM: «60 s»); 3 minuti nei primi 3 minuti dall'avvio, 10 minuti con Impostazioni, import ADIF o un dialog modale aperto; sospensione del PC riconosciuta,
mai chiusura automatica (pulsante di serie «Aspetta»). Prova: `test_nbm_gui_watch`; `--test-mode` con
`NBM_TEST_GUI_HANG=<s>` e `NBM_GUI_WATCH_ANSWER=close|wait`.

Revisione avversaria della parte 2 (giudizio: può entrare, con il punto 1): (1) ogni riga del registro dal thread di
guardia va in un thread a parte con limite di 500 ms (il sink sincrono ha un mutex: con la finestra ferma dentro una
scrittura del registro il cane da guardia si sarebbe fermato con lei); lo zip conta come pronto se il file c'è; (2) il
gancio dei pulsanti guarda la classe della finestra di dialogo; (3) l'arresto della radio si chiama tenendo il mutex
che `~Configuration::impl` prende per toglierlo; (4) l'avviso «PTT non confermato» non sparisce da solo; (5) dopo
`stop ()` niente più registro; (6) «PTT chiesto» torna falso quando la radio si chiude. Restano: niente guardia durante
la chiusura (dopo `disarm`); i QProcess di Decodium/MSHV/JTDX restano orfani nell'uscita forzata come nella 479.

## 3. Ottimizzazioni (parte 3)

Coordinata con la 462 (messaggio del 17/12 sera): i suoi punti 1-11 non si toccano.

### 3.1 CALL3-imparati.txt riscritto per ogni locatore — corretto

- Ogni locatore imparato (spot DM4X del cluster, locatore cambiato in aria) chiamava `G7Locator::rememberLearned`,
  che nel thread della finestra leggeva tutto il file, lo divideva in righe e lo riscriveva con QSaveFile.
- [registro] 1444 locatori dal cluster in 16 ore di aria (624 il 16/12, 820 il 17/12), a raffiche (all'avvio decine
  nello stesso secondo).
- [misura] su copia del file di IC8TEM (10.300 righe, 257 KB), banco con lo stesso codice, i7 carico dalle build:
  **18,3 ms a chiamata in media (peggiore 61 ms)** e in un secondo giro **57,7 ms (peggiore 2,35 s)**: la punta è
  QSaveFile (rinomina del file) con l'antivirus. 1444 × 257 KB ≈ **370 MB scritti su disco** per sessione.
- Correzione: le righe si raccolgono in memoria e si scrivono insieme in sottofondo 20 s dopo la prima (e alla
  chiusura, e alla distruzione di G7Locator). Nel thread della finestra resta un inserimento in una tabella (µs). Al
  massimo 3 scritture al minuto invece di una per locatore. Stesso file, stesse righe; un mutex tiene una scrittura alla
  volta. Se il programma si chiudesse di colpo si perderebbero al massimo 20 s di locatori, che restano comunque in
  attesa anche per CALL3.TXT.

### 3.2 Proposte (non fatte)

| # | Punto | Misura | Guadagno atteso sui PC vecchi | Rischio |
|---|---|---|---|---|
| 1 | Registro verboso asincrono (o flush ogni N righe) | [registro] picco 524 righe al minuto, ~125 per periodo | [stima] da qualche ms a decine di ms per periodo nel thread della finestra con disco lento e antivirus | medio: righe perse in caso di arresto; meglio un sink asincrono con flush all'errore |
| 2 | `lookup` con l'indice non pronto: niente scansione completa, locatore dopo la rilettura | 0,3-1 s sull'i7 (commento del codice) | secondi sul PC vecchio al doppio clic dopo un aggiornamento di CALL3 | basso-medio |
| 3 | Attese senza limite in `~MainWindow` | codice | chiusure appese col driver audio fermo | medio |
