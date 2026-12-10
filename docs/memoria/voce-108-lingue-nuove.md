# Voce 108: stringhe NBMODES nelle 15 lingue nuove (10/12)

Ramo `v108-lingue-nuove` (da `lavoro-locale` b9f683a72), commit b63460969, worktree `src-v108`,
compilazione `wsjtx-build-v108` (`build-v108.sh`, -j2), foto con `foto-v108.sh`. Niente push.

## Cosa
- «Stringhe NBMODES» = voci attive di `wsjtx_it.ts` il cui inglese non c'era nel catalogo di WSJT-X della base
  (ab7d2ff90): 2676. Le 15 lingue ne avevano 168 tradotte (6,3%) e ne mancavano 301 (catalogo fermo a prima delle voci 97-100).
- Tradotte 2102 stringhe distinte, le più corte prima (fino a ~90 caratteri: menu, Impostazioni, viste, collaudi, messaggi),
  per arrivare al 90%. Restano in inglese 262 testi lunghi (fumetti) e 1 voce al plurale (%n).
- Traduzioni fatte da 15 sottoagenti (uno per lingua) con controllo automatico (`verifica.js`): segnaposto %1/%L1/%n,
  a capo, scorciatoia & (in ar/he/hi/th/ur/ko stile «Testo(&R)», in greco la lettera greca), && intatte, termini radio
  in inglese. 89-181 voci per lingua sono uguali all'inglese di proposito (sigle, numeri, nomi).
- Aggiunte alle 15 lingue le 318 voci attive di `wsjtx_it.ts` che mancavano (273 già tradotte).
- `lrelease-qt5`: nessun errore né avviso, 2597 voci per lingua (prima 333).
- Script node in `tools/traduzioni-v108/` (LEGGIMI.md). `git diff --patience` mostra tolte solo le righe «unfinished» vuote.

## Percentuali (stringhe NBMODES / catalogo intero)
| Lingua | Prima | Dopo |
|---|---|---|
| cs ceco | 6,3% / 7,1% | 90,0% / 51,5% |
| el greco | 6,3% / 7,1% | 90,0% / 51,5% |
| ko coreano | 6,3% / 7,1% | 90,0% / 51,5% |
| lt lituano | 6,3% / 7,1% | 90,0% / 51,5% |
| nb norvegese | 6,3% / 7,1% | 90,0% / 51,5% |
| nl olandese | 6,3% / 7,1% | 90,0% / 51,5% |
| ro rumeno | 6,3% / 7,1% | 90,0% / 51,5% |
| sk slovacco | 6,3% / 7,1% | 90,0% / 51,5% |
| ar arabo | 6,3% / 7,1% | 90,0% / 51,5% |
| he ebraico | 6,3% / 7,1% | 90,0% / 51,5% |
| hi hindi | 6,3% / 7,1% | 90,0% / 51,5% |
| id indonesiano | 6,3% / 7,1% | 90,0% / 51,5% |
| is islandese | 6,3% / 7,1% | 90,0% / 51,5% |
| th tailandese | 6,3% / 7,1% | 90,0% / 51,5% |
| ur urdu | 6,3% / 7,1% | 90,0% / 51,5% |

Il catalogo intero resta al 51,5% perché le stringhe di WSJT-X originale (circa 2400) non c'erano nemmeno prima.

## Non verificato
- Le traduzioni sono automatiche: nessun madrelingua le ha rilette.
- La lunghezza dei testi tradotti nelle viste strette (compatta 750 px) non è stata controllata lingua per lingua.

## Compilazione e foto (10/12 mattina)
- `wsjtx-build-v108` configurata e compilata da zero con -j2 (jt9 ft4sim wsjtx): dalle 07.30 alle 10.10 col PC carico
  (altre 5 voci in compilazione), nessun errore; log `memoria/build-v108-1.log`.
- Foto `v108-shots/dopo/principale-cs-1366x768.png` e `principale-ar-1366x768.png` (`foto-v108.sh`, --test-mode,
  rig prova-v108): menu, Stato, Decodifica, legenda, pulsanti TX e collaudi tradotti; arabo da destra a sinistra.
- Ancora in inglese nella finestra principale: stringhe di WSJT-X originale (Clear, Lookup, Add, Hold Tx Freq, Report,
  Auto Seq, Log QSO) e il testo lungo «Lists: Q65 Pile-up…» della scheda Code e liste. Prossimo passo possibile: le stringhe
  di WSJT-X originale più visibili (pulsanti della finestra principale) nelle 15 lingue.
