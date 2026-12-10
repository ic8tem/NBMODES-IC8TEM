# 20 commit da assegnare a istanze nuove di Claude Code (10/12/2026, ore 8.30)

Richiesta di IC8TEM (9/12, ore 23): «in una nuova sessione alle 8.30 mi indichi 20 commit che possono essere copiati
come testo ed assegnati ad una nuova istanza di claude code».

Fonti: `memoria/regole.md`, `compilazione.md`, `stato-commit-10dic-0800.md`, `notte-10dic-voci-101-110.md`, le
`voce-*.md`; `src-fix/docs/COMMIT-MANCANTI.md` (lavoro-locale e80d3c52a); rami e worktree esistenti alle 8.30.
Scelta: voci NON scritte e senza ramo; prima le 16 senza collaudo in aria (112-116, 118, 119, 134-142), poi le 4 che
in aria vanno provate (117, 120, 143, 144). Nessuna richiede decisioni aperte di IC8TEM.
Numeri: 112-120 sono le schede del 10/12 mattina (nessun ramo creato); 121 scartata (vedi in fondo); 124-131 restano
alle voci 122/123; 132 e 133 hanno già un ramo; quindi i nuovi partono da 134.

| N. | Ramo | Cosa | Aria |
|---|---|---|---|
| 112 | v112-ft8-activity | FT8 Activity: un solo comando, setChecked(false) | no |
| 113 | v113-rotella | Rotella su caselle e tendine solo dopo un clic | no |
| 114 | v114-mio-continente | Filtro «nascondi il mio continente» | no |
| 115 | v115-applica-5 | «Applica» 4 frequenze su 5: niente canali saltati in silenzio | no |
| 116 | v116-wae-cty | Prova WAE (IT9/IG9/IH9) sul cty.dat vero | no |
| 118 | v118-striscia-spettro | Striscia dell'istanza sulla finestra Spettro | no |
| 119 | v119-traduzioni-19 | Stringhe nuove nelle 19 lingue storiche + 33 voci senza contesto | no |
| 134 | v134-mshv-960-de | Vista MSHV in tedesco a 960 px: frequenza tagliata | no |
| 135 | v135-riquadro-rosso | Riquadro rosso alto ~100 px nella compatta allargata | no |
| 136 | v136-fumetto-info | Info nominativo come fumetto nella vista compatta | no |
| 137 | v137-hamqth | HamQTH nell'Info nominativo (prove con XML finti) | no |
| 138 | v138-1366-mshv-jtdx | Viste MSHV e JTDX a 1366x768 (finestra 907 px, Tx1-Tx6 schiacciati) | no |
| 139 | v139-wav-periodo | WAV MSK144 con il nome del periodo dopo | no |
| 140 | v140-tci-prova-instabile | Prova TCI instabile split_and_tx_vfo_settle_before_ptt | no |
| 141 | v141-riordino-mancanti | COMMIT-MANCANTI: righe doppie nei capitoli 2 e 3 | no |
| 142 | v142-jtdx-900-wav | Vista JTDX 1440x900 provata con decodifiche vere dal WAV | no |
| 117 | v117-superfox | SuperFox riconosciuto anche in FT8 normale | sì |
| 120 | v120-tci-robusto | TCI: il resto della voce 36 (radio non chiusa, potenza SDR) | sì (SDR) |
| 143 | v143-airscatter-thread | Airscatter/KST: primo calcolo del giro fuori dalla GUI | sì (KST) |
| 144 | v144-ft8-deboli | FT8: decodifiche deboli dove costano poco (sync8) | sì |

---

## Voce 112

```text
VOCE 112 — FT8 Activity: un solo comando e spegnimento che funziona davvero (voce 15 di COMMIT-MANCANTI)

COSA FARE E PERCHÉ
In NBMODES ci sono due comandi per la stessa cosa: m_nbmFt8Activity (chiave NBM/Ft8Activity, creato in
nbmBuildMockupLayout, collegato a triggered -> nbmSetFt8Activity) e m_nbmActAct (chiave NBM/Activity/On, creato in
nbmSetupAircraft), e solo il secondo ha la logica del mercoledì. Decisione di IC8TEM (3/12): «rimuovere il doppione di
menu e portare l'auto-mercoledì anche sul toggle comportamentale».
Difetto: in widgets/mainwindow_nbmlayout.cpp (circa righe 9644 e 13667) si fa m_nbmFt8Activity->setChecked (false);
l'azione è collegata a triggered, quindi nbmSetFt8Activity non riparte: il limite del «già lavorato dalla serata»,
la Multi Answer a 1 slot e NBM/Ft8Activity restano accesi.
Fare: un solo comando «FT8 Activity»; lo spegnimento automatico fuori dall'orario del mercoledì spegne anche il
comportamento (1 slot, già lavorato); le due chiavi salvate si fondono una volta sola (chi aggiorna non perde la scelta).

FILE E FUNZIONI DA GUARDARE
- widgets/mainwindow_nbmlayout.cpp: nbmSetFt8Activity, nbmActivityCheckWindow, nbmActivityOptions, nbmSetupAircraft
  (m_nbmActAct), nbmBuildMockupLayout (m_nbmFt8Activity), timer dell'Activity (~riga 12147).
- widgets/mainwindow.cpp (~riga 9131, chiamata di nbmActivityCheckWindow).
- widgets/mainwindow_multianswer.cpp: nbmMaSlotsEffective.
- Logica pura (orario, mercoledì, fusione delle chiavi) in un'intestazione nuova, es. widgets/NbmFt8Activity.hpp.

«FATTO» VUOL DIRE
- Nel menu e nel ☰ c'è un solo comando FT8 Activity.
- QtTest nuova (es. test_nbm_ft8_activity) con data finta: mercoledì in orario = acceso; giovedì / fuori orario =
  spento e NBM/Ft8Activity false, limite del già lavorato tolto, MA di nuovo con gli slot dell'operatore; impostazioni
  vecchie con due chiavi diverse -> una sola. Tutto verde, con i numeri.
- Prova a vista in --test-mode con una foto del menu.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v112 -b v112-ft8-activity lavoro-locale
- Compilazione in wsjtx-build-v112 con -j 2: copia build-v98.sh in build-v112.sh cambiando solo cartelle e versione
  (src-v112, wsjtx-build-v112, 1.7.1-v112); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v112 --test-mode --rig-name=prova-v112
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-112-ft8-activity.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 113

```text
VOCE 113 — La rotella cambia caselle numeriche e tendine solo dopo un clic (voce 32 / V6)

COSA FARE E PERCHÉ
Richiesta di IC8TEM: «la rotella cambia caselle numeriche e tendine solo dopo un clic sul campo». Oggi, scorrendo le
Impostazioni con la rotella, il cursore che passa sopra una casella numerica o una tendina ne cambia il valore senza
volerlo. WheelEventForwarder / forwardWheelEvents (widgets/SettingsDialogLayout.cpp, ~righe 99 e 448) vale solo per
l'elenco dei colori (highlighting_list_view); register_settings_focus_page in Configuration.cpp non filtra la rotella.
Fare: QAbstractSpinBox e QComboBox delle Impostazioni senza fuoco passano la rotella alla pagina (che scorre); dopo un
clic sul campo (fuoco) la rotella cambia il valore. Focus policy Qt::StrongFocus. Non toccare i cursori dei volumi
della finestra principale (O4: lì la rotella sopra il valore è voluta).

FILE E FUNZIONI DA GUARDARE
- widgets/SettingsDialogLayout.cpp: WheelEventForwarder, forwardWheelEvents.
- Configuration.cpp: register_settings_focus_page.
- tests/unit/common/test_configuration_dialog_layout.cpp: wheelEventsScrollThePage.

«FATTO» VUOL DIRE
- wheelEventsScrollThePage allargata: casella numerica e tendina senza fuoco -> valore invariato e pagina scorsa;
  con fuoco -> valore cambiato. Verde, con i numeri.
- Prova a vista in --test-mode (Impostazioni aperte, foto prima/dopo di una rotella simulata se possibile).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v113 -b v113-rotella lavoro-locale
- Compilazione in wsjtx-build-v113 con -j 2: copia build-v98.sh in build-v113.sh cambiando solo cartelle e versione
  (src-v113, wsjtx-build-v113, 1.7.1-v113); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v113 --test-mode --rig-name=prova-v113
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-113-rotella.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 114

```text
VOCE 114 — Filtro «nascondi il mio continente» (voce 37 / JTDX-2)

COSA FARE E PERCHÉ
Come in JTDX: una scelta che nasconde in Attività di banda le righe delle stazioni del mio continente (il continente si
ricava da cty.dat col mio nominativo). Regola fissa: i messaggi per me (con il mio nominativo) e quelli del DX del QSO
in corso non si nascondono MAI, come per gli altri filtri. «Solo CQ» esiste già (cbCQonly).
La finestra Filtri unica (voce 65, ramo b7-filtri-unica) è già in lavoro-locale: la casella va lì.

FILE E FUNZIONI DA GUARDARE
- widgets/mainwindow_nbmlayout.cpp: nbmLoadFilter (~riga 10805, NBM/Filter/Continents), nbmFilterAccepts,
  nbmFilterDialog.
- logbook/NbmFilters.hpp: nbm::DecodeFilter.
- widgets/NbmHunt.hpp: il segnaposto "!MY" della Caccia (da riusare per «mio continente»).
- tests/unit/common/test_nbm_decode_filter.cpp.

«FATTO» VUOL DIRE
- Chiave nuova (es. NBM/Filter/HideMyContinent, spenta di serie).
- test_nbm_decode_filter allargata: riga del mio continente nascosta; riga del mio continente che contiene il mio
  nominativo mostrata; DX del QSO mostrato; altro continente mostrato; scelta spenta = nessun cambio. Verde, numeri.
- Stringhe nuove almeno in italiano (le altre lingue con le voci 108/119).
- Foto della finestra Filtri in --test-mode.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v114 -b v114-mio-continente lavoro-locale
- Compilazione in wsjtx-build-v114 con -j 2: copia build-v98.sh in build-v114.sh cambiando solo cartelle e versione
  (src-v114, wsjtx-build-v114, 1.7.1-v114); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v114 --test-mode --rig-name=prova-v114
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-114-mio-continente.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 115

```text
VOCE 115 — Banda larga: «Applica» che prende 4 frequenze su 5 (voce 22, il resto)

COSA FARE E PERCHÉ
Nella finestra della banda larga (SDR), scrivendo 5 frequenze e premendo «Applica», ne sono partite 4 e la quinta è
sparita senza dire niente. Le righe doppie fra canali vicini sono già corrette (wide::DupFilter). Sospetti:
SdrAudioInput::applyDial (Audio/NbmSdrInput.cpp, ~riga 288) salta in silenzio i canali fuori dalla banda dell'SDR
(c'è solo la riga di registro «SDR: N canali a banda larga, fuori banda M»), e wide::parseDials scarta i valori ≤ 0,1.
Fare: nessun canale scartato in silenzio. La finestra dice quale frequenza non è partita e perché (fuori dalla banda
dell'SDR, con i limiti; oppure testo non capito); il registro elenca i canali partiti e quelli scartati.
Non serve il log di IC8TEM: si riproduce con l'SDR finto «file».

FILE E FUNZIONI DA GUARDARE
- widgets/NbmWideWatch.cpp: lambda di «Applica», setChannels, onDecoded.
- widgets/NbmWideModes.hpp: wide::parseDials.
- widgets/mainwindow_nbmlayout.cpp: nbmApplySdrConfig.
- Audio/NbmSdrInput.cpp: SdrAudioInput::applyDial.
- tests/unit/common/test_nbm_wide_modes.cpp.

«FATTO» VUOL DIRE
- test_nbm_wide_modes: caso con 5 dial di cui 1 fuori banda (4 partiti + 1 segnalato con il motivo) e caso del valore
  ≤ 0,1. Verde, numeri.
- Prova in --test-mode con l'SDR finto «file»: messaggio visibile, foto.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v115 -b v115-applica-5 lavoro-locale
- Compilazione in wsjtx-build-v115 con -j 2: copia build-v98.sh in build-v115.sh cambiando solo cartelle e versione
  (src-v115, wsjtx-build-v115, 1.7.1-v115); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v115 --test-mode --rig-name=prova-v115
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-115-applica-5.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 116

```text
VOCE 116 — Prova WAE sul cty.dat vero (voce 35 / V10)

COSA FARE E PERCHÉ
La logica WAE (IT9 Sicilia, IG9/IH9 Italia africana) è in logbook/AD1CCty.cpp (wae_parents_). In
tests/unit/logbook/test_ad1c_cty.cpp (~righe 306-320) ci sono già IG9, IT9 e IH9, ma solo con un cty.dat sintetico
scritto dalla prova. Manca la prova sul cty.dat vero che il programma installa (cty.dat in radice del repository).
Fare: un caso che carica il cty.dat vero del sorgente (percorso passato da CMake, es. una compile definition) e controlla
paese DXCC ed entità WAE per IT9xxx, IG9xxx, IH9xxx, IH9/IC8TEM, IC8TEM e un paio di nominativi di controllo.
Se il file vero dà un risultato diverso da quello sintetico NON cambiare i dati: scrivere cosa succede e perché.
È solo una prova: nessun cambio al programma se non serve.

FILE E FUNZIONI DA GUARDARE
- logbook/AD1CCty.cpp (wae_parents_, lettura del file), tests/unit/logbook/test_ad1c_cty.cpp, il CMakeLists della prova.

«FATTO» VUOL DIRE
- test_ad1c_cty verde con il caso nuovo, numeri; nella nota la versione del cty.dat usata (riga VER...).
- Niente compilazione del programma intero: basta il bersaglio della prova (NBM_TARGETS).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v116 -b v116-wae-cty lavoro-locale
- Compilazione in wsjtx-build-v116 con -j 2: copia build-v98.sh in build-v116.sh cambiando solo cartelle e versione
  (src-v116, wsjtx-build-v116, 1.7.1-v116); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v116 --test-mode --rig-name=prova-v116
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-116-wae-cty.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 118

```text
VOCE 118 — Striscia colorata dell'istanza sulla finestra Spettro (voce 60, il resto)

COSA FARE E PERCHÉ
Con più istanze affiancate (avviate con -r / --rig-name) la finestra principale ha una striscia di 3 px nel colore
dell'istanza (Vista › Colore dell'istanza…, chiave NBM/Instance/Color), titolo «NBMODES · <istanza>» e un'icona col
quadratino del colore. La finestra Spettro ha solo titolo «Spettro · <istanza>» e icona: manca la striscia di 3 px
(bozzetto G19 «Istanze-compatte-approvato», da seguire alla lettera).
Fare: stessa striscia di 3 px, stesso colore, sulla finestra Spettro (WideGraph), solo per le istanze con nome (come
per la finestra principale). Controllare anche la barra delle applicazioni: se l'icona col quadratino c'è già, non
aggiungere altro e scriverlo nella nota.

FILE E FUNZIONI DA GUARDARE
- widgets/mainwindow_nbmlayout.cpp: nbmApplyInstanceLook (striscia, icona e titolo), nbmApplyCompactSide.
- widgets/widegraph.cpp / widegraph.h (finestra Spettro).
- COMMIT-MANCANTI, sezione «Vista compatta: cosa manca — voce 60».

«FATTO» VUOL DIRE
- Foto in --test-mode della finestra principale e dello Spettro con la striscia (colore impostato nell'ini di prova
  prova-v118), vista normale e compatta; senza nome d'istanza nessuna striscia.
- Se possibile una QtTest piccola sul colore applicato; altrimenti dirlo.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v118 -b v118-striscia-spettro lavoro-locale
- Compilazione in wsjtx-build-v118 con -j 2: copia build-v98.sh in build-v118.sh cambiando solo cartelle e versione
  (src-v118, wsjtx-build-v118, 1.7.1-v118); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v118 --test-mode --rig-name=prova-v118
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-118-striscia-spettro.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 119

```text
VOCE 119 — Stringhe nuove nelle 19 lingue storiche e 33 voci senza contesto (voce 14)

COSA FARE E PERCHÉ
Le stringhe nuove di NBMODES restano in inglese nelle 19 lingue straniere storiche (ca, da, de, es, et, fr, hr, hu, ja,
lv, pl, pt, pt_BR, ru, sv, tr, uk, zh, zh_TW): dopo aa56b6b08 wsjtx_it.ts ha circa 135 voci nuove o cambiate (oggi
probabilmente di più: contarle). Inoltre 33 voci italiane sono «senza posizione» (stesso testo in un altro contesto,
es. QObject::tr in widgets/NbmHunt.cpp, «Latitude:» in Configuration.cpp) e in MainWindow ci sono 5 doppioni che
lrelease scarta (Hunt W&&P+, Shift+F6, FT8 Activity, Forever, %1 days).
ATTENZIONE: la voce 108 (ramo v108-lingue-nuove, in corso) lavora sulle 15 lingue NUOVE (cs, el, ko, lt, nb, nl, ro, sk,
ar, he, hi, id, is, th, ur): NON toccare quei .ts. Il suo metodo (node, un sottoagente per lingua, controllo dei
segnaposto) è in tools/traduzioni-v108/ del ramo v108: leggilo con git show v108-lingue-nuove:tools/traduzioni-v108/LEGGIMI.md
e copialo in tools/traduzioni-v119/. Sulla macchina non c'è Python (tools/update-translations.py non gira): script node,
lupdate-qt5 / lrelease-qt5 di MSYS2.

FILE E FUNZIONI DA GUARDARE
- translations/wsjtx_<lingua>.ts delle 19 lingue, translations/wsjtx_it.ts.
- I sorgenti delle 33 voci (tr() nel contesto giusto o QT_TRANSLATE_NOOP).
- tests/unit/common/test_l10n_loader.cpp.

«FATTO» VUOL DIRE
- lrelease-qt5 senza errori né avvisi sulle 19 lingue; tabella prima/dopo per lingua (stringhe NBMODES tradotte).
- Segnaposto %1/%L1/%n, a capo, & e && intatti (controllo automatico).
- test_l10n_loader verde; foto in --test-mode in de, ja e ru.
- Nella nota: traduzioni automatiche, nessun madrelingua le ha rilette.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v119 -b v119-traduzioni-19 lavoro-locale
- Compilazione in wsjtx-build-v119 con -j 2: copia build-v98.sh in build-v119.sh cambiando solo cartelle e versione
  (src-v119, wsjtx-build-v119, 1.7.1-v119); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v119 --test-mode --rig-name=prova-v119
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-119-traduzioni-19.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 134

```text
VOCE 134 — Vista MSHV in tedesco a 960 px: la frequenza è tagliata (resto della voce 104)

COSA FARE E PERCHÉ
La voce 104 (ramo v104-compatta-750, d621159d6) ha portato la vista compatta a 750 px con la fascia in alto che cede a
scalini. Resta aperto: nella vista MSHV in tedesco, a 960 px di larghezza, la frequenza in alto è ancora tagliata.
La 104 NON è ancora in lavoro-locale (è solo in rel170-beta/rel171): per questo il ramo parte da v104-compatta-750
(come la 101 partì da v99), non da lavoro-locale.
Fare: in MSHV a 960 px la frequenza resta intera in tutte le lingue; prima cedono le scritte meno importanti, con lo
stesso meccanismo a scalini della 104. Prima leggi C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-104-compatta-750.md.

FILE E FUNZIONI DA GUARDARE
- widgets/mainwindow_nbmlayout.cpp: riga in alto della vista MSHV, nbmRefreshCompactBar, fit().
- widgets/NbmCompactBarFit.hpp (o il nome che usa la 104), la QtTest della 104 (cercala con git show --stat d621159d6).
- Foto come in foto-v98.sh: NBM_TEST_GUI=1 NBM_GRAB=<png> NBM_GRAB_SIZE=960x700 NBM_GRAB_VIEW=mshv.

«FATTO» VUOL DIRE
- Foto prima/dopo a 960 px in de, it, en, fr, ru: frequenza intera.
- QtTest (quella della 104 allargata, o nuova) che controlla la larghezza della frequenza in de a 960 px. Verde, numeri.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo (ECCEZIONE: base v104-compatta-750, vedi sopra):
  git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v134 -b v134-mshv-960-de v104-compatta-750
- Compilazione in wsjtx-build-v134 con -j 2: copia build-v98.sh in build-v134.sh cambiando solo cartelle e versione
  (src-v134, wsjtx-build-v134, 1.7.1-v134); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v134 --test-mode --rig-name=prova-v134
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-134-mshv-960-de.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 135

```text
VOCE 135 — Riquadro rosso troppo alto nella vista compatta allargata

COSA FARE E PERCHÉ
Nota della voce 60 (O4, 9/12): «nella compatta allargata a 1500x950 il riquadro rosso prende ~100 px di altezza».
Il riquadro rosso degli errori (es. «nessuna radio», «nessun audio», che in --test-mode compare da solo) è un
NbmBannerLabel che si mette da solo il minimo giusto alla larghezza attuale; nella compatta larga resta però alto
come se fosse stretto.
Fare: l'altezza del riquadro segue le righe di testo vere alla larghezza attuale (più largo = meno righe), in tutte le
viste; nessun ritorno dei difetti corretti il 9/12 (pulsanti sopra Tx3-Tx6, colonna sotto il minimo).
Attenzione: anche la voce 104 (ramo v104-compatta-750, non ancora in lavoro-locale) tocca la compatta: guarda
git diff lavoro-locale v104-compatta-750 --stat ed evita le stesse righe.

FILE E FUNZIONI DA GUARDARE
- widgets/NbmBannerFit.hpp, widgets/mainwindow_nbmlayout.cpp (NbmBannerLabel, nbmApplyCompactSide,
  nbmFitMainArrangement), NbmNoHfwBox.
- COMMIT-MANCANTI, sezione «Vista compatta: cosa manca — voce 60» (blocco «Corretti nella prova»).

«FATTO» VUOL DIRE
- Foto prima/dopo in --test-mode nella compatta a 1500x950 e a 750x726, e nella vista normale a 1366x728.
- Altezza del riquadro misurata (nel registro o in una QtTest): a 1500 px una o due righe, non ~100 px. Numeri.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v135 -b v135-riquadro-rosso lavoro-locale
- Compilazione in wsjtx-build-v135 con -j 2: copia build-v98.sh in build-v135.sh cambiando solo cartelle e versione
  (src-v135, wsjtx-build-v135, 1.7.1-v135); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v135 --test-mode --rig-name=prova-v135
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-135-riquadro-rosso.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 136

```text
VOCE 136 — Info nominativo come fumetto nella vista compatta (voce 66, il resto)

COSA FARE E PERCHÉ
La voce 66 ha fatto la finestra Vista › Info nominativo (come «Call Info» di WSJT-Z): DXCC, continente, zone,
distanza/azimut, QSO già fatti letti dal log ADIF in sola lettura, novità in grassetto. Manca il fumetto nella vista
compatta: passando col mouse sul campo Nominativo DX (prestato nella colonna destra) compare un fumetto con gli stessi
dati, senza aprire la finestra.
Calcolo pigro: i dati si preparano solo quando serve il fumetto (PC vecchi, Win7 / 4 GB). Nessuna rete in più: se
c'è il QRZ.com già configurato si usa ciò che la finestra ha già in memoria, altrimenti solo cty.dat e log.

FILE E FUNZIONI DA GUARDARE
- widgets/NbmCallInfo.*, widgets/NbmCallInfoData.hpp, widgets/mainwindow_nbmcallinfo.cpp.
- widgets/mainwindow_nbmlayout.cpp: nbmApplyCompactSide (campo Nominativo DX prestato).
- tests/unit/common/test_nbm_callinfo.cpp; la demo con immagine del commit 37ad381a6.

«FATTO» VUOL DIRE
- Il testo del fumetto esce da una funzione pura provata in test_nbm_callinfo con log e cty finti (nuovo DXCC in
  grassetto, già lavorato, locatore assente). Verde, numeri.
- Foto in --test-mode della compatta col fumetto aperto (NBM_TEST_GUI e un nominativo finto).
- Nelle viste normale, MSHV e JTDX niente cambia.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v136 -b v136-fumetto-info lavoro-locale
- Compilazione in wsjtx-build-v136 con -j 2: copia build-v98.sh in build-v136.sh cambiando solo cartelle e versione
  (src-v136, wsjtx-build-v136, 1.7.1-v136); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v136 --test-mode --rig-name=prova-v136
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-136-fumetto-info.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 137

```text
VOCE 137 — HamQTH nell'Info nominativo (voce 66, il resto)

COSA FARE E PERCHÉ
Richiesta (voce 66): nome/indirizzo/locatore da QRZ.com XML se c'è l'abbonamento, «altrimenti HamQTH». QRZ.com è fatto
(utente in NBM/QrzXml/User, password nel portachiavi NBMODES-IC8TEM/qrz-xml, maschera «Accesso QRZ.com…»); HamQTH no.
Fare: fonte HamQTH (XML: login con utente e password -> id di sessione, poi richiesta del nominativo con prg=NBMODES),
usata quando QRZ.com non è configurato. Maschera «Accesso HamQTH…» uguale a quella di QRZ.com (utente nelle
impostazioni, password nel portachiavi, es. NBMODES-IC8TEM/hamqth, «Togli accesso»). Nessuna richiesta di rete se
l'accesso non è configurato; sessione rinnovata quando scade; errori nel riquadro, mai popup.
Le prove usano SOLO risposte XML finte: nessuna richiesta vera, nessuna credenziale vera. La prova con un accesso vero
la fa IC8TEM.

FILE E FUNZIONI DA GUARDARE
- widgets/NbmCallInfo.*, widgets/NbmCallInfoData.hpp, widgets/mainwindow_nbmcallinfo.cpp (parte QRZ.com da imitare).
- widgets/NbmKeychain.* (portachiavi).
- tests/unit/common/test_nbm_callinfo.cpp.

«FATTO» VUOL DIRE
- test_nbm_callinfo allargata con XML HamQTH finti: risposta buona, nominativo non trovato, sessione scaduta, errore di
  login, QRZ configurato = HamQTH non interrogato. Verde, numeri.
- Foto in --test-mode della maschera di accesso e della finestra con dati finti.
- Stringhe nuove almeno in italiano.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v137 -b v137-hamqth lavoro-locale
- Compilazione in wsjtx-build-v137 con -j 2: copia build-v98.sh in build-v137.sh cambiando solo cartelle e versione
  (src-v137, wsjtx-build-v137, 1.7.1-v137); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v137 --test-mode --rig-name=prova-v137
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-137-hamqth.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 138

```text
VOCE 138 — Viste MSHV e JTDX a 1366x768: finestra alta 907 px e Tx1-Tx6 schiacciati

COSA FARE E PERCHÉ
Nota della voce 101 (memoria/voce-101-wp-collaudo.md): «Viste MSHV e JTDX a 1366x768: la finestra resta alta 907 px e in
JTDX Tx1-Tx6 sono schiacciati». La voce 98 (vista JTDX a 1440x900, unita in lavoro-locale) dice invece che 1366x768
«ora entra»: la 101 partiva da v99, forse senza la 98.
Primo passo: verificare su lavoro-locale con le foto (come foto-v98.sh: NBM_TEST_GUI=1 NBM_GRAB=<png>
NBM_GRAB_SIZE=1366x728 NBM_GRAB_VIEW=mshv e =jtdx; finestra massimizzata e non). Se va già bene, niente codice: solo la
nota in memoria e la riga in COMMIT-MANCANTI che chiude il punto, con le foto.
Se non va: la finestra deve stare in 1366x728 (altezza utile con la barra di Windows) e Tx1-Tx6 non schiacciati, senza
rompere 1440x900 e 1920x1080. Attenzione alla voce 104 (ramo v104-compatta-750, non ancora unito): evita le sue righe.

FILE E FUNZIONI DA GUARDARE
- widgets/mainwindow_nbmlayout.cpp: nbmFitMainArrangement, disposizioni MSHV e JTDX, minimi della scheda Tx.
- memoria/voce-98-jtdx-900.md, memoria/voce-101-wp-collaudo.md.
- tests/unit/common: test_nbm_jtdx_tx_rows (voce 98).

«FATTO» VUOL DIRE
- Foto a 1366x728 in MSHV e JTDX (prima/dopo), e a 1440x900 e 1920x1040 per controllo.
- test_nbm_jtdx_tx_rows (o una prova nuova) che controlla l'altezza minima a 1366x728. Verde, numeri.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v138 -b v138-1366-mshv-jtdx lavoro-locale
- Compilazione in wsjtx-build-v138 con -j 2: copia build-v98.sh in build-v138.sh cambiando solo cartelle e versione
  (src-v138, wsjtx-build-v138, 1.7.1-v138); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v138 --test-mode --rig-name=prova-v138
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-138-1366-mshv-jtdx.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 139

```text
VOCE 139 — MSK144: il WAV salvato prende il nome del periodo DOPO

COSA FARE E PERCHÉ
Dalla voce 93 (memoria/voce-93-msk144.md, «guasto a parte, da aprire come voce nuova»): in MSK144, nei tratti senza TX,
il file WAV salvato prende il nome del periodo successivo. Esempio: l'audio del periodo 16:16:30 del registro è nel
file 161700. Il registro ha ragione (la decodifica automatica gira a fine periodo); il nome del file è sbagliato, e chi
riascolta i WAV (tester, banchi) cerca nel file sbagliato.
Prima controlla che non sia già corretto: il ramo v96-wav-nome (unito in lavoro-locale) contiene un solo commit sulla
voce 96 (clic del display MS); cerca anche git log --all --grep=WAV. Poi riproduci in --test-mode con un WAV MSK144
(samples/ del repository, NBM_TEST_WAVSTART) e il salvataggio «Salva tutto» acceso nell'ini di prova.
Fare: il nome del WAV è l'ora d'inizio del periodo che contiene davvero; vale anche per FSK441 e per i ping salvati.

FILE E FUNZIONI DA GUARDARE
- widgets/mainwindow.cpp: dataSink, fastSink, salvataggio del WAV (m_fnameWE, save_wave_file / saveWav),
  nbmFastDecodeLine; voce 9 «ping in WAV» (NbmPingDisplay.*).
- memoria/voce-93-msk144.md, memoria/voce-96-mskrtd-clic.md.

«FATTO» VUOL DIRE
- Logica del nome in una funzione pura con QtTest (fine periodo, periodo senza TX, cambio di periodo T/R 15/30 s,
  mezzanotte UTC). Verde, numeri.
- Prova in --test-mode: elenco dei WAV scritti con l'ora del periodo giusta (nel resoconto).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v139 -b v139-wav-periodo lavoro-locale
- Compilazione in wsjtx-build-v139 con -j 2: copia build-v98.sh in build-v139.sh cambiando solo cartelle e versione
  (src-v139, wsjtx-build-v139, 1.7.1-v139); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v139 --test-mode --rig-name=prova-v139
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-139-wav-periodo.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 140

```text
VOCE 140 — Prova TCI instabile: split_and_tx_vfo_settle_before_ptt

COSA FARE E PERCHÉ
Nel banco test_tci_transceiver_characterization il caso split_and_tx_vfo_settle_before_ptt passa a PC scarico e
fallisce sotto carico, anche sulla base lavoro-locale (non è della voce 36). Causa indicata dalla voce 36:
TCITransceiver::mysleep5 (Transceiver/TCITransceiver.cpp, ~riga 1892; chiamate ~632, 1392, 1396) esce subito se
un'altra attesa è già in corso, quindi lo split e il VFO TX possono non essere assestati prima della PTT.
Fare: capire se il difetto è del banco o del codice. Se è del codice (attese annidate), correggerlo in modo che l'attesa
annidata aspetti davvero (o che l'ordine sia garantito da un segnale, non dal tempo) e scrivere bene nella nota che la
correzione tocca il percorso TCI prima della PTT e va provata da IC8TEM con SunSDR/ExpertSDR. Se è del banco,
correggere solo il banco. Nessuna PTT vera: solo simulatore.

FILE E FUNZIONI DA GUARDARE
- Transceiver/TCITransceiver.cpp: mysleep5, tci_timer5_, do_tx_frequency, do_ptt, do_split.
- Il banco test_tci_transceiver_characterization e test_tci_sim_smoke, test_nbm_tci_link (trovali con git grep).
- COMMIT-MANCANTI voce 36 («Esito del banco 9/12»).

«FATTO» VUOL DIRE
- Il caso gira 20 volte di fila sotto carico (es. una compilazione -j 2 in corso o un processo che occupa CPU):
  prima N fallimenti, dopo 0. Tutto il banco TCI verde (numeri: 45/45, 13/13, 10/10 o quelli veri).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v140 -b v140-tci-prova-instabile lavoro-locale
- Compilazione in wsjtx-build-v140 con -j 2: copia build-v98.sh in build-v140.sh cambiando solo cartelle e versione
  (src-v140, wsjtx-build-v140, 1.7.1-v140); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v140 --test-mode --rig-name=prova-v140
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-140-tci-prova-instabile.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 141

```text
VOCE 141 — COMMIT-MANCANTI: righe doppie e superate nei capitoli 2 e 3 (solo documento)

COSA FARE E PERCHÉ
In docs/COMMIT-MANCANTI.md i capitoli 2 («commit da scrivere che non richiedono collaudo in aria») e 3 («che richiedono
collaudo in aria») hanno righe ripetute con stati diversi: nel capitolo 2 le voci 29, 31, 34, 39 compaiono due volte
(una vecchia «da fare», una «FATTA»); nel capitolo 3 le voci 2, 4, 5, 6, 7, 8, 47, 50 idem. Chi legge non capisce
cosa manca davvero.
Fare: una riga per voce, quella più recente; le voci fatte barrate (~~…~~) con ramo e stato come nelle altre; in fondo
ai due capitoli un rimando alle voci 101-144 (stato in memoria/stato-commit-10dic-0800.md e memoria/20-commit-10dic.md).
Toccare SOLO i capitoli 2 e 3: tutte le altre sessioni aggiungono righe in «Rami pronti» in cima al file, e così le
unioni non litigano. Non cancellare informazioni: se due righe dicono cose diverse, tenere entrambe le informazioni
nella riga rimasta. Qui non serve compilare né avviare il programma.

FILE E FUNZIONI DA GUARDARE
- docs/COMMIT-MANCANTI.md (capitoli 2 e 3, ~righe 268-350 in lavoro-locale e80d3c52a).
- git log / git branch per controllare lo stato di ogni voce prima di scriverlo.

«FATTO» VUOL DIRE
- git diff tocca solo le righe dei capitoli 2 e 3; nessuna voce sparita (elenco delle voci prima/dopo nel resoconto).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v141 -b v141-riordino-mancanti lavoro-locale
- Compilazione (qui non serve, è solo un documento) sarebbe in wsjtx-build-v141 con -j 2 copiando build-v98.sh.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout (qui non serve):
  timeout 120 bash avvia-prova.sh wsjtx-build-v141 --test-mode --rig-name=prova-v141
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-141-riordino-mancanti.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 142

```text
VOCE 142 — Vista JTDX a 1440x900 provata con decodifiche vere dal WAV (resto della voce 98)

COSA FARE E PERCHÉ
La voce 98 (IZ7NLJ, vista JTDX a 1440x900) ha tolto le righe tagliate a metà in Attività di banda e Frequenza RX, ma
«la prima riga tagliata non è verificata a vista con decodifiche vere» (memoria/voce-98-jtdx-900.md): le foto erano
senza decodifiche.
Fare: foto in --test-mode con decodifiche vere dal WAV FT8 di esempio del repository (samples/FT8/210703_133430.wav),
usando NBM_TEST_WAVSTART (decodifica i file DOPO quello indicato: copia il WAV due volte in una cartella di prova, come
fa memoria/voce-101-wp-collaudo.md) e NBM_GRAB_VIEW=jtdx, NBM_GRAB_SIZE=1440x900, poi 1366x728. Se la prima o l'ultima
riga è tagliata, correggere nel codice della voce 98; se no, chiudere il punto con le foto. Nominativo finto nell'ini
di prova (es. IZ0TST / JN61, come foto-v101.sh).

FILE E FUNZIONI DA GUARDARE
- foto-v98.sh, foto-v101.sh (in NBMODES-build), memoria/voce-98-jtdx-900.md.
- widgets/mainwindow_nbmlayout.cpp (righe intere in Attività di banda / Frequenza RX), test_nbm_jtdx_tx_rows.

«FATTO» VUOL DIRE
- Foto con decodifiche vere a 1440x900 e 1366x728: nessuna riga tagliata (descrivile nel resoconto).
- Se c'è codice: test_nbm_jtdx_tx_rows allargata e verde, numeri. Se no: solo nota e riga in COMMIT-MANCANTI.

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v142 -b v142-jtdx-900-wav lavoro-locale
- Compilazione in wsjtx-build-v142 con -j 2: copia build-v98.sh in build-v142.sh cambiando solo cartelle e versione
  (src-v142, wsjtx-build-v142, 1.7.1-v142); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v142 --test-mode --rig-name=prova-v142
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-142-jtdx-900-wav.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 117 (collaudo in aria)

```text
VOCE 117 — SuperFox riconosciuto anche in FT8 normale (voce 7, il resto) — RICHIEDE COLLAUDO IN ARIA

COSA FARE E PERCHÉ
La voce 7 (Hound automatico, nella 1.7.0) riconosce un Fox dai messaggi composti e passa da sola in Hound, con la coda
del Fox e il ritorno all'FT8 normale. Decisione di IC8TEM: «passaggio automatico in Hound quando c'è un Fox/SuperFox
(sopra i 1000 Hz)». Manca il SuperFox: in FT8 normale non si decodifica (il suo decoder gira solo in Hound), quindi non
viene mai riconosciuto.
Fare: in FT8 normale, con la scelta Modo › «Hound automatico…» accesa, riconoscere un SuperFox sopra i 1000 Hz e
passare in Hound come per il Fox. Leggero per i PC vecchi: il controllo del SuperFox si fa solo con la scelta accesa,
allocato al primo uso, al massimo una volta per periodo; con la scelta spenta zero costo. Nessuna TX accesa da sola.

FILE E FUNZIONI DA GUARDARE
- HoundAutoTracker.* (logica pura), widgets/mainwindow_houndauto.cpp, widgets/mainwindow_slots.cpp configureHound,
  widgets/mainwindow.cpp readFromStdout.
- lib/superfox/ (sfox_ana.f90 e il resto), come il decoder viene lanciato in Hound (opzioni di jt9/nbmodes-decoder).
- tests: test_hound_auto_tracker.

«FATTO» VUOL DIRE
- test_hound_auto_tracker allargata con un SuperFox finto (passaggio, ritorno, nessun passaggio con TX acceso). Verde.
- Prova in --test-mode con un WAV SuperFox sintetico (generatore di WSJT-X se c'è nel repository, es. sfoxsim; se non
  c'è, dirlo) e NBM_TEST_WAVSTART: passaggio in Hound visibile, nessuna PTT. Misura CPU con e senza la scelta.
- Collaudo in aria con un SuperFox vero: lo fa IC8TEM (scrivilo nella nota).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v117 -b v117-superfox lavoro-locale
- Compilazione in wsjtx-build-v117 con -j 2: copia build-v98.sh in build-v117.sh cambiando solo cartelle e versione
  (src-v117, wsjtx-build-v117, 1.7.1-v117); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v117 --test-mode --rig-name=prova-v117
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-117-superfox.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 120 (collaudo con SDR vero)

```text
VOCE 120 — TCI robusto: il resto della voce 36 — RICHIEDE COLLAUDO CON SunSDR/ExpertSDR

COSA FARE E PERCHÉ
La voce 36 (nella 1.7.0) ha fatto: riconnessione ogni 5 s, caduta in TX gestita, frequenza rifiutata che non avvelena
il collegamento, messaggi spezzati. Restano:
1. Configuration::impl::handle_frequency_result (Configuration.cpp, ~riga 8959) chiude ancora la radio sui «Failed»:
   per il TCI una frequenza rifiutata deve dare solo l'avviso, senza chiudere.
2. La potenza dell'SDR (drive_ in Transceiver/TCITransceiver.cpp) non arriva al cursore: col TCI il cursore «Potenza»
   della voce 47 (widgets/NbmRfPowerControl.*) dice «non disponibile»; deve leggere e (solo su comando dell'operatore)
   scrivere drive.
3. do_txvolume imposta solo txAtten: allinearlo a ciò che fa JTDX-VU con il TCI.
4. Eco della frequenza TX con Fake It (EmulateSplitTransceiver::handle_update): verificare col simulatore che non
   diventi una nuova frequenza RX.
Mai una scrittura di potenza all'apertura o nel polling; alla riconnessione la TX resta ferma.
La prova instabile split_and_tx_vfo_settle_before_ptt è della voce 140: non correggerla qui.

FILE E FUNZIONI DA GUARDARE
- Transceiver/TCITransceiver.cpp (do_frequency, do_tx_frequency, do_txvolume, gestore vfo/drive, do_start),
  Transceiver/NbmTciLink.hpp, Configuration.cpp handle_frequency_result, widgets/NbmRfPowerControl.*,
  Transceiver/Transceiver.hpp (query_rf_power / set_rf_power della voce 47).
- Banco test_tci_transceiver_characterization, test_tci_sim_smoke, test_nbm_tci_link, test_nbm_tci_agc.

«FATTO» VUOL DIRE
- Casi nuovi nel simulatore TCI: frequenza rifiutata -> radio non chiusa, avviso; drive letto -> cursore; cursore
  mosso -> un solo drive scritto; nessuna scrittura all'apertura; eco Fake It ignorata. Tutto verde, numeri.
- Prova a vista in --test-mode con il server TCI finto (127.0.0.1), foto del cursore Potenza. Nessuna PTT vera.
- Collaudo con SunSDR/ExpertSDR veri: lo fa IC8TEM (scrivilo nella nota).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md, memoria/compilazione.md e memoria/voce-91-tci-agc.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v120 -b v120-tci-robusto lavoro-locale
- Compilazione in wsjtx-build-v120 con -j 2: copia build-v98.sh in build-v120.sh cambiando solo cartelle e versione
  (src-v120, wsjtx-build-v120, 1.7.1-v120); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v120 --test-mode --rig-name=prova-v120
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-120-tci-robusto.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 143 (collaudo in aria con la KST)

```text
VOCE 143 — Airscatter/KST: il primo calcolo del giro fuori dal thread della finestra (voce 19, il resto) — RICHIEDE COLLAUDO IN ARIA CON LA KST

COSA FARE E PERCHÉ
Valutazione della voce 19 (docs/V19-PROCESSO-ESTERNO.md): il costo vero di Airscatter è aircraft::windows() sul thread
della finestra, ~1,2 ms per aereo e per percorso; con 150 aerei x 100 utenti KST erano ~19 s di finestra bloccata.
Già fatti: prefiltro aircraft::mayGiveWindow (acceso, NBM/AS/Prefilter) e cache per locatore aircraft::GridWindowsCache
(un calcolo per locatore e per giro di 30 s). Resta, come scritto nella voce: «eventuale thread per il primo calcolo del
giro». Fare: il calcolo del giro (prima riempitura della cache) in un solo thread di lavoro a bassa priorità; la
finestra riceve i risultati quando sono pronti e non si blocca mai; nessun calcolo doppio se il giro dopo parte prima
che il precedente finisca. Niente processo esterno (scartato dalla misura). PC vecchi: un thread solo.

FILE E FUNZIONI DA GUARDARE
- widgets/mainwindow_nbmlayout.cpp: nbmSetupAircraft, nbmAircraftPoll, nbmKstRows, AsState.
- I sorgenti di aircraft:: (cerca GridWindowsCache, mayGiveWindow), docs/V19-PROCESSO-ESTERNO.md.
- tests/unit/common/test_nbm_aircraft_prefilter.cpp.

«FATTO» VUOL DIRE
- QtTest: risultati del thread identici a quelli calcolati in linea (stessi 16 percorsi della prova del prefiltro,
  0 differenze); nessun giro sovrapposto. Verde, numeri.
- Misura in --test-mode a 144 MHz con dati finti (150 aerei, 100 utenti): tempo massimo di blocco della finestra prima
  e dopo (registro).
- Collaudo in aria a 144 MHz con la KST aperta: lo fa IC8TEM (scrivilo nella nota).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v143 -b v143-airscatter-thread lavoro-locale
- Compilazione in wsjtx-build-v143 con -j 2: copia build-v98.sh in build-v143.sh cambiando solo cartelle e versione
  (src-v143, wsjtx-build-v143, 1.7.1-v143); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v143 --test-mode --rig-name=prova-v143
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-143-airscatter-thread.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

## Voce 144 (collaudo in aria)

```text
VOCE 144 — FT8: più decodifiche deboli dove costano poco (voce 1, il resto) — RICHIEDE COLLAUDO IN ARIA

COSA FARE E PERCHÉ
La voce 1 (nella 1.7.0) ha reso il decoder FT8 a un thread più leggero (3ª passata saltata se la 2ª non ha sottratto
niente: CPU -4/-13%, righe identiche). Le decodifiche deboli in più sono rimaste da fare: le 4 passate a soglia 1,1
davano +0,5% di righe per fino a +31% di CPU e IC8TEM ha scelto di NON tenerle (niente 4 passate, niente 3ª a soglia 1,2).
Fare, come scritto nella voce: cercare righe deboli dove costano poco, cioè passate pesanti solo vicino ai segnali e
meno candidati inutili in sync8. Obiettivo: più righe vere, zero false nuove, CPU al massimo +5% (PC vecchi: la fase
tardiva non deve spegnersi più spesso). Se non si arriva all'obiettivo NON si committa codice: si scrivono le misure
nella nota (anche questo è un risultato).

FILE E FUNZIONI DA GUARDARE
- lib/ft8_decode.f90, lib/ft8/sync8.f90, sync8d.f90 (decoder beta8 a un thread, quello che usa la fase tardiva con -8 -d 3).
- Il multithread lib/ft8var/ e la fase tardiva lato C++ NON si toccano.
- Banco della voce 1 in C:\Users\IC8TEM\Documents\NBMODES-build\bench-v1 (gen.js, insiemi sintetici A e B, semi 7 e 11).
  Gli insiemi «real»/«real2» sono registrazioni di IC8TEM: solo lettura, mai copiate né citate nei commit.
- COMMIT-MANCANTI voce 1 (stato del 9/12, numeri di partenza: A 303/482, B 294/485, CPU A 51,1 s, B 51,3 s).

«FATTO» VUOL DIRE
- Tabella prima/dopo sui 4 insiemi, 2 giri intercalati, processo legato a 1 core: righe vere, false, CPU.
- ctest delle prove FT8 esistenti verde.
- Collaudo in aria e sul PC vecchio: lo fa IC8TEM (scrivilo nella nota).

REGOLE FISSE
- Rispondi e scrivi SOLO in italiano (anche commit, note e resoconto).
- Progetto NBMODES-IC8TEM (fork di WSJT-X, Qt5, MSYS2 UCRT64) in C:\Users\IC8TEM\Documents\NBMODES-build.
  Leggi prima memoria/regole.md e memoria/compilazione.md.
- Worktree e ramo: git -C C:/Users/IC8TEM/Documents/NBMODES-build/src-fix worktree add ../src-v144 -b v144-ft8-deboli lavoro-locale
- Compilazione in wsjtx-build-v144 con -j 2: copia build-v98.sh in build-v144.sh cambiando solo cartelle e versione
  (src-v144, wsjtx-build-v144, 1.7.1-v144); lancialo col bash di Git; NBM_TARGETS per i soli bersagli che servono.
  Non toccare src-v*/wsjtx-build-v* di altre sessioni.
- nbmodes.exe SOLO così, sempre con timeout:
  timeout 120 bash avvia-prova.sh wsjtx-build-v144 --test-mode --rig-name=prova-v144
  Mai la radio vera, mai TX, mai avvio a mano o con open_application.
- Niente push.
- git add file per file; mai docs/OSSERVAZIONI-IC8TEM.md, mai receive-reference-apply.dat, mai dati personali
  (ini, log, ADIF, CSV, WAV, credenziali, nominativi dei tester).
- Commit in italiano con l'ultima riga: Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
- QtTest in offscreen: QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts, uscita con -o file,txt.
- Alla fine: una riga nel tuo docs/COMMIT-MANCANTI.md (sezione «Rami pronti») e il file
  C:\Users\IC8TEM\Documents\NBMODES-build\memoria\voce-144-ft8-deboli.md.
  Resoconto: hash, ramo, prove (numeri), foto, cosa non è verificato.
```

---

## Voci scartate e perché

| Voce | Perché no |
|---|---|
| 121 Multi Answer della compatta come bozzetto | già fatta l'8/12 sera in `v60-istanze` (stato «N/N slot · coda N», tabella degli slot, CODA, piè di pagina), unita in lavoro-locale (`nbmRefreshCompactMa`). La scheda del 10/12 è superata |
| 60r Scala dello Spettro 500-3000 Hz | decisione di IC8TEM aperta |
| 70 Proposte dei menu | attende la colonna «Decisione» dell'Excel |
| Compatta a mezzo schermo 683x768 | IC8TEM 9/12: «per ora va così» |
| 34r Club Log online e Telegram | servono chiave API, credenziali e scelte sul canale Telegram |
| 12r Richieste PSK anche per le bande della sola banda larga | scritta «se serve»: decide IC8TEM |
| 58 Correzione del PKGBUILD Arch (c1ae71538) | già scritta; serve il push e il workflow su GitHub (decide IC8TEM) |
| 97 / 46 Manuale HTML/PDF | manca pandoc sulla macchina |
| 124-131 Chiavi JTDX/MSHV senza equivalente | numeri riservati alle voci 122/123, contenuto non ancora definito |
| 106-111, 122, 123, 132, 133 | già in corso sui loro rami |
| 11, 13, 41-44, 51, 61, 62 | lunghe (settimane) o servono hardware/registrazioni che non ci sono |
| 105r «Pending DNS lookup» con OK | lasciato com'era di proposito nella voce 105 |
| 108r Lunghezza dei testi tradotti nelle viste strette | dipende dalla 108, non ancora compilata |
