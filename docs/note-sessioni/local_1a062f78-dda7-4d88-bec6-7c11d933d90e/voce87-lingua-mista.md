# Voce 87 — parti dell'interfaccia in un'altra lingua (sessione v87, 9/12)

- Worktree `src-v87`, ramo `v87-qt-tr` (da `lavoro-locale` cdd80da1d). Build `wsjtx-build-v87` (script `build-v87.sh`).
- (a) «Cancel» in inglese: L10nLoader e' giusto (carica `:/Translations/qt_<lingua>.qm`), ma in MSYS2 manca
  `share/qt5/translations` (pacchetto mingw-w64-ucrt-x86_64-qt5-translations non installato), quindi il ciclo di
  CMakeLists non produce nessun `qt_xx.qm`. La correzione e' gia' nella voce 45 (L2a: `translations/qtbase/*.qm` +
  ricaduta in CMakeLists, NON ancora committata in src-v45). Nel ramo v87 NON c'e' (niente doppioni); per le foto
  ho applicato in locale, senza commit, la stessa ricaduta che punta a `src-v45/translations/qtbase`.
- (b) Stringhe portate a tr() / QCoreApplication::translate, 21 voci nuove in tutti i 22 `.ts` (en/en_GB unfinished):
  - collaudo all'avvio: «ingresso audio»/«uscita audio» -> tr("audio input"/"audio output") (mainwindow_nbmlayout.cpp,
    funzione nbmRunSelfTest, fuori dalla fascia compatta);
  - riepilogo aggiornamento CALL3.TXT (barra di stato + finestra): widgets/NbmCall3.cpp, contesto nuovo `nbm::Call3Updater`;
  - errori del pacchetto di aggiornamento (barra di stato «Package %1 not valid: %2»): widgets/NbmUpdater.cpp.
- Lasciati in italiano (solo registro tecnico o strumenti interni): righe COLLAUDO/LOG_*, collaudo automatico
  (rapporto.txt), finestra Collaudo Multi Answer (#ifdef NBM_COLLAUDO), banco AP-filtro, about.cpp (crediti in italiano:
  andrebbe deciso a parte), motivi crossband/late/G7 (solo registro).

## Esito (12:23)
- Commit 8abd1ce42 sul ramo v87-qt-tr (CMakeLists.txt non toccato; la ricaduta temporanea per le foto e' stata tolta).
- Build wsjtx-build-v87 OK (-j3). Foto v87-de.png, v87-fr.png in questa cartella.
- Registro della prova (--test-mode, laytest-v87-de/-fr): «Loaded Qt translations for selected language from resources»;
  de: «Audioeingang: keine Soundkarte gewählt», «Audioausgang: …»; fr: «entrée audio : aucune carte son choisie», «sortie audio : …».
- Il riquadro rosso nella foto mostra l'avviso «Kein Empfangsaudio» (arrivato dopo quello dei collaudi): nella foto non si vede la riga dei collaudi, si vede nel registro.
