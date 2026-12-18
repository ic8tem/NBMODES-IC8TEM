# Studio: farsi riconoscere da JTAlert (voce 501)

IC8TEM, 18/12/2026: «farsi riconoscere da jtalert, come fare?».

È uno studio: il codice non cambia finché IC8TEM non sceglie.

## Esito (18/12, prova di IC8TEM)

- IC8TEM usa **JTAlert 2.100 o successivo**.
- La sua prova: «se io avvio wsjtx exe, poi lo chiudo, apro nbmodes e funziona tutto regolare».
  Quindi JTAlert ha bisogno di vedere `wsjtx.exe` **solo all'avvio**, per agganciarsi. Dopo gli bastano la porta UDP
  (letta dal `.ini` di WSJT-X) e i messaggi di NBMODES. La prova A del capitolo 4 è superata, anche senza rinominare nulla.
- Scelta di IC8TEM: **niente segnaposto `wsjtx.exe` nel programma**, per ora (la soluzione B resta nel cassetto).
  Si usa il trucco, con la procedura scritta per l'operatore in `docs/JTALERT-OPERATORE.md` (italiano e inglese).
- **Sì alla richiesta a VK3AMA** (soluzione C): il testo inglese è nel capitolo 7, lo manda IC8TEM.
- Da chiarire: in quale stato era «Presentati come WSJT-X» durante la prova. Dal codice NBMODES accetta i comandi UDP
  con qualsiasi id, quindi l'id conta solo per JTAlert. Nella procedura la consiglio accesa, così l'id è identico
  a quello di WSJT-X.

## In breve (lo studio prima della prova)

- JTAlert **non** si accorge di un programma dalla sola UDP. Prima cerca fra i processi aperti
  **`wsjtx.exe`**, **`jtdx.exe`** o **`mshv.exe`**. Poi legge dalla riga di comando il `--rig-name`.
  Con quello apre il file `.ini` del programma (per WSJT-X: `%LOCALAPPDATA%\WSJT-X[ - <rig>]\WSJT-X[ - <rig>].ini`)
  e ci trova indirizzo e porta UDP. Solo dopo ascolta la UDP.
- NBMODES gira come **`nbmodes.exe`** e tiene le impostazioni in `%LOCALAPPDATA%\NBMODES-IC8TEM\NBMODES-IC8TEM.ini`.
  Per questo JTAlert resta su «in attesa di WSJT-X». La UDP di NBMODES è giusta, ma JTAlert non la cerca.
- L'opzione che abbiamo già, «Presentati come WSJT-X» (voce di IW1DQS, EasyLog), cambia solo il nome nella UDP.
  Serve ai programmi di log. **Da sola non basta per JTAlert.**
- Attenzione per i PC vecchi: dal sito HamApps risulta che **JTAlert 2.100.0 e successivi vogliono .NET 10 e non
  girano più su Windows 7 e 8**. Chi ha Windows 7 resta su un JTAlert più vecchio. Una modifica fatta da VK3AMA
  arriverebbe solo nelle versioni nuove, quindi non a loro.

## 1. Cosa manda oggi NBMODES (provato il 18/12)

Prova in `--test-mode` con `--rig-name=jta501` su una copia di `nbmodes.exe` (build v499), con un ascoltatore UDP
in node sulla porta 22501 (la 2237 era occupata da QLog). Niente radio, niente TX.

| Cosa | Opzione spenta (di serie) | «Presentati come WSJT-X» accesa |
|---|---|---|
| id del client (Heartbeat, Status, Decode…) | `NBMODES-IC8TEM - jta501 - test` | `WSJT-X - jta501 - test` |
| Heartbeat: schema massimo | 3 | 3 |
| Heartbeat: versione | `3.3.0` (la base WSJT-X, non 1.11.0) | `3.3.0` |
| Heartbeat: revisione | hash di git (nella prova `c4a518-dirty`) | uguale |
| Schema dei messaggi prima della risposta del server | 2 (come WSJT-X) | 2 |
| Heartbeat | ogni 15 s | ogni 15 s |
| Status | modo, frequenza, Rx/Tx DF, configurazione «Default», ecc. | uguale |

Senza `--rig-name` né `--test-mode` l'id è solo `NBMODES-IC8TEM`, oppure `WSJT-X` con l'opzione accesa.

Dal codice:

- `Network/MessageClient.cpp`: protocollo WSJT-X 3.3 completo. Manda Heartbeat, Status, Decode, Clear, QSO Logged,
  Logged ADIF, Close e WSPR Decode. Riceve Reply, Replay, Halt Tx, Free Text, Location, Highlight Callsign,
  Switch Configuration, Configure e Clear. Riceve solo se c'è «Accetta richieste UDP».
- `Network/NbmUdpId.hpp`: `nbm::udpClientId` sceglie l'id: il nome dell'applicazione oppure `WSJT-X` più lo stesso suffisso.
  Chiave nel `.ini`: `[Configuration] NBM\UdpIdWsjtx`. L'opzione vale subito, senza riavvio (`MessageClient::set_id`).
- `widgets/mainwindow.cpp` (costruttore): versione = `version ()` = versione del progetto WSJT-X (3.3.0); revisione = `revision ()`.
- Porta di serie 127.0.0.1:2237. Si possono usare multicast e TTL come in WSJT-X. In più c'è la lista «UDP in più» (solo unicast)
  per mandare gli stessi messaggi a JTAlert, GridTracker e un log insieme.
- Eseguibili: `nbmodes.exe`, `nbmodes-decoder.exe`, `nbmodes-wsprd.exe` (`CMakeLists.txt`, `OUTPUT_NAME`).
- Titolo della finestra: `NBMODES-IC8TEM   v<versione> (WSJT-X 3.3.0-beta8) <rev>` (`program_title`).
- File dell'operatore, in `%LOCALAPPDATA%\NBMODES-IC8TEM[ - <rig>]\`: `NBMODES-IC8TEM.ini`, `ALL.TXT`,
  `nbmodes_log.adi` (non `wsjtx_log.adi`) e `NBMODES-verbose.log`.
- Nota: con `--test-mode` Qt sposta tutto in `%LOCALAPPDATA%\qttest\…`. Anche questo resta fuori dalla vista di JTAlert.

## 2. Come fa JTAlert (fonti pubbliche)

Le pagine del forum HamApps (groups.io) non si leggono senza account. Quel che segue viene dagli estratti delle ricerche
e da pagine pubbliche. Le fonti sono in fondo.

1. **Processo**: JTAlert guarda i processi in esecuzione e vuole i nomi esatti. Quando JTDX è passato da `wsjtx.exe`
   a `jtdx.exe`, VK3AMA ha tolto l'opzione per scegliere il nome: da allora JTAlert si aspetta `jtdx.exe`. A chi aveva
   rinominato `wsjtx.exe` il supporto ha risposto: «rimettilo col nome originale». Dà problemi anche WSJT-X avviato
   come amministratore, o un antivirus che impedisce di leggere l'elenco dei processi.
2. **`--rig-name` e file `.ini`**: JTAlert legge la riga di comando del processo, ricava il `--rig-name` e apre il `.ini`
   di quell'istanza. Da lì prende la porta UDP: la porta di JTAlert «non si imposta, segue WSJT-X». Con il multicast
   legge il gruppo dal `.ini` all'avvio, quindi dopo un cambio va riavviato. Ogni istanza vuole un JTAlert suo
   e una porta sua.
3. **UDP**: da lì in poi JTAlert usa i messaggi UDP: Status per banda e modo, Decode, QSO Logged e Logged ADIF. Manda
   Reply quando si fa doppio clic su un nominativo, più Highlight Callsign, ecc. Distingue WSJT-X da JTDX anche per certe
   scelte di modo («sa se il pacchetto viene da WSJT-X o da JTDX»).
4. **Scelta all'avvio**: esistono i parametri `/wsjtx`, `/jtdx` e `/mshv` (es. DXLab Launcher: `JTAlert.exe /wsjtx`).
   Se trova più programmi, JTAlert chiede quale usare.
5. **MSHV**: supporto «limitato» dalla 2.60.0 (agosto 2022). Una sola istanza, solo MSHV a 64 bit, multicast
   224.0.0.1:2237. VK3AMA ci ha messo anni: MSHV non mandava Status ai cambi di banda o di DX Call.
6. **WSJT-X Improved** funziona perché è sempre `wsjtx.exe` con la cartella `WSJT-X`. **Decodium** (derivato da WSJT-X Improved)
   viene visto come WSJT-X, ma JTAlert sbagliava il modo FT2 e VK3AMA ha dovuto correggerlo. Non ho trovato fonti
   su altri fork col nome cambiato riconosciuti da JTAlert.
7. **Versioni**: l'ultima è la 2.100.1. Dalla 2.100.0 serve il «.NET 10 Desktop Runtime» e Windows 7 e 8 non sono più
   supportati. Si parla di un «JTAlert V3» che gestirebbe più istanze senza porte diverse: solo voci del forum, non verificato.

Cose **non verificate**, da provare con un JTAlert vero:

- se JTAlert confronta l'id del Heartbeat con il processo trovato (`WSJT-X` / `WSJT-X - <rig>`);
- quali chiavi del `.ini` legge oltre a UDPServer e UDPServerPort (forse MyCall, MyGrid, AcceptUDPRequests, la cartella del log);
- se controlla il titolo della finestra o la versione del Heartbeat (3.3.0 dovrebbe andare bene).

## 3. Cosa manca a NBMODES

1. Un processo che JTAlert riconosca (`wsjtx.exe`).
2. Un `.ini` nel posto dove JTAlert lo cerca (`%LOCALAPPDATA%\WSJT-X…`), con indirizzo e porta UDP giusti.
3. Un id UDP coerente con quel processo. C'è già: «Presentati come WSJT-X». Forse va legato allo stesso `--rig-name`.

Il protocollo UDP invece è già a posto: è quello di WSJT-X 3.3.

## 4. Soluzioni possibili

### A. Prova veloce di IC8TEM, senza codice (per capire prima di scrivere)

Serve a confermare il punto 2 con un JTAlert vero, sul PC di IC8TEM. Io non installo JTAlert e non lo avvio.

1. In NBMODES: porta UDP uguale a quella del `.ini` di WSJT-X che JTAlert troverà (di solito 2237; oggi sul PC c'è QLog sulla 2237).
   Accendere «Presentati come WSJT-X» e «Accetta richieste UDP».
2. Avviare una **copia** di `nbmodes.exe` rinominata `wsjtx.exe`, in una cartella di prova, senza `--rig-name` e senza TX.
3. Avviare JTAlert con `/wsjtx` e guardare se riconosce il programma e mostra le decodifiche.

- Pro: in 10 minuti si sa se basta il nome del processo più la porta del `.ini` di WSJT-X.
- Contro: è solo una prova. Non va bene per gli utenti: aggiornamenti, collegamenti e decoder restano col nome `nbmodes`.
  Poi JTAlert legge il `.ini` del vero WSJT-X, e se l'utente cambia la porta in NBMODES non lo sa.

### B. «Modo JTAlert» dentro NBMODES (consigliata, se la prova A va bene)

Una casella sola, per esempio «Compatibile JTAlert», in Impostazioni › Segnalazioni. Fa tre cose:

1. **Segnaposto**: NBMODES avvia un piccolo programma `wsjtx.exe`, poche decine di KB, che non fa nulla e si chiude
   insieme a NBMODES. Va avviato con `--rig-name=NBMODES` (o `NBMODES - <rig>` per le istanze in più).
2. **`.ini` specchio**: NBMODES scrive `%LOCALAPPDATA%\WSJT-X - NBMODES\WSJT-X - NBMODES.ini` con le sole chiavi che servono
   a JTAlert: UDPServer, UDPServerPort, UDPInterface, UDPTTL, AcceptUDPRequests, MyCall e MyGrid. Lo aggiorna quando cambiano.
   È una cartella sua: **il `.ini` del vero WSJT-X non si tocca mai.**
3. **id**: con la casella accesa l'id UDP diventa `WSJT-X - NBMODES`, uguale al `--rig-name` del segnaposto.

- Pro: funziona anche con i JTAlert vecchi che girano su Windows 7 (il metodo di riconoscimento è lo stesso da anni).
  Non dipende da VK3AMA. È spenta di serie e non cambia nulla per chi non la usa. GridTracker e i log continuano a funzionare.
- Contro e rischi:
  - è un trucco di compatibilità: JTAlert «crede» di parlare con WSJT-X. Se un giorno VK3AMA controlla altro
    (titolo, percorso dell'exe, firma), smette di funzionare;
  - se il vero WSJT-X è aperto insieme, JTAlert chiede quale usare. Va spiegato nel manuale;
  - un antivirus potrebbe guardare male un `wsjtx.exe` che non è WSJT-X. Va firmato come gli altri exe e messo
    in una sottocartella dell'installazione;
  - gli strumenti che contano i processi `wsjtx.exe` vedono un WSJT-X in più;
  - lavoro: il segnaposto (pochi righi in C++), la scrittura del `.ini` specchio, la casella con la traduzione,
    i test unitari e la prova con JTAlert vero da parte di IC8TEM. Circa una voce media.
- Correttezza: NBMODES non si spaccia per WSJT-X davanti all'utente. Il nome resta solo dentro la UDP e nel segnaposto,
  come per l'opzione EasyLog. Conviene comunque scriverlo nel manuale e, per cortesia, dirlo a VK3AMA.

### C. Chiedere a VK3AMA il supporto ufficiale di NBMODES-IC8TEM

Gli si mandano: processo `nbmodes.exe`; `.ini` in `%LOCALAPPDATA%\NBMODES-IC8TEM[ - <rig>]\NBMODES-IC8TEM[ - <rig>].ini`
(chiavi UDP identiche a WSJT-X, nel gruppo `[Configuration]`); id `NBMODES-IC8TEM[ - <rig>]`; protocollo WSJT-X 3.3, schema 3.

- Pro: la strada pulita. Niente trucchi e niente segnaposto.
- Contro: i tempi li decide lui (per MSHV sono serviti anni) e potrebbe dire di no ai fork. **Arriverebbe solo in
  JTAlert 2.100 o successivi, che non girano su Windows 7**: i nostri utenti con PC vecchi resterebbero fuori.
  NBMODES ha modi in più (MSK144 MS di MSHV, FSK441, ecc.) che JTAlert potrebbe non capire.

### Si può fare B e C insieme

B subito per tutti, anche su Windows 7. C in parallelo: se VK3AMA aggiunge NBMODES, la casella di B diventa inutile
per chi ha JTAlert nuovo e resta per gli altri.

## 5. GridTracker e Reply UDP

- **GridTracker** non ha bisogno di nulla di nuovo. Ascolta la UDP (di serie 127.0.0.1:2237, o multicast) e accetta
  anche client che non sono WSJT-X: ci sono ponti che lo alimentano imitando i messaggi. Vuole «Accetta richieste UDP» acceso.
  Con l'id `WSJT-X…` o `NBMODES…` mostra il nome dell'istanza e basta. La soluzione B non lo disturba.
- **JTAlert + GridTracker + log insieme**: o il multicast (JTAlert segue il gruppo letto dal `.ini`, quindi in B va scritto
  anche nello specchio), oppure il server principale verso JTAlert e la lista «UDP in più» verso GridTracker e il log.
  La lista c'è già.
- **Reply** (doppio clic in JTAlert o GridTracker): NBMODES lo riceve e lo passa a `replyToCQ`, come WSJT-X. Il Reply
  porta l'id del client: cambiando l'id «al volo» `set_id` tiene la storia delle decodifiche, quindi i Reply sulle righe
  già mandate funzionano ancora (provato nei test della voce EasyLog). Con B l'id resta fisso finché la casella è accesa.
- **Configure, Free Text, Halt Tx, Highlight Callsign**: già gestiti come in WSJT-X 3.3. Halt Tx e Reply possono
  far partire o fermare la TX. È lo stesso comportamento di WSJT-X, ma va ricordato nelle prove: mai con la radio vera
  in trasmissione durante i test.

## 6. Domande per IC8TEM

(Risposte del 18/12 nel capitolo «Esito», in alto.)

1. Quale versione di JTAlert usi tu, e quale i tester su Windows 7?
2. Puoi fare tu la prova A (copia rinominata `wsjtx.exe`, porta del `.ini` di WSJT-X, `/wsjtx`) e dirmi se JTAlert
   vede le decodifiche?
3. Se la prova va bene: va bene la soluzione B (segnaposto `wsjtx.exe` più `.ini` specchio in una cartella `WSJT-X - NBMODES`,
   spenta di serie)?
4. Vuoi scrivere anche a VK3AMA (soluzione C)? Se sì, preparo io il testo in inglese, e lo mandi tu.

## 7. Testo per VK3AMA (in inglese, lo manda IC8TEM)

Oggetto: JTAlert support request for NBMODES-IC8TEM (GPL fork of WSJT-X 3.3)

> Hello Laurie,
>
> first of all, thank you for JTAlert: many of our users run it every day.
>
> I am IC8TEM, and I maintain NBMODES-IC8TEM, a GPL fork of WSJT-X 3.3 for older Windows PCs. It adds a few
> meteor scatter and VHF modes: https://github.com/ic8tem/NBMODES-IC8TEM/releases
>
> Our UDP interface is the WSJT-X 3.3 protocol, unchanged: same messages, schema 3, Reply, Highlight Callsign,
> Configure and so on. JTAlert already works with it, but only if WSJT-X is started first so that JTAlert can attach.
> Then WSJT-X is closed and NBMODES is opened on the same UDP port.
>
> Would you consider recognising NBMODES-IC8TEM directly? The details are:
>
> - process: `nbmodes.exe` (decoder `nbmodes-decoder.exe`); `--rig-name` works as in WSJT-X;
> - settings file: `%LOCALAPPDATA%\NBMODES-IC8TEM\NBMODES-IC8TEM.ini`, or with a rig name
>   `%LOCALAPPDATA%\NBMODES-IC8TEM - <rig>\NBMODES-IC8TEM - <rig>.ini`;
> - UDP keys in that file, `[Configuration]` group, same names as WSJT-X: `UDPServer`, `UDPServerPort`,
>   `UDPInterface`, `UDPTTL`, `AcceptUDPRequests`, `MyCall`, `MyGrid`;
> - UDP client id: `NBMODES-IC8TEM` (or `NBMODES-IC8TEM - <rig>`). An option can send `WSJT-X` instead,
>   for programs that accept only that name;
> - Heartbeat version field: `3.3.0` (the WSJT-X base); the NBMODES version is in the window title;
> - ADIF log: `nbmodes_log.adi` in the same folder.
>
> If anything else would help (mode names in the Status message, a test build, log files), I will be glad to send it.
>
> Thank you for your time and 73,
> IC8TEM

Note per IC8TEM prima di mandarla:

- il nome «Laurie» (VK3AMA) è quello pubblico che usa nel forum HamApps: controllalo, o scrivi solo «Hello»;
- mandala dal forum HamApps (Support@HamApps.groups.io) o dal contatto del sito hamapps.com. Nel file non ci sono indirizzi privati;
- se vuoi aggiungi una riga sugli utenti con Windows 7, che restano sui JTAlert vecchi.

## Fonti

- HamApps, pagina di JTAlert (versione 2.100.1, .NET 10, Windows 7 e 8 non più supportati): https://hamapps.com/JTAlert/
- HamApps, forum (estratti delle ricerche; le pagine non si aprono senza account):
  - «JTAlert vs WSJT-X rig name»: https://hamapps.groups.io/g/Support/topic/jtalert_vs_wsjt_x_rig_name/21263688
  - più istanze e `--rig-name`: https://hamapps.groups.io/g/Support/topic/30792755
  - JTDX: `jtdx.exe` obbligatorio: https://hamapps.groups.io/g/Support/topic/jtalert_waits_for_jtdx/9381661
  - exe rinominato: https://hamapps.groups.io/g/Support/topic/problem_starting_jtalert/7487220
  - JTAlert 2.60.0, supporto MSHV: https://hamapps.groups.io/g/Support/message/41020
  - MSHV e multicast: https://hamapps.groups.io/g/Support/topic/jtalert_with_mshv/104569619
- WSJTX groups.io, JTAlert con WSJT-X 3.0 (processo e `--rig-name`): https://wsjtx.groups.io/g/main/topic/wsjtx_config_jtalert_won_t/119148779
- Decodium, FT2 e JTAlert: https://groups.google.com/g/wvdxa/c/UaxDeVacGDk
- Multicast con JTAlert 2.81.10 e QSO Predictor: https://qsop.wu2c.net/integrations/wsjtx-udp-multicast/
- DXLab Launcher, `JTAlert.exe /wsjtx`: https://dxlabsuite.com/Launcher/Help/Configuration.htm
- GridTracker, configurazione di WSJT-X e JTDX: https://docs.gridtracker.org/latest/Appendices/Appendix-B-Configuring-WSJT-X-and-JTDX-for-GridTracker.html
- Protocollo UDP di WSJT-X (Heartbeat, id): https://github.com/n4af/TR4W/wiki/WSJT-X-UDP-Interface-API
