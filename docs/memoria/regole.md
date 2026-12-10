# Regole permanenti di IC8TEM (NBMODES-IC8TEM)

- **Lingua**: con IC8TEM si parla SOLO italiano, mai inglese (anche nei resoconti, nei messaggi tra sessioni, nei commit).
- **Niente push**: mai `git push` né pubblicazioni su GitHub senza un via esplicito di IC8TEM. Si lavora in locale sul ramo `lavoro-locale` (worktree `NBMODES-build\src-fix`), ogni voce su un ramo suo (`vNN-…`) in un worktree `src-vNN`, compilato in `wsjtx-build-vNN`.
- **Mai la radio vera, mai TX**: nbmodes.exe si avvia SOLO con `NBMODES-build/avvia-prova.sh <cartella-build> --test-mode --rig-name=<prova>`. Mai lanciarlo a mano, mai con `open_application` (apre una copia senza `--test-mode` con le impostazioni vere: incidenti voce 36 e voce 90 del 9/12).
- **Dati personali in sola lettura, mai pubblicati né citati nei commit**: JTDX.ini, NBMODES-IC8TEM.ini, log verbose, ADIF, CSV, credenziali, registrazioni WAV, log dei tester (IU8RYQ, IC8FAX…). I log si leggono da una copia.
- **Mai committare** `docs/OSSERVAZIONI-IC8TEM.md` né `receive-reference-apply.dat`; **mai** `git add -A docs` (aggiungere i file uno per uno).
- **Compilazioni autonome**: quando una voce è pronta e provata, si compila e si prepara l'installatore senza chiedere; si consegna percorso e SHA-256 (in `installer\SHA256.txt`). Mai installare sul PC di IC8TEM.
- **PC condiviso**: al massimo `-j 3` per compilazione; non toccare le cartelle `src-vNN`/`wsjtx-build-vNN` di altre sessioni.
- **Utenti con PC vecchi** (Windows 7, 4 GB, 2-4 core): ogni funzione che costa RAM/CPU va allocata al primo uso, spenta di serie o limitata; RAM in MB assoluti.
- **Log verbose**: prima di diagnosticare un problema in aria, leggere sempre il log verbose (copia) intorno all'ora segnalata.
- **F Tol**: parte sempre dal massimo del modo (in MSK144 500 Hz) — nelle prove, nei valori di serie e nei consigli ai tester (voce 93: IC8FAX non decodificava con F Tol 50).
- **Offset del transverter** = frequenza della radio − frequenza mostrata (QO-100 2400 → 432: −1968 MHz).
