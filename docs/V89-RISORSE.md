# Voce 89: processi che usano molta CPU e RAM

Richiesta di IC8TEM (9/12): verificare quali processi usano molta CPU e molta RAM e ottimizzarli, lasciando
invariate le funzioni. Ramo `v89-risorse` (da `lavoro-locale` cdd80da1d), nessun push. Il commit resta aperto
per le funzioni che altre sessioni stanno ancora compilando.

**Attenzione ai numeri.** Il PC era molto carico per le compilazioni di altre sessioni: i valori assoluti sono
sporchi. Ogni confronto prima/dopo è stato fatto nelle stesse condizioni, con le prove alternate.

## Come si misura (tools/v89)

| Strumento | Cosa fa |
|---|---|
| `misura_risorse.ps1` | Avvia `nbmodes.exe --test-mode --rig-name=laytest-v89` (`NBM_TEST_GUI=1`, modo scelto nel profilo di prova). Ogni secondo legge per processo (nbmodes e figli: decoder, udp, MSHV) la CPU in % di un core, il working set, la memoria privata e i thread. Ogni 100 ms manda `WM_NULL` alla finestra e misura quanto tarda a rispondere (blocchi del thread della GUI). |
| `cpu_riposo.ps1` | Solo la CPU di nbmodes.exe a riposo, per confrontare in fretta più eseguibili. |
| `campiona.cpp` | Campionatore di pile in sola lettura: sospende il thread della finestra ogni 10 ms e risale la pila (StackWalk64 con le tabelle .pdata x64). Compilare con `g++ -O1 campiona.cpp -ldbghelp -lpsapi`. |
| `risolvi.sh` | Dai campioni ai nomi delle funzioni (tabella dei simboli con `nm`: il Release non ha DWARF). Dice la prima funzione nostra di ogni campione e i conteggi inclusivi. |
| `misura_decoder.ps1` | `nbmodes-decoder` da riga di comando sugli stessi WAV: CPU, tempo, picco di working set e di memoria privata, thread. |
| `foto_finestra.ps1` | Fotografia della finestra in test-mode (PrintWindow). |

Mai radio vera, mai trasmissione: sempre `--test-mode` con un rig di prova. I WAV vengono dal banco della
voce 48 (FT8, FT4, MSK144: 10 file per modo) e, per Q65, da 5 WAV `q65sim` A, 60 s, −20 dB.

## Prima: 1.6.0 (pacchetto) a riposo

Profilo di prova senza scheda audio, quindi vista compatta e riquadro rosso «nessun audio» visibile, nessuna
decodifica. 40 s dopo 20 s di avvio, CPU in % di un core (8 thread logici).

| Modo | nbmodes CPU media | CPU picco | WS medio | privata max | thread | finestra: mediana / p99 / max | decoder CPU | decoder WS |
|---|---|---|---|---|---|---|---|---|
| FT8 | 75,2 % | 89,3 % | 115 MB | 625 MB | 19 | 0,7 / 10,3 / 15,5 ms | 0 % | 13 MB |
| FT4 | 74,5 % | 94,6 % | 113 MB | 624 MB | 19 | 0,5 / 15,7 / 18,4 ms | 0 % | 13 MB |
| MSK144 | 76,5 % | 95,7 % | 116 MB | 627 MB | 19 | 0,5 / 7,6 / 8,6 ms | 0 % | 13 MB |
| Q65 | 71,2 % | 86,6 % | 115 MB | 626 MB | 19 | 0,7 / 7,1 / 19,2 ms | 0 % | 13 MB |

Confronto con build di altri rami nelle stesse condizioni (`cpu_riposo.ps1`, FT8): v2, v8, v10, v12 e v56
(senza le unioni della 1.6.0) stanno a 0,7–1,0 % di un core. Il build di `b9e64d89f` (`wsjtx-tests-fix`,
lavoro-locale con la fascia compatta nuova) arriva al **112 %**.

La memoria privata di ~625 MB è quasi tutta riservata in partenza: non cresce nel tempo (crescita 0 MB in
tutte le prove).

### Dove va la CPU (campionatore, 1500 campioni in 15 s, build di b9e64d89f)

| Campioni | Funzione nostra più vicina |
|---|---|
| 552 (37 %) | `NbmBannerLabel::paintEvent` (riquadro rosso degli errori, voce 60) |
| 467 | `ExceptionCatchingApplication::notify` (eventi della finestra: ridisposizioni e disegni) |
| 235 | `MultiGeometryWidget<QMainWindow>::event` |
| 148 (10 %) | `NbmCompactBarFit::eventFilter` (fascia in alto della vista compatta, commit b9e64d89f) |

Il 53 % dei campioni ha come foglia `win32u.dll` (disegno GDI), il 19 % `Qt5Gui.dll`.

### Decoder da riga di comando (1.6.0)

| Modo | file | CPU per file | tempo | picco WS | privata max | thread |
|---|---|---|---|---|---|---|
| FT8 `-8 -d 3` | 10 | 1,36 s | 1,40 s | 31 MB | 98 MB | 4 |
| FT4 `-5 -d 3` | 10 | 0,37 s | 0,39 s | 24 MB | 93 MB | 4 |
| MSK144 `-k` | 10 | 1,02 s | 0,77 s | 63 MB | 95 MB | 7 |
| Q65 `-3 -b A` | 5 | 0,31 s | 0,32 s | 105 MB | 137 MB | 4 |

Il decoder è contenuto, non cresce e non è stato toccato.

## Cause e correzioni

### 1. Riquadro degli errori: ridisegno senza fine (corretto, commit 067a5e122)

`NbmBannerLabel::paintEvent` (voce 60) calcolava a ogni disegno `heightForWidth (width ())` per fissare
l'altezza del riquadro. Su un QLabel a testo ricco `heightForWidth` reimposta la larghezza del documento
interno, e il documento chiede un nuovo `update()`: ogni disegno ne programmava un altro. Il giro gira alla
velocità dello schermo finché il riquadro è visibile (scheda audio assente, errori di porte COM o CAT), e
trascina il disegno di mezza finestra.

Correzione: la classe passa in `widgets/NbmBannerFit.hpp` come `nbm::BannerLabel` e ricorda l'ultima
altezza per larghezza e testo; la cache si svuota a ogni cambio di carattere, stile o lingua (`changeEvent`).
L'altezza al primo adattamento è identica a quella della 1.6.0 (vedi sotto per il difetto corretto in 9646de232).

Prova: `tests/unit/common/test_nbm_banner_fit.cpp` (QtTest, piattaforma offscreen), con accanto la classe
della 1.6.0 copiata com'era:

- a riposo in 600 ms: 1.6.0 **1563 disegni**, nuova **0**;
- altezza, minimo e massimo identici per 5 larghezze (140–800 px) × 2 testi;
- identici anche dopo un restringimento della colonna e un cambio di foglio di stile.

**Difetto della 1.6.0 corretto insieme (commit 9646de232, segnalazione della voce 60).** Nella compatta allargata
a 1500×950 il riquadro restava alto ~100 px. `QLabel::heightForWidth` (Qt 5) non restituisce mai meno di
`minimumHeight`, e dopo il primo `setFixedHeight` il riquadro poteva solo crescere: allargando la colonna o
passando da un testo lungo a uno corto restava alto. `nbm::BannerLabel::naturalHeightFor` misura senza il
minimo; la usano la cache del disegno e la regola di `nbmFitMainArrangement`. Prova `followsWideAndNarrow`
(470 → 1480 → 470 px, due giri): 140 → 56 → 140 px, come un riquadro creato già a quella larghezza; la 1.6.0
restava a 140. In `sameHeightAsBefore` il riferimento è ora la 1.6.0 creata direttamente col testo giusto.

### 2. Fascia in alto della vista compatta (corretta dalla sessione principale, 4e6fd36a5, unita qui)

`NbmCompactBarFit::fit()` (commit `b9e64d89f`) a ogni `LayoutRequest` rimette spaziatura 10 e scritta intera
e poi, se non ci sta, 4 e scritta corta: ogni cambio invalida il layout e genera un nuovo `LayoutRequest`.
Quando la fascia è stretta il giro non si ferma (10 % dei campioni). Proposta mandata alla sessione principale,
che l'ha applicata in `lavoro-locale` (4e6fd36a5): lo stato voluto si calcola senza passaggi intermedi e
spaziatura e scritta cambiano solo se diverse. Questo file non l'ha toccata; è arrivata con l'unione 449a4643c.

### 3. Avvio del decoder tollerante al carico (commit f86c10640 e 432e7c078)

Con la CPU al 100 % il decoder poteva non completare l'avvio entro i 5 s fissi
(`DecoderProcessSupervisor`). Il controllo resta: ogni 5 s, se il processo è ancora vivo, si scrive nella
diagnostica «decoder non ancora pronto dopo N s (PC carico?): attesa prolungata» e si aspetta ancora, fino a
30 s; un decoder morto o muto fallisce come prima. Il messaggio d'errore ora dice «within thirty seconds»
(`mainwindow.cpp`), nelle 20 traduzioni cambia solo il numero (lrelease-qt5: 0 «unfinished»).
Prove in `test_decoder_process_supervisor.cpp`: decoder lento (8 s) che diventa pronto; decoder muto che
fallisce al limite (12 s nella prova); il vecchio limite di 5 s resta verificabile con `setStartLimit`.
Nota: il «Process crashed» visto dalle voci 6 e 8 non era il carico ma il PATH senza fftw
(`libfftw3f_threads-3.dll`); lanciare sempre con `avvia-prova.sh`.

### Controllati e lasciati come sono

- `guiUpdate` ogni 100 ms, controllo della RAM ogni 10 s, misura delle risorse ogni 10 s (una fotografia dei
  processi): meno dell'1 % a riposo nei build senza il giro del riquadro.
- Nessun altro `paintEvent` del codice NBMODES fa misure del testo o cambia geometrie.
- Memoria: nessuna crescita nel tempo nelle prove a riposo.

## Dopo: wsjtx-build-v89 (9646de232) a confronto, stesse condizioni

Stesse condizioni del «prima» (vista con le barre, riquadro «nessun audio» visibile, 40 s dopo 20 s di avvio).
Per ogni modo i tre exe sono misurati uno dopo l'altro: **v89** = `wsjtx-build-v89` (questo ramo, 9646de232),
**tf** = `wsjtx-tests-fix` (lavoro-locale 4e6fd36a5: fascia compatta già corretta, riquadro no),
**1.6.0** = pacchetto. CPU in % di un core; il PC era carico per altre compilazioni.

| Modo | exe | CPU media | CPU picco | WS medio | privata max | thread | finestra: mediana / p99 / max |
|---|---|---|---|---|---|---|---|
| FT8 | **v89** | **0,6 %** | 4,7 % | 105 MB | 613 MB | 21 | 0,1 / 2,0 / 17,2 ms |
| FT8 | tf | 81,0 % | 89,4 % | 103 MB | 611 MB | 21 | 0,8 / 8,3 / 17,8 ms |
| FT8 | 1.6.0 | 57,1 % | 87,0 % | 114 MB | 624 MB | 19 | 0,9 / 21,0 / 44,0 ms |
| FT4 | **v89** | **0,5 %** | 3,5 % | 102 MB | 610 MB | 21 | 0,1 / 17,5 / 28,1 ms |
| FT4 | tf | 57,5 % | 83,3 % | 106 MB | 614 MB | 21 | 1,3 / 17,8 / 24,1 ms |
| FT4 | 1.6.0 | 56,1 % | 91,2 % | 115 MB | 625 MB | 19 | 1,2 / 19,4 / 47,1 ms |
| MSK144 | **v89** | **0,9 %** | 3,6 % | 107 MB | 614 MB | 21 | 0,1 / 12,5 / 68,2 ms |
| MSK144 | tf | 80,5 % | 88,9 % | 107 MB | 615 MB | 21 | 0,8 / 11,8 / 31,5 ms |
| MSK144 | 1.6.0 | 75,1 % | 87,6 % | 119 MB | 630 MB | 19 | 0,6 / 11,1 / 11,2 ms |
| Q65 | **v89** | **0,5 %** | 2,3 % | 105 MB | 613 MB | 21 | 0,1 / 3,1 / 14,6 ms |
| Q65 | tf | 68,5 % | 86,2 % | 103 MB | 611 MB | 21 | 1,2 / 6,2 / 18,2 ms |
| Q65 | 1.6.0 | 70,9 % | 87,6 % | 113 MB | 624 MB | 19 | 0,7 / 4,0 / 5,9 ms |

- nbmodes a riposo: da 56–81 % di un core a **0,5–0,9 %**, in tutti e quattro i modi.
- La fascia compatta corretta da sola (tf) non basta: il ridisegno del riquadro tiene la CPU a 57–81 %.
- Memoria: working set e privata ~10 MB sotto la 1.6.0, nessuna crescita nel tempo. I thread passano da 19 a
  21 anche in tf: vengono da `lavoro-locale`, non da questo ramo.
- Finestra: nessun blocco oltre 100 ms in nessuna prova; mediana del ping da ~1 ms a 0,1 ms.
- Decoder: 0 % e 13 MB in tutti (senza audio non decodifica); da riga di comando non è stato toccato.
- Prove: `test_nbm_banner_fit` 15 superate, `test_decoder_process_supervisor` 13 superate e 2 saltate (come
  prima), compilate a parte con le stesse sorgenti.

Dati grezzi: `v89-misure/dopo/*.csv` e `*.txt` (fuori dal repository).
