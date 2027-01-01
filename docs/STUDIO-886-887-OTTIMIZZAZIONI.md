# Voci 886 e 887 – studio per la 1.19: meno righe, meno CPU e RAM

Studio di sola lettura sul commit 9ee478b78 (30/12): nessuna build, nessuna prova, nessuna misura di tempo.
Le righe sono **contate** nel codice, con «~» dove il conto è approssimato. I guadagni di CPU e RAM sono **stimati**, salvo dove è scritto «misurato».
«Non usato» = nome cercato in tutto il codice, connect per nome, `on_<oggetto>_<segnale>`, file .ui, CMake, plugin, prove e Fortran. Prima di togliere si rifà la ricerca: la conferma finale è la build completa con le prove.

## 886 – Meno righe, stesso comportamento

| # | Dove | Che cosa si cambia | Guadagno | Rischio | Prova |
|---|---|---|---|---|---|
| A1 | `plots/` (6 file) | Vecchia demo di WSJT-X con una seconda copia di QCustomPlot. Nessun CMake o script la nomina; il programma usa `qcustomplot-source/`. Si toglie la cartella | 36.543 righe, 1,4 MB di sorgenti. Exe e RAM uguali | Quasi nullo; possibile conflitto coi futuri aggiornamenti da WSJT-X | Build da zero |
| A2 | `widgets/displaytext.cpp:2964-3255` (`AudioAlerts`), 1752-1761, 2370-2381; `widgets/mainwindow.cpp:21920-21941`, 22447-22495 e i richiami a 5251 e 10553 | Codice dei suoni dopo un `return` fisso («avvisi sonori mai») e i suoi timer. `alert_Enabled()` risponde sempre `false` (`Configuration.cpp:2142`): cadono anche i rami `play_Wanted`/`play_DXcall` | ~370 righe | Basso. Non toccare chiavi `alert_*` salvate, caselle e cartella `sounds/` (serve alla scelta della voce) | `test_displaytext`, `test_configuration_radio` (caselle). Manca una prova sulle evidenze arancio/blu: scriverla prima |
| A3 | `Configuration.cpp:2741` e seguenti, `Configuration.hpp:157` e seguenti | 36 funzioni `BlacklistN()`, `WhitelistN()`, `PassN()` mai chiamate. `Territory1-4()` invece sono usate: restano | ~216 righe | Quasi nullo | Build; `test_keyword_filters` |
| A4 | `Configuration.cpp:10800` e seguenti, 5635, 5678, 6216, 8032, 3034, 3696, 4082 | Le stesse 36 caselle: slot tutti uguali, lettura e scrittura ripetute. Una tabella e un ciclo | ~210 righe per gli slot, ~100 per il resto (stima) | Medio-basso: stesse chiavi salvate, stesso ordine, stessi nomi nel .ui | `test_keyword_filters`, `test_nbm_unlimited_boxes`. Manca: salva e rileggi tutte e 36 le caselle |
| A5 | `widgets/mainwindow_nbmlayout.cpp:19477` | `nbmImportMshv()`: la chiama solo il gancio di prova `NBM_MSHV_DEMO` (riga 6142), che nessuna prova usa. Il menu apre la finestra nuova | 232 righe | Basso; `MshvSettings` resta | Prove dell'importatore |
| A6 | `widgets/mainwindow.cpp:4691-4742` | `nbmDualAdd` non è chiamata; `nbmDualFlush` è chiamata solo da lei. Via anche buffer, timer e il confronto a 4803, sempre vero | ~55 righe | Basso: tocca la scrittura delle righe MSK144 | Manca una prova dedicata: confrontare le righe MSK144 di uno stesso WAV |
| A7 | Elenco sotto | Funzioni senza chiamate | ~250 righe (stima, tolte A2 e A6) | Basso, un file alla volta | Build e tutte le prove |
| A8 | `Configuration.hpp:206, 298, 299, 303-305, 307, 308`; `widgets/mainwindow.h:996, 1003, 1005, 1018, 1051, 1055, 1619, 3919, 3924`; `TCITransceiver.hpp:138-140`; `qt_helpers.hpp:176-181` | Dichiarazioni senza corpo e segnali mai emessi | ~25 righe | Quasi nullo: se serve, non si compila | Build |
| A9 | `widgets/mainwindow.h` 1326, 1362, 1368, 1383, 1385, 1409, 1415, 1424, 3324, 3327, 3339, 3340, 3568, 3570, 3618, 3664, 3757, 3763; `plotter.h` 214, 319, 341; `widegraph.h:190` | Membri dichiarati e mai usati | ~22 righe | Quasi nullo | Build |
| A10 | `widgets/mainwindow.cpp:5027-5050` | Copia del calcolo di distanza e azimut di `calculateDistanceAndBearing` (22715). Si chiama la funzione; l'HOT, che è solo nella copia, resta dopo | ~20 righe | Basso | Manca: una riga MSK144 con locatore, testo uguale prima e dopo |
| A11 | `widgets/mainwindow.cpp:5085-5112` e 10441-10468 | Separatore di periodo scritto due volte quasi uguale: una funzione sola | ~25 righe | Medio: vanno tenute le piccole differenze | `test_displaytext` copre solo il pannello |
| A12 | `Audio/NbmRtlTcp.cpp:149` e `NbmSpyServer.cpp:288`; `Audio/NbmSdrKiwiAudio.cpp:58` e `NbmSdrKiwiIq.cpp:58` | Blocchi uguali di 27 e 14 righe in una funzione comune | ~35 righe | Basso-medio: servono server SDR per la prova vera | Prove senza rete da controllare |
| A13 | ~205 righe sparse, 133 in `mainwindow_nbmlayout.cpp` | Ganci di prova `NBM_*` che nessuna prova, script o CI nomina (81 su 222) | ~205 righe, CPU zero | Medio: qualcuno può servire a mano per le foto | Chiedere prima a IC8TEM |

**Elenco di A7.** `nbm_load_group` (`Configuration.cpp:12810`), `broadcast_to_cloudlog` (1965), `transceiver_rx_gain_restore` (2538), `validate_otp_seed` (2669); `CountryNames::abbreviate`; `DecodedText::CQersCall`; `display_html_url`; `MessageClient::server_address`; `get_conf` (`HamlibTransceiver.cpp:455`); `mysleep1`, `mysleep6` (`TCITransceiver.cpp:2288, 2312`); `entities_worked`, `grids_worked`; `LogBook::match_group`; `bandGroupName`; `filtered_bands`; `about_message`, `about_Qt_message`; `fskEngineN`, `mapColour` (`NbmPingDisplay.cpp`); `writeParseCopy`; `setBandSource`; `holderAgeTicks`; `setChannel`, `setToken` (`NbmUpdater.cpp`); `flushNow` (`NbmG7.cpp:1570`); `selectOnDxEcho`; `getSmooth`; `XfromTime`, `TimefromX`; `msgAvgDecode2`; `foxQueueTopCallCommand`; `tx_sum`, `tx_print`; `getMmttyIf`.

**Totale: ~1.700 righe di codice nostro, più le 36.543 di `plots/`.** Exe e RAM cambiano pochissimo: il guadagno è nella manutenzione.

## 887 – Meno CPU, GPU e RAM

| # | Dove | Che cosa si cambia | Guadagno | Rischio | Prova |
|---|---|---|---|---|---|
| B1 | `WSJTXLogging.cpp:217` (`auto_flush = true`) | Registro dettagliato a gruppi ogni 2 s, errori e avvisi subito. **Già deciso da IC8TEM** (domanda 16/16) | Da ~125 scritture per periodo FT8 (studio 487) a 7-8. Tempo non misurato: conta sui dischi lenti | Medio-basso: in un arresto improvviso si perdono fino a 2 s. Svuotare anche all'uscita e prima di copiare il registro | Manca: un errore è subito nel file, una riga normale entro 2 s, niente perso alla chiusura |
| B2 | `widgets/displaytext.cpp:2887-2913` | A ogni evidenza si risale il periodo riga per riga dal fondo. Ricordare il primo blocco del periodo | Il costo oggi cresce col quadrato delle righe del periodo. Non misurato; pesa solo con molte righe ed evidenze accese | Medio-basso: il blocco va scordato con taglio delle righe, pulizia e cambio di data | `test_displaytext`, da ampliare con taglio e pulizia a metà periodo |
| B3 | `widgets/mainwindow.cpp:5241-5243` e 22423-22425 | Il DX si rievidenzia a 0,5, 1 e 2,5 s **per ogni riga** che lo contiene. Una sola serie in attesa per pannello e nominativo | Con N righe del DX da 3N ripassate a poche. Non misurato; piccolo se il DX ha una riga sola | Basso, ma l'ultima ripassata deve venire dopo l'ultima riga: serve contro i colori di JTAlert | Manca: due righe del DX a 1 s, colore ancora giusto dopo un'evidenza esterna |
| B4 | `mshv/HvDecoderMs/decoderms.h:1508-1509` | Due vettori del filtro ZAP: nessuno chiama `SetZap` né `SetZapData`, quindi il filtro è sempre spento. Allocarli solo se servono | **4,3 MB prenotati per motore MSHV** (contati: 372.000 × 12 byte). Guadagno in memoria impegnata; la RAM vera forse non cambia, perché quelle pagine non risultano toccate | Basso, ma è codice di terzi | Decodifiche identiche sui WAV dei modi MS; misurare la memoria impegnata |
| B5 | `widgets/mainwindow.cpp:22449` | Un timer da 100 ms per ogni riga decodificata, che non fa niente | Pochi µs a riga (stima). Arriva gratis con A2 | Nullo | Come A2 |
| B6 | `widgets/mainwindow_nbmlayout.cpp:6772-6782` e 10586-10593 | Due timer da 500 ms continuano a finestra ridotta a icona. Fermare solo la parte grafica | Decimi di ms al secondo (studio 462). Piccolo | Medio: `nbmReconnectTick` deve restare, e le funzioni in `jtdxSyncs` vanno lette una per una | Manca: riduci, cambia modo e banda, ripristina, tutto aggiornato |
| B7 | Indice CALL3, `widgets/NbmG7.hpp:33` | Da 16 a 12 byte per voce. Già individuato dalla 834 | ~5 MB fissi (1,3 M voci × 4 byte) | Medio: ricerca, pesi e salvataggio usano la stessa struttura | Stesse risposte su tutto il file prima e dopo; tempo di ricerca non peggiore |
| B8 | Voci del log lavorato (`logbook/WorkedBefore.cpp`) | Voci più piccole. Già individuato dalla 834 | 2-3 MB con 50.000 QSO; quasi niente coi log piccoli | Medio | Prove in `tests/unit/logbook` |
| B9 | Scala della cascata in JT4 e Q65-D/E | Non ridisegnarla a ogni riga. Già individuato dalla 834 | Non misurato; solo in quei modi | Basso-medio | Manca: confronto dei pixel |

**GPU:** nessuna proposta nuova che regga. Quelle possibili sono già state scartate.

## Esito del 31/12 (ramo `claude/v886-ottimizza-1424fd`, per la 1.19)

Un commit per passo, ma build completa e prove sono state fatte **sull'insieme**, non dopo ogni commit. PC carico durante le misure: i tempi sono indicativi.

| Punto | Esito | Commit |
|---|---|---|
| A1 | Fatto: via `plots/`, 36.543 righe. Unica menzione trovata: una riga di `.gitattributes`, tolta | `66f9b53ad` |
| Prova evidenze | Scritta prima di A2 e superata sul codice di partenza: colori, distanze, separatori | `2713f296f` |
| A2, B5 | Fatto, -469 righe | `65eb5e4af` |
| A3, A8, A9 | Fatto, -294 righe | `e406d1849` |
| A7 | Fatto, -327 righe e poi due funzioni in `NbmPingDisplay`. **Resta `setBandSource`**: con lei è ferma tutta la fascia delle bande di `NbmStrips.cpp`, lavoro a parte | `f73a4f120`, `b69f31d66` |
| A5 | Fatto, -238 righe | `4cb3e27a5` |
| A6 | Fatto, -63 righe | `d09c4b48f` |
| A10 | Fatto, -17 righe | `c0caf22d9` |
| A11 | Fatto, -33 righe | `80fe5d858` |
| A4 | Fatto, -454 righe. Prima la prova «salva e rileggi le 36 caselle» | `fda652589`, `c021b5008`, `322a671a7` |
| A12 | Non fatto: conveniva solo mettendo già mano a quei file, e la prova vera chiede server SDR | |
| A13 | Fatto dopo la risposta di IC8TEM («Togli quelli inutili»): via 38 ganci, -530 righe circa. Elenco sotto | voce 886, A13 |
| B1 (885) | Fatto. In ~15 s da 125 a 9 scritture, stesse righe e stessi byte; mediana per riga da ~50-55 a ~29-34 µs. Restano le pause isolate del disco. In un arresto improvviso si possono perdere gli ultimi 2 s, anche nel rapporto del crash. Mac e Linux non provati | `f00fb115f` |
| B2 | Fatto. Ultima evidenza a 40 righe da ~0,75 a ~0,48 ms, a 100 righe da ~1,23 a ~0,71 ms. **Guadagno piccolo**; con nominativi ripetuti circa il 20%. Che su un PC lento si superi 1 ms a riga è una stima | `5b73f1de0` |
| B3 | Non serve: dalla voce 502 `highlight_DXcall()` e `highlight_DXgrid()` rispondono sempre `false`, quindi quel codice non gira mai. Si potrebbe togliere | |
| B4 | Fatto. Memoria impegnata -4,25 MB per motore MSHV, **RAM usata invariata**. Decodifiche identiche su 34 WAV, 8 modi | `85535a282` |
| B7 | Fatto. Indice CALL3 da ~20,5 a ~16 MB. Stesse risposte sulle 1.324.019 righe del file di serie, anche dopo 4.300 correzioni; ricerca ~0,13-0,2 µs come prima | `1993b4855` |
| B6 | Non fatto: lo studio 462 aveva misurato meno dello 0,1% di un core | |
| B8 | Non fatto e non misurato: 2-3 MB stimati solo con 50.000 QSO, rischio medio | |
| B9 | Non fatto e non misurato: solo JT4 e Q65-D/E, manca la prova sui pixel | |

**Elenco di A13 (1/1).** Tolti, tutti col prefisso `NBM_`: B8ADD_PLAUS, CANDTHIN, CLUSTER_DEMO, CLUSTER_GRAB, CQ_MENU_DEMO, EMEDT_DEMO, FSK441_DEMO_MODE, FT8LIGHT_GRAB, GRAB_ABOUT, GRAB_ASTRO, GRAB_DRAG, GRID_DEMO, KST_GRAB, LATE_SELFTEST_AGAIN_MS, LOGWIN_GRAB, LOGWIN_TIP, MA_DEMO, MSHVPAR_STOP_S, MS_MACROS_GRAB, NEWS_GRAB, P7_DEMO, PILEUP_DEMO, PING_AUTO, PING_MODE, POTA_DEMO, POTA_GRAB, PREFILL_DEMO, Q65PRESET_DEMO, RES_DEMO, SDR_NBSMART, SETTINGS_DEBUG, TCI_IQ_FAST, TEST_GPU_LEAK, TEST_OTHER_ADIF, TXLIMIT_DEMO, UI_RAW, V445_DEMO, WSPR_DEMO. Le note vecchie che li citano valgono come storia.

Restano, anche se nessuna prova li usa: quelli degli script di foto e delle sessioni (ACTION_GRAB, GRAB_SDR con SDR_DEMO, AS_DEMO, APHISTORY, TEST_GPU, B8ADD, B8ADD_SRC, RC9), quelli in `lib/ft8*` dove lavora la 889 (FT8SDC, APCHK) e gli interruttori di misura dei decoder (Q65_MERGE, Q65_FADE, Q65_RAW, BENCH_NTOL, BENCH_RX, MSK_SINGLE).

**Prove:** build completa coi plugin senza errori. ctest completa offscreen, 1344 prove: 5 rosse e 21 saltate (le stesse 21 della partenza). Quattro rosse cercano `cty.dat` e falliscono solo per i percorsi della cartella di build, come alla partenza: lanciate dalla cartella dei sorgenti passano. La quinta era la prova nuova delle 36 caselle, sbagliata lei: si aspettava che Annulla rimettesse il testo, cosa che non faceva nemmeno il codice di prima. Corretta (`322a671a7`), passa sul codice vecchio e sul nuovo. Niente provato a video, in aria o su un PC lento.

**Memoria dei motori MSHV: fatta il 31/12 come voce 925.** Qui c'era scritto che ogni motore (`DecoderMs`) impegna circa 390 MB: **cifra sbagliata**, la misura creava anche i sotto-decoder che NBMODES non crea mai. Le cifre vere, sul PC di sviluppo:

| Memoria impegnata (MB) | Motore nuovo, prima | dopo | Dopo le decodifiche, prima | dopo |
|---|---|---|---|---|
| MSK144, MSKMS | 45,4 | 0,9 | 72,5 | 18,8 |
| JTMS, FSK441, FSK315, JT6M | 21,4 | 1,0 | 47-81 | 5-8 |
| ISCAT-A, ISCAT-B | 21,4 | 1,0 | 81-87 | 15-32 |
| FT8 | 42,3 | 10,5 | 109,9 | 31,1 |
| FT4 | 26,4 | 1,8 | 84,2 | 6,4 |
| FT2 | 27,6 | 3,0 | 61,3 | 4,1 |
| NBMODES intero, FT8 con la fase tardiva | | | 235 | 157 |
| NBMODES intero, FSK441 | | | 223 | 152 |

«Dopo le decodifiche» comprende i buffer delle FFT, comuni a tutti i motori del processo. La RAM usata cala di meno: MSK144 da 38 a 21 MB dopo le decodifiche, FT8 da 34 a 30, il programma intero di 1-4 MB.

Cosa è cambiato: il periodo da decodificare è lungo quanto il modo in uso, non sempre 130 s; le tabelle MSK144 sono lunghe quanto la FFT; i vettori del decoder FT8 «variante» e della decodifica in tre tempi, che NBMODES non accende, nascono solo se servono; dei buffer delle FFT si impegna solo la parte usata (solo Windows: Linux e Mac lo fanno già).

Decodifiche identiche in 37 giri, 5.496 righe: tutti i modi, periodi da 15 e 30 s, cambi di modo sullo stesso motore, due motori insieme, tre tempi, decoder variante, equalizzazione MSK144. In JT65 e Q65, che NBMODES non fa con MSHV, i WAV non danno righe né prima né dopo. Un giro con una pagina vietata in fondo al periodo non trova letture oltre la fine. Tempi uguali entro la variazione da un giro all'altro (mediana di 5 giri alternati, da -4% a +2%).

## Controllate e scartate

- **Togliere i modi MSHV mai richiesti** (SuperFox, Q65, JT65, PI4: ~18.000 righe). I loro file oggetto pesano in tutto circa 0,66 MB (misurato) su un exe da 115 MB, e i decoder non vengono creati. Codice di terzi intrecciato in circa 60 punti: rischio alto, guadagno minimo.
- **Sorgenti di WSJT-X mai compilati** (~15.000 righe, `lib/`, `qmap/`, `map65/`): exe e RAM uguali, conflitti a ogni aggiornamento da WSJT-X. Solo se IC8TEM accetta di allontanarsi dall'originale.
- **`sounds/`** (3,7 MB): la usano ancora la scelta della voce e il suono di prova.
- **`MMTTYIF`:** è creato da `mainwindow_jtty.cpp:1838`. Resta; è morta solo `getMmttyIf`.
- **Slot «Delete all wav» e «Download EME»:** sembrano senza chiamate, ma sono collegati per nome.
- **Resti di Decodium:** idee 230-237 vive, ringraziamenti e una colonna CSV per compatibilità. Niente da togliere.
- **`OmniRig.*`:** generato, non si tocca a mano.
- **`guiUpdate`** (10 volte al secondo): lette le prime 230 righe, nessun lavoro pesante ripetuto. Il resto non è stato letto.
- **Letture delle impostazioni per ogni riga** (`mainwindow_nbmlayout.cpp:22172`, `mainwindow.cpp` ~10566) e regex a `mainwindow.cpp:5262`: pochi µs, non vale il rischio.
- **Memoria statica Fortran:** 20,9 MB nel programma e 41,2 MB nel decoder (misurati nei file exe). È memoria prenotata, non per forza RAM usata. Già ridimensionata nello studio del 12/12; non ho verificato che cosa resta da fare.
- **Già bocciate, non riproposte:** `-ffast-math`, `-march=native`, GPU per LDPC, più thread su 2 core, `FFTW_ESTIMATE`, OpenGL per la finestra, processo beta8 residente, spegnere MSHV.
- **Da decidere a parte da IC8TEM:** motore MSHV in un programma separato (836); decodifica automatica dei ping MSK144, che cambierebbe le decodifiche.

## Ordine consigliato, un commit per passo

1. **A1**, da solo.
2. Prova sulle evidenze arancio/blu, poi **A2** (porta con sé B5).
3. **A3, A8, A9**: li controlla il compilatore.
4. **A7**, un file alla volta, poi **A5** e **A6**.
5. **B1**, già deciso, con le sue prove.
6. Misura di `highlight_callsign` con 40-60 righe a periodo, poi **B2** e **B3**. Se sotto 1 ms a riga su un PC lento, si lasciano stare.
7. **B4**, misurando la memoria impegnata prima e dopo.
8. Prova «salva e rileggi 36 caselle», poi **A4**.
9. **A10, A11, A12**, solo se si mette già mano a quei file.
10. **B7, B8, B9, B6**: guadagno piccolo, per ultimi e misurati. **A13** fatta l'1/1.

Dopo ogni passo: build completa, plugin compresi, e tutte le prove. Per B4 anche lo stesso gruppo di WAV, con decodifiche identiche.

## Dove potrei sbagliare

- Le ricerche sono sul testo: un nome composto a pezzi durante l'esecuzione può sfuggire.
- B2 e B3 possono valere molto poco: prima si misura, poi si decide.
- In B4 il guadagno può vedersi solo nella memoria impegnata e non nella RAM usata.
