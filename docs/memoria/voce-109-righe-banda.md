# Voce 109: righe di Attività di banda tagliate a destra, pallino mancante (foto IU1TKT/IW1DQS)

Ramo `v109-righe-banda` commit 449a7c87e (da lavoro-locale b9f683a72), worktree `src-v109`, compilazione `wsjtx-build-v109` (`build-v109.sh`, -j2). Niente push.
Foto: `NBMODES-build/v109-shots/prima` e `dopo`. Script: `foto-v109.sh <cartella> [LxA ...]`.
- Viste normale e JTDX, a 1366x768 e 1920x1080.
- Due caratteri: quello di serie e Courier New 14 grassetto, come i tester. Lo script lo mette e lo toglie da solo nell'ini di prova.
- Le righe lunghe le mette il gancio di prova `NBM_BAND_DEMO` (solo con `NBM_TEST_GUI`).

## Causa
- Le righe sono NoWrap. Il pallino (il carattere di controllo col colore della notifica) sta alla colonna 42, poi vengono il paese e le sigle.
- Il pannello può essere più stretto di quelle colonne:
  - vista normale col divisore;
  - vista JTDX col carattere grande: il minimo «stretto» della voce 98;
  - mezzo schermo.
- Allora la riga usciva a destra e il pallino restava fuori vista. Nella vista normale a 1366 con Courier 14 si vedevano circa 38 caratteri.
- Con la barra orizzontale, e con `m_position` di MainWindow che rimette la posizione dopo ogni decodifica, la vista si poteva spostare a destra e si perdeva l'inizio delle righe.

## Correzione
- `widgets/NbmBandLineFit.hpp` (nuovo): `plan()` è una funzione pura che decide il taglio. Ci sono tre casi:
  - la riga sta: non si fa niente;
  - il pallino si vede: si taglia solo la coda e si mette «…»;
  - il pallino non si vede: si taglia prima e si disegnano «…», poi il pallino, poi i segni di fine riga (rombo, quadratini).
- `DisplayText`:
  - `setNbmElideLines` attiva il taglio;
  - `nbmRowFit` e `nbmMarkerAt` sono pubbliche, per le prove;
  - il taglio si disegna in `paintEvent`: il testo del documento non cambia, quindi doppio clic, menu e `nbmLineText` restano come prima;
  - la posizione del pallino si salva nel formato del blocco (`UserProperty + 72`); fuori dallo stile JTDX vale il ● LoTW in fondo;
  - col taglio acceso non c'è scorrimento orizzontale: barra spenta e valore sempre 0;
  - il fumetto sopra una riga tagliata mostra la riga intera.
- MainWindow accende il taglio per `decodedTextBrowser` e `decodedTextBrowser2`, in tutte le viste.

## Prove
- `test_nbm_band_line_fit`: 20/20.
  - Cinque casi della funzione pura.
  - DisplayText vero in FT8 stile JTDX, 7 righe lunghe, Courier New 10 e 14 grassetto, a 30/40/45/49/70 caratteri.
  - Col taglio spento, cioè come la 1.7.0, a 30 e 40 caratteri il pallino resta fuori vista in 7 righe su 7: è il difetto.
  - Col taglio acceso tutte le righe che non stanno sono tagliate, e il pallino è in vista in 7 righe su 7.
  - Il colore sullo schermo è giusto in 5 righe su 5 (letto dai pixel).
  - Lo scorrimento orizzontale resta a 0.
- Nelle prove in offscreen serve `QT_QPA_FONTDIR=C:/Windows/Fonts`: il CMakeLists lo mette.
- Trappola nella prova: lo stesso mittente sulla stessa frequenza nello stesso periodo resta una riga sola (regola anti-doppioni). Le righe finte devono avere frequenze diverse.

## Note
- Il CMakeLists è cambiato mentre girava la prima compilazione: `make` non conosceva il bersaglio nuovo. Serve `cmake .` nella cartella di compilazione.
- Non è verificato a mano il fumetto con la riga intera (in offscreen non c'è il mouse).
- La prima riga in alto tagliata a metà, nella vista normale, è un'altra cosa: la voce 98 l'ha corretta solo nella JTDX.

- test_displaytext 70/71: rossa solo callsMeStripFitsNarrowView, gia nota (font in offscreen).
