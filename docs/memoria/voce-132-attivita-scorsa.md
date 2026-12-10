# Voce 132: Attività di banda scorsa a destra (IC8TEM, 1.7.0 di prova, 10/12)

Ramo `v132-attivita-scorsa`, worktree `src-v132`, compilazione `wsjtx-build-v132` (`build-v132.sh`, -j2). Niente push.
Foto: `NBMODES-build/v132-shots/` (`foto-v132.sh <cartella> [build]`).

## Sintomo
Le righe partono da metà, senza ora e dB. Il separatore si legge «26-12-10 – …» senza il «20». Due linee arancio/rosse
passano sopra e sotto una riga.
Righe e separatore perdono tutti e due 9 caratteri, quindi è la barra orizzontale ferma a ~9 colonne, non un taglio del testo.

## Cause
1. **`m_position` di JTDX** (`MainWindow::ScrollBarPosition`, collegato a `sliderMoved` della barra orizzontale). Basta
   trascinare la barra una volta: la posizione si ricorda e in sette punti di mainwindow.cpp
   (`if(m_position != 0) …->setValue(m_position)`) si rimette dopo ogni decodifica. Le righe con ●paese e «I a1»
   escono dal pannello, quindi trascinarla per vederle è naturale.
2. **Vista ferma in alto** (non «in diretta»): `insertText` non chiama `ensureCursorVisible`. Uno scorrimento orizzontale
   (rotella o touchpad di lato, selezione trascinata, clic vicino al bordo destro) restava.
3. **Linee fuori posto**: la striscia «mi chiamano» (QLabel con cornice rossa) e il pulsante «torna alle decodifiche»
   sono figli della viewport. `QTextEdit::scrollContentsBy` fa `viewport()->scroll(dx, dy)`, che sposta anche i figli.
   Si rimettevano a posto solo sullo scorrimento verticale. Con dx ≠ 0 la cornice andava a sinistra: il bordo sinistro
   fuori vista, quelli sopra e sotto come due linee orizzontali.

## Correzione
- `ScrollBarPosition` non ricorda più niente: `m_position` resta 0 e i sette ripristini non fanno nulla.
- `DisplayText::nbmScrollLeft()` rimette la barra orizzontale al minimo. Si chiama alla fine di `insertText`,
  `new_period`, `setContentFont` e `highlight_callsign`, e dopo il clic, il rilascio e il doppio clic.
- `horizontalScrollBar()::valueChanged` → `updateReturnToLiveButton()` (che rifà anche la striscia): la striscia e il
  pulsante tornano al loro posto.
- La barra si può ancora trascinare per leggere la coda di una riga lunga; alla riga nuova si torna a sinistra.
- Unita la voce 109 (`v109-righe-banda`, 449a7c87e): righe tagliate con «…» e `setNbmElideLines(true)` su tutti e due
  i pannelli. Barra orizzontale `AlwaysOff` e rimessa a 0 su `valueChanged`, quindi nel programma la 109 da sola
  ferma già lo scorrimento. Non c'è contraddizione: c'è un solo collegamento su `valueChanged` (taglio acceso → 0;
  altrimenti si rimettono a posto striscia e pulsante). La 132 aggiunge la fine di `m_position` e il ritorno a
  sinistra quando il taglio è spento.

## Prove
- `test_displaytext::bandActivityStaysScrolledLeft`: pannello largo 260 px e righe lunghe. Barra a destra, poi riga
  nuova (vista in diretta e ferma in alto), nuovo periodo con separatore, evidenza, clic e rilascio al bordo: ogni
  volta `horizontalScrollBar()->value() == 0`. La striscia non si sposta con la barra.
- Gancio `NBM_HSCROLL_DEMO` (con `NBM_TEST_GUI`, insieme a `NBM_CALLSME_DEMO`): rifà il trascinamento e il ripristino
  di JTDX. Scrive nel log verbose «voce 132: barra orizzontale X su Y»; X deve essere 0.
- ctest (prove ON, 957 prove): nessuna rossa nuova. `bandActivityStaysScrolledLeft` e `test_nbm_band_line_fit` sono
  verdi. Rosse già note: test_displaytext (solo callsMeStripFitsNarrowView), frequency_editors, operating_band,
  compact_controls(_scaled), best_sp (dalla voce 99, la corregge la 101).
- Foto `v132-shots/dopo/normal-1920x1080.png` e `normal-1440x900.png`: righe da «065815 - 5 …», separatore intero,
  barra a 0 su 216.
- Commit: 49ddc8ad6 (correzione), a67b1afa8 (unione della v109), 886960516 (prova col taglio della 109).
