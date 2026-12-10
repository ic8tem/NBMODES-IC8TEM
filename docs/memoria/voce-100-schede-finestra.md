# Voce 100 — schede della colonna in una finestra separata

Richiesta di IC8TEM (9/12 sera): «queste informazioni mi metti opzionale da menu a tendina che io possa vederle in una finestra separata» (schede Stato, Code e liste, Decodifica della colonna destra).

Ramo `v100-schede-finestra` (a0cead085), worktree `src-v100`, compilazione `wsjtx-build-v100` (script `build-v100.sh`, -j2), foto con `foto-v100.sh`. Niente push.

## Cosa fa
- Voce Vista › Disposizione finestra › «Schede Stato e Decodifica in una finestra separata» (azione `m_nbmAsideWindowAct`, objectName `nbmActAsideWindow`); nel ☰ arriva perché il ☰ riporta tutta la barra dei menu.
- Spenta di serie; `NBM/Layout/AsideWindow` (scelta), `NBM/Layout/AsideWindowGeometry` (posizione, salvata 0,5 s dopo l'ultimo spostamento).
- `MainWindow::nbmSetAsideWindow (bool)` sposta `mk.asideScroll` (lo stesso riquadro con tutte le schede: nessun doppione) dal divisore `NbmBodySplitter` a `NbmAsideWindow` (QWidget Qt::Window figlio della principale, proprietà `nbmWindow` per lo sfondo del tema) e indietro con `insertWidget (1, …)`.
- Viste compatta/MSHV/JTDX: in `nbmApplyCompact` la colonna è visibile se `asideDetached || !narrow`; «Code e liste» resta nella colonna destra stretta come prima.

## Trappole
- La X chiude = voce spenta solo se l'evento è `spontaneous ()`: alla chiusura del programma la scelta resta accesa.
- Con la colonna staccata il divisore ha un solo widget: `NbmBodySplitter::apply` esce già con `count () < 2`.
- Al rientro va rimessa la larghezza massima di prima (`asideScrollMaxW`), se no la colonna si allarga oltre i 640 px.
- Solo la traduzione italiana è aggiunta (wsjtx_it.ts); le altre 36 lingue mostrano il testo inglese.

## Prove
- `NBM_GRAB_VIEW=<vista>,asidewin` (o `asidein`) e `NBM_GRAB_ASIDE=<png>` per la foto della finestra.
- Impostazioni di prova separate: `prova-v100` (voce spenta) e `prova-v100w` (accesa; il giro dopo parte già staccata = prova del ripristino).

## Stato al 10/12 (interruzione, cambio di account)
- Lavoro completo e committato: a0cead085 sul ramo `v100-schede-finestra`, nulla di non committato. Niente push.
- Provato solo a 1920x1080 (quattro viste, ripristino all'avvio, rientro). Da fare: 1366x768, tema scuro, unione in lavoro-locale insieme alla 99 (nessun conflitto atteso nel blocco nbmMenuArrangement), traduzioni nelle altre 36 lingue, ctest.
