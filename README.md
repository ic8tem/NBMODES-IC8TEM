# NBMODES-IC8TEM

**Italiano** · [English](#english)

NBMODES-IC8TEM è un programma per i modi digitali a banda stretta del radioamatore (FT8, FT4, Q65, MSK144, FSK441, JT65, WSPR e altri), a cura di **Costantino Cerrotta • IC8TEM**.

> **Lavori in corso: esistono solo versioni di collaudo.** Le versioni di collaudo sono release in bozza, visibili solo all'autore; l'aggiornamento automatico non le offre.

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
| superldpc, passaggio LDPC in più per FT8 (`lib/superldpc`) | Decodium 4.0 Core Shannon — IU8LMC e collaboratori — <https://github.com/iu8lmc/Decodium-4.0-Core-Shannon> | GPLv3 | file copiati, vedi `lib/superldpc/ORIGINE.txt` |
| Recupero del drift FT8/FT4 (`lib/nbm_ftdrift.hpp`, `lib/nbm_ft8drift.cpp`) | MadModem — Lucian-Ioan Papadopol IZ6NNH — <https://github.com/l-papadopol/MM> | GPLv3 | algoritmo, parametri e routine DSP portati; grazie a IZ6NNH anche per la condivisione di idee |
| Display meteor scatter, noise blanker, importazione delle impostazioni | MSHV — Hrisimir Hristov LZ2HV — <https://sourceforge.net/projects/mshv/>; MSHV-IC8TEM — <https://github.com/ic8tem/MSHV-IC8TEM> | GPLv3 | codice e comportamento ripresi |
| Controllo delle radio | Hamlib — The Hamlib Group — <https://hamlib.github.io> | LGPL 2.1 o successiva | libreria |
| Grafici | QCustomPlot — Emanuel Eichhammer | GPLv3 | già in WSJT-X |

**Dati scaricati o inclusi:** CALL3.TXT (WSJT-X Improved DG2YCB, W7GJ, JTDX), cty.dat (AD1C, vedi `cty.dat_copyright.txt`), elenco utenti LoTW (ARRL), locatori G7VRD, report PSKReporter (N1DQ). Restano dei rispettivi autori.

Se trovi un tuo lavoro qui senza il giusto riconoscimento, scrivi a IC8TEM: verrà corretto.

## Contatti

ccerrotta@gmail.com · ic8tem@gmail.com · [qrz.com/db/ic8tem](https://www.qrz.com/db/ic8tem) · [ko-fi.com/ic8tem](https://ko-fi.com/ic8tem)

---

<a id="english"></a>
## English

NBMODES-IC8TEM is a program for narrow-band amateur radio digital modes (FT8, FT4, Q65, MSK144, FSK441, JT65, WSPR and more), by **Costantino Cerrotta • IC8TEM**.

> **Work in progress: test builds only.** Test builds are draft releases, visible only to the author and never offered by the automatic updater.

### A modified version of WSJT-X

NBMODES-IC8TEM is **based on WSJT-X 3.3.0-beta8** (Joe Taylor K1JT and the WSJT Development Group) and is a **modified version** of it, developed by IC8TEM **since 26 November 2026**.

- **It is not the official WSJT-X** and is not endorsed or supported by the WSJT Development Team. Please report problems with this version to IC8TEM, **not** to the WSJT-X authors.
- WSJT-X™, MAP65™ and QMAP™ are trademarks of the WSJT Development Team (see [TRADEMARK.md](TRADEMARK.md)); the program, its executables and its installer are therefore named NBMODES-IC8TEM.
- The main changes are listed in [docs/REQUISITI-IC8TEM.md](docs/REQUISITI-IC8TEM.md) and in the notes of each release; new or changed code is marked `NBMODES-IC8TEM` (or `NBMODES`).
- The original WSJT-X README is kept in [README.WSJT-X.md](README.WSJT-X.md).
- NBMODES-IC8TEM packages are **not** signed with the WSJT-X project certificate (SignPath), which covers official WSJT-X releases only.

### License

Free software under the **GNU General Public License version 3** (see [COPYING](COPYING)), like WSJT-X. Every published version is built by GitHub Actions from the source in this repository, which stays available for every version. No warranty.

WSJT-X © 2001-2026 K1JT, G4WJS and the WSJT Development Group (GPLv3); changes and new code © 2026 Costantino Cerrotta IC8TEM (GPLv3). Third-party code and data: see the table above (JTDX, Decodium, MadModem, MSHV, Hamlib, QCustomPlot; CALL3.TXT, cty.dat, LoTW, G7VRD, PSKReporter).
