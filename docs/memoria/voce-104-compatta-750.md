# Voce 104: vista compatta G19 in 750 px (fascia in alto)

Ramo `v104-compatta-750` (commit d621159d6), worktree `src-v104`, compilazione `wsjtx-build-v104` (`build-v104.sh`, -j2). Niente push.
Foto: `NBMODES-build/v104-shots/` (`prima`, `dopo`, `dopo-mshv`; `dopo-1-senza-timer` è un passaggio intermedio). Script: `foto-v104.sh <cartella> [LxA ...]` (it e de, vista compatta, riga LAYOUTDBG accanto alla foto).

## Causa
- `NbmCompactBarFit` aveva solo due scalini (spazi stretti, «DXCC…» corto). La finestra ha un minimo esplicito di 750 px, quindi il layout della fascia non la allarga: Qt schiaccia le etichette sotto il loro minimo. A 750 px la frequenza diventava «14», in tedesco già a 960 px «144,174».

## Correzione
- `widgets/NbmCompactBarFit.hpp`: sette scalini. Nell'ordine:
  1. spazi stretti;
  2. «DXCC…» corto;
  3. via «nessuna radio»;
  4. via il livello;
  5. via Locatori e DXCC (resta nel ☰);
  6. cifre da 18 a 14 pt;
  7. via W&P (resta nel ☰).
- La scelta parte dalla larghezza «con tutto visibile». Per tornare indietro servono 12 px di margine.
- I pezzi che cedono hanno la proprietà `nbmBarYield`. Per W&P il Fitter mette anche `nbm::wp::viewHiddenProperty`, altrimenti `nbm::wp::sync` lo rimostra.
- Nella disposizione MSHV (stessa fascia) cedono solo spazi e scritta, come prima.

## Trappole
- **Il LayoutRequest di un'etichetta figlia va alla finestra, non alla fascia.** Il filtro eventi sulla fascia vede solo Resize/Show. Senza la chiamata a `fit()` in `nbmRefreshCompactBar` (ogni 500 ms) la scelta restava quella fatta con le etichette vuote. Nella QtTest la fascia è una finestra a sé, quindi lì il difetto non si vede.
- **Foto NBM_GRAB**: ridimensiona a 5 s, cambia vista a 6 s e scatta a ~10 s. LAYOUTDBG va messo a 15 s (`NBM_LAYOUT_DEBUG=15000`), altrimenti misura la finestra ancora alla misura salvata (876 px).
- **Ricompilare mentre si cambia il sorgente**: per avere la «prima» avevo tolto le modifiche e le ho rimesse appena è comparso il .obj, ma la compilazione aveva letto il file nuovo. Per la «prima» vera: file originale, `touch`, compilazione, e solo dopo rimettere le modifiche e `touch`.
- Nelle QtTest in offscreen va messo `QApplication::setFont(Segoe UI 9)`, altrimenti le larghezze sono più grandi del vero.

## Prove
- `test_nbm_compact_bar_fit`: 17 casi. Comprende i due scalini vecchi, che riproducono il difetto, e il nuovo a 750/960/1366 px in it e de.
- ctest: compact_bar_fit, jtdx_tx_rows e banner_fit verdi.
- LAYOUTDBG fascia, «tagliati: nessuno» in tutte e sei le foto:
  - 750 px: scalino 7;
  - 960 px: scalino 4;
  - 1366 px: scalino 0.

## Aperto
- Vista MSHV in tedesco a 960 px: la frequenza è tagliata come prima, perché lì i pezzi non cedono (foto `dopo-mshv`). È da decidere se applicare gli scalini anche lì (voce 95).
- Non provata a mano: allargare e stringere la finestra trascinandola.
