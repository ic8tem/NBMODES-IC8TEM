# NBMODES-IC8TEM

**Italiano** · [English](#english)

NBMODES-IC8TEM è un programma per i modi digitali a banda stretta del radioamatore (FT8, FT4, Q65, MSK144, FSK441, JT65, WSPR e altri), a cura di **Costantino Cerrotta • IC8TEM**.

> **Versione 1.13.0.** Si scarica dalla pagina [Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases): Windows 64 bit (anche Windows 7 SP1), Windows 32 bit, macOS (Apple Silicon e Intel) e Linux (deb, AppImage, Arch). I pacchetti diversi da Windows 64 bit arrivano appena compilati e vanno ancora provati.
>
> **Q65 e JT65** ci sono ma sono spenti di serie, perché non ancora collaudati in aria: si sbloccano dopo un avviso. Chi vuole collaborare può scrivere a ic8tem@gmail.com o sostenere il progetto su [Ko-fi](https://ko-fi.com/ic8tem).

## Versione modificata di WSJT-X

NBMODES-IC8TEM è **basato su WSJT-X 3.3.0-beta8** (Joe Taylor K1JT e WSJT Development Group) ed è una sua **versione modificata**, sviluppata da IC8TEM **dal 26 novembre 2026**.

- **Non è il WSJT-X ufficiale** e non è approvato né supportato dal WSJT Development Team. I problemi di questa versione vanno segnalati a IC8TEM, **non** agli autori di WSJT-X.
- WSJT-X™, MAP65™ e QMAP™ sono marchi del WSJT Development Team (vedi [TRADEMARK.md](TRADEMARK.md)). Per questo il programma, gli eseguibili (`nbmodes`, `nbmodes-decoder`, `nbmodes-wsprd`) e l'installatore hanno il nome NBMODES-IC8TEM.
- Le modifiche principali sono descritte in [docs/REQUISITI-IC8TEM.md](docs/REQUISITI-IC8TEM.md) e nelle note di ogni versione. Nel sorgente le parti nuove o modificate sono segnate con `NBMODES-IC8TEM` (o `NBMODES`).
- Il README originale di WSJT-X è conservato in [README.WSJT-X.md](README.WSJT-X.md).
- Le installazioni di NBMODES-IC8TEM **non** sono firmate con il certificato del progetto WSJT-X (SignPath): quella firma riguarda solo le release ufficiali di WSJT-X.

## Licenza

NBMODES-IC8TEM è software libero distribuito con la **GNU General Public License versione 3** (vedi [COPYING](COPYING)), come WSJT-X da cui deriva. Ogni versione pubblicata viene compilata da GitHub Actions a partire dal sorgente di questo repository, che resta disponibile per ogni versione. Nessuna garanzia.

- WSJT-X — Copyright © 2001-2026 Joe Taylor K1JT, Bill Somerville G4WJS e WSJT Development Group — GPLv3.
- Modifiche e parti nuove — Copyright © 2026 Costantino Cerrotta IC8TEM — GPLv3.

## Codici di altri programmi

| Che cosa | Da | Licenza | Uso |
|---|---|---|---|
| Base del programma, decoder ed encoder | WSJT-X 3.3.0-beta8 — K1JT e WSJT Development Group — <https://github.com/WSJTX/wsjtx> | GPLv3 | base |
| Decoder FT8 multithread (`lib/ft8var`) | JTDX — UA3DJY, ES1JA e team JTDX — <https://sourceforge.net/projects/jtdx/> | GPLv3 | già nella beta8 |
| Codice LDPC(174,91) e CRC-14 del protocollo FT8 | Steve Franke K9AN e Joe Taylor K1JT («The FT4 and FT8 Communication Protocols», QEX) | — | codice del protocollo, invariato |
| Decoder LDPC BP e OSD (`lib/ft8/`, `lib/ft8var/`) | WSJT-X (K9AN, K1JT) e varianti JTDX (UA3DJY) | GPLv3 | già nella beta8 |
| superldpc, passaggio LDPC in più per FT8 (`lib/superldpc`) | Decodium 4.0 Core Shannon — <https://github.com/iu8lmc/Decodium-4.0-Core-Shannon>. Decoder scritto da Martino Merola IU8LMC (da agosto 2026 come «fastldpc», rinominato il 17/09; revisioni del 17/11; versione SSE2 il 25/11). Di Salvatore Raccampo 9H1SR, manutentore di Decodium con IU8LMC: unità AVX2 separata con ricaduta sul decoder generico e versione NEON per ARM64 (Decodium 1.0.599), correzione del crash sulle CPU senza AVX2 (1.0.638 e 1.0.1009). Codice LDPC(174,91), CRC-14 e decoder BP+OSD di partenza: Steve Franke K9AN, Bill Somerville G4WJS e Joe Taylor K1JT (WSJT-X, QEX 2020); ricerca a coppie modellata su `osd174_91` di WSJT-X; tabelle verificate bit per bit su `constants.c` di ft8_lib (Karlis Goba YL3JG, MIT) | GPLv3 | file copiati, vedi `lib/superldpc/ORIGINE.txt`; adattamento a NBMODES (scelta AVX2/SSE2, innesto nel decoder multithread, controllo di coerenza AP) di IC8TEM |
| Fase tardiva FT8/FT4, terza fonte (`decodium/nbmodes-decodium.exe`) | Decodium 4.0 Core Shannon — Martino Merola IU8LMC e Salvatore Raccampo 9H1SR — <https://github.com/iu8lmc/Decodium-4.0-Core-Shannon>, commit 94c6f44 | GPLv3 | programma `jt9` compilato a parte con Qt6 dalla CI, con la piccola modifica di `tools/decodium-jt9-patch.py` (symspec_ su symspec_update, decodedtext.cpp nel bersaglio); eseguito come processo separato |
| Recupero del drift FT8/FT4 (`lib/nbm_ftdrift.hpp`, `lib/nbm_ft8drift.cpp`) | MadModem — Lucian-Ioan Papadopol IZ6NNH — <https://github.com/l-papadopol/MM> | GPLv3 | algoritmo, parametri e routine DSP portati; grazie a IZ6NNH anche per la condivisione di idee |
| Display meteor scatter, noise blanker, importazione delle impostazioni; decoder e generatori dei modi JTMS, FSK441, FSK315, ISCAT, JT6M e decoder FT8/FT4 per i canali SDR (`mshv/`) | MSHV — Hrisimir Hristov LZ2HV — <https://sourceforge.net/projects/mshv/>; MSHV-IC8TEM — <https://github.com/ic8tem/MSHV-IC8TEM> | GPLv3 | codice copiato (vedi `mshv/LEGGIMI.md`, `mshv/COPYING-MSHV.txt`) e comportamento ripresi |
| Lettura dell'I/Q dell'IC-7610 dalla porta [USB 2] (`Audio/NbmSdrIcomD3xx.cpp`) | ic7610ftdi — Christoph Berg DF7CB — <https://github.com/df7cb/ic7610ftdi> | MIT | protocollo ripreso |
| Controllo delle radio | Hamlib — The Hamlib Group — <https://hamlib.github.io> | LGPL 2.1 o successiva | libreria |
| Grafici | QCustomPlot — Emanuel Eichhammer | GPLv3 | già in WSJT-X |
| Funzioni della Caccia W&P+ (Pounce, coda di priorità, Auto CQ/Auto Answer, Auto Call Next, RR73 rapido) | WSJT-Z — SQ9FVE e collaboratori (SpudGunMan, sblanchard, alanmimms) — <https://github.com/sq9fve/wsjt-z>; idee anche di F5UKW | GPLv3 | funzioni studiate e riscritte per NBMODES (`widgets/NbmHunt.*`) |
| Comportamenti di JTDX (colori e filtri delle decodifiche, regole dell'auto-sequenza, notifiche, TCI robusto, importazione delle impostazioni) | JTDX — UA3DJY, ES1JA e team JTDX; JTDX-VU di VU2CPL | GPLv3 | comportamento ripreso e riscritto per NBMODES (nessun file copiato) |
| Funzioni di base e idee | mshv-macos-port e jtdx-vu — Manoj Kumar R VU2CPL | GPLv3 | idee riprese |
| Strumenti contro il rumore dell'MSK144 (`mshv/HvDecoderMs/hvmsknoise.h`) | blanker a predizione lineare: `alt_noise_blanking()` del firmware UHSDR (mcHF) — Michael Wild DL2FW; blanker d'impulsi: idea del NB2 di WDSP — Warren Pratt NR0V | GPLv3; GPLv2 o successiva | port del codice di DL2FW (doppia precisione, C++ semplice, soglia robusta) e idea di NR0V, in MSHV-IC8TEM |
| Filtri della riga «Segnale»: NB2 (impulsi, «con e senza», FT8, FT4, Q65 e MSK144) e ZAP (portanti fisse, MSK144) (`lib/nbm_blank.f90`, `lib/ft8_decode.f90`, `lib/nbm_mscleaner.*`) | NB2: noise blanker NB2 di WDSP — Warren Pratt NR0V; secondo passaggio «con e senza»: MSHV-IC8TEM di IC8TEM (su MSHV di LZ2HV); riparazione a predizione lineare facoltativa: blanker di UHSDR — Michael Wild DL2FW. ZAP: lo ZAP del vecchio WSJT — Joe Taylor K1JT e WSJT Development Group | GPLv2 o successiva (WDSP); GPLv3 | solo idee, codice scritto per NBMODES (voce 467) |
| Collegamento di rete alle radio Icom (`Audio/NbmIcomLan.*`) | protocollo come documentato da wfview (W6EL, M0VSE e collaboratori, GPLv3) e kappanhang (HA2NON, MIT) | — | nucleo da MSHV-IC8TEM di IC8TEM, nessun codice copiato |
| Noise blanker «smart» sull'I/Q dell'SDR (`Audio/NbmSmartBlanker.hpp`) | idea del blanker di Linrad — Leif Åsbrink SM5BSZ | — | solo l'idea, codice scritto per NBMODES |
| Funzioni della banda larga e dell'SDR (voci 392-394: pausa delle decodifiche SDR in TX, correzione ppm, soglia del blanker, colori e avvisi, server cluster DX, UDP e ALL_WIDE, uscita I/Q per QMAP/MAP65, con la finestra della voce 565; `Audio/NbmSdrCal.hpp`, `Audio/NbmIqOut.hpp`, `widgets/NbmMap65Window.*`, `widgets/NbmWideWatch.*`, `widgets/NbmWideFeeds.hpp`, `widgets/NbmSpotFormat.hpp`, `widgets/NbmWideModes.hpp`) | JTSkimmer — Alex Shovkoplyas VE3NEA — <https://github.com/VE3NEA/JTSkimmer> | GPLv3 | idee riscritte in C++, nessuna riga copiata |
| FSK441: somma dei ping deboli e vincolo del QSO (voce 150, ramo non ancora unito) | FSK441-PLUS — Nythbran23 / GW4WND — <https://github.com/Nythbran23/FSK441-PLUS> | MIT | idee riscritte in C++, nessuna riga copiata |
| Invio a Club Log più accorto (voce 152, ramo non ancora unito) | Club Log Universal Listener — IK2JUB — <https://github.com/ik2jub/Club-Log-Universal-Listener> | MIT | idee riscritte, nessuna riga copiata |
| Tema scuro di base (`contrib/QDarkStyleSheet`) | QDarkStyleSheet — Colin Duquesnoy e collaboratori | MIT (immagini CC-BY 4.0) | già in WSJT-X |
| Caratteri Inter (`fonts/`) | Inter — The Inter Project Authors (Rasmus Andersson) | SIL Open Font License 1.1 (vedi `fonts/LICENSE-Inter.txt`) | caratteri inclusi |
| Calcolo FFT | FFTW — Matteo Frigo e Steven G. Johnson | GPLv2 o successiva | libreria |
| Interfaccia grafica | Qt 5.15 — The Qt Company | LGPLv3 | libreria |
| Traduzioni di Qt (`translations/qtbase/`) | qttranslations 5.15 — The Qt Company e traduttori | LGPLv3 / GPLv2+ (vedi `translations/qtbase/LEGGIMI.md`) | file copiati |
| Librerie di supporto | Boost | Boost Software License 1.0 (vedi `doc/BOOST-LICENSE.txt`) | libreria |

## Ricevitori SDR

NBMODES-IC8TEM può ricevere da un SDR al posto della scheda audio (la trasmissione resta sulla radio). Due strade:

- **SDR comandati direttamente da NBMODES-IC8TEM**: SDRplay RSP (tutta la famiglia), Icom IC-7610 dalla porta I/Q [USB 2], SDR con flusso I/Q via TCI (ExpertSDR, SunSDR), DLL ExtIO **a 32 e a 64 bit** (la versione a 64 bit apre quelle a 32 bit con un suo piccolo programma ponte, `nbm-extio32.exe`; la versione a 32 bit solo quelle a 32 bit), file WAV I/Q.
- **MAP65 e QMAP da questi ricevitori**: *Strumenti › MAP65 / QMAP dall'SDR…*, senza Linrad (tabella in [docs/MAP65-QMAP-DA-SDR.md](docs/MAP65-QMAP-DA-SDR.md)).
- **Tutti gli altri SDR tramite SDRangel** (F4EXB, <https://github.com/f4exb/sdrangel>, GPLv3): programma separato, **non incluso**, che NBMODES-IC8TEM comanda con la sua API e da cui riceve il segnale (in preparazione). SDRangel non carica le DLL ExtIO.

Librerie e driver dei costruttori **non inclusi** in NBMODES-IC8TEM, da installare dai siti dei costruttori e caricati solo se presenti: API SDRplay (licenza SDRplay, <https://www.sdrplay.com/api/>), FTD3XX.dll classica a 64 bit di FTDI, DLL ExtIO dei rispettivi autori. Per l'IC-7610 dalla 1.12.0 sono inclusi, con le loro licenze, il pacchetto USB I/Q di Icom e la FTD3XXWU.dll di FTDI su Windows e la libftd3xx.so di FTDI su Linux x86 ([contrib/drivers/LEGGIMI.md](contrib/drivers/LEGGIMI.md)). Elenco degli apparecchi e della strada per ciascuno: [docs/CENSIMENTO-RICEVITORI.md](docs/CENSIMENTO-RICEVITORI.md).

**Dati scaricati o inclusi:** CALL3.TXT (WSJT-X Improved DG2YCB, W7GJ, JTDX), ALLCALL7.TXT (JTDX, già in WSJT-X), cty.dat (AD1C, vedi `cty.dat_copyright.txt`), state_data.bin con gli stati USA per locatore (team JTDX, <https://sourceforge.net/projects/jtdx/files/>), elenco utenti LoTW (ARRL), locatori G7VRD, report PSKReporter (N1DQ). Letti dai file di LIVETROPOVHF, se c'è: quote del terreno Copernicus GLO-30 (« produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved ») e profili GFS (NOAA, pubblico dominio) nel formato di Open-Meteo (« Weather data by Open-Meteo.com », CC BY 4.0). Restano dei rispettivi autori.

**Servizi in rete usati (non inclusi):** PSKReporter (N1DQ), Club Log, QRZ.com, HamQTH, DX Summit, cluster DM4X e altri DX cluster, chat ON4KST, LoTW ed eQSL, dati degli aerei di airplanes.live e OpenSky, calendario delle DXpedition DXCAL di KK7DS (dagli annunci NG3K ADXO). Ognuno ha le sue condizioni d'uso.

**Tutto il resto è lavoro di IC8TEM** (scritto con l'aiuto di Claude, Anthropic): Multi Answer a slot simultanei, fase tardiva, Caccia W&P+, viste e disposizioni, filtri, TCI, temi, ricezione da SDR, FT8 Activity, Hound automatico, aggancio e molto altro. Nel sorgente le parti di IC8TEM sono segnate `NBMODES-IC8TEM` o `IC8TEM`. L'elenco completo, file per file, con le licenze e il confronto con le condizioni sull'uso dei nomi FT8 e FT4: [docs/PROVENIENZA.md](docs/PROVENIENZA.md).

Se trovi un tuo lavoro qui senza il giusto riconoscimento, scrivi a IC8TEM: verrà corretto.

## Ringraziamenti

Un grazie speciale ai tester IK0NHT (Pierluigi, ex IU0DHV) · IK7FPV (Giuseppe) · IW2DNI (Johan) · IZ7NLJ (Fabio).

Grazie anche a IU2SLB (Davide) · DK5EW (Erwin) · IW1DQS (Davide) · IU1TKT (Tamara) · IZ0JNY (Ivan) · IU6PPX (Cristian) · IT9FTP (Giuseppe) · IZ8DSX (Luigi) · IU5HIU (Simona, prove e programmi su Linux) · IC8FAX (Giacobbe) · IU8RYQ (Claudio) · IU1DOF (Mario) · IK0CHU (Mauro) · IK3BNO (Ermanno) · IK5AEQ (Luca) · IZ0BTV (Simone) · IK3JLT (Angelo) · IZ7AUH (Francesco) · IT9RWB (Carmelo) · IU1MJS (Maurizio) · IV3DXW (Claudio) · IW1ACL (Paolo) · IZ1DNQ (Fabrizio) · IK0LYL (Gaetano) · IU8MHG (Gianni) · IK2JUG (Stefano) · IT9SVJ (Salvo) · IZ8EDJ (Oreste) · IZ5MMT (Luca) · I2SVA · DV6YDG (Rick) · IZ1KGY (Carlo) · I5MZY (Massimo) · CE3SX (Felipe), e a tutti i radioamatori che provano le versioni di prova e mandano i loro registri.

Filtri della riga «Segnale» (voce 467; solo idee, codice scritto per NBMODES): **NB2**, il blanker che azzera gli impulsi, segue il noise blanker NB2 di WDSP di Warren Pratt, NR0V (GPLv2 o successiva), con il secondo passaggio «con e senza» di MSHV-IC8TEM (IC8TEM, su MSHV di LZ2HV) e la riparazione a predizione lineare, facoltativa, come nel blanker di UHSDR di Michael Wild, DL2FW (GPLv3); **ZAP**, che toglie le portanti fisse, segue lo ZAP del vecchio WSJT di Joe Taylor, K1JT, e del WSJT Development Group.

Idee per singole voci (solo idee, codice scritto da capo): Hristo, LZ2HV (Multi Answer a slot simultanei: idea uguale a quella di MSHV), F5UKW (Caccia W&P+, con le idee di WSJT-Z), VU3EXH (TX nel buco libero, maschera delle portanti fisse), F4NJU (tratta aperta, DXCC non confermati), SQ5WBW (ascolto a rotazione delle bande), KF0OZX (controllo della stazione), WA1HCO (blocco della TX fra istanze), KK7GWY (pacchetto per l'assistenza, spot POTA), JK1VUZ (FTX-1 con due NBMODES, solo manuale), PA1HD (QO-100: frequenza RX esatta nel log, frequenza TX nella finestra Log QSO). Dettagli in [docs/PROVENIENZA.md](docs/PROVENIENZA.md). Chi prova, segnala o propone, con ruolo e voci: [docs/COLLABORATORI.md](docs/COLLABORATORI.md).

## Contatti

ccerrotta@gmail.com · ic8tem@gmail.com · [qrz.com/db/ic8tem](https://www.qrz.com/db/ic8tem) · [ko-fi.com/ic8tem](https://ko-fi.com/ic8tem)

---

<a id="english"></a>
## English

NBMODES-IC8TEM is a program for narrow-band amateur radio digital modes (FT8, FT4, Q65, MSK144, FSK441, JT65, WSPR and more), by **Costantino Cerrotta • IC8TEM**.

> **Version 1.13.0.** Download it from the [Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases) page: Windows 64-bit (Windows 7 SP1 too), Windows 32-bit, macOS (Apple Silicon and Intel) and Linux (deb, AppImage, Arch). The packages other than Windows 64-bit are added as soon as they are built and still need testing.
>
> **Q65 and JT65** are included but off by default, because they are not yet tested on the air: they unlock after a warning. To help, write to ic8tem@gmail.com or support the project on [Ko-fi](https://ko-fi.com/ic8tem).

### A modified version of WSJT-X

NBMODES-IC8TEM is **based on WSJT-X 3.3.0-beta8** (Joe Taylor K1JT and the WSJT Development Group) and is a **modified version** of it, developed by IC8TEM **since 26 November 2026**.

- **It is not the official WSJT-X** and is not endorsed or supported by the WSJT Development Team. Please report problems with this version to IC8TEM, **not** to the WSJT-X authors.
- WSJT-X™, MAP65™ and QMAP™ are trademarks of the WSJT Development Team (see [TRADEMARK.md](TRADEMARK.md)); the program, its executables and its installer are therefore named NBMODES-IC8TEM.
- The main changes are listed in [docs/REQUISITI-IC8TEM.md](docs/REQUISITI-IC8TEM.md) and in the notes of each release; new or changed code is marked `NBMODES-IC8TEM` (or `NBMODES`).
- The original WSJT-X README is kept in [README.WSJT-X.md](README.WSJT-X.md).
- NBMODES-IC8TEM packages are **not** signed with the WSJT-X project certificate (SignPath), which covers official WSJT-X releases only.

### License

Free software under the **GNU General Public License version 3** (see [COPYING](COPYING)), like WSJT-X. Every published version is built by GitHub Actions from the source in this repository, which stays available for every version. No warranty.

WSJT-X © 2001-2026 K1JT, G4WJS and the WSJT Development Group (GPLv3); changes and new code © 2026 Costantino Cerrotta IC8TEM (GPLv3). Third-party code and data: see the table above (JTDX, Decodium, MadModem, MSHV, UHSDR noise blanker by DL2FW (GPLv3), WSJT-Z ideas, VU2CPL ports, ic7610ftdi by DF7CB (MIT), FSK441-PLUS by GW4WND (MIT, ideas), JTSkimmer by VE3NEA (GPLv3, ideas), Club Log Universal Listener by IK2JUB (MIT, ideas), Hamlib, Qt, FFTW, Boost, QCustomPlot, QDarkStyleSheet (MIT), Inter fonts (SIL OFL 1.1); CALL3.TXT, cty.dat, state_data.bin (JTDX), LoTW, G7VRD, PSKReporter). Everything else is IC8TEM's own work (written with the help of Claude, Anthropic); the full file-by-file list, with licences and a check against the conditions on the use of the names FT8 and FT4, is in [docs/PROVENIENZA.md](docs/PROVENIENZA.md) (Italian).

### Thanks

Special thanks to the testers IK0NHT (Pierluigi, ex IU0DHV) · IK7FPV (Giuseppe) · IW2DNI (Johan) · IZ7NLJ (Fabio).

Thanks also to IU2SLB (Davide) · DK5EW (Erwin) · IW1DQS (Davide) · IU1TKT (Tamara) · IZ0JNY (Ivan) · IU6PPX (Cristian) · IT9FTP (Giuseppe) · IZ8DSX (Luigi) · IU5HIU (Simona, tests and programs on Linux) · IC8FAX (Giacobbe) · IU8RYQ (Claudio) · IU1DOF (Mario) · IK0CHU (Mauro) · IK3BNO (Ermanno) · IK5AEQ (Luca) · IZ0BTV (Simone) · IK3JLT (Angelo) · IZ7AUH (Francesco) · IT9RWB (Carmelo) · IU1MJS (Maurizio) · IV3DXW (Claudio) · IW1ACL (Paolo) · IZ1DNQ (Fabrizio) · IK0LYL (Gaetano) · IU8MHG (Gianni) · IK2JUG (Stefano) · IT9SVJ (Salvo) · IZ8EDJ (Oreste) · IZ5MMT (Luca) · I2SVA · DV6YDG (Rick) · IZ1KGY (Carlo) · I5MZY (Massimo) · CE3SX (Felipe), and to all the radio amateurs who try the test versions and send their logs.

Filters of the «Signal» row (item 467; ideas only, code written for NBMODES): **NB2**, the blanker that zeroes impulses, follows the NB2 noise blanker of WDSP by Warren Pratt, NR0V (GPLv2 or later), with the «with and without» second pass from MSHV-IC8TEM (IC8TEM, on MSHV by LZ2HV) and the optional linear prediction repair as in the UHSDR blanker by Michael Wild, DL2FW (GPLv3); **ZAP**, which removes steady carriers, follows the ZAP of the old WSJT by Joe Taylor, K1JT, and the WSJT Development Group.

Ideas for single items (ideas only, code written from scratch): Hristo, LZ2HV (Multi Answer with simultaneous slots: the same idea as MSHV), F5UKW (Hunt W&P+, with the WSJT-Z ideas), VU3EXH (TX in the free gap, fixed-carrier mask), F4NJU (open path, unconfirmed DXCC), SQ5WBW (band rotation listening), KF0OZX (station check), WA1HCO (TX interlock between instances), KK7GWY (support bundle, POTA spots), JK1VUZ (FTX-1 with two NBMODES, manual only), PA1HD (QO-100: exact RX frequency in the log, TX frequency in the Log QSO window). Details in [docs/PROVENIENZA.md](docs/PROVENIENZA.md).

Online services and data (not included): DXpedition calendar DXCAL by KK7DS (from the NG3K ADXO announcements). Read from the LIVETROPOVHF files, if present: Copernicus GLO-30 terrain heights (« produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved ») and GFS profiles (NOAA, public domain) in the Open-Meteo format (« Weather data by Open-Meteo.com », CC BY 4.0).

Who tests, reports or proposes, with role and items: [docs/COLLABORATORI.md](docs/COLLABORATORI.md).

### SDR receivers

NBMODES-IC8TEM can receive from an SDR instead of the sound card (TX stays on the radio). **SDRs controlled directly by NBMODES-IC8TEM:** SDRplay RSP family, Icom IC-7610 [USB 2] I/Q port, TCI I/Q (ExpertSDR, SunSDR), **32-bit and 64-bit** ExtIO DLLs (the 64-bit version opens the 32-bit ones with a small bridge program of its own, `nbm-extio32.exe`; the 32-bit version only the 32-bit ones), I/Q WAV files. **MAP65 and QMAP from these receivers**: *Tools › MAP65 / QMAP from the SDR…*, without Linrad. **All other SDRs through SDRangel** (F4EXB, GPLv3), a separate program that is **not included** and that NBMODES-IC8TEM controls through its API (in preparation); SDRangel does not load ExtIO DLLs. Vendor libraries and drivers are **not included** and are loaded only if installed: SDRplay API (SDRplay licence), classic 64-bit FTDI FTD3XX.dll, ExtIO DLLs. Included since 1.12.0 for the IC-7610, under their own licences: Icom USB I/Q package and FTD3XXWU.dll (Windows), libftd3xx.so (Linux x86). Device list: [docs/CENSIMENTO-RICEVITORI.md](docs/CENSIMENTO-RICEVITORI.md).
