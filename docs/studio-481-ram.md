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
- in «Auto» si ricorda la scheda per 30 giorni (`NBM/GpuLeakCard` = «scheda|data»): nelle sessioni dopo la cascata parte già dalla CPU, con il motivo scritto nel registro e nella finestra del PC (Vista › Disegno di waterfall e spettro resta su «Automatico»).

Dopo 30 giorni si riprova, perché un driver nuovo può averla corretta. «Sempre con la GPU» scelto dal menu toglie il ricordo e riaccende la guardia.

Le crescite legittime restano sotto la soglia:

- aggiornamento completo di CALL3: picco di circa 150 MB per pochi secondi, +80 MB che restano;
- verifica di CALL3: 125-165 MB;
- database della fase tardiva: circa 11 MB;
- storico dei pannelli: decine di MB in ore.

Prove:

- `test_nbm_gpu_leak_guard`: 14 casi PASS. Fra questi: la perdita di IK0LYL, una perdita più lenta, +17 MB l'ora per 24 ore (non scatta), picchi di 450 MB per 50 s (non scattano), crescite giuste a gradini, prova al rilascio anche nell'ordine di MainWindow, spegnimento senza perdita;
- nel programma vero, `--test-mode` con `NBM_TEST_GPU_LEAK=23` (la perdita di IK0LYL simulata):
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

## Proposte (decide IC8TEM)

- **A14 (voce 390)**: storico dei pannelli più corto sui PC fino a 4 GB, `widgets/displaytext.cpp:166` (oggi 5000 righe). Lo storico si accorcia: cambia quello che l'operatore può scorrere.
- CALL3: un solo vettore di hash per l'indice e la fase tardiva, 5-10 MB.
- A9 (voce 390): `d2` impegnato solo per il periodo del modo, −90/−140 MB di impegnata; rischio medio.
