# WS 3.2.1 di DG2YCB contro NBMODES e Decodium

Voce 814, 29/12/2026. WS è il programma che prima si chiamava WSJT-X Improved: versione 3.2.1 beta (build 261010), estratta e mai
installata. NBMODES è la 1.17.0 (`aaca4d23e`). I dati di Decodium vengono dalla voce 795. Gli strumenti sono in `tools/banco814/`.

## In breve

- **FT8**: sui 40 periodi veri WS con tutti i motori trovava il 2% di righe in più di NBMODES con tutti i motori. **Perdevamo.**
- **FT4**: WS trovava di più, e i segnali in ritardo oltre 1,1 s da noi non uscivano mai.
- **Q65**: pari.
- **Per la 1.18** ci sono tre correzioni. Due aggiungono righe senza perderne nelle prove: FT4 è ora pari con WS, e in FT8 tornano
  righe buone che un filtro buttava via. La terza toglie dall'FT8 rapporti inventati, con il sì di IC8TEM.
- **Costo**: WS usa circa 6 volte la CPU di NBMODES in FT8 e circa il doppio in FT4.

## I 40 periodi veri di FT8

Una riga è «confermata» se la trova anche un'altra famiglia di decoder o se regge alle regole della voce 795. Tre giri per ogni
programma, con risultati quasi uguali: qui c'è il valore di mezzo. Decodium ha un giro solo, che oscilla di circa il 3%.

| | confermate | ripetute | plausibili | sospette |
|---|---:|---:|---:|---:|
| Decodium | 1148 | 156 | 26 | 115 |
| WS completo (Deep + multithread) | 1142 | 4 | 0 | 5 |
| NBMODES completo (principale + beta8 + MSHV) | 1120 | 0 | 1 | 2 |
| WS multithread | 1097 | 3 | 0 | 3 |
| NBMODES principale | 1086 | 0 | 0 | 2 |
| WS Deep | 1046 | 1 | 0 | 2 |
| WS Normal | 989 | 0 | 1 | 2 |

| confronto | in più / in meno | differenza (margine 95%) |
|---|---|---|
| WS completo contro NBMODES completo | +24 / -2 | +2,0% (da +1,0 a +3,3) |
| WS multithread contro NBMODES principale | +13 / -2 | +1,0% (da +0,3 a +1,8) |
| WS Deep contro NBMODES principale | +54 / -94 | -3,7% (da -6,1 a -1,1) |
| Decodium contro NBMODES completo | +62 / -34 | +2,5% (da +1,1 a +4,0) |
| Decodium contro WS completo | +41 / -35 | +0,5% (da -0,4 a +1,4) |

WS e NBMODES hanno molto codice in comune e si confermano a vicenda. Contandoli come una famiglia sola, Decodium è a +4,4% su NBMODES
e a +2,3% su WS; il 2,0% fra WS e NBMODES non cambia. Decodium scrive anche molte più righe sospette: 115 contro 2 e 5.

Delle 24 righe che solo WS trovava, 21 escono solo con la memoria fra un periodo e l'altro. La memoria della beta8 (voce 812) ne
recuperava circa metà, ma è stata provata a parte e lasciata fuori: qui non si riapre.

## Serie con la verità nota

Segnali giusti trovati; fra parentesi le righe false.

| FT8 | segnali | WS completo | NBMODES completo | WS multithread | NBMODES principale |
|---|---:|---:|---:|---:|---:|
| banda affollata | 1200 | 987 (2) | 985 (2) | 980 (0) | 977 (0) |
| rumore bianco, -20 dB | 100 | 100 (0) | 100 (0) | 98 (0) | 97 (0) |
| rumore bianco, -21 dB | 100 | 88 (0) | 87 (0) | 79 (0) | 74 (0) |
| rumore bianco, -22 dB | 100 | 34 (1) | 33 (1) | 32 (0) | 30 (0) |
| evanescenza, -18 dB | 100 | 89 (0) | 90 (0) | 85 (0) | 85 (0) |
| evanescenza, -19 dB | 100 | 75 (1) | 76 (0) | 67 (1) | 67 (0) |
| evanescenza, -20 dB | 100 | 44 (1) | 44 (0) | 37 (1) | 37 (0) |
| solo rumore, 200 periodi | 0 | 0 (2) | 0 (1) | 0 (1) | 0 (0) |

Qui WS e NBMODES sono pari entro il margine. Su audio vero girato al contrario ogni motore inventa al massimo una riga in 40 periodi.

| Q65-60A | -25 dB | -26 dB | -27 dB | -28 dB | senza segnale |
|---|---:|---:|---:|---:|---:|
| WS (su 30) | 29 | 26 | 23 | 16 | 0 |
| NBMODES (su 30) | 29 | 26 | 23 | 16 | 0 |

Anche sui campioni veri di Q65 le righe sono le stesse.

## Prima correzione: FT4

**Fatti.** La ricerca di NBMODES si fermava a un DT di circa +1,02 s, quella di WS arriva a +1,4 s. Da +1,1 s in poi trovavamo 0 segnali
su 20, WS 20 su 20. Inoltre i segnali letti venivano tolti con un tempo arrotondato a 1,5 ms, e il resto copriva i deboli.

**Cosa cambia.** Dopo i giri normali ce ne sono fino a tre in più: cercano fino a +1,4 s e ripartono dall'audio originale, togliendo i
segnali letti con il tempo preciso al campione. Le righe di prima restano uguali e nello stesso ordine.

| Serie mai usata per scegliere le soglie (60 periodi, 1200 segnali) | prima | dopo | WS |
|---|---:|---:|---:|
| segnali normali, su 555 | 455 | 481 | 482 |
| normali con evanescenza, su 534 | 385 | 403 | 405 |
| in ritardo, su 45 | 0 | 37 | 36 |
| in ritardo con evanescenza, su 66 | 0 | 51 | 47 |
| righe false | 0 | 0 | 0 |
| **totale giuste** | **840** | **972** | **970** |

Nessuna riga persa e nessuna falsa anche su rumore, audio al contrario e 202 registrazioni FT8 lette come FT4. **Sui 40 periodi FT4 veri
non cambia niente**: 187 righe prima e dopo, WS 189. Il guadagno si vede con la banda affollata o con stazioni in ritardo.

## Seconda correzione: righe FT8 buone buttate via

**Fatti.** Il motore principale scarta una riga dubbia se nessuno dei due nominativi è in `ALLCALL7.TXT`. La lista ha 100.302 nominativi
raccolti dal giugno 2024: chi non c'è viene scartato anche se è forte. Il 29/12 è successo a `TC1PB SP6PST JO81` a +0,5 dB e a
`EA1RAY G1PET JO01`, letto senza nessun errore.

**Cosa cambia.** Le righe normali da -20,5 dB in su si tengono e si scrivono in fondo al periodo. Non si sottraggono e non entrano nelle
memorie: una prima versione lo faceva, guadagnava di più, ma perdeva 7 righe buone ed è stata scartata.

| | periodi | righe prima | righe dopo | in più | perse |
|---|---:|---:|---:|---:|---:|
| i 40 periodi veri | 40 | 1088 | 1095 | 7 | 0 |
| 24/12 | 162 | 2659 | 2667 | 8 | 0 |
| 29/12, dalle 8:43 alle 9:43 | 240 | 12648 | 12710 | 62 | 0 |
| banda affollata simulata | 30 | 977 | 979 | 2 | 0 |
| audio al contrario | 442 | 1 | 1 | 0 | 0 |
| solo rumore | 200 | 0 | 0 | 0 | 0 |

Ho confrontato le 62 righe del 29/12 con il registro vero di quell'ora (12.566 righe): 30 in aria mancavano del tutto, 32 le avevano
trovate più tardi beta8 o MSHV. Tutti i mittenti compaiono almeno 5 volte nel registro di dicembre. Il guadagno vero è quindi
**piccolo, circa lo 0,24%**, ma sono anche stazioni forti.

Sugli stessi 96 periodi di quella mattina il solo WS multithread ha 5078 righe, il nostro principale 5033 prima e 5058 dopo. **Resta
avanti WS, di 20 righe (0,4%)**, ma dopo il principale NBMODES ha ancora beta8 e MSHV.

## Terza correzione: rapporti inventati in FT8

**Fatti.** Alcune righe si leggono confrontando il segnale con i messaggi possibili dopo quello del periodo prima. Il controllo che
c'era contava tutti i simboli insieme: bastavano i nominativi giusti per farlo passare. Dopo i nominativi ci sono 39 simboli, e il
migliore di 76 testi ne azzecca per caso 10-13. Esempio delle 09:16:30: `YO9DEH R6OJ -21`, quando R6OJ aveva già mandato `-12` e
ricevuto `R-09`.

**Cosa cambia.** Con 13 simboli giusti o meno su 39, un rapporto letto così non si scrive se cambia quello già mandato, o se i
nominativi si leggono bene (almeno 15 simboli su 19). Il segnale resta a disposizione degli altri lettori. `RRR`, `RR73`, `73` e i
locatori non si toccano: una regola più larga avrebbe tolto anche righe che il seguito del QSO conferma.

| | periodi | righe prima | righe dopo | tolte | nuove |
|---|---:|---:|---:|---:|---:|
| i 40 periodi veri | 40 | 1095 | 1093 | 2 | 0 |
| 24/12, mai usati per scegliere la regola | 162 | 2667 | 2663 | 6 | 2 |
| 29/12, dalle 8:43 alle 9:43 | 240 | 12710 | 12704 | 10 | 4 |
| banda affollata simulata | 30 | 979 | 979 | 0 | 0 |
| solo rumore, 200 periodi, e 40 al contrario | 240 | 1 | 1 | 0 | 0 |

«Prima» è il decoder con la seconda correzione. Sulle quattro serie simulate provate (-21 e -22 dB, evanescenza a -19 e -20 dB) non si
perde niente rispetto alla 1.17.0.

Le 18 righe tolte, controllate una per una con `tools/banco814/tolte.js`:

- **11 erano sbagliate**: le smentisce il seguito del QSO o un'altra riga dello stesso segnale. Per esempio `OE2SWM DH1NGL -23`, mentre
  DH1NGL stava chiamando OK2DOE.
- **6 non si possono decidere**: `EX7CQ M0OVG R-03`, `EA4HTI G8CZW +04`, `G5MJF TF4WD R+03`, `IU8RFW YL3UR +03` e due volte
  `HB3YGD E27TE R+04`. Qualcuna può essere stata giusta. TF4WD la scrive anche WS, che però usa lo stesso metodo.
- **1 era probabilmente buona**: `R0WW G7EVY IO83`, persa di riflesso perché stava accanto a un segnale tolto. Nella 1.17.0 non c'era:
  l'aveva portata la seconda correzione, che su quell'ora scende da 62 a 61 righe in più.

Al loro posto escono 6 righe, fra cui `RW4HD EA1AHP RR73`, `YR0M F5OYA/P RR73`, `OE8DBK CT7BRV RR73` e `CQ F6FBI IN96`.

### Seguito: il rapporto di prima ripetuto

**Fatti.** Alle 09:16:30 YO9DEH riceveva ancora `-12`, cioè il messaggio di R6OJ delle 09:16:00 ripetuto, benché avesse già risposto
`R-09`. Togliere tutte le ripetizioni deboli sarebbe sbagliato: alcune sono vere, perché il corrispondente non ha sentito
(`DK0ULR UB6OCB -19`, `RV3SBS RL6F/M +03`).

**Cosa cambia.** Con 13 simboli giusti o meno su 39, un rapporto ripetuto non si scrive solo se nel periodo appena finito il
corrispondente l'ha già confermato. Se il testo si legge bene, la riga resta: `ON8WR LB0XJ -11` delle 09:22:45 esce ancora, e la scrive
anche WS.

| Due processori | periodi | righe prima | righe dopo | tolte | nuove |
|---|---:|---:|---:|---:|---:|
| i 40 periodi veri | 40 | 1093 | 1093 | 0 | 0 |
| 24/12, mai usati per scegliere la regola | 162 | 2663 | 2663 | 0 | 0 |
| 29/12, dalle 8:43 alle 9:43 | 240 | 12703 | 12702 | 2 | 1 |
| banda affollata simulata | 30 | 979 | 979 | 0 | 0 |
| solo rumore, 200 periodi, e 40 al contrario | 240 | 1 | 1 | 0 | 0 |

«Prima» è il decoder con la terza correzione, ricompilato sulla stessa base. Le due righe tolte sono sbagliate: `YO9DEH R6OJ -12`, al cui
posto non esce niente (WS scrive `RR73`), e `ON8WR LB0XJ -11` delle 09:23:15, al cui posto esce `RR73`, come in WS. Nessuna riga buona
si perde. Con tre processori, sui due gruppi più grandi, si toglie solo quella di R6OJ.

**Attenzione a chi rifà le prove.** Il risultato cambia di qualche riga con il numero di processori che il programma vede: sullo stesso
decoder, fra due e tre, fino a 6 righe in un senso e 6 nell'altro su 12700. Prima e dopo si confrontano solo a parità di processori. Anche così
può cambiare una riga: `CQ F6FBI IN96`, contata qui sopra fra le nuove della terza correzione, non esce più rifacendo il giro con lo
stesso decoder. Il motivo non l'ho trovato.

## Costo

Secondi di CPU per periodo su due processori logici, con altre compilazioni in corso. I secondi di CPU ne risentono poco, ma **non è la misura a PC
libero** che era prevista.

| | NBMODES prima | NBMODES dopo | WS |
|---|---:|---:|---:|
| FT4, periodi veri | 0,27 | 0,31 | 0,64 |
| FT4, banda affollata | 0,26 | 0,63 | 1,11 |
| FT8, solo motore principale | 2,0 | 2,0 | 12,9 (multithread) |

La memoria di picco non cambia: 25 MB in FT4 e 48 in FT8; WS 58 e 77.

## Dove potrei sbagliare

- **I PC vecchi non sono stati provati.** In FT4 affollato la CPU più che raddoppia: su un PC lento la fine della decodifica può arrivare
  più tardi. Le righe di prima escono comunque per prime.
- **Le registrazioni vere sono poche**: 40 periodi FT8 per il confronto, 40 di FT4.
- **Il guadagno FT4 è misurato su segnali simulati**: quanti ritardi oltre 1,1 s ci siano in aria non lo so.
- **«WS completo» è una somma fatta da me** di due suoi modi: chi usa WS ne tiene acceso uno.
- **La regola sui rapporti** l'ho scelta guardando i periodi del 29/12; i 162 del 24/12 la confermano, ma i casi sono pochi: 18 in
  442 periodi. Per le ripetizioni sono ancora meno: 2, tutte del 29/12.
- **Il costo in CPU** è stato misurato prima della terza correzione, che aggiunge solo un conteggio di 58 simboli
  e, di rado, una ricerca fra i messaggi del periodo appena finito.
- **La soglia di -20,5 dB** l'ho scelta guardando 202 periodi e poi verificata su altri 240. Con molti disturbi qualche riga falsa in più
  è possibile.
- **La compilazione completa del programma non l'ho fatta**: ho ricompilato i file cambiati e collegato il solo decoder. Nove test fissi
  del progetto passano, compreso quello nuovo sul ritardo FT4.
