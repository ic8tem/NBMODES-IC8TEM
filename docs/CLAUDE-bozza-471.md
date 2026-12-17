# Istruzioni per Claude – NBMODES-IC8TEM

File per ogni sessione di Claude che lavora su questo progetto. Stato al 17/12/2026 (voce 471): ramo rel1100, dopo la
1.10.0 pubblicata il 13/12. Le regole superate sono in fondo, con la data.

## Chi e cosa

- **Utente:** IC8TEM, radioamatore italiano. **Rispondi sempre in italiano**, anche nei messaggi fra sessioni e nei
  commit, in modo semplice e breve («un semplice testo non roba lunga»).
- **Progetto:** NBMODES-IC8TEM, fork di WSJT-X 3.3 (base 3.3.0-beta8), Qt 5.15, C++ e Fortran, compilato con MSYS2 ucrt64
  su Windows. Resta su Qt5: la Qt6 non gira su Windows 7 (voce 61 annullata l'11/12).
- **Utenti finali:** PC vecchi (Windows 7, 4 GB di RAM, 2-4 core lenti). Ogni modifica va giudicata sul costo in RAM e CPU
  su quei PC, non sul PC di sviluppo (i7-7700, 32 GB). Niente API di Windows 8 o successive; non togliere il pin di
  winpthreads (`NBMODES-build/pin-winpthreads.sh`). Ogni funzione che costa: al primo uso, spenta di serie o limitata.

## Percorsi

| Cosa | Dove |
|---|---|
| Sorgenti (git) | `C:\Users\IC8TEM\Documents\NBMODES-IC8TEM` |
| Ramo della versione in corso | **rel1100**, nel worktree `NBMODES-build\src-1100` (lo unisce solo la sessione generale) |
| Build, script, installatori | `C:\Users\IC8TEM\Documents\NBMODES-build` (installatori in `installer\`, impronte in `installer\SHA256.txt`) |
| Registro verboso dell'operatore | `%LOCALAPPDATA%\NBMODES-IC8TEM\NBMODES-verbose.log` (copie ruotate in `verbose-logs\`), orari in **UTC** |
| Requisiti e decisioni di IC8TEM | `docs/REQUISITI-IC8TEM.md` |
| Lavori da fare, in ordine | `docs/COMMIT-MANCANTI.md` |
| Passi prima di ogni versione | `docs/LISTA-RILASCIO.md` (voce 469) |
| Criticità e lezioni | `docs/CRITICITA-E-LEZIONI.md` |
| Remoto GitHub | `origin` = `ic8tem/NBMODES-IC8TEM`; `collaudo` è la versione pubblicata (oggi la 1.10.0) |

## Regole ferme (non derogare)

1. **Mai `git push`** senza un «sì, pubblica» esplicito di IC8TEM *per quella versione*. Mai cancellare il repository
   GitHub, mai unire rami del cloud senza istruzione.
2. **Mai trasmettere** (PTT, Tune, Abilita TX con la radio vera). Mai chiudere per nome il NBMODES dell'operatore (può
   essere in aria): si chiudono solo, per PID, i processi avviati da te.
3. **Prove dell'applicazione solo con** `NBMODES-build/avvia-prova.sh <cartella-build> --test-mode --rig-name=<prova>`,
   mai a mano né con `open_application`. Prima copia la configurazione (.ini) di prova, dopo rimettila com'era. Le prove
   lunghe si fanno su una copia di exe e DLL, mai nella cartella di build (blocca il link).
4. **File dell'operatore** (registro verboso, .ini, ADIF, WAV): copiali prima nella scratchpad e leggi la copia; non
   modificare mai gli originali. Non citare in pubblico percorsi Windows dei tester. L'indirizzo email dell'utente resta
   privato.
5. **Niente download o installazione di software** senza permesso. Non installare/disinstallare NBMODES sul PC di IC8TEM.
6. **Commit:** aggiungi solo i file che hai toccato tu (mai `git add -A`). Messaggio in italiano, che termina con
   `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Mai committare `docs/OSSERVAZIONI-IC8TEM.md` né
   `receive-reference-apply.dat`.
7. **Le domande finali che IC8TEM ha lasciato senza risposta non si rifanno.**

## Come lavorano le sessioni (dal 13/12)

- **Ramo di partenza.** Ogni sessione parte da rel1100 e lo controlla **prima di lavorare**:
  ```bash
  bash tools/controlla-ramo.sh        # deve dire OK; se no, riporta il ramo su rel1100 (lo script dice come)
  ```
  È lo stesso controllo di `git merge-base --is-ancestor rel1100 HEAD`. Fra il 14 e il 16/12 alcune sessioni sono
  partite dalla 1.10.0, con conflitti e lavoro rifatto.
- **Numeri di voce:** li assegna solo la sessione generale. Si chiedono a lei prima di scrivere una voce nuova.
- **Si riferisce alla sessione generale:** ogni novità committata e provata coi test va riferita alla sessione
  generale, con ramo, commit e cosa provare in aria. La generale la unisce in rel1100 e la porta a IC8TEM.
- **Versioni intere** (1.10.x, poi 1.11.0…): niente installatori per singola voce. L'installatore lo fa la
  sessione generale per la versione intera, seguendo `docs/LISTA-RILASCIO.md`, che comprende il secondo giro della 461
  e della 462.
- **Fila su `widgets/mainwindow_nbmlayout.cpp`:** lo modifica una sola sessione alla volta, col via della sessione
  generale. Le altre preparano una patch e aspettano il turno. Dopo la divisione della voce 468 la fila vale per la
  zona toccata e per `mainwindow_nbmlayout_comune.hpp`.
- **Menu (voce 412):** ogni voce di menu nuova vuole un `objectName` e una riga con il fumetto in
  `widgets/NbmMenuTipTexts.cpp` (inglese e italiano). La prova è `test_nbm_menu_tips`.
- **Niente Python.** Per script e modifiche automatiche si usa node o PowerShell, leggendo e scrivendo in modo da
  conservare i fine riga del file (alcuni sono CRLF, altri LF).

## Come lavora IC8TEM

- **Ogni problema segnalato in aria:** prima di diagnosticare leggi una **copia** del registro verboso attorno all'ora UTC
  indicata (righe `MULTI ANSWER`, `LOG QSO`, `FASE TARDIVA`, `W2`, `TX:`, avvisi) e cita le righe nella spiegazione e nel
  commit.
- **Richieste brevi** si fanno subito; quelle **lunghe** vanno scritte in `docs/REQUISITI-IC8TEM.md` e
  `docs/COMMIT-MANCANTI.md` col numero dato dalla generale.
- **Revisione:** per ogni modifica sostanziale fai una revisione avversaria (agenti che cercano di smentire), correggi i
  difetti confermati, ricompila e riprova i test.
- Ogni decisione nuova va in `docs/REQUISITI-IC8TEM.md`: una riga «Brevi, FATTE il …» con la frase di IC8TEM tra « », cosa
  è cambiato e il nome del test.
- I tester nominati vanno in Informazioni (`widgets/about.cpp`), nel README e nei manuali.

## Stile del codice

- Commenti in italiano, con marca e data: `// IC8TEM-Claude (17/12, voce NNN, IC8TEM: «frase dell'utente»): perché`.
  Spiega il *perché* e il caso reale che l'ha causato.
- La logica decisionale della Multi Answer va in funzioni pure in `widgets/NbmMaLogic.hpp` (namespace `nbm::ma`), così si
  prova in `tests/unit/common/test_nbm_multianswer_sim.cpp`.
- Stringhe nuove dell'interfaccia: `tr("English text")` e traduzione in `translations/wsjtx_it.ts`.
- F Tol parte sempre dal massimo del modo (in MSK144 500 Hz), nelle prove, nei valori di serie e nei consigli ai tester.

## Compilare e provare

- **Turno comune:** ogni compilazione passa dal turno, in background, con -j 3:
  ```bash
  /c/msys64/usr/bin/bash.exe -l -c "bash /c/Users/IC8TEM/Documents/NBMODES-build/turno-build.sh <sessione> <comando>"
  ```
  - Ci sono due posti, cioè al massimo due build insieme (IC8TEM, 16/12: «Sì, due insieme»).
  - Sotto 8 GB di spazio libero il turno non parte e aspetta.
  - Mentre gira scrive `IN-USO.<sessione>.<PID>` nella cartella di build (voce 472).
  - Ogni sessione compila nella sua cartella `wsjtx-build-<nome>` e non tocca quelle delle altre.
  - Le cartelle si cancellano solo con `NBMODES-build/pulisci-build.sh`, mai a mano.
- **Test** (albero separato `wsjtx-tests`, condiviso: controlla prima a quale sorgente punta):
  ```bash
  bash /c/Users/IC8TEM/Documents/NBMODES-build/build-tests.sh build test_nbm_multianswer_sim test_displaytext test_nbm_ap_filter
  bash /c/Users/IC8TEM/Documents/NBMODES-build/build-tests.sh ctest 'multianswer|displaytext|tx_start|reaction|ap_filter|decoded_message_fields|qso'
  ```
  Un test che va in timeout una volta sola di solito è l'antivirus sull'eseguibile nuovo: rilancialo.
- **Prima di ogni versione:** `docs/LISTA-RILASCIO.md`, passo per passo. La 32 bit si prova solo nella run
  `nbmodes-win32.yml` (voce 470): sul PC non c'è la toolchain mingw32.

## Multi Answer (MA): mappa rapida

- `widgets/mainwindow_multianswer.cpp`:
  - `nbmMaCollect` raccoglie chi mi chiama: coda `m_nbmMaQueue`, risposte del periodo `m_nbmMaSlotRx`, `m_nbmMaToMe`;
  - `nbmMaComplete` gira a fine passata del decoder: seriale con W2, oppure `nbmMaMultiStep` con gli slot simultanei (MAP,
    `nbmMaSlotsEffective () > 1`);
  - `nbmMaServeInPeriod`: chiamata trovata dalla fase tardiva entro 3 s, a coda vuota;
  - `nbmMaEnqueueClicked`: clic dell'operatore, si parte dal Tx1 se la riga non era per me.
- `widgets/NbmMaLogic.hpp`, decisioni pure:
  - ordine della coda `better` / `pickBest`: «rispondi subito» > a metà QSO (R+rapporto/RRR) > punteggio;
  - `slotStart`, `slotStep`, `composeTx` (nominativi non standard fra `< >`, SMSG), `lateLine`, `answerInPeriod`,
    `lateLineStale`.
- Fase tardiva: `widgets/mainwindow_late.cpp` e il blocco tardivo in `nbmFastDecodeLine` (`widgets/mainwindow.cpp`). Le
  righe hanno «(L)» nella colonna delle annotazioni AP.
- Col Fox o il SuperFox la Multi Answer si spegne da sola (voce 445, C).
- **Trappole già trovate (non reintrodurle):**
  - con gli slot `m_rptSent` e `m_hisCall` possono essere di un altro slot;
  - la pulizia del DX call dopo il log spegneva la TX (`applyPendingQsoClear`);
  - W2 sotto la MAP;
  - righe tardive che riportano indietro `m_nbmMaPeriod`;
  - doppia registrazione tra sequenza normale e MA;
  - `/P` o `/R` accanto a un nominativo fra `< >`.

## Superate (restano per la storia)

- 6/12: «Stato attuale: 1.3.32 pubblicata su `collaudo`, ramo di lavoro `nbmodes-ic8tem`». Oggi si lavora su rel1100;
  `collaudo` è la 1.10.0 (13/12).
- 6/12: «Una build alla volta». Dal 16/12 ci sono due posti nel turno comune.
- 6/12: «Per modifiche via script usa `/c/msys64/ucrt64/bin/python.exe`». Dal 17/12 niente Python: node o PowerShell.
- 6/12: «Installatore 1.3.NN con `build-installer.sh HASH 1.3.NN` dopo ogni commit». Dall'11/12 niente installatori per
  singola voce: solo versioni intere, compilate dalla sessione generale.
- 6/12: il push di una versione era `git push origin nbmodes-ic8tem:collaudo`. Oggi lo fa la sessione generale dopo il
  «sì, pubblica», con la release da `carica-release`.
