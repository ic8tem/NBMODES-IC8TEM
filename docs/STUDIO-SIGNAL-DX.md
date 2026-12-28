# Studio di Signal DX (K9CJS)

Richiesta di IC8TEM, 28/12/2026. Solo studio: codice di NBMODES non toccato, niente scaricato, compilato o avviato. Ho letto su
GitHub pagine, note di rilascio e una parte dei sorgenti della **3.4.6**, più i sorgenti di NBMODES per il confronto.

## In breve

- **Non è un nuovo decodificatore.** È una finestra Windows (C#, .NET 8) che a ogni periodo scrive un WAV e lancia `jtdxjt9` di
  JTDX Contest, già compilato. Per trasmettere usa `ft8code` di WSJT-X, per la radio `rigctld` di Hamlib.
- **Per la decodifica non c'è niente da prendere**: la sensibilità è quella di JTDX.
- **Non gira sui PC vecchi**: l'installatore chiede Windows 10 o più nuovo a 64 bit.
- **Lo spunto più utile è su Club Log**: oggi il sito documenta un'interfaccia nuova con token; NBMODES usa quella di prima.
- Manca un file di licenza: il suo codice non si può riusare. Qui ci sono solo idee.

## 1. Scheda

| Voce | Dato | Fonte |
|---|---|---|
| Autore | CJ Schmit, K9CJS (SchmitForge Digital) | [1] |
| Per chi | chi fa FT8 e FT4 in HF e vuole una finestra sola; in più WSPR-2 | [2] |
| Date | progetto nato il 14/11/2026; prima versione pubblicata 1.12.0 il 21/11; ultima 3.4.6 il 27/12 | [1] [3] |
| Frequenza | oltre 90 versioni in 37 giorni, anche più di dieci in un giorno | [3] |
| Sistemi | Windows 10/11 a 64 bit. C'è una versione Linux a parte (Ubuntu a 64 bit, «per collaudatori») | [2] [4] [5] |
| Sorgenti | pubblicati. Il ramo principale però è fermo alla 2.25.17: quelli attuali si leggono dall'etichetta `v3.4.6` | [1] |
| Licenza | **nessun file di licenza** nella cartella principale, campo vuoto anche nell'installatore | [1] [4] |
| Riscontri | nessuna segnalazione aperta o chiusa, nessuna stella | [1] |
| Programma collegato | Signal DX Logbook, un log separato | [6] |

**Codice altrui.** Lo dichiara l'autore nella finestra Informazioni e si vede nello script che prepara l'installatore [4]:

- copiati già compilati: `jtdxjt9` (JTDX Contest), `ft8code` e `wsprd` (WSJT-X), `rigctld` (Hamlib). Un avviso nomina GPL e LGPL
  e per i sorgenti rimanda ai progetti d'origine;
- adattati nel codice, come scrive lui: codifica FT4 da ft8_lib (YL3JG), messaggi WSPR da JTEncode e WsprSharp;
- inclusi: `CALL3.TXT` e `ALLCALL7.TXT`, gli stessi elenchi che usiamo noi.

Se tutto questo rispetti le licenze d'origine non lo giudico io.

## 2. Che cosa fa davvero

«Nei sorgenti» = letto nella 3.4.6. «Dichiarato» = scritto nella guida o nelle note, non controllato nel codice.

| Funzione | Che cosa fa | Stato |
|---|---|---|
| **Decodifica FT8/FT4** | un processo nuovo per ogni periodo. Profondità 3: primo passaggio, poi uno in sottofondo che può durare circa 25 s | nei sorgenti |
| **Sequenza automatica** | CQ, rapporto, R+rapporto, RR73, 73. Un `<...>` non risolto non vale come «per me» | nei sorgenti |
| **Fox e Hound** | FT8; Fox fino a 5 segnali a 60 Hz. SuperFox non c'è, lo scrive lui | coda del Fox nei sorgenti; il resto dichiarato |
| **Nominativi `<...>`** | propone fino a 3 nominativi sentiti entro 3 Hz; se è uno solo lo usa per rispondere | nei sorgenti |
| **Blocchi** | nominativi esatti o con asterisco (`K1*`, `*XYZ`); continenti interi | asterischi nei sorgenti; continenti dichiarati |
| **LoTW** | a ogni QSO firma con TQSL e invia, poi legge se LoTW ha accettato | nei sorgenti; avviso con «Rimanda» dichiarato |
| **Club Log** | interfaccia nuova con token | nei sorgenti |
| **Copia di sicurezza** | uno zip con impostazioni, log, ricercati e lavorati; si ripristina al riavvio | nei sorgenti |
| **Aggiornamenti** | scarica l'installatore e controlla lo SHA-256; se GitHub non lo fornisce, il controllo si salta | nei sorgenti |
| **Radio** | Hamlib, Ham Radio Deluxe, seriale Kenwood e Yaesu | file presenti, non letti a fondo |
| **Cascata, avvisi, tema chiaro, PSK Reporter, WSPRnet, QRZ, UDP** | come programmi simili | dichiarato |
| **Mappe e DX cluster** | nella guida non ci sono: per la mappa rimanda a GridTracker | non trovati |

La nota nel README secondo cui l'audio trasmesso «non è una codifica completa» sembra vecchia: il codice usa `ft8code`.

## 3. Confronto con NBMODES

| Funzione | NBMODES | Dove |
|---|---|---|
| Decodifica FT8/FT4 | c'è, con un motore che resta acceso fra i periodi (`DecoderProcessSupervisor.hpp`). Anche la fase tardiva c'è già (voce D9, idea di JTDX Contest), in un processo separato, e si salta da sola se il PC è in ritardo | `lib/ft8var`, `docs/REQUISITI-IC8TEM.md` |
| `<...>` non preso per «per me» | c'è | `DecodedMessageReaction.cpp` (`sameStation`) |
| Nominativi sulla cascata | c'è, spento di serie (voce 737) | `widgets/plotter.cpp`, `widgets/WaterfallCalls.hpp` |
| Filtro per continenti | c'è | `MessageFilterLogic.cpp` |
| Lista dei nominativi ignorati | c'è, esatti e con /P; **niente asterischi** (il filtro a parole chiave cerca già l'inizio) | `NbmCallLists.hpp`, `MessageFilterRules.cpp` |
| Stati USA dal locatore | c'è | `logbook/AD1CCty.cpp` |
| Avvisi brevi leggibili | c'è, con gli ultimi 20 | `widgets/NbmNotices.hpp` |
| Aggiornamento con SHA-256 | c'è | `widgets/NbmUpdater.cpp` |
| Esportare i QSO scelti | c'è, anche Cabrillo ed EDI | `widgets/NbmLogWindow.cpp` |
| QRZ e Club Log a ogni QSO, con coda | c'è. Club Log con `realtime.php` e `putlogs.php` | `widgets/NbmLogUpload.cpp` |
| LoTW | **solo a mano**, a gruppi, dalla finestra del log | `widgets/NbmLogBatchUpload.cpp` |
| Copia di sicurezza | **solo impostazioni**, degli ultimi 7 giorni, sullo stesso PC | `widgets/NbmIniBackup.hpp`, `widgets/NbmIniCopiesDialog.cpp` |
| Suggerire chi è `<...>` | **non trovato**; si possono solo nascondere quelle righe | `DecodeOutputPlan.cpp` (`hideHashCall`) |
| Cluster | c'è, lui no | `widgets/NbmCluster.cpp` |

## 4. Le idee, in ordine

Sono proposte: decide IC8TEM. Tutte si scriverebbero da zero. I costi sono stime a parole, non misure.

> **28/12, dopo lo studio.** IC8TEM: «crea commit e compila». Le cinque idee sono le voci 796-800. Per Club Log:
> `realtime.php` e `putlogs.php` rispondono ancora (403 a una richiesta senza dati), ma le pagine «legacy» dicono che restano
> solo per i programmi vecchi; nessuna data di chiusura. Perciò la strada vecchia resta e il token si aggiunge.

### 1. Club Log: verificare l'interfaccia nuova

- **Ipotesi.** Club Log oggi documenta l'invio con un token personale, singolo o fino a 100 QSO per volta [7] [8]. K9CJS scrive
  che il vecchio invio con e-mail e password «non corrisponde più» a Club Log [3]. Se quello vecchio venisse spento, i nostri
  invii si fermerebbero. Primo passo: chiedere a Club Log o provare. Solo dopo, aggiungere il token.
- **Costo su PC vecchi.** RAM e CPU: quasi niente, cambia solo la richiesta in rete.
- **Punti deboli.** (1) Non ho trovato una data di chiusura del vecchio sistema. (2) Ogni utente dovrebbe creare un token, e quelli
  non usati vengono cancellati dopo sei mesi [9].
- **Obiezione più forte.** Se oggi l'invio funziona, si aggiunge una seconda strada da mantenere per un guasto che forse non arriva.

### 2. LoTW automatico, con avviso se non va

- **Ipotesi.** Chi usa LoTW si dimentica l'invio a mano. Si può usare la coda che abbiamo già per QRZ e Club Log e avviare TQSL
  ogni tanto o alla chiusura, non a ogni QSO, dicendo chiaramente se LoTW ha rifiutato.
- **Costo.** RAM nulla a riposo; un processo TQSL per pochi secondi, da tenere lontano dalla decodifica.
- **Punti deboli.** (1) Se il certificato ha una password, TQSL potrebbe chiederla o fallire. (2) Un QSO sbagliato parte prima che
  l'operatore lo corregga.
- **Obiezione più forte.** Per LoTW fu deciso il 2/12 che «resta com'era» (nota in `widgets/NbmLogUpload.hpp`), e l'invio a gruppi
  c'è già: può bastare un promemoria.

### 3. Copia completa in un file, per cambiare PC

- **Ipotesi.** Chi cambia o reinstalla un PC vecchio vuole un solo file con impostazioni, log e liste. Oggi copiamo solo il `.ini`,
  e resta sullo stesso disco. Il ripristino avverrebbe al riavvio, prima di aprire i file.
- **Costo.** Solo quando si usa: qualche secondo di CPU e disco. Con log grandi va scritto a pezzi, non tutto in RAM.
- **Punti deboli.** (1) Lo zip conterrebbe dati personali. (2) Porte e schede audio cambiano da un PC all'altro: il ripristino
  può lasciare radio e audio da rifare.
- **Obiezione più forte.** Un ripristino sbagliato può coprire un log più nuovo: si crea un rischio di perdita dove oggi non c'è.
  Servirebbe sempre una copia del log presente prima di toccarlo.

### 4. Suggerire chi c'è dietro `<...>`

- **Ipotesi.** Una stazione resta spesso sulla stessa frequenza. Se lì, poco prima, c'era un nominativo leggibile, si può mostrare
  come suggerimento, con un «?».
- **Costo.** Minimo: un confronto con le righe recenti già in memoria.
- **Punti deboli.** (1) Nei pile-up più stazioni stanno entro 3 Hz. (2) Chi si sposta di frequenza sfugge.
- **Obiezione più forte.** Può portare a chiamare o registrare il nominativo sbagliato. Il messaggio contiene un codice del
  nominativo: confrontare quello sarebbe più sicuro della frequenza. Mai usarlo da solo per trasmettere, come invece fa lui.

### 5. Asterischi nella lista degli ignorati

- **Ipotesi.** `K1*` o `*XYZ` evitano di scrivere molti nominativi uno per uno.
- **Costo.** Trascurabile se le voci si preparano una volta sola; da non rifare a ogni riga.
- **Punti deboli.** (1) Il filtro a parole chiave copre già i prefissi. (2) Un asterisco messo male nasconde stazioni utili.
- **Obiezione più forte.** Nessun utente l'ha chiesto, per quanto risulta qui: è la meno utile delle cinque.

**Lasciati fuori:** rilanciare il decodificatore principale a ogni periodo (su 2 core sarebbe un passo indietro); passaggio
in sottofondo da circa 25 s, più lungo del periodo FT8 (la nostra fase tardiva fa già quel lavoro, con un limite); Fox e tema
chiaro, perché non portano un'idea nuova; pulsante «Salva» colorato.

## 5. DOVE POTREI SBAGLIARE

- **Sorgenti letti solo in parte.** Il file più grande, `MainViewModel.cs` (224 kB), che lega tutto, non l'ho letto. Lì potrebbero
  esserci automatismi o difetti che qui non cito. Le prove automatiche ci sono, ma non le ho lette né eseguite.
- **Programma mai avviato.** RAM, CPU, stabilità e resa in aria non sono misurate. Non ho aperto l'installatore: che cosa contiene
  lo dico dallo script, non dal file pubblicato.
- **Passaggio in sottofondo.** Il servizio rifiuta un periodo nuovo se è ancora occupato. Se il chiamante non ferma prima il
  passaggio lungo, potrebbe saltare periodi: è un dubbio, non un difetto provato.
- **Club Log.** Le vecchie pagine d'aiuto compaiono ancora nei motori di ricerca, con `realtime.php` descritto come attivo, ma quella
  sull'invio singolo oggi risponde «non trovata». Non ho provato nessun invio.
- **«Non trovato» in NBMODES** vuol dire che la ricerca nel testo del codice non l'ha dato: potrebbe esserci con un altro nome.
- **Licenza.** Ho guardato la cartella principale e l'installatore: una licenza scritta altrove potrebbe essermi sfuggita.
- **Programma giovane.** Con questo ritmo, tra una settimana la scheda può essere vecchia.
- **Ordine delle idee.** Ho messo prima ciò che può rompersi da solo. Se conta di più la comodità, la prima è la 3.

## Fonti

Consultate il 28/12/2026.

1. Repository, etichetta `v3.4.6`: <https://github.com/cjk9cjs-cyber/signal-dx/tree/v3.4.6>. Letti fra gli altri `AppInfo.cs`,
   `JtdxDecoderService.cs`, `AutoSequencer.cs`, `HashedCallHint.cs`, `DxFoxQueue.cs`, `Ft8CodeEncoder.cs`, `LotwClient.cs`,
   `ClubLogClient.cs`, `CallBlockList.cs`, `SettingsBackupService.cs`, `UpdateCheckService.cs`.
2. `README.md` e `docs/HOWTO.md` della stessa versione.
3. Versioni e note: <https://github.com/cjk9cjs-cyber/signal-dx/releases>
4. `installer/SignalDx.iss` e `scripts/stage-bundled-tools.ps1` della stessa versione.
5. Versione Linux: <https://github.com/cjk9cjs-cyber/signal-dx-linux>
6. Log: <https://github.com/cjk9cjs-cyber/signal-dx-logger>
7. Club Log, invio di un QSO: <https://clublog.org/support/knowledgebase/rest-api/uploads-and-adif/how-to-upload-qsos-in-real-time/>
8. Club Log, invio a gruppi: <https://clublog.org/support/knowledgebase/rest-api/uploads-and-adif/how-to-upload-batches-of-qsos-directly-into-club-log/>
9. Club Log, token: <https://clublog.org/support/knowledgebase/rest-api/access-and-limits/api-keys/>
