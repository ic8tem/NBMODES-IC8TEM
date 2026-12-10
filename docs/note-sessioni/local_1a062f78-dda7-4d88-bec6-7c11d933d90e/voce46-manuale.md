# Voce 46: manuale in 19 lingue in pari con l'inglese 1.5.0

Ramo `v46-manuale`, commit **752a1f30e** (worktree `src-v46`). Il commit tocca solo `manual/manuale-<lingua>.md` (19 lingue) e `docs/COMMIT-MANCANTI.md`.

## Cosa ho aggiunto in ogni lingua (lo stesso per tutte)
- Sottotitolo portato a 1.5.0.
- Due capitoli nuovi, messi dopo «Sui nomi» e prima di «Installazione».
- In «Generale: sequenza automatica»: il punto «Ripetizioni senza risposta / poi CQ» al posto di «Ripetizioni, poi CQ».
- In «FT8 Activity del mercoledì»: tre punti nuovi (giorno e orario UTC; estratto ADIF; locatore del QSO) al posto dei due vecchi.
- In «Cluster»: il paragrafo «cluster DM4X».
- In «CALL3.TXT e LoTW»: le frasi sul blocco `// [NBMODES-FISSI]` e su CALL3.bak.

Controllo fatto: i 21 manuali hanno gli stessi 71 titoli, agli stessi livelli e sulle stesse righe (522 righe ciascuno).

| lingua | capitolo 1.5.0 | capitolo 1.4.1/1.4.2 |
|---|---|---|
| ca | Novetats de la 1.5.0 | Novetats de la 1.4.1 i la 1.4.2 |
| da | Nyt i 1.5.0 | Nyt i 1.4.1 og 1.4.2 |
| de | Neu in 1.5.0 | Neu in 1.4.1 und 1.4.2 |
| es | Novedades de la 1.5.0 | Novedades de la 1.4.1 y la 1.4.2 |
| et | Mis on uut versioonis 1.5.0 | Mis on uut versioonides 1.4.1 ja 1.4.2 |
| fr | Nouveautés de la 1.5.0 | Nouveautés des 1.4.1 et 1.4.2 |
| hr | Što je novo u 1.5.0 | Što je novo u 1.4.1 i 1.4.2 |
| hu | Újdonságok az 1.5.0-s verzióban | Újdonságok az 1.4.1-es és 1.4.2-es verzióban |
| ja | 1.5.0 の新機能 | 1.4.1 と 1.4.2 の新機能 |
| lv | Kas jauns versijā 1.5.0 | Kas jauns versijās 1.4.1 un 1.4.2 |
| pl | Co nowego w 1.5.0 | Co nowego w 1.4.1 i 1.4.2 |
| pt | Novidades da 1.5.0 | Novidades da 1.4.1 e da 1.4.2 |
| pt_BR | Novidades da 1.5.0 | Novidades da 1.4.1 e da 1.4.2 |
| ru | Что нового в 1.5.0 | Что нового в 1.4.1 и 1.4.2 |
| sv | Nytt i 1.5.0 | Nytt i 1.4.1 och 1.4.2 |
| tr | 1.5.0 sürümündeki yenilikler | 1.4.1 ve 1.4.2 sürümlerindeki yenilikler |
| uk | Що нового у 1.5.0 | Що нового у 1.4.1 і 1.4.2 |
| zh | 1.5.0 新功能 | 1.4.1 和 1.4.2 新功能 |
| zh_TW | 1.5.0 新功能 | 1.4.1 與 1.4.2 新功能 |

## HTML e PDF NON rifatti
`manual/build-manual.sh` ha bisogno di **pandoc**, che non c'è né su Windows né su WSL Ubuntu, e di **Python** per `qt-anchors.py`, che non c'è. Chrome invece c'è. Come da istruzioni non ho installato niente. Quindi PDF e HTML dentro l'eseguibile restano quelli dell'8/12.
Per rifarli servono pandoc e il porting di `qt-anchors.py` in node (sono 3 righe di regex).

## Dubbi dei traduttori
- **Etichette tradotte a mano**: sono le etichette nuove che nei `.ts` ancora non ci sono, cioè «Ripetizioni senza risposta», «poi CQ», i comandi della vista MSHV, «Livello linea bianca» e «Decodifiche ping». In alcune lingue anche i filtri KST e la domanda sull'estratto ADIF. Quando entreranno nei .ts potrebbero non coincidere con queste.
- **«TX 1st/odd» / «TX 2nd/even»**: lasciati in inglese, perché nei .ts non hanno traduzione.
- **Mercoledì rimasto nei manuali vecchi**: titoli del capitolo e percorsi di menu nominano ancora il mercoledì (in lv e pt il menu è scritto «Wednesday FT8 Activity»), mentre la 1.5.0 dice che il menu è «FT8 Activity» senza il giorno. Non li ho toccati perché è testo già tradotto.
- **pl**: il .ts dice *Widok › Widok meteor scatter*, che suona ripetuto; forse va sistemato nel .ts.

## Aggiunte dopo, su richiesta di IC8TEM (stesso ramo v46-manuale)
- 21bd5a660: qt-anchors.py riscritto in node (qt-anchors.js); build-manual.sh non usa più Python. Rimesse le ancore sui 21 HTML: risultato identico byte per byte.
- 40c946757: voce 46 aggiornata (per HTML e PDF manca solo pandoc).
- 41ecaeffe: workflow `.github/workflows/nbmodes-manuale.yml` («NBMODES-IC8TEM Manuale»). Su GitHub installa pandoc e i font CJK, lancia build-manual.sh, controlla il risultato e lascia l'artefatto «nbmodes-manuale». Parte a mano (input lingue e commit) oppure da solo su cloud-claude quando cambiano i manuali. IC8TEM farà generare i PDF su GitHub.
