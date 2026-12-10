# NBMODES-IC8TEM: come riprendere il lavoro (10/12/2026)

IC8TEM passa a un altro account Claude. Qui c'è tutto quello che serve a una sessione nuova per ripartire
senza la conversazione di prima. Leggere nell'ordine: questo file, `docs/memoria/regole.md`,
`docs/memoria/compilazione.md`, `docs/COMMIT-MANCANTI.md`.

## 0. Primo avvio con il nuovo account (passo passo)

1. Aprire Claude Code (app desktop, scheda Code) con il nuovo account.
2. Nuova sessione con cartella `C:\Users\IC8TEM\Documents\NBMODES-build` (scegliere la cartella all'avvio, non
   «nessuna cartella»).
3. Incollare questo messaggio come primo messaggio:

   > Leggi `src-fix/RIPRENDERE.md` (ramo `lavoro-locale` del repository `ic8tem/NBMODES-IC8TEM`) e poi, nell'ordine,
   > `memoria/regole.md`, `memoria/compilazione.md` e `src-fix/docs/COMMIT-MANCANTI.md`. Rispetta tutte le regole del
   > punto 1 (solo italiano, niente push senza il mio via, mai la radio vera). Salva le regole nella tua memoria.
   > Poi finisci la 1.7.2 come scritto al punto 4 (prove, pacchetto, SHA256) e dimmi l'esito.
   > Dopo proponimi l'ordine per riprendere i lavori interrotti del punto 5.

4. Se la cartella `src-fix` mancasse (PC nuovo o cartella cancellata):
   `git clone https://github.com/ic8tem/NBMODES-IC8TEM.git C:\Users\IC8TEM\Documents\NBMODES-IC8TEM`, poi
   `git -C C:\Users\IC8TEM\Documents\NBMODES-IC8TEM worktree add ..\NBMODES-build\src-fix lavoro-locale`
   e copiare `strumenti/build-locale/*` in `NBMODES-build\`. Le librerie `*-prefix` e MSYS2 vanno rifatte
   (vedi `docs/memoria/compilazione.md`).
5. Per riprendere una voce interrotta (punto 5): `git -C src-fix worktree add ..\src-vNNN vNNN-<nome>`, leggere il
   commit «INTERROTTO» (`git -C src-vNNN log -1`) e `memoria/voce-NNN-*.md`, poi `bash build-vNNN.sh`
   (lo script ricrea `wsjtx-build-vNNN`: la build va rifatta da zero, le vecchie cartelle sono state cancellate il 10/12).
6. Una sessione per voce, come prima: la sessione principale coordina, unisce in `lavoro-locale` e archivia
   (vedi punto 7).

## 1. Regole fisse di IC8TEM (valgono sempre)

- Con IC8TEM si parla e si scrive **solo in italiano**: messaggi, commit, note, messaggi tra sessioni.
- **Niente `git push`** senza un via esplicito di IC8TEM in chat. Il via del 10/12 valeva per i rami e le versioni
  elencati sotto: per i push successivi serve un via nuovo.
- **Mai la radio vera, mai TX.** Il programma si avvia solo con
  `bash avvia-prova.sh <cartella-build> --test-mode --rig-name=<prova>`, sempre dentro `timeout`.
  Mai lanciare `nbmodes.exe` a mano o con open_application.
- **Dati personali in sola lettura, mai nei commit**: JTDX.ini, NBMODES-IC8TEM.ini, log verbose, ADIF, CSV dei log,
  credenziali, WAV registrati, log dei tester.
- Mai committare `docs/OSSERVAZIONI-IC8TEM.md` né `receive-reference-apply.dat`; mai `git add -A docs`:
  i file si aggiungono uno per uno.
- Niente Python sulla macchina: gli script si scrivono in node.
- Al massimo `-j 3` per compilazione, `-j 2` (o `-j 1`) quando il PC è carico.
- Non cancellare né sovrascrivere gli installatori che ci sono già in `installer\`.
- **F Tol** parte sempre dal massimo del modo (MSK144: 500 Hz).
- I commit finiscono con `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` (o la riga del modello in uso).
- Una voce = un ramo `vNNN-<nome>` con il proprio worktree `src-vNNN` e la propria build `wsjtx-build-vNNN`.

## 2. Dove sta cosa

| Cosa | Dove |
|---|---|
| Cartella di lavoro | `C:\Users\IC8TEM\Documents\NBMODES-build` |
| Repository GitHub | `https://github.com/ic8tem/NBMODES-IC8TEM` (**pubblico**) |
| Ramo di lavoro | `lavoro-locale` (worktree `src-fix`), alla pari con `rel172` |
| Versioni | rami `rel170-beta`, `rel171`, `rel172`; etichette `v1.7.0-beta`, `v1.7.1`, `v1.7.2` |
| Installatori | `NBMODES-build\installer\` (1.7.1), `installer\beta-10dic\` (1.7.0 beta); impronte in `installer\SHA256.txt` |
| Note di progetto | `docs/memoria/` (copia di `NBMODES-build\memoria\`, il 10/12) |
| Script di compilazione e prova | `strumenti/build-locale/` (copia degli script di `NBMODES-build\`) |
| Elenco delle voci (fatte, da fare) | `docs/COMMIT-MANCANTI.md` |
| Librerie già compilate | `NBMODES-build\hamlib-prefix`, `fftw-prefix`, `boost-static-prefix` (non sono su GitHub) |

Gli script in `strumenti/build-locale/` vanno copiati in `NBMODES-build\`: usano percorsi assoluti di quella cartella.

## 3. Compilare

Ambiente (da Git Bash):

```bash
MSYSTEM=UCRT64 CHERE_INVOKING=1 /c/msys64/usr/bin/bash -lc 'export USERPROFILE="C:\\Users\\IC8TEM" LOCALAPPDATA="C:\\Users\\IC8TEM\\AppData\\Local" PROCESSOR_ARCHITECTURE=AMD64 COMSPEC="C:\\WINDOWS\\system32\\cmd.exe" CCACHE_DISABLE=1; cd /c/Users/IC8TEM/Documents/NBMODES-build && <comando>'
```

- Configurare: `NBM_SRC=$B/src-XXX NBM_BUILD=$B/wsjtx-build-XXX ./build-local.sh configure <VERSIONE>`.
- `build-local.sh configure` mette le prove a OFF. Per le prove: `cmake -DWSJT_ENABLE_TESTS=ON .` nella cartella di build.
- **Trappola**: se si passa da prove ON a OFF (per il pacchetto), cancellare `wsjtx-build-XXX/*_autogen` prima di
  compilare, altrimenti il moc vecchio dà errori «no member named …».
- Compilare: `cmake --build . -j 2` (aggiungere `-- -k` per vedere tutti gli errori).
- Prove: `QT_QPA_PLATFORM=offscreen`, nel PATH `hamlib-prefix/bin`, `fftw-prefix/bin`, `/c/msys64/ucrt64/bin`;
  `ctest -j 2 --timeout 300`, poi `ctest --rerun-failed -j 1` per le scadute da carico. Le prove QtTest grafiche
  vogliono anche `QT_QPA_FONTDIR=C:/Windows/Fonts`.
- Pacchetto: `./build-local.sh package <VERSIONE>` crea `wsjtx-build-XXX/NBMODES-IC8TEM-<VERSIONE>-windows-x64-setup.exe`;
  copiarlo in `installer\` senza sovrascrivere e aggiungere la riga `sha256sum` a `installer\SHA256.txt`.
- Esempi completi: `strumenti/build-locale/pacchetto-171.sh` (pacchetto), `compila-172.sh` (build + prove),
  `build-v98.sh` (build di una voce).
- Unione con conflitti in cui servono tutte e due le parti (COMMIT-MANCANTI.md, CMakeLists delle prove):
  `node strumenti/build-locale/unisci-entrambi.js <file>`. Per `translations/wsjtx_it.ts` controllare dopo con
  `xmllint --noout` (MSYS2).

## 4. Stato al 10/12 pomeriggio

- **1.7.0 beta** (`rel170-beta`, `v1.7.0-beta`): installatore pronto in `installer\beta-10dic\`. Prove: 5 rosse al
  primo giro (scadenze e una SEGFAULT TCI), tutte verdi al secondo.
- **1.7.1** (`rel171`, `v1.7.1`): installatore pronto in `installer\` (SHA256 `5388004269ff…`). Prove: una sola
  instabile, `test_tci_transceiver_characterization` (circa 1 volta su 9), la sta trattando la voce 120.
- **1.7.2** (`rel172`, `v1.7.2`): voci 101-111, 122, 123, 132, 133, 134, il workflow del manuale e le note in
  `docs/`. Compilata con le prove in `wsjtx-build-172`. Le prove (ctest) sono state fermate a 534 su 968 per il
  passaggio di account: **non sono finite, vanno rifatte**. Fino a 534 nessuna rossa nuova vista.
  **Da fare (la finisce il nuovo account)**, dalla cartella `NBMODES-build`, con l'ambiente del punto 3:
  1. `./prove-172.sh > prove-172.log 2>&1` (30-40 min): prove complete in `wsjtx-build-172`; risultati in
     `ctest-172.log` e, per le ripetute, `ctest-172-rerun.log`. Rosse già note e accettate:
     `test_tci_transceiver_characterization` (instabile, corretta nella voce 120 non ancora unita),
     displaytext callsMeStripFitsNarrowView, frequency_editors, operating_band, compact_controls(_scaled),
     test_wsjtx_best_sp. Ogni altra rossa va guardata prima del pacchetto.
  2. `./pacchetto-172.sh > pacchetto-172.log 2>&1` (circa 30 min): riconfigura senza prove, cancella `*_autogen`
     (trappola del moc), compila con -j 3, crea `NBMODES-IC8TEM-1.7.2-windows-x64-setup.exe`, lo copia in
     `installer\` (si ferma se esiste già) e aggiunge la riga in `installer\SHA256.txt`.
  3. Scrivere l'esito (prove, SHA256) in `docs/COMMIT-MANCANTI.md` e in `docs/memoria/compilazione-10dic.md`,
     commit su `lavoro-locale`; il push solo col via di IC8TEM.
  Gli script sono già in `NBMODES-build\` e, in copia, in `strumenti/build-locale/`.
- File per YA-ROT (voce 134): `%TEMP%\NBMODES-IC8TEM\nbmodes_status.txt` (con « - <nome radio>» in fondo alla
  cartella se si usa un'istanza con nome), accanto a `wsjtx_status.txt`, stessa riga.
- Workflow del manuale (`.github/workflows/nbmodes-manuale.yml`): parte da solo solo con un push su `cloud-claude`;
  a mano solo se il file è anche sul ramo principale del repository. HTML/PDF del manuale da rifare (qui manca pandoc).

## 5. Lavori interrotti (rami pubblicati così come sono)

Ogni ramo ha in cima un commit «INTERROTTO: …» con cosa è fatto e cosa manca, e una nota `docs/memoria/voce-NNN-*.md`
(o `memoria/` nel worktree). Per riprendere: `git worktree add ../src-vNNN vNNN-<nome>` (se manca), leggere il commit
INTERROTTO e la nota, compilare in `wsjtx-build-vNNN`, finire, provare, poi unire in `lavoro-locale`.

| Voce | Ramo | Hash | Stato | Cosa resta |
|---|---|---|---|---|
| 100 Schede Stato/Code/Decodifica in finestra separata | `v100-schede-finestra` | a0cead085 | completo, non unito | foto 1366x768 e tema scuro; unire con la 99 (blocco nbmMenuArrangement); ctest dopo l'unione; traduzioni nelle altre 36 lingue |
| 113 Rotella solo dopo un clic | `v113-rotella` | 9608b8a14 | INTERROTTO, build a metà | filtro unico `widgets/NbmWheelGuard` installato in `main.cpp`, test_nbm_wheel_guard 11/11. Resta: compilazione completa in `wsjtx-build-v113` (`build-v113.sh`), ctest, prova a vista, prova col mouse vero |
| 115 «Applica» prende tutte e 5 le frequenze | `v115-applica-5` | 9fc37a677 | INTERROTTO, build ferma al 79% | causa trovata («14074» senza unità = 14 GHz; ora kHz se cade in HF/6 m), centro SDR su tutti i canali, riquadro rosso e riga nel registro, 4 stringhe it. Resta: finire `build-v115.sh` (NbmSdrInput, NbmWideWatch, mainwindow_nbmlayout); ctest (test_nbm_wide_modes 15/15 solo con g++ a mano); prova a vista del riquadro rosso; prova con SDR vero |
| 116 Prova WAE con IH9 e cty.dat vero | `v116-wae-ih9` | 03686c8c9 | completa, non unita | IH9/IG9 = «African Italy» WAE, Italia DXCC; `LogBook::entity_view()` unica scelta; Info nominativo corretta. Resta: unire in lavoro-locale, ctest completo dopo l'unione |
| 117 SuperFox anche in FT8 normale | `v117-superfox` | 63dc86202 | INTERROTTO, codice scritto, C++ non compilato | compilano solo `lib/nbm_sfprobe.f90` e `lib/ft8_engine_kernel.f90`. Resta: finire `build-v117.sh` e correggere HoundAutoTracker / `mainwindow_superfox.cpp`; test_hound_auto_tracker (7 prove superFox*) e test_nbm_sfprobe; WAV di prova con `test_nbm_sfprobe 261210_120000.wav` e prova a vista; prova in aria |
| 120 TCI robusto | `v120-tci-robusto` | b8fab466c | INTERROTTO, provato col server TCI finto | riconnessione, frequenza rifiutata senza caduta, eco Fake It, potenza SDR; causa della prova instabile trovata (conferma tardiva di `split_enable:false`), corsa completa 50/50. Resta: compilare wsjtx (mai fatto); rifare le 20 ripetizioni da sola e sotto carico e il ctest TCI (l’ultima corsa è caduta in 0,1 s per il PATH, non è un esito); prova a vista della banda rifiutata con un server TCI finto in node; riga in COMMIT-MANCANTI; prova su SunSDR/ExpertSDR/Thetis veri (drive:0;, rifiuto frequenza, eco TX) |
| 122-123 Import completo JTDX/MSHV | `v122-import-jtdx-completo`, `v123-import-mshv-completo` | 772636012, a2cd5438f | già in rel172 | provare a mano le finestre di import su copie degli ini; voci 124-131 da piano `docs/memoria/voci-124-131-piano.md` |

La voce 98 (vista JTDX a 1440x900) è già nella 1.7.2: resta da provarla a schermo 1440x900 sul PC di IC8TEM.
Voci 106-110 (in 1.7.2): 106 ctest completo; 107 e 110 prova in aria; 108 controllare le 15 lingue a schermo; 109 prova del fumetto col mouse.

## 6. Voci ancora da fare (mai iniziate)

- 112 FT8 Activity: un solo comando; `setChecked(false)` che non fa ripartire `nbmSetFt8Activity`; auto-mercoledì.
- 114 filtro «nascondi il mio continente» (mai nascondere i messaggi per me).
- 118 striscia colorata dell'istanza (3 px) su Spettro e barra delle applicazioni.
- 119 traduzioni: circa 135 voci nuove nelle 19 lingue storiche e 33 voci senza contesto.
- 121 scheda Multi Answer della compatta nella forma del bozzetto.
- 124-131 funzioni di JTDX/MSHV che mancano (elenco delle chiavi senza equivalente in `docs/memoria/voce-122-import-jtdx.md`
  e `voce-123-mshv-import.md`).
- 58 Linux/Arch: i PKGBUILD non sono mai stati provati su GitHub.

## 7. Come lavorava la sessione principale

Una sessione coordinava; ogni voce aveva una sessione sua, con brief: worktree da `rel172` (o `lavoro-locale`),
regole qui sopra, compilazione `-j 1`/`-j 2`, prova QtTest, foto in `--test-mode`, riga in `docs/COMMIT-MANCANTI.md`,
nota in `memoria/voce-NNN-*.md`, resoconto con hash. La principale controllava i file personali
(`git diff --name-only rel172...vNNN | grep -iE '\.ini|\.adi|\.wav|verbose|OSSERVAZIONI|receive-reference|\.log$|shots'`),
univa con `git merge --no-ff` in `rel172`/`lavoro-locale`, archiviava la sessione e a fine giro compilava la versione.

## 8. Dati che restano solo sul PC (non su GitHub)

- Installatori in `NBMODES-build\installer\` (circa 1,9 GB, 1.3.x … 1.7.1 e la 1.7.0 beta): troppo grandi per git.
  Le versioni si ricostruiscono dalle etichette `v1.7.0-beta`, `v1.7.1`, `v1.7.2` con `build-local.sh package`.
- Librerie compilate `hamlib-prefix`, `fftw-prefix`, `boost-static-prefix`: servono per compilare, non cancellarle.
- Cartelle di compilazione `wsjtx-build-*` e worktree `src-*`: si rigenerano dai rami (`git worktree add`, `build-vNNN.sh`).
- Dati personali di IC8TEM (JTDX.ini, ini di NBMODES/MSHV, log, ADIF, WAV, `docs/OSSERVAZIONI-IC8TEM.md`,
  `receive-reference-apply.dat`): restano solo sul PC, per scelta.
