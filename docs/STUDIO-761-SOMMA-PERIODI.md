# Somma di due o tre periodi in FT8 (voce 761, 24/12/2026)

Richiesta di IC8TEM: «si», e «il tutto chiaramente in termini di somme, non di perdita di segnali». È una prova con un decoder a
parte: **il programma non è cambiato**.

## In breve

- **Raccomandazione sospesa**: CPU e RAM **non sono misurate**. IC8TEM, 24/12: «nessuna prova ulteriore». La 761 non entra nella 1.14.
- Per righe in più e false il risultato è buono, ma solo con il controllo sul finale descritto sotto.
- Sulle registrazioni vere (602 periodi, 18.251 righe oggi) dà **175 righe in più (+1,0%)** sommando solo candidati col CRC
  sbagliato, come chiede la voce. Diventano **540 (+3,0%)** se si sommano anche quelli già letti 30 o 60 s prima.
- Sono righe in più **oltre** a decoder principale, fase tardiva (n13 e MSHV) e Bessel. Nessuna riga di oggi si perde.
- False certe con le regole finali: **zero**, in tutte le prove.
- Senza il controllo sul finale, invece, le false ci sono: vedi «Il caso pericoloso».

## Come funziona la prova

1. Il decoder di prova è quello di oggi più una scrittura su file: i simboli di ogni candidato che passa il sincronismo.
2. Un secondo programma cerca i candidati di adesso non decodificati e li accoppia con quelli di 30 e 60 s prima, entro 4 Hz e 0,15 s.
3. Per ogni ipotesi di simbolo (blocchi da 1, 2 e 3) somma i logaritmi delle probabilità della Bessel, log I0(2A|S|/N0), con segnale
   e rumore stimati periodo per periodo. Poi usa la correzione d'errore, il CRC e il limite `nhard+dmin<60` di oggi.
4. Aiuto AP: solo CQ (a1). Gli altri aiuti AP non sono stati provati.
5. «Messaggio identico» si controlla dopo, in **ogni** periodo sommato: quanto i toni ricevuti somigliano al messaggio trovato.
   - su tutti i 58 simboli: almeno **8**;
   - sui soli 39 simboli dopo i due nominativi (finale, CRC, parità): almeno **5**.

La soglia 8 è stata scelta su `vere` e `n5j`, prima di guardare gli altri gruppi. La soglia 5 è stata scelta sulla prima simulazione
«stessi nominativi» e fissata prima di vedere la seconda.

## Righe in più

Righe diverse da tutte quelle lette nello stesso periodo da principale, tardiva o Bessel.
«Solo CRC sbagliato» è la richiesta della voce; «anche già letti» tiene pure i candidati decodificati nei periodi prima.

| Registrazioni vere | Periodi | Righe oggi | Solo CRC sbagliato | Anche già letti |
|---|---|---|---|---|
| Operatore, 20-23/12 | 489 | 15.060 | 157 | 488 |
| GitHub, 40 m | 67 | 2.302 | 13 | 37 |
| `vere` (banco 750) | 27 | 689 | 5 | 14 |
| N5J, pileup | 19 | 200 | 0 | 1 |
| **Totale** | **602** | **18.251** | **175 (+1,0%)** | **540 (+3,0%)** |

- Delle 540, 520 hanno la stessa stazione sulla stessa frequenza entro 10 minuti; 20 non hanno conferma.
- Nessuna riga nuova di operatore, GitHub e `vere` è smentita da un messaggio diverso della stessa stazione nello stesso periodo.
- I tre periodi insieme servono poco: 8 righe su 540. Bastano quasi sempre due.
- Nelle registrazioni vere la prova diretta che una riga sia giusta non c'è: per quella valgono i due gruppi qui sotto.

| Con la verità nota | Periodi | Righe oggi | Solo CRC sbagliato | Anche già letti | False |
|---|---|---|---|---|---|
| Simulate, segnale fermo | 89 | 588 | 210 | 244 | 0 |
| Simulate, evanescenza | 89 | 682 | 144 | 202 | 0 |
| Simulate, scarto ±4 Hz e ±0,2 s | 44 | 238 | 51 | 65 | 0 |
| `vere` con rumore aggiunto | 27 | 411 | 4 | 11 | 0 |
| Operatore con rumore aggiunto | 78 | 1.609 | 42 | 125 | 0 certe, 5 da spiegare |

Nelle simulazioni ogni stazione ripete sempre lo stesso messaggio ed è debole: è il caso migliore, non la banda vera.

Le 5 «da spiegare» non sono lette da nessun decoder nel file senza rumore aggiunto. Nessuna è una falsa certa:

- `BG0JU MW0DNF -12` e `CQ PD0RKO JO21`: la somma, con le stesse regole, le trova anche nel file pulito;
- `YU2KOK PA3BGQ JO22`: la stazione manda lo stesso messaggio 30 s prima e 30 s dopo;
- `IT9JNN DL5SUA JO53`: nel file pulito il finale corrisponde bene (18,6), ma il totale no;
- `CQ OK1ZJK JN79`: nel file pulito è appena sotto la soglia del finale (4,5 contro 5). È la più dubbia.

## False

| Prova | Periodi | Accoppiamenti | False |
|---|---|---|---|
| Solo rumore | 198 | 40 circa | 0 |
| Solo rumore, tolleranze larghe (25 Hz, 0,6 s) | 198 | 830 circa | 0 |
| Registrazioni al contrario, tolleranze larghe | 27 | 3.500 circa | 0 |
| Operatore, turno opposto | 445 | 3.200 circa | 0 |
| Operatore, turno opposto, tolleranze larghe | 445 | 60.600 circa | 0 |
| Simulate, stesso posto, messaggi del tutto diversi | 89 | 580 circa | 0 |
| **Simulate, stessi nominativi e finale cambiato (1ª)** | 119 | 770 circa | **0** (5 senza il controllo sul finale) |
| **Simulate, stessi nominativi e finale cambiato (2ª, di verifica)** | 179 | 1.650 circa | **0** (5 senza il controllo sul finale) |

Una prova con periodi presi 15 e 17 file prima dava 24 righe: cadevano tutte nello stesso turno della stazione, 240-390 s prima, quindi
erano ripetizioni vere e quella prova non vale per le false.

### Il caso pericoloso

Una stazione manda `BG5VMD K9WNG -01` e 30 s dopo `BG5VMD K9WNG RRR`, più debole. Molti simboli coincidono, e la somma può ridare il
messaggio **vecchio**. È una falsa insidiosa, perché i nominativi sono giusti. Succede quasi solo sommando candidati già letti (9 casi su
10). Il controllo sul finale le toglie tutte, ma costa circa un quarto delle righe in più: sull'operatore si passa da 665 a 488,
oppure da 219 a 157. **Va tenuto.**

Zero false su 298 periodi simulati di questo tipo vuol dire, con buona sicurezza, meno di una ogni 100 periodi così; non vuol dire mai.

## CPU e RAM

**Non misurate.** La misura su 2 core era pronta (`misura.ps1`) ma aspettava il PC libero, ed è stata fermata prima di partire.
Senza questi numeri non si può dire se la somma va bene su un PC con 2 core e 4 GB: per questo la raccomandazione resta sospesa.

## Se un giorno si fa

- Prima di tutto misurare CPU e RAM: decoder con e senza candidati tenuti da parte, e la somma.
- Funzione a parte, che lavora solo dopo il decoder principale e **aggiunge** righe; con un interruttore.
- Partire da due periodi, soglie 8 e 5, candidati già letti compresi: è lì la maggior parte del guadagno.
- Righe AP attraverso il filtro a priori come le altre, e un segno proprio per riconoscerle.
- Cancellare i candidati tenuti da parte quando cambiano banda, frequenza o modo.
- Da rifare allora: prova in aria e misura dentro il programma vero, su un PC a 2 core.

## Limiti

- La prova legge i candidati da file e non gira nel programma. Che le righe del decoder di prova siano uguali a quelle di oggi è
  controllato solo su 6 periodi.
- Le registrazioni dell'operatore sono di quattro giorni e di una sola stazione.
- Nel repository c'è solo questo studio.
- Il codice della prova è scritto da zero; la correzione d'errore è quella già in NBMODES.

## Dove sono i dati

Tutto resta sul PC, in `C:/Users/IC8TEM/Documents/NBMODES-build/bench-v761`:

- `prova/`: sorgenti e programmi (`somma.f90`, `nbm_somma.f90`, `innesto.js`, `collega.sh`);
- `wav/`: registrazioni copiate e simulate; `dump/`: candidati salvati; `ris/`: righe lette e risultati delle somme;
- `verita.json` e `sha.txt`: messaggi simulati e impronte dei file;
- `gira.js`, `somma.js`, `conta.js`: decodifica, somma e conto; `conta3.log`: conti finali, dove valgono le righe «resto 5».

Per rifare un conto: `RESTO=5 node conta.js op ok 4_0.15_7_3_1_1 8` (il quinto numero a 0 = solo CRC sbagliato).
