# Voce 45 (L2a resto + L2b primo gruppo) — sessione v45, 9/12

- Worktree `src-v45`, ramo locale `v45-lingue` (da `lavoro-locale` cdd80da1d). Build: `wsjtx-build-v45` (script `build-v45.sh`).
- L2a qtbase: `translations/qtbase/qtbase_*.qm` (22 lingue, Qt 5.15.13 copiati da QGIS 3.44) + ricaduta in `CMakeLists.txt` quando manca il pacchetto MSYS2; pt usa pt_BR.
- L2b: cs, el, ko, lt, nb, nl, ro, sk → 30 lingue. `.ts` nuovi con lupdate-qt5 (4720 voci), 333 tradotte (7,1%): menu principali, voci di menu del codice, vista compatta.
- Strumenti (scratchpad, non nel repo): `pick.js` (sceglie le 333 voci), `fill.js` (le inserisce con controlli %N, &, &&), `tr-<lingua>.json`.
- Conflitti possibili: solo `CMakeLists.txt` (blocco LANGUAGES / qtbase), `docs/COMMIT-MANCANTI.md` (voce 45 e riga «L2a qtbase»), `manual/manuale-it.md`/`-en.md` riga 27. Nessun tocco a `wsjtx_it.ts` né agli altri `.ts` esistenti.
- Nota: la sorgente «Wanted (W&P) and DXpedition lists…» ha un solo `&` (scorciatoia su P invece di una & letterale): forse andrebbe `W&&P` nel codice.
