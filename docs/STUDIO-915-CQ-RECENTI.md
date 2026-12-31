# Voce 915 (FT8): leggere il CQ debole di chi ha chiamato da poco

31 dicembre, per la 1.19. Sorgenti: `widgets/NbmRecentCq.hpp` (elenco), `lib/ft8/nbm_ft8_recent_cq.f90` (confronto).
Banco: `tools/banco915`.

## In breve

NBMODES ricorda per 5 minuti chi ha chiamato CQ. Se la stazione richiama e il segnale è troppo debole, la fase tardiva
confronta l'audio col suo stesso CQ, nel punto dove trasmetteva l'ultima volta. La riga esce con «a7 (L)».

## L'elenco

- Entrano solo righe sicure: mai con «?», mai con una sigla a priori. Le righe trovate con questo aiuto hanno «a7»,
  quindi non rientrano: un errore non si conferma da solo.
- Serve un CQ sentito. Chi risponde soltanto non c'è.
- Se la stazione intanto fa un QSO, resta il suo CQ e si aggiornano frequenza e ritardo.
- Si svuota appena la radio cambia frequenza, quindi anche banda. Età massima 5 minuti.
- Al decoder vanno al massimo 60 stazioni: solo quelle che trasmettono in quel periodo (pari o dispari) e che non si
  sono già lette.
- Con «AP storico» spento non si fa.

## Il confronto

Gira in coda al passaggio della 888, sull'audio più pulito. I 79 toni del CQ sono tutti noti: si cercano inizio
(±0,12 s) e frequenza (±3 Hz), poi si calcola quanto quel CQ spiega il segnale meglio di toni qualsiasi.

| Punteggio | Riga |
|---|---|
| Da 30 | sicura, «a7 (L)» |
| Da 18 a 30 | grigia, «? a7 (L)», solo da guardare (come la 910) |
| Sotto 18 | niente |

## Che cosa aggiunge a quello che c'era

| Già presente | Che cosa fa | Che cosa manca |
|---|---|---|
| Blocco a7, «AP storico» (577) | Prova i nominativi del solo periodo pari o dispari prima (30 s) | Dopo 60 s la stazione è dimenticata. Nella beta8 tardiva non parte mai: è un processo nuovo a ogni periodo |
| Nominativi dell'ultima ora (`mainwindow_late.cpp`) | Scarta le righe tardive con nominativi sconosciuti | È un filtro: non fa leggere niente in più |

## Misure

### Quanto debole

CQ simulato di una stazione dell'elenco, rumore bianco, 60 prove per livello.

| Segnale | Riga sicura | Punteggio da 20 in su |
|---|---|---|
| -25 dB | 60 | 60 |
| -26 dB | 52 | 60 |
| -27 dB | 39 | 57 |
| -28 dB | 15 | 52 |

Il passaggio della 888, che non sa niente della stazione, a -22 dB legge circa la metà dei messaggi.

### Prove che devono dare zero

Punteggio più alto visto; per una riga sicura ne servono 30.

| Prova | Quante | Massimo |
|---|---|---|
| Stazione che non sta trasmettendo, alla sua frequenza (20 m vera, periodo opposto) | 6416 | 12,0 |
| Nominativo sbagliato alla frequenza di un altro (20 m vera) | 6475 | 14,9 |
| Stazione che in quel periodo mandava altro (20 m vera) | 66 | 14,7 |
| Solo rumore | 400 | 9,0 |
| Un'altra stazione chiama CQ proprio lì, da -12 a -25 dB | 2400 | 11,8 |
| Come sopra, nominativo diverso per una lettera e stesso locatore | 2200 | 27,5 |
| Stesso nominativo, altro locatore | 1400 | 25,2 |

Le ultime due sono il motivo della soglia a 30: possono dare una riga grigia con «?», non una sicura.

### Decoder finale, 200 periodi veri di 20 m

Righe che oggi (decodifica principale più beta8 tardiva) non ci sono. Banco: `finale.js` e `smentite.js`.

| | Sicure | Grigie con «?» |
|---|---|---|
| Righe in più | 125 | 56 |
| Stesso CQ letto nello stesso periodo da un altro programma | 30 | 9 |
| Stazione riletta alla stessa frequenza nei 5 minuti dopo | 67 | 32 |
| Nessun altro riscontro | 28 | 15 |
| Smentite: stazione letta nello stesso periodo con altro messaggio, o nel periodo opposto | 0 | 0 |

- Righe perse rispetto allo stesso programma senza elenco: 0 su 30 periodi.
- Le 28 senza riscontro non sono provate né vere né false.
- CPU: 24 periodi con 35 stazioni inventate in elenco, da 5,18 a 5,28 s di processore a periodo (+2%, dentro il rumore della misura:
  il PC era occupato). Nel banco, circa 3,5 ms a stazione. Nessuna delle 35 stazioni inventate è uscita.

## Limiti

- Solo FT8 e solo il CQ, uguale all'ultimo sentito. Chi passa da «CQ» a «CQ DX» non si trova così.
- La stazione deve restare entro 3 Hz e 0,12 s dall'ultima trasmissione.
- Parte solo quando parte il passaggio della 888: almeno 4 thread e tempo libero. Sui PC a 2 core il carico non cambia.
- Sotto -22 dB la riga sicura passa dal filtro a priori, come ogni «a7»: aspetta la conferma di PSK Reporter o una
  ripetizione.
- Non provato in aria, e la riga grigia non è stata guardata a video.
