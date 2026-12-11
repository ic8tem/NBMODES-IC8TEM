---
title: "NBMODES-IC8TEM — Manuale d'uso"
subtitle: "Versione 1.5.0 · dicembre 2026"
lang: it
toc-title: "Indice"
---

# Che cos'è NBMODES

NBMODES-IC8TEM è un programma per i modi digitali dei radioamatori. Nasce da **WSJT-X 3.3.0-beta8** (K1JT e il gruppo WSJT) e ne conserva tutti i modi e i decoder. Ci aggiunge funzioni prese da **JTDX** e da **MSHV** (LZ2HV) e altre scritte apposta per l'attività VHF, meteor scatter, EME e DX in HF.

Il programma è pensato per **PC anche vecchi**: Windows 7, 4 GB di RAM e 2 core bastano. Ogni funzione pesante si regola da sola sulla potenza del PC, e le misure di RAM e CPU si vedono in **Aiuto › Risorse (RAM e CPU)…**.

In breve, rispetto a WSJT-X trovi:

- una finestra principale ridisegnata, con colonna di comandi a destra e disposizioni automatiche per gli schermi piccoli;
- la **fase tardiva** FT8/FT4, che rilegge ogni periodo con altri decoder e recupera i segnali più deboli;
- il **Multi Answer** di MSHV (più QSO insieme, messaggi composti) e la **Caccia W&P+**;
- i modi meteor scatter di MSHV (FSK441, JTMS, ISCAT, JT6M) e un **display MS** per i ping;
- chat KST, DX cluster, aircraft scatter, finestra EME, rotore, avvisi di apertura tropo/Es;
- sorgenti SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel) e l'**ascolto a banda larga** in HF;
- il **filtro a priori** che trattiene le decodifiche AP dubbie finché non sono confermate;
- aggiornamenti silenziosi, registro dettagliato e un pulsante per segnalare i problemi.

Questo manuale si apre anche dentro il programma: **Aiuto › Manuale NBMODES…** mostra una finestra con l'indice cliccabile, la ricerca (Ctrl+F) e il pulsante **Apri il PDF** per stamparlo.

> **Manuale dedicato al Wait and Pounce.** Il pulsante W&P, la scelta «CQ:», l'aggancio col tasto destro su Abilita TX, i Ricercati e la Caccia W&P+ sono spiegati passo per passo, con esempi e domande frequenti, nel **[Manuale Wait and Pounce](manual_wp-it.html)** (nel sorgente: `manual/manuale-wp-it.md` e `manual/NBMODES-manuale-wp-it.pdf`).

> **Nota sui nomi.** In questo manuale i comandi sono scritti come appaiono in italiano: *Menu › Sottomenu › Voce*. Se usi un'altra lingua i nomi cambiano ma la posizione resta la stessa. La lingua si sceglie in *Impostazioni › Generale › Lingua dell'interfaccia* (o con `--language <codice>`): 37 lingue (arabo, ebraico e urdu da destra a sinistra), con pulsanti e finestre standard di Qt (OK, Annulla, Sì/No) tradotti dove Qt li ha. In arabo, ceco, coreano, ebraico, greco, hindi, indonesiano, islandese, lituano, norvegese, olandese, rumeno, slovacco, thailandese e urdu per ora sono tradotti i menu principali e la vista compatta; il resto e il manuale restano in inglese.

# Novità della 1.7.0

- **Meno CPU a riposo**: il riquadro rosso degli avvisi non si ridisegna più di continuo; a riposo nbmodes scende da circa 57-81% di un core a meno dell'1% (FT8, FT4, MSK144, Q65). L'avvio del decoder aspetta fino a 30 s se il PC è carico.
- **Hound automatico**: con un Fox in banda NBMODES passa in Hound e torna all'FT8 normale dopo l'RR73; la coda del Fox si vede in «Code e liste».
- **Aggancio del nominativo**: tasto destro su «Abilita TX» col Nominativo DX compilato: appena quel nominativo viene decodificato (anche se i filtri lo nascondono) NBMODES lo chiama per la durata del watchdog TX, poi torna in attesa; un altro tasto destro annulla.
- **Wanted**: chiamata automatica al CQ dei nominativi della lista Ricercati.
- **Più risposte al CQ** senza Multi Answer: nuova scelta «CQ: DXCC+Dist».
- **Cursore Potenza via CAT** accanto a Vol TX, solo se la radio lo permette (scrive solo quando lo muovi).
- **Noise blanker «smart»** sul percorso SDR (File › Sorgente SDR), spento di serie.
- **TCI più robusto**: se il server cade, si riprova ogni 5 s e ci si ricollega da soli.
- **Nuovo DXCC / ATNO** dal log locale, con notifica di Windows senza suono (Impostazioni › Notifiche, spenta di serie).
- **Info nominativo** (Vista): paese, zone, distanza, QSO già fatti, «nuovo sulla banda».
- **«Mi chiama» nel riquadro TX** (Vista, spento di serie) e striscia «chi mi chiama» senza tagli.
- **Fumetti lunghi** che vanno a capo, in tutte le finestre.
- **Impostazioni** nello stile dei bozzetti, senza scorrimento orizzontale a 1366×768.
- **Lingue**: 8 lingue nuove (ceco, greco, coreano, lituano, norvegese, olandese, rumeno, slovacco; tradotti menu e vista compatta), pulsanti standard di Qt tradotti, stringhe rimaste in italiano portate in tutte le lingue.
- **Vista compatta**: due istanze a 1366×768 (altezza minima 622 px), fascia in alto che si adatta alla larghezza, Vol RX da −60 dB senza caselle numeriche.
- **FT8 a un thread** più leggero (salta la 3ª passata inutile, stesse decodifiche, 4-13% di CPU in meno); Airscatter con cache per locatore; FSK441 da file; avviso dell'orologio su due righe.

# Novità della 1.6.0

- **TX corretta già in aria** (voce 0): se la fase tardiva trova la risposta del DX mentre trasmetti, il messaggio cambia subito finché si è in tempo, altrimenti al periodo dopo.
- **Orologio** (voce 2): avviso in Attività di banda quando l'orologio del PC è fuori e correzione del DT.
- **Log al mio RR73** (voce 5): il QSO va nel log quando parte il mio RR73, senza doppioni.
- **«Chi mi chiama»** (voce 8) sempre visibile in Attività di banda, anche con i Filtri.
- **MSK144** (voce 9): interruttore «somma delle trame dentro il ping» nel menu Decodifica.
- **FSK441** (voce 10): auto-sequenza IARU come MSHV, rapporto dai ping, log a RRR + 73.
- **Bande** (voce 18): in *Impostazioni › Frequenze* si mostrano o nascondono le bande, come in MSHV.
- **Riconnessione automatica** (voce 31): CAT e scheda audio si ricollegano da soli ogni 5 s, senza finestre.
- **Pochi blocchi audio mancanti** (voce 55): il periodo FT8/FT4 si decodifica lo stesso, come in JTDX.
- **Azzeramento fittizio del log** (voce 56): verifica, data unica e fumetto in tutte le lingue.
- **Due istanze affiancate** (voce 60): vista compatta più bassa (circa 750 px) per due finestre una accanto all'altra a 1920×1080, con Multi Answer.
- **MSHV in parallelo** (voce 84, O9): uscita audio a None e controllo della copia prima dell'avvio; waterfall al 40% e margini a zero nella disposizione MSHV.
- **Vista JTDX**: CL, AutoTX e Tx/Rx Split; fasi 2 e 3 con i comandi che mancavano.
- **Filtri** (voce 86): tasto destro sul pulsante Filtri della compatta con le opzioni generali (solo LoTW, nascondi lavorati, gruppo di bande, solo nuovi); pulsante **Locatori e DXCC** accanto a Filtri; il DX in corso resta sempre visibile (O5).
- **Ripetizioni senza risposta** (O10): casella «poi CQ»; spenta di serie la TX si ferma.
- **Aggancio di un nominativo** (voce 90): scrivi il nominativo in **Nominativo DX** e fai tasto destro su **Abilita TX** (in tutte le viste): il pulsante prende un bordo arancione e in basso compare «In attesa di …». Appena quel nominativo viene decodificato come mittente, anche se i Filtri lo nascondono, la chiamata si prepara come col doppio clic e la TX parte, al massimo per il tempo del watchdog TX; senza risposta la TX si ferma e si torna in attesa. Se risponde il QSO prosegue con l'auto-sequenza normale. Si spegne col QSO nel log, con Arresta Tx o con un altro tasto destro; con Fox/Hound, Multi Answer o Caccia accesi non scatta.
- **Wait and Pounce e Locatori ovunque** (voce 99): il pulsante **W&P** (Wait and Pounce di WSJT-X: si arma e, appena la stazione scelta da «CQ:» chiama CQ, la si chiama) c'è in tutte le viste: nella vista normale accanto a **Caccia W&P+**, nella fascia in alto della compatta e della MSHV, nella griglia dei pulsanti della vista JTDX. Acceso è verde; è un solo comando, quindi è acceso o spento ovunque insieme. Si vede nei modi con la risposta automatica al CQ (FT8, FT4, FST4, Q65, MSK144 e i modi MS di MSHV, JT65, JT9), non in WSPR, FST4W, Echo e JT4. Serve «CQ:» diversa da Nessuna e **Impostazioni › Generale › Funzioni di attesa (Wait)** accesa. Prima W&P si accendeva solo col tasto destro su Abilita TX, che ora è l'aggancio (voce 90). Anche **Locatori e DXCC…** è in tutte le viste (nella JTDX come «DXCC…»). Nel menu **☰**, sotto In aria, ci sono **Wait and Pounce** (con la spunta) e **Locatori e DXCC…**; nella barra dei menu stanno in **Accessori › FT8/FT4** e **Accessori › Finestre**. Nel menu ci sono anche le caselle che prima stavano solo nella scheda Opzioni ascolto (prima «Decodifica») della vista normale: **Decodifica › Noise blanker NB2**, **Recupero del drift**, **Drift massimo cercato**, **AP storico**; **Strumenti › Filtri accesi** e **Lavorato = tutto il gruppo di bande**. I modi MS di MSHV (MSKMS, FSK441, JTMS, ISCAT, JT6M) ed EME sono anche in **Decodifica › Modo**, la durata di Accorda anche in **Strumenti › Potenza TX e ROS › Durata di Accorda**. **File › Log › Log…** apre la finestra Log. Elenco completo in `docs/MENU-VERIFICA-99.md`.
- **Collaudo di W&P e dell'aggancio** (voce 101): la scelta **«CQ:»** (chi chiamare fra quelli che fanno CQ) è anche nel menu, accanto a Wait and Pounce: **☰ › Risposta ai CQ (CQ:)** e **Accessori › FT8/FT4 › Risposta ai CQ (CQ:)**. Prima stava solo nella scheda a destra della vista normale e, nelle viste compatta, MSHV e JTDX, W&P e la risposta automatica ai CQ non scattavano mai. Se premi W&P con Abilita TX acceso resta spento e te lo dice (prima non diceva niente). Mentre l'aggancio del tasto destro su Abilita TX chiama il suo DX, le **ripetizioni senza risposta** (Impostazioni › Generale) non contano: la chiamata dura quanto il watchdog, come previsto. Tabella del collaudo in `docs/COLLAUDO-WP.md`.
- **Rispondi a tutti al mio CQ** (voce 133): nelle opzioni di **Caccia W&P+** (⚙) e nel menu (**☰** e **Accessori › FT8/FT4**) c'è la spunta **Quando chiamo CQ, rispondi a tutti (anche già a log, su questa o altre bande)**, spenta all'inizio. Accesa, chi risponde al tuo CQ viene servito anche se è già nel log su questa banda o su altre: la Caccia lo mette nella sua coda come gli altri che ti chiamano e i filtri «Nascondi/Ignora già lavorati» e «lavorati oggi» non scartano la sua risposta. Vale solo per chi risponde al tuo CQ: la caccia ai CQ degli altri non cambia. Spenta, tutto come prima.
- **Auto-sequenza** (O1/O2): a «MIOCALL DX R locatore» Tx4 risponde sempre RR73.
- **Vista compatta** (O3): niente riga colorata in cima per l'istanza senza nome; blocco al cambio di vista dimezzato.
- **Meteor scatter**: riconoscitore MS a priori (voce 23); righe sospette in grigio con ⚠ (voce 24).
- **Aggiornamenti** (voce 29): canale «sviluppo» per le build di sviluppo.
- **Traduzioni e manuale** (voci 14 e 46): stringhe nuove e manuale in 19 lingue.
- **Banco di fine progetto** (voce 48) e prefiltro Airscatter/KST (voce 19, spento di serie), in `docs/`.

# Novità della 1.5.0

- **Vista MSHV** (*Vista › Disposizione finestra › Vista MSHV*): finestra singola come MSHV, con il display MS dentro la finestra (periodo corrente e precedente, Tono/Contrasto, 2D/1D, D1/D2, Velocità, Inizio e Banda, Salva 1/Salva 2, ZAP, NB2), Attività di banda e Frequenza Rx affiancate. Si torna alla vista normale o compatta dalla stessa voce.
- **Icom LAN**: nuova radio «Icom LAN» in *Impostazioni › Radio*: CAT, PTT e audio a 48 kHz sul cavo di rete, senza scheda audio né cavo USB; utente e password nel portachiavi di sistema, modello riconosciuto da solo. *Ancora da collaudare con la radio vera.*
- **Finestra Filtri unica**: la linguetta Filtri di WSJT-X entra nella finestra Filtri di NBMODES; le parole chiave e i nominativi da nascondere stanno in un campo solo.
- **Meteor scatter**: «Grafico veloce» si chiama ora *Vista › Display meteor scatter*; il display non ingrandisce più il ping selezionato, ha il cursore «Livello della riga bianca» (±20 dB) e non ha più il pannello «Decodifiche dei ping». In MSK144/FSK441 il pulsante TX dice «TX 1st/odd» / «TX 2nd/even». La decodifica del clic sul display gira a parte e non blocca più la finestra.
- **MSK144**: ogni ping va subito ai decoder di WSJT-X e di MSHV e compare subito in Attività di banda; nei modi meteor scatter nessun filtro toglie righe; «Automatico» usa sempre tutti e due i decoder.
- **Chat KST nuova**: stanza a tendina, filtri per distanza, «Per me», «Solo QRV nel modo», «Nascondi lavorati»; messaggi in tabella a righe strette e pulsanti per DX call, Sked?, QRV qui, rotore, aircraft scatter.
- **Decodifiche come JTDX 2.2.160**: colori di serie presi da JTDX; nelle righe CQ/73 lo sfondo arriva fino al pallino; sulle righe colorate il testo è nero sugli sfondi chiari e bianco su quelli scuri, anche dopo il cambio di tema. Se un periodo non mostra nessuna riga, la sua riga grigia non resta: la sostituisce quella del periodo dopo.
- **Menu**: «FT8 Activity» senza il giorno; «Compensazione AGC FT8» subito sotto «Riduci decodifiche false»; i due benchmark in *Strumenti › Prove e confronti*; nomi dei temi tradotti; diciture italiane più chiare (Salva, Calibrazione, «Apri la cartella del log», «Log Fox», «elenco esclusi»).
- **Log verboso**: il file tiene solo l'ultimo giorno, il resto va nell'archivio (*File › Log verboso*).
- **EME e banco di prova**: Doppler confrontato con MSHV-IC8TEM e con un calcolo indipendente (NBMODES è giusto anche a 10 GHz); Q65-60D ed Echo provati con segnali simulati; confronto LDPC(128,90) e LDPC(174,91) in `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: resta solo il pacchetto x86_64.

# Novità della 1.4.1 e della 1.4.2

- **Decodifiche in stile JTDX**: il DT positivo e quello negativo stanno nella stessa colonna; il carattere col pallino LoTW va subito dopo la riga grigia del periodo; poi il paese e la sigla a priori (a1…a9, (L)). Una novità (DXCC, quadrato, prefisso, nominativo) colora lo sfondo di tutta la riga, in grassetto.
- **Vista compatta**: frequenza, orologio e «TX 00/30» solo nella fascia in alto; i sei pulsanti grandi in una griglia 2×3; Tx1–Tx6 stretti con Vol RX, AGC, Vol TX e livello in colonna alla loro destra; pulsante **Filtri** accanto a «TX 00/30» (clic = filtri accesi/spenti, verde = accesi; tasto destro = finestra dei filtri).
- **Vista normale**: quando non c'è posto accanto ai pulsanti grandi, i volumi vanno in colonna a destra di Tx1–Tx6. Pulsanti grandi più piccoli (10 pt) e margini laterali più stretti.
- **Tema «Malva»** in *Vista › Tema*.
- **Info nominativo** (*Vista › Info nominativo…*, come «Call Info» di WSJT-Z): finestra a parte che segue il Nominativo DX con DXCC, continente, zone CQ/ITU, distanza e azimut (dal locatore, altrimenti dal centro dell’entità di cty.dat) e i QSO già fatti col nominativo letti dal log; ciò che è nuovo è in grassetto. Il riquadro QRZ.com (nome, indirizzo, locatore, e-mail) usa l'accesso QRZ XML inserito col pulsante **Accesso QRZ.com…** della finestra (utente QRZ.com e password; serve un abbonamento XML a QRZ.com; la password resta nel portachiavi del sistema, mai nel file delle impostazioni; lasciarla vuota tiene quella salvata, **Togli accesso** la cancella): senza accesso dice «non configurato».
- **FT8 come JTDX 2.2.160**: compensazione AGC (*Decodifica › Compensazione AGC FT8*, spenta di serie: accenderla solo con l'AGC della radio acceso) e DT center automatico.
- **Multi Answer**: con più RR73 che slot si registrano solo i QSO il cui RR73 va davvero in aria.
- **CALL3.TXT**: un solo file con 1.324.009 nominativi (fonti scaricate, locatori fissi dai log di IC8TEM, vhf.csv, call3 di JTDX) e il cluster **DM4X** che corregge i locatori dichiarati dalle stazioni.
- **FT8 Activity**: giorno e orario in UTC, estratto ADIF da inviare a fine serata o alla chiusura, locatore dal confronto di più fonti (vedi il capitolo FT8 Activity).
- **Ascolto a banda larga**: il campo Frequenze accetta anche «7.074.000», «14074 kHz», «28.074FT4» e dice cosa non ha capito.
- **EME**: Tx Shift fino a ±999,999 MHz a passi di 1 kHz, con la frequenza di TX vera. Come in MSHV, con *Own Echo* il Tx Shift si aggiunge anche alla TX (RX = Sked + eco propria, TX = Sked + Tx Shift): in modo Echo l'eco cade comunque sul tono.
- **Linux**: pacchetti per Arch Linux ARM (aarch64) e Arch/Manjaro/EndeavourOS (x86_64), installatore (`sudo pacman -U …`) o archivio da usare senza installare (`./nbmodes.sh`).

# Installazione e primo avvio

## Installare

1. Avvia l'installatore `NBMODES-IC8TEM-…-win64.exe` e segui i passi. NBMODES si installa accanto a WSJT-X e JTDX senza toccarli: cartelle, impostazioni e log sono separati.
2. L'installatore non contiene l'API SDRplay né la DLL Icom per l'ExtIO: se ti servono, scaricale dai siti dei produttori.
**Linux** (Arch Linux, Manjaro, EndeavourOS x86_64 e Arch Linux ARM aarch64; *pacchetti preparati, ancora da collaudare*): installatore `sudo pacman -U nbmodes-ic8tem-…-<arch>.pkg.tar.zst` (tutto in `/opt/nbmodes-ic8tem` con Qt 5.15 e Hamlib 4.7 propri; avvio con `nbmodes` o dal menu) oppure archivio portatile `…-<arch>-portatile.tar.gz` da estrarre e avviare con `./nbmodes.sh` (le librerie di sistema necessarie sono in `LEGGIMI.txt`). Per il CAT sulla porta seriale l'utente va nel gruppo `uucp`.

3. Alla prima apertura parte il **collaudo automatico**: prova audio, CAT, decoder su file WAV di prova, cartelle e rete, e scrive l'esito nel registro dettagliato (righe `COLLAUDO`). Non trasmette mai.

## Primo avvio guidato

Al primo avvio una finestra ti propone, passo per passo:

- **importare le impostazioni** da WSJT-X, JTDX o MSHV (**File › Importa impostazioni da WSJT-X / JTDX / MSHV…**). I file degli altri programmi sono solo letti: vedi un'anteprima e le impostazioni valgono quando premi OK;
- **importare il log** da QLog, Log4OM, CQRLOG o da un file ADIF (**File › Log › Importa QSO**). Anche qui il log originale non viene toccato;
- controllare **nominativo, locatore e scheda audio**. Se la scheda audio non c'è, un avviso lo dice subito.

Per rifare tutto da capo c'è **File › Riconfigurazione guidata…**, che ripercorre gli stessi passi.

## Profili di stazione

Se usi più radio o più stazioni, ogni configurazione di WSJT-X è un **profilo**. Il menu **Profili** sulla barra le elenca: quella attiva è spuntata, le altre si attivano con un clic (radio, audio e tutte le impostazioni del profilo cambiano insieme).

# La finestra principale

## Le zone della finestra

- **Attività di banda** (a sinistra): tutte le decodifiche del periodo. In evidenza: nuovo DXCC o nuova banda, quadrato nuovo (sfondo della riga, in grassetto), utenti LoTW (pallino) e chi ti chiama (riga rossa; blu se è il DX del QSO in corso). Se la riga di chi ti chiama esce dalla vista (l'elenco scorre o lo stai rileggendo più in alto) o è nascosta da «solo CQ», resta in una striscia in cima ad Attività di banda per 4 periodi, al massimo le ultime 3 stazioni (sugli schermi piccoli non più di un terzo dell'elenco): la freccia dice se la riga è sopra (↑) o sotto (↓), «·» se non è scritta. Clic sulla striscia = la riga torna in vista; doppio clic = rispondi, come il doppio clic sul nominativo.
- **Frequenza Rx**: le righe della tua frequenza di ricezione e del QSO in corso.
- **Scheda dei comandi**: messaggi Tx1–Tx6, frequenza, orologio, pulsanti grandi (Abilita TX, Ferma TX, Monitor, Accorda), volumi RX e TX. Con **Vista › Chi mi chiama sotto il riquadro TX** (spenta di serie; anche col tasto destro su «TX 00/30») sotto l'orologio compaiono le righe di chi ti chiama nell'ultimo periodo decodificato, al massimo 3, rosse (blu se è il DX del QSO in corso): un clic su una riga = rispondi, come il doppio clic su quella riga in Attività di banda. Restano finché arriva il periodo dopo, o al massimo 2 periodi.
- **Colonna di destra**: le schede comprimibili **Stato**, **Code e liste**, **Opzioni ascolto** (filtri e la tendina **Decoder** con i decoder e il loro carico CPU) e FT8 Activity. Trascina la striscia sul bordo per allargarla o stringerla; doppio clic per tornare alla larghezza automatica.
- **Pillole dei modi e delle bande**: in alto oppure a destra in colonna (**Vista › Bande e modi a destra**). Con **Vista › Pulsanti dei modi e delle bande…** scegli quali pillole mostrare. Le bande si possono spegnere anche in **File › Impostazioni › Frequenze › Bande mostrate** (come in MSHV): è la stessa scelta, e una banda spenta sparisce anche dalla tendina delle bande della fascia compatta e dalla disposizione MSHV; le sue frequenze restano nell'elenco.

## Disposizione automatica e schermi piccoli

**Vista › Disposizione finestra** offre tre scelte:

- **Automatica**: NBMODES sceglie la disposizione in base a larghezza e altezza della finestra;
- **Attività di banda a tutta altezza**: decodifiche a sinistra per tutta l'altezza, comandi a destra;
- **Classica**: la disposizione di WSJT-X.

Se la disposizione scelta non entra nella finestra, NBMODES usa la più vicina che entra e lo scrive nel registro (riga «Disposizione finestra»).

### Vista compatta (due NBMODES affiancati)

**Vista › Vista compatta** (Ctrl+Maiusc+P) serve per tenere due NBMODES uno accanto all'altro su uno schermo 1920×1080, per esempio uno per radio. Al posto della barra dei menu e delle pillole c'è una sola riga:

- **☰** apre tutti i menu (anche con Ctrl+Maiusc+M);
- **W&P** (Wait and Pounce) e **Locatori e DXCC…**, gli stessi delle altre viste (voce 99);
- il **nome dell'istanza** (quello dato con `-r`, per esempio `nbmodes.exe -r "IC-9700"`) nel suo colore; il colore è anche il bordo in alto della riga e si cambia con **Vista › Colore dell'istanza…**;
- le tendine **Banda** e **Modo**, poi frequenza, ora UTC, periodo TX, livello audio e stato CAT.

L'Attività di banda prende tutta l'altezza a sinistra; a destra restano Frequenza Rx, la scheda dei comandi e sotto **Multi Answer** (spento: un riquadro piccolo con **Accendi**). Le schede Stato, Code e liste e Opzioni ascolto, la legenda e le pillole spariscono. In WSPR la colonna delle schede resta. Ripremi Ctrl+Maiusc+P per tornare alla finestra completa.

Sugli schermi più piccoli di 1600×900, in **Impostazioni › Generale › Schermo** c'è la voce **Schermo piccolo**: pulsanti e campi più sottili e carattere MS Shell Dlg 2 a 8 punti. Con **Automatico** la scelta la fa il programma all'avvio.

## Scheda Stato

La scheda **Stato** riassume a griglia: radio e CAT, TX, potenza e ROS, attività in corso, ultima trasmissione, Doppler, rete, audio, uso di RAM e CPU. Se la radio non risponde, se manca l'audio per più di 10 secondi o se il CAT perde risposte, l'avviso compare qui e non in un popup. Il CAT si ricollega da solo e la scheda audio si riavvia da sola, un tentativo ogni 5 secondi (mai mentre trasmetti): la riga Radio o Audio mostra il tentativo e quanto manca al prossimo, il registro tiene i primi tentativi e poi uno al minuto. Dopo un guasto del CAT la trasmissione resta spenta finché non la riabiliti; il collegamento «Impostazioni» nel riquadro rosso apre la scheda Radio.

## Orologio e periodo

- L'**orologio UTC** grande mostra anche lo scarto dal server NTP (di serie `pool.ntp.org`, si cambia col tasto destro). Oltre ±0,5 s diventa rosso.
- **Avviso dell'orologio** (testata di Attività di banda, accanto a «DT medio»; nessuna finestra che blocca): compare quando lo scarto NTP o il DT medio delle decodifiche FT8/FT4 (mediana degli ultimi 8 periodi con almeno 3 decodifiche, servono 3 periodi) supera ±0,5 s, oppure quando NTP supera ±1 s anche se il DT sembra buono. Dice «Orologio avanti/indietro … s (NTP o DT medio)» con il pulsante **Correggi**: NBMODES sposta i propri periodi (ricezione, trasmissione, ora UTC delle decodifiche, orologio grande) della correzione proposta, fino a ±3 s; l'orologio di Windows non si tocca. Si propone la misura NTP quando l'orologio è davvero fuori, altrimenti quella dal DT (per esempio ritardo della scheda audio). Con la correzione in uso resta «⏱ corretto … s» con **Togli**; la ✕ nasconde l'avviso finché la misura non cambia; col tasto destro «Correggi da solo». La correzione non si salva: all'avvio si riparte dall'orologio del PC. Meglio ancora tenere Windows sincronizzato (Meinberg NTP o simili).
- La **barra del periodo** è verde nel tuo periodo, grigia in ascolto e rossa mentre trasmetti.
- Il riquadro **TX 15/45** (o 00/30) dice in quale metà del minuto trasmetti.

## Frequenza: clic e rotella

Sulla frequenza (QRG) puoi:

- fare **clic sinistro su una cifra** per abbassarla e **clic destro** per alzarla, come in JTDX;
- usare la **rotella** del mouse senza cliccare: sopra una cifra cambia quella cifra, altrove sposta di ±1 kHz. La frequenza va alla radio 150 ms dopo l'ultimo scatto. Durante la trasmissione la rotella non fa nulla.

# Impostazioni

Si aprono con **File › Impostazioni...** o con **F2**. Se le apri durante la ricezione, l'apertura aspetta la fine del periodo: non perdi decodifiche. Sugli schermi piccoli la finestra resta dentro lo schermo e ogni pagina scorre.

Con un tema NBMODES (*Vista › Tema*) la finestra prende lo stile del resto del programma: linguette a pillola, riquadri come schede con gli angoli tondi e **OK** col colore del tema. Le impostazioni sono le stesse, negli stessi posti. Col tema «WSJT-X classico» la finestra resta com'era.

> **La rotella sui campi.** Una casella numerica o una tendina cambia valore con la rotella **solo dopo un clic sul campo**. Senza clic, la rotella fa scorrere la pagina: così non si cambia nulla per sbaglio.

## Radio (CAT)

- Scegli la radio, la porta e la velocità come in WSJT-X. Per le radio SDR c'è il **TCI** (ExpertSDR, SunSDR e compatibili), con audio RX e TX via TCI senza riavvio.
- Se il programma SDR chiude il TCI (o cade la rete), NBMODES riprova da solo ogni 5 s, senza finestre, e alla ripresa rimette audio e frequenza. Se il collegamento cade mentre trasmetti, la trasmissione si ferma e resta ferma finché non la riabiliti tu.
- **Consenti a NBMODES di regolare l'AGC** (Impostazioni › Radio, sotto il riquadro CAT, solo con il TCI; spenta di serie, proposta di IZ0JNY): NBMODES regola piano il guadagno di ricezione della radio (comando TCI `agc_gain`) perché il livello d'ingresso resti attorno a 30 dB sulla barretta del livello. Corregge solo in ricezione (i periodi con TX non contano), con isteresi (comincia oltre ±6 dB, smette entro ±3 dB), al massimo un passo di 3 dB ogni due periodi e mai più di 20 dB lontano dal valore trovato all'avvio; se un picco va in sovraccarico scende comunque. Se giri tu la manopola (o cambi il guadagno in ExpertSDR), NBMODES lascia il tuo valore e smette di regolare finché non spegni l'opzione o richiudi la radio. Spegnendo l'opzione o chiudendo la radio il guadagno torna com'era.
- **Cerca CAT**: se non sai quali impostazioni usare, la ricerca automatica prova porta, velocità, handshake e RTS. Non trasmette mai. Si avvia anche dal popup di errore della radio.
- **Split**: «Rig» o «Simula» (Fake It). Se ExpertSDR riaccende lo split da solo, NBMODES lo rispegne.
- **Offset dei transverter**: in **Impostazioni › Frequenze**, per ogni banda, con offset RX e TX separati (colonna *Offset TX*; vuota = come RX).
- Se una banda viene **rifiutata dalla radio** (per esempio i 144 MHz su un apparato solo HF), compare subito un avviso e la frequenza resta modificabile.
- **Errori isolati del CI-V** (IC-7300 e simili): Hamlib riprova tre volte prima di chiudere il controllo. Consiglio: *CI-V Transceive* spento e nessun altro programma sulla stessa porta CI-V.

### Più programmi sulla stessa radio

NBMODES offre un **server rigctld** (127.0.0.1:4532) e un **server TCI** (ws://127.0.0.1:41001) per gli altri programmi: **Strumenti › Server per altri programmi**. È meglio di un ripartitore di porte: se NBMODES vede risposte destinate a un altro programma sulla sua porta CAT, te lo segnala nella scheda Stato («CAT: risposte mancanti»).

### Yaesu FTX-1: MAIN e SUB con due NBMODES

Con lo Yaesu FTX-1 si possono seguire due bande insieme (ricevitore MAIN e SUB) con **due NBMODES**, uno per ricevitore. Serve il proxy **ftx1_rigwrap** di Takeshi Mishima, JK1VUZ (github.com/takeshi-mishima/ftx1_rigwrap): non fa parte di NBMODES, va scaricato e avviato a parte seguendo le sue istruzioni.

- Il proxy parla con la radio attraverso `rigctld` di Hamlib (modello 1051, porta COM «Enhanced», di solito sulla porta 4534) e offre due porte: una per MAIN (di solito 4535) e una per SUB (di solito 4536). Controlla i numeri nella guida del proxy.
- Avvia due istanze con nomi diversi: `nbmodes --rig-name=MAIN` e `nbmodes --rig-name=SUB` (ognuna ha impostazioni, log e cartelle sue).
- In ciascuna, **Impostazioni › Radio**: radio **Hamlib NET rigctl**, server `127.0.0.1:4535` (MAIN) oppure `127.0.0.1:4536` (SUB); PTT **CAT**; modo **Data/Pkt**; Split **Nessuno** o **Simula** (mai «Rig»).
- Trasmette solo l'istanza della banda operativa della radio; l'altra resta in ascolto. Non accendere Abilita TX in tutte e due.
- Audio: ogni istanza usa il suo canale; il proxy porta lo strumento `ftx1_audio_swap` e la guida spiega come dividere i canali con Equalizer APO.

## Audio

Come in WSJT-X. In più, nella scheda Stato una spia indica il livello di ingresso e la mancanza di audio. I volumi **Vol RX** e **Vol TX** sono nella fila dei pulsanti grandi; il valore in dB si può scrivere a mano.

**FlexRadio (DAX di SmartSDR).** Le schede DAX sono normali schede audio di Windows: si scelgono nello stesso elenco delle altre, con SmartSDR e DAX accesi. Se in *Impostazioni › Radio* hai scelto una radio Flex («FlexRadio 6xxx» o «FlexRadio SmartSDR Slice A…H»), sotto l'elenco compare il pulsante **Usa le DAX**, che mette in ingresso la «DAX RX» della tua slice (A = 1, B = 2 …) e in uscita la «DAX TX»; non cambia niente finché non lo premi, e si salva con **OK**. Il canale DAX che SmartSDR assegna alla slice deve essere quello della scheda «DAX RX», e le DAX non devono essere la scheda predefinita di Windows. Se il programma non trova le DAX, avviale e premi **Ricaricare**. *Ancora da collaudare con un Flex vero.*

Accanto a Vol TX compare il cursore **Potenza** (0–100 %) solo se la radio, collegata via CAT con Hamlib, permette di leggere e cambiare la potenza RF. All’apertura della radio NBMODES legge la potenza e la mostra; la cambia soltanto quando muovi il cursore (un solo comando quando il cursore si ferma) e poi rilegge il valore preso davvero dalla radio. Con le radio che non la offrono (o con CAT «None», OmniRig, TCI) il cursore resta nascosto.

## Generale: auto-sequenza

- **Watchdog TX**: minuti di trasmissione senza intervento dopo i quali la TX si ferma. Lo stesso valore è anche nella finestra principale.
- **Ripetizioni senza risposta** e **poi CQ**: dopo quante trasmissioni dello stesso messaggio senza risposta l'auto-sequenza si arrende (4 di serie, 0 = mai). Con *poi CQ* spento (di serie) la TX si ferma (Abilita TX spento, il nominativo DX resta); con *poi CQ* acceso si cancella il DX e si torna al CQ. Vale con *Auto Seq* acceso, non con Multi Answer, Fox/Hound e contest.
- **MS: rinuncia dopo**: nei QSO random in meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), con Auto acceso, dopo quanti minuti senza un ping della stazione che chiami si torna al CQ (10 di serie, 0 = mai).
- **Filtro del log** (sotto i dati della stazione): «Usa il nominativo attuale» e «Filtra il log a partire da data/ora». Servono a contare come «già lavorati» solo i QSO giusti.

## Registro e LoTW

Utenti LoTW: un nominativo conta come utente LoTW se ha caricato da meno di N giorni **oppure** dopo una data scelta («oppure caricato dal»). Il segno LoTW a fine riga si accende in **Vista › Aspetto**.

# Decodifica

## FT8 e FT4 in tre tempi

NBMODES decodifica ogni periodo FT8 in tre momenti:

1. **decodifiche anticipate** a circa 11,8 e 13,5 s, per vedere subito i segnali forti;
2. **decodifica finale** a circa 14,7 s, quella che guida l'auto-sequenza;
3. **fase tardiva** (*Decodifica › Fase tardiva FT8/FT4 (3ª decodifica: beta8, MSHV, Decodium)*): durante il periodo successivo, in un processo separato, lo stesso audio viene riletto dal decoder beta8, da MSHV e da Decodium. Le righe trovate così hanno **(L)** nella colonna delle annotazioni e passano da un filtro contro i falsi (formato, ALLCALL7/CALL3, nominativi sentiti nell'ultima ora).

La fase tardiva è **automatica**: si spegne da sola se la decodifica finale arriva tardi o il PC è al limite, e si riaccende quando torna in tempo. Le righe `FASE TARDIVA` nel registro dicono cosa ha fatto. Sulle prove ha dato circa il 4% di righe in più in FT8.

Il decoder FT8 a un thread (quello senza multithread e quello della fase tardiva) salta la terza passata quando la seconda non ha trovato niente di nuovo: le righe sono le stesse, il PC lavora dal 4 al 13% in meno.

Le righe tardive si possono cliccare come le altre. Se una tardiva è una risposta per te e arriva **entro 3 secondi** dall'inizio del periodo (1,8 s in FT4), il Multi Answer risponde subito in questo periodo.

> Su Windows 7 Decodium non parte (richiede Qt6): la fase tardiva continua con beta8 e MSHV.

**Audio perso** (come JTDX): se al periodo FT8/FT4 mancano pochi blocchi audio (fino a 6 su 52 in FT8, persi dalla scheda audio, dall'USB o dal PC impegnato) la decodifica parte lo stesso, con i blocchi mancanti riempiti di silenzio, e la barra di stato lo dice; con più blocchi mancanti il periodo non si decodifica e compare l'avviso «Audio perso». Nel registro: `Decodifica con N/52 blocchi audio`.

## PC lenti: riduzione dei candidati

Se la decodifica non sta nel tempo, NBMODES la alleggerisce a gradini (**Decodifica › Potenza del PC**):

1. prima riduce i candidati FT8 al 60%, 40% e 25%, senza perdere righe;
2. poi abbassa sensibilità e cicli, solo se serve ancora.

Con **Riduzione dei candidati FT8: Automatica** fa tutto da solo; puoi anche fissarla o spegnerla. Le righe `NBM decode load level` nel registro dicono a che gradino sei.

## Drift (da 144 MHz)

Sulle bande VHF e superiori, quando il DX (o un segnale vicino alla tua frequenza RX) non viene decodificato, NBMODES cerca un **drift lineare** fino a ±5 Hz/s (regolabile da ±2 a ±6 in **Decodifica › Drift massimo cercato**), lo corregge e riprova. Le righe recuperate così finiscono con **d**. Metodo MadModem di IZ6NNH.

## Decodifiche a priori (AP) e filtro a priori

Le decodifiche a priori (segnate a1…a9, q1…q3) sono le più deboli ma anche le più a rischio di errore. Il **filtro a priori** (**Vista › Benchmark a priori**):

- trattiene le decodifiche AP più deboli della soglia (di serie −22 dB) e le scrive solo in ALL.TXT;
- le mostra con la marca **[PSK]** quando il mittente risulta attivo su PSK Reporter negli ultimi 5 minuti, o **[RIP]** quando lo stesso messaggio torna in un periodo successivo;
- mostra **sempre subito** i messaggi per te della stazione con cui sei in QSO;
- la stessa risposta di PSK Reporter (nessuna richiesta in più) conferma anche le a priori della **banda larga** (prima solo la ripetizione) e le righe deboli della **fase tardiva** (≤ −20 dB), sempre e solo come conferma: un mittente assente non viene mai scartato per questo. Con `--test-mode` il programma non invia spot a PSK Reporter.

Da 50 MHz in su il filtro è spento di serie (casella «Anche dai 50 MHz in su»). La finestra Benchmark mostra le statistiche e permette di mostrare a mano le righe trattenute (marca **[MAN]**, mai passate all'auto-sequenza) o di fidarsi di un mittente per la sessione.

## Rumore e disturbi

- **NB2** (FT8, «con e senza»): una passata con il noise blanker e una senza.
- **AGC −60 dB**: se la radio non lascia cambiare l'AGC via CAT, c'è un'attenuazione RX software regolabile per banda.

# Colori, notifiche e filtri

## Colori delle righe

I colori seguono JTDX: **il colore riguarda sempre l'intera riga**.

- Il **testo** dice il tipo di messaggio: CQ nero, messaggi per te rossi in grassetto, righe del tuo DX con altri in grigio.
- Lo **sfondo** dice cosa è nuovo: DXCC, quadrato, prefisso, nominativo, anche «sulla banda» o «nel gruppo di bande».
- **Già lavorato**: barrato.
- I colori valgono solo per le righe da lavorare (CQ, 73, chi ti chiama), per evitare l'«arlecchino».

Ordine di priorità e colori si cambiano in **Impostazioni › Colori**, per tutte le bande o per gruppi (HF, VHF, UHF, Up).

### Tema scuro: righe grigie e righe in grassetto

Nei temi scuri il testo normale è quasi bianco, per cui il grigio e il grassetto si notano di più che col tema chiaro. Non sono difetti: dicono che cosa è la riga.

- **Grigio** (colore «altri messaggi standard», #9eb3a9 di serie nel tema scuro, si cambia in Impostazioni › Notifiche):
  - il **tuo DX** (il nominativo nel campo DX) sta facendo QSO con un'altra stazione: le sue righe vanno in grigio, così vedi che è occupato e che non sono da cliccare;
  - con **«colora ogni riga»** acceso, tutte le righe di QSO fra altri (rapporti, R-xx, RR73) che non sono CQ o 73;
  - le **decodifiche incerte** (a priori con «?»), nel colore «incerto».
- **Grassetto**:
  - i messaggi **per te** (il tuo nominativo per primo), nel colore «mio nominativo» (verde chiaro nel tema scuro, rosso scuro nel tema chiaro), come in JTDX;
  - le righe che portano una **novità** (DXCC, quadrato, prefisso o nominativo nuovi): tutta la riga ha lo sfondo del colore della novità.

Le righe CQ e 73 hanno il testo «CQ» (quasi bianco nel tema scuro, nero nel tema chiaro) e lo sfondo della novità, se c'è.


## Lavorato per gruppo di bande

Nella scheda Filtri, **«Lavorato = tutto il gruppo di bande»**: un nominativo lavorato su una banda del gruppo (HF 1,8–28 MHz, oppure da 50 MHz in su) conta come lavorato su tutte. Da 50 MHz in su un DXCC o un quadrato nuovo sulla banda resta comunque da lavorare.

## Notifiche

**Impostazioni › Notifiche** ha le quattro voci di JTDX: altri messaggi standard, RR73/73, testo e sfondo invertiti, e i **segni** (rosso/blu, nascondi il carattere AP). Gli **avvisi sonori** sono spenti per scelta.

**Notifica del desktop per i DXCC** (spenta di serie): accendi «Desktop notification: new DXCC (ATNO)» e, se vuoi, «… DXCC new on the band». Quando in Attività di banda compare una stazione di un paese mai lavorato nel log, o mai lavorato sulla banda in uso, arriva una notifica di Windows **senza suono** e un messaggio nella barra di stato, con lo stato del paese preso dal log: bande lavorate e se è confermato su LoTW. La riga ha il colore «DXCC nuovo» / «DXCC nuovo sulla banda». Lo stesso paese sulla stessa banda si annuncia una volta ogni 10 minuti. Tutto viene dal log del PC: niente Club Log, niente rete.

## Filtri

- **Strumenti › Filtri: DXCC, quadrati, continenti…**: continenti come pillole, DXCC e quadrati da mostrare o nascondere, «solo nuovi» e la pillola **nascondi il mio continente** (preso dal tuo nominativo, come in JTDX). Le righe filtrate restano in ALL.TXT; **le righe per te passano sempre**.
- **Filtri dei messaggi** (come JTDX): nascondi messaggi liberi, di contest e di telemetria.
- **Solo stazioni LoTW** e **Nascondi chi non usa LoTW**.
- **Filtri UDP**: verso JTAlert, GridTracker e simili vanno solo i CQ e i messaggi per te, mai le decodifiche incerte.

# Fare un QSO

## Doppio clic e messaggio di partenza

Un **doppio clic** su una decodifica prepara il QSO. Puoi scegliere se iniziare con **Tx1** (nominativi e locatore) o direttamente con il **rapporto** (Tx2). Con il **clic destro** su una riga scegli «Chiama con il locatore (Tx1)» o «Chiama col rapporto (Tx2)» solo per quel QSO.

Con nominativi composti o non standard il Tx1 è obbligatorio. In Fox/Hound decide il doppio clic; con Multi Answer acceso il doppio clic mette la stazione in coda.

## Auto-sequenza

- Funziona come in WSJT-X, più la regola di JTDX: se chi chiami non risponde e risponde una stazione chiamata negli ultimi 2 minuti, l'auto-sequenza **la segue** (righe `W2` nel registro). Non vale sotto il Multi Answer a slot.
- La TX non parte se è troppo tardi: in FT8 entro 4,5 s dall'inizio del periodo, in FT4 entro 1,8 s. Oltre, il messaggio tagliato non si decodificherebbe più.
- **Quando parte il tuo RR73** il QSO va subito nel log, senza aspettare il 73 dell'altro e senza la finestra di conferma (come il Fox), anche con «Chiedi di registrare il QSO» e «Registra automaticamente» spenti. Con 73 o RRR resta come in WSJT-X. Fox, Hound e NCCC Sprint registrano come prima.
- **Niente doppio log**: lo stesso nominativo sulla stessa banda e nello stesso modo si registra in automatico una volta sola in 10 minuti (riga «gia' registrato da meno di 10 minuti» nel registro). Il pulsante **Log QSO** registra sempre.
- **CQ: DXCC+Dist** (menu delle risposte al CQ): se più stazioni rispondono al tuo CQ nello stesso periodo, l'auto-sequenza sceglie prima un DXCC nuovo, poi un DXCC nuovo sulla banda, poi un nominativo non ancora lavorato sulla banda; a parità il più lontano. Con il Multi Answer acceso vale come *CQ: First* (decide il Multi Answer).
- Il QSO si registra nel log come in WSJT-X. Con il Multi Answer lo stesso nominativo non si registra due volte in 10 minuti.

## Ricercati e DXpedition

**Accessori › FT8/FT4 › Elenchi Ricercati (W&P) e DXpedition…**: nominativi, prefissi (con `*`), entità DXCC e locatori. Le righe che corrispondono hanno il loro colore. Quando registri un QSO con un ricercato, la voce si toglie da sola dall'elenco.

Con la casella **Chiama da solo un Ricercato quando fa CQ** (spenta all'inizio) NBMODES risponde da solo al CQ di un ricercato, come l'autocall di JTDX: solo in FT8/FT4, solo con **Abilita TX** già acceso (non la accende mai), senza QSO in corso e con Caccia W&P+ e Multi Answer spente. I CQ diretti (CQ DX, CQ NA…) si rispettano; chi è già lavorato sulla banda non si chiama. Se non risponde (o risponde a un altro) lo lascia, torna al CQ e non lo richiama per 10 minuti.
**Hound automatico** (menu **Modo**, acceso di serie): in FT8 normale, quando si decodifica il Fox di una DXpedition (messaggi composti «RR73;» in due periodi), NBMODES passa in Hound senza cambiare la frequenza della radio e mette la frequenza Rx sul Fox; il TX resta spento (doppio clic sul Fox per chiamarlo). Finché sei in Hound, nel riquadro **Code e liste** (nella vista compatta sotto l'orologio) compare la **coda del Fox** stimata: chi lo chiama nell'ultimo minuto, il tuo posto, i QSO al minuto e l'attesa. Finito il QSO (RR73 dal Fox) o quando il Fox non si sente per 5 minuti torna da solo all'FT8 normale con le frequenze Tx/Rx di prima. Non passa se stai lavorando un'altra stazione o hai il TX acceso; se togli l'Hound a mano non ci riprova per 30 minuti. Senza il tuo nominativo nelle Impostazioni non parte. Il SuperFox in FT8 normale non si decodifica: per lui l'Hound si accende a mano.

# Multi Answer

Il **Multi Answer** (dal programma MSHV di LZ2HV) risponde a più stazioni: in fila una dopo l'altra oppure insieme, in **slot simultanei** come il Fox di WSJT-X. Si accende da **Accessori › FT8/FT4 › Multi Answer**; le opzioni sono in **Opzioni Multi Answer…**.

## La coda

Chi ti chiama entra in una coda, ordinata così:

1. le stazioni con **«Rispondi subito»** (tasto destro su una riga);
2. chi è **a metà QSO** (ti ha già mandato R+rapporto o RRR);
3. poi secondo la scelta: novità (DXCC, quadrato), la più lontana, la più forte o l'ordine di arrivo.

I già lavorati si saltano. Doppio clic su una riga = in coda; Ctrl+clic = toglila. Se clicchi una stazione che non stava chiamando te, il QSO parte dal Tx1.

## Slot simultanei e messaggi composti

- Con più slot, i segnali sono sommati a 60 Hz di distanza, come il Fox. A due stazioni si risponde insieme con il messaggio composto **SMSG** («C1 RR73; C2 <MIO> rapporto»), solo con nominativi standard.
- I nominativi composti o non standard si mandano fra **< >** come fa WSJT-X.
- Con meno QSO che slot, un **slot libero chiama CQ** (come MSHV).
- Le tacche di slot e coda si vedono sullo spettro.

## Limiti e sblocco

Senza sblocco, più slot sono permessi solo in HF a oltre 4 kHz dalle frequenze standard. In VHF (≥ 50 MHz), vicino alle frequenze standard e con FT8 Activity resta **1 slot**. La casella **Sblocca** (come MSHV-IC8TEM) toglie questi limiti: usala con giudizio.

## Fase tardiva e Multi Answer

- Una chiamata trovata dalla fase tardiva entro 3 s, con la coda vuota, ha risposta subito nello stesso periodo.
- Le decodifiche lente di periodi già passati vanno **sempre in coda** per il periodo dopo.
- Il Multi Answer si ferma solo con Ferma TX, il watchdog o un errore. Ogni scelta è nel registro (righe `MULTI ANSWER`).

# Caccia W&P+

> Tutto il Wait and Pounce (pulsante W&P, «CQ:», aggancio, Ricercati e Caccia W&P+) è nel **[Manuale Wait and Pounce](manual_wp-it.html)**.

La **Caccia W&P+** (dai fork di WSJT-Z) cerca e chiama da sola le stazioni interessanti. Si accende col pulsante **Caccia W&P+** nella scheda QSO; il pulsante ⚙ apre le opzioni.

- **Coda di priorità**: Ctrl+doppio clic su una riga (▶ n a fine riga).
- **Scelta del prossimo**: nuovo DXCC, quadrato o banda, con SNR, LoTW, continente («fuori dal proprio continente») o «il più lontano»; prima chi ti riceve su PSK Reporter (📶).
- **Pounce**: fino a 8 chiamate a una stazione, poi passa oltre; mai due volte la stessa sulla banda.
- **Auto CQ**, **Auto Answer** (chi risponde al tuo CQ viene subito dopo la coda), alternanza, limite di QSO, ascolto senza TX, RR73 rapido, stop per inattività.

Caccia e Multi Answer **non funzionano insieme**: accenderne uno spegne l'altro. Anche FT8 Activity spegne la Caccia. Ogni scelta è nel registro (righe `CACCIA`).

# FT8 Activity del mercoledì

Per la serata di **ft8activity.it**: **Accessori › FT8/FT4 › Wednesday FT8 Activity**.

- All'accensione scegli l'**ora d'inizio della serata**: i QSO precedenti non contano come già lavorati. Il log non viene modificato.
- Un solo slot, niente SMSG. Il tabellone conta QSO, moltiplicatori (quadrati a 4 caratteri) e punteggio.
- All'attivazione NBMODES controlla **CALL3.TXT** e avvia tutti gli aggiornamenti (LoTW, CALL3, locatori mancanti da G7VRD) con un riepilogo.
- **Giorno e orario** (*Opzioni FT8 Activity…*): consigliato sempre **mercoledì 17:00–21:00 UTC**, che è anche l'impostazione di serie; si possono scegliere altri giorni e orari, sempre in UTC. Se all'avvio è accesa ma non è il giorno scelto, resta spenta per quel giorno e torna da sola la volta dopo.
- **Estratto ADIF da inviare**: a fine orario compare il riassunto della serata con la domanda «Vuoi l'estratto ADIF del log da inviare?»; la stessa domanda è una casella del popup di chiusura del programma. Rispondendo sì scegli dove salvarlo (`FT8Activity_<data>_<nominativo>.adi`) e il file si apre. Con «Ferma FT8 Activity da sola a fine orario» si ferma anche il tabellone.
- **Locatore del QSO**: con l'attività accesa il locatore registrato viene dal confronto delle fonti, in quest'ordine: decodifiche, chat ON4KST (se sei collegato), PSK Reporter, cluster DM4X. Una fonte più bassa può solo precisare il locatore a 6 caratteri nello stesso quadrato. Il confronto è nel registro dettagliato (righe «FT8 Activity, locatore»).

# Meteor scatter

## MSK144

- **Periodo T/R per banda**: 30 s in 2 m, 15 s in 6 e 4 m (regolabile). I messaggi corti **Sh** sono spenti di serie. **F Tol** di serie al massimo (500 Hz).
- **Tutti i ping**: ogni ping con il suo SNR, come MSHV.
- **Decoder MSK144** (*Decodifica › Decoder MSK144*): **Automatico** (di serie) usa sempre WSJT-X e MSHV insieme, anche sui PC lenti (la riga «Decoder MSK144» nel registro dice solo se il PC è giudicato lento); si può anche scegliere WSJT-X + MSHV, solo WSJT-X o solo MSHV. Con tutti e due le righe sono marcate **(W)**, **(M)** o **(WM)** se le trovano entrambi. I dB di MSHV sono riportati sulla scala di WSJT-X.
- **File WAV**: con «Salva le decodificate» un WAV corto per ogni ping decodificato (0,5 s prima e 1,5 s dopo), non il periodo intero.
- **ZAP e NB2**: tolgono portanti fisse e impulsi brevi senza toccare i ping.
- Nei modi MS l'**AGC va spento**: NBMODES lo chiede con un popup e lo spegne via CAT quando può.
- **RX in un solo periodo** (MSK144 e FSK441, accanto a «TX 1st/odd» in tutte le viste): **RX: entrambi i periodi** (di serie), **solo 1° (dispari)** o **solo 2° (pari)**. Serve nelle zone affollate, contro le stazioni forti non desiderate. Nel periodo escluso non si decodifica niente (tempo reale, ping automatici, fine periodo di MSHV) e niente arriva in Attività di banda; il display MS lo mostra velato di grigio con «RX escluso», e un **clic** sul display lo decodifica lo stesso. Con **Abilita TX** acceso la scelta non vale: decide la sequenza e il periodo del corrispondente si riceve sempre. La scelta è salvata per modo e, quando è attiva, il controllo è color ambra. Nel registro: «RX periodo escluso … saltato».

## Display MS

Nei modi meteor scatter si apre il **display MS** (al posto del Grafico veloce di WSJT-X):

- ingrandimento del ping e periodo intero con waterfall e curva di potenza;
- linee rosse sulle decodifiche ed **elenco di tutti i ping del periodo**, anche quelli non decodificati (riga grigia con «—»): **doppio clic** su un ping non decodificato = lo decodifica, tasto destro = finestra stretta o doppia;
- sotto l'elenco la **statistica della sessione**: periodi con ping, ping trovati e decodificati (%), righe, durata media e massima, miglior segnale;
- **clic sinistro** su un ping = decodifica stretta, **clic destro** = decodifica più larga, sempre alla profondità massima;
- casella **Auto (rete neurale)**: una piccola rete riconosce meteore, aerei, scintille e portanti e sceglie da sola le zone da ridecodificare, con una frazione della CPU.

## FSK441, JTMS, ISCAT, JT6M, FSK315 e MSKMS

Questi modi usano i **decoder e i generatori di MSHV** dentro NBMODES, in ricezione e trasmissione. Il modo si sceglie nel display MS. Le righe vanno in Attività di banda e in ALL.TXT col nome del modo. Il decoder di MSHV mostra già tutti i ping.

**Secondo decoder FSK441 (N)**, opzionale e spento di serie: casella **2° decoder (N)** nella riga FSK441 del display MS, oppure **Impostazioni › Generale › Secondo decoder FSK441 (N), opzionale** (le due caselle sono la stessa impostazione). Lavora dopo MSHV sullo stesso audio, cerca i ping solo sui 4 toni e scarta gli impulsi; le righe che trova solo lui escono con **(N)** nella colonna delle annotazioni, quelle già date da MSHV non si ripetono. Le righe (N) si mostrano e vanno nel registro, ma non fanno avanzare l'auto-sequenza e non contano come DX sentito. CPU: circa 20 ms per periodo da 30 s su un PC recente. Nel registro verboso: «FSK441-N periodo …: righe MSHV x, righe N y (nuove z, doppioni w)».

**No impulsi** (riga FSK441 del display MS, acceso di serie): i clic a larga banda più corti di circa 25 ms e senza i 4 toni FSK441 si scartano prima della decodifica, in MSHV e in N. Nel registro: «IMPULSO SCARTATO».

## Hot spot

Sulle righe dei modi MS compaiono gli **angoli degli hot spot** A e B (azimut diretto ± δ, tabella AMS), come in MSHV.

# EME

> **Q65 e JT65 sono spenti di serie** (dalla 1.9.0): non sono ancora stati collaudati in aria con NBMODES. Le voci si vedono, con un lucchetto e in grigio; al clic una finestra spiega perché e offre **Abilita comunque (sperimentale)**. Lo sblocco resta salvato e si toglie o rimette in *Impostazioni › Generale › Modi non ancora collaudati in aria*. Se all'avvio il modo salvato è bloccato, NBMODES parte in FT8. Le prove in aria sono benvenute: scrivi a ic8tem@gmail.com o sostieni il progetto su [Ko-fi](https://ko-fi.com/ic8tem).

- **Q65 Pile-up** (*Decodifica › Q65 Pile-up (DXpedition EME)*): elenco dei chiamanti nella scheda Q65, clic = chiama, # = ti ha copiato, FTOL multiplo.
- **Finestra EME…** (*Accessori › EME*): tabella degli spot VHF+ con azimut ed elevazione della Luna per te e per il DX, Dgrd e il segno ✓ quando la Luna è visibile da entrambi. Doppio clic = DX call.
- **Apri la chat EME (emechat.com)**: si apre nel browser esterno (Edge). Se Edge o WebView2 hanno problemi, c'è **Ripara Edge / WebView2…**.
- **Temperature di rumore EME…**: la temperatura di rumore del ricevitore per banda, usata nel calcolo del Dgrd.

# VHF: tropo, aerei, chat e rotore

## Aircraft scatter

**Accessori › Aircraft scatter**: da 144 MHz in su, con il locatore del DX, NBMODES legge le posizioni degli aerei (airplanes.live, OpenSky come riserva) e ti avvisa quando un aereo attraversa il volume comune. Il popup mostra aereo, quota (FL e metri), inizio e durata della finestra e il Doppler. Le opzioni escludono gli aerei sotto il tuo orizzonte e quelli con un angolo di arrivo troppo alto; puoi mandare le finestre al DX via KST.

## Chat KST

**Accessori › Chat & Cluster › Chat KST…**: client ON4KST su tre pannelli (messaggi, stazioni, scrittura), con distanza e azimut di ogni stazione, pallino aereo (viola = adesso, rosso = entro 3 minuti) e quadrato verde se la stazione è confermata su PSK Reporter. La password resta solo nel portachiavi di Windows. In 160/80 m usa la stanza Low Band.

## DX cluster

**Accessori › Chat & Cluster › DX cluster…**: finestra con filtri per banda e modo; clic = QSY e DX call, doppio clic = chiamata. Dal tasto destro su una decodifica puoi mandare uno spot al cluster o su DXSummit (sempre con conferma).

**Cluster DM4X** (dm4x.ddns.net:8500, spot di PSK Reporter): si collega da solo quando la sottolineatura PSK Reporter è accesa, col tuo nominativo e «-7». Chi ti spotta viene sottolineato in giallo subito, per 30 minuti; il locatore a 6 caratteri dichiarato da chi spotta corregge CALL3.TXT. Collegamento atteso fino a 60 s, nuovi tentativi da 60 s in su.

## Chi mi sente e avviso tropo/Es

- **Accessori › Finestre › Chi mi ascolta (PSK Reporter)…**: paese, stazioni, distanza, SNR e azimut dell'ultima mezz'ora.
- **Avviso tropo/Es**: se nelle tue decodifiche compaiono distanze oltre 800 km in 2 m o oltre 1500 km in 6 m, NBMODES avvisa con direzione e stazioni. Usa solo le tue decodifiche, senza rete.

## Rotore

**Strumenti › Rotore (rotctld)…**: con il server rotctld di Hamlib, il doppio clic su una decodifica gira l'antenna verso il DX; un avviso dice quando il DX è fuori dal lobo. Per l'aircraft scatter c'è anche PstRotator via UDP (porta 12040).

**File di stato per i programmi del rotore (YA-ROT e simili)**: NBMODES scrive `nbmodes_status.txt` e, uguale, `wsjtx_status.txt` nella cartella temporanea dell'istanza: `%TEMP%\NBMODES-IC8TEM` (es. `C:\Users\<utente>\AppData\Local\Temp\NBMODES-IC8TEM`; con più istanze, avviate con `--rig-name=<nome>`, `%TEMP%\NBMODES-IC8TEM - <nome>`). Non è la cartella di **File › Apri la cartella del log**; la cartella si cancella alla chiusura del programma. Una sola riga, campi separati da `;`, come `mshv_status.txt` di MSHV: frequenza RX in MHz col punto; modo; nominativo DX; rapporto; modo TX; locatore DX (`n/a` se manca), es. `144.174;FT8;IK0ABC;-15;FT8;JN61`. Il file si aggiorna appena cambiano frequenza, modo, rapporto, nominativo o locatore DX, ed è sostituito in un colpo solo: chi lo legge non lo trova mai a metà.

# Satelliti e crossband

**Strumenti › Crossband RX/TX (satelliti, split)...** serve quando ricevi e trasmetti su bande diverse:

- **QO-100** (FT8/FT4, non invertente);
- **RS-44** (invertente: la salita va in LSB);
- **160 m Asia** (split 1840/1908 kHz);
- una **coppia personale**.

Come funziona:

1. Serve **Operazione in Split «Rig» o «Simula»**: RX e TX vanno alla radio separatamente.
2. Gli oscillatori di transverter, upconverter o LNB vanno in **Impostazioni › Frequenze**: offset RX sulla banda di discesa, offset TX sulla banda di salita.
3. La coppia è attiva solo quando il dial RX è vicino alla sua frequenza. Sotto la frequenza compare «⇄ TX … MHz» (arancione se la TX sarebbe rifiutata).
4. La **trasmissione non è mai automatica** ed è rifiutata se la radio non è sulla frequenza TX calcolata o se la salita è fuori dal trasponder.
5. Il QSO va nel log come lo vuole LoTW: salita in FREQ/BAND, discesa in FREQ_RX/BAND_RX, PROP_MODE SAT e SAT_NAME.

La **correzione RX** compensa la deriva dell'LNB di QO-100: regolala finché il beacon cade dove deve.

# SDR e ascolto a banda larga

## Sorgenti SDR

**File › Sorgente SDR in ricezione…** collega un SDR al posto (o accanto) all'audio della radio:

- **SDRplay** (RSP1 e famiglia) con l'API di SDRplay installata a parte;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** di HDSDR, compresa l'uscita I/Q dell'IC-7610 con la DLL Icom;
- **RTL-SDR via rete (rtl_tcp)**: indirizzo e opzioni nel campo «File o DLL», per esempio `192.168.1.20:1234 gain=30 ppm=-2`; vuoto = 127.0.0.1:1234;
- **SDRangel** via API REST.

Gli SDR che NBMODES non comanda direttamente si comandano con SDRangel.

### NB-smart (noise blanker sull'I/Q)

Con l'SDR NBMODES può togliere i **disturbi impulsivi** (accensioni di motori, scariche, recinti elettrici) prima di ricavare l'audio, alla maniera del blanker di Linrad (SM5BSZ): sul flusso I/Q a banda larga un impulso dura pochi campioni ed è molto più alto del rumore di fondo, mentre dopo il filtro stretto sarebbe già spalmato sul segnale.

- Il programma stima il **fondo** (rumore più i segnali presenti nella banda dell'SDR) e riconosce come impulso solo un tratto **breve** (fino a 1 ms) che lo supera di almeno **14 dB**.
- Il tratto colpito **non viene azzerato** ma sostituito con un raccordo fra il campione buono prima e quello dopo, così non nascono «clic» nuovi.
- Un segnale forte che si accende (un FT8 vicino, una portante, il CW) dura più di 1 ms e **non viene toccato**; senza impulsi l'audio resta identico.
- È **spento di serie**: si accende con la casella **Noise blanker › NB-smart** in **File › Sorgente SDR in ricezione…**. Nel registro compaiono gli impulsi tolti ogni minuto.

### Doppio ascolto

Dallo stesso flusso I/Q NBMODES può ascoltare **due frequenze insieme** (per esempio MSK144 a 144,360 e FSK441 a 144,370), con due decoder e due display MS. La trasmissione resta una sola, dalla radio.

## Ascolto a banda larga HF

**Strumenti › Ascolto a banda larga HF (SDR)…** decodifica molti canali insieme per scoprire dove lavorano le spedizioni:

- scrivi le frequenze separate da virgole, anche con il modo (`14.074, 14.080 FT4, 14.090 FT8+FT4`), oppure usa **Riempi** per un canale ogni 2,8 kHz su tutto il segmento digitale;
- i modi possono essere FT8, FT4, FT2 o misti (FT8+FT4, FT8+FT4+FT2);
- la scheda **DX sentiti** evidenzia i DXCC nuovi; lo spot al cluster o su DXSummit chiede sempre conferma; PSK Reporter è facoltativo e spento;
- una piccola rete neurale guarda lo spettro di ogni canale e dà la precedenza a quelli con segnale.

**Quanti canali?** Su un PC vecchio (2 core, 4 GB): al massimo circa **8 canali FT8 o FT4, oppure 4 FT2, oppure 4 FT8+FT4**. Su un PC recente: fino a 20 canali FT8 o FT4. Se il PC non sta al passo, la riga di stato dice «N periodi saltati».

# Log e servizi in rete

- **Log ADIF**: come WSJT-X. Il «già lavorato» si legge direttamente dal log ADIF.
- **QRZ Logbook e Club Log**: *File › Log › Caricamento del log (QRZ, Club Log)*. A fine QSO il QSO viene caricato; le credenziali restano nel portachiavi; se un invio fallisce resta in coda.
- **Opzioni da JTDX** (spente di serie): distanza nel commento del QSO, doppio clic che copia il nominativo, DX Call e Grid vuoti all'uscita.
- **Bande programmate FT8**: una tabella di 24 ore UTC con la banda per ogni ora; il cambio non avviene mai durante TX o QSO.
- **CALL3.TXT e LoTW**: *File › Liste e database* aggiorna CALL3.TXT e la lista LoTW, anche ogni giorno, e completa i locatori mancanti con G7VRD. Il CALL3.TXT installato col programma contiene già i locatori fissi dei log di IC8TEM (blocco `// [NBMODES-FISSI]`), vhf.csv e il call3 di JTDX; al primo avvio di una versione nuova il tuo CALL3.TXT si riscrive una volta (il precedente resta in CALL3.bak). Le tue voci a mano restano sopra tutto.
- **Locatori cambiati**: quando una stazione trasmette un locatore diverso da CALL3 per almeno 3 periodi in 2 minuti diversi, NBMODES lo aggiorna. Una piccola rete impara dagli esiti veri e può solo diventare più severa.

# Strumenti di controllo

## Registro dettagliato

Ogni versione di collaudo scrive il registro dettagliato `NBMODES-verbose.log` nella cartella dati (`%LOCALAPPDATA%\NBMODES-IC8TEM`), con orari in **UTC**. Contiene le caratteristiche del PC, ogni decodifica, ogni scelta di auto-sequenza, Multi Answer, Caccia e fase tardiva, ogni opzione cambiata (prima → dopo) e le misure di risorse. È la prima cosa da mandare quando qualcosa non va.

## Segnala problema

**Aiuto › Segnala problema…** prepara uno zip con registro dettagliato, ALL.TXT e schermate, da mandare a IC8TEM.

## Risorse

**Aiuto › Risorse (RAM e CPU)…** mostra RAM e CPU di ogni processo in percentuale del PC. Oltre il 30% (media su 60 s) parte un avviso. Le stesse misure sono nel registro (righe `RISORSE`) ogni 5 minuti.

## Aggiornamenti automatici

**Aiuto › Aggiornamenti automatici…**: NBMODES controlla GitHub ogni 30 minuti (dopo un errore di rete riprova dopo un'ora) e scarica in silenzio la versione nuova. Si installa da sola solo a stazione ferma: niente TX, Abilita TX spento e nessuna finestra aperta per almeno 2 minuti. Poi NBMODES si riavvia con la stessa radio.

## Benchmark dei decoder FT8

**Vista › Benchmark dei decoder FT8…** mostra, per ogni periodo FT8, da dove viene ogni decodifica:

| Colonna | Significato |
|---|---|
| Data e ora UTC, banda, MHz, modo | il periodo |
| Decoder | *beta8* (decoder a un thread) o *multithread* |
| Totale | tutte le righe del periodo |
| b8 passata 1, 2, 3 e b8 totale | le tre passate del decoder FT8 di WSJT-X 3.3.0-beta8 |
| SD | il decoder SD del multithread |
| superldpc | l'LDPC di Decodium, quando BP e OSD non bastano |
| BP+OSD | l'LDPC normale del multithread |
| FT8S | il decoder FT8S del multithread |
| Altre | recupero del drift, NB2, a7, a8 |

Le passate di beta8 esistono solo col decoder a un thread; SD, superldpc, BP+OSD e FT8S solo col multithread. In fondo alla finestra ci sono i totali. Gli stessi dati vanno nel file **NBMODES-decoder-benchmark.csv** (accanto ad ALL.TXT, si apre con Excel o LibreOffice) e nel registro dettagliato (righe `BENCHMARK DECODER`). Le decodifiche della fase tardiva non sono contate qui: hanno le loro righe `FASE TARDIVA`.

## JTDX in parallelo

**Strumenti › Prove e confronti › JTDX in parallelo (confronto)**: apre JTDX senza CAT né PTT sullo stesso audio e confronta le decodifiche periodo per periodo. Alla chiusura tutto torna come prima.

# Problemi frequenti

| Sintomo | Cosa controllare |
|---|---|
| Nessuna decodifica | Scheda Stato: c'è audio? Orologio rosso? (scarto NTP oltre 0,5 s) |
| Decodifiche in ritardo, periodi persi | *Decodifica › Potenza del PC*: lascia la riduzione dei candidati su Automatica; chiudi altri programmi; guarda le righe `NBM decode load level` |
| «CAT: risposte mancanti» | Un altro programma usa la stessa porta CAT: collegalo al server rigctld di NBMODES |
| La TX non parte | Watchdog scaduto? Troppo tardi nel periodo (oltre 4,5 s in FT8)? Crossband attivo senza split? |
| Banda rifiutata dalla radio | La radio non ha quella banda: scegli un'altra frequenza o un transverter |
| Righe AP che compaiono in ritardo | È il filtro a priori: aspetta la conferma o abbassa la soglia nel Benchmark |
| Finestra che non entra nello schermo | *Vista › Disposizione finestra › Automatica* e, sotto 1600×900, *Schermo piccolo* |
| Il programma si chiude o si blocca | *Aiuto › Segnala problema…* e manda lo zip |

# Scorciatoie utili

| Tasto | Azione |
|---|---|
| F1 | Guida in linea di WSJT-X |
| F2 | Impostazioni |
| F3 | Scorciatoie da tastiera |
| Esc | Ferma la TX |
| Alt+F1…F6 | Abilita la TX e manda Tx1…Tx6 |
| Ctrl+Maiusc+P | Vista compatta |

L'elenco completo è in **Aiuto › Scorciatoie da tastiera** e **Aiuto › Comandi speciali mouse**.

# Crediti

NBMODES-IC8TEM è un programma libero (GPL-3.0) di **IC8TEM**, basato su:

- **WSJT-X 3.3.0-beta8** di K1JT, K9AN, G4WJS e del WSJT Development Group (GPLv3); protocolli FT8 e FT4 di K9AN, G4WJS e K1JT (QEX, luglio/agosto 2020);
- **JTDX** di UA3DJY, ES1JA e del team JTDX (GPLv3): decoder FT8 multithread, colori, filtri, auto-sequenza, traduzioni;
- **MSHV** di LZ2HV (GPLv3, cartella `mshv/`): modi meteor scatter, decoder FT8/FT4 dei canali SDR, idea e limiti del Multi Answer;
- **Decodium 4.0** di IU8LMC (GPLv3): superldpc e terzo decoder della fase tardiva;
- **MadModem** di IZ6NNH (GPLv3): recupero del drift;
- **WSJT-Z** di SQ9FVE e i suoi fork (GPLv3): idee della Caccia W&P+, riscritte;
- **VU2CPL** (mshv-macos-port e jtdx-vu, GPLv3): idee per la base comune;
- **ic7610ftdi** di DF7CB (MIT): I/Q dell'IC-7610;
- **FSK441-PLUS** di GW4WND e **Club Log Universal Listener** di IK2JUB (MIT): idee riscritte (voci 150 e 152);
- librerie e dati: Qt, Hamlib, FFTW, Boost, QCustomPlot, QDarkStyleSheet, caratteri Inter, cty.dat (AD1C), CALL3.TXT, locatori G7VRD.

Tutto il resto è lavoro di **IC8TEM** (scritto con l'aiuto di Claude, Anthropic): Multi Answer a slot simultanei, fase tardiva, Caccia W&P+, viste, filtri, TCI, temi, ricezione da SDR, FT8 Activity, Hound automatico, aggancio e molto altro. L'elenco completo, file per file, con le licenze, è in `docs/PROVENIENZA.md` del sorgente.

Un grazie particolare ai **beta tester**:

- **Pierluigi, IK0NHT**
- **Fabio, IZ7NLJ**
- **Davide, IU2SLB**

e a tutti i radioamatori che provano le versioni di collaudo e mandano i loro registri.
