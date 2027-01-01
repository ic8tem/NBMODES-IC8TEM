# Voce 763: segnali FT8 che scivolano in frequenza, su tutta la banda (QO-100)

1 gennaio 2027, per la 1.19. Misure sul PC di sviluppo (8 thread). **Solo segnali simulati**: non abbiamo registrazioni di QO-100
(voce 897) e niente è stato provato in aria.

## Cosa fa

In coda alla fase tardiva, sull'audio già ripulito dai segnali letti, si cercano i segnali che salgono o scendono di frequenza durante
il periodo, da −2 a +2 Hz al secondo. Trovata la deriva la si toglie, e il messaggio si legge come nella voce 888.

- Parte solo da 144 MHz, con la casella «Recupero drift» accesa (di serie è spenta) e sui PC dove parte la voce 888 (almeno 4 thread).
  In HF non costa niente.
- Il recupero di prima guarda solo vicino alla frequenza RX e arriva a 5 Hz/s: resta com'era. Qui ci si ferma a 2, quindi l'intervallo
  cercato non si allarga.
- Solo righe nuove e sicure, con la sigla «d» come il recupero di prima. Non entrano nella memoria della a7.
- Usa solo il tempo che avanza dal secondo della voce 888.

## Righe in più, decoder intero

Dieci segnali insieme per periodo, 12 periodi a gruppo: 120 segnali. «Prima» = voci 888 e 890 accese.

| Deriva | −16 dB prima | −16 dB dopo | −19 dB prima | −19 dB dopo |
|---|---|---|---|---|
| 0 | 120 | 120 | 120 | 120 |
| 0,1 Hz/s | 120 | 120 | 120 | 120 |
| 0,5 Hz/s | 120 | 120 | 84 | 91 |
| 1 Hz/s | 12 | 120 | 0 | 99 |
| 2 Hz/s | 0 | 120 | 0 | 99 |

Nessuna riga persa in nessun gruppo. Tutte le 433 righe «d» sono giuste.

A 0,5 Hz/s e −19 dB, con 5 secondi invece di uno, si arriva a 119: lì manca il tempo, non la capacità di leggere.

Con il solo passaggio (60 segnali a gruppo), a −18 dB, 1 Hz/s e fase instabile: 59 con allargamento 0,2 Hz, 60 con 0,5 Hz, 50 con
evanescenza di 0,2 Hz. Senza la 763: 0.

## Righe false

- Nessuna in 200 periodi di solo rumore col solo passaggio, e nessuna in 40 col decoder intero.
- Nessuna in più sull'audio al contrario (40 periodi: 3 righe con la 888, le stesse 3 con la 763).
- Su 40 periodi veri di 20 m, accesa per prova: 5 righe in più, tutte coerenti col QSO in corso sulla stessa frequenza. Su 30 periodi di
  banda piena simulata: 4 in più, tutte giuste. Nessuna riga persa.
- Con la deriva spenta le righe sono identiche a quelle del decoder di prima su tutti i 110 periodi.

## CPU

Secondi di CPU a periodo, decoder intero, con la sola 888 e con in più la 763:

| Gruppo | Prima | Dopo |
|---|---|---|
| solo rumore | 2,40 | 2,44 |
| deriva 0, −16 dB | 3,60 | 3,61 |
| 0,5 Hz/s, −19 dB | 3,28 | 3,33 |
| 1 Hz/s, −16 dB | 2,75 | 2,87 |
| 2 Hz/s, −16 dB | 2,67 | 2,81 |
| 2 Hz/s, −19 dB | 2,36 | 2,45 |

Da 0 a 5% in più.

In banda affollata, 40 periodi veri di 20 m: 3,65 s senza le aggiunte, 4,30 con la 888 e la 890 (+18%), 4,52 con anche la 763 (**+24%**). Siamo
quindi al limite del 25%, senza contare la voce 889 (ramo a parte). In HF però la 763 non parte mai. Sulle bande vuote la
888 da sola supera già il 25% in percentuale (rumore: da 1,68 a 2,22 s), perché la base è piccola: la 763 aggiunge 0,04 s.

## Limiti

- **A PC carico rende poco.** Con tutti i core occupati la voce 888 usa da sola il secondo e alla deriva non resta tempo: a 1 Hz/s e
  −16 dB si leggono 34 segnali su 120 invece di 120. Un tempo suo darebbe le righe anche lì, ma con altra CPU.
- La deriva deve essere quasi costante nei 13 secondi. Un oscillatore che cambia verso a metà periodo non si recupera.
- Una riga «d» con un nominativo mai sentito passa dal filtro di sempre e può essere scartata.

## Strumenti

`tools/banco763/`: `deriva.f90` e `fa.sh` (solo il passaggio), `sim.f90` e `fa-sim.sh` (segnali simulati), `conta.js` (decoder intero).
Prove: `test_nbm_ft8_drift`, `wideDriftOnlyOnVhfAndUp` in `test_nbm_late_batch`.
