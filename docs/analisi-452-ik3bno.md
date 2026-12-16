# Voce 452 – analisi del rapporto di funzionamento di IK3BNO (16/12)

Registro verboso di IK3BNO, NBMODES 1.10.0 (build 25bc06), 16/12 dalle 19:58:52 alle 20:25:45 UTC (2306 righe).
Il file finisce a programma acceso (copia fatta in aria): non c'è la chiusura. Letta una copia; orari UTC.
Confronto col codice della versione unita rel1100 (c936bd897).

## Come ha funzionato la stazione

- **PC e programma**: Windows 11, i7-13700 (24 thread), 16 GB, quattro schermi 1920x1080. Avvio in 3 s
  (`ui.first_paint elapsed_ms=2978`). Vista MSHV, poi JTDX dalle 20:22:02 («Disposizione JTDX accesa dall'operatore»).
- **Radio**: Elecraft K4 via CAT (porta seriale a 115200), PTT via CAT, split emulato. Nessuna riconnessione CAT in
  27 minuti. Cambio banda 17 m → 20 m alle 20:18:50 senza problemi.
- **Orologio**: NTP sempre a posto (`indietro 0.0534743 s` alle 19:58:56, `0.0858374 s` alle 20:18:53); DT delle
  decodifiche fra 0.0 e 0.2 s.
- **Decodifica FT8**: 1-8 righe a periodo, fase finale in 0,2-0,6 s; CPU del programma 17-23 % di un nucleo, decoder
  3-10 %; RAM 340-450 MB più 180 MB del decoder (picco 851 MB all'avvio, col log di 24860 QSO).
- **Fase tardiva**: «in sessione 3 nuove in 100 periodi, 4 scartate». Le 3 nuove sono vere (KE6VNI DP1POL RR73 alle
  20:02:14, IQ4JO EB7J -19 alle 20:20:59, F4BJN EA5L -18 alle 20:23:14). Delle 4 scartate due sono false
  («<...> 1T33F952Z3J RR73», «IL7PTY EV2SUD/P R PN50» a 3996 Hz) e due sono la stessa riga vera «CQ EA5AYC IM98»
  (vedi punto 8).
- **TX**: 6 trasmissioni verso D2UY (Angola, DXpedition Fox/Hound) a 17-18 W, ROS 1,3, «Vol TX 0 dB di
  attenuazione» a ogni fine TX. Due QSO con D2UY, fatti in modo normale (Hound spento): i messaggi composti
  «IK3BNO RR73; WD4OOZ <D2UY> -08» sono stati letti bene («DXpedition: messaggio composto letto come «IK3BNO D2UY
  RR73»», 20:01:44). PSKReporter: 240 stazioni lo hanno ricevuto nei 30 minuti prima delle 19:59:14.
- **Multi Answer** spenta; nessuna riga MULTI ANSWER o W2.

## Anomalie

### 1. D2UY scritto 8 volte nel log — NUOVA

Righe `LOG QSO D2UY ...`: 20:01:44 (automatica all'RR73, -11/-22), 20:04:46 (-01/-04, il secondo QSO) e poi
20:05:03, 20:05:06, 20:05:07, 20:05:08, 20:05:08, 20:05:12, tutte «rapporto inviato -01 ricevuto -19 automatico si».

Causa: IK3BNO ha **Log automatico acceso** (`AutoLog: true`, «solo contest» spento). Così il pulsante Log QSO
registra subito, senza finestra (`widgets/logqso.cpp:401-407`) e senza nessun messaggio nella barra (`acceptQSO` non
ne scrive; la pressione di nuovo sullo stesso QSO già registrato non è fermata: si ferma solo lo stato «in corso»):
chi preme non vede niente e ripreme. La regola V11 («il pulsante Log QSO registra sempre»,
`widgets/mainwindow_qso.cpp:309-321`) ferma solo le registrazioni automatiche, non quelle a mano. «automatico si»
nel registro vuol dire solo «finestra di log non mostrata» (`widgets/mainwindow.cpp:13726-13733`). È quasi certamente
lo stesso «se clicco su log qso non parte» della voce 405: la 405 ha corretto la finestra Log che non si aggiornava e
il caso di un'altra finestra Log QSO in attesa, non questo. Altre fonti escluse: Fox, Multi Answer, cambio TX e UDP
lascerebbero righe loro; l'Hound è automatico e quindi fermato dalla V11. Prima delle 20:04:46 la V11 aveva fermato
in silenzio la registrazione del secondo QSO, che era vero (D2UY manda -04 e RR73): probabile che IK3BNO abbia premuto
per questo, e poi insistito perché nulla si vedeva.

Le sei righe in più hanno anche il rapporto ricevuto sbagliato (-19): viene dal doppio clic delle 20:04:50 sulla riga
«KG9WUY/R D2UY -19», diretta a un altro. È il comportamento di WSJT-X (`processMessage` prende il rapporto del DX
anche da righe per altri, `widgets/mainwindow.cpp:12507`).

Correzione proposta:
- (a) dopo ogni registrazione senza finestra, una riga nella barra di stato: «QSO con D2UY registrato (17m FT8)»;
  costo nullo, rischio nullo;
- (b) pulsante Log QSO sullo stesso QSO appena registrato (stesso nominativo, banda e modo, meno di 2 minuti): una
  domanda «D2UY è già nel log da 20 s: registrarlo di nuovo?». Cambia la regola V11 per il solo caso del doppio
  clic sul pulsante: serve il sì di IC8TEM. Costo nullo.

### 2. Secondo QSO con D2UY dal doppio clic — NUOVA (piccola, proposta di avviso)

Alle 20:01:48, 4 secondi dopo il log, «DOPPIO CLIC: "200130 -1 0.2 1052 ~ WD4OOZ <D2UY> -08 Angola"». La finestra
mostra il messaggio composto su due righe come JTDX (`widgets/displaytext.cpp:1934-1965`, solo in NBMODES); il clic
sulla seconda riga (diretta a WD4OOZ) ha richiamato D2UY con Tx1, come in WSJT-X con «doppio clic abilita la TX»
acceso. Il doppio clic in sé è il comportamento di WSJT-X, ma la riga «WD4OOZ <D2UY> -08» da cliccare esiste solo per
lo sdoppiamento; nel percorso del doppio clic non c'è nessun controllo «già lavorato da poco» (la guardia dei 10
minuti sta solo in `scheduleLogQso`). Ne è nato un
secondo QSO completo (R-01 alle 20:02:45, RR73 alle 20:03:14), che l'automatico ha giustamente non registrato
(«gia' registrato da meno di 10 minuti») e che IK3BNO ha poi registrato a mano alle 20:04:46.

Proposta (da decidere): doppio clic su un DX già nel log da meno di 10 minuti, stessa banda e modo: avviso nella
barra «D2UY già lavorato alle 20:01 su 17m FT8» e TX non abilitata da sola (serve un secondo doppio clic o Abilita TX).
Rischio basso; costo nullo.

### 3. Conteggio delle decodifiche del periodo prima nei periodi vuoti — NUOVA (piccola)

Esempi: «DECODIFICA FT8: 6 righe () ...» alle 20:04:29 e 20:04:59, «2 righe ()» alle 20:05:29: nel periodo non c'è
nessuna decodifica (`BENCHMARK DECODER ...;FT8;-;0;...`). `m_nbmStatN` si azzera solo quando arriva una decodifica
di un periodo nuovo (`widgets/mainwindow_nbmlayout.cpp:17763-17771`); `nbmDecodeStatsDone` usa il numero vecchio per
il registro (17821), per la scritta «N decodifiche» del riquadro e per la media del DT dell'avviso dell'orologio
(`m_nbmDtTrack.addPeriod`, 17856, e `m_nbmDtCenter`), che così conta due volte il DT del periodo prima; anche il
confronto con JTDX/MSHV (`comparePeriod`) riceve la chiave del periodo vecchio.

Correzione proposta: in `nbmDecodeStatsDone`, se nessuna riga del periodo appena finito è arrivata (la chiave
`m_nbmStatKey` non è quella del periodo), considerare 0 righe e DT nullo. Rischio basso; costo nullo. Il file è
`mainwindow_nbmlayout.cpp`: va fatto da chi lo ha in carico.

### 4. Spia AUDIO che cambia ogni pochi secondi — NUOVA (piccola)

Dalle 20:19:37 alle 20:25:38 28 righe alternate «AUDIO livello 45 dB (picco 50): alto: abbassalo un poco» e
«AUDIO livello 45 dB (picco 50): OK». La fascia cambia a 45 dB secchi, senza isteresi
(`widgets/mainwindow_nbmlayout.cpp:12450`): con la media a cavallo dei 45 dB colore e consiglio saltano.

Correzione proposta: isteresi di 1-2 dB (si entra in «alto» sopra 45, si torna «OK» sotto 43). Rischio nullo,
costo nullo.

### 5. Ingresso della scheda audio saturo — NON È UN DIFETTO (regolazione), più una proposta

«INGRESSO SATURO (voce 231)» alle 19:59:00 (7189 campioni), 20:04:00 (52398), 20:09:00 (21839), 20:14:00 (21256),
20:19:15 (46277), 20:24:30 (54245): ogni volta al primo momento utile, perché l'avviso esce al massimo ogni 5 minuti
(`widgets/NbmDecodiumIdeas.hpp:140`). Che saturi senza interruzione non si può provare, ma a ogni avviso consentito
c'era saturazione. IK3BNO tiene **Vol RX a -41 dB** (`NBM/RxGainDb: -41`), e in 17 m anche l'attenuazione per banda
a -13 dB: il programma abbassa un segnale che la scheda audio ha già tagliato. I campioni saturi si contano prima del
volume (`Audio/AudioDevice.hpp:69-71`), la spia AUDIO misura dopo (righe 73-74): in 20 m dice 45 dB, cioè circa 86 dB
prima del volume, vicino al fondo scala (circa 90).

Consiglio a IK3BNO: abbassare di circa 40 dB l'uscita audio del K4 (LINE OUT) o il livello di registrazione di
Windows e riportare Vol RX vicino a 0 dB.

Proposta (piccola): se nel periodo ci sono campioni saturi, la spia AUDIO diventa rossa «ingresso saturo: abbassa
la radio, non Vol RX». Rischio nullo, costo nullo (una lettura a fine periodo).

### 6. Hound acceso per 50 s con SuperFox — NON È UN DIFETTO

Alle 20:22:53 «OPZIONE Configuration/SpecialOpActivity: false -> true» e «SelectedActivity: 1 -> 7», spenta alle
20:23:43. Con SuperFox acceso nelle impostazioni (`SuperFox: true`), in Hound nei periodi :00/:30 gira solo il
decoder SuperFox (`lib/ft8_engine_kernel.f90:251`): nel periodo 20:23:00 zero decodifiche. D2UY usa il Fox classico:
per lui SuperFox va spento. Va detto a IK3BNO.

### 7. Errori nel caricamento dell'ADIF — GIÀ NOTA (voce 405 punto 3, da verificare)

19:58:56: «Registro: caricamento con errori ... 24860 record importati; 1 importati in parte; 0 record saltati»,
con «Lunghezza del campo ADIF illeggibile» alle righe 14497-14508 (prima di NAME), 16319 (GRIDSQUARE) e 23194-23209
(COMMENT). I contatti sono importati lo stesso. In REQUISITI è annotato, da verificare, solo il caso NAME
(«importazione di un ADIF grande con campi NAME di lunghezza sbagliata»); GRIDSQUARE e COMMENT sono nuovi. Nessun commit
dopo la 1.10.0 cambia la lettura (`logbook/` invariato). Serve vedere quelle righe del file di IK3BNO.

### 8. Fase tardiva: scartato un CQ vero — NON È UN DIFETTO

20:23:14, «scartata dal filtro anti-falsi (nominativo sconosciuto: EA5AYC): ... CQ EA5AYC IM98» (MSHV a -8 dB, beta8
a -4 dB). EA5AYC non è in CALL3 né in ALLCALL7: il filtro fa quello per cui è fatto (`widgets/mainwindow_late.cpp:545`).
È successo solo perché in quel periodo (Hound + SuperFox) il decoder principale non dava righe; dalle 20:23:44 EA5AYC
esce normale. Idea a bassa priorità: accettare anche i nominativi dell'elenco PSKReporter già scaricato per
l'AP-filtro.

### 9. Altre osservazioni — NON SONO DIFETTI

- ALC sempre 1000 (100 %) dal K4 a ogni TX, ma Vol TX fermo a 0 dB: il caso del Vol TX che cala col K4 è già
  corretto in rel1100 (voce 405, `widgets/NbmAlcGuard.hpp`), non ancora provato in aria col K4. Dubbio della
  verifica: la lettura «affidabile» (`NbmAlcGuard.hpp:37`) non torna mai falsa, quindi basta una sola lettura fra 1 e
  99 % (per esempio in salita) per riattivare gli abbassamenti per tutta la sessione. Da controllare nella prova.
- «Periodo perso» alle 19:58:55: primo periodo durante l'avvio, normale.
- Ogni tanto la fase finale dura 1,8-2,0 s invece di 0,2-0,6 s (20:07:45, 20:11:46, 20:16:45, 20:18:16, 20:19:45,
  20:21:15) col decoder al doppio della CPU; le righe RX escono comunque in tempo (xx:44,1). Da tenere d'occhio sui PC
  vecchi.
- 20:08:55: «T1 CALL3: aggiornamento via completa in 1951 ms ... motivo: riga non valida dopo i marcatori», poi
  rilettura di 1481 ms; la volta dopo (20:18:54) di nuovo via veloce. Si ripara da solo.
- Cursore Vol RX senza fumetto («Fumetti: 2 comandi visibili senza spiegazione: nbmRxGainSlider»): manca il
  `setToolTip` sul cursore (`widgets/mainwindow_nbmlayout.cpp:3293`), c'è solo sul valore. Cosmetico.

## Domande per IK3BNO

1. Fra le 20:04:46 e le 20:05:12 ha premuto Log QSO sette volte perché non vedeva niente? Con Log automatico acceso il
   QSO va nel log senza finestra. Nel log ora ci sono 8 QSO con D2UY su 17 m: vanno tolti i 6 delle 20:05 (rapporto
   -19 sbagliato) e deciso se tenere il secondo.
2. Alle 20:01:48 ha fatto doppio clic sulla riga «WD4OOZ <D2UY> -08» per registrare o confermare il QSO? Il doppio
   clic richiama la stazione.
3. Può abbassare l'audio del K4 verso il PC (o il livello di registrazione di Windows) e riportare Vol RX a 0 dB?
4. Con D2UY (Fox classico) in Hound serve SuperFox spento: lo sapeva?
5. Può mandare le righe 14497-14508, 16319 e 23194-23209 del suo file ADIF, o dire con quale programma sono state
   scritte?
