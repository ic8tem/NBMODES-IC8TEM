# NBMODES-IC8TEM – criticità incontrate e lezioni (1.3 → 1.10.0 e rel1100, dicembre 2026)

Promemoria per il futuro (IC8TEM, 7/12: «se hai memoria delle criticità intervenute in questi giorni, inserisci un
file md di commento»). Per ogni voce: che cosa è successo, la causa, come si è risolto, cosa fare la prossima volta.

Aggiornato il 17/12 (IC8TEM: «dal github hai un MD di criticità, rileggilo, aggiornalo: proponimi delle migliorie,
almeno 4»). La copia su GitHub (`collaudo`, 1.10.0) e quella di rel1100 erano uguali. Le sezioni 1-7 sono quelle del
7-11/12 e restano com'erano, con qualche nota di aggiornamento. Le sezioni 8-11 coprono il periodo dal 13/12 al
17/12. La sezione 12 riassume lo stato di ogni criticità. La sezione 13 contiene le proposte per IC8TEM.

## 1. Compilazione e CI (GitHub Actions)

**Il collaudo non partiva più, senza errori visibili (7/12).**
- Causa: le note di rilascio stanno dentro lo script `run:` della bozza. Uno script che contiene espressioni `${{ … }}`
  è valutato come espressione, e GitHub ha un limite di circa 21 000 caratteri. Superato il limite, GitHub scarta
  tutto il file: ogni push dava una «run» fallita con 0 job, attribuita al ramo sbagliato.
- Soluzione (f553ecf): nello script niente `${{ }}`; si usano le variabili d'ambiente `$GITHUB_REPOSITORY` e
  `$GITHUB_SHA`.
- Per il futuro: una run con 0 job e «failure» vuol dire file del workflow non valido. Controllare la lunghezza
  degli script e la presenza di `${{` prima di allungare le note.

**Test «Failed» senza spiegazione nella CI Windows.**
- Causa: su Windows ctest non mostra l'uscita standard di QtTest.
- Soluzione: `main` propria nei test (test_hamlib_transceiver, test_displaytext). Il rapporto va in un file e poi
  su stderr, poi nel log si cerca «Rapporto QtTest» / «FAIL!».
- Per il futuro: si possono aggiungere altri test con la stessa `main` quando falliscono senza motivo leggibile.

**Niente compilazione in locale.**
- La macchina di lavoro non ha gfortran né le intestazioni di Qt, e la rete per installare pacchetti è chiusa. Ogni
  verifica passa dalla CI: build da 26 a 47 min, poi «Run tests» da circa 62 min.
- Per questo i commit «Non compilato» vanno sempre ricontrollati dopo la run.
- *Aggiornamento del 17/12:* dal 10/12 si compila anche in locale, con MSYS2 ucrt64 nella cartella `NBMODES-build`.
  La CI serve ancora per Mac, Linux e Windows 32 bit. Per la 32 bit vedi la sezione 10.

**Compilare senza pubblicare.**
- Il push su `collaudo` crea la bozza, e l'aggiornamento silenzioso la offre a chi ha il token.
- `build-selected-artifacts.yml` non parte più: le immagini Linux dell'organizzazione WSJTX su GHCR danno 404.
- Soluzione: il workflow `nbmodes-collaudo` ha l'ingresso `bozza` (false = compila e prova, nessuna bozza). Si lancia
  da `cloud-claude` con `gh workflow run nbmodes-collaudo.yml --ref cloud-claude -f suffix=-prova -f bozza=false`.
- Il dispatch manuale funziona solo per workflow che esistono anche sul ramo principale. Per i workflow nuovi:
  trigger `push` sul ramo di lavoro filtrato per `paths`.

**Altri limiti dell'ambiente.**
- Gli artefatti delle run non si scaricano da qui: il blob storage di Azure è bloccato dal proxy. Si leggono solo i
  log dei job (`gh api repos/…/actions/jobs/<id>/logs`).
- Annullare le run dalla sessione è stato negato due volte. Le run superate vanno lasciate finire.
- GraphQL non è disponibile (`gh release list` fallisce): si usa `gh api repos/…/releases`.
- Il repository dice «This repository moved»: è solo un avviso, i push vanno.

## 2. Errori di codice trovati dopo la compilazione

- **Compilazione 1.4.0** (item 30): QSplashScreen e MessageClient incompleti in mainwindow_nbmlayout. Mancava un
  include.
- **QRadioButton dichiarato dentro il namespace sbagliato** (Notifiche): errore di compilazione. Le dichiarazioni
  anticipate dei tipi Qt vanno fuori da `nbm::`.
- **Uso dopo la liberazione** (`menu->clear()` cancellava azioni ancora collegate, menu ☰): le azioni vanno create
  con il pulsante come padre.
- **`nbmApplyDefaults` girava anche nei test** e cambiava le impostazioni. Va chiusa dentro il ramo non-test e
  saltata col tema «WSJT-X classico».
- **QVariant con QList<HighlightInfo>** non si confronta per valore: confrontare le liste estratte.
- **Righe stile JTDX**: indice di colonna sbagliato (21+p, non 20+p). Col DT negativo si fondevano «-3-0.1»: resta
  uno spazio. La sigla a priori a volte arriva già dopo il separatore nbsp e restava attaccata al carattere di
  controllo (hideHintChar, 8b0565e).
- **Hamlib, prova del wattmetro**: dopo una lettura fallita di RFPOWER_METER_WATTS la potenza restava 12500 invece
  di 0 (`update_power (0)` in HamlibTransceiver).
- **Colore «altro messaggio standard»**: con le serie chiara/scura la chiave in uso si salva sempre. La prova della
  revisione C13 si aspettava il contrario e andava aggiornata, non il codice.

## 3. Radio e Hamlib

**Elecraft K3/K3S: «Protocol error» su `OM;` all'apertura (7/12).**
- Hamlib chiede le opzioni montate e il K3 risponde con circa 15 caratteri. Nel registro c'erano 3 caratteri
  storpiati (`1 ;`): comunicazione disturbata, non un guasto del K3.
- Da provare prima: Handshake «Nessuno» (era «Hardware»), velocità uguale a CONFIG:RS232, nessun altro programma
  sulla COM.
- Hamlib aggiornata al ramo 4.7 (4.7.3 in prova): le correzioni K3/K3S/K4 di novembre e dicembre sono lì e non
  nella 4.7.2 del 21/6. Le patch NBMODES (FUNcube, orologio Windows) si applicano senza ritocchi.
- K3 con transverter (K144XV o esterno): via CAT dà già la frequenza vera, per esempio 144 MHz. Lo spostamento
  transverter di NBMODES va lasciato a zero.

## 4. MSK144 e display MS

- **Ping visti in ritardo**: con la doppia passata (WSJT-X+MSHV) le righe (W) aspettavano la fine del periodo per
  fondersi con MSHV. Ora (W) esce subito e MSHV cambia solo il segno in (WM).
- **Decoder in tempo reale di WSJT-X**: non trova tutti i ping (registro del 7/12, PA0V RR73 a 6,1 s: solo il clic
  destro). Da qui la decodifica automatica dei ping appena finiti, col metodo del clic.
- **Registro dettagliato**: è la fonte migliore per i tempi («Display MS: clic …», «Decodifica sostituita …»,
  «TX: messaggio …»). Va chiesto subito quando c'è un dubbio sui tempi.

## 5. Linux (Arch, Manjaro, EndeavourOS, Arch Linux ARM)

- **Arch non ha più nessun pacchetto Qt5** (qt5-base, qt5-serialport, qt5-multimedia, qt5-websockets, qt5-tools).
  NBMODES è Qt5, quindi il pacchetto porta la sua Qt 5.15 (rami KDE kde/5.15, `packaging/archlinux/qt5-build.sh`)
  in `/opt/nbmodes-ic8tem/qt5`. La CI la tiene in cache per architettura finché lo script non cambia.
- **OpenSSL 4 di Arch** (ASN1_TIME opaco): la parte TLS di Qt 5.15 non compila. Si compila OpenSSL 3.5 accanto a Qt,
  con i certificati da /etc/ssl.
- **pacman 7 dentro Docker**: il sandbox (Landlock, utente alpm) non è permesso. Serve `pacman --disable-sandbox`,
  anche per makepkg (`PACMAN=` con un piccolo script). L'immagine gomasy/archlinuxarm non ha /etc/pacman.conf da
  modificare.
- **Portatile**: `bin/qt.conf` (Prefix ../qt5) per i plugin; `nbmodes.sh` mette ./lib e ./qt5/lib in
  LD_LIBRARY_PATH.
- ~~A lungo termine: portare NBMODES a Qt6~~ — voce 61 ANNULLATA 11/12 da IC8TEM: «la voce che chiede qt6 la cancelli» (Qt6 non gira su Windows 7): si resta su Qt5 (Linux porta la sua Qt 5.15).

## 6. JTDX come fonte

- Il pacchetto rpm della rc9 è compresso in zstd: si estrae con Node 22 (`zlib.zstdDecompressSync`), come nella skill
  di IC8TEM.
- Contiene solo i binari: i nomi dei file del decoder si leggono con `strings jtdxjt9`.
- Il sorgente pubblico (github.com/jtdx-project/jtdx) è del 2022 (2.2.159). Le aggiunte della rc9 (superfox, getsnr,
  chknstdcall…) non sono pubblicate.
- NBMODES ha già quasi tutto il decoder FT8 di JTDX (lib/ft8var). La compensazione AGC era presente ma mai chiamata.

## 7. Modo di lavorare con IC8TEM

- Mai su `collaudo` senza «pubblica» o «compila e pubblica»; un nuovo «aspetta che ti dico» blocca di nuovo.
  «Compila senza pubblicare» = `bozza=false`.
- Quello che IC8TEM rimanda («prossima versione») resta solo su `cloud-claude`. Per la versione in uscita si fa
  cherry-pick sul ramo `collaudo` di tutto tranne quello: così è stato fatto per la 1.4.1 senza l'AGC.
- Tenere aggiornati `docs/COMMIT-MANCANTI.md` e `docs/REQUISITI-IC8TEM.md` a ogni giro di richieste.

## 8. Molte sessioni in parallelo sullo stesso PC (13-17/12)

Dopo la 1.10.0 del 13/12 hanno lavorato insieme fino a 15-16 sessioni, ognuna con il suo worktree, su un PC solo
(i7-7700, 8 thread). Sono nati problemi che con una sessione sola non c'erano.

**La fila su `widgets/mainwindow_nbmlayout.cpp` (dal 14/12, ancora attiva).**
- Il file ha 20 174 righe e contiene viste, menu, strisce, finestre di dialogo e la finestra degli aggiornamenti. Quasi
  tutte le voci di interfaccia lo toccano: 399, 400, 402, 406, 407, 410, 412, 452, 454, 456, 464.
- Due sessioni che lo cambiano insieme producono conflitti grossi all'unione. Per questo si è deciso: una sessione
  alla volta, nell'ordine confermato da IC8TEM il 14/12. Ognuna parte dal commit che contiene già la precedente.
- Conseguenze:
  - le altre sessioni scrivono la loro parte come patch e aspettano il turno. Nelle note condivise ci sono
    `v452-nbmlayout.patch`, `v454-nbmlayout.patch`, `v456-nbmlayout.patch` e `v464-patch-nbmlayout.patch`;
  - una patch parcheggiata si dimentica facilmente. La verifica 451 (17/12, R5-3) ha trovato la finestra Aiuto ›
    Aggiornamenti che mostra ancora il campo token, perché la patch della 454 non era ancora applicata.
- Lezione: un file che fa da collo di bottiglia si vede da quante voci lo nominano. Ogni patch parcheggiata va
  segnata in `COMMIT-MANCANTI.md` con il suo «Resta», così l'ultima unione non la perde. Proposta 1 nella sezione 13.

**Il disco pieno ha bloccato i worktree (17/12 mattina).**
- Ogni sessione ha un worktree completo dei sorgenti e spesso una cartella di build propria (`wsjtx-build-vNNN`, circa
  600 MB; la v464 misurata il 17/12 è di 613 MB). Con il disco pieno git non riesce più a creare i worktree e le
  build si fermano a metà.
- Alle 06:10 circa del 17/12 il disco C: era al 99 %, con 4,6 GB liberi. La sessione 461 non partiva, perché il suo
  worktree richiedeva 5,4 GB.
- Verso le 06:27, con il sì di IC8TEM, la sessione generale ha cancellato 34 cartelle `wsjtx-build-*` di sessioni
  chiuse, e lo spazio libero è tornato a 37 GB.
- Misura più tardi, il 17/12: C: con 30 GB liberi su 447 (94 % occupato). In `NBMODES-build` ci sono 83 cartelle `src-*`,
  20 cartelle `wsjtx-*` e 3,2 GB di ccache. In `.claude/worktrees` ci sono 15 worktree.
- Lezione: prima di aprire un giro di sessioni nuove, o una build da zero, va guardato lo spazio libero. La pulizia
  va fatta con criterio: solo cartelle di rami già uniti in rel1100 e che nessuno usa. Proposta 6.

**Una cartella di build cancellata mentre un'altra sessione la usava (17/12, verso le 06:27).**
- Fra le 34 cartelle cancellate per fare spazio (vedi sopra) c'era `wsjtx-build-v406`. Dal nome sembrava della 406,
  già chiusa, ma la usava ancora la sessione della 452: il suo worktree era nato per la 406. La cartella è stata
  svuotata mentre la 452 compilava.
- Nessun codice perso: la 452 ha rifatto la build da capo. Con ccache e -j 3 serve circa un'ora.
- Era già successo il contrario il 12/12: una prova lunga teneva bloccato `wsjtx-build-1100\nbmodes.exe`, e la build
  della 1.10.0 falliva con «ld: Permission denied». Da allora le prove lunghe si fanno su una copia di exe e DLL.
- Lezione: il nome della cartella di build non dice quale sessione la usa. Prima di cancellarla va controllato a chi
  appartiene, senza dedurlo dal nome. Proposta 6.

**Gara nel turno comune `turno-build.sh` (16-17/12, risolta il 17/12).**
- Nella notte del 16/12 IC8TEM ha chiesto «una build alla volta». La mattina dopo, con sette sessioni in coda, ha
  autorizzato «Sì, due insieme». Oggi il turno ha due posti (`turno-build.lock` e `turno-build.lock2`), -j 3 ciascuno.
- Difetto (segnalato dalla sessione della 407 il 17/12): lo script libera un posto «vecchio di 3 ore» leggendo la data
  del file `chi`. Quel file però può sparire fra il controllo e la lettura: posto appena liberato, oppure non ancora
  scritto. Lo script allora calcolava con una data vuota e si fermava con «arithmetic syntax error».
- Corretto il 17/12 in `NBMODES-build/turno-build.sh`, che sta fuori dal repository: senza una data valida il
  calcolo non si fa.
- Lezione: con più processi che usano lo stesso lucchetto, ogni lettura può trovare il file già sparito. Ogni
  lettura deve sopportare un file mancante.

**Rami di sessione partiti dalla 1.10.0 invece che da rel1100 (14-16/12).**
- Il ramo principale del repository è `collaudo`, cioè la 1.10.0. Quando il brief non diceva da dove partire, alcune
  sessioni nuove hanno creato il loro ramo dalla 1.10.0 e non da rel1100, che contiene già le voci unite dopo.
- Conseguenze: conflitti all'unione, lavoro rifatto su codice superato, e unioni di rel1100 dentro i rami a metà
  lavoro (per esempio 43d21ee67, voce 407: «unione di rel1100 (con la 452 nel layout)»).
- Lezione: ogni brief deve dire «parti da rel1100». A inizio lavoro va eseguito
  `git merge-base --is-ancestor rel1100 HEAD`. Proposta 5.

**Numeri di voce doppi (13-14/12, risolto il 15/12).**
- Una sessione laterale ha scritto le voci 406-420 guardando solo i rami, ma quei numeri erano già usati. Il 15/12
  la sessione generale ha dovuto rinumerare tutto.
- Regola dal 15/12: i numeri di voce li assegna solo la sessione generale, e le altre sessioni glieli chiedono prima
  di scrivere.

## 9. Difetti trovati in aria dopo la 1.10.0

**TX sul VFO B col «Fake It» (voce 455, IZ1DNQ, 16/12, risolto il 16/12).**
- IZ1DNQ usava la 1.10.0 con Ham Radio Deluxe 6.10, Split «Fake It» e PTT via CAT. Il registro verboso, alle 19:01:30
  UTC, riporta dial RX 14,074000 e dial TX 14,020000: la TX andava nella sotto-banda CW. Alle 19:12 ascoltava sui
  30 m e trasmetteva ancora su 14,020.
- Causa: HRD legge a ogni giro anche il VFO B, rimasto sulla frequenza del CW. Col Fake It quella lettura diventava la
  frequenza TX in memoria. La difesa del 12/12, fatta per IZ8DSX, valeva solo con lo split «None».
- Correzione (68f278e8b, unita con 414be8c55):
  - col Fake It la lettura del VFO B viene ignorata;
  - prima di ogni PTT il programma controlla la dial TX. Se è a più di ±3 kHz dalla RX o dallo spostamento atteso,
    la rimanda alla radio; se la radio non si corregge, la TX non parte e lo dice nel registro e nella barra di stato.
- Lezione:
  - una correzione per una modalità di split va provata con tutte e tre: None, Rig e Fake It;
  - le regole del CAT cambiano da radio a radio e da programma a programma. Il controllo finale della dial TX prima
    del PTT è la rete di sicurezza che le copre tutte.

**L'aggiornatore a 32 bit prendeva il pacchetto x64 (voce 454, IZ7AUH, 16/12, risolto il 16/12).**
- Il programma a 32 bit sceglieva il pacchetto di aggiornamento senza guardarne l'architettura e avrebbe installato
  quello a 64 bit. Su un Windows 7 a 32 bit NBMODES non sarebbe più partito.
- Correzione (b8fc48e4c, unita con b2144ea62): l'architettura si legge nel nome del pacchetto (`packageMatchesArch`).
  Poi c'è stato il formato nuovo `.nbmpkg2` per architettura (45db57ecb, 2a20eefc6), così le 1.9.0 e 1.10.0 non lo
  vedono.
- Restano, dalla verifica 451:
  - R5-1: a ogni avvio, con l'aggiornamento in sospeso, circa 260 MB in più in %TEMP%;
  - R5-2: il pacchetto (fino a 200 MB) viene letto tutto in memoria nel thread grafico, e a 32 bit su Windows 7 può
    chiudere il programma;
  - R5-3: la finestra mostra ancora il token;
  - R5-17: `carica-release` non porta il pacchetto x64.
- Lezione: la 32 bit non si compila in locale, e su GitHub `nbmodes-win32.yml` parte solo col push sul ramo
  `win32-pacchetti` o a mano. Quello che cambia fra 32 e 64 bit non lo prova nessuno finché non arriva a un utente.
  Proposta 3.

**L'opzione che cancellava tutti i file vecchi della cartella (voce 458, aperta il 17/12).**
- L'opzione che cancella i file salvati più vecchi di 30 giorni (`MainWindow::remove_old_files`) toglie *tutti* i
  file vecchi della cartella di salvataggio, non solo i `.wav` e `.c2` del programma. Se l'operatore ha scelto una
  cartella con altri suoi file, li perde.
- Stato al 17/12: assegnata alla sessione della 455, non ancora in rel1100. Va limitata ai file che il programma
  stesso scrive.
- Lezione: ogni funzione che cancella file dell'operatore va limitata per estensione e per nome. Va anche provata con
  una cartella che contiene altri file.

**Altri casi del 15-16/12, risolti il 16/12.**
- Log doppio di IK3BNO (voce 452): D2UY scritto 8 volte. Col Log automatico il pulsante Log QSO registrava senza
  finestra e senza segni, e lui lo ripremeva. Ora c'è un messaggio nella barra dopo ogni registrazione.
- La pillola «23 cm» non portava l'IC-9700 su 1296 (voce 453, IK3BNO).
- Il volume di ricezione calava piano piano in FT8, e il cursore «Potenza» cambiava la potenza via CAT senza volerlo
  (voce 446).
- Lezione comune: in tutti e tre i casi il registro verboso del tester ha dato la causa in pochi minuti. La regola
  «prima il verboso, poi la diagnosi» resta valida.

## 10. Verifiche del codice e «secondo giro» (16-17/12)

**La verifica notturna 451 (17/12).**
- IC8TEM, 16/12: «fra 6 ore vorrei una nuova verifica su codice principale e su tutti i commit».
- È stata fatta su rel1100 38120a8ff contro la 1.10.0: 187 commit, 258 file, 6 agenti. Ogni rilievo è stato
  ricontrollato da un secondo agente che provava a smentirlo. Report in `NBMODES-build\memoria\verifica-451-17dic.md`.
- Ha trovato 20 difetti confermati e nessuno grave sul percorso normale. Fra i più seri:
  - l'aggiornatore che riempie %TEMP% (vedi la sezione 9);
  - il doppio clic su uno spot con Abilita TX acceso cambia banda, e al periodo dopo parte il messaggio vecchio sulla
    banda nuova (R2-3). C'era già nella 1.10.0;
  - la tendina Banda/Modo rimasta col fuoco, che cambia banda con la rotella (R3-1);
  - il limite dell'ALC automatico che scende a ogni riavvio (R4-1).
- Già risolti il 17/12:
  - R3-1 con la 407 (1db5d293f);
  - R5-6 (HOT «Automatico») con la 403 (87b26fe42);
  - i punti bassi con la 460 (9efa7943e).
- Lezione: una verifica avversaria sul codice unito trova difetti che le revisioni delle singole voci non vedono,
  compresi difetti già presenti nella versione pubblicata.

**Il «secondo giro» prima della compilazione finale (decisione del 17/12).**
- IC8TEM, 17/12: «la sessione di ottimizzazioni e la sessione di ricerca errori debbono ripartire anche quando sei
  quasi in completamento delle compilazioni».
- Quando la fila sul layout è quasi vuota, la 461 (errori di compilazione) e la 462 (CPU, GPU e RAM) rifanno il loro
  giro su rel1100. La compilazione finale parte solo dopo i loro esiti.
- Vale anche per le versioni successive. Proposta 2.

## 11. Regole e documenti che invecchiano

- Il `CLAUDE.md` del progetto descrive ancora lo stato del 6/12, e alcune sue regole sono superate:
  - la versione indicata è la 1.3.32 e il ramo di lavoro è `nbmodes-ic8tem`;
  - c'è ancora «una build alla volta», mentre dal 16/12 ci sono i due posti di `turno-build.sh`;
  - c'è ancora `python.exe` per le modifiche via script, mentre i brief delle sessioni oggi dicono di non usare
    Python.
- Le regole vere stanno nelle memorie e nei brief della sessione generale. Una sessione nuova che legge solo
  `CLAUDE.md` parte con regole vecchie, e da qui vengono, per esempio, i rami partiti dalla 1.10.0.
- Lezione: le regole che cambiano vanno scritte nel posto che ogni sessione legge per primo. Proposta 5.

## 12. Stato delle criticità al 17/12

| Criticità | Stato | Voce, commit o data |
|---|---|---|
| CI: workflow scartato oltre i 21 000 caratteri | risolta | f553ecf, 7/12 |
| Niente compilazione in locale | superata | build locale con MSYS2 dal 10/12 |
| Qt6 su Linux/Windows | annullata | voce 61, 11/12 |
| Numeri di voce doppi | risolta | regola del 15/12 |
| Gara nel turno `turno-build.sh` | risolta | 17/12 (script fuori dal repository) |
| TX sul VFO B col Fake It | risolta | voce 455, 68f278e8b / 414be8c55, 16/12 |
| Aggiornatore a 32 bit con il pacchetto x64 | risolta | voce 454, b8fc48e4c / b2144ea62, 16/12 |
| Log doppio col Log automatico (IK3BNO) | risolta | voce 452, 16/12 |
| Tendina Banda/Modo col fuoco (451 R3-1) | risolta | voce 407, 1db5d293f, 17/12 |
| HOT «Automatico» a metà sked (451 R5-6) | risolta | voce 403, 87b26fe42, 17/12 |
| Punti bassi della 451 (SpyServer, KiwiSDR, TCI, cluster, b8) | risolta | voce 460, 9efa7943e, 17/12 |
| Fila su `mainwindow_nbmlayout.cpp` | aperta | regola in vigore; proposta 1 |
| Disco quasi pieno | aperta | 99 % alle 06:10 del 17/12, poi pulizia di 34 cartelle; 94 % più tardi; proposta 6 |
| Cartelle di build senza indicazione di chi le usa | aperta | proposta 6 |
| Rami partiti dalla 1.10.0 | aperta | si evita nei brief; proposta 5 |
| Opzione che cancella tutti i file vecchi della cartella | aperta | voce 458, sessione della 455 |
| Aggiornatore: %TEMP%, memoria a 32 bit, finestra token, x64 in release (451 R5-1/2/3/17) | aperta | voce 454 e patch in fila |
| Doppio clic su uno spot con Abilita TX (451 R2-3) | aperta | da decidere con IC8TEM |
| ALC automatico che scende (451 R4-1) | aperta | voce 457 |
| `CLAUDE.md` del progetto fermo al 6/12 | aperta | proposta 5 |

## 13. Proposte del 17/12 per IC8TEM

Sono ordinate per utilità: in alto quelle che tolgono più ritardi o più difetti agli utenti. Per ciascuna si
indicano il problema, la proposta, il costo e il guadagno. Nessuna è ancora fatta: aspettano la scelta di IC8TEM.

### Proposta 1 – Dividere `mainwindow_nbmlayout.cpp` in più file

- **Problema:** la fila della sezione 8 (dal 14/12). Undici voci aspettano il loro turno sullo stesso file di 20 174
  righe. Le patch parcheggiate si perdono: la finestra token della 454 era ancora lì alla verifica 451 del 17/12.
  Anche la build ne soffre: a ogni modifica, anche di una riga, si ricompila tutto il file.
- **Proposta:** spostare, senza cambiare una riga di logica, le parti autonome in file propri, come è già stato fatto
  per `mainwindow_multianswer.cpp`, `mainwindow_late.cpp` e `mainwindow_nbmmenus.cpp`. Per esempio:
  - viste (normale, compatta, JTDX, MSHV) in `mainwindow_nbmviews.cpp`;
  - strisce e riga unica in `mainwindow_nbmstrips.cpp`;
  - finestre di dialogo (Aggiornamenti, Informazioni, scelte) in `mainwindow_nbmdialogs.cpp`;
  - il resto (impostazioni e avvio) resta dov'è.
  - Va fatto una volta sola, da una sessione sola, a fila vuota, cioè subito dopo la versione in uscita. Prima si
    applicano le patch parcheggiate.
- **Costo:** 4-6 ore. Rischio basso-medio: lo spostamento è meccanico, ma i rami aperti che toccano il file vanno
  ribasati. Controlli: build, tutti i test e foto delle quattro viste prima e dopo, che devono essere identiche.
- **Guadagno:** 3-4 sessioni potranno lavorare sull'interfaccia insieme, se toccano parti diverse. Le unioni
  diventano piccole e le build incrementali più corte. **PC vecchi:** nessun effetto, il programma resta lo stesso.
  L'eseguibile e la RAM non cambiano. Il guadagno è nel tempo con cui le correzioni arrivano agli utenti.

### Proposta 2 – Una lista di rilascio fissa, col «secondo giro» dentro

- **Problema:** la verifica 451 del 17/12 ha trovato 20 difetti nel codice unito. Uno di questi, il doppio clic su
  uno spot con TX accesa (R2-3), c'era già nella 1.10.0 pubblicata. Il secondo giro 461/462 oggi è una decisione
  scritta solo in memoria, presa il 17/12.
- **Proposta:** scrivere in `RIPRENDERE.md` e nel `CLAUDE.md` del progetto una lista di passi obbligatori prima di
  ogni versione:
  1. fila vuota e patch parcheggiate applicate;
  2. secondo giro della 461 (errori di compilazione) e della 462 (CPU, GPU e RAM);
  3. verifica avversaria come la 451 sul codice unito;
  4. build a 64 e a 32 bit;
  5. lista di prova in aria (proposta 4);
  6. «sì, pubblica» di IC8TEM.
  - Ogni passo lascia una riga con la data in `COMMIT-MANCANTI.md`.
- **Costo:** 1 ora per scriverla. Per ogni versione, 4-8 ore in più di attesa prima della compilazione finale (le
  sessioni lavorano da sole, anche di notte). Rischio: nessuno sul codice; solo la data di uscita che slitta, come
  IC8TEM ha già accettato il 17/12.
- **Guadagno:** meno difetti che arrivano ai tester e meno versioni di correzione subito dopo. **PC vecchi:** la 462
  dentro la lista è proprio la misura di CPU e RAM sul codice finale. Così una voce entrata per ultima non porta un
  costo nuovo su Windows 7 con 4 GB senza che nessuno lo veda.

### Proposta 3 – Una prova automatica della 32 bit

- **Problema:** il pacchetto x64 preso dalla 32 bit (voce 454, 16/12), e la verifica 451 R5-2: 200 MB letti in
  memoria, che a 32 bit su Windows 7 possono chiudere il programma. La 32 bit si compila solo su GitHub con MXE
  (`nbmodes-win32.yml`), solo a mano o sul ramo `win32-pacchetti`. Il file stesso dice «NON PROVATO» dall'11/12.
- **Proposta:**
  - fare partire `nbmodes-win32.yml` da solo anche con `bozza=false` prima di ogni versione (passo 4 della
    proposta 2). La cache di MXE esiste già, quindi la run dura circa 1-2 ore, sul server di GitHub e non sul PC;
  - aggiungere al workflow le prove pure che non hanno bisogno di Windows, eseguite con Wine se il pacchetto c'è,
    altrimenti almeno compilate: `test_nbm_version_compare`, `test_nbm_multianswer_sim`;
  - aggiungere una prova unitaria che controlli `sizeof (void*)` contro il nome del pacchetto scelto
    dall'aggiornatore.
- **Costo:** 3-5 ore. Rischio basso: tocca solo i workflow, non il programma. I minuti di GitHub sono gratuiti per un
  repository pubblico.
- **Guadagno:** un errore come quello della 454 si vede prima della pubblicazione, non sul PC di un utente.
  **PC vecchi:** è la proposta che li riguarda più direttamente. La 32 bit è proprio la versione per Windows 7 a
  32 bit, la più fragile per memoria (2 GB di spazio per processo).

### Proposta 4 – Una lista di prova in aria per i tester

- **Problema:** i difetti più seri dopo la 1.10.0 li hanno trovati i tester in aria:
  - la TX nella sotto-banda CW di IZ1DNQ (455);
  - la pillola 1296 di IK3BNO (453);
  - il log doppio di IK3BNO (452).
  Ognuno ha provato quello che usava, e nessuno ha provato, per esempio, il Fake It con HRD. Le tre idee di PA1HD
  (443, QO-100) aspettano ancora la prova in aria dal 16/12.
- **Proposta:** una pagina breve per ogni versione (`docs/PROVA-IN-ARIA.md`, in italiano e in inglese), con 10-15
  controlli, ciascuno con il tester che lo fa. Per esempio:
  - TX sulla dial giusta con lo split None, Rig e Fake It;
  - cambio di banda con Abilita TX;
  - Log QSO con e senza Log automatico;
  - Auto Seq in ogni vista;
  - aggiornamento automatico a 32 e a 64 bit;
  - un'ora di FT8 su Windows 7 32 bit con 4 GB, annotando RAM e CPU da Gestione attività.
  - Il tester risponde con «fatto / non va» e il registro verboso. La sessione generale raccoglie le risposte prima
    del «sì, pubblica».
- **Costo:** 2 ore per la prima stesura, poi 30 minuti per versione per aggiornarla. Rischio nullo per il codice.
  Chiede un po' di tempo ai tester.
- **Guadagno:** si provano tutte le combinazioni di radio e CAT, non solo quelle di chi segnala. **PC vecchi:** una
  riga fissa con la misura su Windows 7, 32 bit e 4 GB, fatta da un utente vero: è l'unica misura che il PC di
  sviluppo non può dare.

### Proposta 5 – `CLAUDE.md` del progetto aggiornato e controllo del ramo di partenza

- **Problema:** i rami partiti dalla 1.10.0 invece che da rel1100 (14-16/12), e un `CLAUDE.md` fermo al 6/12 (sezione
  11). Ogni sessione nuova parte da regole vecchie e la sessione generale le deve correggere brief per brief.
- **Proposta:** riscrivere `CLAUDE.md` in modo corto e attuale. Deve dire:
  - il ramo di partenza (rel1100 della versione in corso) e il controllo `git merge-base --is-ancestor rel1100 HEAD`
    da fare a inizio lavoro;
  - il turno `turno-build.sh` con -j 3;
  - la fila su `mainwindow_nbmlayout.cpp`;
  - che i numeri di voce si chiedono alla sessione generale;
  - niente Python;
  - la lista di rilascio della proposta 2.
  - Le regole superate restano in fondo, segnate come superate con la data.
- **Costo:** 1-2 ore. Rischio nullo. Va solo tenuto aggiornato a ogni decisione nuova di IC8TEM.
- **Guadagno:** meno ramo sbagliato, meno unioni di recupero, brief più corti. **PC vecchi:** nessun effetto diretto.
  Indiretto: la regola «giudica sul PC vecchio» resta in vista per ogni sessione nuova.

### Proposta 6 – Turno di build più sicuro: spazio su disco e cartelle in uso

- **Problema:** il 17/12 alle 06:10 il disco era al 99 % e la 461 non partiva. Nella pulizia delle 06:27 è stata
  svuotata `wsjtx-build-v406`, che la 452 stava usando per compilare. Già il 12/12 l'exe era rimasto bloccato da una
  prova lunga. Oggi il disco è di nuovo al 94 %, con 30 GB liberi.
- **Proposta:** tre ritocchi agli script di `NBMODES-build`, che stanno fuori dal repository:
  - `turno-build.sh` controlla lo spazio libero prima di partire. Sotto i 15 GB non compila: dice quanto manca ed
    elenca le cartelle più grandi e più vecchie. Non cancella niente da solo;
  - `turno-build.sh` e `avvia-prova.sh` scrivono nella cartella di build un file `in-uso` con la sessione e l'ora, e
    lo tolgono alla fine;
  - uno script nuovo, `pulisci-build.sh`, propone di cancellare solo le cartelle senza `in-uso` recente il cui ramo è
    già unito in rel1100. Di serie mostra soltanto l'elenco; cancella solo con una conferma esplicita.
- **Costo:** 2-3 ore. Rischio basso: con la prova a vuoto di serie non si perde niente.
- **Guadagno:** nessuna build persa a metà per spazio, nessuna ora di ricompilazione per una cartella tolta per
  errore, e il disco si libera con regole invece che a occhio (oggi ci sono 83 cartelle `src-*`). **PC vecchi:**
  nessun effetto diretto. È tempo di lavoro risparmiato che va alle voci.
