# Voce 740: più decodifiche sugli schermi piccoli (24/12)

IC8TEM: più righe di decodifica e meno spazio ai comandi a 1024x768 e 1366x768.

**Deciso e fatto il 24/12.** Alla domanda «Faccio A, B e C di serie solo sugli schermi piccoli, e D come scelta nel menu,
spenta?» IC8TEM ha risposto «si procedi».

## Fatto: misure prima e dopo

Programma vero, senza finestre a video, FT8, carattere delle prove (Tahoma, decodifiche in Courier New): i numeri non sono gli
stessi dei bozzetti qui sotto, fatti con altri caratteri. «30 / 6» = righe in Attività di banda / Frequenza RX.

| Vista | Misura | Prima | Dopo | Dopo, con «Righe più fitte» |
|---|---|---|---|---|
| Normale | 1024x705 | 10 / 10 | **37 / 6** | 42 / 7 |
| Normale | 1366x705 | 30 / 6 | **37 / 11** | 42 / 13 |
| Normale | 1366x728 | 31 / 6 | **38 / 12** | 44 / 14 |
| MSHV | 1024x705 | 26 / 5 | **28 / 7** | 32 / 8 |
| MSHV | 1366x705 | 24 / 6 | **28 / 9** | 32 / 10 |
| MSHV | 1366x728 | 26 / 7 | **29 / 11** | 34 / 12 |
| Compatta | 1024x705 | 37 / 7 | **37 / 10** | 37 / 10 |
| Compatta | 1366x705 | 37 / 7 | **37 / 10** | 37 / 10 |
| Compatta | 1366x728 | 39 / 7 | **39 / 12** | 39 / 12 |
| 1024 | 1366x705 | 43 / 29 | uguale | 43 / 29 |
| JTDX | 1366x705 | 35 / 9 | uguale | 40 / 10 |

- L'ultima colonna è misurata coi pannelli pieni. Coi pannelli pieni e senza righe fitte la riga è di 17 pixel, e le righe
  sono meno che nella colonna «Dopo», misurata vuota: 35 / 10 nella normale, 30 / 8 nella compatta, 35 / 24 nella 1024 (a
  1366x705). Il guadagno vero delle righe fitte è circa il 20% in tutte le viste.
- Compatta a 1366: Frequenza RX passa da 53 a 113 caratteri; Attività di banda ne tiene 70.
- Schermo grande (1366x728 e 1920x1040): comandi e righe identici a prima in tutte le viste.
- Lingue: it, de, ru, el, uk, ar, he, ur, hu a 1024x705 e 1366x705. Attività di banda non perde righe in nessuna. In ucraino la
  normale a 1024 resta coi pannelli affiancati (da 11 / 11 a 13 / 13), perché i testi sono più larghi. In urdu, stesso caso,
  Frequenza RX ha 4 righe.
- Si spegne da ☰ › Vista › Più decodifiche sullo schermo piccolo. Le scelte fatte a mano restano.

Quello che segue è lo studio con le quattro idee e le immagini, com'era prima della scelta.

## Oggi

| Vista | 1024x705 | 1366x705 | 1366x728 |
|---|---|---|---|
| Normale | 34 / 11 | 30 / 6 | 31 / 6 |
| Normale, Segoe UI 9 | 34 / 10 | 30 / 5 | 31 / 7 |
| Compatta | 32 / 7 | 32 / 7 | 34 / 7 |
| 1024 | 38 / 31 | 38 / 31 | 39 / 33 |
| JTDX | 35 / 9 | 35 / 9 | 37 / 10 |
| MSHV | 24 / 5 | 24 / 9 | 26 / 10 |

## Le idee

### A. Vista normale: Modo e Banda a tendina, niente legenda

A 1366 i pulsanti dei modi e delle bande diventano due tendine in alto (la scelta c'è già nel menu, qui diventerebbe quella di
serie sugli schermi piccoli) e la riga scura in basso sparisce. «Segnala problema» resta nel menu Aiuto; l'orologio NTP va
spostato in alto.

| | Oggi | Con A | Solo la legenda |
|---|---|---|---|
| 1366x705 | 30 / 6 | **37 / 11** | 32 / 7 |
| 1366x728 | 31 / 6 | **38 / 13** | 34 / 8 |
| 1024x705, Segoe UI 9 | 34 / 10 | **37 / 12** | uguale (le tendine ci sono già) |
| 1024x705, carattere di serie | 34 / 11 | 37 / 5 | uguale |

Nell'ultimo caso la scheda dei comandi si allarga da sola e toglie righe a Frequenza RX: va corretto insieme all'idea.

![Normale a 1366, prima e dopo](bozzetti/voce-740/A-normale-1366.png)
![Normale a 1024 con Segoe UI 9, prima e dopo](bozzetti/voce-740/A-normale-1024-segoe.png)

### B. Vista MSHV: waterfall più basso

Il waterfall scende da 212 a 150 pixel (la parte colorata da circa 150 a 90) e Attività di banda si allarga un po', così i
messaggi si leggono quasi tutti interi.

| | Oggi | Con B |
|---|---|---|
| 1024x705 | 24 / 5 | **28 / 9** |
| 1366x705 | 24 / 9 | **28 / 13** |
| 1366x728 | 26 / 10 | **29 / 14** |

![MSHV a 1366, prima e dopo](bozzetti/voce-740/B-mshv-1366.png)

### C. Vista compatta: divisore più a sinistra, Multi Answer chiuso

A 1366 Attività di banda è larga 157 caratteri e ne usa circa 55. Spostando il divisore, Frequenza RX passa da 56 a 123
caratteri; il riquadro Multi Answer e «Chi mi riceve» si apre solo quando serve.

| | Oggi | Con C |
|---|---|---|
| 1024x705 | 32 / 7 | 32 / **11** |
| 1366x705 | 32 / 7 | 32 / **10** |
| 1366x728 | 34 / 7 | 34 / **14** |

![Compatta a 1366, prima e dopo](bozzetti/voce-740/C-compatta-1366.png)

### D. Righe più fitte, in tutte le viste

Righe alte 14 pixel invece di 16, stesso carattere. Righe di banda a 1366x705, calcolate dall'altezza del riquadro:

| Normale | Compatta | JTDX | MSHV |
|---|---|---|---|
| 30 → **34** | 32 → **37** | 35 → **40** | 24 → **28** |

Si somma alle altre: con A e D la vista normale arriva a 42 righe. Le righe si toccano di più: guardare l'immagine.

![Righe più fitte, prima e dopo](bozzetti/voce-740/D-righe-fitte-1366.png)

## Dove non propongo niente

- **JTDX**: Attività di banda è già alta quanto la finestra; togliere la riga dei filtri dà una sola riga in più.
- **1024**: è già la vista con più decodifiche. Nella vista normale a 1024 i messaggi lunghi restano tagliati («…») perché i
  comandi occupano la larghezza: lì conviene la Vista 1024.

## Consiglio

A, B e C solo sugli schermi piccoli, senza toccare chi ha già spostato il divisore a mano. D come scelta nel menu, spenta di serie.

## Limiti delle prove

Provato con `NBM_SMALL_SCREEN=1` in modalità di prova su uno schermo grande, solo in FT8 e in italiano, con righe di esempio. Non
provato su un PC con schermo da 768 né nei modi meteor scatter.

## Voce 721 (fatta)

A 1024x768 le schede Avanzate in greco, russo e ucraino, e Macro Tx in russo, non scorrono più di lato: cinque scritte
accorciate. Le tre lingue sono tornate in `test_nbm_cfg_more_layout`.
