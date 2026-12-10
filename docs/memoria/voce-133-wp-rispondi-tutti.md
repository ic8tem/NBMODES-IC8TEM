# Voce 133 – W&P: «Quando chiamo CQ, rispondi a tutti» (10/12)

- Ramo `v133-wp-rispondi-tutti` (worktree `src-v133`, build `wsjtx-build-v133`), da lavoro-locale + unione di v101 (tocca gli stessi file).
- Spunta nella finestra ⚙ di Caccia W&P+ (`nbmHuntAnswerAll`), azione `nbmActWpAnswerAll` in Accessori › FT8/FT4 e nel ☰ (addOperating). Salvata in `NBM/Hunt/AnswerAllCallers`, spenta di serie.
- Decisione pura in `NbmWaitPounce.hpp`: `exemptFromWorkedFilters(answerAll, repliesToMyCq)`, `answerReply`.
- «Risposta al mio CQ» = `m_bCallingCQ` + `isDirectAutoRespondCandidate` (a me, con locatore o rapporto; non R/RRR/RR73/73). Helper `MainWindow::nbmAnswerAllCaller`.
- Dove si scartavano i già a log: `decodeFilterDecision` (HideB4/HideToday), `nbmFastDecodeLine` MSK144 (Hide + IgnoreB4/IgnoreToday), `huntScore` (workedCallBand). Tutti esentati solo per le risposte al mio CQ.
- Lasciato com è: Multi Answer «salta già lavorati» (ha la sua opzione); i CQ degli altri già a log restano esclusi anche se in coda.
- Trappola nelle prove: il punteggio di chi mi chiama è 50000 + SNR (SNR negativo → sotto 50000). Nelle prove usare soglie tipo > 49000.
- Trappola: `make` dentro bash -lc senza USERPROFILE ecc. fallisce con «ccache: error: USERPROFILE»; usare sempre il comando base di compilazione.md. `mainwindow_waitpounce.cpp` non include QSettings da sé.
- Prova a vista: `foto-v133.sh` (NBM_WP133, NBM_TEST_NO_TX), foto in `v133-shots/dopo`. Da provare in aria.
