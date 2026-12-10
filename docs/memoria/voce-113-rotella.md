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

## Stato al 10/12 (INTERROTTO per cambio di account)
- Commit: 3da4198d1 (codice e prova), poi commit «INTERROTTO:» con la riga in `docs/COMMIT-MANCANTI.md`.
- Fatto: filtro, aggancio in main.cpp, `test_nbm_wheel_guard` 11/11 (offscreen, `QT_QPA_FONTDIR=C:/Windows/Fonts`).
- Manca: compilazione completa di nbmodes.exe in `wsjtx-build-v113` (fermata a meta', `build-v113.sh`, -j 1);
  ctest completo (con WSJT_ENABLE_TESTS=ON, gia' configurato); prova a vista con
  `bash avvia-prova.sh wsjtx-build-v113 --test-mode --rig-name=prova-v113` dentro `timeout`
  (finestra principale: caselle Tx/Rx, F Tol, tendina banda; Impostazioni; waterfall con la rotella).
- Da valutare: estendere `wheelEventsScrollThePage` di test_configuration_dialog_layout col filtro installato.
