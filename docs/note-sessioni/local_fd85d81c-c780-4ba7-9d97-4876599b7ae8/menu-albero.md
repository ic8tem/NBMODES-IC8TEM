# Menu ad albero (5/12) — commit 467488f08

- Tutto il riordino è in `widgets/mainwindow_nbmmenus.cpp` (`MainWindow::nbmMenuTree`), chiamato a fine costruttore dopo tutte le voci aggiunte da codice.
- Le voci create da codice si trovano per objectName (`nbmAct*`, `nbmMenu*`), messo alla creazione.
- **Per aggiungere una voce di menu nuova:** crearla dove serve e darle un objectName; poi aggiungerla alla lista `place(...)` del menu giusto in nbmmenus.cpp.
  - Se non la si aggiunge, resta in fondo al menu in cui è stata creata. Il registro dettagliato lo segnala con la riga «Menu ad albero: voce non prevista».
- **Prove** (solo con NBM_TEST_GUI):
  - `NBM_MENU_DUMP=<txt>`: albero dei menu e tutte le QAction con i loro attributi.
  - `NBM_MENU_GRAB=<cartella>`: un png per ogni menu.
  - `NBM_MENU_POPUP=<png>`: apre davvero File › Salva e lo fotografa.
  - `NBM_MENU_FLAT=1`: salta il riordino, per confrontare con la barra di prima.
- Lo script usato per le prove è in `C:\Users\IC8TEM\AppData\Local\Temp\claude\s\903517866144\scratchpad\run.sh`.
  - Per l'elenco «prima»: `run.sh before 1`. Per «dopo»: `run.sh after 0`.
