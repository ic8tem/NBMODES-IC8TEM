# Voce 461: rischi di errori di compilazione (primo giro, 17/12)

IC8TEM, 17/12: «apri una sessione per valutare possibili errori di compilazione». Controllo su **rel1100 = 3c0c49cfd**
(255 commit dopo v1.10.0). Il secondo giro si fa quando la fila del layout è quasi finita, sulla rel1100 di quel momento,
prima della compilazione finale. Gli script stanno nella cartella delle note delle sessioni, in `v461-script/`.

## In breve

- **La build a 64 bit non rischia errori**: compila con `-Werror -Wall -Wextra -O3`, quindi ogni avviso C++ sarebbe già un
  errore. La passata con avvisi in più (sotto) non trova difetti veri nel codice nuovo.
- **Le patch e i rami in fila si applicano tutti** su rel1100 di oggi, anche uno sopra l'altro. Lo stato «tutto unito»
  compila senza errori né avvisi. Conflitti solo **fuori** da `mainwindow_nbmlayout.cpp`, nel ramo della 441.
- **Test**: un test Fortran non compilava più (corretto). Gli altri «rotti» passano da soli: erano l'antivirus e il carico.
- **PC vecchi**: nessuna API di Windows 8 o successive, né nel codice nuovo né fra le importazioni degli eseguibili.
- **32 bit**: nel codice nuovo nessun rischio. Due difetti veri solo a 32 bit stanno in `Audio/NbmSdr*` (della sessione
  SDR): solo segnalati.

## 1. Avvisi del compilatore

Come ho controllato:

- C++: gli 80 `.cpp` dell'applicazione cambiati dopo v1.10.0, compilati con i flag veri di `wsjtx-build-1100` più
  `-Wfloat-conversion -Wshadow=compatible-local -Wduplicated-cond -Wduplicated-branches -Wlogical-op -Wnull-dereference
  -Wcast-align -Wformat=2`, senza `-Werror`.
- Fortran: tutta la libreria compilata nel banco `wsjtx-tests` con i flag veri (`-Wall -Wno-conversion`).
- Ogni avviso è classificato con `git blame v1.10.0..rel1100`: **nuovo** se la riga è cambiata dopo v1.10.0, **vecchio**
  se viene da WSJT-X o dalle versioni precedenti.

| Gravità | Dove | Avviso | Giudizio |
|---|---|---|---|
| nessuna | 80 file C++ con `-Wall -Wextra` | — | zero avvisi: la build li tratterebbe come errori |
| bassa, nuovo | `lib/nbm_plaus.f90:248` | troncamento 64→16 caratteri | un token oltre 16 caratteri si taglia: prefissi e nominativi non ci arrivano |
| bassa, nuovo | `lib/ft8var/ft8var_rc9.f90:74` | argomento `dd` non usato | interfaccia voluta (commento in riga 77) |
| nessuna, nuovo | `Audio/NbmKiwiIq.cpp:336`, `widgets/NbmStrips.cpp:524/540`, `mainwindow_nbmlayout.cpp:8235/9807` | `-Wnull-dereference` | falsi allarmi: `empty()` controllato prima; `oneLayout_` nasce con `oneStrip_` |
| nessuna, nuovo | `mainwindow_nbmlayout.cpp:8233/17716` | `-Wshadow` | parametri di lambda con lo stesso nome di una variabile esterna: innocuo |
| vecchi | 87 `-Wfloat-conversion`, 48 `-Wnull-dereference`, 20 `-Wshadow` nelle righe vecchie dei file cambiati | — | codice di WSJT-X, non toccare |
| vecchi | Fortran: `subtract65.f90:98-100`, `fst4_decode.f90:476/1248` (stesso argomento IN e OUT), `ft8bvar.f90:3141` (divisione intera), `decode_rs.c:189` (memcpy), stub `jt9_*_stub.f90` | — | già in v1.10.0, mai dato problemi |

Header nuovi `widgets/Nbm*.hpp` e gli altri header cambiati: tutte le funzioni libere sono `inline`, `constexpr` o
template, e le variabili di namespace sono `constexpr`. Nessun rischio di «multiple definition», nemmeno nei test.

## 2. Test rotti nella suite completa (segnalati dalla 412)

Banco `wsjtx-tests`, configurato **dal worktree della 461** (`build-tests.sh configure` con `NBM_SRC`), a `-j3` nel turno.
Ogni test lanciato da solo, due volte.

| Test | Esito | Causa | Correzione |
|---|---|---|---|
| `test_packjt77sdvar_invariants` | non compilava | la voce 439 (16/12) ha aggiunto `nthr` a `tonesdvar` e ha reso per-thread `csyncsd_valid`, `csyncsdcq_valid`, `idtone76_valid`, `msgsd76`; il test era fermo alla base | **corretto**: thread 1 |
| ″ (dopo la correzione) | falliva | dal 15/12 (efd311439, call composti senza DX call) `<PJ4/K1ABC> W9XYZ -01` dà modelli **validi**: è voluto | **corretto**: il caso «fallito» usa un nominativo di 16 caratteri, più il caso `<...> W9XYZ -01` (hash non risolto, come arriva dal decoder); nuovo caso che verifica il modello composto (sincronismo, prima riga valida, testo `<PJ4/K1ABC> W9XYZ +09`). Revisione avversaria fatta. **Passa** in due giri |
| `test_configuration_dialog_layout` (+ `_fusion`, `_scaled`) | **passa** 3/3 in due giri | non riprodotto su rel1100: era sul ramo della 412 col carico della suite | nessuna; se ricompare, lanciarlo con `-o file,txt`, che scrive «serve N, c'è M» |
| `test_echocallsim_usage`, `test_echosim_usage`, `test_fst4sim_usage` | timeout al 1° giro, **passano** al 2° (0,2 s) | l'antivirus esamina l'eseguibile nuovo (~10 s) e il limite è 10 s | nessuna |
| `test_nbm_decoder_bench` | **passa** (0,3 s) | nella suite: 31 s = 3 × ~10 s di attesa, è il carico/antivirus | nessuna |
| `prepare_render_ft8ap_wavs` e 8 `test_streaming_render_*` | **passano** 14/14 in due giri | come sopra: 12 s al 1° giro, 1 s al 2° | nessuna |

Nel registro della 412 molti test durano multipli esatti di ~10,4 s (10,5 / 20,8 / 31 s): è l'avvio degli eseguibili
nuovi sotto l'antivirus, sommato a 1048 test in parallelo. Consiglio per la suite completa: rilanciare solo i falliti
(`ctest --rerun-failed`) oppure `ctest --repeat after-timeout:2`.

**Suite completa** (17/12, rel1100 d7635423d + correzioni SDR, `ctest -j3 --repeat after-timeout:2`, 65 minuti):
1052 su 1054 passano. Restano in timeout, anche al secondo tentativo, `test_configuration_radio` (102 s) e
`test_hrd_transceiver` (103 e 105 s), con un limite di 90 s. Lanciati da soli passano due volte su due, in 64-67 s e 36 s.
Erano in timeout anche nel registro della 412: sono lenti sotto carico, non rotti. Da decidere se alzare il limite
a 180 s o lanciarli a parte (`RUN_SERIAL`).

## 3. PC vecchi e 32 bit

- **Windows 8+**: nel diff dopo v1.10.0 nessuna di `GetSystemTimePreciseAsFileTime`, `SetThreadDescription`,
  `CreateFile2`, `WaitOnAddress`, `GetDpiFor*`, `SetProcessDpiAwarenessContext`, `Windows.Networking`, `Wcm*`, `D3D11`,
  `_WIN32_WINNT` ≥ 0x0602. Le importazioni di `nbmodes.exe`, `nbmodes-decoder.exe` e `nbmodes-wsprd.exe` (build delle 06:16)
  non contengono funzioni Win8+. Il pin di winpthreads è attivo («già compatibile con Windows 7»).
- **32 bit** (MXE, `NBM_WERROR=OFF`, non compilabile qui: manca la toolchain i686). Lettura di tutto il codice nuovo:
  - min/max con tipi misti: sempre `qint64` esplicito o tipi uguali;
  - nessun `long` nel codice nuovo; frequenze e tempi sempre in `qint64` o `double`;
  - protocolli SpyServer e Kiwi letti byte per byte, senza struct;
  - nessuna funzione C++20 o di gcc recente.
- **Difetti a 32 bit in `Audio/NbmSdr*`**, corretti su richiesta della generale (secondo commit della 461); a 64 bit
  il comportamento non cambia:
  - `Audio/NbmSdrExtIo.cpp`: rifiutava le DLL ExtIO con macchina `0x14c` (32 bit) anche nella build a 32 bit, dove sono
    le uniche caricabili. Ora il controllo sta in `Audio/NbmPeMachine.hpp` e si rifiuta solo la DLL di architettura
    diversa dall'eseguibile (messaggi per «DLL a 64 bit in NBMODES a 32 bit» e «altro processore», tradotti).
    Test nuovo `test_nbm_pe_machine` (intestazioni finte, offset ai limiti, l'eseguibile del test stesso).
  - `Audio/NbmSdrIcomD3xx.cpp`: i puntatori alle funzioni di FTD3XX erano cdecl. Verificato sulla `FTD3XX.dll` a 32 bit
    (quella di N1MM): tutte le funzioni usate finiscono con `ret 4/8/0xc/0x18`, cioè sono `__stdcall`, come nel D2XX
    (`ftd2xx.h`: `WINAPI`). Ora `__stdcall` su Windows (macro `NBM_D3XX_CALL`), niente altrove.
  - La callback di ExtIO era `__stdcall`, ma la DLL la chiama **cdecl**: nella `ExtIO_SDRplay_RSP1A.dll` a 32 bit dopo
    ogni `call` alla callback c'è `add esp,0x10`. A 32 bit i 16 byte si toglievano due volte (stack rotto a ogni blocco
    I/Q). Ora è cdecl. Le funzioni esportate (InitHW `ret 0xc`, StartHW `ret 4`, SetCallback `ret 4`) restano
    `__stdcall`, come già scritto.
  - La build a 32 bit qui non si compila (nessuna toolchain i686): la verifica la fa il workflow `nbmodes-win32.yml`.

## 4. Patch e rami in fila su `widgets/mainwindow_nbmlayout.cpp`

Provati in un worktree a parte (`git apply`, `git merge-tree`), mai su rel1100.

| Cosa | Si applica su rel1100 di oggi? | Conflitti previsti | Note |
|---|---|---|---|
| `v452-nbmlayout.patch` (4 pezzi) | sì, pulita (spostamento di 2-100 righe) | nessuno | usa `NbmStatoSpie.hpp`, già in rel1100 |
| `v454-nbmlayout.patch` (2 pezzi) | sì, pulita (+100 righe) | nessuno | toglie token e canali dalla finestra dell'aggiornatore |
| `v456-nbmlayout.patch` (7 pezzi) | sì, pulita | nessuno | **richiede prima il ramo `claude/v456-jtdx-15pollici-e28c0a`** (3 commit, porta `NbmJtdxFit.hpp`): da sola non compila |
| ramo `claude/v456-jtdx-15pollici-e28c0a` | sì, avanti veloce | nessuno | 24 file, nessuno in `mainwindow_nbmlayout.cpp` |
| ramo `claude/v441-evidenzia` (6 commit, «NON UNIRE prima del via») | `mainwindow_nbmlayout.cpp` si unisce da solo | 4 conflitti fuori dal layout: `mainwindow_nbmmenus.cpp`, `tests/unit/common/CMakeLists.txt`, `translations/wsjtx_it.ts`, `docs/REQUISITI-IC8TEM.md` | vedi sotto |
| ramo `claude/v441-evidenzia-prep` | — | conflitto in `widgets/displaytext.cpp` | superato da `v441-evidenzia`: non unire |
| voce 440 | nessun ramo e nessun commit trovati | — | non ancora fatta |
| `claude/v415-416-tester-085623`, `claude/v402-menu-fox-hound-a76887`, `v445-comandi-viste` | già tutti dentro rel1100 | — | niente da unire |

Tutto insieme (456 + 441 + patch 452, 454 e 456, in quest'ordine): le tre patch si applicano pulite anche sopra 441 e 456.
`mainwindow_nbmlayout.cpp`, `mainwindow_nbmmenus.cpp`, `mainwindow_superfox.cpp`, `displaytext.cpp` e
`mainwindow_settings.cpp` compilano con `-Werror -Wall -Wextra -O3`, senza errori né avvisi.

Come risolvere i conflitti della 441:

- `mainwindow_nbmmenus.cpp`: la voce 410 ha spostato Filtri e «lavorato per gruppo» da Strumenti al gruppo di Decodifica
  (`decRows`, riga 376). Tenere la riga di Strumenti di rel1100 e mettere `act ("nbmActHighlight")` dopo
  `act ("nbmActFilters")` in `decRows`.
- `tests/unit/common/CMakeLists.txt`, `wsjtx_it.ts`, `REQUISITI-IC8TEM.md`: aggiunte da tenere entrambe.
- **Conflitto nascosto**: la voce nuova `nbmActHighlight` non ha il fumetto della 412. Va aggiunta in
  `widgets/NbmMenuTipTexts.cpp`, con la traduzione.

Nei worktree di altre sessioni ci sono modifiche non committate a `mainwindow_nbmlayout.cpp`: `v406-mshv-griglia`,
`v407-griglia-viste`, `src-v370`, `src-fix1100b`. Il worktree del ramo 441 (`v419-ricerca-call3`) ha molti file in stage.
Se qualcuno di questi lavori deve entrare, va trasformato in patch o commit e riprovato nel secondo giro.

## 5. Controllo approfondito delle voci 407 e 465 (17/12 pomeriggio, chiesto da IC8TEM)

La 407 è tutta in rel1100 (578096165, 4b9cca670) e il suo ramo non ha altro. La 465 è in rel1100 (6964db70a,
495deb092) e nel suo worktree c'è altro lavoro **non committato**, controllato in sola lettura.

- **Compilazione**: tutti i file toccati e quelli che includono gli header cambiati compilano con i flag veri
  (`-Werror -O3`), sia su rel1100 (10 file) sia col lavoro non committato della 465 (8 file). Con gli avvisi in più:
  nelle righe di 407 e 465 solo i due `-Wnull-dereference` di `NbmStrips.cpp` già noti, falsi positivi.
- **32 bit, Linux, macOS, Windows 7** (revisione in sola lettura): niente che non compili. API di Qt 5.15, niente
  C++20, header nuovi tutti inline, conteggi `int` negli `arg()`.
- **Import da JTDX su file veri**: 12 `JTDX*.ini` veri (installazione principale e copie `--rig-name`), copiati e
  numerati, letti con lo stesso codice dell'app (`filterRaw` → `jtdxFull::convert`, `jtdxNotify::payload`). Nessun
  arresto. Per file: da 107 a 175 impostazioni importate e da 88 a 99 voci delle Notifiche, con le due serie di colori.
  Le 5 chiavi con tipi propri di WSJT-X (`Type2MsgGen`, `stations`, `UserPalette`, `TXAudioSource`, `DataMode`)
  nell'app si leggono: i nomi dei tipi sono quelli che scrive NBMODES stesso.
- **Import da MSHV su file veri**: 3 cartelle `settings` vere, copiate. Da 25 a 28 impostazioni importate, nessun
  arresto. La frequenza TX presa due volte (`vd_rx_tx_freq` e `static_tx_parms`) è voluta: con «Tx fissa» vale quella.
  I colori di MSHV (`default_txt_mark_color`, `default_palette`, `new_dec_clr_msg_list`) **non si importano**: finiscono
  fra le chiavi senza equivalente.

Difetti trovati (nessuno impedisce di compilare):

| Dove | Difetto | Effetto | Gravità |
|---|---|---|---|
| `NbmJtdxFullImport.hpp:141-142` (voce 122, in rel1100) | `NFT8Passes` e `NFT8Cycles` vanno tutte e due in `Common/NFT8Cycles`; nei 12 file veri ci sono sempre tutte e due, con valori diversi (3/1, 8/3, 3/5) | vince l'ultima della tabella, `NFT8Cycles`, anche nei file della 2.2.160; valori 5 e 8 scartati come fuori intervallo | comportamento da chiarire: quale delle due è quella viva nella 2.2.160 |
| `NbmCtyPrefix.hpp`, `find` (465 non committata) | `parse` toglie l'asterisco dei prefissi WAE del cty.dat, `find` no | il filtro paesi di JTDX perde `*IT9` (Sicilia) e `*TA1` (Turchia europea): 3 voci in 2 file veri | da correggere: `prefix.remove ('*')` in `find` |
| `NbmJtdxFullImport.hpp:536-547` (465 non committata) | `else if (!filterOn)` vale anche per il filtro nominativi quando «Nascondi ignorati» è già acceso | accende i Filtri o dà l'avviso «Filtri spenti» senza motivo | minore: `else if (!calls && !filterOn)` |
| `NbmCtyPrefix.hpp`, `NbmJtdxLineOptions.hpp` (465) | file nuovi non tracciati | se il commit li dimentica, non compilano `NbmJtdxFullImport.hpp`, `displaytext.cpp`, `mainwindow.cpp` e due test | da ricordare nel commit |
| `mainwindow_nbmlayout.cpp:3187` (407) | `static_cast<QBoxLayout *>` non serve (`addLayout` vuole un `QLayout *`) | nessuno oggi; sbagliato se il .ui cambiasse tipo | minore |
| `displaytext.cpp`, `nbmRemoveLastBlocks` (465 non committata) | se le righe TX sostituite sono le sole del pannello resta un blocco vuoto in cima | una riga bianca | estetico |
| traduzioni (465) | i testi nuovi non hanno il tedesco | in tedesco esce l'inglese | minore |

## 6. Secondo giro (17/12 sera, prima della compilazione finale)

Su rel1100 **7ec47d987**, poi unita al ramo man mano che cresceva: 9e2c06bd4 (481 e ringraziamenti) e 1010dd453 (460).
Tutto compilato da capo nel banco `wsjtx-tests` (programma e test, `-Werror -Wall -Wextra -O3`, Fortran `-Wall`).

- **Avvisi ed errori di compilazione**: nessuno, né C++ né Fortran, su tutto l'albero. Unico errore: un test (sotto).
- **Test che non partono**: `test_nbm_ping_display` (e le varianti scala 1,5 e 1,75) non si compilava più: dalla voce
  473 `NbmPingDisplay.cpp` scrive nel registro e il test non aveva Boost.Log. Corretto nel CMake del test.
- **Suite completa** (`ctest -j3 --repeat after-timeout:2`, 21:39-22:23, su 9e2c06bd4 più le correzioni): 1065/1066.
  L'unico caduto, `test_tci_sim_smoke`, da solo passa 2 volte su 2 e non è cambiato dopo la 1.10.0: fragile sotto carico.
  `test_configuration_radio` e `test_hrd_transceiver` col limite a 180 s ora passano anche nella suite.
- **`test_configuration_dialog_layout` (segnalato dalla 402 e dalla generale)**: con `ctest` (piattaforma offscreen)
  passa sempre; lanciato sulla piattaforma `windows` vera falliva in 2 casi su 23, i due Tahoma di
  `selectedTabKeepsItsWidth` («Genera&l: serve 51, c'e' 49»). Il programma è giusto: il foglio di stile disegna la scheda
  scelta con `font-weight: 600`, che Qt 5 converte in 75 (grassetto), e con quello «General» misura 49 su 49. Il test
  misurava col semigrassetto (63), che con Tahoma è sintetico e più largo. Corretto il peso nel test (il difetto della
  voce 429 lo rileva ancora). `languageControlHasLabelAndRemainsReachable` qui passa sempre (offscreen e windows, stile
  normale e Fusion, scala 1,5): se da voi fallisce ancora, serve l'uscita del test (schermo e scala).
- **32 bit e Windows 7** (revisione da `d7635423d` in poi, più grep da v1.10.0): niente che rompa la i686 o Win7.
  Gli eseguibili compilati non importano API di Windows 8+. `test_nbm_pe_machine` ora gira anche nelle prove a 32 bit
  del workflow (MXE e Wine).
- **Conflitti di unione rimasti**: nessun segno `<<<<<<<`/`=======`/`>>>>>>>` in `.ts`, CMake e sorgenti; i 37 `.ts` hanno
  tag bilanciati e nessun messaggio doppio; ogni `.cpp` nuovo è nel CMake; nessun nome di test doppio.
- **`objectName` doppi**: ce ne sono molti, ma sono classi di stile (`nbmMuted`, `nbmCardTitle`...) o finestre diverse.
  Nessun nome cercato con `findChild` è definito due volte nello stesso albero.
- **Patch e rami in fila**: la 460 e la 481 sono entrate in rel1100 durante il giro e compilano con il resto; il ramo dei
  manuali (480) tocca solo documenti.

Chiavi .ini usate in due modi (revisione delle chiavi toccate da v1.10.0, poi verificate a mano):

| Dove | Difetto | Effetto | Correzione |
|---|---|---|---|
| `NbmPingDisplay.cpp` (21 punti), `NbmWideWatch.cpp` (4) | usavano `QSettings {}`, ma NBMODES non imposta l'organizzazione e su Windows un `QSettings {}` senza organizzazione non legge né scrive niente (`AccessError`, provato con un programmino) | **tutte** le scelte del display MS (velocità, tono, contrasto, tavolozza, inizio e larghezza di banda, «Tempo reale», uno o due display, righe Rx/Tx, MSK144 anche, «S Limit») e della banda larga (modo, modi per canale) si perdevano a ogni riavvio; «S Limit» non arrivava al motore, che lo legge dall'.ini | `nbm::appSettings ()` (nuovo `widgets/NbmAppSettings.hpp`) apre lo stesso .ini di MultiSettings; slider salvati al rilascio; test `test_nbm_app_settings` |
| `NbmJtdxFullImport.hpp:205` | «Controls» dello spettro di JTDX importato su `WideGraph/HideControls`, che dalla voce 426 non conta più (vince `NBM/SpectrumControls`) | voce data per importata ma senza effetto | portata su `NBM/SpectrumControls`, rovesciata |
| `NbmJtdxFullImport.hpp` (già noto) | `NFT8Passes` e `NFT8Cycles` sulla stessa chiave | risolto: `convert ()` scarta `NFT8Cycles` se c'è `NFT8Passes` | — |

Innocui, verificati: `NBM/CandThin` (default -1 solo nell'autoprova), `NBM/Sdr/Backend` («sdrplay» proposto dalla scheda
QO-100 senza chiave salvata, voluto), `NBM/Rotor/Port` (intero letto anche come testo), `CQTxfreq`/`CQTxFreq` (refuso di
WSJT-X, le chiavi .ini su Windows non badano alle maiuscole). Da aggiungere se si vuole: `Configuration/RigPower` e
`RigPower_off` di JTDX non sono nella tabella d'import (sono le stesse chiavi di NBMODES). Nota: il secondo display MS
usa le stesse chiavi del primo; ora che si salvano, vince l'ultimo che cambia.

### Dopo l'unione della 460 e due lavori piccoli (18/12 notte)

- Unione di rel1100 1010dd453 (voce 460, patch di layout e «Tx CQ» in grigio): compilazione completa con -Werror,
  0 avvisi; 9 test (finestra Impostazioni ×3, cq_return, gpu_leak, pe_machine, app_settings, header_fit,
  tx_on_dx_freq) passati 2 volte su 2; Win7 OK.
- Voce 483 seguito (IC8TEM: «Decodifica sempre fino a 4000 Hz»): `nbm::decodeband::highHz`, decoder principale,
  fase tardiva, secondo canale SDR, liste QO-100. La revisione ha trovato che il taglio al filtro RX della radio
  (voce 253) non agiva nel FT8 multithread di serie e che la fase tardiva leggeva una banda gia' riscritta da
  dataSink (voce 484): corretti.
- Voce 454 seguito (IC8TEM: «All'avvio, max 1 al giorno»): `nbm::version::startupCheckDue`, data in
  `NBM/Update/LastCheckUtc` (UTC). La revisione ha trovato che dopo un «Controlla ora» con «Più tardi» la domanda
  non tornava al prossimo avvio: corretto togliendo la data quando c'e' una versione nuova.
- Compilazione completa di tutto (-Werror) 0 avvisi; 10 test vicini (decode_band, version_compare, waterfall_scale,
  late_*, qo100, mshv_*, decode_operating_context) passati 2 volte su 2; Win7 OK.

## Correzioni fatte

- `tests/unit/packjt77/test_packjt77sdvar_invariants.f90`: firma nuova di `tonesdvar` (thread 1), vettori per thread,
  caso «fallito» con un messaggio davvero non codificabile e con l'hash non risolto `<...>`, caso nuovo per i call
  composti fra `< >`. Ricompilato nel turno e lanciato due volte: passa.
- Secondo giro: Boost.Log nel test del display MS; impostazioni del display MS e della banda larga nello stesso .ini del
  programma (`NbmAppSettings.hpp`, `MultiSettings.cpp`), slider salvati al rilascio, test nuovo; «Controls» di JTDX su
  `NBM/SpectrumControls`; peso della scheda scelta in `selectedTabKeepsItsWidth`; `test_nbm_pe_machine` nelle prove
  a 32 bit. Ogni correzione è passata da una revisione avversaria; una mia prima correzione di «S Limit» partiva da una
  premessa sbagliata ed è stata annullata (b58f6a118).

## Da decidere

1. ~~`Audio/NbmSdrExtIo.cpp:66` e `NbmSdrIcomD3xx.cpp`~~: corretti dalla 461 (vedi § 3); la sessione SDR va avvisata
   perché tocca i suoi file.
2. Ordine di unione: ramo 456 **prima** di `v456-nbmlayout.patch`; quando si unisce la 441, fumetto di `nbmActHighlight`.
3. Suite completa: fatta con `--repeat after-timeout:2`, 1052/1054. Per `test_configuration_radio` e
   `test_hrd_transceiver`: limite a 180 s oppure `RUN_SERIAL`.
