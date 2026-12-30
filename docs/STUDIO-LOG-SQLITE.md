# Studio: mettere a log direttamente nel SQLite di Log4OM, CQRLOG e QLog

30/12/2026. Studio, più la correzione dell'importatore (capitolo 6). Compilate solo le prove dell'importatore; niente pubblicato.

## In breve

- **Si può fare con tutti e tre.** Un INSERT da Qt 5.15 (driver QSQLITE, già nel pacchetto) è riuscito sugli schemi veri.
- **Ma la via diretta va usata come riserva, a programma di log chiuso.** Con il log aperto conviene la UDP: il programma
  completa i campi, controlla i doppioni, aggiorna la finestra e carica sui servizi. L'INSERT salta tutto questo.
- **Ordine consigliato: QLog, poi CQRLOG 4, poi Log4OM.** I primi due sono open source e lo schema ha un numero di versione
  affidabile. Log4OM è chiuso: lo schema è ricavato da file altrui e può cambiare senza preavviso.
- **CQRLOG: SQLite esiste solo dalla 4.0** (sorgente del 27/12/2026). Fino alla 3.x il log è MySQL/MariaDB.
- **Trovati due errori nell'importatore che abbiamo già** (`widgets/NbmImport.cpp`), già corretti nel sorgente: vedi capitolo 6.

## 1. I repository

| Repository | Che cosa fa | Utile per noi |
|---|---|---|
| subtlecaffeine/log4om-webstatus | Python, legge la UDP di Log4OM (2242) e interroga il controllo remoto (2241, XML `RemoteControlRequest`, `Alive`) | **Sapere se Log4OM è aperto** prima di scrivere |
| NukeDev/Log4OM-Utils | C#, copia backup e configurazione fra PC | Processo `L4ONG.exe`; percorso del database nel JSON: `UserConfigs[0].DbConfiguration.Path` |
| DF3MT/Log4OM2-API e Log4OM2-Android | Kotlin, **scrivono** nella tabella `log`, ma su MySQL | Elenco colonne e valori dell'INSERT. `qsoid` = millisecondi, diverso dal formato di Log4OM: non copiarlo |
| tarantir/log4om-adif-extracts | Viste MySQL verso ADIF | Conferma: `freq` in kHz, JSON di `qsoconfirmations` e `contactreferences` |
| StefanoComelli/Call2Log4OM | AutoHotkey, scrive il nominativo nella casella di Log4OM | Niente per il log: dipende dai controlli della finestra |
| in3ijb-crypto/MixW4_ADIFF_Bridge | Da SQLite di MixW4 a un `.adi` letto dall'**ADIF Monitor** di Log4OM | Via ufficiale senza UDP. Il codice non è pubblicato, c'è solo lo zip |
| *scelti da me:* SP5GW/Log4OM_Analysis | Analisi di un log Log4OM, con DDL completo e un database vero (8610 QSO) | **La fonte migliore per lo schema SQLite** |
| kainomatic/qsl73 | Python, **scrive** nel SQLite di Log4OM (solo conferme QSL) | Modello di prudenza: copia prima, controllo dello schema, avviso se Log4OM è aperto |
| ok2cqr/cqrlog, foldynl/QLog | Sorgenti dei due programmi | Schemi, trigger, regole di salvataggio |

Licenze: NBMODES e QLog sono GPL-3. In SP5GW e DF3MT non ho trovato un file di licenza: si usano i fatti (nomi di colonne,
formati), **non si copia il codice**.

## 2. Che cosa vuole ogni database

| | Log4OM 2 | CQRLOG 4 | QLog |
|---|---|---|---|
| File | Scelto dall'utente (vedi JSON sopra) | `<config cqrlog>/logs/*.cqrlog`; quello aperto è in `cqrlog_login.cfg`, `[Login] SqliteFile` | `hamradio/QLog/qlog.db` in AppLocalData |
| Tabella | `Log` (circa 100 colonne) | `cqrlog_main` | `contacts` (181 colonne) |
| Versione da controllare | `Informations.DBVersion` (visto: 2) | `db_version.nr` = 21 | `schema_versions` = 45 |
| Journal | delete nel file esaminato | WAL | WAL |
| Data e ora | `2026-12-30 12:00:15Z` | `qsodate` `2026-12-30`, `time_on` `12:00`, **senza secondi** | `2026-12-30T12:00:15.000Z` |
| Frequenza | **kHz** (14074) | MHz (14.074) | MHz (14.074) |
| Banda | `20m` | **`20M`** | `20m` |
| FT4 | `FT4` | `FT4` | **`MFSK` + submode `FT4`** (idem Q65, FST4) |
| Chiave | `qsoid`: 17 cifre, `aaaaMMggHHmmsszzz`, unico | automatica | automatica |
| Doppioni | **Bloccati dal database** (data, call, banda, modo) | Non bloccati | Non bloccati |
| Trigger | Nessuno | Code per i log in rete, se attive | `base_callsign`, **richiede REGEXP** |

## 3. Le prove

Copia del database pubblico di SP5GW per Log4OM. Per QLog le 45 migrazioni SQL con i trigger di inserimento. Per CQRLOG
le tabelle interessate, la vista e i trigger presi dal sorgente. Nominativi finti.

| Prova | Risultato |
|---|---|
| INSERT nei tre | Riuscito; Log4OM `integrity_check` = ok |
| QLog con connessione normale | **Fallisce**: `no such function: REGEXP`. Con `QSQLITE_ENABLE_REGEXP` funziona |
| Stesso QSO due volte | Log4OM lo rifiuta; **CQRLOG e QLog lo tengono doppio** |
| Stesso QSO, un secondo di differenza | Anche Log4OM lo tiene doppio |
| CQRLOG con numero DXCC (`adif`) non presente in `dxcc_id` | **Il QSO è nel file ma non si vede**: la vista fa un JOIN |
| Altro programma che scrive per 1 s (attesa massima 2 s) | Riuscito dopo 1 s in tutti e tre |
| Altro programma che scrive per 4 s | `database is locked` in tutti e tre |
| Altro programma che tiene aperta una lettura per 4 s | QLog e CQRLOG riescono subito; **Log4OM bloccato** |

**Non provato:** nessuno dei tre programmi è stato aperto. Non so quanto Log4OM tenga bloccato il file, né se mostri bene
un QSO inserito da fuori. In QLog e CQRLOG non ho trovato nei sorgenti nulla che sorvegli gli inserimenti esterni: il QSO
dovrebbe comparire solo a una rilettura o alla riapertura. Il manuale di Log4OM non era raggiungibile da qui.

## 4. Che cosa si perde con l'INSERT diretto

- **QLog**: `saveExternalContact` calcola DXCC, zone, prefisso, distanza, profilo di stazione, dati del callbook e
  controlla i doppioni; poi avvisa mappa, bandmap e Club Log immediato. Tutto da rifare noi, o da perdere.
- **CQRLOG**: `idcall`, zone, continente, DXCC, club e profilo li calcola il programma. Se i log in rete sono attivi, il
  trigger mette in coda anche il nostro QSO: **può partire due volte** se NBMODES lo carica già.
- **Log4OM**: i diplomi sono nel JSON `contactreferences` (DXCC, WAZ, WPX, VUCC…). Con il campo vuoto il QSO potrebbe non
  contare finché Log4OM non lo ricalcola: da provare. Le conferme vogliono sette voci (`EQSL`, `LOTW`, `QSL`, `QRZCOM`,
  `HAMQTH`, `HRDLOG`, `CLUBLOG`).

## 5. Proposta

### Tre vie, scelte per ogni programma

1. **UDP** (programma aperto). C'è già: server principale 2237 e «Uscita ADIF (UDP)», di solito 2333. Log4OM: connessione
   in ingresso `ADIF_MESSAGE`. CQRLOG: remoto ADIF sulla 2333. QLog: ricevitore WSJT-X. Una sola via per programma,
   altrimenti arrivano doppioni.
2. **File ADIF sorvegliato** (Log4OM). La voce 805 aggiunge già i QSO in fondo a un ADIF altrui, con coda e copia: basta
   permettere un file dedicato all'ADIF Monitor. **Per Log4OM è la via più sicura.**
3. **SQLite diretto** (programma chiuso). Nuovo, spento di serie. Serve a chi opera senza il log aperto.

### Come farla

- Un file nuovo, `logbook/NbmExternalDb.cpp`, con una coda su disco come la voce 805 e il lavoro in un thread a parte. Il
  punto di aggancio è `mainwindow.cpp`, accanto a `nbmOtherAdifQso`, dopo il log di NBMODES.
- Ogni scrittura, in quest'ordine:
  1. programma chiuso? Se è aperto il QSO resta in coda;
  2. versione dello schema conosciuta e colonne presenti? Altrimenti non si scrive e si avvisa;
  3. una copia al giorno, con `VACUUM INTO` (copiare il solo file perde i dati nel WAL);
  4. connessione con `QSQLITE_BUSY_TIMEOUT=2000` e, per QLog, `QSQLITE_ENABLE_REGEXP`;
  5. `BEGIN IMMEDIATE`, ricerca del doppione (call, banda, modo, ±2 minuti), INSERT con parametri, COMMIT;
  6. se il file è bloccato, resta in coda e si riprova.
- Mai cambiare `journal_mode`, mai UPDATE o DELETE, mai creare tabelle, mai file su dischi di rete.
- `NbmDxccAdif.hpp` dà già il numero DXCC per CQRLOG, Log4OM e QLog.

### Passi e collaudo

| Passo | Contenuto | Prima di darlo ai tester |
|---|---|---|
| 0 | Correzione dell'importatore (capitolo 6) | Prove automatiche con un database per tipo |
| 1 | ADIF dedicato per l'ADIF Monitor di Log4OM | Un QSO vero in Log4OM |
| 2 | SQLite per QLog | Aprire QLog dopo: QSO visibile, statistiche, modifica |
| 3 | SQLite per CQRLOG 4 | Come sopra, con log in rete accesi e spenti |
| 4 | SQLite per Log4OM | Solo se il passo 1 non basta. Confronto fra un QSO scritto da Log4OM e uno nostro |

## 6. Errori trovati nell'importatore (fino alla 1.17.0)

Visti leggendo `readQsoTable` in `widgets/NbmImport.cpp` e rifacendo gli stessi calcoli con Qt 5.15, non lanciando NBMODES.

1. **Log4OM, frequenza sbagliata.** Il codice divide per un milione solo sopra 100000, ma Log4OM salva in kHz. 14074 kHz
   diventa `FREQ` 14074 MHz invece di 14.074; 144174 kHz diventa 0.144174. La banda resta giusta, quindi il controllo dei
   già lavorati non ne risente; un ADIF riesportato da lì sì. Rimedio: per Log4OM dividere sempre per 1000.
2. **CQRLOG, giorno e ora sbagliati.** `time_on` è `12:34`: con i due punti l'ora non si leggeva. In più la data senza ora
   era presa come mezzanotte locale: in Italia ogni QSO finiva alle 23:00 (d'estate 22:00) del giorno prima. Con il
   computer in UTC finiva alle 00:00.

**Corretti il 30/12** nel ramo `claude/importatore-log4om-cqrlog` (`widgets/NbmImport.cpp`, due prove nuove in
`test_nbm_import.cpp`). Le prove dell'importatore passano con i fusi UTC, Roma e New York; il programma intero non è ancora
compilato.

Chi reimporta da CQRLOG con la versione corretta trova i QSO doppi: quelli vecchi hanno un'altra data e ora e non sono
riconosciuti. Prima vanno tolti. Da Log4OM i vecchi sono riconosciuti, ma la frequenza resta sbagliata.

Inoltre l'importatore legge CQRLOG solo da MySQL: per i file `.cqrlog` della 4.0 resta la voce SQLite generica.

**Aggiunta del 30/12 (voce 846, revisione):** fino alla 1.17.0 nessuna delle due vie funzionava con un CQRLOG vero. Dal file
`.cqrlog` si leggeva la tabella `qslmgr` invece dei QSO; da MySQL la richiesta dava errore per le virgolette. Corrette tutte e due.

Chi ha già importato da questi due programmi ha i valori sbagliati nel log di NBMODES: serve decidere se offrire una
correzione.

## 7. Da decidere

1. Quando compilare il programma intero e provare l'importatore corretto (passo 0)?
2. Partire dall'ADIF Monitor per Log4OM e dal SQLite per QLog, come proposto?
3. Scrivere solo a programma chiuso, come proposto, o anche aperto?

Gli script delle prove del capitolo 3 non sono nel repository.
