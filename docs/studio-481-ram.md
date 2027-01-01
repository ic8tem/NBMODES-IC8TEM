# Voce 481: troppa RAM (17/12)

IC8TEM: «abbiamo troppa ram consumata». Foto di Strumenti › Risorse sul PC di IK0LYL (1.10.0 di prova, FTDX-10, FT8 30 m, 8 GB, 4 core): nbmodes.exe 666 MB in uso e 1003 MB impegnata, decoder 54/117 MB.

## La causa: la cascata su GPU, con il driver di IK0LYL

Il registro verboso di IK0LYL (1.9.0, 16/12 16:22 → 17/12, Intel UHD Graphics; letto su copia) lo mostra:

- con la cascata disegnata dalla GPU (OpenGL), «programma» cresce di **circa 35 MB a periodo** (2,3 MB/s), senza fermarsi;
- la memoria impegnata arriva a 5,8 GB (picco della sessione 10,4 GB), quella in uso a 2,2 GB;
- la ferma solo il cane da guardia della RAM (`MainWindow::nbmRamWatchdog`): con meno di 500 MB liberi nel PC la cascata passa alla CPU («NBM waterfall: … -> CPU») e la memoria torna a 150-250 MB;
- dopo 60 s con più di 800 MB liberi si torna alla GPU e si ricomincia: 185 passaggi in una notte, cioè ogni 10-15 minuti, con il PC sempre a corto di RAM.

La foto (666 MB in uso, 1003 MB impegnata) è un punto qualunque di questa salita.

Sul PC di IC8TEM (Intel HD 630) la stessa cascata su GPU **resta piatta**:

- programma intero con decodifiche, 6 minuti: in uso 249 → 251 MB, impegnata 401 MB;
- programma minimo (QOpenGLWidget con pixmap di 2048 px che scorrono, anche con ridimensionamenti ogni 0,5 s): piatto.

La causa quindi è nel driver della scheda di IK0LYL, non nel disegno: qui non si riproduce. In «Auto» la GPU si usa da 6 GB di RAM in su (voce 160), quindi riguarda i PC da 6-8 GB e oltre.

## La correzione: guardia della memoria con la cascata su GPU

`widgets/NbmGpuLeakGuard.hpp`, chiamata da `MainWindow::nbmRamWatchdog` ogni 10 s (memoria impegnata del solo programma, `nbm::ownCommitMB`). Non cerca la causa: guarda la velocità di crescita, non il totale, così le sessioni lunghe non la fanno scattare.

Scatta in due casi:

1. **crescita**: almeno 250 MB sopra il minimo degli ultimi 10 minuti, per 60 s di fila (cioè una crescita di almeno 25 MB al minuto). Il primo minuto dopo l'accensione della GPU non conta;
2. **prova al rilascio**: il cane da guardia della RAM spegne la GPU e nei 40 s seguenti la memoria impegnata scende di almeno 300 MB. Copre i PC con poca RAM libera e le perdite più lente. La memoria si legge prima di distruggere la vista OpenGL.

Quando scatta:

- la cascata passa alla CPU (come WSJT-X) fino alla chiusura del programma;
- nel registro c'è una riga «NBM waterfall: memoria impegnata cresciuta di … MB …»;
- nella barra di stato compare un messaggio;
- in «Auto» si ricorda la scheda per 7 giorni (`NBM/GpuLeakCard` = «scheda|data»): nelle sessioni dopo la cascata parte già dalla CPU, con il motivo scritto nel registro e nella finestra del PC (Vista › Disegno di waterfall e spettro resta su «Automatico»).

Dopo 7 giorni (IC8TEM, 18/12; prima 30) si riprova, perché un driver nuovo può averla corretta. «Sempre con la GPU» scelto dal menu toglie il ricordo e riaccende la guardia.

Le crescite legittime restano sotto la soglia:

- aggiornamento completo di CALL3: picco di circa 150 MB per pochi secondi, +80 MB che restano;
- verifica di CALL3: 125-165 MB;
- database della fase tardiva: circa 11 MB;
- storico dei pannelli: decine di MB in ore.

Prove:

- `test_nbm_gpu_leak_guard`: 14 casi PASS. Fra questi: la perdita di IK0LYL, una perdita più lenta, +17 MB l'ora per 24 ore (non scatta), picchi di 450 MB per 50 s (non scattano), crescite giuste a gradini, prova al rilascio anche nell'ordine di MainWindow, spegnimento senza perdita;
- nel programma vero, `--test-mode` con `NBM_TEST_GPU_LEAK=23` (la perdita di IK0LYL simulata; comando tolto l'1/1 con la voce 886, A13):
  - GPU accesa alle 17:39:08, scatto alle 17:43:15 con +414 MB, cascata alla CPU;
  - la memoria torna da 953 a 392 MB impegnati (244 in uso) e resta piatta;
  - nel .ini `GpuLeakCard=Intel(R) HD Graphics 630|2026-12-17`;
  - la sessione dopo parte dalla CPU con il motivo giusto.
- binario finale (con la prova al rilascio corretta dalla revisione): scatto dopo 3 min 57 s con +393 MB, memoria da 956 a 396 MB impegnati;
- cascata su GPU senza perdita per 10 minuti: nessuno scatto. Uso 249-258 MB, impegnata 401-409 MB, anche con il picco di +173 MB a 9 minuti (scrittura di CALL3), che dura meno di un minuto.

Limiti:

- una perdita sotto i 25 MB al minuto si ferma solo quando la RAM libera del PC scende sotto 500 MB (prova al rilascio);
- un lavoro grosso del programma che finisce nei 40 s dopo uno spegnimento per poca RAM (per esempio l'import di un log molto grande) sembrerebbe una perdita: costa al più la cascata alla CPU;
- su Linux la guardia è spenta (`ownCommitMB` = -1): resta il cane da guardia della RAM come prima.

## Chi pesa quanto (rel1100 174f93bef, FT8 con WAV, 5 minuti, i7 di IC8TEM)

Pacchetto `p481` (copia di exe e DLL), `--test-mode`, cascata alla CPU salvo dove scritto. Valori della GUI (nbmodes.exe) in MB, in uso / impegnata.

| Caso | GUI | Decoder |
|---|---|---|
| senza CALL3 | 158 / 331 | 89 / 250 |
| CALL3 piccolo (5.000 righe) | 156 / 331 | 90 / 250 |
| CALL3 di serie (1.324.017 righe, 1.267.272 voci nell'indice) | 198 / 373 | 89 / 250 |
| CALL3 di serie, cascata su GPU | 251 / 401 | 93 / 252 |

Mappa della memoria della GUI (strumento `mappa.exe` nella scratchpad: VirtualQueryEx + QueryWorkingSetEx), CALL3 di serie, CPU:

| Parte | Impegnata | In uso |
|---|---|---|
| exe e DLL (nbmodes.exe 82/15, Qt 18/10, hamlib 12/2,5, fftw 4/2,4…) | 276 | 66 |
| heap | 55 | 52 |
| blocchi privati ≥ 1 MB | 247 | 74 |
| file mappati | 119 | 5 |

- **CALL3 grande: +41 MB** in uso e in impegnata. Si compone così:
  - indice `Call3Index`: un blocco di 19,3 MB, 16 byte per nominativo. È già compatto: niente QString per voce;
  - database della fase tardiva: un blocco di 10,1 MB, vettore di hash (voce 390 A1);
  - circa 11 MB di heap.

  Un altro taglio (12 byte per voce, oppure un solo vettore per indice e fase tardiva) varrebbe 5-10 MB: non serve per l'obiettivo.
- **Cascata su GPU: +53 MB** in uso: DLL del driver +18, file mappati +12, heap +8, blocchi +13. Senza la perdita.
- **Blocchi grandi impegnati ma quasi non usati**: 46 + 41 + 33 + 22 + 22 MB. Sono i buffer audio `d2` per 1800 s e le copie del decoder (voce 390 A9): pesano sull'impegnata, non sulla RAM in uso.
- **Spettro e display MS**: i pixmap della cascata (2048 × altezza × 4 byte, pochi MB) restano anche a finestra nascosta; il display MS esiste solo nei modi MS. Differenza di pochi MB, non misurata a parte.
- **Obiettivo «meno di 300 MB in uso con il CALL3 grande»**: senza la perdita è già raggiunto, 198 MB con la CPU e 251 con la GPU.

## Nel tempo (30 minuti)

rel1100, CALL3 di serie, cascata alla CPU, FT8 con WAV (3274 righe in ALL.TXT):

- GUI da 200/373 a 210/384 MB: **+11 MB in uso e +12 MB impegnata in 30 minuti**, cioè circa 22 MB l'ora, come nella corsa di 45 minuti della voce 390. Lo heap passa da 55 a 67 MB; la causa più probabile è lo storico dei pannelli (A14), che si ferma a 5000 righe per pannello;
- picchi brevi ogni 10 minuti: +167 MB impegnati a 9 minuti (scritture di CALL3 e locatori, G7/T1) e +40 MB a 19 e 29 minuti. Durano meno di un minuto: la guardia non li conta, perché vuole 60 s di fila;
- decoder piatto (92/251 MB).

Niente cresce senza limite in questi 30 minuti. Lo storico dei pannelli ha il suo tetto: al ritmo di questa prova (3274 righe in 30 minuti) un pannello che riceve tutte le righe arriva a 5000 righe dopo circa 45 minuti. Non ho verificato con una corsa più lunga che la crescita poi si fermi.

## A14 e A9, decise da IC8TEM (17/12 sera)

**A14**, IC8TEM: «Sì, 2000 righe sui 4 GB».
- Sui PC con meno di 5000 MB di RAM i pannelli delle decodifiche tengono 2000 righe, sopra 5000. Un PC da 4 GB dice 3,2-3,9 GB, uno da 6 GB circa 5,9.
- Il numero lo fissa `main ()` prima di creare la finestra (`DisplayText::setNbmMaxLines`, `widgets/NbmPanelLines.hpp`); nel registro: «Pannelli delle decodifiche: al massimo N righe».
- Prova `test_displaytext` (panelLinesFollowRam).

**A9**, IC8TEM: «Sì, stasera».
- Prima: `dec_data` (48 MB) e l'area del produttore dell'audio (43 MB per sorgente: Detector, TCI) erano impegnate tutte all'avvio (`VirtualAlloc` con `MEM_COMMIT`). Le pagine non toccate non stavano in RAM, ma contavano nella memoria impegnata, quella del «1003 MB impegnata» della foto di IK0LYL.
- Ora (`DecDataMutex.cpp`, `NbmLazyAlloc.hpp`): solo `MEM_RESERVE`. Un gestore delle eccezioni (`AddVectoredExceptionHandler`, da Windows XP) impegna a pezzi da 1 MB la parte che il programma legge o scrive la prima volta, in C++ come nel Fortran, e l'accesso riparte. Le altre violazioni d'accesso non le tocca: il programma cade come prima.
- Gli azzeramenti a inizio periodo saltano le pagine mai impegnate (sono già a zero): stesso risultato, nessuna pagina nuova.
- Il kernel non passa dal gestore: un'API di sistema (ReadFile, WriteFile, fwrite, buffer audio) su pagine mai toccate fallirebbe. Oggi nessun punto lo fa: si copia sempre in un buffer proprio prima (controllato nella revisione: salvataggio WAV, caricamento WAV, memoria condivisa del decoder, Detector, TCI, routine Fortran della GUI). Avviso scritto accanto a `dec_data_t` e `ReceiveAudioStaging`.
- Memoria impegnata esaurita: prima cadeva all'avvio con `bad_alloc`, ora al primo pezzo che manca con l'eccezione 0xC000012D, e il rapporto di crash scrive «memoria impegnata esaurita».
- Ritorno a prima, sul campo o col debugger: variabile d'ambiente `NBM_LAZY_COMMIT=0`.
- Le pagine impegnate restano fino alla chiusura: dopo un modo da 1800 s (FST4W-1800) l'impegnata resta quella di prima della voce. Il processo decoder non cambia.

Revisione avversaria severa. Non ha trovato percorsi nuovi verso un crash. Correzioni fatte dopo:
- il Detector nasce con 1800 s e il primo `reset` impegnava subito 41 MB: niente più impegno esplicito, solo al primo uso;
- primo blocco con 1800 s: la GUI scriveva zeri su 43 MB; ora `lazy_zero` tocca solo le pagine impegnate;
- memoria esaurita riconoscibile (0xC000012D);
- misura arrotondata alla pagina;
- base e misura lette una volta sola;
- al massimo 8 ripetizioni dello stesso indirizzo;
- `NBM_LAZY_COMMIT=0`.

Prova `test_nbm_lazy_alloc`, 13 casi:
- accessi oltre la parte impegnata e alla fine dell'area;
- otto thread insieme;
- regola del kernel;
- azzeramento che non impegna;
- posti della tabella riusati;
- produttore e consumatore con il Detector appena nato a 1800 s.

A parte:
- una violazione d'accesso fuori dalle aree fa cadere il programma come prima;
- con un limite di 96 MB al processo il programma si ferma con 0xC000012D.

Banco nel programma vero (`--test-mode`, registrazioni d'esempio sul CABLE, 4-8 minuti per caso; GUI, MB in uso / impegnata):

| Modo | Prima (rel1100 f6c4fabf2) | Dopo | Decodifiche |
|---|---|---|---|
| FT8 | 161 / 336 | 162 / 257 | 433 / 429 righe; differenze 22/17 messaggi, meno di due prove dello stesso exe (44/35) |
| FT4 | 131 / 307 | 132 / 228 | 232 / 224 righe, stessi 17 messaggi |
| Q65-30A | 123 / 211 | 124 / 132 | nessuna (registrazioni d'esempio) |
| JT65B | 150 / 326 | 150 / 246 | nessuna (registrazioni d'esempio) |
| MSK144 | 135 / 235 | 136 / 154 | 19 / 15 righe, stessi 3 messaggi |
| FSK441 | 169 / 209 | 134 / 140 | silenzio |
| WSPR | 129 / 214 | 129 / 138 | nessuna in ALL.TXT |

Decoder uguale. Nessun crash.

## Secondo giro CPU/GPU/RAM (18/12 notte): 1.10.0 contro rel1100 completa

Confronto:
- 1.10.0: copia di `wsjtx-build-1100`;
- rel1100: 86ba3c4d8 con A14 e A9, ramo `claude/v481-a14-a9`.

Condizioni della prova:
- 2 core (affinità, `OMP_NUM_THREADS=2`), come la voce 462;
- `--test-mode`, registrazioni d'esempio sul CABLE, 60 s di riscaldamento e 300 s di misura (FT8 10 minuti: 600 s);
- fase tardiva spenta in tutte e due le versioni: la 1.10.0 non ha la correzione della 484 e il suo WAV tardivo finirebbe nel NBMODES in aria. Verificato: nessuna riga (L) e nessun file nuovo nella cartella comune.

Valori della GUI (nbmodes.exe): CPU in % di un core, memoria in MB.

| Caso | CPU GUI | CPU decoder | in uso GUI | impegnata GUI | fine decodifica dopo il periodo | righe |
|---|---|---|---|---|---|---|
| FT8 a riposo, senza audio | 1,2 → 1,0 | 0,1 → 0,1 | 122 → 122 | 211 → 131 | — | 0 → 0 |
| FT8 vista normale (2 corse alternate, PC più calmo) | 2,0 / 1,8 → 2,0 / 1,7 | 17,7 / 14,9 → 17,3 / 15,0 | 122-125 → 126 | 211-212 → 133 | 3,0 / 2,1 → 2,5 / 1,9 s | 509 / 503 → 502 / 503 |
| FT8 vista compatta | 2,1 → 1,5 | 18,1 → 27,1 (PC al 100%) | 170 → 127 | 212 → 134 | 5,6 → 4,9 s | 479 → 522 |
| FT8 10 minuti | 2,5 → 2,4 | 13,5 → 16,0 | 168 → 125 | 213 → 135 | 4,9 → 2,9 s | 958 → 1007 |
| FT8 cascata su GPU | 2,4 → 2,8 | 31,1 → 15,0 | 177 → 179 | 239 → 161 | 4,1 → 2,2 s | 528 → 509 |
| FT4 | 2,4 → 2,2 | 2,3 → 2,1 | 123 → 125 | 211 → 133 | 5,8 → 5,5 s | 280 → 269 |
| Q65-30A | 1,1 → 1,0 | 5,1 → 7,0 | 122 → 124 | 210 → 132 | 4,9 → 2,2 s | 0 → 0 |
| MSK144, ping densi (corse del profilo) | 132,6 → 140,7 | 0,1 → 0,1 | 135 → 138 | 235 → 151 | — | 25 → 28 |
| FT8 con la fase tardiva accesa (solo la nuova) | — → 7,9 (picco 94) | — → 17,7 | — → 165 | — → 257 | — → 2,6 s | — → 510 |

Risultato:
- **Nessun peggioramento di CPU.** Le differenze del decoder FT8 nel primo giro (compatta +50%, GPU −50%) erano rumore: il PC era al 98-100% per le compilazioni delle altre sessioni. Le due corse alternate con il PC più calmo danno valori uguali.
- **MSK144:** nel primo giro la nuova era al 160% contro il 53% della 1.10.0. Rifatte le due corse con il profilo delle pile (campiona2, 150 s), le due versioni hanno lo stesso profilo funzione per funzione: `MainWindow::nbmPingPick` → `nbm_msk144_pick_` → `msk144sync_` / `msk144_freq_search_` (60%), `tweak1_` (20%), cioè la decodifica dei ping del display MS. Questa c'era già nella 1.10.0 (voce 462, punto 1; la 473 non l'ha cambiata). Il 53% era una corsa in cui la 1.10.0 aveva preso solo 3 ping. Costo alto, ma non nuovo. Resta una proposta per i PC a 2 core, perché cambia le decodifiche: decodifica automatica del ping con meno profondità o senza ricerca di frequenza larga.
- **Memoria impegnata della GUI:** da −78 a −80 MB in ogni caso (A9). Memoria in uso uguale o più bassa (FT8 compatta e FT8 10 minuti −43 MB).
- **Fine della decodifica dopo il periodo:** prima in quasi tutti i casi.
- **Fase tardiva accesa:** +122 MB di impegnata e +40 MB in uso per il motore MSHV, CPU della GUI al 7,9% di media con picchi al 94% di un core alla fine del periodo. Senza confronto con la 1.10.0, per il motivo detto sopra.

## Proposte (decide IC8TEM)

- CALL3: un solo vettore di hash per l'indice e la fase tardiva, 5-10 MB.
- MSK144 sui PC a 2 core: decodifica automatica del ping del display MS più leggera (meno profondità, ricerca di frequenza stretta); oggi 130-140% di un core con i ping densi, come nella 1.10.0. Cambia le decodifiche.
