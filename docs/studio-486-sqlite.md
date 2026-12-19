# Voce 486: conviene passare i database a SQLite? (studio, 17/12)

IC8TEM, 17/12: «il database call3.txt è grande. se pensi che passare i database in sqlite sia meglio, ma dovrai fare
tutto da solo perché io non so programmare in sqlite. dammi prima delle informazioni poi vediamo cosa devi fare».

Solo uno studio: nessuna riga del programma è cambiata. Ramo da rel1100.

## In breve

- **SQLite non serve**, né per CALL3 né per gli altri file. Per CALL3 risparmierebbe circa 20 MB di RAM e la riscrittura
  ogni 10 minuti. In cambio:
  - 15-25 ore di lavoro;
  - due copie da tenere allineate, perché il .txt resta per gli altri programmi e per il decoder JT65/JT4;
  - sul disco meccanico ogni nominativo nuovo costerebbe 5-15 ms di disco nel thread della finestra.
- **Quasi tutta la lentezza di oggi è della CPU, non del disco.** Rileggere CALL3 costa 7 s sul PC di sviluppo carico
  (4,2 s da IK0LYL): per ognuna delle 1,3 milioni di righe ci sono un'espressione regolare e varie stringhe Qt. La
  lettura dagli stessi byte dà **lo stesso identico indice in 0,4 s** (18 volte più veloce), senza cambiare il file.
- **Consiglio, dopo la 1.11.0**, tutto invisibile per l'operatore e niente da fare per lui:
  1. lettura veloce di CALL3 (2-3 ore);
  2. un solo indice per CALL3 e fase tardiva (3-4 ore, −10 MB);
  3. se si vuole di più, un indice binario accanto al .txt, letto mappato in memoria (4-6 ore, −20 MB impegnati,
     avvio in 0,1 s).

  Tutti gli altri file restano come sono.

## 1. I «database» di NBMODES oggi

Ogni istanza (`--rig-name`) ha la sua cartella dati in AppData: due istanze non leggono mai lo stesso CALL3 o lo stesso
log.

| File | Dimensione | Come si legge | Come si scrive | Chi altro lo usa |
|---|---|---|---|---|
| **CALL3.TXT** (locatori) | 20-21 MB, 1,32 milioni di righe | Indice compatto in RAM (16 byte a voce, 19 MB), costruito in sottofondo all'avvio (4,2 s da IK0LYL). Finché non è pronto, «Ricerca» legge il file riga per riga. | Ogni 10 minuti, se ci sono locatori imparati, legge tutto e **riscrive tutto**: file nuovo e poi scambio (`QSaveFile`). Una volta al giorno l'aggiornamento riscrive tutto, con una copia `.bak`. | **Sì**: formato `CALL,LOCATORE,,,` di WSJT-X, JTDX, MSHV e LIVETROPOVHF. Il decoder JT65/JT4 (Fortran) legge le prime 10.000 righe. |
| Gli altri lettori di CALL3 | — | Database della fase tardiva: hash ordinati, 11 MB, caricati alla prima riga tardiva **nel thread della finestra**. Indice MS a priori: 20 MB, solo nei modi MS, liberato dopo 10 minuti. | — | — |
| ALLCALL7.TXT | 0,7 MB, 100 mila righe | Intero in RAM al primo uso (FT8 sotto −20 dB). Lo legge anche il decoder Fortran. | Mai: solo lettura. | Formato JTDX |
| lotw-user-activity.csv | circa 6 MB, 239 mila righe | In sottofondo, 12 byte a nominativo (2,7 MB). | Scaricato ogni 24 ore con `QSaveFile`. | File di ARRL |
| cty.dat e state_data.bin | 0,35 e 0,5 MB | Interi all'avvio, meno di 0,5 s. | Scaricati a richiesta. | File di AD1C |
| **ALL.TXT** (decodifiche) | Cresce sempre: 27 MB sul PC di IC8TEM, centinaia di MB dopo mesi | Solo dal «Cerca» dello storico, in un thread. | **Una riga a decodifica**, in coda al file. Nessun limite di dimensione; la divisione per anno o per mese è facoltativa. | **Sì**: formato WSJT-X, lo leggono programmi esterni. |
| **Log ADIF** (nbmodes_log.adi) | 1-20 MB (17 MB sul PC di IC8TEM) | Worked-before in sottofondo (circa 250 byte a QSO in RAM). La finestra Log legge tutto nel thread della finestra. | **Un record a QSO**, in coda al file, con `QLockFile`. La finestra Log riscrive tutto con `QSaveFile` e copie datate. | **Sì**: l'ADIF è lo standard di LoTW, Club Log, QRZ e di ogni programma di log. |
| wsjtx.log | Piccolo | — | Una riga a QSO, in coda al file. | Formato WSJT-X |
| db.sqlite | Piccolo | **È già SQLite** (Qt Sql, driver QSQLITE): log Fox e Cabrillo di WSJT-X, aperto in modo esclusivo. | A ogni modifica | Nessuno |
| Filtri, Ricercati, DXpedition | Pochi kB | Nel file .ini | Nel file .ini | — |
| Altri piccoli: CALL3-imparati, rete dei locatori, MS-priori-appreso, DXCC di Club Log, code di invio | Pochi kB | Interi | `QSaveFile` | — |

Se il PC si spegne di colpo:

- i file che si riscrivono interi usano già `QSaveFile` (prima il file nuovo, poi lo scambio): resta il file vecchio o
  quello nuovo, mai uno a metà;
- i file scritti in coda (ALL.TXT, ADIF) possono perdere l'ultima riga, non il resto.

## 2. Le misure

Il banco di misura è in `tools/bench486/` (C++, stessa Qt 5.15 e stessa libreria SQLite 3.54.1 dell'installatore):

- ha girato su una **copia** del CALL3.TXT di serie: 1.324.019 righe, 21,2 MB, 1.267.272 nominativi;
- il PC di sviluppo (i7-7700, SSD) era **carico con due build in corso**;
- come disco meccanico ho usato il disco USB Seagate da 2,5" del PC (D:). Misurati senza la cache di Windows: 47 MB/s in
  lettura sequenziale e 5,2 ms per una lettura a caso.

RAM = crescita del processo rispetto a prima del caricamento (in uso / impegnata).

| | Oggi (.txt → indice) | Stesso .txt, lettura veloce | Indice binario letto tutto | Indice binario mappato | SQLite |
|---|---|---|---|---|---|
| Caricamento all'avvio | **6,9-7,8 s** (IK0LYL 4,2 s) | **0,39-0,44 s**, indice identico | 0,08 s | 0,0003 s | apertura 1-2 ms (la prima volta in WAL 1,1 s sul disco meccanico) |
| Prima ricerca | 0,005 ms | 0,005 ms | 0,005 ms | 0,05 ms | 0,07-0,2 ms. Sul disco meccanico, a cache fredda, 4-5 letture: circa 25 ms |
| 1000 ricerche | 1-2 ms | 1 ms | 1 ms | 7 ms | 20-30 ms (con Qt Sql 185-380 ms) |
| RAM | +27 / +28 MB, picco +50 MB | +20 / +20 MB | +19 / +19 MB | +10 MB di pagine del file (Windows le riprende se servono), +0 impegnata | **+3,5 / +2,4 MB** |
| Su disco | 21 MB | 21 MB | +19 MB accanto al .txt | +19 MB | **+26 MB** accanto al .txt |

Scritture: salvataggio di 50-100 locatori imparati, cioè quello che succede ogni 10 minuti.

| | SSD | Disco meccanico |
|---|---|---|
| Oggi: rilegge e riscrive tutto CALL3 (in un thread) | 75-230 ms, +43 MB di RAM per un momento | **0,4-0,95 s** |
| SQLite, diario DELETE, synchronous FULL | 7 ms (100 voci) | 190 ms; un inserimento da solo 270 ms |
| SQLite, diario DELETE, synchronous NORMAL | 5,5 ms | 215 ms; un inserimento da solo 160 ms |
| SQLite, WAL, synchronous FULL | 2 ms | 46 ms; un inserimento da solo 51 ms |
| SQLite, WAL, synchronous NORMAL | **0,7 ms** | **0,9 ms**; il disco si scrive al checkpoint (0,1-0,4 s ogni tanto, e alla chiusura) |

Prima conversione del CALL3.TXT in SQLite: 13 s sul PC di sviluppo carico, circa 30 s su un PC vecchio, in
sottofondo. Il file è di 25,7 MB.

Cosa vuol dire sul PC vecchio (Windows 7, 2 core lenti, disco meccanico). È una stima, ricavata da IK0LYL e dal disco
USB:

- oggi CALL3 è pronto dopo circa 8 s di CPU piena in sottofondo;
- con la lettura veloce sarebbe pronto in circa 0,5 s di CPU più 0,5 s di disco;
- SQLite non ha un tempo di caricamento, ma ogni nominativo non ancora letto costa 2-3 letture a caso: 10-15 ms sul
  disco meccanico. Oggi le ricerche si fanno nel thread della finestra (una per riga decodificata): con SQLite andrebbero
  spostate in un thread, se no la finestra si fermerebbe per un attimo nei primi minuti.

## 3. Rischi di SQLite

- **Compatibilità**: CALL3.TXT, ALL.TXT e l'ADIF sono letti da altri programmi e dagli operatori stessi (Blocco note,
  copia su un altro PC). Il .txt va tenuto comunque: SQLite sarebbe solo una **copia di lavoro** accanto, da rifare
  quando il .txt cambia (tasto «Aggiungi», modifica a mano, aggiornamento quotidiano).
- **Due copie da tenere allineate**: ogni scrittura va fatta in tutte e due, oppure il .txt va riscritto lo stesso. Il
  guadagno sulle scritture ogni 10 minuti sparisce se il .txt deve restare aggiornato.
- **Tanti punti da cambiare**: oggi CALL3 è letto in sette posti:
  - indice dei locatori;
  - «Ricerca» riga per riga;
  - fase tardiva;
  - MS a priori;
  - «Aggiungi»;
  - aggiornamento quotidiano;
  - decoder Fortran.
- **Migrazione**: la prima conversione richiede circa 30 s in sottofondo su un PC vecchio. Se il PC si spegne a metà si
  rifà dal .txt: nessun dato perso.
- **Antivirus**: SQLite tiene aperti i file `-journal`, oppure `-wal` e `-shm`. Alcuni antivirus li bloccano per un
  attimo e SQLite risponde «database is locked»: va gestito con un'attesa.
- **Due istanze**: ognuna ha la sua cartella, quindi nessun conflitto.
- **Backup**: un .txt si copia anche col programma aperto. Un database aperto in WAL va copiato insieme al suo file
  `-wal`, oppure a programma chiuso.
- **Linux e 32 bit**: nessun problema. Qt Sql e il driver QSQLITE sono già nell'installatore su tutte le piattaforme
  (Windows 64 e 32 bit, Linux, Mac), perché `db.sqlite` è obbligatorio dall'avvio: 0,3 MB di Qt5Sql e qsqlite più 1,5 MB
  di libsqlite3. Non serve nessuna libreria nuova.

## 4. Consiglio

Tutto dopo la 1.11.0. Nessuna modifica è visibile all'operatore, e i file restano dove e come sono.

| Database | Cosa fare | Guadagno | Lavoro |
|---|---|---|---|
| **CALL3.TXT** | **Lettura veloce**: si leggono gli stessi byte senza espressione regolare né stringhe Qt per riga. Banco: stesso indice, voce per voce. | Avvio dell'indice da 7 s a 0,4 s (IK0LYL: da 4,2 s a circa 0,25 s); meno CPU anche alla rilettura dopo l'aggiornamento | 2-3 ore con le prove |
| CALL3 + fase tardiva | **Un solo indice**: la fase tardiva usa quello dei locatori invece di rileggere il file nel thread della finestra. È già proposto nella voce 481. | −10 MB, niente blocco alla prima riga tardiva | 3-4 ore |
| CALL3 (facoltativo) | **Indice binario accanto al .txt** (`CALL3.idx`), mappato in memoria. Si rifà da solo quando il .txt cambia. | Pronto subito all'avvio, −20 MB di memoria impegnata | 4-6 ore |
| CALL3 (facoltativo) | **Scrittura meno spesso**: i locatori imparati restano nel piccolo `CALL3-imparati` e CALL3 si riscrive alla chiusura o una volta l'ora, invece che ogni 10 minuti. | Meno disco (0,4-1 s ogni 10 minuti sul disco meccanico) e meno picchi di RAM | 2-3 ore |
| CALL3 in SQLite | **No**: due copie da allineare, sette lettori da cambiare, ricerche da spostare in un thread. | 20 MB di RAM e la riscrittura | 15-25 ore |
| ALL.TXT | Lasciare com'è: scrivere in coda è già il modo migliore. Si potrebbe avvisare quando supera 200 MB. | — | (1 ora per l'avviso) |
| Log ADIF | Lasciare com'è: è lo standard che leggono tutti. | — | — |
| ALLCALL7, LoTW, cty.dat, Club Log | Lasciare com'è: piccoli e già compatti. | — | — |
| db.sqlite (Fox, Cabrillo) | Lasciare com'è: è già SQLite. | — | — |

Ha senso farlo: il caricamento veloce costa poco e si sente sui PC vecchi, dove oggi l'indice tiene la CPU piena per
diversi secondi proprio mentre il programma si avvia. Il passaggio a SQLite invece costa molto e non porta niente che
l'operatore veda.

## 5. Cosa è stato fatto (18/12, notte della 1.11.0)

Risposte di IC8TEM: lettura veloce «Sì, nella 1.11.0», indice unico «Sì, nella 1.11.0», indice binario «Solo se un
tester ha poca RAM» (scritto in COMMIT-MANCANTI), salvataggio di CALL3 «Ogni ora e alla chiusura». Il lavoro sta sopra
la voce 487, che aveva già spostato in sottofondo il database della fase tardiva e la scrittura di chiusura.

- **Lettura veloce di CALL3** (`Call3Index::load`):
  - legge il file a blocchi da 1 MB e guarda le righe sui byte, con le regole di prima; le righe con byte oltre 0x7F
    passano dalla via di prima;
  - `test_nbm_call3_lookup` (sameAsBefore) la confronta con la lettura di prima, voce per voce, su un CALL3 difficile
    (righe a cavallo del blocco da 1 MB e oltre 1 MB comprese), sul grande finto e su quello di serie;
  - risultato: indice identico; sul CALL3 di serie 0,87 s invece di 13,7 s, col PC carico per tre build.
- **Un solo indice per CALL3 e fase tardiva**:
  - il database della fase tardiva legge solo i due ALLCALL7; per CALL3 chiede a `G7Locator::call3Known`, che conosce
    anche i 56.737 nominativi senza locatore;
  - l'indice si costruisce in un thread e poi lo usa solo il thread della finestra: nessun dato condiviso;
  - se l'ultima lettura di CALL3 non è riuscita (antivirus), l'indice si rilegge in sottofondo, al massimo ogni 60 s;
  - risultato: circa 10 MB in meno.
- **Salvataggio di CALL3 ogni ora e alla chiusura**: i locatori imparati si scrivono in CALL3.TXT al più una volta
  l'ora invece che ogni 10 minuti; alla chiusura sempre (in sottofondo, voce 487). Valgono subito lo stesso; se il PC
  si spegne di colpo si perde al più un'ora di locatori imparati.
- **Segnale `indexBuilding`** per la riga «Preparo l'elenco dei nominativi…» che la 487 mette nella barra di stato.

## Come rifare le misure

```bash
/c/msys64/usr/bin/bash.exe -l -c "bash /c/Users/IC8TEM/Documents/NBMODES-build/turno-build.sh v486 bash <repo>/tools/bench486/compila.sh <cartella>"
# poi, con /c/msys64/ucrt64/bin nel PATH, su una COPIA di CALL3.TXT:
bench486 txt CALL3.TXT ; bench486 txtfast CALL3.TXT ; bench486 import CALL3.TXT call3.db
bench486 sql call3.db CALL3.TXT WAL NORMAL ; bench486 qtsql call3.db CALL3.TXT
bench486 binsave CALL3.TXT call3.idx ; bench486 binload call3.idx CALL3.TXT ; bench486 mmap call3.idx CALL3.TXT
bench486 flush copia.txt 50 ; bench486 rawread CALL3.TXT seq ; bench486 rawread call3.db random
```
