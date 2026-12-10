# Stato dei commit NBMODES-IC8TEM — 10/12/2026 ore 8.00 (sola lettura)

Richiesta di IC8TEM (9/12 ore 23): «quanti commit mancano e che percentuale di compilazione hanno».
Fonti: `memoria/*.md`, `src-fix/docs/COMMIT-MANCANTI.md`, `git branch` / `git log lavoro-locale..<ramo>`,
stato dei worktree `src-v1xx` e delle cartelle `wsjtx-build-v1xx` alle 8.02. Nessun codice toccato, niente compilazioni, niente push.

## Scala usata
Quella chiesta: **scritto 40% · compilato 60% · prove verdi 75% · unito in una versione 90% · collaudato in aria 100%**.
Aggiunti due gradini sotto il 40%: **0%** non cominciata, **10%** scheda pronta (cosa fare e file già decisi),
**25%** modifiche in corso nel worktree, non ancora committate. «Unito in una versione» = in lavoro-locale (1.7.1)
oppure in `rel170-beta`/`rel171`, anche se l'installatore non è ancora uscito.
Il modello dell'8/12 usava un'altra scala (0 · 10-30 decisioni · 50 scritto+compilato+prove · 55-65 unito · 70-85
provato a vista · 90 in uso · 100 in aria) e una media pesata per dimensione: qui niente media pesata, solo il conto.

## 1. Quanti commit mancano

| Gruppo | Quante | Voci |
|---|---|---|
| Non ancora scritti | **24** | 112-121 (10 schede del 10/12), 123 (import MSHV, appena aperta: 0 modifiche), lunghe 11, 13, 41, 42, 43, 44, 51, 61, 62; resti di 34 (Club Log online, Telegram), 66 (HamQTH, fumetto in compatta), 60 (scala Spettro 500-3000 Hz: decide IC8TEM), 70 (proposte dei menu: attende le decisioni) |
| Scritti ma non compilati (o compilazione non finita) | **8** | 106, 110 (finite, NON committate), 107, 109, 111, 122 (modifiche in corso, non committate), 108 (committata, compilazione ferma al 92%), 58 (PKGBUILD Arch: si compila solo su GitHub, serve un push) |
| Compilati ma non uniti in lavoro-locale | **5** | 101, 103, 104, 105 (unite solo in `rel170-beta`), 102 (solo in `rel171`); più 2 commit rimasti sui rami: `v46-manuale` 41ecaeffe (workflow pandoc, serve GitHub) e `v48-banco` 4b6b1e379 (probabilmente superato da `v48-banco-2`, da verificare) |
| Nella 1.7.0/1.7.1, da collaudare in aria | **36** | 1.7.0: 0, 1, 2, 4, 5, 6, 7, 8, 9, 10/78, 12, 19 (KST), 34, 36, 47, 50, 55, 73, 74, 81, 85, 90 (22) · 1.7.1: 80, 91, 92, 93-QO100, 93-MSK144, 94, 95, 96, 97, 98, 99, 100 (12) · 1.7.0 beta di oggi: 101 (W&P in aria), 102 (IC-7300 vero) (2) |

**Totale ancora da chiudere: 24 + 8 + 5 + 36 = 73 voci** (di cui 37 ancora da scrivere o da compilare).
Non contati: i ~45 punti «da provare in aria / a vista» delle versioni 1.3.x-1.4.x (Capitolo 1 di COMMIT-MANCANTI)
e le voci 124-131 che la 122 deve ancora definire.

## 2. Tabella delle voci aperte

### Non ancora scritte
| N. | Titolo breve | Ramo | % | Cosa manca |
|---|---|---|---|---|
| 112 | FT8 Activity: un solo comando, setChecked(false) | v112-ft8-activity (da creare) | 10% | tutto: scheda pronta |
| 113 | Rotella solo dopo un clic | v113-rotella (da creare) | 10% | tutto |
| 114 | Nascondi il mio continente | v114-mio-continente (da creare) | 10% | tutto (mai nascondere i messaggi per me) |
| 115 | «Applica» 4 frequenze su 5 | v115-applica-5 (da creare) | 10% | tutto |
| 116 | Prova WAE con IH9 e cty.dat vero | v116-wae-ih9 (da creare) | 10% | tutto (solo prova) |
| 117 | SuperFox anche in FT8 normale | v117-superfox (da creare) | 10% | tutto |
| 118 | Striscia dell'istanza su Spettro e barra applicazioni | v118-striscia-spettro (da creare) | 10% | tutto |
| 119 | ~135 voci nelle 19 lingue storiche | v119-traduzioni-19 (da creare) | 10% | tutto |
| 120 | TCI robusto (riconnessione, Fake It, potenza) | v120-tci-robusto (da creare) | 10% | tutto, con server TCI finto |
| 121 | Scheda Multi Answer della compatta come bozzetto | v121-ma-compatta (da creare) | 10% | tutto |
| 123 | Import completo delle impostazioni MSHV | v123-import-mshv-completo | 10% | worktree creato alle 7.48, nessuna modifica; configurazione della compilazione in corso |
| 11 | Reti neurali su registrazioni vere | — | 0% | tutto (lunga) |
| 13 | Banda larga + TCI sullo stesso canale | — | 0% | tutto (lunga) |
| 41 | Elenco radio unificato, driver nativi | — | 0% | tutto (lunga) |
| 42 | QMAP/MAP65 con I/Q TCI | — | 0% | tutto (settimane) |
| 43 | IC-7610 Main+Sub insieme | — | 0% | tutto (lunga) |
| 44 | Altre sorgenti SDR (SpyServer, KiwiSDR…) | — | 0% | tutto (lunga) |
| 51 | IC-7300 IF 12 kHz come sorgente I/Q | — | 0% | tutto, prova con la radio |
| 61 | ~~Qt6~~ ANNULLATA 11/12 da IC8TEM: «la voce che chiede qt6 la cancelli» (Qt6 non gira su Windows 7) | — | — | — |
| 62 | Segnalazione DX da banda larga HF | — | 0% | tutto (settimane) |
| 34r | Club Log online e Telegram | v34-atno (parte locale unita) | 0% | la parte in rete |
| 66r | HamQTH e fumetto nella compatta | v66-info (unito) | 0% | HamQTH, fumetto |
| 60r | Scala dello Spettro 500-3000 Hz | — | 0% | decisione di IC8TEM |
| 70 | 28 proposte dei menu | — | 0% | la colonna «Decisione» dell'Excel |

### Scritte, non compilate (o compilazione non finita)
| N. | Titolo breve | Ramo | % | Cosa manca |
|---|---|---|---|---|
| 106 | Aiuto sul segno dell'offset del transverter | v106-offset-aiuto | 40% | **commit** (7 file non salvati), fine compilazione (log al 52% alle 8.01), prova test_transverter_offset, foto |
| 110 | FSK441: periodo, soglia, testo parziale | v110-fsk441-resto | 40% | **commit** (14 file non salvati), fine compilazione; prove solo su segnali sintetici; arrivata dopo le 5.30 |
| 108 | 15 lingue nuove al 90% | v108-lingue-nuove (b63460969) | 40% | fine compilazione (ferma al 92%, nessun .exe), foto; traduzioni automatiche mai rilette |
| 107 | Echo con CFOM, arrotondamento correzioni (voce 79) | v107-echo-cfom | 25% | finire, commit, compilazione (log al 35%), test_doppler_step; manca la nota in memoria |
| 109 | Righe di Attività di banda tagliate, pallino | v109-righe-banda | 25% | finire, commit, compilazione (log all'88%); manca la nota in memoria |
| 111 | Spazio vuoto (avviata da un'altra sessione) | v111-spazio-vuoto | 25% | 2 file modificati, commit, compilazione |
| 122 | Import completo delle impostazioni JTDX | v122-import-jtdx-completo | 25% | commit (7 file), compilazione (configurata alle 8.00), prova test_nbm_jtdx_full_import |
| 58 | Pacchetti Arch Linux x86_64/aarch64 | v58-arch (c1ae71538 non unito) | 40% | push + esecuzione del workflow su GitHub (lo decide IC8TEM); il commit con la correzione del percorso di qt5-build.sh non è in lavoro-locale |

### Compilate, non unite in lavoro-locale
| N. | Titolo breve | Ramo | % | Cosa manca |
|---|---|---|---|---|
| 101 | Collaudo W&P e tasto destro su Abilita TX | v101-wp-collaudo (eb0ed7284) | 90% | unita in rel170-beta e rel171; in lavoro-locale no; collaudo in aria |
| 102 | Collaudo guidato IC-7300 HF (solo 1.7.1) | v102-collaudo-ic7300 (442445abd) | 90% | unita solo in rel171 (installatore non ancora fatto); prova con l'IC-7300 vero |
| 103 | Le 5 prove rosse | v103-prove-rosse (91ed0f71f) | 90% | unita in rel170-beta/rel171; niente aria (solo prove) → 100% quando esce la versione |
| 104 | Compatta in 750 px | v104-compatta-750 (d621159d6) | 90% | unita in rel170-beta/rel171; MSHV in tedesco a 960 px ancora tagliata; prova trascinando la finestra |
| 105 | Indirizzi di rete controllati | v105-indirizzi (3373e98bb) | 90% | unita in rel170-beta/rel171; prova a vista della digitazione dal vivo |

### Nella 1.7.0 / 1.7.1, da collaudare in aria (tutte al 90%)
| N. | Titolo breve | Versione | Cosa manca |
|---|---|---|---|
| 0 | TX cambiata in aria dalla fase tardiva | 1.7.0 | collaudo in aria |
| 1 | FT8 3ª passata, CPU | 1.7.0 | PC vecchio vero |
| 2 | Orologio/DT, Correggi | 1.7.0 | clic su Correggi e TX con la correzione |
| 4 | Risposte al CQ DXCC+distanza | 1.7.0 | aria |
| 5 | Log quando parte il mio RR73 | 1.7.0 | aria |
| 6 | Wanted: chiamata automatica | 1.7.0 | aria |
| 7 | Hound automatico | 1.7.0 | aria con un Fox vero |
| 8 | Striscia «chi mi chiama» | 1.7.0 | aria |
| 9 | MSK144 somma delle trame | 1.7.0 | aria |
| 10/78 | FSK441 auto-sequenza IARU (blocco 1-4) | 1.7.0 | aria |
| 12 | PSK Reporter come conferma | 1.7.0 | aria |
| 19 | Airscatter + KST | 1.7.0 | aria con KST |
| 34 | DXCC/ATNO dal log locale, notifica | 1.7.0 | notifica di Windows vera |
| 36 | TCI (in parte) | 1.7.0 | SunSDR (il resto è la voce 120) |
| 47 | Potenza via CAT | 1.7.0 | IC-7300/7610/9700 |
| 50 | NB-smart | 1.7.0 | taratura con RSP1 |
| 55 | Decodifica con blocchi mancanti | 1.7.0 | aria |
| 73, 74 | MSK144 clic in thread, ogni ping in Attività di banda | 1.7.0 | aria MSK144 |
| 81, 85 | RR73 forzato col locatore; «poi CQ» | 1.7.0 | aria |
| 90 | Aggancio del nominativo (tasto destro su Abilita TX) | 1.7.0 | aria |
| 80 | Own Echo col Tx Shift | 1.7.1 | EME vero |
| 91 | AGC via TCI (+ manopola, d4afcd869) | 1.7.1 | SunSDR/ExpertSDR veri |
| 92, 93 | Offset QO-100 e banda QO-100 | 1.7.1 | SDR vero sul beacon |
| 93 | MSK144 F Tol 500 a ogni avvio | 1.7.1 | aria (IC8FAX) |
| 94 | Promemoria istanze multiple | 1.7.1 | a vista (primo avvio) |
| 95 | Vista MSHV in MSK144 compatta | 1.7.1 | a vista con IC8FAX |
| 96 | Clic del display MS e tempo reale | 1.7.1 | aria MSK144 senza TX |
| 97 | RX in un solo periodo | 1.7.1 | aria, zona affollata |
| 98 | Vista JTDX a 1440x900 | 1.7.1 | a vista da IZ7NLJ |
| 99 | W&P e Locatori in ogni vista, ☰ completo | 1.7.1 | aria |
| 100 | Schede in finestra separata | 1.7.1 | a vista |

## 3. Compilazioni 1.7.0 e 1.7.1 di stamattina e push

**`memoria/compilazione-10dic.md` NON ESISTE**: nessuna sessione ha scritto il resoconto delle compilazioni delle 6.30.
Quello che si vede sul disco alle 8.02:

- **1.7.0 beta**: compilazione partita **alle 7.34** (non alle 6.30) con `compila-170b.sh`: sorgente `src-170b` sul ramo
  `rel170-beta` (3f66a4c8b = lavoro-locale b9f683a72 + voci 101, 103, 104, 105), cartella `wsjtx-build-170b`, prove accese,
  `-j 2`. Alle 8.02 il registro `compila-170b.log` è al **44%**. Nessun installatore, nessuno SHA-256, ctest non ancora partito.
- **1.7.1**: ramo `rel171` pronto alle 7.48 (dbfcc0fb5 = rel170-beta + voce 102 + voce 91 manopola), **compilazione non ancora
  partita**: nessuno script né registro.
- **Installatori**: in `installer\` l'ultimo resta `NBMODES-IC8TEM-1.7.0-windows-x64-setup.exe` del 9/12 ore 15.49
  (SHA-256 d7adae29…311faa). `SHA256.txt` non è cambiato da allora.
- **Rami lasciati fuori** (da quello che c'è nei due rami): dalla 1.7.0 beta la 102 (voluto) e la manopola della 91 (d4afcd869);
  da entrambe 106, 107, 108, 109, 110, 111, 122, 123 (non committate o non compilate in tempo), 58 (GitHub), 46-manuale.
- **Push su GitHub**: nessuno. Non c'è un ramo remoto `lavoro-locale`; il via per il push non risulta dato.
- In parallelo stanno compilando le voci 106, 107, 109, 110, 111, 122, 123 (`-j 2` ciascuna): il PC è molto carico e
  questo spiega il ritardo della 1.7.0 beta (la regola dice al massimo `-j 3` per compilazione).

## Cose da segnalare
- 106 e 110 sono finite secondo le note ma **non committate**: un errore nel worktree le perderebbe.
- `v58-arch` ha un commit (c1ae71538, «CRITICITA: percorso di qt5-build.sh») che non è in lavoro-locale: la 1.7.0 del 9/12 contiene
  il PKGBUILD senza quella correzione.
- La regola «si compila alle 6.30» non è stata rispettata: la 1.7.0 beta è partita un'ora dopo e la 1.7.1 non è ancora partita.
