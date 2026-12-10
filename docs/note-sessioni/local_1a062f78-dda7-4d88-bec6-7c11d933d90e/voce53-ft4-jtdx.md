# Voce 53 (FT4 di JTDX) — FATTA, ramo locale v53-ft4 (worktree src-v53), niente push

Commit: 68d27040e (banco) - b81c62168 (voce 53, numeri attuale) - f7aa58533 (port JTDX, GPL, per il banco)
- 5d7fc2afe (port tolto: JTDX perde decodifiche; numeri finali in COMMIT-MANCANTI).
Differenza netta da lavoro-locale: solo tools/ft4_bench/ft4_bench.mjs (nuovo) e docs/COMMIT-MANCANTI.md (riga «| 53 |»
e sezione «### 53.» dopo la 49). git merge-tree con lavoro-locale: pulita. Nessun file di lib/, widgets/, .ts, manuali.

Banco: 9 stazioni FT4, 20 WAV per livello -12..-20 dB, 1440 attese (WAV in NBMODES-build/bench-v53, fuori repo).
Stesso nbmodes-decoder 1.6.0-v53 (-5 -d 3):
- FT4 attuale 971 vere (43 AP), 1 falsa, 47,0 s
- JTDX 931 (2 AP), 1 falsa, 128,7 s; JTDX+AGCc 915, 1 falsa, 144,3 s
- In QSO (IC8TEM/W9XYZ, -17..-20): attuale 249, JTDX 214, 0 false; 23 s contro 61 s.
Esito: JTDX NON entra (regola della voce: non deve perdere vere).

Sorgente JTDX (commit 2a0e2bea8, via di IC8TEM) in NBMODES-build/jtdx-ft4-src, fuori repo, solo letto.
Build: NBMODES-build/wsjtx-build-v53 (solo target jt9), script build-v53.sh: va lanciato col bash di Git; ATTENZIONE
il bash di MSYS2 perde le variabili (NBM_BUILD vuoto -> build-local.sh configura in wsjtx-build!). Stanotte alle 08.22
un mio tentativo ha creato per sbaglio NBMODES-build/wsjtx-build (solo CMakeCache + CMakeFiles, la cartella non esisteva
piu'): l'ho tolta subito, nient'altro toccato.
