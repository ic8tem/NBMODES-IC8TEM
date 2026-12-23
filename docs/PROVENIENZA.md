# Provenienza dei pezzi di NBMODES-IC8TEM

Voce 155, 10/12/2026. IC8TEM: «riconoscere tutti i pezzi di altri software presi, di modo che tutto quello che ho
prodotto sia riconoscibile».

Qui c'è, pezzo per pezzo, cosa viene da altri programmi (autore, licenza, cosa ha cambiato IC8TEM) e cosa è di
IC8TEM. Il programma è distribuito con la **GNU GPL versione 3** (file `COPYING`). Tutte le licenze qui sotto sono
compatibili con la GPLv3, salvo i punti segnati nella sezione «Dubbi».

Come riconoscere i pezzi nel sorgente:

- le parti di IC8TEM sono segnate `NBMODES-IC8TEM`, `NBMODES` o `IC8TEM` (spesso `IC8TEM-Claude (data, …)`: scritte con
  l'aiuto di Claude, Anthropic, su indicazione di IC8TEM);
- i file presi da altri hanno in testa una riga «Provenienza: …» o un file `ORIGINE.txt` / `LEGGIMI.md` nella cartella;
- quello che non è segnato viene da WSJT-X 3.3.0-beta8 così com'era.

## 1. La base: WSJT-X 3.3.0-beta8

| Cosa | Autori | Licenza |
|---|---|---|
| Tutto il programma di partenza (commit `ab7d2ff90`, beta8 253133e): interfaccia, decoder ed encoder, Fox/Hound, SuperFox, MAP65, QMAP | Joe Taylor K1JT, Bill Somerville G4WJS, Steve Franke K9AN e il WSJT Development Group (elenco nella finestra Informazioni) | GPLv3 |
| Protocolli FT8 e FT4 | K9AN, G4WJS, K1JT, «The FT4 and FT8 Communication Protocols», QEX luglio/agosto 2020 | descrizione di pubblico dominio con condizioni sull'uso dei nomi (punto 9 qui sotto) |
| Guida utente di WSJT-X (`doc/user_guide/`) | WSJT Development Team | **CC BY-ND 4.0** (`DOCS-LICENSE.md`): vedi «Dubbi» |
| Già dentro la beta8 e venuti da altri: decoder FT8 multithread `lib/ft8var` (JTDX, UA3DJY e ES1JA, vedi `lib/ft8var/ORIGINE.txt`), QCustomPlot (Emanuel Eichhammer, GPLv3), QDarkStyleSheet (Colin Duquesnoy, MIT; immagini CC BY 4.0), `ALLCALL7.TXT` (JTDX), `Network/eqsl.cpp` (da JTDX), TCI (`Transceiver/TCITransceiver.*`), `contrib/` (effemeridi JPL, LDPC, licenza OpenSSL) | vedi a fianco | GPLv3 / MIT / CC BY 4.0 |

Cosa ha cambiato IC8TEM nella base: nome, impostazioni e registro propri, e tutte le funzioni dell'elenco al punto 6.

### 1.1 Modi digitali: chi ha fatto protocollo, codice e decoder

Ricerca del 12/12/2026 (IC8TEM: «attribuisci per bene i meriti agli americani, se ci sono, per LDPC, poi per le
ottimizzazioni scrivi chi ha fatto cosa»; «produci medesime informazioni per tutti gli altri modi digitali»). Le stesse
righe, in breve, sono nella finestra Informazioni. «Non confermato» = nessuna fonte scritta trovata.

| Modo | Protocollo | Codice (FEC) | Decoder | Fonti |
|---|---|---|---|---|
| FT8 (2017), FT4 (2019) | Steve Franke K9AN, Bill Somerville G4WJS, Joe Taylor K1JT | LDPC(174,91) + CRC-14, progettato per FT8/FT4 | BP + OSD (preelaborazione di Wu e Hadjicostis) di WSJT-X; superldpc di IU8LMC, vedi `lib/superldpc/ORIGINE.txt` | QEX luglio/agosto 2020 |
| JT65 (2003) | K1JT | Reed-Solomon (63,12); codificatore e decoder Berlekamp-Massey di Phil Karn KA9Q | prima Koetter-Vardy (programma chiuso `kvasd`), poi Franke-Taylor (FTRSD) di K9AN e K1JT, open source | QEX settembre/ottobre 2005 (JT65.pdf); QEX maggio/giugno 2016 (FrankeTaylor_QEX_2016.pdf); `lib/ftrsd/ftrsd2.c` |
| JT4 (2007), WSPR (2008), JT9 (2012) | K1JT | convoluzionale K=32, r=1/2 (polinomi di Layland-Lushbaugh), portato nel radiantismo da KA9Q | Fano sequenziale di KA9Q (1994, ritocchi di K1JT); `wsprd` in gran parte di K9AN (2014-2018), con stack-bucket (Jelinek, 2015) e OSD (2018) di K9AN | «Work the World with WSJT-X, Part 2», QST novembre 2017 (date dei modi); `lib/wsprd/wsprd.c`, `lib/wsprd/fano.c`; WSPR: QST novembre 2010 (K1JT e W1BW) |
| QRA64 (2016), Q65 (2021) | K1JT, G4WJS, K9AN e Nico Palermo IV3NWV (guida rapida di Q65) | codici QRA (Q-ary repeat-accumulate) di IV3NWV: (63,12) per QRA64, (65,15) punturato a (63,13) con CRC a 12 bit per Q65 | decoder a scambio di messaggi di IV3NWV (`lib/qra/`); sincronismo, AP e medie in Fortran di K1JT | Q65_Quick_Start.pdf; QST novembre 2017; `lib/qra/q65/q65.c` |
| FST4, FST4W (2020) | K9AN, G4WJS, K1JT (guida rapida) | LDPC (240,101) e (240,74) + CRC-24 | BP + OSD | FST4_Quick_Start.pdf; pagina «About» di WSJT-X (K9AN: modi e codici di correzione per WSPR, MSK144, FT8, FT4, FST4/W, JTTY); progettista dei due codici non scritto esplicitamente |
| MSK144 (2016) | K9AN e K1JT | LDPC (128,90) + CRC-13 di K9AN (versione a 77 bit); prima LDPC (128,80); LDPC (32,16) dei messaggi brevi (MSK40) di K9AN e K1JT | belief propagation (`bpdecode144.f90`, firmato K9AN 2016) | QEX settembre/ottobre 2017, pp. 8-14 (PDF dell'ARRL: https://www.arrl.org/files/file/QEX_Next_Issue/SeptOct2017/FrankeTaylor.pdf; la bozza MSK144_Protocol_QEX.pdf su wsjt.sourceforge.io porta ancora «July/August 2017»); guida di WSJT-X, `protocols.adoc` |
| SuperFox (2024) | K1JT e K9AN (guide anche con DL3WDG) | codice polare Q-ario (127,50) su GF(128) di IV3NWV | codifica e decodifica polare in C di IV3NWV (`lib/superfox/qpc/`) | SuperFox_User_Guide.pdf, SuperFox_Performance.pdf; vedi anche il dubbio 8 qui sotto |
| Echo | K1JT (misura delle proprie eco lunari, senza FEC) | — | medie degli spettri e correzione Doppler di K1JT; ampliato in WSJT-X 2.6 da KA1GT, DL3WDG e K1JT | QEX settembre/ottobre 2016 (LunarEchoes_QEX.pdf); Echo_Mode_in_WSJT-X_2.6.0.pdf |
| FSK441 (2001), JT6M (2003), JTMS (2010), ISCAT (2010) | K1JT (WSJT) | senza FEC | in NBMODES: decoder di MSHV, riscritti in C++ da Hrisimir Hristov LZ2HV | QST dicembre 2001; guide di WSJT 3.0 e 4.7; archivio wsjt-devel di giugno 2010 (JTMS, ISCAT); intestazioni dei file in `mshv/HvDecoderMs/` |
| FSK315 (2015) | ND0B (nome completo non confermato): FSK441 a 315 baud per i 10 m, annunciato da K1JT l'8/8/2015 | senza FEC | decoder FSK441 di MSHV (LZ2HV) | annuncio di K1JT riportato su g3xbm-qrp.blogspot.com (agosto 2015) |
| MSKMS | in MSHV (attribuito a LZ2HV solo dal codice, anno non confermato) | prima versione di MSK144: LDPC (128,80) di K9AN e K1JT, con rapporti in dB del meteor scatter | `decodermsk144.cpp` di MSHV (LZ2HV) | codice MSHV; pagina SourceForge di MSHV |
| PI4 | Bo Hansen OZ2M (Next Generation Beacons); vettore di sincronismo di Klaus DJ5HG (cognome non confermato); anno non confermato (c'era nel 2013) | convoluzionale K=32, r=1/2, lo stesso di JT4 | Fano di KA9Q; in NBMODES `decoderpi4.cpp` di MSHV (LZ2HV, «part from JT4») | rudius.net/oz2m/ngnb/pi4_.htm; presentazione NGNB IARU R1 C5 2013 |
| FT2 (2026) | Martino Merola IU8LMC, ARI Caserta (primi QSO il 16/2/2026) | LDPC(174,91) di FT8/FT4 (K9AN, G4WJS, K1JT) | in NBMODES `decoderft2.cpp` di MSHV (LZ2HV); FT2 compatibile anche in WSJT-X Improved di DG2YCB | ft2.it; intestazione di `mshv/HvDecoderMs/decoderft2.cpp` |

Indirizzi dei documenti: wsjt.sourceforge.io (JT65.pdf, FrankeTaylor_QEX_2016.pdf, Work_the_World_part2.pdf,
WSPR_QST_Nov_2010.pdf, Q65_Quick_Start.pdf, FST4_Quick_Start.pdf, MSK144_Protocol_QEX.pdf, FT4_FT8_QEX.pdf,
SuperFox_User_Guide.pdf, SuperFox_Performance.pdf, LunarEchoes_QEX.pdf, Echo_Mode_in_WSJT-X_2.6.0.pdf);
wsjtx.github.io/wsjtx/about.html.

## 2. Codice preso da altri programmi (copiato o adattato)

| File o cartella | Origine | Autore | Licenza | Cosa ha fatto IC8TEM |
|---|---|---|---|---|
| `mshv/` (decoder e generatori JTMS, FSK441, FSK315, ISCAT, JT6M, Q65, FT8/FT4 dei canali SDR, pack/unpack, display MS) | MSHV 2.76.7, attraverso MSHV-IC8TEM 34 | Hrisimir Hristov LZ2HV; MSHV-IC8TEM di IC8TEM | GPLv3 (`mshv/COPYING-MSHV.txt`, `mshv/LEGGIMI.md`) | correzioni per compilare (clang, ARM64), libreria a parte `mshvms`, `hvmsknoise.h` (strumenti contro il rumore MSK144 di MSHV-IC8TEM: blanker a predizione lineare portato da `alt_noise_blanking()` del firmware UHSDR di Michael Wild DL2FW, GPLv3; blanker d'impulsi con l'idea del NB2 di WDSP di NR0V); `nhash.cpp` contiene lookup3 di Bob Jenkins (pubblico dominio), `nbm_mshv_astro.cpp` e `nbm_ms_txgen.*` estratti da MSHV senza finestre |
| `widgets/NbmTxMacros.*`, `widgets/NbmTxMacrosPanel.*`, `widgets/mainwindow_txmacros.cpp` (voce 427, macro Tx1-Tx7 come MSHV) | MSHV 2.76 (copia pubblica GPL github.com/pengowray/MSHV, commit 6021836): segnaposto di `HvTxW::DecodeMacros` (`src/HvTxW/hvtxw.cpp` 3906-4131, suffissi `DetectSufix` 3534), macro di serie e scheda Macros di `HvMakros` (`src/HvTxW/HvMakros/hvmakros.cpp` 492-600) | Hrisimir Hristov LZ2HV | GPLv3 | riscritto senza copiare il codice: stesse regole e stessi segnaposto; le macro di serie delle attività sono scritte perché diano i messaggi che NBMODES compone già (dove MSHV fa diverso, per esempio la Tx7 «%M QSOB4» dei contest, vale NBMODES); controllo dei messaggi fuori formato nuovo |
| `mshv/HvMsPlayer/libsound/boost/` | sottoinsieme di Boost arrivato con MSHV | Boost | Boost Software License 1.0 | nessuna |
| `mshv/mac_complex_shim.h`, `mshv/mshv_thread_helper.h` | adattamento di MSHV per macOS, probabilmente da mshv-macos-port | probabilmente Manoj Kumar R VU2CPL | GPLv3 (da confermare) | nessuna |
| `lib/superldpc/` (`*.hpp`, `decodium_bridge*.cpp`, `README.md`) | Decodium 4.0 Core Shannon, cartella `Detector/superldpc`, commit 94c6f44 | decoder di Martino Merola IU8LMC (anche la versione SSE2); di Salvatore Raccampo 9H1SR l'unità AVX2 separata con ricaduta, `minsum_neon.hpp` e la correzione per le CPU senza AVX2 in testa a `decodium_bridge.cpp`; codice LDPC(174,91), CRC-14 e BP+OSD di partenza di K9AN, G4WJS e K1JT (WSJT-X); tabelle verificate su ft8_lib di Karlis Goba YL3JG (MIT) | GPL-3.0 (verificato sul repository il 10/12: file `COPYING`) | file copiati senza modifiche (solo due righe di provenienza in testa), tranne due dal 23/12 (voce 744): `osd_fast.hpp` con i conti più leggeri di Decodium 1.0.1041 (commit 7067223 di IU8LMC, GPLv3) e una condizione in `minsum_avx2.hpp`; `ldpc_tables.cpp` estratto da Decodium; `nbm_sldpc.cpp` di IC8TEM (scelta AVX2/SSE2, innesto nel decoder multithread, controllo AP). Dettagli: `lib/superldpc/ORIGINE.txt` |
| programma `jt9` della fase tardiva (`decodium/nbmodes-decodium.exe`, compilato dalla CI, non nel sorgente) | Decodium 4.0 Core Shannon, commit 94c6f44 | Martino Merola IU8LMC e Salvatore Raccampo 9H1SR (manutentori di Decodium) | GPL-3.0 (la CI copia il suo `COPYING`) | piccola modifica per compilarlo (`tools/decodium-jt9-patch.py`), eseguito come processo a parte |
| `lib/nbm_ftdrift.hpp`, `lib/nbm_ft8drift.cpp` (recupero del drift FT8/FT4) | MadModem (`Ft8RxDecoder.cpp`, `FtSyncCompute.cpp`), via MSHV-IC8TEM-2 | Lucian-Ioan Papadopol IZ6NNH | GPL-3.0 (verificato sul repository il 10/12: file `COPYING`) | riscritto in C++ per la sola CPU, usato da 144 MHz in su, ±2…±6 Hz/s, righe segnate «d» |
| `lib/ft8var/ft8var_rc9.f90` e le parti rc9 in `lib/ft8var/ft8_downsamplevar.f90` e `lib/ft8var/ft8bvar.f90` (tolta delle portanti, segmento e ricerca in frequenza a passi di 0,5 Hz, coda delle decodifiche anticipate) | JTDX 2.2.160-rc9: la rc9 non ha un sorgente pubblico, il codice è ricostruito dal binario `jtdxjt9` (`ft8_remove_tone` 0x55b8b0, `ft8_downsample` 0x531190, `ft8b` 0x430d20) | UA3DJY, ES1JA e team JTDX | GPLv3 (come JTDX) | ricostruzione e porting nel motore multithread il 15/12; correzioni della revisione della voce 439 il 16/12; di serie spento (`NBM_RC9`, solo per le prove) perché sulle prove perde decodifiche vere e ne aggiunge una falsa |
| `translations/wsjtx_*.ts` (voci con il commento «JTDX 2.2.160-rc9») | traduzioni di JTDX 2.2.160-rc9 | traduttori di JTDX | GPLv3 | importate con `tools/import-jtdx-translations.py`; le altre voci sono di IC8TEM |
| `translations/qtbase/*.qm` | qttranslations di Qt 5.15 | The Qt Company e traduttori | LGPLv3 / GPLv2+ (`translations/qtbase/LEGGIMI.md`) | nessuna |
| `state_data.bin` | stati USA per locatore | team JTDX | GPLv3 | nessuna |
| `CALL3.TXT` | versione NBMODES fatta con LIVETROPOVHF di IC8TEM | CALL3 di WSJT-X Improved (DG2YCB), W7GJ (EME), JTDX; locatori G7VRD | dati | unione e aggiornamento di IC8TEM |
| `cty.dat` | Country Files | Jim Reisert AD1C | vedi `cty.dat_copyright.txt` | aggiornato |
| `fonts/Inter-*.ttf` | caratteri Inter | The Inter Project Authors (Rasmus Andersson) | SIL Open Font License 1.1 (`fonts/LICENSE-Inter.txt`, file di Debian che cita anche Apache-2.0; ora installato con il programma) | nessuna |

## 3. Idee e comportamenti ripresi, codice scritto per NBMODES

Qui non c'è codice copiato: IC8TEM ha preso l'idea o il comportamento e l'ha scritto da capo.

| Cosa in NBMODES | Idea da | Autore | Licenza dell'originale |
|---|---|---|---|
| Multi Answer, anche a slot simultanei (`widgets/NbmMultiAnswer.*`, `widgets/mainwindow_multianswer.cpp`, `widgets/NbmMaLogic.hpp`) | Multi Answer di MSHV (protocollo, limiti di frequenza) | LZ2HV | GPLv3 |
| Caccia W&P+ (`widgets/NbmHunt.*`): Pounce, coda di priorità, Auto CQ, Auto Answer, Auto Call Next, RR73 rapido; Info nominativo; colore «Malva» del tema | WSJT-Z e i suoi fork | SQ9FVE e collaboratori (SpudGunMan, sblanchard, alanmimms) | GPLv3 |
| Colori e filtri delle decodifiche, notifiche, regole dell'auto-sequenza, finestra dei locatori, orario delle bande, spot su DX Summit, importazione delle impostazioni e dei colori (`widgets/NbmNotify*`, `NbmJtdx*`, `NbmGridWindow`, `NbmBandSchedule`, `NbmDxSummit`, `NbmWantedCall`, `logbook/NbmLists.hpp`, `logbook/NbmFilters.hpp`, `models/DecodeHighlightingModel.cpp`) | JTDX | UA3DJY, ES1JA e team JTDX | GPLv3 |
| Ripresa del collegamento TCI (`Transceiver/TCITransceiver.cpp`, `Transceiver/NbmTciLink.hpp`) e altre funzioni di base | JTDX-VU e mshv-macos-port | Manoj Kumar R VU2CPL | GPLv3 |
| Display dei ping, sequenze FSK441 e JT6M, registro (da HvLogW di MSHV-IC8TEM), Tx Shift dell'eco (`NbmPingDisplay`, `NbmFsk441Seq`, `NbmJt6mLevel`, `NbmLogBook`, `NbmLogWindow`, `nbm_echo_txshift.hpp`), importazione delle impostazioni di MSHV | MSHV | LZ2HV | GPLv3 |
| Collegamento di rete alle radio Icom (`Audio/NbmIcomLan.*`, nucleo da MSHV-IC8TEM di IC8TEM) | protocollo come documentato da wfview e kappanhang | wfview: Elliott Liggett W6EL, Phil Taylor M0VSE e collaboratori; kappanhang: Norbert Varga HA2NON | GPLv3; MIT |
| I/Q dell'IC-7610 dalla porta [USB 2] (`Audio/NbmSdrIcomD3xx.cpp`) | ic7610ftdi | Christoph Berg DF7CB | MIT |
| Noise blanker «smart» sull'I/Q dell'SDR (`Audio/NbmSmartBlanker.hpp`) | blanker di Linrad | Leif Åsbrink SM5BSZ | — |
| Uscita I/Q per MAP65 e QMAP (`Audio/NbmIqOut.hpp`, voci 394 e 565): formato dei pacchetti UDP come lo leggono MAP65 e QMAP (`Network/LinradPacket.hpp`), codice scritto per NBMODES | formato di rete di Linrad | Leif Åsbrink SM5BSZ | — |
| Ponte per le DLL ExtIO a 32 bit (`Audio/extio32/`, `Audio/NbmSdrExtIoBridge.cpp`, voce 565): codice scritto per NBMODES. Ordine delle chiamate e tipi dei campioni confrontati con HDSDR 2.81a, guardato senza avviarlo | interfaccia ExtIO di Winrad, usata anche da HDSDR | Alberto di Bene I2PHD (Winrad), Mario Taeubel DG0JBJ (HDSDR) | — |
| Funzioni della banda larga e dell'SDR, voci 392-394 (`Audio/NbmSdrCal.hpp`, `Audio/NbmIqOut.hpp`, `widgets/NbmWideWatch.*`, `widgets/NbmWideFeeds.hpp`, `widgets/NbmSpotFormat.hpp`, `widgets/NbmWideModes.hpp`): pausa delle decodifiche SDR in TX, correzione ppm, soglia del blanker, colori e avvisi, uscite cluster DX/UDP/ALL_WIDE, uscita I/Q per QMAP/MAP65; solo idee, nessuna riga copiata | JTSkimmer | Alex Shovkoplyas VE3NEA | GPLv3 |
| Blanker d'impulsi MSK144 (`mshv/HvDecoderMs/hvmsknoise.h`, punto 1; il punto 2 è codice portato da UHSDR di DL2FW, vedi tabella 2) | NB2 di WDSP | Warren Pratt NR0V | GPLv2 o successiva |
| Pulsante NB2 della riga «Segnale» (voce 467; `lib/nbm_blank.f90`, `lib/ft8_decode.f90`, `lib/nbm_mscleaner.cpp`): nome e rilevamento degli impulsi; solo idea, codice scritto per NBMODES. Il secondo passaggio «con e senza» è un'idea di MSHV-IC8TEM (IC8TEM su MSHV di LZ2HV, commento in `lib/ft8_decode.f90`); la riparazione a predizione lineare facoltativa segue `hvmsknoise.h` (da UHSDR di DL2FW) | NB2 di WDSP | Warren Pratt NR0V | GPLv2 o successiva |
| Pulsante ZAP della riga «Segnale» (voce 467; `lib/nbm_mscleaner.cpp`): toglie le portanti fisse con notch stretti; solo idea («come lo ZAP del vecchio WSJT», `hvmsknoise.h`), codice scritto per NBMODES | ZAP di WSJT | Joe Taylor K1JT e WSJT Development Group | GPLv3 |
| Dove stanno i file degli altri programmi (`widgets/NbmSettingsImport.*`) | YA-GT, `UdpDoctor.cs` | da confermare (probabilmente IC8TEM) | — |
| Voce 150, ramo `v150-fsk441-accum` (non ancora unito): somma dei ping deboli FSK441 e vincolo del QSO (`widgets/NbmFsk441Accum.hpp`) | FSK441-PLUS, `accumulator.rs`, `demod.rs` | Nythbran23 / GW4WND | MIT |
| Voce 152, ramo `v152-clublog` (non ancora unito): invio a Club Log più accorto (`widgets/NbmLogUpload*`) | Club Log Universal Listener | IK2JUB | MIT |

Idee per singole voci, solo l'idea e nessuna riga copiata (voce 417; lo stato di ogni voce è in `COMMIT-MANCANTI.md`, i tester in `COLLABORATORI.md`):

| Voce | Idea da | Autore |
|---|---|---|
| 153-154: pacchetto per l'assistenza, spot POTA nel cluster | AetherSDR | KK7GWY |
| 181: TX nel buco libero; 185: maschera delle portanti fisse nella cascata | firmware sBITX («txbest», «BMASK») | VU3EXH |
| 200-201: tratta aperta come spareggio, solo DXCC non confermati su LoTW | FT8-Autopilot | F4NJU |
| 202: ascolto a rotazione delle bande | BANDHOPPER | SQ5WBW |
| 204: Yaesu FTX-1 MAIN e SUB (solo manuale) | ftx1_rigwrap | JK1VUZ |
| 211: controllo della stazione | Shack-Doctor | KF0OZX |
| 212: blocco della TX fra istanze | WS-Hub | WA1HCO |
| T4: controlli dei nominativi | VKVSkimmer | F5VKV |
| 443 (16/12): FREQ_RX del log con l'audio RX, frequenza TX nella finestra Log QSO (le etichette RX/TX nel waterfall c'erano già); 404 (da fare): il resto | WSJT-X modificato per il QO-100 (GPLv3) | PA1HD; se un giorno si copia codice, citare PA1HD e DG2YCB anche nel sorgente, in Informazioni e nel README |

## 4. Librerie e programmi esterni

| Cosa | Autore | Licenza | Come |
|---|---|---|---|
| Qt 5.15 | The Qt Company | LGPLv3 | librerie dinamiche installate accanto al programma |
| Hamlib 4.7.2 | The Hamlib Group | LGPL 2.1 o successiva | libreria dinamica |
| FFTW 3 | Matteo Frigo, Steven G. Johnson | GPLv2 o successiva | libreria |
| Boost | vari autori | Boost Software License 1.0 (`doc/BOOST-LICENSE.txt`) | libreria statica |
| SDRangel | Edouard Griffiths F4EXB | GPLv3 | programma a parte, non incluso |
| API SDRplay, FTD3XX.dll classica di FTDI, DLL ExtIO | i costruttori | le loro | non inclusi, caricati solo se installati |
| Pacchetto USB I/Q di Icom e FTD3XXWU.dll (Windows), libftd3xx.so (Linux x86) | Icom, FTDI | le loro (proprietarie) | inclusi dalla 1.12.0, vedi `contrib/drivers/LEGGIMI.md` |
| rtl_tcp | osmocom (rtl-sdr) | GPLv2 | programma a parte, non incluso |
| Quote del terreno Copernicus GLO-30 (`COP30/*.q16`, `widgets/NbmLiveTropo.*`, `widgets/NbmAircraft.hpp`) | DLR e Airbus Defence and Space, programma Copernicus (UE, ESA) | licenza Copernicus DEM, con l'avviso «produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved» (testo della pagina Copernicus Data Space; da riscontrare col PDF della licenza prima di metterlo in Informazioni) | dati letti dai file di LIVETROPOVHF, non inclusi |
| Profili GFS dei punti (`cache-gfs/`, `widgets/NbmLiveTropo.*`) | NOAA (GFS), nel formato di Open-Meteo | GFS pubblico dominio; Open-Meteo CC BY 4.0, avviso «Weather data by Open-Meteo.com» | dati letti dai file di LIVETROPOVHF, non inclusi |

## 5. Servizi in rete usati (non inclusi)

PSKReporter (Philip Gladstone N1DQ), Club Log, QRZ.com (XML e Logbook), HamQTH, DX Summit, cluster DM4X e altri DX
cluster (DXSpider, AR-Cluster, CC Cluster), chat ON4KST, LoTW (ARRL), eQSL, locatori G7VRD, dati degli aerei di
airplanes.live (con OpenSky di riserva), calendario delle DXpedition DXCAL di KK7DS (danplanet.com, dagli annunci NG3K ADXO;
`widgets/mainwindow_decodium.cpp`, voce 235). Ognuno ha le sue condizioni d'uso; le credenziali le mette l'operatore.

## 6. Lavoro originale di IC8TEM

Tutto ciò che non è nelle tabelle sopra è di IC8TEM (GPLv3), scritto dal 26/11/2026, in gran parte con l'aiuto di
Claude (Anthropic). Le funzioni principali:

- **Multi Answer** riscritto per NBMODES: coda, risposte nel periodo entro 3 s, slot simultanei (MAP) con messaggi
  composti, scelta di chi è a metà QSO, regole pure provate in `test_nbm_multianswer_sim`;
- **fase tardiva** FT8/FT4: decodifiche anticipate da tre fonti (beta8, MSHV, Decodium) con risposta nello stesso
  periodo;
- **Caccia W&P+** (idee di WSJT-Z, codice di IC8TEM), **aggancio** di un nominativo dal tasto destro su «Abilita TX»,
  **Hound automatico** (anche SuperFox in FT8 normale);
- **viste** normale, compatta, MSHV e JTDX, disposizioni e temi (chiaro, scuro, Malva), striscia dell'istanza;
- **filtri**: DXCC, continenti, «nascondi il mio continente», a priori con PSKReporter, filtro AP e banco dei decoder;
- **FT8 Activity** (mercoledì), estratto ADIF, locatore del QSO da più fonti (DM4X, ON4KST, PSKReporter);
- **TCI** robusto e AGC, **ricezione da SDR** (SDRplay, IC-7610, TCI I/Q, ExtIO, WAV, rtl_tcp), ascolto a banda larga HF,
  noise blanker smart;
- modi **meteor scatter** integrati (FSK441, JTMS, ISCAT, JT6M) con display, rapporti dai ping e WAV dei ping;
- **QO-100**, eco, crossband, transverter;
- registro, invio a Club Log / QRZ / LoTW, cluster, chat ON4KST, Info nominativo, scatter da aerei;
- adattamento ai **PC vecchi** (Windows 7, 4 GB): decoder adattato alla potenza del PC, allocazioni al primo uso;
- manuale in 21 lingue, traduzioni italiane, importazione delle impostazioni da WSJT-X, JTDX e MSHV, collaudi guidati.

L'elenco completo con le date è in `docs/REQUISITI-IC8TEM.md` e `docs/COMMIT-MANCANTI.md`.

## 7. Licenze: compatibilità con la GPLv3

| Licenza | Pezzi | Compatibile |
|---|---|---|
| GPLv3 / GPL-3.0-or-later | WSJT-X, JTDX, MSHV, Decodium, MadModem, UHSDR (DL2FW), WSJT-Z, VU2CPL, QCustomPlot, SDRangel, wfview | sì |
| Pubblico dominio | lookup3 di Bob Jenkins (`mshv/nhash.cpp`) | sì |
| CC BY 4.0 | immagini di QDarkStyleSheet | sì, con l'attribuzione (`LICENSE-QDarkStyleSheet.md` installato) |
| GPLv2 o successiva | FFTW, WDSP (solo idea) | sì (si usa come GPLv3) |
| LGPL 2.1+ / LGPLv3 | Hamlib, Qt, traduzioni di Qt | sì (librerie dinamiche) |
| MIT | ic7610ftdi, kappanhang, codice di QDarkStyleSheet, ft8_lib, FSK441-PLUS, Club Log Universal Listener | sì (va conservato l'avviso di copyright) |
| Boost Software License 1.0 | Boost | sì |
| SIL OFL 1.1 | caratteri Inter | sì, come insieme: il testo della licenza deve accompagnare i caratteri (ora installato) |
| CC BY-ND 4.0 | guida utente di WSJT-X | **non** permette versioni modificate: vedi «Dubbi» |

## 8. Dubbi da decidere (nessun codice cambiato)

1. **Guida utente di WSJT-X modificata.** La guida è CC BY-ND 4.0 (niente versioni modificate). NBMODES ha cambiato
   `doc/user_guide/en/controls-functions-center.adoc` (commit `ecef8e383`, «CQ: DXCC+Dist») e
   `doc/user_guide/en/vhf-features.adoc` (commit `18f1f32e7`, Tx Shift come MSHV). Rimedio possibile: rimettere i due
   file come nella beta8 e descrivere le funzioni solo nel manuale NBMODES (`manual/`).
2. **`mshv/Hv_Lib_DirectX90c/dsound.h`**: intestazione di Microsoft («All rights reserved»), arrivata con MSHV e non
   usata (l'`#include` è commentato in `decoderms.h`). Non è GPL: conviene toglierla dal sorgente.
3. **`mshv/mac_complex_shim.h`, `mshv/mshv_thread_helper.h`**: senza autore né licenza; probabilmente del port per
   macOS di VU2CPL. Da confermare.
4. **`style/*.png`** (stile «YA-NEC», commit `249002859`) e **YA-GT** (`NbmSettingsImport`): origine non scritta;
   se sono programmi di IC8TEM basta dirlo qui.
5. **ft8_lib (MIT)**: le tabelle LDPC di superldpc sono state verificate su ft8_lib; se sono state anche copiate da lì,
   serve l'avviso MIT di Karlis Goba (sono comunque le tabelle pubbliche del protocollo FT8).
6. **Club Log**: la chiave API dell'applicazione la scrive l'operatore; Club Log assegna le chiavi per programma,
   quindi conviene che NBMODES ne abbia una sua.
7. **Condizioni sull'uso dei nomi FT8 e FT4**: vedi il punto 9 qui sotto (MAP con «Sblocca», Caccia).
8. **SuperFox, `lib/superfox/qpc/qpc_n127k50q128.c`** (tabelle del codice polare di Nico Palermo IV3NWV, arrivato
   con la beta8): l'intestazione dice che il file NON è software libero, che è concesso solo per l'uso con WSJT-X e che
   le opere derivate non possono usarlo senza il permesso scritto dell'autore. NBMODES è un'opera derivata di WSJT-X.
   Le stesse tabelle sono anche in `mshv/HvDecoderMs/decodersfox.cpp` (MSHV, riscritto in C++ da LZ2HV e distribuito
   come GPL, compilato da `CMake/Mshv.cmake`): confrontate il 12/12, sono identiche. **Decisione di IC8TEM (12/12):**
   «fallo uguale pure tu», cioè NBMODES le usa come fa MSHV, che le distribuisce da anni senza proteste note.
   L'intestazione di IV3NWV resta intatta e il codice polare resta attribuito a lui (finestra Informazioni, riga
   SuperFox). Non risulta un permesso scritto: se IV3NWV lo chiede, si tolgono i due file e la decodifica SuperFox.

## 9. Condizioni sull'uso dei nomi «FT8» e «FT4»

Fonte: K9AN, G4WJS, K1JT, «The FT4 and FT8 Communication Protocols», QEX luglio/agosto 2020, sezione 9 (pag. 15).
Chi usa i nomi «FT4» e «FT8» deve:

1. rispettare le definizioni del protocollo (codifica del messaggio, codice di correzione, modulazione);
2. vietare esplicitamente i QSO robotici o senza operatore;
3. trasmettere più segnali insieme (multi-streaming) con onde e messaggi simili al modo DXpedition dell'FT8 solo
   entro le regole della guida di WSJT-X 2.1;
4. non usare i tipi di messaggio oggi non assegnati (tabella 1) senza il permesso degli autori.

Chi non le rispetta non può chiamare il modo «FT4» o «FT8» e deve renderlo incompatibile (per esempio con altre
sequenze di Costas). Il codice di WSJT-X resta GPLv3: NBMODES lo usa con la stessa licenza.

Confronto con NBMODES (10/12/2026). **Nessun comportamento è stato cambiato: decide IC8TEM.**

| Funzione | Condizione | Esito | Perché |
|---|---|---|---|
| Codifica, LDPC, modulazione FT8/FT4 (encoder e decoder di WSJT-X, superldpc, drift MadModem, fase tardiva) | 1 | **rispetta** | in aria vanno le onde di `genft8`/`gen_ft8wave` di WSJT-X; superldpc, drift e fase tardiva cambiano solo la ricezione |
| Tipi di messaggio | 4 | **rispetta** | nessun tipo i3.n3 nuovo: solo quelli di WSJT-X; il messaggio composto SMSG è il tipo 0.1 DXpedition |
| SuperFox in FT8 normale (voce 117) | 1, 3 | **rispetta** | solo ricezione con il decoder ufficiale `sfrx_decode`; il passaggio in Hound non accende la TX |
| Hound automatico (voce 7) | 2 | **rispetta** | passa in Hound e torna indietro, ma non accende mai la TX |
| Auto-sequenza, ripetizioni poi CQ | 2 | **rispetta** | come WSJT-X: il QSO parte da un CQ o da un clic dell'operatore; watchdog dei minuti |
| Multi Answer in fila (1 slot) | 2 | **rispetta, con un'osservazione** | risponde a chi chiama il CQ lanciato dall'operatore, come «Call 1st» di WSJT-X. Il watchdog si azzera a ogni messaggio nuovo (come in WSJT-X): con un via vai continuo di chiamanti la MA può andare avanti a lungo senza che l'operatore tocchi niente |
| Multi Answer a slot simultanei (MAP, 2-5 slot) con i limiti di serie | 3 | **dubbio** | è multi-streaming come il Fox, con messaggi normali e SMSG (tipo 0.1). Di serie: al massimo 5 slot, solo sotto 50 MHz, a oltre 4 kHz dalle frequenze dell'elenco (WSJT-X blocca il Fox entro 3 kHz dalle frequenze FT8 standard e nelle sottobande WSPR): limiti anche più stretti di quelli del Fox. Ma il Fox è pensato per le DXpedition, la MAP per chiunque. Il testo della guida 2.1 non era disponibile qui per un confronto riga per riga |
| MAP con «Sblocca» | 3 | **non rispetta** | toglie i limiti: più slot anche sulle frequenze FT8 standard e in VHF, dove WSJT-X non permette il Fox |
| Caccia W&P+: Auto Call Next, Auto CQ, Auto Answer, alternanza | 2 | **dubbio forte** | la Caccia sceglie da sola chi chiamare e lancia CQ da sola: il QSO non è più «iniziato da un operatore» (QEX, sez. 7: WSJT-X «requires that every QSO must be initiated by a human operator»). Protezioni: stop per inattività dell'operatore (10 min, ma si può spegnere), limite di 20 QSO, watchdog, nessuna riaccensione della TX dopo Halt o watchdog |
| Aggancio (tasto destro su «Abilita TX», voce 90) | 2 | **dubbio lieve** | l'operatore sceglie il nominativo, ma la TX parte da sola quando lo decodifica, anche molto dopo; finiti i cicli del watchdog l'aggancio torna in attesa. Simile a «Wait and Call», già presente in WSJT-X 3.3 |
| Messaggi liberi, contest, FT8 Activity | 1, 4 | **rispetta** | tipi già definiti da WSJT-X; FT8 Activity forza 1 slot |
