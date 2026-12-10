# Voce 101 — collaudo di Wait & Pounce e del tasto destro su Abilita TX

Richiesta di IC8TEM (9/12 notte): «mi raccomando al commit per cui io clicco sul tasto destro "abilita tx" e il programma resta
in attesa di quel dx che è scritto nella casella del nominativo; poi con un commit fai un collaudo delle impostazioni del wait and pounce».

Ramo `v101-wp-collaudo` (da `v99-wp-menu`), worktree `src-v101`, compilazione `wsjtx-build-v101` (`build-v101.sh`, -j2),
foto e prove a vista con `foto-v101.sh` (risultati in `v101-shots/dopo`). Tabella: `src-v101/docs/COLLAUDO-WP.md`. Niente push.

## Difetti trovati e corretti
- **Ripetizioni senza risposta contro l'aggancio**: la regola (4 di serie) fermava la chiamata dell'aggancio alla 5ª TX
  invece di 12 (watchdog 6 min in FT8); con «poi CQ» cancellava il DX e passava al CQ. Ora non conta mentre l'aggancio chiama
  il suo DX. Regola tolta da guiUpdate in `widgets/NbmAutoSeqRepeat.hpp`.
- **W&P (e la risposta automatica ai CQ) mai scattati nelle viste compatta, MSHV e JTDX**: 13 controlli usavano
  `nbm::shown (respondComboBox)`, che guarda anche i genitori; quelle viste nascondono la scheda che contiene la tendina «CQ:».
  Ora `nbm::wp::respondAvailable` (conta solo se è nascosta la tendina stessa: modo, Auto Seq; e mai in modo SWL, dove W&P
  resta dormiente come in WSJT-X). Trovato col WAV FT8 di esempio.
- La tendina «CQ:» non c'era nel menu: ora `nbmMenuCqResponse` (☰ › In aria e Accessori › FT8/FT4), legata alla tendina.
- Clic W&P con Abilita TX acceso: prima silenzio, ora fumetto e barra di stato. Con «CQ: Nessuna» e tendina nascosta dalla
  vista, l'avviso va sul pulsante W&P (prima su un controllo invisibile).
- Fumetto di Abilita TX: diceva ancora «Right-click to … Wait & Pounce» (il tasto destro è l'aggancio dalla voce 99).
- `test_wsjtx_best_sp` falliva dalla voce 99: armava W&P col tasto destro su Abilita TX. Ora usa `nbmWaitPounceClick`.

## Cose da sapere
- `NBM_TEST_NO_TX` (solo --test-mode): Abilita TX si accende dalla strada vera, la trasmissione non parte mai (blocco unico in
  guiUpdate prima di `g_iptt = 1`). Tutte le prove a vista di questa voce lo usano.
- La configurazione di prova non ha il nominativo: senza, Tx1 diventa «<DX>» e il messaggio scelto è Tx6. `foto-v101.sh`
  scrive MyCall=IZ0TST, MyGrid=JN61 (finti) nell'ini di prova.
- `NBM_TEST_WAVSTART` decodifica i file DOPO quello indicato: in `v101-prove/wav` il WAV FT8 di esempio è copiato due volte.
- Nel WAV di esempio i CQ sono F5RXL e EA2BFM: con «CQ: il primo» W&P sceglie F5RXL.
- Viste MSHV e JTDX a «1366x768»: la finestra resta alta 907 px e in JTDX Tx1-Tx6 sono schiacciati (voci 98/104, non qui).
