# Voce 820: MSK144 su tutta la banda, il programma MSKMAP

IC8TEM, 29/12: «per la 1.18 studia se sia possibile realizzazione un esecutivo a parte per msk144 che sia simile ad un map65 o al
qmap, e che quindi mi mostri le decodifiche sulle altre frequenze fuori dalla freq di chiamata o sintonizzata al momento».

**Risposta: sì, ed è scritto.** MSKMAP decodifica insieme 88 canali su circa 88 kHz. Legge quanto la catena di oggi su una
frequenza sola, in un'ora di solo rumore non ha inventato righe, e a banda tranquilla costa circa il 14% di un core di questo PC.
Su un PC vecchio la banda intera regge se è pulita; con molte portanti fisse no, e va ristretto il tratto. **In aria non è mai stato
provato**: tutti i numeri vengono da segnali finti.

## Come sono fatte le misure
Banco `tools/msk144_largo/banco.cpp`, segnali come `msk144sim` (dB sul rumore in 2500 Hz, ping che salgono e scendono, larghezze
0,03-0,3 s). PC: i7-7700 a 3,6 GHz, **mai scarico**: altre sessioni compilavano. Il tempo è in cicli di CPU del solo filo di calcolo,
quindi il carico degli altri pesa poco. «% di un core» vuol dire di un core di questo PC.

### Ping letti, contro la catena di oggi
La catena di oggi è `IqChannel` + `mskrtd` con F Tol 500, un canale già centrato sul ping. 672 ping da -4 a +5 dB, 48 kHz:

| | letti | solo lei |
|---|---|---|
| Catena di oggi | 447 | 15 |
| MSKMAP | 455 | 23 |

| dB | ping | oggi | MSKMAP |
|---|---|---|---|
| -4 | 73 | 17 | 14 |
| -3 | 60 | 23 | 25 |
| -2 | 69 | 33 | 34 |
| -1 | 66 | 36 | 39 |
| 0 | 80 | 57 | 57 |
| 1 | 75 | 50 | 51 |
| 2 | 57 | 48 | 47 |
| 3 | 68 | 60 | 65 |
| 4 | 63 | 63 | 62 |
| 5 | 61 | 60 | 61 |

La differenza (8 su 672) è dentro il caso: si può dire «uguali», non «meglio». I 15 che legge solo la catena di oggi sono persi davvero,
ma quella catena resta in NBMODES e non è stata toccata.

### Righe false
- Solo rumore, 96 kHz, 89 canali: **0 righe in un'ora** (30 giri da 2 minuti), più altre 0 in dieci minuti prima dell'ultima modifica.
  Zero in un'ora vuol dire meno di circa 3 l'ora, non «mai».
- Portanti fisse, impulsi di rete a 100 Hz e ping insieme: 0 inventate.

- **Una riga sbagliata coi ping**: nelle prove sul Doppler (6 giri, 2430 ping) un ping vero è uscito come «<...> CUD6OXGJ CO». Un nominativo
  con uno spazio in mezzo non si può trasmettere: ora questi messaggi si scartano (`possible` in `mskmap/engine.cpp`). Uno sbagliato ma
  scritto in forma valida può ancora uscire, come nella catena di oggi: il decodificatore è lo stesso.

### Doppler (IC8TEM, 29/12)
«Il problema del doppler è che questo valore non sia precisamente sempre 1500»: il centro audio si sposta. Con la radio su 144,347 e il
centro audio a 1700 Hz il segnale sta a 144,3487, cioè DF +200.
- **Radio e DF separati**: la radio va sul kHz intero più vicino a «centro del segnale meno 1500 Hz», il resto è DF, in una colonna sua e nel
  registro. Il doppio clic va sul kHz intero. Prima, oltre 250 Hz di scarto, inseguiva il Doppler: IC8TEM, «è troppo poco».
- **±500 Hz**, come il massimo di F Tol in MSK144 (20-500, e NBMODES parte sempre da 500).
- **Canali centrati su «radio al kHz + 1500»**. Prima stavano sui kHz interi, e una stazione senza Doppler cadeva a metà fra due.

Ping letti secondo la distanza dal mezzo del canale, stesso rumore e stessi 405 ping da -4 a +5 dB:

| Scarto | 0 | +200 | -200 | +400 | -400 | 500 |
|---|---|---|---|---|---|---|
| Letti | 269 | 266 | 272 | 258 | 267 | 252 |

Prima una stazione senza Doppler era nel caso «500», ora è nel caso «0»: 17 ping in più su 405, circa il 4% dei ping. È un giro solo.

Limiti: DF è Doppler più errore delle due radio, e non si possono separare. Oltre i 500 Hz si decodifica lo stesso, ma la stazione finisce sul
kHz accanto (+600 diventa -400): più facile in 432 MHz, dove il Doppler è il triplo dei 2 m. Chi chiama fuori dai kHz interi si vede come DF.

### CPU
Le misure sono coi canali sui kHz interi (89); nel programma ora sono 88.


| Scena | Tratto | % di un core | Blocco peggiore (limite 299 ms) |
|---|---|---|---|
| Solo rumore, 96 kHz | 88 kHz, 89 canali | 14 | 53 ms |
| Solo rumore, 192 kHz | 88 kHz, 89 canali | 14 | 51 ms |
| Solo rumore, 192 kHz | 184 kHz, 185 canali | 28 | 94 ms |
| 8 ping al secondo, 96 kHz | 88 kHz | 41 | 295 ms |
| 8 ping al secondo, 192 kHz | 88 kHz | 41 | 282 ms |
| Ping a coppie vicine, 96 kHz | 88 kHz | 68 | 829 ms |
| 12 portanti fisse, 96 kHz | 88 kHz | 88 | 455 ms |
| Portanti, impulsi e ping, 96 kHz | 88 kHz | 112 | 498 ms |
| Solo rumore, senza medie lunghe | 88 kHz | 10 | 41 ms |
| 12 portanti, senza medie lunghe | 88 kHz | 66 | 386 ms |

Conta quanti canali si cercano, non il campionamento. Il programma di oggi riceve sempre 96 kHz; i 192 kHz sono provati solo nel banco.

Prima strada scartata: le routine di oggi su ogni canale costano circa il 65% di un core **per canale**.
Il filtro di `mskmap/screen.cpp` (scarta le trame da cui non può uscire una parola del codice) ha dimezzato la CPU coi ping e tolto il
60% con le portanti, a ping letti uguali.

### Stima per un PC a 2 core e 4 GB
**È un conto, non una misura.** Ipotesi: un core tre volte più lento di questo.

| Scena | % di un suo core | Regge |
|---|---|---|
| Banda tranquilla, 88 kHz | circa 42 | sì |
| 8 ping al secondo, 88 kHz | circa 123 | no: rinuncia alle medie lunghe e può saltare blocchi |
| 12 portanti, 88 kHz | circa 260 | no: salta blocchi |
| 12 portanti, tratto di 20 kHz | circa 60 | sì, in proporzione ai canali |

La decodifica sta in un filo solo a bassa priorità: non prende mai più di un core, e NBMODES viene prima. Se resta indietro di 3 s
rinuncia alle medie lunghe, oltre i 10 s butta il vecchio e scrive quanti blocchi ha saltato. Il consiglio per i PC vecchi è restringere
**Decode from … to**.

## Programma a parte o linguetta
| | Programma a parte | Linguetta in NBMODES |
|---|---|---|
| CPU della decodifica | uguale | uguale |
| RAM | programma intero: 37 MB in uso, 56 riservati, fermi per un minuto e mezzo | motore: al più 12 MB |
| Se si blocca o cade | NBMODES resta in piedi | cade anche NBMODES, durante un QSO |
| Memoria dei nominativi di `packjt77` e stato di `msk144decodeframe` | suoi | in comune col decoder dal vivo: serve un blocco |
| A NBMODES chiuso | funziona | no |
| Finestre | una in più | nessuna |

**Meglio il programma a parte**, per la sicurezza del QSO e non per la CPU: il prezzo è la RAM e una finestra in più. La linguetta conviene a chi
ha poca RAM o lo schermo piccolo. Le due strade non si escludono: la linguetta può essere la porta d'ingresso di MSKMAP. Quanto il blocco
in comune farebbe aspettare il decoder dal vivo **non è misurato**.

## Aggancio per la voce 829
- **Avvio**: `mskmap --nbmodes-iq=50006 --nbmodes-source=RICEVITORE --nbmodes-qsy=NOME`, dove NOME è
  `MainWindow::nbmQsyServerName ()`. Oggi lo apre `Map65Window::openProgram`, che accende anche il flusso. All'avvio MSKMAP chiede la
  fonte in una finestra; `--no-popup` la salta. In prova anche `--test-mode`.
- **Flusso**: UDP su 127.0.0.1, pacchetti Linrad a 96 kHz a 16 bit, uno o due canali (`nbm::linrad::pack`), porta 50006
  (`iqOutPort3`). In TX arrivano zeri e non decodifica.
- **Clic**: MSKMAP scrive su un `QLocalSocket` `{"cmd":"qsy","hz":144362000}`; `nbmQsyFromMskmap` mette modo e frequenza e risponde
  `{"what":"qsy","ok":true}` oppure `false` con un testo. La TX non si può nemmeno chiedere: il campo non esiste.
  La frequenza da mandare è `qsylink::dialFor`, il kHz intero senza il Doppler; lo scarto da mostrare è `qsylink::dfOf`.
- **Rifiuta** se si trasmette, con Abilita TX acceso o con una chiamata automatica armata (W&P, Attendi e chiama, Caccia, Multi Answer).
- **Motore dentro NBMODES**, se servisse: libreria `nbm_mskmap`, classe `nbm::mskmap::Decoder` (`push`, `setRange`, segnali `decoded`,
  `spectrum`, `state`). Un solo oggetto per processo, e prima va messo il blocco in comune scritto sopra.

## Punti deboli
1. **Segnali finti.** Rumore bianco, ping di forma ideale, nessun Doppler che cambia, nessuna intermodulazione. Le portanti una ogni
   7,3 kHz sono inventate: una banda vera può essere più pulita o peggiore.
2. **Il PC vecchio non è stato provato.** Il fattore tre è un'ipotesi.

Obiezione più forte: in meteor scatter quasi tutti chiamano sulla frequenza di chiamata, quindi in una giornata normale MSKMAP potrebbe
mostrare poco più di quello che si vede già. Serve quando i QSO si spostano, nelle piogge e nei contest. Solo l'aria lo dice.

## DOVE POTREI SBAGLIARE
- Il centro di serie (144,350 e 50,270): copre circa ±44 kHz, e chi lavora più in alto non si vede finché non lo si sposta.
- L'uguaglianza con la catena di oggi vale per F Tol 500 e un canale centrato: chi oggi usa una F Tol più stretta potrebbe vedere numeri diversi.
- Con un segnale fortissimo vicino (la stazione locale) il ricevitore vero può saturare: il banco non lo simula.

## Programmi simili
Ricerca breve del 29/12: nessuno confermato che cerchi l'MSK144 su tutta una banda. JTSkimmer lo fa su frequenze scelte a mano. MSHV e
OpenWebRX+ non confermati.

## Resta da fare
- Prova in aria con un SDR vero.
- Il titolo e il menu della finestra dicono ancora solo «MAP65 / QMAP dall'SDR».
- Testi nelle lingue oltre l'italiano; HTML e PDF dei manuali.
