# Studio 861 e 911: segnali FT4 deboli, passaggio a fase seguita (31/12/2026)

IC8TEM: la 1.19 punta sui segnali FT4 deboli, misurando righe false e CPU; solo aggiunte, nessun segnale perso.

## Cosa fa

In coda al decoder FT4, sull'audio già ripulito dalle righe trovate, riprova i candidati rimasti seguendo la fase del
segnale simbolo per simbolo: è il metodo della voce 888 in FT8 (`docs/STUDIO-888-PASSAGGIO-FASE-FT8.md`), con 4 toni, 103
simboli e 2 bit per simbolo. Metrica normale, di Bessel e coerente si uniscono prima della correzione d'errore.
Codice: `lib/ft4/nbm_ft4_phase.f90` e `nbm_ft4_fase` in `lib/ft4_decode.f90`. Test: `test_nbm_ft4_phase`.

- Solo con la decodifica profonda; non in Fox e Hound.
- Si ferma da solo dopo 0,4 s (0,2 s con meno di 4 thread). Prima la zona della frequenza RX, poi i segnali più forti.
- Una riga esce solo se il messaggio spiega l'audio molto meglio del rumore (margine 5).

## Segnali simulati

Righe giuste, stesso decoder senza e con il passaggio. 100 periodi per livello.

| Segnale | Oggi | Nuovo |
|---|---|---|
| Rumore bianco, −17 dB | 85 | 99 |
| −18 dB | 34 | 87 |
| −19 dB | 9 | 55 |
| −20 dB | 1 | 16 |
| Evanescenza, −16 dB | 42 | 86 |
| −17 dB | 17 | 58 |
| −18 dB | 7 | 29 |
| −19 dB | 1 | 9 |
| Banda affollata, 30 periodi e 750 segnali | 592 | 624 |
| Banda molto affollata, 60 periodi | 972 | 1021 |

La soglia scende di circa 1,3 dB col rumore bianco. Righe perse: 0. Righe false in più: 0.

## Registrazioni vere

- 40 periodi in aria: 187 righe oggi, 192 col passaggio. Cinque sono nuove, tutte con un nominativo sentito anche in altri
  periodi; una sesta, già letta con `<...>`, ora mostra il nominativo intero. Nessuna persa.
- Righe false: 0 nei 200 periodi di solo rumore, 0 nei 40 veri suonati al contrario, 0 in 202 registrazioni FT8 lette come
  FT4. Su circa 3500 parole nate dal rumore il margine migliore è −0,8.

## Costo

Sul PC di sviluppo (i7-7700), un thread: 20-40 ms in più a periodo con la banda vuota, 100-170 ms con la banda affollata.

## Da provare

- In aria.
- Su un PC a 2 core: il limite di 0,2 s non è stato misurato lì.
