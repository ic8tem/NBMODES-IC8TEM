# Voce 95 — vista MSHV in MSK144 più compatta

Stato: pronta sul ramo `v95-mshv-msk144-compatta` (worktree `src-v95`, compilazione `wsjtx-build-v95`, script `build-v95.sh`). Niente push.

## Cosa fa
- Vale solo nella vista MSHV con un modo MS (`nbmIsMsMode`: MSK144, FSK441, JTMS, ISCAT…). Altre viste e altri modi invariati.
- I comandi della scheda (riga F Tol/Rx/Rapporto/T-R, riga Auto Seq…Ignora, riga Genera/BP/Menù/Watchdog) vanno a destra di Tx1-Tx6.
- Tx1-Tx6 larghi quanto «SM7WW IC8FAX R-03» (`nbm::mshvMsTxFieldWidth`).
- Nascosti: nome della radio nella scheda (doppione della fascia), collegamenti «Vista ›» di Modo/Banda (`TopBars::setCompact`).
- Etichette F Tol/Sottomodo/Deriva senza larghezza di allineamento (`alignFormColumn` lasciava ~120 px vuoti dopo «F Tol»).
- Display MS: 112 px fino a 900 px di finestra, poi fino a 144 a 1080 (`nbm::mshvMsPanelHeight`). Colonna Tono/Contrasto 86 px (era 112).

## Dove sta
- Logica pura in `widgets/NbmMshvMsCard.hpp`, provata da `test_nbm_mshv_ms_card` (QtTest, 6 prove).
- `MainWindow::nbmMshvMsSide (bool)` in `widgets/mainwindow_nbmlayout.cpp` sposta i widget.
- La decisione è in `nbmFitMainArrangement`: se la scheda coi comandi a destra non entra in larghezza (misura di tutte le 12 combinazioni), torna la scheda di prima. Per rientrare servono 24 px di margine (`msSideNeed`).
- Con i comandi a destra: Tx1-Tx6 sempre in griglia 2x3, volumi sempre accanto ai pulsanti grandi, i comandi si stringono già dal livello 1.

## Misure (Attività di banda / Messaggi Tx, vista MSHV, MSK144)
- 1920x1080: da ~160 a ~300 px.
- 1600x1000 (finestra di IC8FAX, schermo 1920 al 125%): da ~180 a ~250 px.
- 1366x768: prima la scheda scorreva e i comandi erano fuori vista; ora entra tutta (servono ~1320 px).
- Foto: `NBMODES-build\v95-shots\prima` e `…\dopo`, controllo FT8-MSHV e vista normale in `…\controllo`.

## Trappole
- Le foto si fanno con `foto-v95.sh` (usa `avvia-prova.sh … --test-mode --rig-name=prova-v95`).
- Mai lasciare `QT_QPA_PLATFORM=offscreen` nell'ambiente quando si fanno le foto: escono con caratteri e stile di ripiego e misure sbagliate.
- `NBM_GRAB` vuole un percorso assoluto: nbmodes parte dalla sua cartella di compilazione.
- La foto di IC8FAX (1538 px di larghezza) corrisponde a uno schermo 1920 al 125%: provare anche 1600x1000 e 1366x768.
