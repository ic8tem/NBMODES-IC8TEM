# Traduzioni delle 15 lingue nuove (voce 108, 10/12)

Script node (niente Python). Si lanciano da una cartella di lavoro che contiene `upstream_it.ts`
(`git show ab7d2ff90:translations/wsjtx_it.ts`, il catalogo di WSJT-X da cui parte il fork).

- `misura.js <translations> upstream_it.ts [out.json]`: percentuale per lingua. «Stringhe NBMODES» = voci attive di
  `wsjtx_it.ts` il cui inglese non c'era in WSJT-X (2676 al 10/12).
- `scegli.js <translations>`: sceglie le stringhe da tradurre, le più corte prima, fino al 90%, e le divide in `blocchi/bNN.json`.
- Le traduzioni vanno in `trad/<lingua>/bNN[a-z].json` come `{"id": "testo"}`.
- `verifica.js <lingua>`: stessi segnaposto (%1, %L1, %n), stessi a capo, scorciatoia & conservata, && intatte.
- `applica.js <translations> [lingue]`: scrive le traduzioni buone nelle voci non finite (non tocca quelle già fatte) e aggiunge
  le voci attive di `wsjtx_it.ts` che mancano nella lingua.
- Poi `lrelease-qt5 translations/wsjtx_<lingua>.ts` per controllare.
