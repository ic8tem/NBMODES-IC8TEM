# B2 crossband + V9 log LoTW — commit 245b1d9c3
- Strumenti › Crossband RX/TX; impostazioni NBM/Crossband/Profile, RxCorrectionHz/<id>, Custom*.
- Logica pura: NbmCrossband.hpp; MainWindow: widgets/mainwindow_crossband.cpp; dialogo widgets/NbmCrossbandDialog.*.
- Nuovi file .cpp in CMake/Sources.cmake (wsjtx_CXXSRCS): serve una configure/build normale.
- Test: test_nbm_crossband + test_logbook_adif passano (albero wsjtx-tests riconfigurato con cmake).
- Prodotto: solo -fsyntax-only (rumore noto: FCL, WSJT_RIG_NONE_CAN_SPLIT/CMAKE_INSTALL_DOCDIR in Configuration.cpp).
- Due revisioni indipendenti (sicurezza TX, integrazione/UX): punti confermati corretti prima del commit.
- Limiti noti: con «Fake It» il dial TX e' confermato subito dall'emulazione (se la radio rifiuta la QSY al PTT ci pensa l'errore CAT); RS-44 richiede Modo «Nessuno» e LSB impostato a mano sulla radio.
