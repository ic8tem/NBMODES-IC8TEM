# Voce 134 — nbmodes_status.txt per YA-ROT (10/12)

- Richiesta di IC8TEM: un file `nbmodes_status` da leggere in YA-ROT (rotore). Ramo `v134-nbmodes-status`, worktree `src-v134`, build `wsjtx-build-v134`.
- `wsjtx_status.txt` e ora anche `nbmodes_status.txt` (stessa riga) stanno nella **cartella temporanea** dell'istanza, `%TEMP%\NBMODES-IC8TEM` (con `--rig-name=X`: `%TEMP%\NBMODES-IC8TEM - X`; in --test-mode `... - X - test`). NON è la cartella dati (File › Apri la cartella del log, `writeable_data_dir`). La cartella temporanea si cancella alla chiusura (`temp_dir.removeRecursively` in main.cpp); dopo un `timeout` restano i file.
- Formato: `MHz col punto;modo;DX call;rapporto;modo TX;locatore` (`n/a` se manca), come `mshv_status.txt`. Funzioni pure in `widgets/nbm_status_file.hpp`, prova `test_nbm_status_file`.
- Difetto vecchio di WSJT-X: il file si scriveva solo in `statusChanged()`; il locatore DX (che arriva dopo il nominativo, perché cambiare DX call svuota la casella del locatore) chiamava solo `statusUpdate()` (UDP), quindi nel file restava `n/a`. Ora `on_dxGridEntry_textChanged` chiama anche `writeStatusFiles()`.
- Scrittura atomica con `QSaveFile` (temporaneo + rinomina); se la rinomina fallisce (lettore Windows che tiene il file aperto) si scrive diretto come prima. Riscrive solo se la riga cambia.
- Prova in --test-mode senza toccare la GUI: finto server UDP sulla 2237 (script node) che manda un `Configure` (tipo 15) con DX call e locatore; serve `AcceptUDPRequests=true` nell'ini di prova. Nessun comando di TX.
- Esito prova in --test-mode (10/12): all'avvio `144.174;FT8;;-15;FT8;n/a`; Configure IK0ABC/JN61AB -> `144.174;FT8;IK0ABC;-15;FT8;JN61AB` in tutti e due i file; Configure modo MSK144 -> `144.15;MSK144;;0;MSK144;n/a`. Nessun file temporaneo rimasto. Script: `build-v134.sh`, `ctest-v134.sh`.
- I test Qt con `.exe` lanciati dal bash di Git non stampano niente: usare `-o <file>,txt` o ctest.
- ctest completo (10/12): 951/957 verdi; falliscono solo i 5 già noti e test_wsjtx_best_sp («Right-click did not activate Wait and Pounce»), che fallisce uguale nelle build v111 e v132: non dipende da questa voce.
