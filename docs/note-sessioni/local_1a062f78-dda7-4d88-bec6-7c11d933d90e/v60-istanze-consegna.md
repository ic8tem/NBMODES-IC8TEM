# Voce 60 – vista compatta G19 (ramo `v60-istanze`, worktree `NBMODES-build\src-v60`)

Scelte di IC8TEM:
- tra il bozzetto G19 e la v4, la più compatta è G19 → la compatta segue G19;
- la barra del livello va accanto a Filtri, con il testo ridotto;
- a 1366×768 «per ora va così».

File toccati:
- `widgets/mainwindow_nbmlayout.cpp`:
  - funzioni `nbmApplyCompactSide`, `nbmRefreshCompactMa`, `nbmApplyInstanceLook`, `nbmRefreshCompactBar`;
  - classi `NbmNoHfwBox` e `NbmBannerLabel`;
  - LAYOUTDBG con il tempo regolabile tramite `NBM_LAYOUT_DEBUG=<ms>`.
- `widgets/mainwindow.h`, `widgets/mainwindow_multianswer.cpp` (un aggancio).
- `translations/wsjtx_*.ts`: 20 lingue.
- `docs/COMMIT-MANCANTI.md`: voce 60 e «Vista compatta: cosa manca».

Da sapere per l'unione:
- **Riquadro rosso degli errori, in tutte le viste**: ora è un `NbmBannerLabel` senza «altezza per larghezza», con altezza fissa uguale a quella del testo alla larghezza attuale. Anche `nbmFitMainArrangement` usa `setFixedHeight`. Prima rubava altezza alla colonna e copriva Tx3–Tx6.
- **O3**: la striscia del colore dell'istanza in `nbmBuildCompact` qui è di 3 px. La sessione principale l'ha tolta per l'istanza senza nome (df4c3db19): in caso di conflitto tenere il suo comportamento.
- **O8** (pulsante `nbmCompactGrid`): lo fa la sessione principale. La mia barra del livello sta subito dopo Filtri; si può spostare dopo `nbmCompactGrid`.

Prove, solo `--test-mode`, con le istanze di prova `v60a` e `v60b` (cartelle in `qttest`, copiate da laytest2):
- `v60-1920k`, `v60-1920l`: due istanze affiancate a 1920, una passata dalla normale alla compatta, l'altra nella compatta all'avvio con MA;
- `v60-1366c`: a 1366 la compatta resta 750×726 (voce a parte);
- `v60-viste*`: MSHV e JTDX.

Script in `NBMODES-build`:
- `build-v60.sh`;
- `run-v60-test.sh <cartella> <LxA> <viste>` (variabili RIGS, VIEW2, WAIT);
- `compose-v60.py <cartella> W H rig1 rig2`.

Da guardare: nella foto MSHV a 1500×950 (`v60-viste/v60a.png`) c'è una riga di caselle nascosta sotto Abilita TX. Non ho controllato se c'era già prima.
