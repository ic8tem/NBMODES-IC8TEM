# Voce 456: bozzetti della vista JTDX per gli schermi da 15" (1366x768 ingrandita = 1366x697)

Studio e misure: [studio-456-jtdx-15pollici.md](../studio-456-jtdx-15pollici.md). Nessun comando tolto in nessuna delle
due varianti. I bozzetti sono disegni: misure e righe sono giuste, l'aspetto di pulsanti e caselle è indicativo.

## A: come JTDX vero

Due colonne di decodifiche larghe mezzo schermo (righe intere con paese), comandi in una fascia in basso.

![A](voce-456/bozzetto-A.png)

## B: tre colonne (consigliata)

Attività di banda e Frequenza RX alte quanto la finestra, comandi nella terza colonna.

![B](voce-456/bozzetto-B.png)

## B provata davvero (prototipo compilato, righe finte, modalità di prova)

![prototipo 1366x697](voce-456/prototipo-B-1366x697.png)

Altre misure: [1280x720](voce-456/prototipo-B-1280x720.png), [1536x864](voce-456/prototipo-B-1536x864.png),
[1803x925](voce-456/prototipo-B-1803x925.png), [MSK144 a 1536x864](voce-456/prototipo-B-msk144-1536x864.png).

Differenze dal disegno, da sapere prima di scegliere:
- sotto i comandi resta uno spazio vuoto (circa 185 px a 1366x697, di più sugli schermi più alti): i pulsanti restano
  della loro misura invece di stirarsi. Lì starebbero distanza e azimut del DX (voce 425);
- le righe si tagliano a circa 41 caratteri a 1366 e 36 a 1280: nei messaggi lunghi (nominativi con /P) il secondo
  nominativo si legge a metà;
- in MSK144 la riga dei messaggi ha tre comandi in più: a 1366 e 1280 resta la vista di oggi, le tre colonne partono dai
  1536 in su;
- con Multi Answer (o «Code e liste») accesa, e in Echo o WSPR, resta la vista di oggi.

## Confronto a 1366x697

| | Oggi | A | B |
|---|---|---|---|
| Righe di Attività di banda | 34 | 24 | 36 |
| Righe di Frequenza RX | 10 | 24 | 36 |
| Totale | 44 | 48 | 72 (prototipo: 68) |
| Caratteri per riga | 60 + 95 | 80 + 80 | circa 42 + 42 |
| Paese accanto alla riga | sì | sì | no a 1366, sì dai 1600 in su |

Consigliata **B**: «prima le decodifiche», 24 righe in più di oggi (prototipo). Il prezzo è che a 1366 il paese non si vede accanto alla
riga (con la barra orizzontale sì).

Quando B non ci sta (finestra piccola, finestra di avvio 876x688, carattere molto grande) resta la vista di oggi.

## A provata davvero (voce 466: «sì, tutte e due come scelta nel menu»)

Vista › Disposizione finestra › **Vista JTDX a due colonne** (la «Vista JTDX» resta quella a tre colonne, di serie). Attività di banda e
Frequenza RX affiancate a tutta larghezza, metà e metà (o come le tira l'operatore col divisore), i comandi in una fascia sotto,
in due blocchi: in alto a sinistra frequenza, orologio, TX, banda, Spot, ▲▼, DT, Ricerca e i filtri (una riga); a destra ascolto,
pulsanti, Tx1-Tx6, livello e Vol TX. Con Multi Answer accesa la scheda sta sotto Frequenza RX, nel suo pannello.

![A 1366x697](voce-456/prototipo-A-1366x697.png)

Altre misure: [1280x720](voce-456/prototipo-A-1280x720.png), [1536x864](voce-456/prototipo-A-1536x864.png),
[1803x925](voce-456/prototipo-A-1803x925.png), [con Multi Answer a 1366x697](voce-456/prototipo-A-ma-1366x697.png).

- a 1366x697: 20 righe per pannello (non le 24 del disegno: la fascia è alta circa 250 px, W&P e DXCC vanno sotto i pulsanti)
  con righe da circa 80 caratteri, paese compreso;
- serve una finestra larga almeno 2 blocchi da 550 px (circa 1130 px) e alta quanto la fascia più 8 righe; se no, e in Echo, WSPR,
  QO-100, e in MSK144 sotto i 1600 px circa, resta la vista di oggi (comandi sopra e sotto Frequenza RX);
- cambiando fra le due viste JTDX dal menu la finestra si riassesta da sola entro mezzo secondo.
