# Voce 99 — W&P e Locatori in ogni vista, menu ☰ completo

Richiesta di IC8TEM (9/12 sera): «il bottone wait and pounce va inserito ovunque, così come il bottone locatori e dx.
poi questi bottoni vanno anche inseriti nel menu a tendina. se mancano altre impostazioni dal menu a tendina, verifica e le inserisci».

Ramo `v99-wp-menu`, worktree `src-v99`, compilazione `wsjtx-build-v99` (script `build-v99.sh`, -j2), foto con `foto-v99.sh`. Niente push.

## Cose da sapere
- Wait and Pounce di WSJT-X 3.3 NON aveva un pulsante: si armava col tasto destro su Abilita TX (via `mousePressEvent` col
  fuoco sul pulsante). In NBMODES quel tasto destro è diventato l'aggancio del nominativo (voce 90). «Caccia W&P+» è un'altra
  cosa (da WSJT-Z): pulsante a parte, nella vista normale, e nel ☰ in cima.
- Ora c'è un'azione sola `nbmActWaitPounce` (spunta = variabile globale `pounce`), letta ogni 400 ms da `nbmWaitPounceSync`
  (pounce cambia in tanti punti di WSJT-X). Il clic chiama `nbmWaitPounceClick`, che è il vecchio codice del tasto destro.
- Pulsanti = `QToolButton::setDefaultAction` sulla stessa azione: stato uguale ovunque. QToolButton NON prende la visibilità
  dall'azione: la mette `nbm::wp::sync` (widgets/NbmWaitPounce.hpp), che rispetta la proprietà `nbmViewHidden`.
- Dove: vista normale riga 3 della scheda accanto a Caccia (`nbmNormalWp`, nascosto nelle viste con la fascia), fascia
  compatta/MSHV (`nbmCompactWp`), griglia JTDX riga 5 (`nbmJtdxWp` + `nbmJtdxGrid` «DXCC…»).
- Modi: FT8, FT4, FST4, Q65, MSK144 (anche i modi MS di MSHV, che girano come m_mode MSK144), JT65, JT9. No WSPR/FST4W/Echo/JT4.
- Locatori: azione `nbmActGridWindow` (Accessori › Finestre e ☰); i pulsanti di prima (`nbmAsideGrid`, `nbmCompactGrid`) restano.
- Menu ad albero: «Log…» va in File › Log in cima; i due benchmark si staccano da Vista PRIMA di `place(menuView)`, se no
  `place()` li lascia in fondo (riga di registro «voce non prevista») fino allo spostamento in Strumenti.
- Caselle della scheda Decodifica (NB2, drift, drift massimo, AP storico, Filtri, Lavorato per gruppo) hanno ora voci-specchio
  nel menu (figlie della casella); la casella resta la strada vera (impostazione, registro, file del decoder).
- Altre voci che stavano solo su pulsanti: modi MS di MSHV ed EME (azioni delle pillole) in Decodifica › Modo; la tendina
  della durata di Accorda (`nbmMenuTuneDuration`) anche in Strumenti › Potenza TX e ROS.
- Trappola della prova: il cambio di vista blocca la finestra per secondi; i timer a orari fissi si accavallano. La prova
  NBM_WP_CHECK passa le viste in catena (la vista dopo parte a controllo finito).
- Il tasto destro su Abilita TX armava insieme aggancio (voce 90, customContextMenuRequested) e W&P (mousePressEvent col fuoco):
  con CQ: Nessuna usciva l'avviso W&P e il fuoco andava su «CQ:». IC8TEM: «mi manca ancora di cliccare col tasto destro su
  abilita tx per aspettare il dx». Ora il tasto destro fa solo l'aggancio; NBM_WP_CHECK lo prova in ogni vista.
- Vista JTDX a 1366x768: Tx1-Tx6 schiacciati (problema della voce 98); la griglia ora ha 6 righe, avvisata la 98.

## Prove
- QtTest `test_nbm_wait_pounce` (quattro viste finte, ☰, spunte).
- A programma avviato: `NBM_TEST_GUI=1 NBM_WP_CHECK=<file>` passa le quattro viste e scrive OK/ERRORE; `foto-v99.sh` la lancia.
- Tabella della verifica del menu: `src-v99/docs/MENU-VERIFICA-99.md`.
