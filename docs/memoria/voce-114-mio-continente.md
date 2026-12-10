# Voce 114 — filtro «nascondi il mio continente» (10/12)

- Il filtro c'era già: voce 37, commit c9a914701 (6/12, sessione cloud, mai compilato). Pillola «nascondi il mio
  continente» nella finestra Filtri, chiave `NBM/Filter/HideMyContinent` (spenta di serie), continente del mio
  nominativo da cty.dat in `nbmLoadFilter`, `nbm::DecodeFilter::accept` in `logbook/NbmFilters.hpp`, traduzione
  italiana già in `wsjtx_it.ts`. Funziona solo con «Filtri» accesi (come tutti i filtri della finestra).
- Lezione: prima di scrivere una voce «mai iniziata», cercare il numero vecchio (qui la 37) e `git log --all --grep`.
- Cosa ha fatto la 114 (ramo `v114-mio-continente`):
  - regola ferma «i messaggi per me non si nascondono MAI» spostata in `nbm::addressedToMe`/`nbm::alwaysShown`
    (NbmFilters.hpp), usata da `nbmFilterAccepts`: prima era `msg.contains(me)`, che con «IC8TEM/P» nascondeva
    «K1ABC IC8TEM -10» del mio continente. Ora vale anche il nominativo base, con o senza `<>`;
  - prova `test_nbm_decode_filter` allargata (`myContinentHiddenButNeverLinesForMe`): mio continente nascosto,
    altri continenti visti, righe per me del mio continente sempre viste (anche /P, IS0/…, `<…>`), DX in corso visto,
    scelta spenta = nessun cambio;
  - `NBM_FILTER_HIDEMINE_DEMO` (solo con NBM_TEST_GUI) accende la pillola per la foto; script `foto-v114.sh`,
    foto in `v114-shots/`.
  - foto: la pillola accesa (grassetto, `font-weight: 600` di NbmTheme) tagliava la prima lettera
    («ıascondi il mio continente», anche «decodifiche» e «cluster» al limite). Nella finestra Filtri la larghezza
    minima delle pillole ora si misura sul grassetto (+30 px); finestra da 1028 a 1062 px. Altre pillole del
    programma con lo stesso stile possono avere lo stesso difetto: controllare a vista quando si accendono.
- Esito: compilato in `wsjtx-build-v114` (-j1, `build-v114.log`), test_nbm_decode_filter 8/8 (ctest verde).
- La prova usa un `baseCall` semplificato al posto di `Radio::base_callsign` (Radio.cpp tira dentro troppe cose).
- Da provare in aria: con la pillola accesa, una stazione europea che mi chiama deve restare in Attività di banda.
