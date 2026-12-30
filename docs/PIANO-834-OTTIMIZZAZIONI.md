# Voce 834: rilettura del codice riga per riga e ottimizzazioni

IC8TEM, 29/12/2026: «DOPO LA 833 serve una ottimizzazione del codice: potresti leggerlo riga per riga e valutare se si possano fare
ottimizzazioni, al costo di fare prove in locale. poi dopo questo provare le ottimizzazioni CPU GPU RAM».

**Quando.** Dopo l'unione della 833 e delle altre voci già aperte per la 1.18: altrimenti si rilegge codice che sta cambiando.

IC8TEM, 29/12 sera: «quando hai finito questi test, fai un altro giro di ottimizzazione delle linee di codice, ottimizzazione cpu gpu ram».
«Questi test» sono i 1023 periodi FT8 con Decodium e WSJT-X 3.2.1 (voce 795, notte fra il 29 e il 30/12): la 834 parte da sola la
mattina del 30/12, appena finiti, dai file che le voci ancora aperte (819, 828, 837-839) non toccano; gli altri dopo la loro unione.

Primo lavoro, già trovato dallo studio 836: liberare il motore MSHV della fase tardiva quando si lascia FT8/FT4 o si spegne la fase
tardiva (`widgets/mainwindow_late.cpp`, `m_nbmLateMshv`).

## 1. Prima: la misura di partenza
Copia dell'eseguibile della 1.18 senza ottimizzazioni. Stesse registrazioni, stesse viste, PC libero, almeno tre giri: CPU per
periodo (FT8 affollato, FT4, Q65, MSK144), CPU a riposo e in ricezione, RAM in uso e impegnata dopo avvio e dopo un'ora, GPU, tempo
di avvio, risveglio dei timer. Anche con due soli core assegnati, per avvicinarsi ai PC vecchi.

## 2. La lettura
Circa 144.000 righe nostre, più i decoder FT8 e FT4 che usiamo (circa 21.000 in `lib/ft8var` e `lib/ft8`). Un blocco alla volta, segnando
in un elenco i file letti, così si vede che cosa manca. Prima le parti che girano sempre:
1. decoder e percorso delle righe decodificate;
2. audio, SDR, banda larga;
3. cascata, mappe, tabelle, ridisegni;
4. timer, rete, registri, file scritti spesso;
5. finestre aperte di rado, impostazioni.

Non si leggono librerie di terzi e prove. Prima di proporre, guardare `OTTIMIZZAZIONI.md` e gli studi 462, 481, 487, 490 e 542: le strade
già provate e scartate non si rifanno.

## 3. Regole
- Ogni proposta ha file e riga, il guadagno atteso e il rischio. Si fa solo se la misura lo conferma; se no si toglie.
- Nessuna decodifica persa: le righe prima e dopo devono essere le stesse sulle registrazioni di prova, e i test fissi verdi.
- Una modifica per commit, così si può togliere da sola. Niente riscritture per gusto.
- Contano il PC con Windows 7, 4 GB e 2 core, non il PC di sviluppo. Niente MSHV spento, niente funzioni ridotte.

## 4. Dopo: CPU, GPU e RAM
Stessa misura del punto 1 sull'eseguibile ottimizzato. Tabella prima e dopo in `OTTIMIZZAZIONI.md` e nella pagina del sito, compreso
quello che non è migliorato.

## 5. Fatto
- **30/12, RAM:** il decoder di MSHV della fase tardiva si libera dopo 5 minuti senza
  periodi FT8/FT4 tardivi e si ricrea da solo (`nbmLateKeepMshv`, `nbmLateFreeMshv`). In FT8/FT4 non cambia niente.
  Misura: da 243 a 190 MB impegnati, **53 MB in meno**; i 122 MB della voce 836 contavano tutta la fase tardiva. Ricreato, trova le
  stesse 12 righe sulla registrazione di prova.
- **30/12, timer:** Wait and Pounce cerca il suo menu una volta e non ogni 400 ms; `txboth` si cerca sul disco una volta e non 10 volte
  al secondo con Abilita TX acceso; il fumetto di «CQ» si scrive solo se cambia; una regex di ALL.TXT non si ricompila a ogni riga.
- **30/12, CALL3.TXT:** il salvataggio di ogni ora copia i tratti che non cambiano. Misurato su una copia del CALL3.TXT di serie (1,32 milioni di
  righe), PC di sviluppo: **da 3,5-3,9 s a 0,28 s**; una sola copia del file in memoria invece di due (circa 22 MB in meno durante il salvataggio, calcolati). File
  uguale byte per byte in 3 giri di fila e su 72 file sporcati apposta. L'indice ha un margine di 128 kB: le voci nuove non ne fanno
  più copiare 20 MB nel thread della finestra.
- **30/12, PSK Reporter:** l'elenco dei nominativi si pulisce una volta al minuto e non a ogni spot; gli spot mandati sono gli stessi.
- **30/12, striscia «chi mi chiama»:** si rifà una volta per riga scritta e non fino a tre (`callsMeStripStaysVisible`).
- **30/12, scheda comandi:** le misure delle 15 forme si ricordano per modo, vista, carattere e contenuto (`nbmCardContents`): prima si
  rifacevano a ogni inizio e fine TX. 405 misure nelle prove: in media 93 ms, al massimo 308, sul PC di sviluppo sotto carico.
  Fumetti senza conversione HTML ripetuta ogni 500 ms; niente controllo della disposizione a finestra ridotta a icona. 155 prove su 155.
- **30/12, confronto con la 1.17.0** (due processori per la finestra, tre giri alternati): avvio 3,8-4,1 s di CPU contro 3,8; impegnata 122,3-122,6
  MB contro 122,5-123,8; a riposo nessuna differenza (offscreen, senza audio). Decoder FT8 su 70 periodi, due giri: 86,2 s di CPU contro 85,8;
  2013 righe contro 2003, nessuna persa. Non misurati: scheda video, un'ora di ascolto, FT4, Q65, MSK144, PC vecchi.

## 6. Trovato dalla lettura del 30/12, da fare
- Evidenza dei nominativi: risale il periodo riga per riga a ogni nominativo.
- Indice di CALL3.TXT da 16 a 12 byte a voce: circa 5 MB fissi in meno.
- Scala della cascata ridisegnata a ogni riga in JT4 e Q65-D/E.
- Voci del log più piccole: 2-3 MB, solo con log da 50.000 QSO.
