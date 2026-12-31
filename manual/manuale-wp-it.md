---
title: "NBMODES-IC8TEM — Wait and Pounce"
subtitle: "Manuale dedicato · versione 1.13.0 · dicembre 2026"
lang: it
toc-title: "Indice"
---

# Che cos'è il Wait and Pounce

**Wait and Pounce** (W&P, «aspetta e salta addosso») vuol dire: ascolti la banda, aspetti che una stazione interessante chiami **CQ** e le rispondi subito. È il modo di lavorare di chi caccia DX e nuovi paesi invece di chiamare CQ.

In NBMODES-IC8TEM ci sono quattro comandi che lavorano in questo modo. Somigliano, ma non sono la stessa cosa:

| Comando | Che cosa aspetta | Abilita TX | Modi | Quante volte |
|---|---|---|---|---|
| **W&P** (pulsante) | il primo CQ adatto, scelto secondo **«CQ:»** | deve essere **spento** | FT8, FT4, FST4, Q65, MSK144 (e i modi MS di MSHV), JT65, JT9 | **una**: dopo la scelta si spegne |
| **Aggancio** (tasto destro su Abilita TX) | **un** nominativo preciso, quello scritto in Nominativo DX | si accende da sola allo scatto | quelli in cui funziona il doppio clic | resta armato fino al QSO nel log |
| **Ricercati** (chiamata automatica) | il CQ di una stazione dei tuoi elenchi Ricercati | deve essere **già acceso** | FT8, FT4 | ogni volta che un Ricercato chiama CQ |
| **Caccia W&P+** | i CQ che valgono di più (DXCC, quadrato, banda…), più chi risponde al tuo CQ | la accende e la spegne lei | FT8, FT4 | di continuo, fino al limite di QSO |

Questo manuale spiega soprattutto il **pulsante W&P**, poi le opzioni che lo accompagnano, e alla fine gli altri tre comandi.

> **Non confondere W&P e Multi Answer.** Il **Multi Answer** serve quando **chiami tu CQ** e rispondono in tanti: li mette in coda e li lavora uno dopo l'altro (o insieme, a slot). Il W&P è il contrario: è **l'altro** che chiama CQ e tu rispondi. La Caccia W&P+ e il Multi Answer non possono stare accesi insieme: accendere uno spegne l'altro.

> **Nota sui nomi.** I comandi sono scritti come appaiono in italiano: *Menu › Sottomenu › Voce*. In un'altra lingua i nomi cambiano ma la posizione resta la stessa. Dalla 1.11.0 i menu stanno tutti dentro **☰**: «Accessori › …» vuol dire «☰ › Accessori › …». Il manuale generale è in **☰ › Aiuto › Manuale NBMODES…**.

# Prima di cominciare

Controlla queste impostazioni una volta sola. Tra parentesi il valore di serie.

1. **Nominativo e locatore** della stazione nelle Impostazioni. Senza nominativo i messaggi Tx1–Tx6 non si possono comporre; senza locatore le distanze («CQ: distanza massima», «DXCC+Dist») non si calcolano.
2. **Impostazioni › Generale › Funzioni di attesa (Wait)** (*acceso*). Spenta, il pulsante W&P diventa grigio e non si accende; se era acceso si spegne.
3. **Auto Seq** acceso (nella vista JTDX si chiama **AutoTX**). Senza Auto Seq la tendina **«CQ:»** sparisce e il W&P non sceglie nessuno.
4. **«CQ:»** diverso da *CQ: nessuno* (*CQ: nessuno*). È la regola con cui il W&P sceglie chi chiamare: vedi il capitolo «La scelta: la tendina CQ:».
5. **Tx watchdog** (*6 minuti*), in **Impostazioni › Generale** e, nella vista normale, nella riga dei comandi in basso (lì si chiama **Watchdog TX**). Ferma la trasmissione se non tocchi niente per quel tempo.
6. Facoltative, sempre in **Impostazioni › Generale**, sotto il watchdog: **Ferma la TX se il DX non è decodificato per** (*mai*), **Pausa mentre il DX lavora un'altra stazione** (*spento*), **CQ direzionali solo se per me** (*acceso*). Sono spiegate nel capitolo «Opzioni che lavorano con il W&P».

**Q65 e JT65 sono spenti di serie** (non ancora collaudati in aria): per usarli, anche col W&P, vanno sbloccati in *Impostazioni › Generale › Modi non ancora collaudati in aria*.

# Il pulsante W&P

## Dove si trova

È un solo comando: il pulsante è lo stesso in tutte le viste e la voce di menu ha la stessa spunta. Acceso in una vista, è acceso dappertutto.

- **Vista normale**: in basso a destra, nella riga dei comandi, subito prima di **Caccia W&P+** e del suo ⚙.
- **Vista compatta** e **vista MSHV**: nella fascia in alto; se la finestra è stretta il pulsante sparisce e si usa il menu. Nella **Vista 1024** (dalla 1.12.0) il pulsante non c'è: si usa il menu.
- **Vista JTDX**: a destra di **SkipTx1**, insieme a **DXCC…**; se la finestra è stretta i due pulsanti scendono sotto la griglia dei pulsanti.
- **Menu**: in **☰ › Automatismi › Wait and Pounce**, dopo Multi Answer e Caccia W&P+, e in **Accessori › FT8/FT4 › Wait and Pounce**. Accanto c'è la scelta **Risposta ai CQ (CQ:)**, utile dove la tendina «CQ:» non si vede, per esempio nelle viste JTDX e 1024.

Il pulsante c'è solo nei modi con la risposta automatica al CQ: **FT8, FT4, FST4, Q65, MSK144** (anche i modi MS di MSHV: MSKMS, FSK441, JTMS, ISCAT, JT6M), **JT65, JT9**. In WSPR, FST4W, Echo e JT4 è nascosto.

![Vista normale, subito dopo la scelta: W&P (verde) accanto a Caccia W&P+ e al suo ⚙; il W&P ha preso il CQ di F5RXL dal file di esempio di WSJT-X, Tx1 è pronto e Abilita TX è rossa. Prova in modalità di prova, senza trasmettere.](wp-img/wp-scelto-normale.png){width=640}

![Il sottomenu ☰ › Automatismi: Multi Answer, Caccia W&P+, Wait and Pounce, Risposta ai CQ (CQ:), «rispondi a tutti» e Locatori e DXCC….](wp-img/wp-menu.png){width=420}

![Vista JTDX: W&P e DXCC… a destra di SkipTx1; più su la casella Ricercati (Caccia W&P+) e AutoTX; a sinistra 1 QSO e Risp. B4.](wp-img/wp-vista-jtdx.png){width=640}

## Come si usa, passo per passo

1. **Spegni Abilita TX.** Il W&P si arma solo a TX spenta.
2. Scegli **«CQ:»** (per esempio *CQ: il primo*).
3. Premi **W&P**. Il pulsante diventa **verde** e **Abilita TX** diventa **arancione**: il W&P è armato e aspetta.
4. Appena si decodifica un CQ adatto (secondo «CQ:» e i filtri), NBMODES fa quello che faresti col doppio clic sulla riga: mette il nominativo in **Nominativo DX**, prepara i messaggi, porta la frequenza Rx su quella stazione e **accende Abilita TX** (rosso). Si trasmette al periodo giusto, come col doppio clic.
5. Circa **3 secondi** dopo la scelta il W&P **si spegne da solo**. In quei 3 secondi, con le regole «distanza massima», «dB massimi», «dB minimi» e «DXCC+Dist», un CQ migliore dello stesso giro di decodifica può ancora prendere il posto del primo.
6. Se il DX **ti risponde**, il QSO va avanti con l'auto-sequenza normale, fino al log.
7. Se il DX **non ti risponde**, dopo circa **6,2 periodi** (in FT8 circa 93 secondi, cioè 3 o 4 chiamate: l'attesa parte a fine decodifica del CQ e una TX già partita finisce comunque) Abilita TX si spegne da sola. Prima può fermarla il watchdog, o le **Ripetizioni senza risposta** se sono più brevi.

![Vista compatta: pulsante W&P verde in alto a destra; il W&P ha preso il CQ di F5RXL e Abilita TX è rossa.](wp-img/wp-armato-compatta.png){width=520}

Il W&P è **a colpo singolo**: risponde a un CQ e poi si spegne. Per aspettare il prossimo, premi di nuovo **W&P** (con Abilita TX spenta), oppure usa la casella qui sotto.

## Resta armato (dalla 1.19.0)

La casella **Wait and Pounce resta armato dopo ogni stazione** (**☰ › Automatismi**) è spenta di serie. Accesa, il W&P non si ferma alla prima stazione:

- dopo un **QSO** aspetta il prossimo CQ;
- se la stazione **non risponde**, insiste per il numero di **Ripetizioni senza risposta** (non più per 6,2 periodi, in FT8 e FT4), poi aspetta un altro CQ;
- se la stazione **lavora un altro** sulla tua frequenza TX, smette di chiamare e la richiama quando rifà CQ;
- le stazioni **già lavorate sulla banda** si saltano, tranne con **Bypass** acceso.

Il pulsante W&P resta verde anche mentre chiama; un clic lo spegne senza fermare la TX in corso. Si spegne da solo quando le chiamate senza un QSO riempiono il tempo del **watchdog** (con 6 minuti in FT8: 12 trasmissioni; ogni QSO fa ripartire il conto), con Halt, togliendo Abilita TX, dopo un errore o cambiando modo o banda. Resta con la radio: in questo modo il programma trasmette da solo più volte.

## Che cosa fa il clic, caso per caso

| Situazione al clic | Risultato |
|---|---|
| «CQ: nessuno» | resta spento; un fumetto dice di scegliere un'altra voce di «CQ:». Nelle viste dove la tendina non si vede, l'avviso compare sul pulsante W&P (su Abilita TX, se il pulsante non si vede) e, nella vista JTDX, anche nella barra di stato, con la strada del menu (**☰ › Automatismi › Risposta ai CQ (CQ:)**) |
| Abilita TX accesa | resta spento; avviso «Wait & Pounce: prima spegni Abilita TX.» |
| Funzioni di attesa (Wait) spente, oppure modo Fox | pulsante grigio, non si accende |
| W&P già acceso | si spegne |
| Tutto in regola | si accende (verde); se era armato **Best S+P** (FT4), si annulla |

## Che cosa spegne il W&P

- un secondo clic sul pulsante o sulla voce di menu;
- la scelta di una stazione (3 secondi dopo, vedi sopra);
- **Ferma TX** / **Halt**, o lo spegnimento di Abilita TX;
- l'accensione a mano di **Abilita TX** (anche qui dopo 3 secondi);
- un **doppio clic** su una riga: vale la tua scelta, non quella del W&P;
- scrivere a mano nella casella **Nominativo DX**;
- un clic su uno dei messaggi **Tx1–Tx6** o sui pallini accanto;
- **Alt+G** (genera i messaggi) o **Ctrl+L** (cerca il locatore in `CALL3.TXT`) con il Nominativo DX scritto;
- **Stop** dell'ascolto (Monitor spento);
- una riga scelta da un altro programma via UDP (per esempio JTAlert);
- lo spegnimento delle **Funzioni di attesa (Wait)**.

Il **tasto destro su Abilita TX**, che in WSJT-X 3.3 armava il W&P, in NBMODES è l'**aggancio** di un nominativo (vedi più avanti). Il W&P si accende solo col suo pulsante o dal menu.

# La scelta: la tendina «CQ:»

La tendina **«CQ:»** (nella vista normale accanto ad Auto Seq; in tutte le viste anche in **☰ › Automatismi › Risposta ai CQ (CQ:)** e **Accessori › FT8/FT4 › Risposta ai CQ (CQ:)**) dice al W&P **quale** CQ prendere. In italiano **Alt+C** preme il pulsante **Cancella**, se si vede, e non cambia la tendina. Senza mouse si cambia dal menu (**Ctrl+Maiusc+M**), oppure con **F6**, che passa alla voce seguente se in **Impostazioni › Generale** è accesa la casella **Tasti F1-F6 alternativi** (allora però F1–F5 trasmettono).

| Voce | Chi sceglie il W&P | Chi salta |
|---|---|---|
| **CQ: nessuno** | nessuno: il W&P non si accende | — |
| **CQ: il primo** | il primo CQ decodificato che passa i filtri | solo chi è nascosto o ignorato dai filtri (il già lavorato **non** viene saltato) |
| **CQ: distanza massima** | fra i CQ con il locatore, il più lontano | chi è già nel log; chi chiama CQ senza locatore |
| **CQ: dB massimi** | il segnale più forte | chi è già nel log |
| **CQ: dB minimi** | il segnale più debole | chi è già nel log |
| **CQ: DXCC+Dist** | prima un DXCC nuovo, poi un DXCC nuovo sulla banda, poi un nominativo nuovo sulla banda; a parità il più lontano | chi è già nel log |

«Già nel log» qui vuol dire che il nominativo compare nel log dei QSO del programma (`wsjtx.log`, più i file della Multi Answer col log diviso), su qualunque banda. Il confronto è sul testo del log: un nominativo contenuto in uno più lungo risulta già nel log (K1AB viene saltato se nel log c'è K1ABC). Con il **Multi Answer** acceso «DXCC+Dist» vale come «il primo».

La stessa tendina vale anche quando **chiami tu CQ** con Auto Seq: se nello stesso periodo rispondono in più stazioni, sceglie con la stessa regola a chi rispondere.

## Righe che il W&P non prende mai

- le righe **nascoste** o **ignorate** dai filtri (finestra **Filtri**, righe *Nascondi* e *Ignora*). I filtri per **paese (DXCC), quadrati, continenti e solo nuovi** della stessa finestra contano per il W&P, il Best S+P e la Caccia solo se è accesa la pillola **Wait and Pounce** (o **solo per W&P e CQ: il primo**), e mai per le parole di **passa sempre**; se sono spente tutte e due, di serie, il W&P può chiamare anche una stazione che quei filtri nascondono (la pillola funziona dalla versione dopo la 1.12.0: prima non aveva effetto). I continenti non nascondono una stazione di cui NBMODES non conosce il paese (`/MM`, `/AM`, prefisso nuovo), quindi il W&P può chiamarla: se non la vuoi, accendi **DXCC sconosciuti** nella finestra Filtri (non vale nei modi meteor scatter). **Ignora le stazioni lavorate prima sulla banda** vale quando il W&P è armato o Abilita TX è accesa: chi è già lavorato sulla banda non viene chiamato (dalla 1.10.0 in tutti i modi; nella 1.9.0 solo in MSK144). Nella vista JTDX il pulsante **Risp. B4** è il contrario di questa casella (acceso = rispondi anche ai già lavorati). L'**elenco esclusi** vale solo se è accesa la sua pillola nella riga *Ignora* o nella riga *Nascondi* (di serie sono spente tutte e due). Con **Bypass** acceso le pillole della riga *Nascondi* e **Ignora le stazioni lavorate prima sulla banda** non contano; nei modi meteor scatter la riga *Nascondi* non conta mai. La pillola **elenco esclusi** della riga *Ignora* conta sempre. Le pillole **lavorati prima** e **lavorati oggi** delle due righe non valgono per chi risponde al tuo CQ se è accesa «rispondi a tutti» della Caccia;
- i **CQ direzionali non per te**, se è accesa *CQ direzionali solo se per me* (di serie sì);
- le righe della **fase tardiva** (con **(L)** nella colonna delle annotazioni): arrivano a periodo già iniziato e guidano solo il QSO in corso;
- le righe meteor scatter dubbie (con **?** o **\***) e i messaggi FSK441 a testo libero;
- in **modo SWL** (solo ascolto) il W&P resta addormentato;
- in **Full Duplex**, mentre stai trasmettendo.

# Opzioni che lavorano con il W&P

Tutte in **Impostazioni › Generale**, salvo dove è scritto altrimenti.

## Funzioni di attesa (Wait)

*Acceso di serie.* È l'interruttore generale delle funzioni «Wait» di WSJT-X (Wait & Pounce, Wait & Call, Wait & Reply). Spento: il W&P non si accende e, se era acceso, si spegne.

## CQ direzionali solo se per me

*Acceso di serie* (dalla 1.9.0, idea di JTDX). Il W&P, la Caccia W&P+ e la risposta automatica ai CQ saltano i CQ che non sono per te:

- **CQ di un continente diverso dal tuo**: «CQ NA …» se sei in Europa;
- **CQ DX dal tuo stesso continente**: «CQ DX …» di un europeo, se sei europeo;
- **CQ con una frequenza**: «CQ 145 …» (l'altro ascolta altrove).

Se il continente non si conosce, la regola non blocca. Altre parole dopo CQ (POTA, TEST, sigle di paese…) non bloccano. Il **doppio clic** resta sempre libero: puoi chiamare chi vuoi. Nel registro dettagliato: «W&P: "CQ NA …" e' un CQ direzionale non per me».

## Pausa mentre il DX lavora un'altra stazione

*Spenta di serie* (dalla 1.9.0, idea di JTDX). Accesa: mentre chiami il DX (Tx1 o Tx2, lui non ti ha ancora risposto) e lui manda un messaggio a un'altra stazione, quel periodo **non trasmetti**; **Abilita TX resta accesa** e riprendi da solo quando lui chiude quel QSO (RR73, 73 o un nuovo CQ) oppure dopo 4 periodi senza sentirlo con l'altro.

- Vale solo in **FT8, FT4 e FT2**, con Auto Seq acceso, senza Multi Answer e fuori dalle attività speciali (Fox/Hound, contest…).
- Con un DX che lavora **a slot multipli** (Multi Answer di MSHV, messaggi «A RR73; B <DX> -nn», o due stazioni diverse nello stesso periodo) la pausa non scatta per 9 periodi: altrimenti non trasmetteresti quasi mai.
- Con il W&P, ogni periodo saltato **allunga** di due periodi il tempo d'attesa della risposta, così la pausa non ti toglie chiamate. Anche la Caccia e i Ricercati non contano il periodo saltato come una chiamata.

## Ferma la TX se il DX non è decodificato per

*Di serie «mai».* In FT8/FT4/FT2 con Auto Seq: se il DX che chiami non si decodifica proprio (nemmeno verso altri) per quel numero di periodi di ricezione di fila, Abilita TX si spegne e il nominativo resta. Il valore minimo utile è 2 (le frecce saltano da «mai» a 2). È diverso dalle *Ripetizioni senza risposta*: questa nota un DX sparito (QSB, QSY, QRT).

## Ripetizioni senza risposta

*4 di serie; «poi CQ» spento.* Solo in FT8/FT4/FT2 con Auto Seq, senza Multi Answer e fuori dalle attività speciali (Fox/Hound, contest). Dopo quel numero di ripetizioni dello stesso messaggio senza risposta la TX si ferma (con **poi CQ** acceso: via il DX e si torna al CQ). 0 = mai.

## Tx watchdog

*6 minuti di serie.* Ferma la trasmissione se non tocchi niente per quel tempo; 0 = spento. Si regola anche nella riga dei comandi della vista normale, dove si chiama **Watchdog TX**.

## Disabilita Tx dopo l'invio 73

Accesa, dopo il 73 (o un testo libero) la TX si spegne. Nella vista JTDX è il pulsante **1 QSO**.

# Gli altri comandi «Wait and Pounce»

## Aggancio: tasto destro su Abilita TX

Per aspettare **una** stazione precisa (per esempio una DXpedition che ancora non si sente):

1. scrivi il nominativo in **Nominativo DX**;
2. fai **tasto destro su Abilita TX** (in tutte le viste). Il pulsante prende un **bordo arancione** e in basso compare «In attesa di …». Con la casella vuota un fumetto chiede prima il nominativo.
3. Appena quel nominativo si decodifica **come mittente** (anche se i filtri lo nascondono), la chiamata si prepara come col doppio clic e la TX parte.
4. Se non risponde, chiama al massimo per il tempo del **watchdog** (con 6 minuti in FT8: 12 trasmissioni), poi spegne la TX e **torna in attesa**: resta armato. Mentre l'aggancio chiama, le *Ripetizioni senza risposta* non contano.
5. Se risponde, il QSO prosegue con l'auto-sequenza.

Si spegne con il QSO nel log con quel nominativo, con **Ferma TX** o con un altro tasto destro. Con Fox/Hound, Multi Answer o Caccia W&P+ accesi lo scatto non tocca la loro TX: resta in attesa.

## Ricercati: chiamata automatica

**Accessori › FT8/FT4 › Elenchi Ricercati (W&P) e DXpedition…**: elenchi di nominativi, prefissi (con `*`), entità DXCC e locatori; le righe che corrispondono si colorano. La casella **Chiama da solo un Ricercato quando fa CQ (solo con Abilita TX già acceso e nessun QSO in corso)** (*spenta di serie*) fa rispondere NBMODES al CQ di un ricercato, come l'autocall di JTDX:

- solo in **FT8/FT4**, solo con **Abilita TX già accesa** (non la accende mai: è il contrario del pulsante W&P), senza QSO in corso, mentre fai CQ o non chiami nessuno;
- mai con Caccia W&P+ o Multi Answer accesi;
- fra più ricercati che fanno CQ nello stesso periodo sceglie il più forte; chi è già lavorato sulla banda non si chiama; i CQ diretti si rispettano (CQ DX solo da un altro continente, CQ con un continente solo dal tuo; POTA, SOTA, WWFF, IOTA e QRP vanno bene);
- al massimo 3 chiamate (meno se il watchdog è più corto); se non risponde, o risponde a un altro, lo lascia, torna al CQ (o spegne la TX) e non lo richiama per 10 minuti.

Con la casella **Togli una voce dai Ricercati quando il suo QSO viene registrato nel log** (*accesa di serie*) un ricercato lavorato si toglie da solo (i prefissi con `*` restano).

## Caccia W&P+

La **Caccia W&P+** (idee dei fork di WSJT-Z, riscritte) è il W&P «sempre acceso»: sceglie da sola chi chiamare fra i CQ, lo chiama, risponde a chi chiama te, fa CQ quando non c'è nessuno, conta i QSO. Funziona **solo in FT8 e FT4**.

- Si accende col pulsante **Caccia W&P+** (vista normale, accanto a W&P; pallino verde = accesa), da **☰ › Automatismi › Caccia W&P+**, e nella vista JTDX con la casella **Ricercati**.
- Le opzioni: pulsante **⚙** accanto, oppure **☰ › Automatismi › Opzioni Caccia W&P+…**.
- Mentre è accesa, una riga di stato dice il bersaglio, il criterio, i QSO della sessione, l'Auto CQ e l'ascolto.

![Le opzioni della Caccia W&P+ (⚙).](wp-img/caccia-opzioni.png){width=420}

| Opzione | Di serie | Che cosa fa |
|---|---|---|
| **Aggancia un nominativo fino a fine QSO (Pounce)** | acceso | resta sul bersaglio fino a 8 chiamate senza risposta (spento: 3), comunque una chiamata prima che scatti il watchdog; poi passa oltre e non lo richiama per 10 minuti |
| **Coda di priorità** | acceso | Ctrl+doppio clic su una riga la mette in coda (▶ n a fine riga); la coda viene prima di tutto. Clic sul nominativo nella finestra ⚙ per toglierlo |
| **Nuovo DXCC** | acceso | chiama i DXCC nuovi |
| **Nuovo quadrato / nuova banda** | acceso | chiama i quadrati nuovi sulla banda e i nominativi nuovi sulla banda |
| **Stato USA: mai lavorato / nuovo sulla banda** (dalla 1.17.0) | spenti | chiama le stazioni di uno stato USA che non hai mai lavorato, o non ancora su questa banda |
| **Quadrato: mai lavorato / nuovo sulla banda** (dalla 1.17.0) | spenti | lo stesso per i quadrati (JN63) |
| **solo questi** (stati e quadrati, dalla 1.17.0) | vuoti | la Caccia chiama solo chi sta negli stati o nei quadrati scritti qui |
| **Prima il più lontano** | spento | ordina per distanza invece che per segnale; da solo fa chiamare anche chi non è una novità |
| **A parità di punteggio: prima la tratta più aperta adesso** | acceso | solo spareggio (ora UTC, banda, distanza, giorno/notte ai due capi) |
| **Rispondi a chi mi chiama** | acceso | chi risponde al tuo CQ viene subito dopo la coda, senza i filtri di continente e novità |
| **Quando chiamo CQ, rispondi a tutti (anche già a log, su questa o altre bande)** | spento | chi risponde al tuo CQ viene servito anche se è già nel log; i filtri «già lavorati» e «lavorati oggi» non scartano la sua risposta. La caccia ai CQ degli altri non cambia. Stessa voce in **☰ › Automatismi** e in **Accessori › FT8/FT4** |
| **Solo utenti LoTW** | spento | chiama solo chi usa LoTW |
| **Solo DXCC non confermati su LoTW** | spento | conferme lette dal log; se il log non ne ha, il filtro non vale |
| **Prima chi mi riceve (PSKReporter) 📶** | acceso | chi ti ha sentito su PSK Reporter passa avanti |
| **Piccolo bonus a chi sta salendo, malus a chi sta calando** | acceso | solo fra pari: +3 dB a chi sale, −5 a chi cala |
| **SNR minimo** | −18 dB | sotto non chiama (chi ti chiama non è filtrato) |
| **Continenti** | tutti | un continente, tutti o «fuori dal mio continente» |
| **Auto CQ: chiama CQ da solo** | acceso, 10 volte | senza bersagli fa CQ; dopo 10 CQ senza risposta spegne la TX |
| **Auto Answer: risponde da solo ai filtrati** | acceso | chiama i CQ degli altri che passano i filtri |
| **Alterna CQ e risposte** | spento | un giro CQ, un giro risposte |
| **QSO per sessione** | 20 | raggiunto il limite la Caccia si spegne |
| **Ascolto senza TX ogni … QSO per … cicli** | 10 QSO, 2 cicli | pause di solo ascolto |
| **RR73 rapido (doppio clic su Tx2)** | acceso | con la Caccia accesa, il doppio clic su Tx2 manda subito l'RR73 (scambio senza rapporto) |
| **Fermati se l'operatore non tocca nulla per** | acceso, 10 min | la Caccia si spegne e la TX si ferma |

### Cacciare stati USA, quadrati o un nominativo preciso (dalla 1.17.0)

Chiesto da Davide, IZ8ESX. Le caselle degli stati e dei quadrati sono spente di serie; **Nuovo quadrato / nuova banda** funziona come prima.

- **Tutti gli stati nuovi**: spunta **Stato USA › mai lavorato**. Per rifarli su ogni banda spunta anche **nuovo sulla banda**.
- **Solo certi stati o quadrati**: scrivili in **solo questi**, separati da virgole (`WY, ND` oppure `JN63, KM71`), e premi Invio. Da quel momento la Caccia chiama solo stazioni di quegli stati o quadrati, anche per i DXCC nuovi. Con una casella della stessa riga accesa chiama per quel motivo solo finché lo stato o il quadrato è nuovo; con le caselle spente chiama tutti quelli che stanno lì e che non hai già lavorato sulla banda. Per tornare a cacciare tutto svuota i campi.
- **Se vuoi solo stati o quadrati nuovi**, togli la spunta a **Nuovo quadrato / nuova banda**: di serie è accesa e chiama ogni nominativo nuovo sulla banda.
- **Un nominativo preciso**: a Caccia accesa, **Ctrl+doppio clic** sulla sua riga lo mette nella **coda di priorità**, che passa davanti a tutto e non guarda gli elenchi. La Caccia lo chiama quando fa CQ e, a QSO registrato, lo toglie dalla coda. Per farti segnalare un nominativo che non si è ancora sentito usa i **Ricercati**.

Lo stato si ricava dal locatore, come nel log, e vale solo per le stazioni USA; Alaska (AK) e Hawaii (HI) sono stati come gli altri. Se il quadrato cade in più stati (EM28 è a metà fra Kansas e Missouri) dalla 1.18.0 NBMODES guarda il locatore di quella stazione in CALL3: se sta nello stesso quadrato vale il suo stato (giusto circa 98 volte su 100). Se CALL3 non basta lo stato non è sicuro e la Caccia non chiama per quel motivo. Undici sigle non hanno nessun quadrato tutto loro, e quindi si riconoscono solo con CALL3: CT, DC, DE, IN, MA, MD, MS, NH, NJ, VT, WV. Per non perderne nessuna scrivi i quadrati (per esempio `FM29, FN20` per il New Jersey). «Nuovo» vuol dire la stessa cosa dei colori dello stato nuovo e del quadrato nuovo in Attività di banda, compresa la scelta «per modo» delle notifiche.

Ordine: coda, chi mi chiama, DXCC nuovo, stato o quadrato nuovo, elenco, tutto il resto. SNR minimo, continenti, filtri, limiti e «mai due volte sulla banda» valgono come sempre.

Regole fisse della Caccia: mai due volte la stessa stazione sulla banda (salvo «rispondi a tutti» per chi ti chiama); non riaccende mai una TX fermata da Halt, watchdog o errore; se stai chiamando tu una stazione di tua scelta non interviene; i CQ direzionali non per te li salta. Ogni scelta è nel registro dettagliato (righe `CACCIA`). Caccia e Multi Answer non stanno accesi insieme, e FT8 Activity spegne la Caccia.

## Vista JTDX: i nomi dei comandi

| Nella vista JTDX | Che cos'è |
|---|---|
| **W&P** | il pulsante W&P |
| **DXCC…** | la finestra **Locatori e DXCC** (quadrati e paesi lavorati e confermati sulla mappa) |
| **Ricercati** (casella) | accende e spegne la **Caccia W&P+** |
| **AutoTX** | **Auto Seq** |
| **SkipTx1** | si parte da Tx2, senza Tx1 (come il doppio clic su Tx1) |
| **1 QSO** | *Disabilita Tx dopo l'invio 73* |
| **Risp. B4** | contrario di *Ignora le stazioni lavorate prima sulla banda* |

# Esempi di QSO

Negli esempi la tua stazione è **IZ0TST** in **JN61**; i nominativi sono di fantasia. «←» è ciò che ricevi, «→» ciò che trasmetti.

## 1. W&P con «CQ: il primo», in FT8

Abilita TX spenta, «CQ: il primo», premi **W&P** (verde; Abilita TX arancione).

```
150000 ← CQ DL1ABC JO62          il W&P sceglie DL1ABC, Abilita TX si accende
150015 → DL1ABC IZ0TST JN61      Tx1; 3 s dopo la scelta il W&P si spegne
150030 ← IZ0TST DL1ABC -12       risponde: l'attesa della risposta si annulla
150045 → DL1ABC IZ0TST R-08      Tx3
150100 ← IZ0TST DL1ABC RR73
150115 → DL1ABC IZ0TST 73        Tx5, il QSO va nel log come al solito
```

Con **SkipTx1** (o il doppio clic su Tx1) la prima trasmissione è già il rapporto (Tx2: «DL1ABC IZ0TST -10»).

## 2. «CQ: distanza massima» con più CQ nello stesso periodo

```
150000 ← CQ EA1XYZ IN73          1500 km circa
150000 ← CQ JA1ABC PM95          9600 km circa
150000 ← CQ W1AW                 senza locatore: saltato
150000 ← CQ LZ1ABC KN22          già nel log: saltato
```

Il W&P prende prima EA1XYZ, poi nello stesso giro di decodifica JA1ABC lo sostituisce perché è più lontano: si chiama **JA1ABC**. La sostituzione vale solo se le due righe arrivano nella stessa passata del decoder, entro i 3 secondi dalla prima scelta.

## 3. CQ direzionali

Sei in Europa, *CQ direzionali solo se per me* acceso:

```
150000 ← CQ NA K1ABC FN42        CQ per il Nord America: saltato
150000 ← CQ DX F1ABC JN18        CQ DX da un europeo: saltato
150000 ← CQ DX JA1ABC PM95       CQ DX da un altro continente: si chiama
```

## 4. Il DX lavora un'altra stazione (pausa accesa)

```
150015 → JA1ABC IZ0TST JN61      Tx1
150030 ← OH1XYZ JA1ABC -15       il DX risponde a un altro
150045   (non trasmetti: Abilita TX resta accesa, l'attesa si allunga)
150100 ← OH1XYZ JA1ABC RR73      ha chiuso con l'altro
150115 → JA1ABC IZ0TST JN61      riprendi a chiamare
```

## 5. Nessuna risposta

```
150015 → DL1ABC IZ0TST JN61
150045 → DL1ABC IZ0TST JN61
150115 → DL1ABC IZ0TST JN61
         dopo circa 93 s (3 o 4 chiamate) senza risposta Abilita TX si spegne
```

Il W&P era già spento (si spegne dopo la scelta): per aspettare un altro CQ premi di nuovo **W&P**.

# Errori comuni e domande frequenti

**Premo W&P e resta spento.**
Controlla, nell'ordine: «CQ:» non deve essere *CQ: nessuno*; **Abilita TX** deve essere spenta; **Funzioni di attesa (Wait)** accesa; non devi essere in modo **Fox**. Un fumetto dice quale manca.

**Non vedo il pulsante W&P.**
O sei in un modo senza risposta automatica al CQ (WSPR, FST4W, Echo, JT4): lì è nascosto e torna in FT8/FT4. Oppure sei nella **Vista 1024**, o in vista compatta o MSHV con la finestra stretta: lì usa **☰ › Automatismi › Wait and Pounce**.

**Il W&P è verde ma non chiama nessuno.**
- **Auto Seq** spento: la tendina «CQ:» sparisce e la scelta non avviene.
- I CQ che senti sono **nascosti o ignorati** dai filtri, o sono **già nel log** (con le regole diverse da «il primo»).
- Con «distanza massima» i CQ **senza locatore** non contano.
- Sono **CQ direzionali** non per te.
- Sei in **modo SWL**.

**Il W&P si è spento da solo.**
È normale: dopo aver scelto una stazione si spegne (circa 3 secondi dopo). Si spegne anche con Ferma TX, con Stop, con un doppio clic su una riga, con un clic su Tx1–Tx6 o se scrivi a mano nel Nominativo DX.

**Ha chiamato una stazione che avevo già lavorato.**
Con «CQ: il primo» il già lavorato non viene saltato. Usa un'altra voce di «CQ:» oppure accendi **Ignora le stazioni lavorate prima sulla banda** (finestra Filtri; nella vista JTDX spegni **Risp. B4**) o **Nascondi le stazioni lavorate prima sulla banda**, che le toglie anche dalla vista. Nella 1.9.0 *Ignora* funzionava solo in MSK144.

**Abilita TX è arancione.**
Vuol dire che il W&P è armato e aspetta. Diventa rossa quando sceglie una stazione e trasmette.

**Il tasto destro su Abilita TX non arma più il W&P.**
È voluto: il tasto destro è l'**aggancio** del nominativo scritto in Nominativo DX. Il W&P ha il suo pulsante.

**Voglio rispondere sempre allo stesso DX, anche dopo un po'.**
Usa l'**aggancio** (tasto destro su Abilita TX): resta armato anche dopo il watchdog. Il W&P invece prende un CQ qualsiasi: una volta sola, o più volte con la casella «resta armato».

**Voglio che NBMODES cacci da solo per un'ora.**
Usa la **Caccia W&P+** (solo FT8/FT4), con il limite di QSO e lo stop per inattività accesi. Restare davanti alla radio è comunque responsabilità dell'operatore.

**Posso tenere accesi W&P e Caccia insieme?**
Sono due comandi separati e la Caccia non tocca il W&P. Conviene accenderne uno solo, per sapere chi sta decidendo la chiamata.

**Il W&P chiama CQ?**
No. Il W&P risponde ai CQ degli altri. Chi fa CQ da solo è la **Caccia W&P+** (Auto CQ). Quando chiami CQ tu, a chi ti risponde pensa l'auto-sequenza con «CQ:», oppure il **Multi Answer**.

**Dove vedo che cosa ha deciso il programma?**
Nel registro dettagliato `NBMODES-verbose.log` (cartella dati `%LOCALAPPDATA%\NBMODES-IC8TEM`, orari UTC): righe «Wait and Pounce…», «W&P: …», «TX: …», «CACCIA …» e «CQ DXCC+Dist: scelto …». È la prima cosa da mandare quando qualcosa non va.
