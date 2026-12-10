# Voce 48 — banco WAV di fine progetto (ramo locale `v48-banco`, worktree `NBMODES-build/src-v48`, niente push)

- Commit c6c160886 su `v48-banco` (da `lavoro-locale` b6d619f25). Nessuna compilazione: usati `wsjtx-tests-fix` e `bench-v24/bin`.
- File: `tools/mshv_ms/banco_fine_progetto.js` (nuovo), `docs/BENCHMARK-FINE-PROGETTO.md` (nuovo), `docs/COMMIT-MANCANTI.md` (riga 48 e scheda ### 48).
  Nessun file di codice del programma toccato: unione senza conflitti attesi (solo COMMIT-MANCANTI).
- PATH: serve `C:/msys64/ucrt64/bin` davanti, altrimenti nbmodes-decoder prende libgfortran di JTDX64 ed esce 127 senza uscita.
- WAV e uscite della notte: scratchpad di questa sessione (`banco20/`), fuori dal repository.

Riassunto (20 WAV per livello, 0 false su tutto, 80 WAV di solo rumore):
FT8 20/20 fino a -19 dB, 13/20 a -21, 0/20 a -23. FT4 20/20 fino a -15, 17/20 a -17, 2/20 a -19.
MSK144 (ping 0,12 s): WSJT-X 8/20 a -6, 20/20 da -4; pulizia NBMODES 7/20 a -6, 20/20 da -4; MSHV 0/20 a -6, 1/20 a -4, 19/20 a -2.
FSK441 (rumore 300): 0/20 amp 300, 17/20 amp 600, 20/20 da 1000.

## 9/12 mattina: WAV veri + pulizia (richiesta della sessione principale)
- Ramo riscritto (solo locale, mai unito): ora UN commit 4b6b1e379 su b6d619f25 al posto di c6c160886/9e9e5ee7b/639b264fe.
- Nel commit solo conteggi e percentuali; messaggi di prova con nominativi inventati (K1ABC, W9XYZ, K2DEF, KA1ABC, WA9XYZ,
  EN37, FN42); banco simulato rifatto con quei messaggi (numeri aggiornati). IC8TEM resta solo come nome del programma
  (NBMODES-IC8TEM) e nella firma IC8TEM-Claude.
- nbm_ms_gen / nbm_ms_ndecode ricompilati a mano nello scratchpad di questa sessione (librerie di wsjtx-build-v66 e -151).
- Dettaglio con i nominativi dei WAV veri: solo nello scratchpad (veri/, veri-zip/, veri-jtdx/), fuori dal repository.
