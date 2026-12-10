# PONTE — lavoro della sessione cloud (claude.ai)

Questo file fa da ponte tra la sessione cloud su claude.ai e il nuovo account
Claude Code in locale. Riassume ciò che la sessione cloud ha fatto e i fili
ancora aperti, così al nuovo account non sfugge nulla di quanto deciso qui.
Da leggere dopo `RIPRENDERE.md`.

Sessione cloud di riferimento: `session_01V4JxYZqSUvWWvXo3yYhc2b`
Aggiornato: 2026-12-10.

## Regole (invariate, valgono anche qui)

- Solo italiano.
- Niente push / pubblicazioni / release senza il via esplicito di IC8TEM.
- Mai la radio vera.
- Le migliorie fatte di mia iniziativa vanno marcate con un commento nel codice
  (qui le ho marcate `IC8TEM-Claude`), così sono riconoscibili.

## Ramo `cloud-dev` (da riconciliare)

Sul repo `ic8tem/NBMODES-IC8TEM` c'è il ramo **`cloud-dev` a `7115055`** con 6
commit fatti in questa sessione cloud (3-4 dic). **Da verificare se sono già
rifatti/presenti nel lavoro locale (`rel172`, voci fino a 134) o se vanno
portati.** Elenco (dal più vecchio):

- `be3f1ad` — Log verboso: file unico senza limiti, non si ferma più (`WSJTXLogging.cpp`: tolti rotation_size/collector/scan_for_files sui due rami).
- `942890a` — Multi Answer MAP: niente «disable TX su 73» quando guidano gli slot simultanei (`widgets/mainwindow.cpp` ~8936, guardia `nbmMaDriving`). Risolveva lo stallo «si è fermato / non è partito» e l'SMSG non emesso.
- `d6dd106` — Multi Answer: clic su un segnale lo mette in coda come MSHV MAP (`nbmMaEnqueueClicked` in `widgets/mainwindow_multianswer.cpp`, aggancio in `handleDecodeSelection`).
- `a2d0932` — Validazione PSKReporter solo per segnali deboli, SNR ≤ -20 dB (`widgets/mainwindow_late.cpp`).
- `11b1ab3` — Card «Stato» comprimibile: ora si apre davvero (il corpo era un sotto-layout nudo che `makeCardCollapsible` non spostava; ora è in un QWidget contenitore). `widgets/mainwindow_nbmlayout.cpp`.
- `7115055` — Installatore: `CPACK_PACKAGE_NAME` non dice più «wsjtx» (= `NBMODES-IC8TEM`), senza rinominare `project()`. `CMakeLists.txt`.

Tutte compile-check locali OK in sessione; **da collaudare in aria** le due in
trasmissione (`942890a`, `d6dd106`).

## Pubblicazione periodica 12h

Il trigger di pubblicazione ogni 12 ore è scattato il **4/12 04:00 UTC** e l'ho
**tenuto fermo**: niente push su `collaudo`, non ri-schedulato. È **dormiente**.
Non ripubblicare doppioni; se si riprende la cadenza, decidere prima go/no-go.

## Skill Qt sull'account

- Installato il plugin **Qt Development Skills** (Qt Group): `qt-cpp-review`,
  `qt-cmake-project`, `qt-cpp-docs`, ecc. + MCP `qt-docs`.
- In sessione cloud è stata clonata anche la skill `qt6-cpp` (jessicalh) come
  reference (solo nella sessione cloud, non nel repo).

## Stato 1.7.2 (dalla sessione locale, per continuità)

- Prove fermate a **534/968** (nessuna rossa nuova fino a lì); pacchetto in coda
  fermato.
- Script versionati: `strumenti/build-locale/prove-172.sh` (rifà le prove) e
  `strumenti/build-locale/pacchetto-172.sh` (installer 1.7.2 + SHA256).
- Prossimo: finire le prove, creare il pacchetto con impronta SHA256, poi
  proporre a IC8TEM l'ordine dei lavori interrotti.
