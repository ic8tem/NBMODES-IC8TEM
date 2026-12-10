# Voce 97 — RX in un solo periodo (MSK144 e FSK441)

Richiesta di IC8TEM (9/12 sera): senza TX, poter escludere la ricezione in uno dei due periodi
(zone affollate, stazioni forti non desiderate).

Commit `fe595192f` sul ramo `v97-rx-un-periodo`, worktree `src-v97`, compilazione `wsjtx-build-v97` (script `build-v97.sh`, -j2). Niente push.

## Come è fatta
- Decisione pura in `widgets/NbmRxPeriod.hpp` (`nbm::rxperiod::shouldDecode`), prova `test_nbm_rx_period`.
  - Altri modi, «entrambi», clic manuale o Abilita TX acceso: si decodifica sempre.
  - Altrimenti solo il periodo scelto. Primo periodo = indice pari dall'inizio del giorno UTC (00-30 s a 30 s).
- Collegamenti in `widgets/mainwindow_rxperiod.cpp` (file nuovo, in `CMake/Sources.cmake`):
  - `nbmRxPeriodOk` scrive nel registro «RX periodo escluso (…): periodo hhmmss saltato, <punto>», una volta per periodo e punto.
  - Impostazione `NBM/RxPeriod/MSK144` e `NBM/RxPeriod/FSK441` (0 entrambi, 1 solo 1°, 2 solo 2°).
- Punti bloccati nel periodo escluso:
  - `fastSink` (mainwindow.cpp): `bmskRt` falso, mskrtd non gira (lo spettro sì).
  - `nbmPingPick` (mainwindow_nbmlayout.cpp): niente decodifica automatica dei ping; il clic passa.
  - `periodCompleted`: MSHV non decodifica il periodo (FSK441 e doppia passata MSK144).
  - `nbmFastDecodeLine`: rete di sicurezza, scarta le righe del periodo (non il secondo canale SDR).
- Clic manuale: `PingDisplay::manualPicking()` (vero in `select` e `selectPrevious`, cioè spettrogramma, periodo
  precedente ed elenco). Il clic «apre» quel periodo anche per le righe che arrivano dopo (`m_nbmRxManualUtc`).
- Display MS: `PingDisplay::rxExcluded` vela di grigio il periodo con «RX escluso / clic per decodificare lo stesso».
- Controllo: combo `nbmRxPeriod` accanto a «TX 1st/odd» nella barra compatta/MSHV e nella riga di «Tx pari/1°»
  della vista normale; visibile solo in MSK144/FSK441; ambra quando è attivo. Un timer da 1 s lo sincronizza.
- La fase tardiva è solo FT8/FT4: non riguarda questa voce.

## Prove
- Gancio solo `--test-mode`: `NBM_TEST_RXPERIOD=0|1|2` mette MSK144, F Tol 500, T/R 30 s e la scelta.
  Con `NBM_TEST_WAVSTART` decodifica i WAV della cartella dopo quello indicato.
- WAV di prova in `NBMODES-build/v97-prove/wav`: copie di `samples/MSK144/181211_120500.wav` (15 s) chiamate
  120430, 120500 (1° periodo) e 120530 (2° periodo).
- Trappola: i campioni MSK144 durano 15 s; con T/R 15 s 120500 e 120530 sono tutti e due «1°». Per questo il gancio mette T/R 30.

## Da fare / da provare in aria
- In aria con IC8TEM: zona affollata, scelta «solo 2°» e TX spento; poi Abilita TX acceso con la sequenza.
- Manuale HTML/PDF da rigenerare (manca pandoc): è aggiornato solo `manual/manuale-it.md` e `manuale-en.md`.

## Esito prove (9/12 sera)
- test_nbm_rx_period 22/22. Attenzione: la prova si lancia con `-o <file>,txt`, a schermo non scrive niente.
- --test-mode «solo 2°»: 120500 saltato in mskrtd, ping automatici e fine periodo MSHV; 120530 decodificato (K1JT WA4CQG).
  «Solo 1°»: lo stesso 120500 decodificato.
- Trappola: in MSK144 «Decodifica i file rimanenti» si ferma dopo il primo file; un file per avvio.
- Non provato senza mani: il clic manuale su un periodo escluso, Abilita TX acceso.
- Foto: `NBMODES-build/v97-shots/mshv-msk144-solo2.png` e `normal-msk144-solo2.png`.
- Nella vista MSHV il controllo compare due volte (barra in alto e riga dei parametri): sono sincronizzati.
