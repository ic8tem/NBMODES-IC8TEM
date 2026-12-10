# Voce 66 — Info nominativo (ramo locale `v66-info`, worktree `NBMODES-build/src-v66`, niente push)

Vista › Info nominativo… (dopo «nbmActSpectrumControls», prima di QSY): finestra Qt::Tool che ogni 500 ms segue
Nominativo DX / Locatore DX / mio locatore / banda / modo. DXCC, continente, zone, distanza+azimut (locatore o
centro cty.dat, longitudine cty positiva a Ovest), QSO col nominativo dal log ADIF (`LogBook::path()`, sola
lettura, riletto solo se cambia), nuovo in grassetto da `LogBook::match`.
QRZ: solo se `NBM/QrzXml/User` + portachiavi `NBMODES-IC8TEM/qrz-xml` esistono (oggi non c'e' maschera per
inserirli => «non configurato», nessuna rete). POST a xmldata.qrz.com, chiave di sessione in memoria, cache.

File per il merge:
- nuovi: widgets/NbmCallInfo.hpp/.cpp, widgets/NbmCallInfoData.hpp (pura), widgets/mainwindow_nbmcallinfo.cpp,
  tests/unit/common/test_nbm_callinfo.cpp
- CMake/Sources.cmake (+2 dopo NbmGridWindow.cpp), tests/unit/common/CMakeLists.txt (+7)
- widgets/mainwindow.h: forward `class CallInfo;` nel namespace nbm, +5 righe dopo `void nbmGridWindow ();`
- widgets/mainwindow.cpp: +1 riga `nbmCallInfoSetup ();` dopo `nbmMenuTree ();`
- translations/wsjtx_it.ts: contesto nuovo nbm::CallInfo + 2 messaggi in MainWindow
- manual/manuale-it.md, manuale-en.md: 1 riga dopo «Tema Malva»; docs/COMMIT-MANCANTI.md riga 66
Demo: NBM_TEST_GUI + NBM_CALLINFO_DEMO (KJ4KFJ/EN74 dopo 15 s).
Mancano: maschera accesso QRZ XML, HamQTH, fumetto nella vista compatta.

ESITO (9/12 ~10.10): commit aeac5db65 + 37ad381a6 su v66-info (niente push/unione). test_nbm_callinfo 9/9.
nbmodes.exe compilato in wsjtx-build-v66; prova a vista con avvia-prova.sh --test-mode --rig-name=laytest-v66:
voce Vista dopo «Comandi dello spettro»; scheda KJ4KFJ/EN74 da JN70CN = United States (K), NA, CQ 5, ITU 8,
7599 km 311°, QSO dal log finto, «nuovo su 2m» in grassetto; QRZ «non configurato». Immagini: NBMODES-build/v66-shots/.
Nel profilo di prova laytest-v66 (solo quello) messi cty.dat del repository, MyGrid=JN70CN e un nbmodes_log.adi finto.

## 9/12 – maschera «Accesso QRZ.com…» (commit 00502e7a6, ramo v66-info)
- Pulsante «Accesso QRZ.com…» accanto al riquadro QRZ: utente in NBM/QrzXml/User, password nel portachiavi NBMODES-IC8TEM/qrz-xml (mai mostrata, mai nel registro). Password vuota = tiene quella salvata; cambio utente toglie la vecchia voce; «Togli accesso» cancella tutto. Dopo Salva: nuova sessione QRZ e ricerca.
- QtTest qrzAccessForm (10/10). Prova a vista solo con Annulla (nessuna credenziale scritta, portachiavi non toccato): v66-shots/qrz-accesso.png, callinfo-5.png.
- Mancano ancora: HamQTH, fumetto nella vista compatta.
