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

## 1.7.0 (lavoro-locale d00f2355c): valutazione delle voci unite

Lettura dei diff di ogni unione (`<merge>^1..<merge>`, senza traduzioni), in cerca di lavoro per ogni riga
decodificata o per ogni giro di `guiUpdate` (100 ms), cicli di ridisegno, timer, crescite senza limite e blocchi
del thread della GUI. Nessun ciclo di ridisegno senza fine trovato. Le correzioni sono **proposte** alle voci: i
loro rami non sono stati toccati. Le misure dell'exe unito arriveranno quando la 1.7.0 sarà compilata.

### Da correggere (in ordine)

1. **v66-info, CERTO, blocco della GUI.** `NbmCallInfoData.hpp` `history()` chiama `nbm::logbook::field()` per ogni
   record del log, e `field()` (`NbmLogBook.hpp`) compila una `QRegularExpression` nuova a ogni chiamata. Gira a ogni
   `refresh()` della finestra info (cambio di nominativo, locatore, banda o modo; mentre si digita, una volta ogni
   500 ms). Misura con un log ADIF sintetico (nominativi inventati), `-O2`:

   | QSO nel log | adesso | proposta | risultato |
   |---|---|---|---|
   | 5.000 | 240–340 ms | 3–8 ms | identico (4 casi) |
   | 30.000 | 1,6–1,8 s | 25–37 ms | identico (4 casi) |

   Proposta: (a) regex di `field()`/`setField()` in una cache `static QHash<QString, QRegularExpression>` per nome
   del campo (giova a tutti gli usi di NbmLogBook); (b) in `history()` saltare i record che non contengono il
   nominativo (`!r.contains (c, Qt::CaseInsensitive)`): un record con CALL uguale a `c` lo contiene sempre, quindi
   nessun record valido si perde. RAM: `records_` tiene tutto il log in UTF-16 per tutta la sessione (il dialogo si
   nasconde, non si chiude); si può tenere un indice per nominativo o svuotarlo in `hideEvent`.
2. **v6-wanted, CERTO.** `mainwindow_nbmwanted.cpp` `nbmWantedComplete` rifà `classifyDecode` completo (cty, 2–4
   ricerche nel log, WPX, LotW) su ogni CQ del periodo a ogni passata del decoder (2–3 in FT8): 100–150
   classificazioni a periodo, anche quando `decideWantedCall` poi le scarta (bersaglio già scelto, QSO in corso,
   TX spenta, Caccia/MA). Proposta: non costruire `cqs` se c'è già un bersaglio; valutare prima le guardie del passo 2
   e classificare solo se passano (nel ramo None usare `!m_nbmWantedCands.empty ()`, stessa dimensione). Inoltre la
   lettura di `NBM/WantedAutoCall` da QSettings a ogni riga va tenuta in un membro.
3. **v34-atno, CERTO (solo con le notifiche accese).** `NbmDxccAlert.cpp` `dxccAlertFor`: per ogni riga con segno
   DXCC/DXCCBand `dxccStatus` scorre due volte tutto `worked_` (`WorkedBefore::counts`, con un `toUpper ()` per voce),
   e il freno contro le ripetizioni si controlla *dopo*. Proposta: `throttle ().blocked (country, band, now)` (solo
   lettura) prima di `dxccStatus`; in `counts` confronto `QString::compare (..., Qt::CaseInsensitive)` al posto di
   `toUpper ()`.
4. **v7-hound, PROBABILE (solo in Hound col Fox riconosciuto).** `mainwindow_houndauto.cpp` `placeQueueLabel` fa
   `findChildren<QLabel *>` su tutta la finestra e `setText` per ogni riga decodificata: raggruppare con un
   `singleShot (0)` (testo finale identico, appena dopo la raffica). `HoundAutoTracker::m_callers` non perde le voci
   vecchie: potarle in `tick` (`period - last >= callerWindow`), comportamento identico.
5. **v4-risposte, PROBABILE (solo con «CQ: DXCC+Dist»).** `updateRespondTarget` rifà `classifyDecode` per ogni CQ già
   classificato poco prima in `readFromStdout`: passare la classificazione e riusarla se modo, banda e testo
   coincidono.
6. **v40-michiama, piccolo.** Il `QTimer` da 250 ms gira sempre, anche con la voce spenta (valore di serie):
   avviarlo solo con la voce accesa.
7. **v90-aggancio, piccolo e continuo.** `nbmCallArmDecorate` ogni 100 ms ricostruisce il tooltip e chiama due volte
   `setToolTip` (il secondo scatta sempre perché `check_button_color` rimette il testo base); da armato anche
   `adjustSize`/`raise` del badge. Proposta: ricalcolare solo quando cambia lo stato (chiave stato+nominativo+cicli) e
   aggiungere il suffisso in `check_button_color` con un solo `setToolTip` sotto confronto.

### Trascurabili (ritocchi facoltativi)

- v88-fumetti: il filtro su qApp esce subito; a ogni Resize `inherits ("QTipLabel")` (si può controllare prima
  `isWindow ()`).
- v60c-1366: `textW` crea QFont/QFontMetrics ~32 volte ogni 2 s: calcolare una volta il vettore delle larghezze.
- v39-impostazioni: `GridReflow::update` rifà le griglie a ogni Resize anche a larghezza uguale (solo a finestra
  aperta).
- v12-pskr: `bands_` tiene gli elenchi dei mittenti delle bande scadute.
- v36-tci: `feed()` fa split/join in più per ogni messaggio (1–3 µs).
- v50-nbsmart: due copie del blocco I/Q (< 0,5 % di un core a 192 kS/s, blanker spento di serie).
- v1-ft8: copia di 720 KB per decodifica, contro la passata 3 risparmiata (bilancio positivo).
- v8 (codice della 1.6.0): `nbmFindLine` risale fino a 600 blocchi con `trimmed ()` per voce a ogni riga o
  scorrimento, solo se qualcuno ci ha chiamato di recente.

### Pulite

v19-esterno (già un'ottimizzazione, cache limitata), v60-istanze, v58-arch, v47-potenza, v56-azzera, v10-fsk441,
v48-banco-2, v53-ft4, v8-evidenze (codice nuovo).

## 1.7.0 misurata (lavoro-locale e134a447c), 9/12

Stesse condizioni di prima (`v89-misure/unita/giro2.sh`, `--test-mode`, rig di prova, `NBM_TEST_GUI=1`, 20 s di
avvio scartati). Exe: **1.7.0** = wsjtx-tests-fix; **1.6.0** = pacchetto; **v89** = wsjtx-build-v89 (9646de232);
**v89v** = 1.7.0 + ramo v89-voci + MSHV (e1cf38392, sotto).

### A riposo (40 s per prova; CPU in % di un core, memoria in MB)

| Modo | exe | CPU media | CPU picco | WS medio | privata max | finestra: mediana / p99 / max |
|---|---|---|---|---|---|---|
| FT8 | 1.7.0 | 0,3 % | 2,5 % | 107 | 615 | 0,1 / 1,6 / 10,6 ms |
| FT8 | 1.6.0 | 82,3 % | 91,6 % | 117 | 626 | 0,8 / 3,9 / 13,5 ms |
| FT8 | v89 | 0,6 % | 3,8 % | 105 | 612 | 0,1 / 1,9 / 13,5 ms |
| FT8 | **v89v** | 0,5 % | 2,5 % | 105 | **282** | 0,1 / 2,7 / 6,8 ms |
| FT4 | 1.7.0 | 0,5 % | 2,4 % | 106 | 613 | 0,1 / 2,1 / 20,2 ms |
| FT4 | 1.6.0 | 81,3 % | 87,7 % | 117 | 625 | 0,6 / 17,0 / 23,7 ms |
| FT4 | v89 | 0,5 % | 2,4 % | 105 | 613 | 0,1 / 1,8 / 14,1 ms |
| FT4 | **v89v** | 0,7 % | 3,6 % | 105 | **282** | 0,1 / 1,7 / 6,8 ms |
| MSK144 | 1.7.0 | 0,5 % | 3,7 % | 106 | 614 | 0,1 / 1,5 / 1,6 ms |
| MSK144 | 1.6.0 | 80,7 % | 89,8 % | 119 | 628 | 0,6 / 8,1 / 13,6 ms |
| MSK144 | v89 | 0,5 % | 2,4 % | 107 | 614 | 0,1 / 2,0 / 14,3 ms |
| MSK144 | **v89v** | 0,6 % | 4,9 % | 108 | **285** | 0,1 / 3,0 / 40,5 ms |
| Q65 | 1.7.0 | 0,5 % | 4,8 % | 103 | 611 | 0,1 / 1,6 / 1,9 ms |
| Q65 | 1.6.0 | 80,7 % | 90,2 % | 117 | 626 | 0,6 / 3,2 / 17,0 ms |
| Q65 | v89 | 0,3 % | 2,4 % | 102 | 610 | 0,1 / 1,8 / 2,8 ms |
| Q65 | **v89v** | 0,4 % | 2,4 % | 102 | **279** | 0,1 / 1,6 / 9,5 ms |

Decoder a riposo: 0 %, 13 MB in tutti. Nessuna crescita di memoria. Nessun blocco della finestra oltre 100 ms.

### Con decodifica: registrazioni FT8 (90 s, file dopo file, 2 giri)

Si parte da un file della cartella delle registrazioni seguito da 40 periodi interi (sola lettura, sul posto;
la prova precedente partiva da uno spezzone corto e non aveva decodificato nulla: rifatta).

| Giro | exe | nbmodes CPU media / picco | WS | privata max | decoder CPU media / picco | decoder WS / privata | righe decodificate | finestra p99 / max |
|---|---|---|---|---|---|---|---|---|
| 1 | 1.7.0 | 14,6 / 23,4 % | 126 | 621 | 304 / 381 % | 80 / 160 | 1951 | 28,4 / 57,1 ms |
| 1 | v89v | 14,5 / 24,6 % | 126 | **290** | 304 / 387 % | 79 / 160 | 1982 | 28,0 / 92,3 ms |
| 2 | 1.7.0 | 14,2 / 21,7 % | 127 | 624 | 302 / 378 % | 79 / 158 | 1951 | 25,9 / 35,8 ms |
| 2 | v89v | 14,9 / 31,2 % | 126 | **290** | 297 / 383 % | 80 / 160 | 1951 | 28,3 / 70,2 ms |

I file si decodificano uno dopo l'altro alla massima velocità (non ogni 15 s): il decoder usa ~3 core e
nbmodes ~15 % di un core per tutta la prova; in ricezione vera la media si divide per ~5. Le 1982 righe del
giro 1 sono un file in più finito nei 90 s, non righe diverse (giro 2: 1951 e 1951).

### MSHV: 330 MB di zeri dentro nbmodes.exe (commit e1cf38392 sul ramo v89-voci)

`nm` sull'exe 1.7.0: `.data` = 359 MB, di cui 330 MB sono 18 array statici di `mshv/HvDecoderMs/decoderpom.cpp`
(buffer FFT per 6 thread). Sono zeri, ma con `-fdata-sections` GCC per Windows li mette in `.data` invece che in
`.bss`: finivano dentro il file (nbmodes.exe 420 MB) e nella memoria privata di ogni avvio. Ora si allocano al
primo uso (calloc, allineati a 64 byte, mai liberati perché i piani FFTW tengono l'indirizzo).

- nbmodes.exe: **420 → 73 MB** su disco (`.data` 359 → 12,6 MB); privata a riposo **~613 → ~282 MB**; con
  decodifica FT8 **~622 → 290 MB**. CPU e tempi della finestra uguali.
- Prova di risultato identico: 64 WAV generati con `nbm_ms_gen` (modi MSHV 0-7, 4 ampiezze, con e senza QRM)
  decodificati da `nbm_ms_ndecode` compilato prima e dopo: 167 righe (103 decodifiche), file uguali byte per
  byte. Usando un modo MS i buffer tornano solo per i thread che lavorano.

### Onda TX e JT65 di MSHV (commit b31ff9f83 e 119f9bca7 sul ramo v89-voci)

- `foxcom_`: l'onda TX precalcolata (55 MB in `.bss`, usata da Fox, SuperFox, Multi Answer, FT4, CW e modi
  MS) ora si alloca alla prima trasmissione (`lib/nbm_foxwave.f90`, calloc, mai liberata). Prova: libreria
  Fortran vecchia e nuova, foxgen con 1-5 slot e 3 onde SuperFox: 4.964.352 campioni uguali byte per byte.
- `ca_65`/`rfilt_65` di MSHV (10 MB, stesso difetto di `.data`): allocati al primo uso; servono solo a JT65 di
  MSHV, che NBMODES non usa. Prova: 80 WAV dei modi MSHV 0-9, uscita uguale byte per byte.

| exe | nbmodes.exe su disco | `.data` | `.bss` | privata a riposo (FT8 / Q65) |
|---|---|---|---|---|
| 1.7.0 | 420 MB | 359 MB | 78 MB | 615 / 611 MB |
| + e1cf38392 (MSHV FFT) | 73 MB | 12,6 MB | 78 MB | 282 / 279 MB |
| + 119f9bca7 e b31ff9f83 | **62 MB** | **1,8 MB** | **20,7 MB** | **215 / 214 MB** |

CPU a riposo 0,2 %, finestra p99 0,9-1,2 ms (40 s per prova). Alla prima trasmissione l'onda torna (55 MB
impegnati, toccati solo i campioni scritti).

### Ancora da valutare

- Riserva di heap di 512 MB nel collegamento (`-Wl,--heap,0x20000000`, CMakeLists.txt:1417): solo spazio di
  indirizzi riservato, non impegnato: non pesa, si può lasciare.
- Il resto dell'exe (`.text` 19 MB, risorse Qt 25 MB in sola lettura) è condiviso e non conta come privato.

## Voce 160 (11/12): proposte 1-6 del piano OTTIMIZZAZIONE-CPU-RAM-10dic e MSK144 di sottofondo

Ramo `v160-ottimizza` (base lavoro-locale 49b333cac). Misura con gli strumenti di `studi/ottim-strumenti`
(`caso.sh`, `mon.ps1`): `--test-mode`, `NBM_TEST_GUI=1`, 40 s di avvio scartati, 90 s di misura; prima = exe della
base, dopo = exe del ramo (bb71cdc9b), alternati caso per caso. Il PC era al 100% per le build di altre sessioni: valgono
i rapporti, non i valori assoluti. CPU in % di un core dell'i7, memoria in MB (processo nbmodes; il decoder non cambia).

| Caso | CPU media prima / dopo | CPU picco prima / dopo | privata prima / dopo | WS prima / dopo |
|---|---|---|---|---|
| FT8 a riposo | 5,1 / 3,6 | 41,7 / 8,7 | 325 / 325 | 141 / 142 |
| FT8 a riposo, 14 bande nascoste (HiddenBands dell'operatore), 3 giri | 5,1-7,2-4,6 / 6,9-6,4-5,3 | 9-79 / 12-69 | 316-326 / 325-326 | 140-144 / 137-143 |
| MSK144 a riposo, display MS | **20,8 / 7,9** | 49,1 / 21,4 | **300 / 237** | 169 / 128 |
| MSK144, display MS, audio di banda vero (WAV FT8) | 232,8 / 236,1 | 279,5 / 296,6 | **312 / 249** | 177 / 136 |
| **JT6M dal display MS, audio di banda vero** | **111,1 / 9,7** | 267,8 / 61,6 | **392 / 327** | 182 / 139 |

- MSK144 a riposo: -62% di CPU (proposte 1 e 2: ricerca dei ping e ridisegno a strisce del display MS).
- JT6M: -91% di CPU. E' la decisione di IC8TEM dell' 11/12: in JT6M il decoder MSK144 di sottofondo (mskrtd) non gira
  piu'; in FSK441, JTMS e ISCAT gira solo con la casella «Anche MSK144».
- MSK144 con audio di banda vero: invariato. Il costo e' mskrtd sull'audio vero (54 thread) e la decodifica automatica
  dei ping: sono le proposte 7, 8 e 11 del piano, non fatte qui.
- Privata in MSK144 e JT6M: circa -63 MB. Circa 41 MB sono il buffer `clean` di ZAP e NB2 (proposta 4); il resto e'
  probabilmente lo heap lasciato dalle allocazioni ripetute della vecchia pingSegments (non misurato a parte).
- Decodifiche: i 6 WAV MSK144 decodificati da file con ZAP e NB2 accesi danno le stesse 173 righe di ALL.TXT prima e dopo
  (SNR, DT, frequenza audio, messaggio; cambia solo la colonna della frequenza della radio di prova).
- Bande nascoste (proposta 3): nessuna differenza misurabile, dentro il rumore del PC carico. Le 14 bande nascoste
  dell'operatore sono quasi tutte VHF/UHF, fuori dal gruppo di bande attivo in FT8 HF: il guadagno c'e' solo per le
  bande nascoste del gruppo attivo.
- Proposta 5 (GPU sotto i 6 GB) non entra in questa misura: in `--test-mode` la cascata e' sempre raster.
