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

## Voce 913: scariche e portanti

31 dicembre, per la 1.19. Stesso passaggio, stesso posto. Test: `test_nbm_ft8_phase`, parte «scariche».

Prima il rumore era uno solo per tutto il messaggio. Ora si guarda anche simbolo per simbolo e tono per tono:

- scarica: gli 8 toni di quel simbolo sono tutti forti;
- portante, o resto di un altro segnale: lo stesso tono è forte per 11 simboli di fila.

Dove il rumore supera 4 volte la media, quel pezzo conta di meno. Sotto quella soglia non cambia niente.
I momenti forti del segnale (QSB) contavano già di più con la 888, che segue la forza simbolo per simbolo.

Chi non si legge così, e aveva pezzi disturbati, si riprova coi pesi normali. Questi secondi tentativi vengono dopo
tutti i primi: se il secondo di tempo finisce, si perdono solo loro.

### Misure

200 periodi veri di 20 m, il passaggio da solo, senza limite di tempo:

| Prova | In più, confermate | In più, probabili | Senza riscontro |
|---|---|---|---|
| Come la 888 (decoder finale, limite 1 s) | 56 | 24 | 0 |
| Solo scariche | 61 | 26 | 0 |
| Scariche e portanti | 69 | 31 | 0 |
| **Scariche e portanti, più il secondo tentativo** | **75** | **34** | **0** |

- Righe false: 0 su 200 periodi di rumore e 0 su 40 al contrario.
- `ft8-vere`: 16 righe in più invece di 12, qui senza righe di altri programmi per confermarle.
- Dieci scariche di 0,16 s, 4 volte il rumore, sopra un segnale a -16 dB: 7 letti su 10, prima 3.
- Scariche 8 o 16 volte il rumore: 0-2 letti su 10, prima 0. Lì è la ricerca del segnale che non lo trova più.
- Portante fissa sopra un segnale simulato, 3 volte più forte o oltre: 0 letti su 10, come prima.

Col decoder finale e il limite di 1 secondo, 270 periodi contro la beta8 di oggi (al contrario: 40 periodi, 0 righe):

- righe di oggi perse o cambiate: 0;
- 20 m: 73 confermate, 34 probabili, 0 senza riscontro; `ft8-vere` 16 in più; banda simulata 18;
- rispetto alla sola 888: 34 righe nuove e 4 in meno. Le 4 non sono righe di oggi: le trovava solo la 888.

CPU: il passaggio da solo passa da circa 0,75 a 1,1 s a periodo senza limite, quindi a banda piena arriva spesso al limite.
Il giro finale non è confrontabile coi tempi di ieri, perché il PC era più scarico. Non provato in aria.

## Voce 912: smettere prima quando è inutile

31 dicembre, per la 1.19. Test: `test_nbm_ft8_phase`.

Dopo ogni giro si contano i controlli di parità ancora sbagliati, su 83. Se sono più di 37 il candidato si lascia.
Col rumore ne restano sbagliati circa la metà.

| Limite | Righe diverse, 270 periodi | Tempo del passaggio a periodo |
|---|---|---|
| Nessuno | - | 0,99 s |
| 39 | 0 | 0,92 s |
| **37** | **0** | **0,76 s** |
| 35 | 2 | 0,67 s |
| 33 | 3 | 0,69 s, misura fatta in un altro giro |

Col decoder finale e il limite di 1 secondo, rispetto alla 913: 0 righe perse e 2 confermate in più, perché il tempo ora
basta. Totale nei 200 periodi di 20 m: 75 confermate, 34 probabili, 0 senza riscontro. Righe di oggi perse: 0.
False: 0 su 40 periodi al contrario (decoder finale) e, col limite 33, 0 su 200 di solo rumore.

«Ripetere con pesi diversi»: lo fa il secondo tentativo della voce 913. Provati e scartati: fino a 6 giri e ritorno
dimezzato, nessuna riga in più.

## Voci 910 e 916: righe al limite, con «?»

31 dicembre, per la 1.19. Test: `test_nbm_ft8_phase` e `atLimitLines` in `test_nbm_late_batch`.

Il passaggio dà a ogni messaggio un margine: quanto spiega il segnale meglio del rumore. Da 5 in su la riga è sicura,
come prima. Fra 0 e 5 ora esce in grigio con «?», ma solo se supera tutti questi controlli:

1. forma di tutti i giorni: due nominativi senza barra, o CQ e uno, più locatore, rapporto, RR73, RRR o 73;
2. nominativi tutti conosciuti (il filtro di sempre delle righe tardive);
3. locatore nel paese giusto (voce 840);
4. nessuna riga sicura letta nello stesso punto.

La riga grigia si vede e basta: non guida il QSO, la Multi Answer, le risposte automatiche, non cambia il rapporto e non
va a PSK Reporter. Se MSHV legge bene la stessa riga, quella sicura si vede lo stesso.

### Misure, decoder finale

| Registrazioni | Periodi | Confermate | Probabili | Senza riscontro |
|---|---|---|---|---|
| 20 m, gruppo 2 | 100 | 7 | 8 | 2 |
| 20 m, gruppo 4 | 100 | 3 | 1 | 0 |
| `ft8-vere` | 40 | nessun altro programma da confrontare | - | 5 |

- Le 2 senza riscontro sono «R6OP LA8MGA JP88» e «JF3IPR EA7CB IM86»: locatore nel paese giusto, possono essere vere.
- Righe sicure cambiate: 0 su 270 periodi.
- Senza segnali: col rumore nessuna arriva a margine 0 (200 periodi). Al contrario ci arrivano 6 su 40 periodi, tutte con
  nominativi inesistenti e forma strana («CZ2CWE KE5JGL R JL97»): il filtro le scarta tutte.

La riga grigia non è stata guardata a video, né provata in aria.

## Voce 917: prima chi chiama me

31 dicembre, per la 1.19. Test: `test_nbm_ft8_phase`, parte «precedenza».

Il passaggio della 888 ha un secondo al massimo. L'ordine in cui guarda i segnali conta quando il tempo non basta:

1. zona della frequenza RX, entro 10 Hz: era già la prima, per come è fatta la ricerca;
2. **nuovo:** chi sembra chiamare me;
3. gli altri, dal più forte.

Chi chiama me si riconosce prima di decodificare: i simboli 8-16 portano solo il primo nominativo, quindi sono uguali in
tutti i messaggi per me. Cambia solo l'ordine, nessuna soglia. Senza nominativo, o con uno speciale, resta tutto com'è.
Sui PC con meno di 4 thread il passaggio non parte, come prima.

### Misura

33 periodi veri di 20 m in cui il passaggio legge «X chiama Y»: rifatti fingendo di essere X, con poco tempo. Due giri,
dalle 10:27 alle 10:47; con 1 secondo misurata una versione precedente della 917.

| Tempo concesso | Prima | Con la precedenza |
|---|---|---|
| 0,05 s | 18 e 18 | 22 e 22 |
| 0,1 s | 19 e 19 | 26 e 27 |
| 0,2 s | 22 e 22 | 29 e 29 |
| 0,3 s | 27 e 27 | 30 e 31 |
| 1 s | 33 | 33 |

La prima versione peggiorava (26 contro 30 a 0,3 s): il riconoscimento costava troppo. Ora usa uno spettro solo per
tutti. Non provata in aria.

## Voce 891: nominativi mai sentiti, con «?»

31 dicembre, per la 1.19. Test: `neverHeardLines` in `test_nbm_late_batch`.

Il filtro anti-falsi della fase tardiva butta una riga se anche un solo nominativo non è negli elenchi, né sentito
nell'ultima ora. Vale per tutte le fonti: beta8, passaggio nuovo e MSHV. Ora la riga si vede in grigio con «?» se:

- ha la forma di tutti i giorni (la stessa della voce 916);
- tutti i nominativi sono di un paese che esiste e il locatore sta in quel paese;
- non ha già una sigla (a1-a9, «d», «?»): due dubbi insieme non passano.

Come le altre righe con «?» si vede e basta: niente QSO, risposte automatiche, Multi Answer o PSK Reporter.

| Prova | Periodi | Righe buttate per il nominativo | Con la forma giusta | Confermate |
|---|---|---|---|---|
| 20 m, gruppi 2 e 4 (beta8 e passaggio) | 200 | 79 | 73 | 70 |
| `ft8-vere` | 40 | 3 | 3 | senza confronto |
| Solo rumore e al contrario | 240 | 0 righe sicure | - | - |
| Registro di IC8TEM del 30/12, MSHV compreso | 225 | 23 | 18 | in 16 il nominativo torna più volte |

Paese e locatore li controlla il programma, il banco no: la tabella si ferma alla forma. Restano fuori i nominativi
speciali senza rapporto o locatore («CQ EG26XMAS»). Non guardata a video, né provata in aria.
