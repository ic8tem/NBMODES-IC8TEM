# Voci 888, 909 e 911 (parte FT8): un passaggio in più per i segnali deboli

30 dicembre, per la 1.19. Sorgenti: `lib/ft8/nbm_ft8_phase.f90`, `lib/ft8/nbm_ft8_phase_pass.f90`. Banco: `tools/banco888`.

## In breve

Nella fase tardiva, dopo la beta8, gira un passaggio nuovo sull'audio già ripulito dai segnali letti.
Le righe di oggi restano tutte: il passaggio può solo aggiungerne, con «(L)», e non guida mai la sequenza.

## Che cosa fa

1. Cerca i segnali rimasti con la ricerca normale (`sync8`) e li allinea come la beta8.
2. Per ogni simbolo stima insieme la fase e la forza del segnale (24 fasi, 3 forze), seguendole per tutto il messaggio.
   Prova tre andature della fase: quasi ferma (lettura coerente), lenta, libera. La fase libera è la metrica di Bessel.
3. Unisce i casi più verosimili **prima** della correzione (voce 911).
4. Fa tre giri fra correzione e stima della fase, col passo profondo (OSD) su tutta la banda (voce 909).
5. Accetta il messaggio solo se spiega il segnale molto meglio del rumore (margine almeno 5; 15 per i messaggi rari).

Codice nostro. Niente di Decodium, niente media su più periodi.

## Quando parte

Solo FT8, almeno 4 thread, decodifica finale entro 2,5 s e ultima beta8 entro 6 s. Si ferma comunque dopo 1 secondo.
Sui PC con meno di 4 thread non parte mai.

## Misure

### Segnali simulati, 100 per livello

«Letti» conta il messaggio giusto, prima del filtro dei nominativi della fase tardiva. Il passaggio è misurato da solo.

| Segnale | Principale | Beta8 | Passaggio nuovo |
|---|---|---|---|
| Rumore bianco, -21 dB | 77 | 71 | 94 |
| Rumore bianco, -22 dB | 33 | 15 | 49 |
| Rumore bianco, -23 dB | 13 | 3 | 16 |
| Evanescenza, -19 dB | 67 | 64 | 82 |
| Evanescenza, -20 dB | 38 | 31 | 52 |
| Evanescenza, -21 dB | non misurato | non misurato | 23 |
| Evanescenza, -22 dB | non misurato | non misurato | 10 |

Principale e beta8 vengono dal banco della voce 750 (decoder della 1.13).

### Registrazioni vere, righe in più rispetto a oggi (principale + beta8)

Contate dopo il filtro dei nominativi, cioè quelle che l'operatore vedrebbe. MSHV tardivo non è nel confronto:
una parte di queste righe potrebbe già trovarla lui.

| Registrazioni | Periodi | Righe di oggi | In più, confermate | In più, probabili | Senza riscontro |
|---|---|---|---|---|---|
| 20 m, gruppo 2 | 100 | 5398 | 25 | 8 | 0 |
| 20 m, gruppo 4 | 100 | 5754 | 31 | 16 | 0 |
| `ft8-vere` | 40 | 1145 | 11 | 0 | 1 |
| Banda piena simulata | 30 | 986 | 17 | 0 | 0 |

- Confermata, 20 m: la stessa riga l'ha letta un altro programma nello stesso periodo.
- Confermata, `ft8-vere`: qui non ci sono righe di altri programmi; la stessa stazione, o il suo QSO, si trova nei
  periodi vicini. È una prova più debole.
- Probabile: la stessa stazione, a 10 Hz al massimo, letta da un altro programma entro 10 minuti.
- Senza riscontro: «IK0PEA JA1JQM PM95», -24 dB, margine 5,4. Può essere vera o falsa, non si può dire.

### Righe false

| Prova | Periodi | Righe |
|---|---|---|
| Solo rumore | 200 | 0 |
| Registrazioni al contrario | 40 | 0 |

La soglia è stata scelta guardando queste stesse 240 prove. Margine massimo visto: -2,7 col rumore, +2,7 al contrario.
Il controllo indipendente sono i 200 periodi di 20 m: nessuna riga senza riscontro.

### Tempo di calcolo

0,35 s a periodo con un segnale solo, 0,7-0,8 s a banda piena, 0,9-1,1 s al contrario. La beta8 ne usa circa 4.

## Prove scartate

- Soglie di ricerca più basse: 421 candidati in più, nessuna lettura in più.
- Sei giri invece di tre: nessun guadagno su 3 livelli su 4.
- Fase senza la forza del segnale: 49 letti contro 57 su 160.

## Col decoder finale

Stesse registrazioni, decoder compilato per intero, passaggio acceso contro la beta8 di oggi.

| Registrazioni | Periodi | Righe di oggi perse o cambiate | CPU a periodo, prima | Dopo |
|---|---|---|---|---|
| 20 m, gruppo 2 | 100 | 0 | 4,55 s | 5,26 s (+16%) |
| 20 m, gruppo 4 | 100 | 0 | 4,59 s | 5,44 s (+19%) |
| `ft8-vere` | 40 | 0 | 3,69 s | 4,32 s (+17%) |
| Banda piena simulata | 30 | 0 | 3,67 s | 4,36 s (+19%) |
| Al contrario (nessun segnale) | 40 | 0 | 1,98 s | 2,85 s (+44%, ma dura meno di una beta8 normale) |

Stesso programma, spento e acceso, sui primi 30 periodi del gruppo 4: 4,61 e 5,66 s (+23%). Il PC era carico di altre
build, quindi i tempi ballano di qualche punto. La percentuale è sul solo processo della beta8, non su tutta la decodifica.
Le righe in più della tabella sopra vengono da questo decoder.

Non provato in aria.
