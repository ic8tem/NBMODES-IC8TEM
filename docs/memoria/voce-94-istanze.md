# Voce 94 – promemoria delle istanze multiple nel primo avvio

- Ramo `v94-primo-avvio-istanze`, cartella `src-v94`, commit 00ecb0167, niente push. Script `build-v94.sh`.
- Il popup del primo avvio è `MainWindow::nbmFirstRun ()` in `widgets/mainwindow_nbmlayout.cpp`.
- Dopo il testo delle impostazioni c'è una QLabel in più: più radio o più impianti (HF, VHF/UHF, QO-100 con l'SDR) = più istanze. Ognuna ha le sue impostazioni, il suo registro e il suo colore. Si avviano con `--rig-name=NOME`.
- Traduzione italiana aggiunta in `translations/wsjtx_it.ts`, contesto MainWindow.
- Compilato con `NBM_TARGETS=wsjtx` senza errori.
- Non ancora visto a schermo: il popup compare solo al primo avvio di una configurazione nuova (provare con `--test-mode --rig-name=<nome nuovo>`).

## Trappole
- Mai avviare senza `--test-mode` e `--rig-name`: avvia-prova.sh rifiuta, ed è giusto così.
- Le istanze si distinguono solo dal nome dopo `--rig-name`: lo stesso nome = la stessa configurazione.
