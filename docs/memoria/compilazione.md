# Come si compila e si prova (Windows, MSYS2 UCRT64)

- Comando base:
  `MSYSTEM=UCRT64 CHERE_INVOKING=1 /c/msys64/usr/bin/bash -lc 'export USERPROFILE="C:\\Users\\IC8TEM" LOCALAPPDATA="C:\\Users\\IC8TEM\\AppData\\Local" PROCESSOR_ARCHITECTURE=AMD64 COMSPEC="C:\\WINDOWS\\system32\\cmd.exe" CCACHE_DISABLE=1; …'`
- Pacchetto: `NBM_SRC=<…>/src-head NBM_BUILD=<…>/wsjtx-tests-fix ./build-local.sh configure|build|package <VERSIONE>`; `src-head` è un worktree staccato: prima `git -C src-head checkout -q -f --detach lavoro-locale` (con nessuna compilazione in corso: i file bloccati restano vecchi). L'installatore va copiato in `installer\` con lo SHA-256.
- Se resta un moc vecchio (errori «has no member named …» in moc_mainwindow.cpp) cancellare `wsjtx_autogen`.
- Se `nbmodes-decoder.exe` è bloccato: `make wsjtx/fast -j 3`.
- Prove: `ctest` con `QT_QPA_PLATFORM=offscreen` e nel PATH `hamlib-prefix/bin`, `fftw-prefix/bin`, `/c/msys64/ucrt64/bin`; le scadute per carico si rilanciano da sole (`--rerun-failed`). Falliscono già da prima, non per le modifiche: test_frequency_editors, test_wsjtx_operating_band (virgola decimale italiana), test_displaytext::callsMeStripFitsNarrowView, test_mainwindow_compact_controls(_scaled) (font in offscreen), test_wsjtx_best_sp («Right-click did not activate Wait and Pounce», visto in v111, v132, v134).
- Prove grafiche `test_wsjtx_*` (best_sp, wait_features, operating_band…): servono `WSJT_ENABLE_TESTS=ON`. `build-local.sh configure` (pacchetto) lo mette a OFF: allora le opzioni `--best-sp-test` ecc. non esistono, il programma si apre normalmente e la prova va in timeout senza scrivere niente. Non è un blocco del codice (9/12 sera: scambiato per un difetto della voce 89). Prima di ctest: `cmake -DWSJT_ENABLE_TESTS=ON .`
- Foto di prova: `NBM_TEST_GUI=1 NBM_GRAB=<png> NBM_GRAB_SIZE=LxA NBM_GRAB_VIEW=normal|compact|mshv|jtdx`, foto dopo ~6 s, il programma non si chiude: usare `timeout`.
- Niente Python sulla macchina: script con node.
- Tempi: compilazione da zero 40-60 min col PC carico; incrementale pochi minuti; ctest completo ~30 min.

## Trappola: moc vecchio quando si spengono le prove (10/12)
Se una cartella compilata con `WSJT_ENABLE_TESTS=ON` viene riconfigurata con `build-local.sh configure` (che rimette OFF) per fare il pacchetto, `moc_mainwindow.cpp` resta quello vecchio e la compilazione si ferma con «'class MainWindow' has no member named 'liveAudioTest…' / 'ft8DecoderInvocation'».
Rimedio: dopo il configure, `rm -rf <cartella>/*_autogen` e ricompila.
