# Voce 101 — consegna (10/12, 01.25)

- Ramo `v101-wp-collaudo`, commit `eb0ed7284` (da v99-wp-menu, che è già in lavoro-locale). Niente push.
- Prove: test_nbm_wp_collaudo 32/32, test_nbm_call_arm 9/9, test_nbm_wait_pounce 7/7, test_wait_feature_policy 49/49,
  test_wsjtx_wait_features e test_wsjtx_best_sp verdi (la seconda era rotta dalla voce 99, ora corretta).
  test_wsjtx_operating_band rossa come prima (virgola italiana, voce 103).
- Prova a vista: `foto-v101.sh` → `v101-shots/dopo/prova-wp-*.txt` TUTTO OK (4 viste × 2 misure) e W&P col WAV in 4 viste.
- Per l'unione nella 1.7.0/1.7.1: tocca mainwindow.cpp (guiUpdate: ripetizioni; 8 controlli di respondComboBox),
  mainwindow_slots.cpp, mainwindow_qso.cpp, mainwindow_nbmlayout.cpp (☰), BestSPApplicationTestController.cpp, wsjtx_it.ts.
- Seguito per voci 98/104: viste MSHV e JTDX chieste a 1366x768 restano alte 907 px; in JTDX Tx1-Tx6 schiacciati.
