# La metrica di Bessel in MSK144 e FSK441 (voce 823, 29/12/2026)

Richiesta di IC8TEM: «valuta se la metrica di bessel sia applicabile anche a msk144 o fsk441». È una valutazione con un banco di
prova a parte (`tools/ms_bessel`): **il programma non è cambiato**.

## In breve

| | Applicabile? | Che cosa si guadagna |
|---|---|---|
| MSK144 | **No** | 2 messaggi in più su 2757: niente. Un'altra strada (la fase che si muove) ne dà 155, +5,6% |
| FSK441, lettere del ping singolo | **No** | I messaggi completi restano gli stessi |
| FSK441, ripetizioni dentro un ping lungo | **In parte** | 166 messaggi in più su 27.600 ping, con 141 righe sbagliate: quasi una per una |
| FSK441, somma dei ping (★) | **In parte** | 111 messaggi in più in 2400 periodi, ma con righe sbagliate in più |

- False righe: zero in MSK144; in FSK441 zero sul rumore puro, ma la ★ sbaglia già oggi molti testi (vedi sotto).
- Tutti i guadagni sono su **segnali simulati**. Per FSK441 non c'è nemmeno una registrazione vera.

## Teoria (non misure)

**Che cosa fa la Bessel.** Quando si conosce la frequenza del segnale ma non la sua fase, la Bessel dice quanto fidarsi di ogni tono
ricevuto. In FT8 e Q65 serve perché ogni simbolo è un tono a sé e la correzione d'errore usa bene quel «quanto fidarsi».

**MSK144.** Qui l'informazione sta proprio nella fase.
- Senza un riferimento di fase la Bessel non sa nulla: se si rovesciano tutti i bit di un pezzo, l'energia ricevuta è identica. Il
  banco lo conferma: il valore più alto trovato è 0,00003, cioè zero.
- Con i 16 bit di sincronismo come riferimento la formula diventa quasi uguale a quella coerente di oggi. Non c'è da guadagnare.
- L'estensione sensata è un'altra: oggi si suppone una fase ferma per tutta la trama (72 ms). Si può invece lasciarla muovere piano
  e sommare tutte le possibilità. Qui si chiama «fase mobile».

**FSK441.** Il messaggio non ha correzione d'errore: ogni carattere sono tre toni, letti uno per uno.
- Per un tono solo la Bessel cresce sempre con l'energia: il tono più forte resta il più forte e la lettera non cambia.
- Può contare solo dove si **sommano** più toni: l'inizio del carattere, le ripetizioni nel ping, un elenco di messaggi possibili,
  la somma dei ping ★ (voce 150).

**Ping molto corti.** In MSK144 20 ms portano circa 40 bit e 50 ms circa 100, contro i 90 d'informazione del messaggio. A 20 ms non
c'è metrica che basti; a 50 ms quasi. In FSK441 20 ms sono circa 3 caratteri su 14-19.

## Come si è misurato

- «Oggi» è il decoder intero: in MSK144 WSJT-X più MSHV sul periodo, in FSK441 il decoder del programma con le stelle.
- dB riferiti a 2500 Hz, rumore bianco, ping ad ampiezza costante, nominativi casuali, frequenza casuale entro ±100 Hz.
- Controllo del banco: il testo FSK441 riletto è uguale a quello del programma in tutti i ping. Il demodulatore di controllo in
  MSK144 non dà mai messaggi in più. Contro il vero `mskrtd` ha letto 26 messaggi invece di 27, su 54 ping.
- Fra parentesi quadre l'intervallo di confidenza al 95%.

## Misure: MSK144

Messaggi letti oggi e messaggi **in più**, che oggi non legge nessuno dei due decoder.

| Ping | Segnale | Ping provati | Oggi | Bessel col sincronismo | Fase diritta | Fase mobile |
|---|---|---|---|---|---|---|
| 50 ms | +4 dB | 270 | 0 | 0 | 0 | 0 |
| 50 ms | +8 dB | 270 | 0 | 0 | 1 | 1 |
| 100 ms | -1 dB | 270 | 58 | 0 | 7 | 8 |
| 100 ms | 0 dB | 810 | 420 | 2 | 29 | **77** |
| 100 ms | +1 dB | 270 | 238 | 0 | 7 | 11 |
| 200 ms | -3 dB | 270 | 180 | 0 | 5 | 9 |
| 200 ms | -2 dB | 810 | 753 | 0 | 5 | 3 |
| 200 ms | -1 dB | 270 | 268 | 0 | 0 | 0 |
| 200 ms, evanescenza 5 Hz | 0 dB | 270 | 262 | 0 | 1 | 2 |
| 200 ms, evanescenza 10 Hz | +1 dB | 270 | 250 | 0 | 4 | 10 |
| 100 ms, evanescenza 10 Hz | +1 dB | 270 | 99 | 0 | 5 | **24** |
| 100 ms, deriva 40 Hz/s | +1 dB | 270 | 229 | 0 | 6 | 11 |
| **Totale** (senza i 50 ms) | | 3780 | 2757 | **2** | 69 | **155** |

I ping da 20 ms non sono stati misurati in MSK144: per la teoria non ci sono abbastanza bit.

- **Bessel**: 2 su 2757. Usata al posto di oggi leggerebbe **meno** (a 100 ms e 0 dB 332 messaggi contro 396 del demodulatore come quello di WSJT-X).
- **Fase mobile**: +5,6% in media. Il meglio è a 100 ms: a 0 dB +18%, cioè 77 dei 390 ping persi oggi, il 20% [16-24%]; con
  evanescenza di 10 Hz 24 dei 171 persi, il 14% [10-20%].
- In decibel, a 100 ms e 0 dB, vale circa 0,3 dB (stima: da 0 a +1 dB oggi si passa da circa 140 a 238 messaggi su 270).
- Da sola la fase mobile non batte nettamente oggi (416 contro 396): il guadagno viene dal provarla **dopo**, sui ping persi.
- Una semplice seconda prova, la «fase diritta», dà già 69 di quei 155: una parte del guadagno è solo un tentativo in più.

**False righe**: zero in tutte le prove. Sul rumore puro (30 minuti, 5940 blocchi, F Tol 200) nessuna riga prima né dopo. Con zero in mezz'ora
si può solo dire: meno di 6 all'ora [95%].

**Registrazioni**: 8 file copiati, di cui solo 2 presi dall'aria; gli altri 6 sono simulati. Sui 2 veri oggi si leggono 3 messaggi, con
l'aggiunta gli stessi 3. Con gli stessi 8 file rovesciati e F Tol
500: nessuna riga, né oggi né con l'aggiunta.

**Tempo**, F Tol 500, un filo. È tempo di processore, non a orologio, perché il PC era al 100% per altri lavori. 20 blocchi a prova, 1-3
prove per caso; comprende l'avvio del banco.

| | Tempo di processore per blocco (0,3 s di audio) |
|---|---|
| Oggi, WSJT-X | 267-277 ms |
| Stessa ricerca, demodulatore di controllo | 263-267 ms |
| Stessa ricerca, Bessel | 259-264 ms |
| Stessa ricerca, fase mobile | 275 ms (una prova sola) |

- Una passata **separata** dopo quella di oggi la raddoppia: su questo PC terrebbe un core quasi sempre occupato, solo per questo. Su un
  PC vecchio a 2 core **non è proponibile**.
- **Dentro** la ricerca già fatta la fase mobile costerebbe poco: 275 ms contro 265, circa 4%, dentro le oscillazioni della misura.

## Misure: FSK441

1200 ping per punto, due serie indipendenti per alcuni punti.

**Il limite vero è trovare il ping**, non leggerlo. Con ping da 100 ms il programma ne trova 632 su 1200 a +1 dB, 1176 a +2 dB, tutti a
+3 dB. Nessuna metrica recupera un ping che non è stato trovato.

**Ping singolo.** Messaggi completi, oggi e con la Bessel che sceglie l'inizio del carattere:

| Ping | Segnale | Oggi | Con Bessel | Senza Bessel (stessa idea, conto di oggi) |
|---|---|---|---|---|
| 20 ms | +6 dB | 0 | 2 | 1 |
| 50 ms | +3 dB | 63 | 67 | 67 |
| 50 ms | +6 dB | 62 | 68 | 71 |
| 100 ms | +1 dB | 26 | 26 | 26 |
| 100 ms | +3 dB | 97 | 98 | 98 |
| 200 ms | +1 dB | 47 | 47 | 47 |
| 200 ms | +3 dB | 366 | 366 | 366 |

I caratteri giusti salgono di 0-5 punti su cento, e altrettanto senza Bessel. **La Bessel qui non serve.**

**Ripetizioni dentro lo stesso ping.** In 200 ms ci stanno 29 caratteri, cioè un messaggio corto quasi due volte: si possono sommare
le due copie. Totale su 23 punti, 27.600 ping, dove oggi si leggono 2031 messaggi completi:

| Conto usato (soglia 6) | In più | Righe sbagliate |
|---|---|---|
| Quello di oggi | 122 | 409 |
| Energia | 121 | 116 |
| Bessel | **166** | 141 |

- Il guadagno sta quasi tutto nei ping lunghi o coi messaggi corti: 200 ms a +3 dB 371 → 406, con evanescenza 228 → 274. A 100 ms
  col messaggio intero di rapporto il guadagno è di 0-11 messaggi su 1200.
- La Bessel è la metrica migliore delle tre, ma porta quasi una riga sbagliata per ogni riga giusta. Il testo sbagliato non si riconosce,
  perché FSK441 non ha un controllo d'errore.
- A 200 ms e +4 dB, dove oggi si legge già il 95%, è peggio: 83 giuste in più e 658 sbagliate su 3600 ping. Con ping forti
  servirebbe non mostrarla affatto.

**Somma dei ping ★.** 400 periodi per punto, stesso messaggio in tutti i ping. «Complete» = stelle col messaggio intero; «sbagliate» =
stelle col testo non giusto o non intero. Soglia di oggi 0,25; per energia e Bessel 0,65.

| Ping | Oggi: complete / sbagliate | Energia | Bessel | In più oltre a tutto quello di oggi (Bessel) |
|---|---|---|---|---|
| 6 da 50 ms, +4 dB | 31 / 203 | 1 / 24 | 6 / 26 | 5 |
| 4 da 100 ms, +2 dB | 45 / 80 | 63 / 73 | 76 / 57 | 39 |
| 4 da 100 ms, +3 dB | 34 / 54 | 36 / 61 | 43 / 38 | 14 |
| 4 da 100 ms, +4 dB | 21 / 16 | 16 / 37 | 20 / 27 | 4 |
| 3 da 200 ms, +1 dB | 41 / 62 | 52 / 129 | 74 / 82 | 42 |
| 3 da 200 ms, +2 dB | 32 / 26 | 38 / 22 | 37 / 8 | 7 |
| **Totale**, 2400 periodi | **204 / 441** | 206 / 346 | **256 / 238** | **111** |

- **Al posto** di oggi: più complete e metà sbagliate, ma nei ping da 50 ms si perderebbe quasi tutto (31 → 6). Contro la regola
  «solo aggiunte», quindi non si può sostituire.
- **In aggiunta** a oggi: 111 messaggi in più in 2400 periodi (4,6% dei periodi [3,9-5,5%]), ma fino a 238 stelle sbagliate in più,
  meno quelle uguali a stelle già mostrate (non contate).
- Qui la Bessel conta davvero più della semplice energia: 111 in più contro 92, e soprattutto 238 sbagliate contro 346.
- La soglia 0,65 è stata scelta su una prima serie di 200 periodi per punto; questi numeri vengono da una seconda serie.
- Audio rovesciato, 400 periodi: 17 stelle false oggi, 20 con la Bessel.

**Rumore puro**: 200 minuti, nessun ping trovato e nessuna riga, né oggi né con le altre metriche.

## Che cosa darebbe di più (solo indicazione)

- **MSK144: la fase mobile**, provata solo quando i due decoder di oggi non trovano nulla. È parente della Bessel (somma sulle fasi
  sconosciute), ma non è la metrica usata in FT8 e Q65.
- **FSK441: l'elenco dei messaggi possibili** fra me e il DX in QSO (le righe IARU: nominativi, rapporto, R, RRR, 73). Messaggi in
  più su 1200 ping, con soglia 30, e righe inventate quando i ping sono di altre stazioni:

| Ping | Segnale | In più, Bessel | In più, energia | Rapporto o riga sbagliata (Bessel) | Inventate con ping altrui |
|---|---|---|---|---|---|
| 50 ms | +3 dB | 62 | 57 | 13 | 0 |
| 50 ms | +5 dB | 148 | 133 | 32 | 0 |
| 100 ms | +2 dB | 420 | 402 | 6 | 0 |
| 100 ms | +4 dB | 808 | 803 | 16 | 0 |
| 200 ms | +2 dB | 413 | 403 | 1 | 0 |
| 200 ms | +4 dB | 63 | 63 | 1 | 4 |

  Il guadagno viene **dall'elenco**, non dalla Bessel: con la sola energia è quasi uguale (1861 contro 1914). E non è un confronto
  alla pari: l'elenco sa già chi sono i due corrispondenti, il decoder di oggi no. Un operatore esperto oggi completa a mente molti
  pezzi che qui contano come «non letti».
  Il pericolo è serio: l'errore tipico è un rapporto per un altro, per esempio 48 invece di 58 o R49 invece di 49.
- **FSK441, prima di tutto: il rivelatore dei ping**, che sotto +2 dB ne perde metà.

## Seguito: un controllo per scartare le righe sbagliate (FSK441)

Un solo tentativo, limitato alle somme di ripetizioni nel ping e di ping (★). Il controllo tiene una riga nuova solo se ha la forma
esatta di un messaggio e supera delle soglie: evidenza delle ripetizioni, distacco fra la prima e la seconda lettera nel punto più
debole, tratto continuo dentro un solo ping, numero di ping. Condizione per entrare nel programma: nessuna riga falsa in più.

Sedici scene simulate da 120 periodi (ping da 50 a 200 ms, evanescenza, due stazioni, messaggio che cambia, audio rovesciato, solo
rumore). Soglie scelte sulla prima serie e fissate prima di guardare la seconda, che ha semi diversi.

| Regola | Taratura: in più / false | Serie nuova: in più / false |
|---|---|---|
| Somma di ping, distacco ≥ 4, almeno 6 ping (quella scelta) | 4 / 0 | **3 / 1** |
| Messaggi completi letti oggi | 957 | 919 |

- La riga falsa è `SP1Q 9A2LDD R49` al posto di `SP1AQ 9A2LDD R49`: ha evidenza e distacco più alti di molte righe giuste, quindi
  alzare le soglie non la separa.
- Ripetizioni nel ping: in taratura nessuna soglia dà messaggi in più senza false. Con distacco ≥ 3, sulla serie nuova 8 e 8.
- Altre regole provate sulla serie nuova: distacco ≥ 4 e tratto ≥ 5 dà 5 in più e 0 false, ma in taratura aveva 1 falsa.
  Sceglierla adesso vorrebbe dire scegliere guardando il risultato.
- Solo rumore: nessuna riga, né oggi né col controllo (120 periodi per serie, cioè un'ora).
- Le decodifiche di oggi non si perdono, perché il controllo può solo aggiungere.
- Calcolo aggiunto: al massimo circa 8 ms di processore a periodo a 3,6 GHz. Su un PC vecchio a 2 core, a stima e non misurato, qualche
  decina di ms: il costo non è il problema.
- Una seconda serie di verifica, più lunga, è stata fermata prima della fine: non entra nei numeri.

**Esito: non conviene.** Circa lo 0,3-0,4% di messaggi in più, con una riga falsa già alla prima verifica. Il programma non cambia.

## Stime (non misurate)

- Fase mobile dentro il decoder di oggi, riusando la ricerca già fatta: da +4 a +7% di calcolo in MSK144. È un
  conto sui tempi del banco, non una prova del programma.
- Somma ★ in più con la Bessel: un secondo giro di una somma già leggera. Le metriche costano 0,1-0,3 ms a ping, l'accumulo in più
  non è stato cronometrato.

## Verifica critica

**Due punti deboli**
1. Tutto il guadagno è su segnali finti: ampiezza costante e rumore bianco. Un ping vero sale di colpo e cala piano, ha Doppler e
   scariche. I 2 soli file veri di MSK144 non hanno mostrato guadagno, e per FSK441 non c'è nulla.
2. Le simulazioni MSK144 usano F Tol 200 e non 500, per il tempo di calcolo, e al posto di `mskrtd` il demodulatore di controllo, che
   è quasi ma non esattamente uguale. Con F Tol 500 il rischio di false righe della fase mobile può essere più alto.

**L'obiezione più forte.** La fase mobile guadagna anche perché è un tentativo in più: quasi metà del suo risultato arriva pure con una
prova più semplice. Lo stesso +5% si potrebbe forse avere con più candidati o più medie nel decoder di oggi, senza teoria nuova. Il
confronto a parità di calcolo non è stato fatto.

## DOVE POTREI SBAGLIARE

- La fase mobile può rendere di più in aria (la fase vera si muove) o di meno (i ping veri sono spesso forti e già letti): i punti
  misurati sono scelti dove oggi si perde, quindi la media d'una serata sarà più bassa del 5,6%.
- Nella ★ ho supposto lo stesso messaggio in tutti i ping del periodo. Se cambia, o se ci sono due stazioni, può andare peggio.
- Le stelle «sbagliate» comprendono testi quasi giusti, che un operatore capirebbe: il danno vero può essere minore.
- Zero false in mezz'ora di rumore non basta per dire che in una notte non ce ne sarà nessuna.
- Il PC era al 100% per altri lavori: i tempi valgono come rapporto fra due misure vicine, non come valori assoluti. Un PC vero a
  2 core non è stato provato: le misure a orologio con 1 e 2 fili erano inutilizzabili e sono state scartate (i7-7700).

## Conclusione

- **MSK144: no alla Bessel.** Se si vuole qualcosa, conviene provare la fase mobile su registrazioni vere, con F Tol 500.
- **FSK441: no per leggere le lettere.** Nelle somme (ripetizioni nel ping e ★) la Bessel è la metrica migliore e un guadagno c'è, ma
  con circa una o due righe sbagliate per ogni riga giusta e nessuna prova vera: non proporla ora.
- **Il controllo sulle righe sbagliate non basta** (vedi «Seguito»): voce chiusa, non conviene.
- Servono registrazioni vere, soprattutto di FSK441, prima di toccare il programma.

## Rifare le prove

`tools/ms_bessel/compila.sh <build> <uscita>`, poi per esempio `banco_msk sim 100 0 0 0 30 301`, `banco_fsk uno 100 2 100 301`,
`banco_fsk stella 100 2 4 400 304`. L'ultimo numero è il seme: con lo stesso seme il risultato è identico.

Per il seguito: `banco_fsk_filtro <ms> <dB> <n ping> <periodi> <seme> [modo] [spread]`, poi `node tools/ms_bessel/filtro.js cerca <file>` per le
soglie e `node tools/ms_bessel/filtro.js prova S 0 4 0 6 <file>` per la verifica.
