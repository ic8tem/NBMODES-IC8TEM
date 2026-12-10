# Voce 103 — le 5 prove rosse da tempo

Ramo `v103-prove-rosse` (da `lavoro-locale`), worktree `src-v103`, compilazione `wsjtx-build-v103` (`build-v103.sh`, -j2). Niente push.

Sbagliavano tutte le prove (o l'ambiente di prova), non il programma.

- `test_frequency_editors`: digita il punto decimale; con Windows in italiano il campo vuole la virgola. La prova ora usa la lingua C.
- `test_wsjtx_operating_band` (quella chiamata «operating_band»; l'unitaria `test_operating_band` passava): tre cause.
  Punto decimale («7.074» diventava 7074 MHz); testi tradotti (cercava «No FreqCal reference»); aspettava la finestra di
  errore radio bloccante, che dalla voce 31 non c'è più (banda rossa e nuovo tentativo). Ora lingua C solo con
  `--operating-band-test` (in `main.cpp`) e la prova apre da sé la finestra di errore.
- `test_displaytext::callsMeStripFitsNarrowView`: in offscreen «Courier» (font di serie) veniva sostituito da un font molto
  più largo (AcadEref, di AutoCAD). La prova usa Courier New; il programma accorcia già il testo quando non ci sta.
- `test_mainwindow_compact_controls` e `_scaled`: in offscreen non c'erano caratteri. `QT_QPA_FONTDIR=C:/Windows/Fonts`
  nell'ENVIRONMENT di CMake (come la voce 98).

## Cose da sapere
- Dopo aver cambiato `tests/unit/common/CMakeLists.txt` controllare che `CTestTestfile.cmake` sia rigenerato (qui è servito
  rilanciare `cmake`).
- `ctest -j2` completo: 955 prove. `q65sim_usage` e `echocallsim_usage` (tempo scaduto), `configuration_radio` e
  `tci_receive_ownership` (segfault) falliscono nel giro completo e passano rilanciate da sole.
- Resta rossa `test_wsjtx_best_sp`: dalla voce 99 il tasto destro su Abilita TX non arma più W&P. La corregge la voce 101
  (`v101-wp-collaudo`, eb0ed7284): da unire.
- Non cambiato (comportamento di WSJT-X): con Windows in italiano, «7.074» scritto nella casella della banda perde il punto.
