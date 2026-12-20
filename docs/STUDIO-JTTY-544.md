# Voce 544 – Studio su JTTY: dove prenderlo

Richiesta: IZ5MMT e I2SVA chiedono di inserire JTTY. IC8TEM (20/12/2026): «iz5mmt i2sva richiesta inserimento jtty:
studia dove prenderlo». Questo documento è **solo uno studio**: non cambia il programma.

Il 14/12 IC8TEM aveva deciso: «JTTY COME FST4 E QRA64 NON MI INTERESSANO DA AGGIUNGERE AL PROGRAMMA». Per inserirlo
serve che IC8TEM cambi quella decisione (e la voce D6 di `REQUISITI-IC8TEM.md`, «modi tolti», 29/11).

## In breve

- **JTTY è già dentro NBMODES, intero.** È arrivato con la base WSJT-X 3.3.0-beta8 (commit `ab7d2ff90` del 26/11,
  sorgente WSJT-X `253133e`). Ci sono trasmissione, ricezione, decoder, finestra, macro F1-F8, collegamento con N1MM e
  50 prove automatiche. Il 29/11 (voce D6) lo abbiamo solo **nascosto**: non è stato cancellato e si compila ancora
  dentro l'exe.
- **Dove prenderlo:** dal suo unico autore, il WSJT Development Team (K1JT e altri), cioè dal repository ufficiale
  https://github.com/WSJTX/wsjtx. Licenza GPL (i file JTTY dicono `GPL-3.0-or-later`), uguale alla nostra. Non serve
  un altro programma.
- **Cosa manca:** le correzioni e le migliorie a JTTY uscite dopo la nostra base, nelle beta11 (26/11) e beta13 (9/12).
- **Raccomandazione:** conviene. Si riaccende quello che c'è, come **modo sperimentale** (come Q65 e JT65: pulsante
  grigio, sblocco dell'operatore), e si portano le correzioni JTTY della beta11 e della beta13. Stima: **6-9 commit**.
  Prima di renderlo normale serve una prova in aria con IZ5MMT e I2SVA.

## 1. JTTY in NBMODES oggi

**Da dove arriva.** Tutto il codice JTTY è entrato con il primo commit di NBMODES, `ab7d2ff90` («base WSJT-X
3.3.0-beta8 (253133e)»). Nessun commit successivo di NBMODES tocca `lib/jtty/`. Non arriva da JTDX, MSHV o altri fork.

**È completo?** Sì, trasmissione e ricezione:

| Parte | Dove |
|---|---|
| Protocollo, codifica, decoder (Fortran) | `lib/jtty/` (circa 40 file: `jtty_mdecode.f90`, `jtty_tbcc_decoder.f90`, `jtty_source_codec.f90`, `genjtty.f90`…) |
| Trasmissione (C++) | `lib/jtty/JttyTransmit*.cpp`, `Modulator/JttyTxStream.*`, `Modulator/JttyPcmFifo.*` |
| Ricezione nella finestra | `widgets/mainwindow_jtty_receive.cpp`, `JttyDecoder.hpp`, `JttyReceive*.hpp/.cpp`, `JttyRecording.*` |
| Finestra (casella Tx, macro, PTT, campi contest) | `widgets/mainwindow_jtty.cpp` (630 righe con JTTY), `widgets/Jtty*.cpp/.hpp`, pagina JTTY in `widgets/mainwindow.ui` |
| N1MM e MMTTY | `widgets/MMTTYIF.cpp`, `widgets/JttyN1mm*.hpp`, `widgets/JttyMmttyHandoff.hpp` |
| Ricezione nel programma `jt9` a flusso | `lib/streaming_jtty.f90`, `lib/streaming_jtty_review.f90` |
| Programmi a riga di comando | `rjtty.exe` (decodifica WAV), `sjtty.exe`, `sjtty_qrm.exe` (già compilati in `NBMODES-build`) |
| Prove automatiche | `tests/unit/jtty/` (50 prove, incluse in `tests/CMakeLists.txt:123`) |
| Guida (inglese) | `doc/user_guide/en/jtty.adoc`, `jtty_n1mm_integration.adoc`, `protocols.adoc` |
| Campione | `samples/JTTY/261105_101915_567.wav` |
| Log ADIF | `logbook/AdifQso.cpp:17` scrive MODE=MFSK (il sottomodo JTTY) |
| Traduzione italiana | `translations/wsjtx_it.ts` (324 righe con JTTY) |

**Come è nascosto (voce D6, 29/11).** Tre punti:

1. `widgets/mainwindow.cpp:1327`: la voce JTTY del menu Modo è invisibile, insieme a FST4, FST4W, JT4, JT9 e QRA64.
2. `models/FrequencyList.cpp:695-700` (`nbmRemovedMode`): le frequenze JTTY sono tolte dall'elenco di partenza, da
   quelli salvati e da quelli importati.
3. `widgets/mainwindow_settings.cpp:381`: se il modo salvato è JTTY, all'avvio torna FT8.

Il decoder c'è, ma oggi l'operatore **non può scegliere JTTY** dalla finestra. La pagina JTTY, la casella Tx e il
tooltip (`widgets/NbmMenuTipTexts.cpp:150`) ci sono già.

**Frequenze nel codice** (`models/FrequencyList.cpp`, identiche alla beta13): 1,839 – 3,572 – 7,078 – 10,140 –
**14,090** – 18,104 – 21,090 – 24,920 – 28,090 – 50,160 – 144,160 MHz (dial, USB).

## 2. JTTY all'esterno

### Certo (più fonti d'accordo)

- **Autori:** WSJT Development Team. L'annuncio è firmato da K1JT, K9AN, G4KLA, N9ADG, DL3WDG, W3SZ, KJ5HST e KD0BTO
  (DXZone). Nelle beta i commit JTTY sono di Joe Taylor K1JT, G3WDG (Charlie Suckling, in aria DL3WDG), David
  Christle e KJ5HST (note di rilascio su GitHub).
- **Progetto:** è un modo di WSJT-X ufficiale, non un fork. Non è un programma a parte.
- **Prima versione:** WSJT-X **3.2.0-rc1, 23/9/2026** (note di rilascio nel nostro `Release_Notes.txt` e sul sito).
- **Versioni oggi (20/12/2026):** la versione stabile è ancora la **3.0.2** (19/6/2026), che **non ha JTTY**. JTTY c'è
  solo nelle versioni di prova: 3.2.0-rc1 e 3.3.0-beta1…**beta13 (9/12/2026, la più recente)**.
- **Codice e sito:** https://github.com/WSJTX/wsjtx (il vecchio wsjt.sourceforge.io rimanda a
  https://wsjtx.github.io/wsjtx/). Il sito dichiara «Free software under the GNU GPL»; i file JTTY portano
  `SPDX-License-Identifier: GPL-3.0-or-later`. **Compatibile con NBMODES (GPLv3).**
- **Protocollo** (`lib/jtty/jtty_source_encoding.txt` e `protocols.adoc`, confermato da DXZone, W0ENO, POTACAT):
  - 4-GFSK (quattro toni, smussati), **31,25 baud**, banda **125 Hz** a metà potenza, **127 Hz** al 99%;
  - un frame dura **1,888 s**: 13 simboli di sincronismo + 46 di dati;
  - ogni frame porta 34 bit: CRC a 12 bit e codice convoluzionale tail-biting K=10, r=1/2 (92 bit codificati);
  - **non è a tempo**: si trasmette quando si vuole, come in RTTY, niente periodi di 15 s;
  - **tastiera libera** (5 caratteri per frame, circa **30 parole al minuto**) e forme compatte per i contest
    (CQ, nominativo, 599 + numero: un frame ciascuno, circa **60 parole al minuto**);
  - macro F1-F8 e Maiusc+F1-F8, gruppi Run, S&P e Chat; collegamento con **N1MM Logger+ 1.0.11449 o successivo**
    (interfaccia simile a MMTTY).
- **Frequenza d'incontro principale:** **14,090 MHz USB** in 20 m, «preliminare» per tutti.

### Probabile (una sola fonte, o fonte di parte)

- **Attività in aria:** il 18/12/2026 PSK Reporter ha sentito **98 stazioni JTTY** con 69 ricevitori e 1303 rapporti
  (POTACAT, che vende un programma con JTTY). Per confronto, nello stesso giorno: RTTY 245, PSK31 130. Attività vera,
  ma ancora piccola.
- **Frequenze delle altre bande:** le pagine di settembre (DXZone, W0ENO) danno 7,090 per i 40 m e 3,575 per gli 80 m;
  il codice della beta8 e della beta13 dà invece **7,078** e **3,572**. Vale il codice più nuovo; le pagine web sono
  rimaste alla lista del 23/9.
- **Compatibilità fra versioni:** nessuna nota di rilascio (rc1 → beta13) parla di cambi del protocollo in aria.
  L'unico «breaking» della beta11 riguarda l'interfaccia del programma codec, non il segnale. Quindi una NBMODES con
  la base beta8 **dovrebbe** parlare con la beta13, ma non è provato in aria.
- **Altri programmi con JTTY:** WS 3.2.1 beta (ex WSJT-X Improved di DG2YCB, presa dalla base ufficiale); POTACAT 1.11.3
  (codice proprio, licenza non verificata); Nexus di KD9TAW (GPL-3.0, codice proprio, «non ancora provato in aria»).
  JTDX e MSHV: nessuna fonte li cita con JTTY.
- **Difetti aperti:** l'issue #85 (aperta dal 27/9, ancora aperta) segnala decodifiche dal vivo non ripetibili dal
  WAV e qualche messaggio sbagliato accettato vicino alla soglia, con la rc1.
- **ADIF:** una fonte dice MODE=MFSK, SUBMODE=JTTY (ADIF 3.1.8), un'altra dice che ADIF non ha ancora JTTY. NBMODES
  oggi scrive MFSK.

## 3. Cosa è cambiato dopo la nostra base (beta8 → beta13)

Dalle note di rilascio di GitHub, voci JTTY:

- **beta11 (26/11):** pulsanti Run / S&P / Chat e prefisso MyCall facoltativo nella Chat; **etichette dei nominativi
  sul Wide Graph** (clic → DX Call, se si vuole anche la frequenza Tx), etichette sopra lo spettro, un po' più grandi;
  correzioni: etichette che si scambiano, prefisso MyCall a ogni Invio, etichetta centrata fra i toni 1 e 2.
- **beta13 (9/12):** etichette per le decodifiche da WAV e per «DE CALL»; etichetta del mittente per le righe che
  iniziano con due nominativi; un nome dopo DE non toglie l'etichetta; niente «Input interrupted» a fine WAV; CAT:
  non rimandare il contesto di ricezione JTTY se non è cambiato; testo JTTY ridisegnato al cambio di tema.

Sono migliorie della finestra e piccole correzioni, **non cambi di protocollo**. In NBMODES `comboBoxJttyStyle` (la
tendina dello stile) c'è già, i pulsanti della beta11 no.

## 4. Proposta d'inserimento

### Da dove

**Solo dal repository ufficiale WSJTX/wsjtx**, che è già la nostra base. Niente POTACAT, Nexus o WS: sono copie o
riscritture dello stesso modo, e mescolarle aumenterebbe il rischio di incompatibilità.

### Commit stimati (6-9)

1. **Riaccendere JTTY come modo sperimentale.** Togliere JTTY da `widgets/mainwindow.cpp:1327`,
   `models/FrequencyList.cpp:699` e `widgets/mainwindow_settings.cpp:381`; aggiungerlo a
   `widgets/NbmExperimentalModes.hpp` (pulsante grigio e sblocco come Q65/JT65, voce 270), con la chiave del .ini e
   la prova `tests/unit/common/test_nbm_experimental_modes.cpp`. Le frequenze di serie entrano solo per chi non ha
   un elenco salvato (con `Reset` dell'elenco per gli altri).
2. **Pulsante del modo e viste di NBMODES.** Pillola JTTY nelle barre (`widgets/NbmStrips.cpp`, `NBM/HiddenModes`),
   menu e scorciatoie; controllare che la pagina JTTY (casella Tx, griglia delle macro, indicatore PTT, campi
   Call/Sent/Rcvd) si veda in **ogni vista** (`widgets/mainwindow_nbmlayout.cpp`, pila delle pagine e opzioni sotto le
   decodifiche, righe 2607, 2907, 3796) e nella famiglia delle finestre (`nbmModeFamily`).
3. **Convivenza con le funzioni di NBMODES.** In JTTY vanno spente o adattate: Multi Answer, Caccia, Auto Seq, spot
   QSY (voce 124, già sa della TX JTTY), cane da guardia della finestra ferma (voce 494), stop per ripetizioni (520,
   `TxStopReason`), blocco della TX fra istanze (212), server TCI per altri programmi (525). Scorciatoie F1-F12:
   in JTTY le prende `widgets/JttyKeyRouter.cpp`; verificare che non tolgano tasti di NBMODES.
4. **Correzioni della beta11** (2 commit): pulsanti Run/S&P/Chat e etichette dei nominativi sul Wide Graph. Vanno
   adattate a mano: `widegraph.cpp`, `plotter.cpp` e `mainwindow*.cpp` in NBMODES sono molto cambiati.
5. **Correzioni della beta13** (1 commit): etichette «DE CALL», WAV, tema, CAT.
6. **Misura su PC vecchio** (1 commit, solo misura; vedi sotto). Se serve, un commit in più per spostare il decoder
   fuori dal thread della finestra.
7. **Manuale e traduzioni** (1 commit): capitolo JTTY del manuale it/en (si parte da `doc/user_guide/en/jtty.adoc`),
   controllo di `translations/wsjtx_it.ts`, fumetti.

### Costo su PC vecchi (Win7, 2 core, 4 GB)

- **CPU, misurato:** `rjtty.exe` (copia in `NBMODES-build/banco-1.10.0/bin`) decodifica i **48 s** del campione in
  **7,7 s** (±50 Hz) e **9,0 s** (±1000 Hz) su **un core** dell'i7-7700 del PC di sviluppo: circa il **16-19 % di un
  core**.
- **CPU, stima (non misurata):** su un PC vecchio, da 2,5 a 3 volte più lento per core, sarebbe circa il **40-55 % di un
  core**. Dal vivo il decoder cerca su tutta la larghezza del Wide Graph, quindi può costare di più.
- **Dove gira:** in ricezione il decoder JTTY gira **nel thread della finestra**, a fette di 12 ms
  (`MainWindow::pumpJttyReceive`, `widgets/mainwindow_jtty_receive.cpp:590-600`). Su un PC lento la finestra può
  scattare, oppure il decoder resta indietro. In quel caso, dopo i 180 s del buffer, compare «JTTY receive audio was
  lost; decoding restarted».
- **RAM:** due buffer da 180 s di audio a 12 kHz (`JttyReceiveHistory.hpp:13`, `JttyReceiveAudio.hpp:40`), circa
  4,3 MB ciascuno: **meno di 20 MB** in tutto. Il codice è già nell'exe, quindi l'installatore non cresce.
- **Fuori da JTTY non costa niente:** il decoder JTTY parte solo con il modo JTTY.

### Misura dal vivo (20/12, dopo il «Sì, riaccendilo»)

Percorso vero della finestra: `nbmodes.exe --jtty-live-audio-test <campione> --test-audio-speed 1`, piattaforma
offscreen. Si usa una **copia** dell'exe e del decoder della build v539 (scratchpad), non l'exe della cartella di build.
Il campione è `samples/JTTY/261105_101915_567.wav`: 48 s di audio con 6 righe JTTY. La CPU è il tempo di processore di
tutto il programma (`TotalProcessorTime`), avvio della finestra compreso.

| Core concessi (affinità) | Tempo a parete | CPU di tutto il programma | Picco RAM | Decodificati |
|---|---|---|---|---|
| 2 core (0x3) | 88,5 s | **7,1 s** | 103 MB | tutte le 6 righe |
| 1 core (0x1) | 81,4 s | **6,9 s** | 103 MB | tutte le 6 righe |
| 2 core (0x3), exe v544 con le correzioni portate | 78,3 s | **5,5 s** | 103 MB | tutte le 6 righe |

Il tempo a parete comprende l'avvio, i 48 s di audio e l'attesa di fine prova. La CPU resta sotto i **7,1 s per 48 s di
audio**, cioè meno del **15 % di un core** sull'i7-7700, avvio compreso. Con un core solo i decodificati arrivano tutti
e nello stesso ordine: la fetta di 12 ms nel thread della finestra non resta indietro. Su un PC vecchio, da 2,5 a 3
volte più lento per core, la stima è circa il **35-45 % di un core** (non misurata).

**Worker: per ora no.** Il decoder resta nel thread della finestra, come in WSJT-X. Spostarlo vorrebbe dire rendere
sicuri fra due thread i contesti Fortran `jtty_rx_*` (`MAX_CONTEXTS=8`) e le copie di `state.history`. È un cambio
grosso su codice che a monte cambia ancora a ogni beta, e la misura non lo giustifica. Se un tester con PC vecchio vede
la finestra scattare o il messaggio «JTTY receive audio was lost», si riapre la questione con il suo log verbose.

### Rischi

1. **Il modo è ancora in prova anche da K1JT:** solo rc e beta, nessuna versione stabile. Il protocollo potrebbe
   cambiare prima della 3.2.0 o della 3.3.0 stabile: bisognerà seguire le beta e portare le correzioni.
2. **Compatibilità in aria con la beta13:** è probabile, ma va provata (QSO di prova IZ5MMT – I2SVA).
3. **Thread della finestra:** è il rischio maggiore sui PC vecchi (vedi sopra). Va misurato prima di togliere
   l'etichetta «sperimentale».
4. **Funzioni di NBMODES pensate per i modi a tempo** (Multi Answer, Caccia, Auto Seq, cani da guardia della TX): in
   JTTY non hanno senso e vanno escluse, altrimenti c'è il rischio di TX non volute. *Controllato il 20/12:* Multi
   Answer serve solo FT8, FT4 e Q65 Pile-up (`nbm::ma::modeServed`, `NbmMaLogic.hpp:39`); la Caccia si ferma fuori da
   FT8/FT4 (`nbmHuntComplete`); `setupJTTY` spegne Auto Seq e il codice JTTY non lo legge.
5. **Viste di NBMODES:** la pagina JTTY non è mai stata vista con le viste NBMODES (JTDX, compatta, 1024…). C'è il rischio
   di pannelli tagliati o nascosti (come per la voce 420).
6. **Falsi decodificati vicino alla soglia** (issue #85, ancora aperta).
7. **I WAV JTTY** salvati sono cancellati dopo 7 giorni come gli altri (`nbmPruneSavedWav`): è un comportamento voluto,
   da scrivere nel manuale.

## 5. Decisioni per IC8TEM

**Decise il 20/12.** IC8TEM ha risposto «Sì, riaccendilo». JTTY torna come modo sperimentale, come Q65 e JT65, nella
1.12.0. Si portano anche le correzioni della beta11 e della beta13, etichette dei nominativi comprese. FST4, QRA64 e
JS8Call restano fuori. Le domande sotto restano come traccia.


1. Cambiare la decisione del 14/12 e la voce D6 solo per JTTY? (FST4, QRA64 e JS8Call restano fuori.)
2. JTTY come **modo sperimentale** (pulsante grigio con sblocco), come Q65 e JT65?
3. Portare anche le etichette dei nominativi sul Wide Graph (beta11), che richiedono più lavoro su spettro e plotter?
4. Per quale versione: 1.12.0 o la successiva?

## Fonti

- Codice di NBMODES: `Release_Notes.txt` (3.2.0-rc1), `lib/jtty/jtty_design.md`, `lib/jtty/jtty_source_encoding.txt`,
  `doc/user_guide/en/jtty.adoc`, `doc/user_guide/en/protocols.adoc:390-411`, `models/FrequencyList.cpp`.
- Repository ufficiale e note di rilascio: https://github.com/WSJTX/wsjtx/releases (tag v3.2.0-rc1, v3.3.0-beta8,
  v3.3.0-beta11, v3.3.0-beta13); confronto beta8 → beta13: https://github.com/WSJTX/wsjtx/compare/v3.3.0-beta8...v3.3.0-beta13
- Sito: https://wsjtx.github.io/wsjtx/index.html, https://wsjtx.github.io/wsjtx/release_notes.html
- Issue #85: https://github.com/WSJTX/wsjtx/issues/85
- DXZone: https://www.dxzone.com/jtty-digital-mode-wsjt-x/, https://www.dxzone.com/jtty-frequencies/
- W0ENO (club LARC): https://w0eno.org/meet-jtty-the-new-wsjt-x-mode-that-brings-back-live-keyboard-chat/
- ON5AM: https://hamanalyst.org/en/wsjt-x-versions-jtty-ws-improved/
- POTACAT (fonte di parte): https://potacat.com/jtty/
- Nexus di KD9TAW: https://hamradiotools.io/manual/jtty/

Pagine lette il 20/12/2026. Niente scaricato e niente installato. L'unica prova è stata `rjtty.exe`, già compilato,
sul campione WAV del repository.
