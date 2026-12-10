# Voce 113 (= voce 32 V6): la rotella cambia caselle e tendine solo dopo un clic

Ramo `v113-rotella` (da rel172), worktree `src-v113`, compilazione `wsjtx-build-v113`.

- Filtro unico sull'applicazione: `widgets/NbmWheelGuard.{hpp,cpp}`, installato in `main.cpp` subito dopo
  `installToolTipWrap`. Vale per ogni `QAbstractSpinBox` (caselle numeriche, data/ora) e `QComboBox`.
- Due mosse: su `QEvent::Polish` toglie il bit WheelFocus dalla politica del fuoco (Qt da' il fuoco con la
  rotella PRIMA dei filtri, quindi il filtro da solo non basta); su `QEvent::Wheel` a un campo senza fuoco fa
  `ignore()` e `return true`: Qt propaga l'evento rifiutato al genitore (pagina o area che scorre).
- Il fuoco vale anche «ricordato» (`window()->focusWidget()`), cosi' funziona con la finestra non attiva.
- Eccezioni: proprieta' `nbmWheelWithoutClick` = true, campi `NoFocus`, campi dentro finestre `Qt::Popup`.
- Non toccati: waterfall/spettro, liste, tabelle, QRG e Vol RX/TX (etichette), elenco aperto di una tendina.
  `MainWindow::wheelEvent` agisce solo col mouse sopra la QRG: la rotella rifiutata da una casella non la cambia.
- `NBM_WHEEL_GUARD=0` lo spegne (foto «prima»).
- La vecchia guardia delle Impostazioni (`FieldWheelGuard` in SettingsDialogLayout) resta: non da' fastidio.
- Lezione per le prove: gli eventi rotella mandati con `sendEvent` NON sono spontanei e Qt non li propaga ne'
  da' il fuoco. Per provare il comportamento vero usare `QSpontaneKeyEvent::setSpontaneous(&ev)`
  (`<QtTest/qtestspontaneevent.h>`) e mandarli al figlio sotto il mouse (la riga di testo della casella).
- Prova: `tests/unit/common/test_nbm_wheel_guard.cpp` (con la prova «senzaGuardia» che vede il difetto).
