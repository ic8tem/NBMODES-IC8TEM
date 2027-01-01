# NBMODES-IC8TEM – commit mancanti

## Domande e risposte del 30/12 sera (IC8TEM: «fammi 4 domande…», «fammi 16 domande su zone oscure del programma»)

Decise da IC8TEM: le domande non si rifanno. Senza altra indicazione sono per la 1.19.0; per la 1.18.0 ci sono 841, 857, 858 e 870.

- **[SCRITTA il 30/12, 1.18, da provare] 858**, stati USA mancanti nel log: comando nel menu della finestra Log, solo i QSO senza stato, dal quadrato e da CALL3, coi numeri prima, la conferma e la copia del log.
- **[SCRITTA il 30/12, 1.18, da provare] 870**, WAV salvati conservati un giorno solo («inserisci anche il salvataggio solo 1 giorno dei wave»).
- **[1.19, FATTA il 31/12, non provata in aria] 921**, avviso «ti chiama» con «CQ: nessuno» (IC8TEM, 30/12: «Sì, nella 1.19»; segnalazione di IZ0BTV: «chiamo CQ JA, mi rispondono ma lui continua a chiamare»). 1.17.0, FT8 in 30 m, 21:59:00 e 21:59:30 UTC: JG1INC chiama, la scelta è «CQ: nessuno» e il CQ riparte; il programma fa il suo dovere, ma l'avviso (`nbmCqNoneNote`, `widgets/mainwindow_v768.cpp`) dura 10 s e torna al massimo ogni 10 minuti. Da fare: l'avviso resta a video finché qualcuno mi chiama e sparisce quando rispondo, cambio la scelta, fermo la TX o non chiama più nessuno. Niente risposte automatiche in più. Da unire con la 874 (avvisi a turno, «1 di 2»).
- **[FATTA il 31/12 per la 1.19, da guardare a video] 924**, già lavorati barrati in ogni messaggio, non solo CQ e 73 (IZ8EDJ; IC8TEM: «devono avere sempre il barrato»); anche chi chiama me, che resta rosso.
- **[1.19, FATTA il 31/12, non provata in aria] 859**, Wait and Pounce: casella «resta armato» (spenta di serie, si ferma col watchdog); insistenza uguale a «Ripetizioni senza risposta»; se il DX risponde a un altro aspetta e richiama; già lavorate sulla banda saltate di serie.
- **[1.19, FATTA il 31/12, non provata in aria] 860**, FT4: slot simultanei della Multi Answer, coi limiti dell'FT8, spenti di serie. **[1.19, FATTA il 31/12, non provata in aria] 861**, FT4: più segnali deboli, misurando righe false e CPU. Risposto no: ripetizioni separate dall'FT8, avviso «DX attivo anche in FT8».
- **[FATTA il 31/12 per la 1.19, da guardare a video] 864**, due temi ad alto contrasto, nero con comandi gialli e bianco con comandi blu scuro («INIZIA 864», dopo il bozzetto). Nella 1.19 si curano «tutte» le viste.
- **[1.19, FATTA il 31/12] 869**, riascolto e nuova decodifica degli ultimi 10 minuti, spento di serie, solo ricezione.
- **[1.19, FATTA il 31/12] 874**, riquadro rosso: gli avvisi a turno, «1 di 2», nessuno va perso (comprende la 594).
- **[1.19, FATTA il 31/12, non provata in rete] 875**, cambio del profilo leggero: chat KST e DM4X si ricollegano da sole col nominativo nuovo, senza mandare messaggi.
- **[GIÀ FATTA il 22/12 con la 592, `test_nbm_reconnect`] 876**, Test CAT e poi Annulla: la radio di prima si ricollega da sola (la 592). Il Monitor che si riaccende al ritorno della radio resta «come oggi»: quel punto della 591 è chiuso.
- **[GIÀ FATTA il 23/12 con la 701] 877**, Fox: la risposta debole di chi è già in QSO passa subito (la 701).
- **[1.19, FATTA il 31/12, non provata con l'SDR vero] 883**, linguetta della banda larga cambiata in TX: avviso, e cambio da solo a fine trasmissione.
- **[1.19, FATTA il 31/12, non provata in aria] 884**, slot ridotti con un RR73 ancora da mandare: prima l'RR73, poi scendono (il caso XFAIL di `test_nbm_multianswer_sim`).
- **[1.19, FATTA e unita il 31/12] 885**, registro dettagliato scritto a gruppi ogni 2 secondi, errori e avvisi subito (la E1).
- **[1.19, FATTE e unite il 31/12; A13 decisa il 31/12: «Togli quelli inutili»] 886**, meno righe di codice; **887**, CPU, GPU e RAM («prepara le ottimizzazioni di righe di codice, oltre alle ottimizzazioni di cpu gpu ram»): prima lo studio `docs/STUDIO-886-887-OTTIMIZZAZIONI.md`, poi un pezzo per volta, con prove e misure prima e dopo.
- **[DA FARE, 1.19] 921**, avviso «ti chiama» con «CQ: nessuno» (IC8TEM, 30/12: «Sì, nella 1.19»; segnalazione di IZ0BTV: «chiamo CQ JA, mi rispondono ma lui continua a chiamare»). 1.17.0, FT8 in 30 m, 21:59:00 e 21:59:30 UTC: JG1INC chiama, la scelta è «CQ: nessuno» e il CQ riparte; il programma fa il suo dovere, ma l'avviso (`nbmCqNoneNote`, `widgets/mainwindow_v768.cpp`) dura 10 s e torna al massimo ogni 10 minuti. Da fare: l'avviso resta a video finché qualcuno mi chiama e sparisce quando rispondo, cambio la scelta, fermo la TX o non chiama più nessuno. Niente risposte automatiche in più. Da unire con la 874 (avvisi a turno, «1 di 2»).
- **[FATTA il 31/12 per la 1.19, da guardare a video] 862**, righe alterne in Attività di banda, scelta spenta di serie. **[FATTA il 31/12 per la 1.19, da guardare a video] 863**, Ctrl e rotella cambiano la grandezza del carattere delle decodifiche, Ctrl+0 torna a quella delle Impostazioni.
- **[FATTA il 31/12 per la 1.19, da guardare a video] 865**, Q65 EME, fine della finestra comune della Luna: «avvisi 10min 3min 1min». **[FATTA il 31/12 per la 1.19, da guardare a video] 866**, contatore dei periodi sommati accanto ad «Abilita Media», pari e dispari separati. Risposto no: riga fissa coi dati della Luna. Priorità del Q65: EME.
- **[FATTA il 31/12 per la 1.19, da guardare a video] 867**, tabella dei 50 stati USA per banda dal log («Solo stati USA»). Risposto no: log in comune fra due PC.
- **[FATTA il 31/12 per la 1.19, da guardare a video] 868**, segnalazione di un problema: «Crea pacchetto per l'assistenza» c'è già; manca la foto della finestra e una voce facile da trovare.
- **[FATTA il 31/12 per la 1.19, da guardare a video] 871**, righe nascoste dai filtri: JTAlert e GridTracker le ricevono lo stesso (prima controllare che cosa succede oggi).
- **[FATTA il 31/12 per la 1.19, da guardare a video] 872**, ricezione da KiwiSDR: niente spot a PSK Reporter.
- **[FATTA il 31/12 per la 1.19, da guardare a video] 873**, «IZ0DZX JN61FW»: il paese viene dal nominativo (seguito della 844).
- **[FATTA il 31/12 per la 1.19, da guardare a video] 878**, importazione dei colori da JTDX: il verde di serie si corregge nei temi scuri. **[FATTA il 31/12 per la 1.19, da guardare a video] 879**, «Colori di serie» uguali alla prima installazione.
- **[FATTA il 31/12 per la 1.19, da guardare a video] 880**, vista JTDX stretta: resta il livello audio.
- **[FATTA il 31/12 per la 1.19, da guardare a video] 881**, importazione da Log4OM senza banda: si ricava dalla frequenza; senza frequenza il QSO si salta e si conta.
- **[FATTA il 31/12 per la 1.19, da guardare a video] 882**, configurazioni di WSJT-X importate come profili completi, scelte da un elenco.

**Decoder FT8** (IC8TEM: «fammi 16 domande per ottimizzazione e miglioramento decoder ft8»). Priorità: «Più segnali deboli», fino al 25% di CPU in più sui PC veloci, niente in più sui PC vecchi. Ogni voce entra solo con righe vere in più e nessuna falsa in più, misurate.

- **[1.19, FATTA il 30/12, non provata in aria] 888**, metrica di Bessel in aggiunta alla fase tardiva, automatica sui PC veloci (dalla 762).
- **[FATTA l'1/1/2027, 1.19, da provare con una radio vera] 926**, guardiano del PTT (`nbm-ptt-guard.exe`, solo Windows): se NBMODES cade in TX col PTT via CAT, toglie il PTT. Prove ed elenco per la radio vera: `docs/STUDIO-926-GUARDIANO-PTT.md`.
- **[DA FARE, 1.19, decisa il 31/12] 927**, TX ferma dopo N minuti senza mouse o tastiera, a QSO finito; scelta nelle Impostazioni, spenta di serie.
- **[DA FARE, 1.19, decisa il 31/12] 928**, decoder WSPR guasto o mancante: NBMODES resta aperto, ferma la TX, avvisa e riprova al periodo dopo.
- **[FATTA l'1/1 per la 1.19, da compilare e guardare a video] 929**, su Windows, decoder che non riparte: riprove a 5, 15 e 60 s come su Mac e Linux, poi NBMODES resta aperto con TX ferma e pulsante «Riprova».
- **[FATTA l'1/1 per la 1.19, da compilare e guardare a video] 930**, impostazioni e `.lastgood` rovinate: rimettere da solo la copia giornaliera buona più recente e dirlo.
- **[FATTA l'1/1 per la 1.19, da compilare e guardare a video] 931**, FT8 e FT4, decoder già al minimo e ancora in ritardo: avviso una volta per sessione, con la proposta del «Decoder leggero».
- **[FATTA l'1/1 per la 1.19, da compilare e guardare a video] 932**, registrazioni WAV: tetto di 5 GB, regolabile, via le più vecchie; restano i 7 giorni e la regola dei 500 MB.
- **[DA FARE, 1.19, decisa l'1/1] 933**, Multi Answer sempre spenta all'avvio.
- **[DA FARE, 1.19, decisa l'1/1] 934**, PC sveglio col Monitor acceso; lo schermo può spegnersi.
- **[DA FARE, 1.19, decisa l'1/1] 935**, «Vuoi chiudere?» in TX o a metà QSO: dice «QSO in corso con…» e offre «Chiudi a fine QSO»; Arresta TX resta raggiungibile.
- **[DA FARE, 1.19, decisa l'1/1] 936**, comando UDP «Close» degli altri programmi: ignorato sempre.
- **[DA FARE, 1.19, decisa l'1/1] 937**, Hound: i 5 minuti fissi della chiamata diventano un valore nelle Impostazioni, 5 di serie.
- **[DA FARE, 1.19, decisa l'1/1] 938**, filtro a priori senza rete: le righe deboli dirette a me si vedono in grigio con «?», senza risposta automatica.
- **[DA FARE, 1.19, decisa l'1/1] 929**, su Windows, decoder che non riparte: riprove a 5, 15 e 60 s come su Mac e Linux, poi NBMODES resta aperto con TX ferma e pulsante «Riprova».
- **[DA FARE, 1.19, decisa l'1/1] 930**, impostazioni e `.lastgood` rovinate: rimettere da solo la copia giornaliera buona più recente e dirlo.
- **[DA FARE, 1.19, decisa l'1/1] 931**, FT8 e FT4, decoder già al minimo e ancora in ritardo: avviso una volta per sessione, con la proposta del «Decoder leggero».
- **[DA FARE, 1.19, decisa l'1/1] 932**, registrazioni WAV: tetto di 5 GB, regolabile, via le più vecchie; restano i 7 giorni e la regola dei 500 MB.
- **[FATTA l'1/1 per la 1.19, da guardare a video] 933**, Multi Answer sempre spenta all'avvio, anche dopo un aggiornamento o un cambio di configurazione o di profilo completo (il cambio di vista non la tocca); le opzioni restano salvate; l'importazione da MSHV non la accende più.
- **[FATTA l'1/1 per la 1.19, solo Windows, da provare su un PC che va in standby] 934**, PC sveglio col Monitor acceso (e in TX); lo schermo può spegnersi. Si lascia 30 s dopo il Monitor spento e subito in chiusura; lo standby chiesto dall'operatore funziona sempre.
- **[FATTA l'1/1 per la 1.19, da guardare a video e in aria] 935**, «Vuoi chiudere?» in TX o a metà QSO: dice «QSO in corso con…» e offre «Chiudi a fine QSO» (Invio) e «Arresta Tx». Si chiude a QSO registrato e ultimo messaggio partito, al massimo dopo 5 minuti (8 periodi nei modi lenti, mai oltre 30 minuti); «Non chiudere» e Arresta TX annullano. Windows che si spegne e aggiornamento: nessuna domanda, come prima.
- **[FATTA l'1/1 per la 1.19] 936**, comando UDP «Close» degli altri programmi: ignorato sempre, con una riga nel registro (al massimo una al minuto).
- **[FATTA l'1/1 per la 1.19] 937**, Hound: i 5 minuti fissi della chiamata diventano un valore nelle Impostazioni (Avanzate › Attività operativa speciale, da 1 a 30 minuti), 5 di serie.
- **[FATTA l'1/1 per la 1.19] 938**, filtro a priori senza un elenco recente di PSK Reporter: le righe deboli dirette a me si vedono in grigio con «[?]», senza risposta automatica, Multi Answer, log né avvisi. In Fox no.
- **[DA FARE, 1.19, decisa l'1/1] 939**, eQSL automatico: coda su disco, nuovi tentativi e avviso, anche per la password rifiutata.
- **[DA FARE, 1.19, decisa l'1/1] 940**, QSO corretto nella finestra Log: chiede se rimandarlo ai servizi accesi; quello sbagliato già online si toglie a mano.
- **[DA FARE, 1.19, decisa l'1/1] 941**, finestra Log: vista «Non inviati» coi QSO rifiutati, il motivo e «Rimanda».
- **[DA FARE, 1.19, decisa l'1/1] 942**, password di eQSL nel portachiavi e non più in chiaro nel .ini.
- **[1.19, FATTA l'1/1, provata solo con un server finto] 939**, eQSL automatico: coda su disco, nuovi tentativi e avviso, anche per la password rifiutata.
- **[1.19, FATTA l'1/1, provata solo con un server finto; la domanda a video è da vedere] 940**, QSO corretto nella finestra Log: chiede se rimandarlo ai servizi accesi; quello sbagliato già online si toglie a mano.
- **[1.19, FATTA l'1/1, provata con server e TQSL finti; la finestra a video è da vedere] 941**, finestra Log: vista «Non inviati» coi QSO rifiutati, il motivo e «Rimanda».
- **[1.19, FATTA l'1/1, provata con portachiavi finto e con voci di prova; le Impostazioni a video sono da vedere] 942**, password di eQSL nel portachiavi e non più in chiaro nel .ini.
- **[1.19, FATTA l'1/1/2027, non provata in aria] 927**, TX ferma dopo N minuti senza mouse o tastiera su NBMODES, a QSO finito; Impostazioni › Generale, spenta di serie.
- **[1.19, FATTA l'1/1/2027, non provata in aria] 928**, decoder WSPR guasto o mancante: NBMODES resta aperto, ferma TX e beacon, avvisa una volta e riprova al periodo dopo.
- **[DA FARE, 1.19, decisa il 31/12] 925**, motori MSHV: ognuno impegna circa 390 MB e ne usa circa 70. Ridurre la memoria impegnata, conta sui PC da 4 GB («Sì, nella 1.19»). MSHV non si spegne mai e le decodifiche restano identiche.
- **[1.19, FATTA il 31/12, non provata in aria] 889**, fase tardiva anche sull'audio ripulito (dalla 762); IC8TEM: «Sì, mettila», «Sì, solo PC veloci».
- **[1.19, FATTA il 31/12 col tempo di oggi; il tempo in più non si fa: IC8TEM ha scelto la 889] 890**, segnali sovrapposti: sottrazione più precisa, studio e misure.
- **[DA FARE] 763**, passaggio coerente: si comincia dal QO-100.
- **[1.19, FATTA il 31/12, non provata in aria] 891**, nominativo mai sentito trovato dalla fase tardiva: riga con «?», se il formato e il paese sono veri, mai nelle risposte automatiche.
- **[1.19, FATTA il 31/12, non provata in aria] 892**, risultato sempre uguale coi file WAV; in aria resta com'è (la 690).
- **[1.19, FATTA il 31/12, non provata in aria] 893**, durante un QSO si legge prima la zona attorno alla frequenza RX, stesse righe in tutto.
- **[1.19, FATTA il 31/12, non provata in aria; fatta in altro modo] 894**, PC a 2 core: MSHV della fase tardiva salta dove il segnale è già stato letto, senza spegnersi mai e senza perdere righe.
- **[1.19, FATTA il 31/12, non provata in aria] 895**, dB uguali a WSJT-X.
- **[1.19, FATTA il 31/12] 896**, confronto di notte fra una versione e la precedente sulle stesse registrazioni. **897**, registrazioni da raccogliere: 6 metri in sporadico e QO-100.
- Risposto no: media FT8 su più periodi, recupero del drift più esteso, righe (L) spostate nel loro periodo.

**Meteor scatter** (IC8TEM: «fammi 16 domande per migliore decodifica msk144 e fsk441»). Priorità: «Più ping deboli». Le prove entrano solo con righe vere in più e nessuna falsa in più.

- **[1.18] 898**, FSK441: secondo decoder (N) acceso di serie («Sì, subito»). **[FATTA il 30/12 per la 1.19, da provare in aria] 899**, una riga (N) intera, coi due nominativi giusti, guida la sequenza.
- **[FATTA il 30/12 per la 1.19, da provare in aria] 900**, MSK144: aiuto coi due nominativi noti (AP), righe con la sigla a2, solo in aggiunta. Banco (`tools/msk_mobile/banco.cpp`, segnali finti, F Tol 100): coi ping del DX per me da 80-200 ms, fra 0 e -5 dB, 264 righe in più dove il decoder in tempo reale legge 38 dei 485 messaggi diversi; nessuna riga con un testo mai inviato. Stesso DX che chiama altri (216 ping): nessuna riga. MSHV escluso da queste scene, quindi parte del guadagno può essere già sua: le righe che ha letto MSHV non si ripetono. Prove: test_msk144_ap, test_nbm_msk_mobile_rows.
- **[DA FARE] 901**, MSK144: fase mobile anche nel decoder MSHV, dopo i riscontri in aria della 828.
- **[FATTA il 30/12 per la 1.19, da provare in aria] 902**, MSK144: segnale forte tolto per cercare quello sotto, solo in aggiunta. Banco (`tools/msk_mobile/banco_togli.cpp`, segnali finti, F Tol 200), sul codice del programma: con due segnali nello stesso ping (8 e 2 dB) si legge anche il secondo in 34 ping su 36, dove oggi (senza MSHV) se ne leggono 0; con un segnale solo nessuna riga in più. Nella prova di studio, con 5-15 dB di differenza dal più debole, 130 su 135; con segnali uguali il guadagno è piccolo, 5 su 27, perché ne legge già molti il decoder di oggi. Nessuna riga falsa. Il tempo di un blocco resta quello di un blocco non letto. Prova: test_msk144_under.
- **[FATTA il 30/12 per la 1.19, da guardare a video] 903**, ping forte non letto riprovato negli altri modi MS, spento di serie. **[904 FATTA il 30/12 per la 1.19, da guardare a video]**, MSK144 sui PC lenti: solo un avviso che suggerisce di stringere F Tol.
- **[FATTA il 30/12 per la 1.19, da guardare a video] 905**, FSK441: righe senza niente di riconoscibile in grigio, mai tolte (Attività di banda, anche righe ★).
- **[FATTA il 30/12 per la 1.19, da guardare a video] 906**, soglia «Auto» secondo il rumore, spenta di serie.
- **[FATTA il 30/12 per la 1.19, da guardare a video] 907**, FSK441: ZAP e NB2 anche in FSK441, spenti di serie. La somma delle ripetizioni dentro lo stesso ping è stata misurata e **non entra**: banco `tools/ms_bessel/banco_fsk_filtro.cpp`, ping finti da 200, 300 e 500 ms fra -1 e 2 dB, 15 scene da 40 periodi: 0 messaggi giusti in più oltre ai 457 letti oggi, e una sola riga proposta, sbagliata.
- **[FATTA il 30/12 per la 1.19, da guardare a video] 908**, elenco degli ultimi 20 ping non letti, da rileggere con un clic. Registrazioni: MSK144 in 2 metri.
- Risposto no: somma fra ping diversi (resta il divieto), messaggi Sh accesi da soli.

**Correzione d'errore (LDPC)** (IC8TEM: «fammi 4 domande su ldpc per migliorare decode»). Si comincia dall'FT8; entro il 25% di CPU in più, solo PC veloci; le righe di oggi restano tutte. Niente codice di Decodium (757).

- **[1.19, FATTA con la 888] 909**, FT8: passo profondo (OSD) anche lontano dalla frequenza RX, sui candidati migliori rimasti non letti. Prova con misure, entra se le false non aumentano.
- **[1.19, FATTA in FT8] 910**, messaggi al limite trovati dal passo profondo: riga grigia con «?», mai nelle risposte automatiche né a PSK Reporter.
- **[1.19, FATTA: FT8 con la 888, FT4 con la 861; non provata in aria] 911**, FT8 e FT4: più modi di pesare i bit (normale, Bessel, fase seguita) uniti prima della correzione, solo dove oggi non si legge niente. Insieme alle 888 e 763.
- **[1.19, FATTA] 912**, passo veloce (BP): continua solo se sta migliorando, si ferma prima se è inutile; se fallisce si ripete con pesi diversi prima del passo profondo.
- **[1.19, FATTA] 913**, secondo tentativo che pesa meno i pezzi coperti da scariche o da altri segnali, e di più i momenti forti (QSB).
- **[1.19, FATTA, da provare in aria] 914**, DX in QSO: confronto diretto col segnale delle risposte possibili (rapporto, RR73, 73), sigla AP e «?» se al limite. Può mandare avanti il QSO solo sopra una soglia severa, ricavata dalle misure.
- **[1.19, FATTA in FT8] 915**, nominativi letti senza dubbi negli ultimi minuti sulla stessa banda: aiuto quando richiamano CQ. Sigla «a7 (L)», al limite grigia con «?».
- **[1.19, FATTA in FT8] 916**, messaggi al limite: più controlli insieme (distanza dal segnale, formato, paese e locatore coerenti). Righe false in più accettate: nessuna.
- **[1.19, FATTA in FT8] 917**, passo profondo nella fase tardiva, righe con (L): prima chi chiama me e la zona della frequenza RX, poi i più forti. PC a 2 core: resta solo vicino alla frequenza RX.
- **[1.19, FATTA il 31/12, non provata in aria] 918**, FT4: motore sensibile più leggero, solo sui segnali più promettenti, sempre automatico. Con la 861 aggiunge solo 2 righe su 1130 periodi; IC8TEM il 31/12: «Sì, tienilo».
- **[1.19, FATTA il 31/12, non provata in aria] 919**, le migliorie che funzionano in FT8 e FT4 provate anche in MSK144: entra il passo profondo di correzione in coda alla fase mobile, col controllo dei falsi. La fase seguita c'era già (828), la metrica di Bessel no (823).
- **[1.19, FATTA il 31/12, da guardare a video] 920**, sicurezza della riga («sicura», «buona», «al limite») nel fumetto della riga.
- Conti più veloci nella correzione: solo se le righe restano identiche.

## Dopo la 1.17.0

- **[FATTA il 30/12, da provare in aria con un SDR vero] 851**, MSKMAP dopo le quattro risposte di IC8TEM: parte sempre in 2 m, doppio clic con nominativo, locatore e Tx1 pronto (TX spenta), un avviso in NBMODES per ogni stazione sentita su un'altra frequenza. Prove: test_nbm_mskmap_window, test_nbm_map65_window, test_nbm_iq_source, test_wsjtx_mskmap_qsy. IC8TEM lo proverà con un Airspy, un HackRF o simile.
- **[FATTA il 29/12, da guardare a video] 819**, tutte le viste a percentuali e pulsanti che si stringono (IC8TEM: «le percentuali devono essere un discorso per cui la GUI si rimodella sempre»). Regole in `docs/REQUISITI-IC8TEM.md`. Prove: test_nbm_percent_grid, test_nbm_shrink, test_wsjtx_percent_* (sette viste, italiano e tedesco, stringendo e allargando la finestra). Nessun testo nuovo da tradurre.
- **[FATTA il 29/12, da provare con un KiwiSDR vero e da guardare a video anche a 1024x768] 832**, KiwiSDR online facile da usare (IC8TEM: «come si fa? a me serve per gli sdr online»): indirizzo della pagina incollato così com'è, ricevitori usati e preferiti, pulsante per l'elenco pubblico. Prova: test_nbm_kiwi_panel. Tradotta in 36 lingue, passi nei manuali italiano e inglese (HTML e PDF da rifare). Prova di cinque minuti per IC8TEM in `docs/PROVA-832-KIWISDR.md`. WebSDR e OpenWebRX: solo studio, `docs/STUDIO-832-SDR-ONLINE.md`.
- **[FATTA il 29/12 con la voce 832] 830, seguito**, difetto del KiwiSDR diretto trovato dallo studio. Se chiude il gestore (minuti del giorno finiti, inattività, posti pieni, password, spento, indirizzo escluso) NBMODES non si ricollega più da solo: dice il motivo in un riquadro che resta e aspetta l'OK in File › Sorgente SDR in ricezione. Il limite del giorno e l'indirizzo escluso si ricordano per 24 ore anche riaprendo NBMODES. Anche una chiusura ordinata senza motivo ferma i tentativi. Da scrivere nelle novità: `http://nome` senza porta ora vuol dire porta 80, come nel browser (`nome` da solo resta 8073). Se cade la rete riprova dopo 15, 30, 60 e 120 s, al massimo quattro collegamenti (la lista nera scatta al quinto), poi si ferma e lo dice. Il conto vale per il ricevitore: non riparte quando NBMODES riapre la sorgente da solo (scheda audio, cambio di modo, banda larga). Provato (135 prove riuscite in sei programmi) solo con finti server su questo PC, mai con un KiwiSDR vero.
- **[STUDIO FATTO il 29/12, decide IC8TEM] 830**, browser interno per KiwiSDR e WebSDR (IC8TEM: «un browser interno al programma (edge webview o chromium) che si usi per aprire le pagine web kiwisdr o websdr per prelevare l'audio e tenere attivo il watchdog di disconnessione: che peso può avere sulla CPU GPU RAM»). Consiglio: niente browser, rifinire il KiwiSDR diretto che c'è già dalla 1.11.0. Il punto 1, difetto del KiwiSDR diretto, è corretto con la voce 832 (riga sopra). Da decidere: 2) rete caduta detta nella barra di stato anche mentre si riprova (oggi solo quando NBMODES si ferma); 3) prova con un ricevitore vero, dopo il punto 1; 4) costo della compressione nel manuale (−6% di decodifiche FT8, prova simulata). L'elenco dei preferiti è fatto (voce 832). Dettagli in `docs/STUDIO-830-BROWSER-WEBSDR.md`.
- **[FATTA il 29/12, da guardare a video anche a 1024x768] 815**, tutti i comandi in tutte le viste, quelli di un modo solo in quel modo (IC8TEM: «serve aggiungerli ovunque», «chiaro che solo i comandi per q65 vanno visti nel modo q65, ma in tutte le viste»). Prova: test_wsjtx_comandi_ovunque. Nessuna scritta nuova da tradurre; resta un paragrafo nei manuali italiano e inglese. Trovato misurando, c'era già nella 1.17.0 e non è toccato: MSHV in MSK144 a 1024x768, la disposizione automatica è al limite d'altezza e a parità di tutto esce a volte con 23 righe di Attività di banda e 4 di Frequenza RX, a volte con 13 e 13.
- **[FATTA il 29/12, da provare in aria] 811**, decodifiche Q65 e JT65 al sito LiveCQ di N6NU (IC8TEM: «deve poter scaricare le decodifiche sul sito livecq n6nu»). Casella spenta di serie. Prova: test_nbm_livecq (server finto, niente mandato al sito vero). Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare). Da vedere in aria: che il sito accetti e mostri il nome «NBMODES» nella colonna del programma.
- **[FATTA il 29/12, da guardare a video e provare in aria] 824**, finestra «LiveCQ (N6NU)…» in Accessori › Chat & Cluster: chi si sta sentendo sulla banda in uso (IC8TEM: «Tutte e due», poi «esplora il sito, ma direi di procedere comunque»). Lettura spenta di serie, solo a finestra aperta, una volta al minuto, mai durante decodifica o TX; il doppio clic non accende mai la TX. Prova: test_nbm_livecq_read (server finto). Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare). La lettura del sito non è documentata: se N6NU la cambia, la finestra dice che il sito non risponde.
- **[FATTA il 29/12, da provare coi ricevitori veri] 813**, più SDR in MAP65 e QMAP, finestra all'avvio con fonte e polarizzazione, due antenne (IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»). Dettagli in `docs/MAP65-QMAP-DA-SDR.md`. Resta: HTML e PDF dei manuali, le lingue oltre l'italiano, le foto della finestra, una prova con due antenne vere.
## Per la 1.18.0

- **[FATTA il 30/12, da provare con log veri] 846**, importazione QSO da Log4OM (frequenza in kHz) e da CQRLOG (giorno, ora, file `.cqrlog` della 4.0, MySQL). Prove: test_nbm_import, test_nbm_import_window. Resta: CQRLOG con un server MySQL vero; HTML e PDF dei manuali. Le ore senza fuso si leggono come UTC da ogni sorgente.
- **[FATTA il 30/12, da guardare a video] 849**, un solo spazio dopo il «~» nei due righi dei messaggi composti (IZ7NLJ: «togliamo uno spazio dopo il tilde nel messaggio composto SMSG»). Prova: test_displaytext. Nessuna scritta nuova da tradurre.
- **[FATTA il 30/12, da provare in aria] 844**, un italiano segnato Giappone (IZ7NLJ, Fabio: «continua il bug», riga «IZ0DZX JN61   Japan»). In un testo libero «nominativo locatore» il locatore passava per la stazione. Difetto ereditato da WSJT-X, mai segnalato né corretto prima; la voce 840 guarda un altro caso (locatore lontano dal paese). Prove: test_decoded_message_fields, test_nbm_grid_country, test_displaytext, test_decode_output_plan. Nessuna scritta nuova da tradurre.
- **[FATTA il 30/12, da guardare a video] 850**, verde del «già lavorato» nei temi scuri (IC8TEM: «correggi il verde del già lavorato nel tema scuro»). Da #00bf00 a #1a441a: il testo dei CQ passa da contrasto 1,8 a 8,2, e il verde non copre più le novità. Chi ha ancora il verde vecchio di serie passa al nuovo (una volta per profilo completo, `NBM/DarkWorkedGreenOnce`); un colore scelto a mano resta. Prove: test_nbm_notify_colors, test_nbm_profiles_everyLineProfiles.
- **[FATTA il 30/12, da guardare a video e con la scheda video] 848**, scala delle frequenze coi segni rosso (TX) e verde (RX) sopra la cascata, a scelta (IC8AIK, Mario: «le due tacche, le due spunte […] stanno giù, ma si possono riportare sopra»; IC8TEM: «è una scelta stilistica che cambio volentieri»). Voce nuova nel pulsante «Linee e ora» dello Spettro e in ☰ › Vista, spenta di serie. Prove: `test_widegraph_look` (scaleOnTop), `test_jtty_waterfall`, `test_wsjtx_waterfall_lines`, `test_wsjtx_menu_tips`. Tradotta in 36 lingue, manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 30/12, da guardare a video] 847**, «Colore su tutte le righe» acceso di serie (IK3BNO, Emiliano: «partire con impostazione di "colora tutti i righi" abilitata di default»; IC8TEM: «accendila anche per chi aggiorna, come Emiliano»). Una volta sola per profilo completo (`NBM/ColorEveryLineOnce`): chi poi la spegne la ritrova spenta, anche cambiando tema. La revisione delle impostazioni di serie resta 2, perché alzarla rimetterebbe anche i colori scelti dall'operatore. Prove: test_nbm_defaults, test_displaytext, test_nbm_profiles_everyLine*. HTML e PDF dei manuali da rifare.
- **[FATTA il 30/12, da provare in aria] 843**, Multi Answer a uno slot: la TX restava spenta dopo qualche QSO (IZ0BTV, Simone: «in multianswer dopo qualche cq e risposta devo riabilitare la TX»). Tre casi riprodotti e corretti; causa dello stop nel registro. Prove: test_wsjtx_ma_tx, test_nbm_log_guard. Resta: registro verboso di IZ0BTV per sapere quale dei tre era il suo.
- **[FATTA il 29/12, da provare con un cluster vero] 838**, spot automatico facoltativo sul DX cluster (IC8FAX: «nelle impostazioni generali del cluster inserisci pure la messa automatica dello spot sul cluster opzionale con un tickbox»). Spento di serie, parte quando il QSO va a log. Prova: test_nbm_auto_spot (cluster finto, mai uno vero). Tradotta in 36 lingue, manuali italiano e inglese (HTML e PDF da rifare). Con la Multi Answer parte uno spot per ogni stazione registrata.
- **[FATTA il 29/12, da guardare a video anche a 1024x768] 839**, finestra Telnet: carattere Courier New modificabile e impostazioni del cluster nella stessa finestra (IC8FAX: «il cluster può avere anche un carattere diverso, più vicino a courier new o simili, ma modificabile. unisci la finestra di impostazioni del cluster a quella del telnet visibile»). Prova: test_nbm_telnet_airdata. Tradotta in 36 lingue, manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 29/12, da guardare a video] 837**, finestra Log in ordine di data e ora (IC8FAX: «messa in ordine del log per data e ora»): il QSO più recente in alto, ore comprese. Prova: test_nbm_log_window. Nessuna scritta nuova; HTML e PDF dei manuali da rifare.
- **[FATTA il 29/12, da provare in aria con una radio vera] 842**, clic su FT8, FT4 e altri modi con la radio in LSB (IK0NHT: con la radio a 7077 in LSB, messa da QLog, il clic su FT8 o FT4 non la portava in digitale; e non deve forzarla sempre come JTDX). Il clic rimanda una volta USB o DATA, come nelle Impostazioni, anche con Abilita TX spento; senza clic la radio resta in SSB o CW. Prove: test_nbm_rig_mode_fix, test_configuration_radio.
- **[FATTA il 29/12, da provare con QRZ e Club Log veri] 835**, chiavi di QRZ.com e Club Log (IC8TEM: «problemi caricamento clublog e qrz.com», da IU8MHG (Gianni): «mi dice che è sempre che li mette in coda» e che la chiave è sbagliata, «su QRZ l'ho copiata gliel'ho messa e mi dice che no»). Resta: HTML e PDF dei manuali e le altre 19 lingue del manuale.
- **[VALUTATA il 30/12, la modifica aspetta il sì di IC8TEM; numeri in docs/STUDIO-841-STATO-USA.md] 841**, lo stato USA più corretto (IC8TEM: «serve pure fare la valutazione del più corretto stato usa verificando dal database call3 e/o dall'assegnazione dei quadrati»). Oggi lo stato viene dal locatore a 4 caratteri della riga (`AD1CCty::findState`), ma un quadrato può stare in più stati; la tabella `state_data.bin` ha anche 92.058 locatori a 6 caratteri con lo stato esatto. Da valutare e misurare su copie dei registri: 1) se CALL3.TXT ha per quel nominativo un locatore a 6 caratteri dentro lo stesso quadrato, lo stato esatto da lì; 2) se il quadrato decodificato è un altro (stazione spostata), vale il quadrato; 3) quadrato in un solo stato: certo; in più stati e senza CALL3: stato probabile, da segnare come tale. Contare quante righe cambiano stato e quante restano ambigue, e guardare gli effetti su colori, Caccia per stati (804) e log.
- **[FATTA il 29/12, da compilare e provare] 840**, congruenza fra paese e locatore (IC8TEM: «si potrebbe fare un controllo di congruenza della decodifica tra paese e locatore?», «Sì, falla»; riga «IZ7NLJ DG1DBO R PB21 ? a2 Germany»). Solo FT8 e FT4. Tabella dei campi per paese pronta nel programma (`widgets/NbmGridCountryData.hpp`, generata da `tools/campi-paesi/genera.mjs` col CALL3.TXT di serie). Segno «⚠ locatore?» accanto al paese, col fumetto; niente quadrato nuovo, spot PSK Reporter né risposte automatiche (Multi Answer, Caccia, Wait and Pounce, Best S+P, Ricercati); il clic vale sempre. Risentito in un altro periodo con lo stesso locatore: il segno sparisce. Registro di dicembre: 19 righe segnate su 720.294. Test `test_nbm_grid_country` e `test_displaytext`. Resta: le altre 19 lingue dei manuali, HTML e PDF, foto a video. **Revisione del 30/12**: la riga falsa entrava nella memoria dei locatori e poi si assolveva da sola, quindi Multi Answer, Caccia e spot partivano lo stesso: ora un locatore dubbio non si ricorda (`nbmObserveGrid`, anche nella fase tardiva). Chi risponde debole con la sigla a1-a6 si conferma al secondo periodo; Samoa Americane e gli altri possedimenti hanno il loro campo; tolti i campi isolati di CALL3 (tedeschi in Giappone); protetto anche lo spot dell'ascolto a banda larga. Prove `doubtSurvivesHistory` e `weakCallerConfirms`.
- **[STUDIO FATTO il 29/12, decide IC8TEM] 836**, altre parti in programmi a parte per alleggerire FT8/FT4 in HF (IC8TEM: «studia se altre porzioni di codice possano essere esternabili in eseguibili ulteriori»). Conviene solo il motore MSHV della fase tardiva; intanto liberarlo quando non serve (nella 834). Dettagli in `docs/STUDIO-836-ESEGUIBILI-A-PARTE.md`.
- **[DA FARE, dopo la 833 e le voci aperte] 834**, rilettura del codice riga per riga e ottimizzazioni CPU, GPU e RAM (IC8TEM: «DOPO LA 833 serve una ottimizzazione del codice: potresti leggerlo riga per riga e valutare se si possano fare ottimizzazioni, al costo di fare prove in locale. poi dopo questo provare le ottimizzazioni CPU GPU RAM»). Piano in `docs/PIANO-834-OTTIMIZZAZIONI.md`.
- **[FATTA il 29/12, da provare con IC-7610, transverter e SDR veri, e da guardare a video a 1024x768] 829**, ascolto a banda larga a linguette: HF e 50 MHz, VHF con transverter, MAP65 / QMAP (IC8TEM, da IK0NHT: «l'ascolto banda larga in ft8 hf-50 non deve poter confondere eventuale ascolto con transverter o ascolto utile a qmap o map65»). Prove: test_nbm_wide_use, test_nbm_wide_modes, test_nbm_tci_wide, test_nbm_iq_out_sdr. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare). Resta: la pagina MSK144, quando il motore della voce 820 sarà unito (`WideTabs::setMsk144Page`).
- **[FATTA il 29/12, da provare in aria] 831**, Multi Answer a più slot: 73 (Tx5) a chi ha già mandato RR73 (IW0QOX, Andrea). HTML e PDF dei manuali da rifare. **Da decidere (IC8TEM)**: con più slot l'onda ha il picco di uno slot solo, ma la potenza media cala (−3 dB con 2 slot, −4,8 con 3) e batte 60 volte al secondo fra zero e il massimo; IW0QOX vede ballare il ROS e il suo lineare va in protezione. Vol TX non viene toccato dalla Multi Answer.
- **[FATTA il 29/12, da provare con l'IC-7610 vera] 833**, «IC-7610 (automatico)», ibrido fra la DLL ExtIO di Icom e la FTD3XX.dll (IK0XBX; IC8TEM: «crea un ibrido di funzionamento, per piacere»). Prove con DLL finte: test_nbm_ic7610_auto, test_nbm_extio_bridge, test_nbm_d3xx_find. Tradotta in 36 lingue, scheda e manuali italiano e inglese. Resta: 1) la prova di IK0XBX; 2) sapere se la DLL vera di Icom trova da sola la FTD3XX.dll nella sottocartella (NBMODES comunque gliela carica prima); 3) la finestra da guardare a video.
## Per la 1.18.0

- **[FATTA il 29/12, da provare in aria] 828**, MSK144 «fase mobile»: seconda possibilità sui ping che il decoder di oggi non legge, solo in aggiunta (dallo studio della voce 823). Prove: test_msk144_mobile_phase, test_nbm_msk_mobile_rows. Resta: prova in aria e su un PC vero a 2 core; paragrafo nei manuali italiano e inglese (HTML e PDF da rifare, altre lingue da tradurre).
- **[FATTA il 29/12] 826**, capitolo e scheda PDF «IC-7610 usata come SDR» (IK0XBX, Francesco), italiano e inglese. Resta: tradurre il capitolo nelle altre 19 lingue e rifare HTML e PDF; prova con la radio di NBMODES a 32 bit e di Windows 7.
- **[FATTA il 29/12, da provare con radio e SDR veri] 821**, MAP65 e QMAP con l'SDR sull'uscita IF della radio (IC8TEM: «dove usi una EXTIO che si collega ad un SDR che viene dichiarato come sintonizzato sulla IF della radio, questo lo accerti nel popup iniziale»). L'SDR resta fermo e la frequenza segue la radio. Prove: test_nbm_if_tap, test_nbm_iq_out_sdr, test_nbm_iq_source, test_nbm_map65_window, test_map65_pass_snapshots, i «movedIf» di test_nbm_iq_map65 e test_nbm_iq_qmap. Dettagli in `docs/MAP65-QMAP-DA-SDR.md`. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare). Da guardare a video: popup e finestra a 1024x768.
- **[FATTA il 30/12, da confermare con DK5EW e da guardare a video] 845**, profili per due radio (DK5EW: «it says "IC-9700", but the CAT settings are still set to the FTDX10»): i suoi due profili erano leggeri. «Trasforma in profilo per una radio…», avviso nelle Impostazioni, radio scritta negli elenchi. Prove: test_nbm_profiles, test_nbm_full_profiles, test_nbm_subprofiles. Resta: le lingue oltre l'italiano, HTML e PDF dei manuali, la prova con due radio vere.
- **[FATTA il 29/12, da confermare con DK5EW] 825**, creazione dei profili per IC-9700 e FTDX-10 (IC8TEM: «errori nella creazione profili per ic9700 e ftdx10»). Il testo dell'errore non si conosce: corretti tre difetti trovati nella creazione, ma nessuno è accertato come il suo. Prove: test_nbm_profiles (ic9700AndFtdx10, plusLeadsToTheRadioProfile), test_nbm_multi_settings (radioNames), test_nbm_instance_lock. Resta: la foto o il testo dell'errore di DK5EW, le lingue oltre l'italiano, HTML e PDF dei manuali, la finestra «Nuovo profilo» da guardare a video.
- **[FATTA il 29/12, da guardare a video e da confermare con DD0VF] 827**, data limite «fino al», anche futura, per gli utenti LoTW, e rimando «Opzioni LoTW…» accanto ai Filtri in tutte le viste (IC8TEM: «dd0vf chiede di applicare una data futura entro la quale sondare se l'utente sia lotw o meno. lo aggiungiamo come ulteriore opzione. poi dove c'è la scheda filtri inseriamo anche il rimando opzioni. ciò vuol dire che inserisci in tutte le gui»). Spenta di serie. Prove: test_lotw_users, test_nbm_cfg_more, test_wsjtx_lotw_rimandi_it e _de. Tradotta in 36 lingue, paragrafi nei manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 29/12, da guardare a video anche a 1024x768] 817**, avviso con Hound o SuperHound sulla frequenza di chiamata FT8 (IC8TEM: «nella 1.18 inserisci un popup per avviso hound o superhound sulla freq di chiamata»). Prove: test_nbm_hound_freq, test_wsjtx_hound_freq. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare).
## Per la 1.18.0

- **[FATTA il 29/12, da provare in aria con un SDR vero] 820**, per la 1.18.0 (IC8TEM, 29/12: «si dentro 1.18 come eseguibile ulteriore»), programma nuovo MSKMAP: MSK144 su circa 88 kHz insieme, anche fuori dalla frequenza di chiamata (IC8TEM: «un esecutivo a parte per msk144 che sia simile ad un map65 o al qmap»). Si apre da «MAP65 / QMAP dall'SDR»; doppio clic = NBMODES su quella frequenza, mai in TX. Prove: test_nbm_mskmap_engine, test_nbm_mskmap_window, test_wsjtx_mskmap_qsy. Numeri, limiti sui PC a 2 core e aggancio per la voce 829 in `docs/STUDIO-820-MSK144-BANDA-LARGA.md`. Resta: titolo e menu della finestra senza il nome MSKMAP, testi nelle lingue oltre l'italiano, HTML e PDF dei manuali, uno sguardo a video.
- **[FATTA il 29/12, da guardare a video in tutte le viste a 1024x768] 818**, contatore dei QSO e dei quadrati per modo, da una data scelta (IC8TEM: «Sì, mettilo»; idea di PA1HD). Prove: test_nbm_qso_count, test_worked_before_adif, test_nbm_log_reset_sim, test_wsjtx_comandi_viste (la scritta non copre niente in nessuna vista a 1024x768; in MSHV quasi sempre non ha posto). Misure con 100.000 QSO inventati: circa 90 ms in più sui 6 s della lettura del log, fuori dal filo della finestra; 2,3 MB di memoria; cambio di data 0,5 ms; un QSO nuovo meno di 0,03 ms. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 29/12, da provare in aria] 822**, segnali Q65 stretti in QMAP (IC8TEM: «valuta per l'inserimento in qmap della metrica di bessel»). La Bessel da sola non conviene e non è stata messa. Al suo posto QMAP riprova in 60C-60E e 30C-30D, con larghezze strette, i segnali trovati e non letti, dopo aver finito tutto il lavoro di oggi. Sul banco 768 → 980 righe su 1725 segnali, nessuna persa e nessuna falsa; quasi niente in più in EME a 1296 MHz e 10 GHz. Prova: test_qmap_narrow_pass. Nessuna scritta nuova da tradurre; manca una frase nei manuali. Resta: registrazioni vere di QMAP e un PC vero a 2 core. Vedi `docs/STUDIO-822-BESSEL-QMAP.md`.
## Per la 1.18.0

- **[FATTA il 29/12, provata su GitHub, da provare su PC e Raspberry Pi veri] 816**, distribuzioni come la tabella di YAEC (IC8TEM: «per la 1.18 voglio queste distribuzioni»). Tutto verde sul ramo `prova-distribuzioni`, tranne il Mac Apple Silicon che GitHub non ha fatto partire. Resta: 1) rifare quella prova quando ci sono macchine libere; 2) nelle note della 1.18 le sezioni di `docs/bozze/note-1180-pacchetti.md`; 3) secondo gruppo (ARMv7, i686, Alpine) e repository APT per ARM64, da decidere. Studio: `docs/STUDIO-DISTRIBUZIONI-816.md`.

## Per la 1.17.0

- **[FATTA il 29/12, da provare su un PC vero da 4 GB e sul Mac] 809**, ottimizzazione prima della 1.17.0 (IC8TEM: «prima di pubblicare effettua nuova ottimizzazione di cpu gpu ram»). ctest completo: un solo rosso, quello noto (`test_wsjtx_space_linux_1600x900`). Resta: copiare `docs/bozze/ottimizzazioni-1.17.0.html` e `.en.html` nel sito alla pubblicazione; la FFTW con NEON (`docs/STUDIO-MAC-809.md`) è fuori dalla 1.17.0 finché manca il confronto sul Mac.
- **[FATTA il 28/12, da far provare a DK5EW con la sua radio] 802**, rotella sulla frequenza che saltava avanti e indietro (DK5EW: «when I scroll, it jumps back and forth»): gli scatti dati mentre la radio non aveva ancora confermato si perdevano. Prova: test_nbm_wheel_dial. Nessuna scritta nuova da tradurre; una frase nei manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 28/12, da guardare a video] 807**, IK0LYL (Mac Intel, macOS 10.15.7). A) Chiusura del 27/12: rapporto della **1.11.0**, stessa firma di «545 seguito» (262.416 byte chiesti dalla funzione caduta, 583.680 in tutto contro 524.288 dati dal Mac), corretta dalla 1.13; la 1.16 ha girato tutta la notte. B) Avviso DM4X: informazione e non più rosso, solo se fallisce anche il primo nuovo tentativo; rosso solo se un altro programma usa lo stesso nominativo. Prove: test_nbm_cluster_retry (sideServiceInfoOrProblem, sideServiceWithTheClient). Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 28/12, da guardare a video anche a 1024x768] 801**, pulsanti H (Hound) e SH (SuperHound) sempre visibili in ogni vista (IU1TKT: «il pulsante hound e super hound sempre visibile in tutte le GUI»). Prove: test_nbm_dxped, test_nbm_header_fit, test_wsjtx_comandi_viste. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 28/12, da provare in aria] 803**, filtro dei paesi dopo il QSO (DD0VF, Steffen: «It was not more working for this local stns calling the DX I wkd before»): chi chiama il DX passa dai filtri solo a QSO in corso; a QSO finito resta nascosto, anche nelle righe «(L)» e a priori. Prove: test_nbm_decode_filter (localStationsCallingTheWorkedDx, theQsoWithTheDxIsOpen). Nessuna scritta nuova da tradurre; paragrafo nei manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 28/12, da provare in aria e da guardare a video a 1024x768] 804**, Caccia W&P+ su stati USA e quadrati (IZ8ESX, Davide: «Se lo metto in attesa di nuovi stati o nuovi grid me li chiama lui?», «Per nominativo specifico o grid/stato?»). Quattro caselle spente di serie (stato e quadrato, mai lavorato o nuovo sulla banda) e due elenchi «solo questi». Prove: test_nbm_hunt_states, test_nbm_wp_collaudo, test_nbm_wp_answer_all. Tradotta in 36 lingue, manuali italiano e inglese e manuali W&P (HTML, PDF e foto delle opzioni da rifare). La finestra delle opzioni, che era alta 799 punti, è più compatta e se non basta scorre.
- **[FATTA il 28/12, da provare con JTDX vero] 805**, i QSO nuovi anche nel log di JTDX, WSJT-X o MSHV (IZ8ESX: «Lo legge solamente o ci scrive? Quando apro jtdx trovo i qso di nbmodes?»). Casella «Aggiungi anche lì i miei QSO nuovi» sotto quella della voce 560, spenta di serie. Prove: test_nbm_other_adif_append, test_nbm_other_adif, test_worked_before_adif. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare). Da verificare: quando JTDX rilegge il suo log.
- **[FATTA il 28/12, da provare in aria] 794**, Ricercati in grassetto e, a scelta, anche in Frequenza RX (IK4ICZ: «i nominativi ricercati a parte il cambio colore della stringa è possibile farli visualizzare in grassetto oppure evidenziare, ancora meglio farli slittare nella finestra RX»). Casella nella finestra «Ricercati e DXpedition», spenta di serie, solo a video. Prove: test_nbm_wanted_rows, test_displaytext. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 28/12, da guardare a video anche a 1024x768] 793**, vista JTDX: la tendina del modo a destra di quella della banda (IK4ICZ: «Nella vista come JTDX ora presente solo il cambio banda, avere il cambio modo + cambio banda a destra.»). Prova: test_wsjtx_comandi_viste. Nessuna scritta nuova da tradurre; paragrafo nei manuali italiano e inglese (HTML e PDF da rifare).
- **[FATTA il 28/12, da guardare a video] 808**, «Chi mi riceve» in tabella con l'azimut, e pulsante ⧉ in ogni vista per la finestra completa (IC8TEM, per IU1DOF (Mario): «Metti in tabella, per le altre gui una finestra popup», e per IK6BFH (Paolino): «anche ik6bfh questo commit»). Prove: `test_heard_table`; `test_wsjtx_clear_dx_*` da eseguire nel giro completo.
- **[FATTA il 28/12, da provare con l'IC-7610 di IK0NHT] 806**, cambio di banda che finisce 30 kHz sotto (IK0NHT: «Quando mi sposto di banda il software mi manda su una qrg non standard»). C'era dalla 1.13.0, solo con la DLL ExtIO dell'IC-7610: spostare il suo centro sposta la radio. Prove: `test_nbm_sdr_cal`, `test_nbm_extio_bridge` (`radioCenter`), `test_nbm_iq_out_sdr` (`extioBandChange`). Limite: una 7610 usata come secondo ricevitore, col CAT su un'altra radio, non segue più la sintonia di NBMODES (già così col motore «IC-7610»). **28/12 sera, secondo registro di IK0NHT («ormai la radio va per fatti suoi»):** stesso difetto, ancora con la 1.16.0, che non ha la correzione. Dalle 22:23 alle 22:31 UTC la radio si sposta da sola a ogni clic; a volte la richiesta del centro arriva in ritardo, con la frequenza di prima, e gli spostamenti si inseguono (18,100 → 18,070 → 10,016 → 18,040 … fino a 9,866; 7,074 → 7,044 → 7,014 → 6,984 → 6,954 MHz).
- **[FATTA il 25/12, da provare con un cluster vero] 792**, il DX cluster segue il nominativo del profilo leggero (IC8FAX; IC8TEM: «riuniamo tutto e l'operatore che carica il profilo leggero compare sul cluster»). Prove: test_nbm_cluster_call con un cluster finto. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare con la 1.17.0). Restano fuori, perché non mandano spot: accesso a DM4X e alla chat KST, che dopo un cambio di profilo tengono il nominativo di prima fino al prossimo collegamento.
- **[FATTA il 25/12, da provare con un programma di log vero] 789**, QSO di altri programmi via UDP nel log, e uscita ADIF con la somma (IC8TEM: «aggiungi su prossima versione 1.x.1 l'ingresso di stringhe udp per messa a log. questo poi deve riguardare una uscita di udp, che è somma dei log, magari sulla udp secondaria (tipicamente la 2333)»). Impostazioni › Segnalazione › riquadro «Destinatari UDP in più», spento di serie, porta 2334. Prove: test_nbm_udp_log_in, test_wsjtx_udp_log. Tradotta in 36 lingue, paragrafo nei manuali italiano e inglese (HTML e PDF da rifare con la 1.17.0).
- **[DA FARE, senza fretta] 1600x900 con le misure di Linux**: nella disposizione 0 «Frequenza RX» ha 11 righe invece di 12 (`test_wsjtx_space_linux_1600x900`). C'era già il 24/12.

- **[CHIUSA il 29/12, non conviene, programma non cambiato] 823**, metrica di Bessel in MSK144 e FSK441 (IC8TEM: «valuta se la metrica di bessel sia applicabile anche a msk144 o fsk441»). MSK144: **no** (2 messaggi in più su 2757); un'altra strada, la fase che si muove, ne dà 155 (+5,6%) senza false, solo su segnali simulati. FSK441: **no** per leggere le lettere; nelle somme di ripetizioni e di ping (★) qualcosa in più, ma con circa una o due righe sbagliate per ogni giusta. Seguito: un controllo per scartare le righe sbagliate dà 3 messaggi in più su 919 e 1 riga falsa, quindi non entra. Studio: `docs/STUDIO-823-BESSEL-MS.md`, banco: `tools/ms_bessel`.

## Dopo la 1.14

- **[DA FARE] 759**, rifinire JTTY (IC8TEM, 23/12: «dopo la 1.14 serve rifinire JTTY penso, ma non l'ho provato. cerca le qrg e mettile in lista»). Prima una prova in aria di IC8TEM, poi le correzioni su quello che trova. **QRG già in lista** (dial USB, `models/FrequencyList.cpp`, voce 544), uguali a WSJT-X 3.3.0-beta14, riletta il 23/12: 1,839 · 3,572 · 7,078 · 10,140 · **14,090 (ritrovo principale)** · 18,104 · 21,090 · 24,920 · 28,090 · 50,160 · 144,160 MHz. In rete girano ancora quelle della prima uscita (3.2.0-rc1), diverse su quattro bande: 1,838 · 3,575 · 7,090 · 18,100. Da ascoltare anche 7,090 in 40 m, che molti siti danno ancora.

## Per la 1.14 (domande e risposte del 23/12, IC8TEM: «fammi serie di domande per migliorie: prima sulla GUI, poi su FT8, poi su FT4»)

Priorità di IC8TEM. GUI: schermi piccoli e viste JTDX, MSHV e compatta. FT8 e FT4: più decodifiche deboli, decodifica più veloce, caccia al DX (W&P). Si comincia dopo l'uscita della 1.13.0.

- **[FATTA il 23/12] 757**, Decodium tolto del tutto da FT8 e FT4: motore esterno della fase tardiva e superldpc nel decoder FT8. Vedi `docs/REQUISITI-IC8TEM.md`.
- **[FATTA il 24/12, da far rileggere] 764**, completare le 15 lingue rimaste indietro: ar, cs, el, he, hi, id, is, ko, lt, nb, nl, ro, sk, th, ur, 2903 testi ciascuna (IC8TEM, 23/12: «Tutte e 15»), per la 1.14. Tutte inserite. Testi e dubbi per lingua in `NBMODES-build/traduzioni-764/fatti`. Traduzioni automatiche, da far rileggere.
- **[MISURATA il 23/12, fuori dalla 1.14] 762**, prova: il decoder di WSJT-X beta8 della fase tardiva sull'audio già ripulito dal decoder principale, invece che sull'audio originale (IC8TEM, 23/12: «Sì, mettila in prova»). Solo righe in più, quelle di oggi restano tutte. Prima misura con `NBM_B8ADD=2` e `NBM_B8ADD_SRC=1/0`, che esistono già, dopo la misura della Bessel: righe vere in più rispetto alla fase tardiva di oggi, false, CPU. Misura (righe in piu' sul decoder principale; 40 registrazioni vere / 30 periodi di banda simulata): fase tardiva di oggi +43 / +10 (2 false); beta8 sul residuo +29 / +9 (2 false); Bessel +10 / +7 (0 false); tardiva e residuo +48 / +13 (3 false); tardiva e Bessel +47 / +15 (2 false); tutto +54 / +18 (3 false). Bessel al posto delle metriche di oggi: -21 righe vere, no. Candidata per dopo: tardiva e Bessel, spenta di serie, solo PC veloci, dopo la misura della CPU.
- **[1.19, FATTA il 31/12, da guardare a video e provare in aria] 771**, doppio ascolto SDR + radio, segni di fonte (IK0NHT, 24/12: «Manca il flag [S]? Come si interpreta l'assenza di indicazioni sulla fonte?»). Prima le righe del solo SDR finivano con una «S» nuda, mentre le altre avevano [S+R] o [R]: si nota poco. Fatto: «[S]» come le altre, senza cambiare doppio clic, risposta e log; segno anche quando la radio trova tardi una riga già data come «solo S» (`Ledger::noteRadio`: prima contava S+R e basta; ora il segno diventa «[S+R]»); fumetto che spiega perché una riga può restare senza segno (periodo non ancora chiuso, SDR che non ha ricevuto almeno l'80% del periodo, periodo saltato per la TX). Prove: `sdrOnlyMark` in `test_displaytext`, `sdrOnlyThenLateRadio` in `test_nbm_diversity`, `sdrMarkStaysHome` in `test_nbm_dual_listen`.
- **[FATTA il 25/12, nella 1.16.0, da provare in aria] 788**, Q65: nominativo, locatore e Tx1-Tx5 si vuotano appena arriva il 73, anche col CQ già in aria (DK5EW: «so not direct after 73 QSO received but after 1. CQ after QSO»). Prova: test_nbm_qso_done.
- **[DA FARE, senza fretta] «FTOL multiplo» nel Pile-up**: 4 periodi su 76 finiscono ancora tardi su un PC lento, per il secondo giro delle finestre (`docs/MISURA-Q65-FTOL-EME.md`, punto 8). La scelta è spenta di serie.
- **[FATTA il 25/12, dopo la 1.15, da provare in aria] 787**, niente più «DT?»: «EME» sulle righe Q65 e JT65 col ritardo della Luna. Prova: test_nbm_eme_dt.
- **[FATTA il 25/12, dopo la 1.15, da provare in aria] 786**, barra del periodo verde anche mentre si riceve, con Abilita TX acceso (DK5EW: «it should stay green in active TX/RX session in RX mode»). Prova: test_nbm_period_bar.
- **[FATTA il 25/12, dopo la 1.15] 785**, aggiornamento automatico (DK5EW: «it says it will install it when there's no transmission. But nothing happens»): «Installa ora» riavvia subito a stazione ferma; se è occupata dice che cosa fare. Pulsante anche in Aiuto › Aggiornamenti automatici… Vale dagli aggiornamenti dopo la versione che la contiene. Prova: test_nbm_close_order.
- **[FATTA il 25/12, dopo la 1.15] 784**, Q65 con «FTOL multiplo» (IC8TEM: «Sì, correggilo»): a tempo finito la ricerca normale prova la lista prima dei tentativi lunghi. Misure in `docs/MISURA-Q65-FTOL-EME.md`, punto 8.
- **[FATTA il 25/12, dopo la 1.15] 783** Decoder MSHV (FT8, FT4, FT2, SuperFox): una cella mai scritta nella finestra del filtro che toglie i segnali già letti. Con dello sporco in memoria quel decoder perdeva righe finché restava aperto. Errore già nel codice originale di MSHV, trovato con le prove di Linux della 1.15.0 (`test_nbm_mshv_threads` falliva ogni tanto). Prova `decoderDoesNotDependOnOldStack`.
- **[FATTA il 25/12, dopo la 1.15] 782**, «Chi mi riceve» in tabella ordinabile (IK6BFH, Paolino, riferito da IC8TEM: «ik6bfh chiede che la lista di chi ci ascolta in ft8 sia tabellare con distanze puntamento e livello di ricezione. noi aggiungiamo che la lista sia ordinabile per le varie colonne e ringraziamenti a ik6bfh paolino»).
- **[FATTE il 25/12] 778-781**, idee dallo studio su Q65Live (docs/STUDIO-Q65LIVE-OZ9AAR.md, approvate da IC8TEM il 24/12 nella sessione dello studio):
  - **778** FATTA: Echo, SNR giusto anche con echi forti (`test_echo_snr_strong`). Da provare in aria con filtro largo: con un filtro stretto quanto l'eco legge troppo alto.
  - **779** FATTA: banco del Q65 con registrazioni vere (`tools/banco-q65.mjs`, `docs/BANCO-Q65.md`); le registrazioni restano sul PC.
  - **780** FATTA: Q65 anche per segnali sopra i 3000 Hz (`test_q65_above_3000`). Da provare in aria.
  - **781** CHIUSA senza consiglio: «FTOL multiplo» in EME dà il 6,7% di righe in più (scene simulate, 2 core, PC tre volte più lento), ma in alcuni periodi la decodifica finisce tardi. Resta spento di serie. Causa del ritardo: `second_follows` in `lib/q65_decode.f90`; se si corregge, rimisurare con la stessa regola (`docs/MISURA-Q65-FTOL-EME.md`, `tools/banco-q65-scene-eme.mjs`).
  - L'idea 2 è chiusa: 120F fatto con la 777, i messaggi doppi non sono un difetto.
- **[FATTA il 24/12, per la 1.15] 777**, Q65-120F con le larghezze dei segnali larghi, in aggiunta a quelle di prima. I «messaggi doppi» della lista Q65 (studio su Q65Live) non sono un difetto: a pari punteggio vince il primo e la riga esce.
- **[FATTA il 24/12, per la 1.15, da provare in aria] 776**, deriva degli aerei in Q65 e Max Drift consigliato. **775**, adsb.fi prima fonte degli aerei.
- **[FATTA il 24/12, per la 1.15] 774**, Q65 e JT65 sempre abilitati, senza lucchetto né popup (IC8TEM: «1.15 mi serve che q65 jt65 siano abilitati»). Resta col lucchetto solo JTTY. Vedi `docs/REQUISITI-IC8TEM.md`.
- **[UNITA il 24/12, per la 1.15, da provare nel programma] 773**, aerei col terreno di LIVETROPOVHF: quote lette giuste (prima sempre 0), fattore k a strati, calcolo in un thread di lavoro. IC8TEM: «aircraft lo mettiamo in 1.15». Test: livetropo, aircraft_prefilter, aircraft_async. Limite: la tabella KST calcola ancora con terra liscia.
- **[DA FARE, per la 1.15] 772**, DX fuori dai 3 kHz della finestra generale (IC8TEM, 24/12): (1) avviso sopra le decodifiche, anche a finestra della banda larga chiusa, quando l'SDR sente un DX che serve (DXCC, banda o modo nuovo, spedizione, Ricercato) fuori dalla banda audio della radio, con la frequenza precisa: per esempio «K1ABC 14.090,3 FT8, DXCC nuovo»; si allarga la riga della voce 748, che oggi avvisa solo per l'FT4 mentre si è in FT8; (2) doppio clic: domanda «Come lo chiamo?» con «Isofrequenza», «Spostato di 1000 Hz» e «Annulla». La dial si sceglie in modo che DX e TX stiano tutti e due nella banda audio (esempio: dial 14.088,8, DX a 1500 Hz, TX a 1500 oppure 2500 Hz); lo spostamento va dal lato più libero, mai sotto 1000 Hz dal DX. La TX parte solo dopo la scelta e dopo che la radio ha confermato la frequenza (strada delle voci 765 e 766); Annulla non muove niente; a metà QSO e in Fox/Hound non si muove niente e lo dice. Stessa domanda col doppio clic nelle schede della finestra a banda larga HF. Serve un SDR che copra quel pezzo di banda. Da provare con radio finta: 14.090,3 con tutte e due le scelte, Annulla, radio che non conferma.
- **[DA FARE] 763**, prova: un nostro passaggio coerente in coda alla decodifica FT8 (IC8TEM, 23/12: «la metto in lista, ma ti discuto alcune cose: banda satellite qo-100 stabile (ma non in frequenza), banda 6 metri stabile solo sul primo salto esporadico»). Dopo la 762, sull'audio già ripulito, scritto da noi (niente Decodium). **Solo in aggiunta**: le righe di oggi restano tutte; si ferma se il periodo è in ritardo. Dalle osservazioni di IC8TEM: (a) QO-100, prima si stima e si toglie la deriva di frequenza, poi si segue la fase; (b) 6 metri, vale sul primo salto Es, non dare per stabili salti multipli, F2 e TEP: niente scelta per banda, si decide segnale per segnale da quanto è regolare la fase sui tre blocchi di sincronismo; (c) se la fase regge solo per un tratto, coerente a pezzi. Prove: deriva 0; 0,1; 0,5; 1 e 2 Hz/s, allargamento 0,1; 0,2 e 0,5 Hz, solo rumore per i falsi, CPU su 2 core. Misura di partenza: benchmark 750, passaggio coerente di Decodium 24 -> 96 su 100 a -22 dB in rumore bianco, 61 -> 61 con evanescenza, +6 righe sulle 40 vere. IC8TEM non ha registrazioni di QO-100 né di 6 metri (23/12): si parte dai simulati, e resta spenta di serie finché non è provata su segnali veri.
- **[PROVA CHIUSA il 24/12, raccomandazione sospesa, non entra nella 1.14] 761**. Righe in più: 175 (+1,0%) con soli CRC sbagliati, 540 (+3,0%) con anche i già letti, su 602 periodi veri; zero false certe con il controllo sul finale. CPU e RAM non misurate. Vedi `docs/STUDIO-761-SOMMA-PERIODI.md`. Prova: somma di due o tre periodi in FT8 con le probabilità della Bessel (IC8TEM, 23/12: «si», e «il tutto chiaramente in termini di somme, non di perdita di segnali»). Dopo le misure della Bessel e della 760, con un decoder di prova a parte. I candidati con buon sincronismo ma CRC sbagliato si tengono da parte e si sommano a quelli dello stesso turno (30 s dopo) con la stessa frequenza e lo stesso DT; serve lo stesso identico messaggio. **Solo in aggiunta**: le righe di oggi restano tutte. Righe AP dal filtro a priori come le altre. Da misurare: righe vere in più, false, RAM e CPU su 2 core.
- **[FATTO lo studio il 23/12, misure delle due idee in corso] 760**, studio del binario di JTDX 2.2.160 rc9 (IC8TEM, 23/12: «reverse engineering jtdx 2.2.160 rc9»). Solo studio, rapporto in `docs/STUDIO-JTDX-RC9-760.md`.
- **[FATTA il 23/12] 758**, documento sui Bessel e il Q65 in italiano, inglese e tedesco.
- **[FATTA] 737**, etichette coi nominativi sopra i segnali nello Spettro, anche in FT8 e FT4. Risposta: «Sì, spenta di serie». Da menu; spenta non deve costare CPU (riga 17 dello studio sulle beta).
- **[FATTA] 738**, riquadro delle decodifiche a 1000 righe sui PC da 4 GB; gli altri restano a 5000 (2000 nella 32 bit), com'erano. Risposta: «1000 sui PC da 4 GB». ALL.TXT resta intero (punto G8 dello studio 542).
- **[FATTA] 739**, copia giornaliera delle impostazioni e finestra per tornare a un giorno precedente. Risposta: «Sì, ultimi 7 giorni» (riga 114 dello studio sulle beta).
- **[FATTA, da guardare a schermo] 740**, schermi piccoli: più righe di decodifica a 1024x768 e 1366x768. A, B e C di serie solo sugli schermi piccoli, D («Righe più fitte») nel menu Vista, spenta. Misure in `docs/VOCE-740-SCHERMI-PICCOLI.md`. Resta da guardare a video, fra le 24:00 e le 8:00: righe fitte, vista normale a 1024x768 vero, compatta con la Multi Answer accesa.
- **[FATTA, da guardare a video] 741**, viste compatta, 1024 e JTDX: portati i 12 comandi scelti da IC8TEM («Sì, tutti e 12»: numeri 1-11 e 13 di `docs/VOCE-741-COMANDI-VISTE.md`); il 12 e dal 14 al 18 restano nel menu. Codice in `widgets/mainwindow_v741.cpp`, prova `test_wsjtx_comandi_viste`.
- **[FATTA, finestra da vedere] 742**, PC con 2 core e 4 GB: alla prima installazione NBMODES chiede se usare il decoder FT8 leggero (1 ciclo, sensibilità 2) o quello pieno. Risposta: «Chiedi al primo avvio», mai leggero da solo. Avviso non modale, una volta sola; dal menu Decodifica › Potenza del PC › «Decoder FT8 leggero o pieno…». Chi aggiorna non vede la domanda. Prova su un PC vero a 2 core da fare.
- **[DA FARE] 743**, FT8: suggerimenti (AP) per nominativi /P e non standard. Risposta: «Sì, dopo le misure»: entra solo se sulle registrazioni aggiunge righe vere e nessuna falsa (riga 14 dello studio sulle beta).
- **[FATTA il 24/12, D7 scartata] 744**, FT8 e FT4: decodifica più veloce e più segnali deboli. Ordine: riga 3 della 732 (superldpc a 8 corsie, 6-7% di CPU in meno, stesse righe, già pronta), poi BP e OSD (righe 6, 7 e 8 dello studio sulle beta), poi il punteggio OSD col pivot mancante (19), fase tardiva con un processo che resta acceso (D7). **Voce 757 (23/12): superldpc e Decodium sono usciti da FT8 e FT4 per decisione di IC8TEM, quindi la riga 3 e la 734 non servono più.** Confronto riga per riga a ogni passo. **Primo passo (riga 3) FATTO il 23/12**, ramo `claude/v744-superldpc-leggero`, prova `test_superldpc_backends`: in FT8 7-8% di CPU in meno con AVX2 e 0-4% senza AVX2 (minimo di 7 giri, due periodi, un filo). Righe identiche su 40 registrazioni vere (1105), col motore sensibile (1106) e su 40 periodi di rumore (0). In FT4 superldpc non viene mai chiamato, nemmeno dal motore sensibile: righe identiche (420 WAV simulati, 1 registrazione) e nessun guadagno. **Passo BP e OSD (righe 6 e 7) FATTO il 24/12**, ramo `claude/v744-ft8-ft4-veloci`: riscritti da noi, perché i commit della beta 14 non erano sul PC. OSD del multithread a bit impacchettati (`lib/ft8var/osd174_91var_fast.f90`), risultati uguali bit per bit, 8 volte più veloce a profondità 3 e 10-23 a 4 e 5; BP comune a FT8 e FT4 (`lib/nbm_bp174.f90`), 3 volte più veloce, con una tanh che può cambiare solo l'ultima cifra. Confronto su 1159 periodi e 12108 righe (vere, banda, GitHub, sintetiche, rumore, al contrario, FT8 e FT4): +0 −0, nessuna falsa in più. CPU del decoder (minimo di 5 giri): multithread −61% a 1 filo e −53/−61% a 2 core, FT8 classico (fase tardiva beta8) −15%, FT4 −10%; RAM uguale. Prove: `test_nbm_bp174`, `test_osd174_91var_pairs`. **Punteggio OSD col pivot mancante (riga 8) FATTO il 24/12**: il pivot si cerca fino all'ultima colonna e non più entro K+20, così c'è sempre e la distanza è giusta (FT8 e FT4). Mancava circa 1 volta su 2000: in 1523 casi simulati i messaggi giusti passano da 1014 a 1145, falsi 0. Sulle registrazioni e sui sintetici (1799 periodi, FT8 e FT4) +0 −0, nessuna falsa. **D7 (processo della beta8 tardiva sempre acceso) misurata il 24/12 e NON fatta**: per periodo toglierebbe solo circa 0,1 s di CPU su 1,8 in FT8 e 0,07 su 0,37 in FT4 (0,15-0,2 s di attesa), ma terrebbe occupati fra un periodo e l'altro 24-32 MB di RAM (94-101 MB riservati). MSHV è già dentro NBMODES. Restando acceso il decoder ricorda anche il periodo prima (righe a7): 23 righe in più oltre al principale su 40 periodi veri, ma 4 false in 20 prove in cui il periodo dopo era al contrario: per non aggiungere false la memoria andrebbe azzerata a ogni periodo (non provato). Le righe a7 nella fase tardiva sono un'idea a parte, da decidere con IC8TEM.
- **[FATTA, prova in aria da fare] 745**, «Attendi e chiama» resta armato sullo stesso DX dopo uno stop per QRM. Risposta: «Sì, finché non lo spengo». Tocca la TX: restano validi il watchdog, lo stop dell'operatore, cambio di banda, modo o DX e DX lavorato; stato armato sempre visibile. Studio dei casi e revisione avversaria prima di unire (riga 106 dello studio sulle beta). Casi e limiti in `docs/STUDIO-745-747.md`; in FT8 e FT4 conta solo con «Permetti la TX sulla stessa frequenza del DX» spenta.
- **[FATTA, prova in aria da fare] 746**, FT4: motore sensibile che si accende da solo sui PC veloci e si spegne se la decodifica arriva tardi. Risposta: «Acceso sui PC veloci». Voce 391: +4/5 righe su circa 1000, nessuna falsa nuova, CPU FT4 circa +45%. Definire «PC veloce» col tempo misurato, non col nome della CPU; vale la scelta a mano dell'operatore. Regola in `widgets/NbmSensAuto.hpp`: si accende dopo 8 decodifiche di fila entro 0,7 s, si spegne se una passa i 2 s o due di fila gli 1,5 s; dopo ogni spegnimento ne servono il doppio (fino a 128). Senza scelta a mano decide lei; per tornarci: ☰ › Decodifica › Potenza del PC.
- **[FATTA, prova in aria da fare] 747**, FT4: decodifica arrivata a turno di TX già iniziato, rispondere subito o al turno dopo. Risposta: «Decide l'operatore», con una casella. Prima misurare entro quale ritardo un DX decodifica ancora; di serie resta il comportamento di oggi. Casella «FT4: rispondi subito anche alle decodifiche tardive», spenta di serie; misure in `docs/STUDIO-745-747.md`.
- **[FATTA, prova in aria da fare] 748**, DX che interessa in FT4 mentre si è in FT8: avviso, e con un clic cambiano insieme frequenza e modo. Risposta: «Avvisa, cambio con un clic». Mai TX da solo. Partire dalle «Segnalazioni DX», dove il doppio clic cambia già modo: vedere che cosa manca. Mancava: si vedeva solo con la finestra davanti e con un SDR, e a metà QSO il doppio clic lo lasciava. Aggiunta una riga sopra le decodifiche in tutte le viste, anche dal DX cluster (`widgets/NbmFt4Alert.hpp`, `widgets/mainwindow_v748.cpp`).
- **[STUDIO FATTO, sceglie IC8TEM] 749**, caccia al DX (W&P) in FT8 e in FT4, con le scelte adattate ai periodi corti. Prima uno studio corto col registro, e le proposte a IC8TEM. Studio in `docs/STUDIO-749.md`: sei proposte, il programma non cambia.
- **[IN CORSO] 750**, benchmark fra il Decodium ufficiale (IU8LMC 1.0.1049, 9H1SR 1.0.1051) e NBMODES, FT8 e FT4: sensibilità, registrazioni vere, banda affollata, righe false, CPU, RAM, tempi. IC8TEM (23/12): «voglio un benchmark approfondito tra decodium così come compilato da iu8lmc e 9h1sr, ed il mio nbmodes. voglio capire chi vince», poi «Sì, procedi» a scaricare i due programmi e a compilare il loro decoder su un ramo di prova. Regole scritte prima dei risultati; NBMODES misurato anche senza il Decodium della fase tardiva. Rapporto: `docs/BENCHMARK-DECODIUM-750.md` (sessione 732).
- **[FATTA, rilettura di uno sloveno da fare] 751**, lingua slovena (`sl`): 8110 testi tradotti in `translations/wsjtx_sl.ts`, quattro forme del plurale, in `LANGUAGES` di `CMakeLists.txt`. IC8TEM (23/12): «abbiamo lo sloveno? mi sa di no, quindi aggiungi il commit». Traduzione automatica: termini da far rileggere nel commit. Pulsanti standard di Qt tradotti nel nostro `.ts` (contesto `QPlatformTheme`), anche nelle altre 11 lingue senza qtbase; manuale in sloveno non previsto. Da vedere: avvio del programma in sloveno e viste strette a video, solo fra le 24:00 e le 8:00.
- **[FATTA, prova in aria da fare] 765**, spot FT4 preso in FT8 (o il contrario) dalla tabella del DX cluster, dalle righe POTA o dal Telnet: cambiano insieme frequenza e modo e la TX non parte (`widgets/mainwindow_v765.cpp`). Prima il doppio clic chiamava in FT8 sul segmento FT4.
- **[FATTA, prova in aria da fare] 766**, spot FT8 o FT4 nel modo già giusto: dial di lavoro e nota RX sul DX, non più il DX a 0 Hz audio. Fuori dalle frequenze di lavoro il DX resta udibile (`spotDial` in `widgets/NbmFt4Alert.hpp`).
- **[FATTA] 767**, «×» che cancella il DX dentro la casella del nominativo, in ogni vista (IC8TEM e DK5EW, 24/12). Prima stava sopra il locatore e non si riconosceva.
- **[FATTA] 768**, DK5EW: in Q65 chi risponde al CQ non viene preso da solo perché la tendina è su «CQ: nessuno». Con «CQ: il primo» funziona. Ora il programma lo dice nella riga di stato.
- **[FATTA, prova in aria da fare] 769**, DK5EW: in Q65, a QSO finito e nel log, nominativo, locatore e Tx1-Tx5 si vuotano da soli (accesa di serie, ☰ › Automatismi).
- **[FATTA, prova in aria da fare] 770**, DK5EW: in Q65 si può tornare al CQ da soli dopo un QSO (☰ › Automatismi, spenta di serie). Halt TX e watchdog la fermano.
- **[FATTA, prova in aria da fare] 752**, IK0NHT (23/12): con «Ferma la TX se il DX non è decodificato per: 6» e «poi attendi il DX» NBMODES continuava a chiamare come se contasse solo il watchdog da 90 minuti. Ora i 6 periodi valgono anche a ogni richiamo dell'attesa. Fumetto della casella corretto in inglese e italiano con la 745; le altre lingue insieme alla fine.
- **[FATTA] 753**, periodo delle 00:00:00 UTC: le righe del Decodium interno, stampate senza ora, si perdevano tutte (trovata col benchmark 750).
- **[FATTA] 754**, Decodium interno che va in errore mentre si chiude (29 volte su circa 2000 file): se la decodifica era completa non conta più fra i 3 errori di fila che lo spengono.
- **[FATTA] 755**, IK0NHT (23/12): «la barratura delle decodifiche di stazioni non avviene più». Il «Barrato» del «già lavorato» era acceso ma senza effetto: valeva solo con «Colore su tutte le righe», spento di serie. Ora barra le righe CQ e 73 di chi è già a log sulla banda.
- **[IN ATTESA DI IK0NHT] 756**, IK0NHT (23/12): «si è persa l'indicazione della potenza». Pacchetto del 23/12 (1.12.0, Hamlib NET rigctl): fino al 21/12 porta 4533 e 97,5 W; il 23/12 porta 4535, con ROS e ALC regolari e 0 W in tutte le 3548 righe in TX. Probabile: il programma CAT esterno sulla 4535 non dà i watt (Hamlib prende da lui l'elenco delle misure, `netrigctl.c`). Da confermare: quale programma risponde sulla 4535, e se tornando alla 4533 i watt ricompaiono.

## Per la 1.13 (deciso da IC8TEM il 22/12)

- **[FATTO il 24/12] voce 721**: a 1024x768, in greco, russo e ucraino, le schede Avanzate (e Macro Tx in russo) scorrono di lato di 10-31 pixel: accorciare le scritte e rimettere le tre lingue in `test_nbm_cfg_more_layout`.
- **564**, Q65 con ascolto multiplo a finestre strette (era la proposta Q4, voci 175/195). IC8TEM: «q65 avevo in testa di creare un sistema per abbassare l'ftol al minimo e creare un ascolto multiplo di spettro audio spezzettato, di modo che secondo w7gj ftol minimo assicura profondità di decodifica e maggiori probabilità di ascolto, ma con un ascolto multiplo sullo spettro possiamo magari aiutare nell'ascolto del q65-pileup». FATTA (ba855e3c9, 6a8029d5f, 214a5e7f6, bf8c043ff; `test_q65_windows`, `test_nbm_q65_windows`), nel terzo giro di prova. Da provare in aria.
- **565**, SDRplay, ExtIO e IC-7610 per MAP65 e QMAP. IC8TEM: «poi ho ancora sempre da inserire sdrplay, le extio, ic7610 per uso di map65 e qmap: questo è un altro commit». L'uscita I/Q della voce 394 c'è già ma non è mai stata provata con MAP65 e QMAP veri. FATTA il 22/12 (commit be106c5f0).
- **566**, secondo giro di ottimizzazioni CPU, GPU e RAM. IC8TEM: «dopo voce 565, puoi inserire una ulteriore sessione di ottimizzazione di cpu gpu ram e poi andare già in compilazione prima di 1.13». FATTA il 22/12 (ramo `claude/v550-ottimizzazioni-f64aa2`, un commit per punto, misure in REQUISITI): decoder MSHV −31% di CPU con le stesse righe, meno memoria per i thread del decoder su Windows, CALL3 non riscritto a fonti uguali, avvio più leggero, pacchetto x64 più piccolo. Il punto 9 è stato annullato (aspetta la voce 690). Restano il programma intero, a video e in aria, e la versione a 32 bit da controllare su GitHub.
- **567**, IK0NHT (vocale girato da IC8TEM il 22/12): comando AP nelle «Opzioni ascolto» («la priori forse la metterei in queste opzioni di decodifica»), parametri AP anche in Decodifica › AP e media, nomi più chiari. Decisa da IC8TEM: cambia il blocco approvato con la voce 410. La 561 prepara il bozzetto prima/dopo. FATTA il 22/12 (ramo `claude/v561-ik0nht-11fdcb`, 1c1664489, prova `test_nbm_listen`): IC8TEM «Sì, tutte» la sera del 22/12.
- **568**, IK0NHT (stesso vocale): voci del menu in orizzontale nella vista normale a schermo intero. Decisa da IC8TEM: è il contrario della voce 400 («un solo menu», 13/12); proposta: scelta facoltativa, spenta di serie. Bozzetto dalla 561. FATTA il 22/12 (3d42b7719, prove `test_nbm_header_fit` e `test_nbm_main_menu`): IC8TEM «Sì, tutte»; facoltativa, spenta di serie, in ☰ › Vista › «Voci del menu in orizzontale (se c'è posto)».
- **569**, difetto trovato dalla revisione della 559 (c'era già): `MultiSettings.cpp`, `restart ()` ignora l'esito di `close ()`. Se si cambia configurazione e si risponde «No» alla domanda di uscita, alla chiusura vera successiva NBMODES si riapre, e durante un aggiornamento lo script aspetta 4 minuti e rinuncia. FATTA (048a14b14, `test_nbm_multi_settings`), nel giro di prova.
- **570**, difetto trovato dalla revisione della 569: con la finestra «Rinomina» delle configurazioni aperta, le impostazioni salvate in quel momento andavano perse. FATTA (89ecf170c, `test_nbm_multi_settings`), nel giro di prova.
- **571**, dal registro di IK0NHT (Windows, 14/12: 140 periodi persi di fila, 35 minuti): dopo un errore della scheda audio il riavvio ogni 5 s non parte mai, perché l'errore cancella la scheda scelta (`mainwindow.cpp`, `Configuration::invalidate_audio_input_device`, `nbmReconnectTick`). FATTA su tutti i sistemi (6fa7f2157, `test_nbm_audio_stall`), nel terzo giro di prova; la 593 la completa.
- **572**, stesso materiale: radio che non risponde dall'avvio. Le decodifiche arrivano ma il Monitor è grigio, la cascata è ferma, i controlli audio sono spenti e la TX è rifiutata senza dire «radio non collegata». FATTA (ecfc4d0f2, dalla 556), nel secondo giro di prova.
- **573**, stesso materiale: all'avvio il titolo di Frequenza RX e il pannello possono avere due frequenze diverse (la casella RX di FST4W copre il valore salvato). FATTA (daddb475d), nel secondo giro di prova.
- **574**, stesso materiale: audio tutto a zero senza nessun avviso (circa 110 periodi vuoti il 14/12). FATTA (278a00963), nel secondo giro di prova.
- **575**, solo col Motore sensibile: una riga di terzi «EA8TST DL1TST 73 ?» può essere presa per il 73 del mio DX (`DecodedMessageReaction.cpp`). FATTA (071259d00, dalla 555), nel secondo giro di prova. Regola: le righe AP («? a3») restano come prima; una riga col solo «?» chiude il QSO solo se viene dal mio DX ed è diretta a me.
- **576**, finestra Filtri: le pillole «Wait and Pounce» e «avvisi sonori» non fanno niente, e «solo per W&P» è ignorato dalle righe (L) e dalle AP confermate. FATTA (26d4156a5, dalla 561), nel secondo giro di prova.
- **577**, trovato dalla 561: la casella «AP storico» non fa niente (`NBM/ApHistory` arriva a `nhint`, ma nessun decoder lo legge). FATTA il 22/12 (commit d572fbac6): collegata e misurata.
- **578** (precedenza), trovato dalla 561: Alt+H non ferma la TX in inglese e in altre 14 lingue, perché il menu «&Help» usa la stessa lettera di «&Halt Tx» (`NbmMainMenu.hpp`). Regola: nessun menu prende una lettera già usata da un comando della finestra principale. FATTA (53295e44f, 88ad56b91 e 0b723c90c, dalla 561), nel secondo giro di prova.
- **579** (precedenza), dal registro di IK0NHT: 169 spot falsi a PSK Reporter con la radio mai collegata, sulla frequenza salvata. FATTA (a98eede40, dalla 556), nel secondo giro di prova.
- **580**, dal registro di IK0NHT (19/12, 20:05 UTC): se l'orologio del PC torna indietro di pochi millisecondi il periodo in corso si butta via (`Detector.cpp`). FATTA (d0dc50f4c, dalla 557), nel secondo giro di prova.
- **581**, trovato dalla 561: circa 200 avvisi si scrivono nella barra di stato, che è nascosta, e non li vede nessuno. Decisa da IC8TEM: la 561 prepara la proposta nella pagina del bozzetto 567-568. FATTA il 22/12 (4476743ec e a419d163e, prova `test_nbm_notices`): IC8TEM «Sì, tutte»; l'avviso copre per qualche secondo una scritta che c'è già, i rifiuti sono in rosso, un clic apre gli ultimi 20.
- **582**, trovato dalla 561: il doppio clic su una riga del Motore sensibile (col «?») non fa niente, nemmeno su un CQ. Regola: quando sceglie l'operatore la riga si legge senza il «?»; le scelte automatiche continuano a ignorarla. FATTA (c6229c666, dalla 555), nel secondo giro di prova.
- **583**, dalle foto della 562: nella vista compatta con la finestra bassa le righe dei comandi si schiacciavano. FATTA (2107a2e56, dalla 562), nel secondo giro di prova; foto vere dopo le 24:00.
- **650**, profili completi (radio, audio e tutte le impostazioni) accanto ai leggeri, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB (la sua richiesta del 15/12 era la voce 437, che questa sostituisce). IC8TEM: «dobbiamo invece tornare anche al cambio di impostazioni delle radio, come era originariamente wsjt-x». FATTA il 22/12 (ramo `claude/v650-profili-b5dae5`, `test_nbm_profiles_*`, `test_nbm_full_profiles`), per il terzo giro di prova. Da fare a parte, se IC8TEM lo vuole: importare da WSJT-X tutte le configurazioni e non solo quella in uso (oggi si ripete l'importazione dentro ogni profilo nuovo).
- **Rimaste fuori dalla 1.12.0** (trovato il 22/12 dalla 554 e controllato nel codice): le voci 506, 509, 510, 511, 512, 514, 515, 516, 517, 518, 520, 521 e 522, decise da IC8TEM il 18 e il 19/12, non erano state date a nessuna sessione. Il testo di ognuna è qui sotto, in «Per la 1.12.0». La 514 è FATTA (sessione generale, nel secondo giro di prova); le altre sono per il terzo giro: 506 alla 554; 509, 515 e 521 alla 556; 510 e 511 alla 557; 512 e 517 alla 553; 516 alla 558; 518 e 522 alla 549; 520 alla 555. Quello che non è pronto per il terzo giro va nella versione dopo.
- **Dal controllo incrociato delle voci unite** (22/12, sette revisori e due verifiche; ogni difetto confermato due volte). Da correggere prima della 1.13, nel terzo giro di prova:
  - **584** (alta, alla 559): Chiusura con la Multi Answer a log diviso: la finestra di fine sessione ferma la chiusura e la stazione continua a trasmettere; se NBMODES si chiude da solo nessuno dice dov'è il file. FATTA il 22/12 (commit 2bfde8dd0).
  - **585** (media, alla 559): Chiusura, cambio di configurazione e riavvio per aggiornamento: si perdono i QSO tenuti in sospeso o nella finestra Log QSO. FATTA il 22/12 (commit 2bfde8dd0).
  - **584** (alta, alla 553): Chiusura con la Multi Answer a log diviso: la finestra di fine sessione ferma la chiusura e la stazione continua a trasmettere; se NBMODES si chiude da solo nessuno dice dov'è il file. FATTA (dalla 559), per il terzo giro di prova.
  - **585** (media, alla 553): Chiusura, cambio di configurazione e riavvio per aggiornamento: si perdono i QSO tenuti in sospeso o nella finestra Log QSO. FATTA (dalla 559, insieme alla 584), per il terzo giro di prova.
  - **586** (media, alla 553): Log diviso: i QSO della Multi Answer registrati in ritardo finiscono nel log di sempre, nei servizi in rete e con la finestra aperta. FATTA il 22/12 (9841c51dd, unita in 10e261156).
  - **587** (alta, alla 555): Multi Answer a uno slot: col mio 73 rimandato, o con la coda piena, si passa al prossimo e il QSO già confermato non va nel log. **FATTA il 22/12**: prima parte il mio 73, poi il prossimo della coda (limite di 4 periodi); se intanto si passa a un altro il QSO confermato si registra. Prove: `test_nbm_multianswer_sim`, `test_nbm_tx_switch`.
  - **588** (media, alla 555): Conferma trovata solo dalla fase tardiva, o trattenuta dal filtro a priori: il QSO in sospeso non si chiude mai. **FATTA il 22/12**: le righe tardive arrivano ai QSO in sospeso e il filtro a priori non trattiene la loro conferma. Prova: `test_nbm_tx_switch`.
  - **589** (bassa, alla 555): Cambio in corsa, cose piccole: ora di inizio vecchia, QSO due volte in coda, risposta da JTAlert o GridTracker, «rispondi subito» su una riga col «?». **FATTA il 22/12**: tutti e sei i punti. Prove: `test_nbm_log_guard`, `test_qso_reaction`.
  - **586** (media, alla 553): Log diviso: i QSO della Multi Answer registrati in ritardo finiscono nel log di sempre, nei servizi in rete e con la finestra aperta. FATTA il 22/12 (sessione della voce 553, prova `test_nbm_multianswer_sim` maHeldQsoKeepsMaMark); il ramo di fine TX in nbmTxSwitchTxEnded lo fa la 555 in un suo commit.
  - **621** (alta, alla 555): RR73 del corrispondente, cambio di banda prima del mio 73 e clic su un'altra stazione: il QSO andava nel log sulla banda nuova, o due volte se già registrato a mano. **FATTA il 22/12**: dati e contesto si prendono all'arrivo della conferma. Prova: `test_nbm_tx_switch`.
  - **622** (media, alla 555): chiudendo NBMODES dopo l'RR73 e prima del mio 73 il QSO confermato si perdeva senza una riga nel registro. **FATTA il 22/12**, insieme alla 621: la chiusura lo registra. Prova: `test_nbm_tx_switch` (la sequenza simulata; la chiusura vera è da provare a programma acceso).
  - **649** (media, alla 555): un QSO già confermato dal corrispondente si perdeva in silenzio se passavano 2 minuti senza il mio 73, se si sceglieva il CQ o se si cancellava il DX. **FATTA il 22/12**: si registra in quel momento, con banda, modo e ora della conferma. Prova: `test_nbm_tx_switch` (sequenza simulata; da provare a programma acceso). Non fatto: due QSO in sospeso con la stessa stazione su bande o modi diversi entro 35 secondi (non basta mettere banda e modo nella chiave).
  - **590** (alta, sessione generale): Orologio del PC avanti e corretto da NBMODES: le righe della fase tardiva portavano l'ora del periodo dopo; la TX si fermava a metà e poi andava sopra il DX, e la Multi Answer perdeva le risposte. **FATTA il 22/12**: `nbm::clockfix::periodUtc` e `periodDate` (ora e data del file della fase tardiva con l'orologio corretto), confronti della Multi Answer con lo stesso orologio. Prova: `test_nbm_clockfix`, `latePhaseKeepsThePeriodOfTheAudio`.
  - **591** FATTA il 22/12 (ramo `claude/v556-test-cat-d01444`, `test_nbm_no_rig_tx`), per la 1.13. (media, alla 556): Radio che si sta collegando: PTT in coda che parte sulla frequenza della radio e non su quella mostrata; TX «a vuoto» registrata come vera; Monitor che si riaccende da solo.
  - **592** FATTA il 22/12 (ramo `claude/v556-test-cat-d01444`, `test_nbm_reconnect`), per la 1.13. (media, alla 556): Test CAT riuscito e poi Annulla: la radio resta chiusa, senza riconnessione né avviso.
  - **593** (media, alla 551; il punto JTTY alla 561): Audio che non riparte: radio con scheda USB interna spenta all'avvio; in JTTY falso «nessun audio» e scheda riaperta ogni 5 secondi. FATTA il 22/12 (commit 935752adf).
  - **593** (media, alla 551; il punto JTTY alla 561): Audio che non riparte: radio con scheda USB interna spenta all'avvio; in JTTY falso «nessun audio» e scheda riaperta ogni 5 secondi. FATTA il 22/12: la scheda dalla 551 (`test_nbm_audio_card`), il punto JTTY dalla 561 (9f7c0fa0e).
  - **594** (bassa, fatta dalla 562): Riquadro rosso degli avvisi: audio muto, guasto del CAT, ADIF di un altro programma ed errori dell'SDR si coprono a vicenda e non tornano; avvisi del cambio in corsa nella barra di stato nascosta. FATTA (dalla 562, `test_nbm_alerts`), 939cc690c; gli avvisi del cambio in corsa (594.10) con la 581, fatta il 22/12; a turno dalla 874.
  - **595** (media, alla 560): Log diviso: l'estratto ADIF dell'FT8 Activity e le scelte «lavorate oggi» non vedono i QSO della Multi Answer. FATTA il 22/12 (commit 61b49c141).
  - **595** (media, alla 560): Log diviso: l'estratto ADIF dell'FT8 Activity e le scelte «lavorate oggi» non vedono i QSO della Multi Answer. FATTA il 22/12 (ramo claude/v560-adif-altro-programma-f244eb).
  - **596** (bassa, alla 557): Spot a PSK Reporter sulla banda sbagliata (I/Q diretto dell'IC-7610, copia in solo ascolto, TCI caduto); I/Q che non parte con la radio accesa da NBMODES. FATTA il 22/12 (commit ed735565a).
  - **624** (media, alla 553, dalla seconda revisione): la guardia dei 10 minuti della Multi Answer guardava solo il nominativo, e dalla 512 si riempie anche dopo un riavvio: lo stesso nominativo su un'altra banda o in un altro modo entro 10 minuti, con la MA a slot, riceveva l'RR73 ma il QSO non si registrava. FATTA il 22/12 (ramo `claude/v553-dk5ew-log`, `test_nbm_log_guard` maGuardBandAndMode): la MA usa la guardia dei 10 minuti con nominativo, banda e modo.
  - **647** ANNULLATA il 22/12: spegnere da solo MSHV nella fase tardiva quando non porta righe nuove. Misurato su quattro operatori: si spegnerebbe in 48 sessioni su 48 e si perderebbe fino al 12-21% delle righe «(L)». IC8TEM: «io vorrei spegnere eventualmente solo decodium se non contribuisce. mshv non lo devi spegnere mai». Resta la 601 per Decodium.
  - **648** (bassa, sessione generale, dalla 564): con la cascata sulla GPU la finestra di ascolto MS restava disegnata al posto vecchio fino alla riga dopo. FATTA il 22/12.
  - **654** (media, sessione generale, dalla 551): in JTTY l'audio di trasmissione seguiva la strada della ricezione. Con RX dalla scheda e TX dal TCI andava a una scheda del PC e non alla radio. FATTA il 22/12, da provare con una radio TCI.
- **Terza revisione del codice della 1.13** (22/12, 11 difetti confermati), sessione generale. FATTE il 22/12, per il terzo giro di prova:
  - **661** (media, dalla 592): in trasmissione con le Impostazioni aperte, cambiata una casella della taratura e poi Annulla: lo spegnimento del PTT si perdeva e la radio restava in trasmissione, sorda. Ora la taratura toccata non fa più credere chiusa la radio. Prova: `test_configuration_radio` calibrationTouchedThenCancelKeepsTheRadio.
  - **662** (bassa, dalla 509): col TCI l'avviso rosso «la radio trasmette ma NBMODES no» restava a video a trasmissione finita, se intanto si era toccata la taratura. Stessa causa della 661.
  - **663** (bassa, dalla 591): WSPR e FST4W con salto di banda e Tune automatico: se la radio si stava aprendo a fine ricezione il beacon non trasmetteva più, senza avviso. Ora ascolta un periodo e riprende. Prova: `test_beacon_tx_controller` refusedAutomaticTuneListensThenGoesOn.
  - **664** (media, dalla 577): col decoder FT8 multithread spento non uscivano più le decodifiche a7 e la casella «AP storico» non faceva niente. Prova: `test_nbm_defaults` heardHistoryReachesBothEngines.
  - **665** (media): Multi Answer rimasta accesa: dopo un QSO in Q65 o JT65, tornati in FT8 sulla stessa frequenza, la TX si accendeva da sola e chiamava CQ. Negli stessi modi il tempo massimo delle funzioni W&R e W&C ora ferma la TX. Prova: `test_nbm_multianswer_sim` servesOnlyItsModes.
  - **666** (bassa, dalla 564): Q65 a finestre strette in solo ascolto: con la Multi Answer rimasta accesa il decoder aveva 3,2 s invece di 12. Stessa prova.
  - **667** (bassa, dalla 586): log diviso: i QSO in MSK144, JT65 o Q65 normale, dove la Multi Answer non lavora, andavano solo nel file a parte. Ora vanno nel log di sempre e nei log in rete. Stessa prova.
  - **668** (bassa, dalla 586): spegnendo la Multi Answer con degli RR73 in aria uscivano più finestre di fine sessione, le ultime con «1 QSO nel file». Ora è una sola e dice il totale. Prova: `test_nbm_multianswer_sim` splitLogAlwaysTellsTheTotal.
  - **669** (bassa, dalla 634): «Uscita I/Q per QMAP/MAP65» cambiata dalla linguetta CPU LOAD in trasmissione poteva ammutolire l'audio in aria. Ora si applica a fine TX. Prova: `test_nbm_map65_window` neverWhileTransmitting.
  - **670** (media, dalla 522): radio accesa dopo NBMODES: gli spot a PSK Reporter partivano senza nominativo e locatore di chi riceve. Prova: `test_pskreporter_transport` waitsForTheStationCallsign.
  - **671** (bassa, dalla 631): con un secondo NBMODES e MAP65 aperti l'avviso dell'aggiornamento diceva solo il primo motivo. Ora dice quello di adesso. Prova: `test_nbm_update_restart`.
- **672** (media, sessione generale, dal controllo voce per voce del 22/12): unendo due rami, git incollava due testi vicini delle traduzioni in un solo messaggio e il primo usciva in inglese: 67 testi in 22 lingue, 8 in italiano. FATTA il 22/12, con gli 11 testi della ricerca nel manuale (voce 498) mai tradotti e tre testi col nome o il posto sbagliato (voci 553 e 615). Prova: `test_nbm_defaults` translationsKeepOneTextPerMessage.
- **673-681**, dal controllo voce per voce delle 526-641 (22/12), DA FARE per la 1.13:
  - **673** (alta, alla 550): se un antivirus o un altro programma teneva `CALL3.TXT` o `CALL3-imparati.txt`, l'aggiornamento li prendeva per vuoti e li riscriveva: sparivano i nominativi messi a mano e i locatori imparati. FATTA il 22/12: un file che c'è ma non si legge ferma l'aggiornamento con un errore chiaro, i file restano come sono e si riprova la volta dopo. Prova: `test_nbm_call3_merge` unreadableFilesAreNotRewritten.
  - **674** (alta, alla 558): JT65 con OOO/RO e Q65 Pile-up, nel log i rapporti del QSO di prima. FATTA il 23/12: cambiando stazione nel campo DX call i rapporti si azzerano. Prova: `test_nbm_tx_switch` reportsStayWithTheirStation.
  - **675** (alta per l'Echo, alla 558): Echo ripartito a Monitor spento, il controllo della TX usa le correzioni volute e non quelle date alla radio. FATTA il 23/12: a Monitor spento vale l'ultima correzione mandata alla radio. Prova: `test_nbm_tx_window` echoWithMonitorOff. Resta la prova con la radio finta.
  - **676** (media, alla 558): deep search JT65, si leggono solo i primi 10.000 nominativi di CALL3. FATTA il 23/12: l'aggiornamento di CALL3.TXT tiene a parte i nominativi EME (`CALL3-EME.txt`) e il decoder li carica per primi. Prove: `test_jt65_eme_calls`, `test_nbm_call3_merge` emeCallsKeptForDeepSearch.
  - **677** (media, alla 558, circa un giorno): Multi Answer nel Q65 Pile-up in EME, quattro punti. FATTA il 23/12, tutti e quattro. Prova: `test_nbm_multianswer_sim` q65EmeRrrHasALimit. Da provare col programma intero e in aria.
  - **678** (bassa, dalla 536): la larghezza di Attività di banda si perde partendo dalla vista MSHV. FATTA il 23/12 per la 1.13.
  - **679** (media, alla 526): le voci del rotore aprono il riquadro «Rotore» delle Impostazioni; casella per spegnere l'AGC automatico via CAT (`NBM/AgcAutoCat`). FATTA il 23/12 per la 1.13.
  - **680** (bassa, sessione generale): prove di guardia mancanti.
  - **681** (bassa, alla 549): «Segnala problema» lento con un registro grande; «Remove Lock File» su Mac e Linux toglie il blocco anche a un NBMODES aperto. FATTA il 23/12 (sessione 549, dettagli in REQUISITI).
- **682-689**, trovate dalla revisione della 561 (22/12, elenco completo nella nota di consegna), DA FARE per la 1.13, le basse se c'è tempo:
  - **682** FATTA il 23/12 (media): il rinvio di tutte le decodifiche a JTAlert e GridTracker non parte se l'ultima riga decodificata era nascosta (`replayDecodes`).
  - **683** FATTA il 23/12 (media): Hound, l'RR73 della Fox letto solo dalla fase tardiva si vede ma non ferma la TX e non registra il QSO.
  - **684** FATTA il 23/12 (media): con Bypass una parola chiave azzera lo stesso i punteggi del W&P. Decisione di IC8TEM: «bypass supera tutte le filtrazioni a prescindere».
  - **685** FATTA il 23/12 (media): Filtri, «Territori» vuole il nome breve con le maiuscole esatte; «DXCC» si divide anche agli spazi, quindi «EU Russia» prende la Bielorussia.
  - **686** FATTA il 23/12 (bassa): Q65, le medie non passano dai filtri prima della risposta automatica; «CQ: nessuno» guarda la parola sbagliata.
  - **687** FATTA il 23/12 (bassa): aiuto F3, lettere sbagliate in quasi tutte le lingue tradotte.
  - **688**, alla 1.14 (bassa): percorsi sbagliati in due testi, caselle «anche bip» che non suonano mai (da togliere), fumetti dell'importazione troppo lunghi.
  - **689** (bassa, sessione generale): nei PDF dei manuali i collegamenti al manuale W&P sono rotti. FATTO lo script `manual/build-manual.sh` (resta il testo, senza collegamento); i PDF si rigenerano alla fine.
- **690** RINVIATA alla 1.14 il 23/12 (pronta, ma a 4 thread la decodifica finisce 0,3 s dopo per periodo). (media, dalla revisione della 566, alla 550): FT8 a più thread, ogni thread toglie dal segnale quello che ha trovato senza aspettare gli altri (`ft8_decodevar.f90`, `mtd_publish_worker`): un segnale al limite può cambiare di 1 dB o mancare da un giro all'altro (2 giri su 42; a un thread mai). Causa letta nel codice, da provare. DA FARE per la 1.13 solo se le righe restano le stesse e la CPU non sale, altrimenti 1.14. Dopo si può riprendere il punto 9 della 566 (41 MB in meno).
- **691** (bassa, dalla revisione della 566, sessione generale): MSHV, per un segnale in ritardo (DT oltre +1,85 s) il ritocco del tempo prima di toglierlo leggeva memoria mai scritta (`BestIdtft8` in `decoderft8.cpp` e `decodersfox.cpp`). FATTA il 22/12: quelle celle valgono zero. Per gli altri segnali non cambia niente.
- **692** (media, dal terzo giro di prove, sessione generale): a 1024x768 la linguetta Radio delle Impostazioni scorreva ancora di lato (162 px in italiano, 92 in inglese, 255 in tedesco), e in tedesco anche Generali (38 px). C'era già nella 1.12.0. FATTA il 22/12: «Ferma la TX se il ROS resta sopra» sta sotto la casella del ROS, i due avvisi ALC e potenza su due righe, «Ripristina aggiornamento» di Hamlib sotto l'altro pulsante, «CQ diretto solo se per me» una riga più giù. Prova: `test_nbm_cfg_more` noTabScrollsSidewaysAt1024 (it, en, de).
- **693** (alta, IU1DOF Mario, zip del 22/12; IC8TEM: «Sì, tutte e quattro»; sessione 559): doppio clic con la TX ferma e la Multi Answer accesa, la prima trasmissione va alla stazione cliccata e mai al CQ. FATTA il 22/12 (commit d56b6ecfe, prova `test_nbm_ma_click`); da provare a programma acceso.
- **694** (alta, IU1DOF, come sopra): stazione cliccata dall'operatore, valgono le ripetizioni delle Impostazioni; alla fine la TX si ferma e torna al CQ solo con «poi CQ» acceso. Per chi chiama noi restano le 3 prove. FATTA il 22/12 (commit d56b6ecfe, prova `test_nbm_ma_click`); da provare a programma acceso.
- **695** (alta, IU1DOF, come sopra): clic mentre la Multi Answer chiama una stazione che non risponde, passa subito a quella cliccata; un QSO già avviato si finisce prima. FATTA il 22/12 (commit d56b6ecfe, prova `test_nbm_ma_click`); da provare a programma acceso.
- **696** (media, IU1DOF, come sopra): prima di riavviarsi per un aggiornamento NBMODES avvisa e aspetta che mouse e tastiera siano fermi da due minuti. FATTA il 22/12 (commit d56b6ecfe e 340715285, prova `test_nbm_close_order`).
- **697** (bassa, resto della 587 e della 649, sessione 559): Multi Answer a uno slot, col DX cancellato dopo la sua conferma può aspettare un periodo in più e poi tornare al CQ riaccendendo la TX da sola; non dopo «Arresta TX». FATTA il 22/12 (commit d56b6ecfe, prova `test_nbm_ma_click`); da provare a programma acceso.
- **698** (media, seguito della 651, sessione 549): avvisi che si aprono ancora con la TX accesa e si impilano a stazione incustodita (dati LoTW, WSPR_history.txt, file c2, WAV, ALL.TXT, Fox, Status File, errori SSL, log ADIF e wsjtx.log, dati del QSO non validi): basta il riquadro rosso, la TX può continuare. Se wsjtx.log dà errore, oggi il QSO entra nel log ADIF solo dopo l'OK. FATTA il 23/12 per gli 11 messaggi che tornano da soli (sessione 549, dettagli in REQUISITI); restano quelli rari, elencati lì.
- **699** (media, seguito della 651, sessione 549): TX a vuoto o inattesa. WAV aperto dal menu File con «Abilita TX» acceso (il pulsante sembra spento ma la TX parte); scheda di trasmissione staccata a TX già partita (PTT giù e silenzio fino a fine periodo) o già assente; thread della radio fermo con «Abilita TX» che resta acceso. Letti nel codice. FATTA il 23/12 (sessione 549, dettagli in REQUISITI).
- **700** (media, trovata con la 651, sessioni 650 e 549): dopo un cambio di configurazione o di profilo l'Icom in rete potrebbe non ricollegarsi, perché la sessione è una sola e si ferma alla fine del ciclo degli eventi. FATTA il 22/12 dalla 650 (`Audio/NbmIcomLan.cpp`).
- **701** (media, trovata dalla 561, vecchia): Fox. Chi è già nel QSO con la Fox non è esente dal filtro a priori (`mainwindow_apfilter.cpp` non guarda gli slot della Fox): una risposta a priori debole è trattenuta e la Fox la riceve solo quando il Hound la ripete, 30 s dopo. Inoltre le righe confermate con [PSK] o [BIS] entrano nella coda di chi chiama. Letto nel codice. FATTA il 23/12 (9d07e1c81 e 34e33d0ea, prova `test_nbm_ap_filter`).
- **702** (bassa, trovata dalla 561, vecchia): nominativi col prefisso lungo quanto il nominativo (VP2V/WE9G, DU3/W6QT). La riga per me non diventa rossa e la fase tardiva ne prende male la base: usare `Radio::base_callsign` come nella voce 643. FATTA il 23/12 (5c5ba1eb0, prove `test_nbm_addressed_to_me` e `test_nbm_ap_filter`).
- **703** (bassa, trovata dalla 561, vecchia): ALL.TXT. I duplicati delle righe trattenute ci vanno due volte, e le righe scartate dal controllo di MSHV non ci vanno mentre il manuale dice di sì. FATTA il 23/12 (057d107bc, prova `test_nbm_ap_filter`): i duplicati non si riscrivono; per le righe scartate si è corretto il manuale, perché in ALL.TXT non vanno.
- **704** (studio, IC8TEM il 22/12: «apri nuova sessione per studiare che novità ci sono tra wsjt-x 3.3.0 beta 8 e beta 13»): che cosa cambia nel WSJT-X ufficiale dopo la nostra base e che cosa conviene portare. Rapporto in `docs/STUDIO-WSJTX-BETA8-BETA13.md`; la JTTY è già fatta (544). IN CORSO.
- **705** (trovato dalla 565, sessione aperta da IC8TEM il 22/12): la pagina QO-100 delle Impostazioni cambia da sola la sorgente SDR: SpyServer e KiwiSDR diventano SDRplay a ogni OK, perché la sua tendina non li conosce (`widgets/NbmQo100Page.cpp`). Difetto della 1.11.0 e della 1.12.0. FATTA il 22/12 (commit 382824868, prova `test_nbm_qo100_page`), corrette anche altre quattro tendine della pagina; da vedere a schermo dopo le 24:00.
- **706** (seguito della 565, sessione aperta da IC8TEM il 22/12): QMAP anche nei pacchetti Windows 32 bit, Linux, Arch e macOS; fino alla 1.12.0 c'era solo in quello a 64 bit (`WSJT_SKIP_QMAP=ON` negli altri). FATTA il 22/12 (ramo `claude/nifty-easley-f1f286`): ogni pacchetto cresce di meno di 1 MB e quello di Windows a 64 bit resta uguale. Quei pacchetti si compilano e si provano solo su GitHub, il giorno della pubblicazione: che cosa guardare e come tornare indietro in `docs/MAP65-QMAP-DA-SDR.md`.
- **707** (seguito di 565 e 634, sessione aperta da IC8TEM il 22/12): SDRplay, IC-7610 ed ExtIO si aprono e si chiudono fuori dal thread dell'audio; oggi in ricezione un ricevitore lento può far perdere un periodo. Coi ricevitori veri non si può provare: se non è pronta prima dell'ultimo giro va nella 1.14. FATTA il 22/12 (commit 7a711e61b).
- **708** (IC8TEM il 22/12: «il manuale pdf del programma deve essere anche riscritto in una finestra popup con la riga di ricerca del testo»): la finestra c'è già dalla 1.11.0 (voce 498, ☰ › Aiuto › Manuale NBMODES…) ma si trova male, perché F1 apre la guida di WSJT-X su internet. F1 apre la nostra; controllo che nella finestra ci sia tutto il PDF e che la ricerca trovi ogni testo; prova della finestra vera. FATTA il 22/12 (commit d0c8bebd7).
- **709** (bassa, trovato con la 705): `tools/update-translations.py`, se lo si rilancia, fa sparire 281 testi italiani ancora in uso, scritti in 16 intestazioni che `CMake/Sources.cmake` non elenca (la più grossa è `widgets/NbmStationCheckLogic.hpp`, 99). Oggi non manca niente. Rimedio: elencarle, come fatto per `Audio/NbmIqSources.hpp`; attenzione a `NbmHighlightDialog.hpp`, che ha Q_OBJECT. FATTA il 31/12: 26 intestazioni elencate (il 31/12 i testi a rischio erano 349), più due `.cpp` di `nbm_iq_source`. Misura su una copia: testi italiani in uso persi da 349 a 0. La prova `nbm_translation_headers` fallisce se una nuova intestazione con testi non è elencata. Se si rilancia lo strumento, entrano anche circa 290 voci vuote in contesti che il programma non usa (per esempio `nbm::station`): non fanno danno.
- **710** (media, trovato con la 650): all'avvio con una radio in CAT la frequenza va su quella standard del modo (14,0755 → 14,074) anche con «Monitor returns to last used frequency» acceso. Visto nella prova dei profili, con la radio finta: prima si controlla in un avvio normale e si confronta con WSJT-X, poi si decide. FATTA il 23/12: c'era anche nella base WSJT-X 3.3; corretta solo con l'opzione accesa.
- **711** (bassa, trovata con la 660): TS-2000 in full duplex sui satelliti, con la sua modalità SAT (comando `SA`). Con la 660 usa lo split fra i due VFO e quindi non riceve mentre trasmette. I parametri del comando vanno letti sul manuale della radio e provati da chi ce l'ha: dopo la 1.13. DA FARE.
- **712** (media, trovata con la 660): col CAT nativo IC-9700, IC-9100 e IC-910H rifiutano una banda che è già sull'altro ricevitore, e la frequenza non cambia. Difetto di prima. FATTA il 23/12 (ramo `claude/v712-icom-bande`), anche per Icom LAN: si scambiano Main e Sub e si riprova. Cosa cambia è in REQUISITI-IC8TEM.md.
- **714**, il programma poteva cadere partendo nella Vista 1024 FATTA il 23/12 (commit d9ef7bff5, sessione 561): difetto della 1.12.0, da citare nelle novità. Cosa cambia è in REQUISITI-IC8TEM.md.
- **715**, nei temi scuri i collegamenti «recenti» e «Riconnetti» e la scala del misuratore (vista JTDX) si leggono FATTA il 23/12: trovata dalle foto del sesto giro, vista normale e JTDX col tema Notte. Il riquadro rosso degli avvisi resta com era (fondo sempre chiaro).
- **718**, finestra Log QSO: il pulsante «Aggiungi» dei commenti si legge intero FATTA il 23/12: trovata dalle foto del settimo giro. WSJT-X lo teneva largo 45 pixel, giusti solo per l'inglese «Add».
- **719**, vista JTDX: i messaggi della barra in basso si leggono FATTA il 23/12: trovata dalle foto del nono giro. Uscivano neri su blu scuro, anche «TX non partita».
- **720**, tema Notte: cambiando modo le righe già scritte restano leggibili FATTA il 23/12: trovata dalla sessione 562. Diventavano nere su fondo scuro.
- **716** FATTA il 23/12 (per la 1.14, ramo `claude/v716-q65-bessel`): metrica di Bessel nel Q65, voce in Decodifica accesa di serie (deciso da IC8TEM), segno (B) nelle righe, misure e falsi in REQUISITI. Restano alla sessione generale il programma intero, test_displaytext, test_streaming_* e jt9 coi WAV.
- **717** FATTA il 23/12 (per la 1.14, IC8TEM il 23/12, alla 558; ramo `claude/v717-q65-media`): Q65 con la media accesa, le altre stazioni in banda possono sparire. Se vicino alla RX non si decodifica niente, la lista dei segnali da provare viene rifatta sugli spettri mediati (`q65_ccf_22` chiamata con `iavg` 1 o 2) e non sul periodo appena ricevuto. Difetto di WSJT-X, segnalato nella pagina di Q65Live (OZ9AAR); da noi visto leggendo il codice, da provare con un file. Rimedio: tenere anche la lista del periodo singolo.
- **713** (alta per il Mac, trovata con la caduta di IK0LYL del 22/12, «545 seguito»): se macOS rifiuta la pila da 16 MB, `lib/nbm_thread_stack.h` torna senza dirlo a quella piccola e NBMODES potrebbe cadere ancora: meglio saltare quel periodo e scriverlo nel registro. Più una prova che misuri la pila dentro il thread vero di MSHV, in FT8 e in FT4 (`test_nbm_mshv_threads`). FATTA il 23/12 (`test_nbm_thread_stack`, `test_nbm_mshv_threads`). Resta la prova su un Mac vero.
- **Richieste di IC8TEM su Decodium nella fase tardiva** (22/12), alla 558:
  - **601** FATTA il 22/12 (ramo `claude/v558-q65-jt65-f24895`, `test_nbm_late_batch`): scelta Automatico / Sempre / Mai in Decodifica › Motore Decodium (SuperLDPC); in Automatico si spegne fino alla chiusura se dopo 10 periodi trova da solo meno del 3% delle righe. Resta la prova in aria.
  - **602** FATTA il 22/12 (stesso ramo, `test_nbm_late_batch`): sui PC lenti Decodium salta i primi 4 periodi dopo l'avvio. Resta la prova su un PC vecchio.
  - **596** (bassa, alla 557): Spot a PSK Reporter sulla banda sbagliata (I/Q diretto dell'IC-7610, copia in solo ascolto, TCI caduto); I/Q che non parte con la radio accesa da NBMODES. FATTA il 22/12 (dalla 557), per il terzo giro di prova.
- **Trovati dalla 561 lavorando sulle segnalazioni di IK0NHT** (22/12), alla 561:
  - **597**: la linguetta «Avvisi sonori» delle Impostazioni promette suoni che non arrivano mai (dal 5/12, IC8TEM: «avvisi sonori mai»): si toglie. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **598**: manuale italiano: Alt+C cancella le righe e Alt+R cerca il nominativo, non quello che c'è scritto. I tasti restano come sono. FATTA il 22/12 (manuale, ramo claude/v561-ik0nht-11fdcb).
  - **599**: finestra Filtri: «passa sempre» non salva una stazione da paesi, quadrati e continenti. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **600**: finestra Filtri: con i continenti scelti spariscono anche le stazioni senza paese noto (marittimi mobili, prefissi nuovi). FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **616**: parole chiave «nascondi» e «mostra solo»: buttavano via anche le righe dirette a me e quelle del DX in corso, pure per Multi Answer e auto-sequenza. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **617**: «guarda solo il nominativo di chi chiama» guardava la parola sbagliata in «CQ POTA …», nei CQ in Q65 e FST4 da 60 s in su e in «TU; …». FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **618**: la striscia «chi mi chiama» contava male i periodi: con i filtri accesi spariva prima, con la riga vuota spenta non spariva più. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **619**: riconfigurazione guidata: il passo 5 apriva Notifiche invece di Avanzate. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **620**: in sei lingue due pulsanti della finestra principale avevano la stessa lettera Alt e non ne scattava nessuno. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **642**: la fase tardiva buttava via i CQ direzionali («CQ DX …», «CQ POTA …»). FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **643**: la fase tardiva buttava via le righe doppie delle DXpedition e gli scambi dei contest; la Multi Answer poteva mettere in coda la parola «RR73;». Seguito: rapporto ricevuto giusto nel log, DX speciali nelle righe doppie. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **644**: errori vecchi dei quattro manuali; nella finestra Filtri un quadrato di 6 caratteri in «mostra solo» nascondeva tutto. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb). HTML e PDF dei manuali, anche quelli del W&P, da rigenerare.
  - **645**: importazione da JTDX: il perché dei valori scartati era solo in italiano; ora è in tutte le lingue. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **646**: Bypass non mostrava le decodifiche a priori trattenute; la riga «Trattieni le AP deboli» era grigia nei modi sbagliati. Seguito: righe trattenute in grigio, che non tolgono quelle buone. FATTA il 22/12 (ramo claude/v561-ik0nht-11fdcb).
  - **611** (bassa, sessione generale), dalla revisione della 590: Multi Answer, chiamata trovata dalla fase tardiva prima della fine del suo periodo (in FT4 quasi sempre: 6,2-7,4 s su 7,5): si rispondeva un giro dopo. FATTA il 22/12: la riga del periodo ancora in corso si serve subito, mai a TX accesa. Prova: test_nbm_multianswer_sim, lateLineBeforeItsPeriodEnds.
- **Richieste di Felipe CE3SX** (22/12), approvate da IC8TEM («facciamo la richiesta 2, la richiesta 4 e le richieste per la cascade (Waterfall). tutto deve essere visibile in tutte le gui»), ramo `claude/v655-ce3sx-1ccddd`:
  - **656**: una banda tolta sparisce davvero, QO-100 compresa; un punto solo e una tabella per i pulsanti delle bande. FATTA il 22/12 (`test_nbm_band_visibility`, `test_nbm_choice_pill`, `test_wsjtx_band_pills`).
  - **658**: Tx1 saltato col doppio clic resta saltato, anche dopo Esc, come «SkipTx1» di JTDX, e si vede in ogni vista. FATTA il 22/12 (`test_nbm_tx1_choice`, `test_wsjtx_tx1_tx1`, `test_wsjtx_tx1_riavvio`).
  - **655**: pulsante «Pulisci DX» in tutte le viste, non solo in quella JTDX. FATTA il 22/12 (`test_nbm_fit_button`, `test_wsjtx_clear_dx_viste`, `_1024`, `_125`).
  - **657**: cascata, righe verde e rossa solo in alto e ora a destra, a scelta. FATTA il 22/12 (`test_widegraph_look`, `test_wsjtx_waterfall_lines`).
- **Controllo prima di pubblicare la 1.13** (trovato dalla 563): la 1.11.0 e la 1.12.0 rifiutano i pacchetti di aggiornamento oltre 200 MiB (209,7 MB). Quello x64 è passato da 112,2 MB (1.10.0) a 155,5 MB (1.11.0) a 180,2 MB (1.12.0): se supera il limite nessuno si aggiorna più da solo. I 24 MB della 1.12.0 sono i driver della voce 537: `CMake/Install.cmake` mette in ogni pacchetto Windows sia `setup32.exe` sia `setup64.exe` di Icom e i CP210x di tutte le architetture. Nel pacchetto x64 bastano quelli a 64 bit (circa 13 MB in meno, nessuna funzione tolta); in quello x86 servono tutti e due, perché NBMODES a 32 bit gira anche su Windows a 64 bit. Da capire i 43 MB della 1.11.0. Lo fa la 566.
- **659**, QO-100 come una banda, in full duplex. IC8TEM: «qo-100 deve essere trattato come una banda», «se puoi addirittura ripristinare da wsjt-x il full duplex per qo-100 allora andiamo bene». FATTA il 22/12 (ramo `claude/v659-satelliti-9929e0`, prove `test_nbm_sat_band` e `test_nbm_crossband`; seguito sul ramo `claude/v660-pillola-rs44`, prova `test_operating_frequency`). Da provare in aria.
- **660**, banda RS-44 in FT4 col Doppler. IC8TEM: «introduci una nuova banda RS-44 FT4: in uplink siamo a 145993 LSB e downlink 435612 USB», «se trovi da internet i dati kepleriani puoi applicare anche il doppler per il passaggio». FATTA il 22/12 (ramo `claude/v659-satelliti-9929e0`, prove `test_nbm_sat_doppler`, `test_nbm_sgp4`, `test_nbm_sat_band`, `test_hamlib_transceiver`, `test_nbm_native_cat`, `test_configuration_radio`). Pillola di banda in ogni vista sopra la voce 656 e correzioni dal giro fuori schermo (ramo `claude/v660-pillola-rs44`, prove `test_nbm_band_visibility`, `test_nbm_band_pill`, `test_frequency_list`, `test_operating_frequency`). Richiesta di IV3DXW, passata da IC8TEM il 22/12 («commit da iv3dxw»): «per RS44 FT4 direi che servono due cose: il full duplex, forse lo hai già; la scrittura della frequenza TX, RX, il modo SAT e il nome SAT nei campi»: il full duplex e tutti i campi c'erano già tranne il modo del satellite, aggiunto (SAT_MODE VU per RS-44, SX per QO-100; prove `test_nbm_log_satellite`, `test_nbm_crossband`). Da provare in aria.

## Per la 1.12.0 (deciso da IC8TEM il 18/12)

- **506**: cluster DX che «tace». IC8TEM: «ok segna come commit per 1.12». Caso reale: zip dell'assistenza di IW2DNI del 18/12 20:42 UTC, dalle 19:13 UTC il server DM4X (dm4x.ddns.net:8500) accetta il collegamento, non manda nulla (nessun invito «login:», nessuno spot) e lo chiude dopo 135 s esatti; NBMODES riprova dopo 60 s e si ricomincia (26 chiusure in un'ora e mezza, pallino rosso nella riga Rete del riquadro Stato anche a collegamento già tornato). Provato dal PC di sviluppo: 135,0 s e 0 byte sia senza nominativo sia con N0CALL. Da fare in `widgets/NbmCluster.cpp` (`ClusterClient`): se un server chiude più volte di fila senza aver mandato neanche un byte (o senza l'invito entro N s), passare da solo al server di riserva (se c'è) e scriverlo nella riga Rete con un testo chiaro («il server non risponde: uso la riserva X»); senza riserva, allungare l'attesa fra i tentativi invece di 60 s fissi. La riga rossa deve tornare verde quando il collegamento riparte. Prova in `tests/unit/` con un server finto che accetta e tace. FATTA il 22/12 per la 1.13 (sessione 554); riserva di serie `dxmaps.com:7300`, scelta da IC8TEM. Aggiunte dal registro di IW2DNI del 19/12 («Sì, segnale»): (a) il controllo del silenzio va dentro `nbm::ClusterClient` (NbmCluster.cpp), cosi' vale anche per DM4X (`m_nbmDm4x`): dopo un calo di rete alle 21:12 il socket DM4X e' rimasto aperto solo dal lato del PC per 5 h 40 min senza dati; dopo 10 minuti senza byte una riga vuota e, senza risposta in 2 minuti, `abort ()`; (b) azzerare l'attesa crescente solo se dopo il login e' arrivata almeno una riga (oggi alla riga 155 basta restare collegati 120 s: DM4X chiude a 134 s e resta sempre «tentativo 1», 19 tentativi all'ora); (c) il consiglio «usa un SSID» aggiunge sempre «-2» (IW2DNI-2-2): se c'e' gia' un SSID proporre -N+1, e distinguere chiusura prima dell'invito («il server rifiuta il collegamento: prova un altro cluster», 72 chiusure in meno di 0,5 s su 9A0DXC) da chiusura dopo il nominativo; (d) nel registro durata, byte ricevuti e primi 120 caratteri del server a ogni chiusura, e il nome del server nella riga «nuovo tentativo»; (e) «Riconnetti» deve ricollegare anche DM4X (oggi nasconde solo la riga).

- **513** FATTA il 19/12 (commit f3f5e94ec su rel1100), IC8TEM: «Tienila per la 1.12.0». Il Tx5 in attesa (73 chiesto col doppio clic dopo «Invia 73 dopo RR73» spento) non torna al Tx1 per l'RR73 del DX a un'altra stazione (IW2DNI 19/12 07:15 UTC); riga «PER ME» del registro corretta. Da provare in aria.

- **543** FATTA il 19/12 (ramo `claude/v543-mac-ik0lyl-34acfb`, unita nella 1.12.0), IK0LYL (1.11.0, macOS 10.15, FTDX-3000): chiusure improvvise senza traccia. Corretti: registro vuoto in «Segnala problema» (ora UTC contro ora locale, su ogni sistema) con aggiunta della fine della sessione precedente e dei rapporti di crash; cartella dei dati sbagliata nel bundle rinominato NBMODES-IC8TEM.app (ALLCALL7.TXT, cty.dat, suoni, guida); riga ALLCALL7 fuori da Attività di banda; rapporto di crash anche su macOS/Linux; chiusura silenziosa per decoder non riavviabile; riga nel registro per la chiusura chiesta via UDP (seconda segnalazione con RUMlog aperto); App Nap spento; cascata su CPU in «Auto» sul Mac. Da provare sulla CI macOS (senza Mac). Proposte aperte: pila di jt9 su Mac, pila dei thread audio/radio, nuovo tentativo invece della chiusura per StateUnavailable, controllo del target minimo prima del caricamento, QAudioOutput ricreato a ogni fine TX su Catalina.

- **538** FATTA il 19/12 (ramo `claude/v538-dk5ew-4fbce5`, unita nella 1.12.0), DK5EW (1.11.0, IC-9700 «Fake It», FT8 2 m): la MA a uno slot torna alla coda o al CQ al 73/RR73 senza aspettare l'OK della finestra Log QSO (prima 8 minuti di attesa, 19:27:15 → 19:35:30); ridimensionamento della finestra con la disposizione rifatta a bordo fermo; «RIG failure» per il PTT che l'IC-9700 legge acceso ~1,2 s dopo il PTT spento (PTT spento ripetuto e 3 letture in più invece di chiudere la radio). Il punto 1 (un chiamante non in coda) era l'opzione «Salta chi è già lavorato sulla banda». Da provare in aria con un IC-9700 e «Chiedi di registrare» acceso.

- **553** FATTA il 22/12 (ramo `claude/v553-dk5ew-log` da rel1100), DK5EW (1.12.0, IC-9700 «Fake It», FT8 2 m): opzioni nuove, tutte spente o «unito» di serie: (1) Multi Answer › «Registra in automatico i QSO della Multi Answer» (niente finestra Log QSO per le registrazioni della MA; il pulsante Log QSO dell'operatore la apre ancora); (2) Multi Answer › «Log della Multi Answer» unito/diviso (diviso = un ADIF per sessione nella cartella MultiAnswer accanto al log, fuori dal log di sempre, da wsjtx.log, UDP, N1MM, Club Log, QRZ, Cloudlog ed eQSL, ma conta come lavorato anche dopo un riavvio; a fine sessione una finestra dice dov'è col pulsante Apri cartella); (3) Impostazioni › Registrazione › «Registra la frequenza del dial (senza audio)». **Resta aperto: RIG failure solo allo stop della Multi.** Nessun registro della 1.12.0 (pacchetto del 19/12 = 1.11.0, già spiegato dalla 538). Pista da verificare, non provata: lo stesso PTT letto in ritardo dall'IC-9700, ma su un percorso di stop (Halt TX a metà trasmissione o MA spenta col ritorno dal «Fake It») dove le attese della 538 non scattano, per esempio perché la richiesta RX non è più «attuale» (superata da un set arrivato allo stop) o le 2 attese finiscono. Niente correzioni a tentativi né messaggio nascosto: aggiunte righe di sola diagnosi (dettagli del rifiuto in `TransceiverBase::frequency_poll_complete`: PTT voluto/letto, richiesta attuale o superata, attese e rinvii rimasti, frequenza letta, split; stato di TX, PTT e split quando si spegne la MA). Chiesto a DK5EW il pacchetto di assistenza subito dopo il prossimo RIG failure allo stop. Da provare in aria: le tre opzioni con «Chiedi di registrare» acceso.

- **542** FATTA il 19-20/12 (ramo `claude/v542-ottimizzazioni-36bc1d`, unita nella 1.12.0), IC8TEM: «puoi studiare velocizzazione delle decodifiche ed ulteriori ottimizzazioni di cpu gpu ram?». Studio misurato in `docs/STUDIO-OTTIMIZZAZIONI-542.md` (decoder da solo su 2 core simulati, profilo a campioni, registro verboso). Tre correzioni sicure con le stesse righe decodificate: file `nbm_*.cfg` riscritti solo quando cambiano (−88% del tempo nella GUI a ogni decodifica), timer di WSJT-X con `system_clock` e senza `flush` a ogni chiamata (−93% a chiamata, ~17.500 chiamate a periodo in beta8), cascata senza GPU che al movimento del mouse ridisegna solo le strisce delle linee bianche. **Da decidere con IC8TEM** (non fatte, cambiano le decodifiche o sono grandi): D1 multithread di serie più leggero sui PC a 2 core da 4 GB (5,4 → 1,3 s di CPU a periodo, −4,6% di righe in banda affollata); D2 bilanciare i 2 thread del multithread (oggi 71/29); G1 memoria della GUI che cresce di 11-49 MB l'ora; D7 fase tardiva in un processo che resta acceso; G5 piccole spese nei timer della GUI. Da provare in aria: linee bianche della cascata col mouse, con e senza GPU.

- **545 seguito, chiusure improvvise su macOS (IK0LYL)**. CAUSA TROVATA il 22/12 col rapporto di crash di macOS: la pila dei thread di MSHV, come per DV6YDG. È già corretta per la 1.13 dalla voce 545, non nella 1.12.0; dati e misure in REQUISITI-IC8TEM.md (22/12). **Resta aperto**: (1) la prova su un Mac vero: il .dmg Intel della 1.13 a IK0LYL con la fase tardiva accesa; guardare anche il passo «Prove dei processi del Mac (voce 551)», mai girato; (2) e (3) FATTI il 23/12 con la 713 (pila rifiutata = periodo saltato e scritto nel registro; pila misurata nel thread vero in FT8 e FT4); (4) le chiusure del 19-21/12 hanno probabilmente la stessa causa, ma senza rapporto non si dimostra. Com'era prima del rapporto (20/12): Gaetano (1.11.0, macOS 10.15, Mac Intel) riferisce tramite IC8TEM: si chiude anche solo in ricezione, durante la decodifica, senza TX e senza traffico verso RUMlog; quando il Mac usa più memoria NBMODES cade, mentre JTDX sullo stesso Mac resta stabile; appena apre un'altra app (anche una scheda del browser) compare «chiusura inattesa… Riapri». Controllato il 20/12 sul codice, **nessuna causa dimostrabile**: (1) la memoria condivisa del decoder su macOS è POSIX (`lib/NativeSharedMemory.cpp`, shm_open e mmap con errore restituito; niente limiti SysV kern.sysv.shmmax); (2) `dec_data` (`DecDataMutex.cpp` lazy_zero_alloc) su macOS è un mmap anonimo con MAP_FAILED → std::bad_alloc; (3) le chiusure per UDP Close, StateUnavailable o StopFailed passano da close () e non fanno uscire la finestra «chiusura inattesa» di macOS, che vuol dire crash per segnale; (4) macOS sotto pressione comprime e usa lo swap, non fa fallire malloc per allocazioni normali; (5) nessun gestore di attivazione o focus nel programma. Differenza vera con JTDX: la fase tardiva FT8/FT4 (beta8 e Decodium come processi, MSHV dentro il processo con thread a pila di 512K fino alla 1.12.0, voce 545). Cose della 1.11.0 che reagiscono a un'altra app (App Nap, cascata OpenGL in «Auto») sono già tolte nella 1.12.0 (voce 543). Prova chiesta a Gaetano con la 1.12.0: Decodifica › Fase tardiva FT8/FT4 spenta; se non cade più, è la pila di MSHV (corretta sul ramo `claude/v545-pila-thread`). Aperto anche: G1 della 542 (memoria della GUI che cresce di 11-49 MB l'ora), da misurare su macOS con il rapporto .ips di «wsjtx» (campo footprint/phys_footprint) e con NBMODES-verbose.log.

- **549, NBMODES bloccato all'avvio sul Mac** FATTA il 22/12 (ramo `claude/v549-mac-ik0lyl`, unita nella 1.13), IC8TEM: «sì, fai le tre correzioni della 549». Registro verboso, debug della radio su Mac e Linux, jt9 rimasto: cosa cambia, misure e test sono in REQUISITI-IC8TEM.md. **Resta aperto**: (1) **la causa delle chiusure improvvise** di IK0LYL, quelle che hanno lasciato jt9 senza NBMODES: il .crash di «wsjtx» è arrivato il 22/12, vedi «545 seguito». Le sue due segnalazioni del 19/12 dalla 1.11.0 («Durante l'utilizzo e la trasmissione il programma è terminato all'improvviso», «Si chiude ripetutamente, parrebbe instabile e al momento non ci sono altri programmi in esecuzione a parte RUN Log») hanno il registro vuoto (difetto corretto dalla voce 543) e nessun rapporto di crash. Le pile dei thread e lo stop del Mac sono nella voce 551. (2) **Prova su un Mac e su un Linux veri**: le parti nuove fuori da Windows (jt9 che finisce da solo, seconda memoria, rinomine) qui sono state controllate dal compilatore e con un processo padre finto. Le provano per la prima volta `nbmodes-macos.yml` e `nbmodes-linux.yml`, con il passo nuovo «Prove del decoder e del registro (voce 549)» dopo il caricamento del pacchetto: alla prossima versione va guardato (`docs/LISTA-RILASCIO.md`). I flussi di WSJT-X con le prove accese su NBMODES non ci arrivano: `build-macos.yml` si ferma alla configurazione (manca FFTW in doppia precisione), `build-linux.yml` chiede un'immagine privata di WSJT-X. (3) **«Segnala problema» lento con un registro grande**: `lineTimeUtc` in `widgets/NbmReportLog.hpp` legge ancora ogni data con QDate e QTime, nel thread della finestra; stesso rimedio della correzione 1 (confronto come testo). (4) **«Remove Lock File»** (`remove_stale_lock_file` in `main.cpp`, difetto di prima): su Mac e Linux toglie il blocco anche di un NBMODES ancora aperto, e il secondo avvio ferma allora il jt9 del primo. Su Windows il file in uso non si cancella. (5) **Ipotesi scartata**: superldpc AVX2 sul Mac Intel. Il processore di quell'iMac è un Haswell e ha AVX2; con GCC le funzioni comuni non contengono istruzioni AVX, con Clang non è stato verificato.

- **604, NBMODES che non parte sul Mac** FATTA il 22/12 (ramo `claude/v549-mac-ik0lyl`, unita nella 1.13), IC8TEM: «i riscontri avuti da ik0lyl sono preoccupanti perché nbmodes non parte: il sistema operativo opera una sorta di protezione e non capisco perché: del resto non lo uso il mac quindi non posso capire bene». Istruzioni per ogni macOS, prova di avvio vera su GitHub e correzioni: cosa cambia è in REQUISITI-IC8TEM.md. **Resta aperto**: (1) **Quale blocco vede oggi IK0LYL**, la protezione di macOS o NBMODES fermo: nella foto del 22/12 (22:28) NBMODES è aperto, quindi oggi nessuno dei due; cadeva dopo («545 seguito»). (2) **Prova di avvio mai eseguita su un Mac**: alla prossima compilazione guardare il passo «Prova di avvio vera (voce 604)» e le foto. Non copre la scheda audio, il permesso del microfono e la finestra «si adatta a questo computer». (3) **Un indizio per le chiusure improvvise** (voci 545 e 549): nella 1.11.0 e nella 1.12.0, se il decoder non riparte entro 30 s NBMODES si chiude e il messaggio resta 2 ms: per l'operatore è una chiusura senza motivo e senza rapporto di crash. Non è dimostrato che sia successo a IK0LYL: cercare «Decoder startup failed» nel suo registro. (4) **Portachiavi**: chi ha salvato delle password (radio Icom in rete, Wavelog, cluster, Telegram) aspetta ancora fino a 10 s per ognuna se il portachiavi del Mac è bloccato. Un limite unico è possibile, ma quelle password non si caricherebbero: da decidere. (5) **Certificato Apple Developer ID**: è l'unico modo per togliere il blocco della prima apertura e le domande sul microfono a ogni versione. A pagamento, decide IC8TEM. (6) **Decoder mancante o bloccato** (popup della voce 496): finché il popup è aperto la TX non si ferma, come succedeva col messaggio «Decoder Error»: FATTO con la voce 651. (7) **Pulizia dei WAV, voce 514** (tutti i sistemi, trovata qui): `nbmPruneSavedWav` parte 60 s dopo l'avvio nel thread della finestra e cancella un file alla volta senza limite. Dal giorno dopo l'aggiornamento alla 1.13 toglie in un colpo tutto l'arretrato: sul PC di IC8TEM 442 file in 1 s (registro del 21/12, 18:31 UTC), quindi 10.000 WAV sono oltre 20 s di finestra ferma, molti di più su un PC vecchio. Da spostare in sottofondo come la pulizia del disco pieno (`freeDiskFromWavs`), con quella dei 30 giorni: la fa la voce 566 (punto 2).

- **652, NBMODES chiuso che resta acceso senza finestre** FATTA il 22/12 (ramo `claude/v549-mac-ik0lyl`, unita nella 1.13): 5 s per l'audio, 60 s per tutta la chiusura, impostazioni sul disco prima delle attese di decoder, audio e radio; cosa cambia è in REQUISITI-IC8TEM.md. **Resta aperto**: (1) mai provata a programma acceso né su un Mac vero: staccare la scheda USB, chiudere, guardare nel registro la riga «Chiusura: il filo dell'audio non si e' fermato». (2) Sul Mac il doppio clic su una copia che si sta chiudendo non mostra niente (macOS riattiva quella viva): si può solo accorciare l'attesa, e il manuale dice Opzione-Comando-Esc. (3) Cambio di configurazione con l'audio bloccato: la finestra nuova prova a riaprire la stessa scheda, che può restare occupata fino al riavvio di NBMODES. (4) Icom in rete dopo un cambio di configurazione (trovato leggendo, non provato): la sessione è una sola e si ferma a ogni fine del ciclo degli eventi (`Audio/NbmIcomLan.cpp`), quindi nella finestra nuova potrebbe non collegarsi. (5) Un'importazione di QSO in corso si aspetta ancora senza limite, prima del minuto e prima di scrivere le impostazioni: fermarla a metà rovinerebbe il log. Dopo 80 s un altro doppio clic lo dice e propone di chiudere quella copia, con «Annulla» già scelto. (6) Su Windows un filo fermo in un driver può tenere vivo il processo anche dopo il minuto (voce 479): i blocchi sono lasciati e NBMODES riparte, ma la porta di quella radio si libera solo staccando il cavo USB.

- **651, messaggi di guasto con la TX accesa** FATTA il 22/12 (ramo `claude/v549-mac-ik0lyl`, unita nella 1.13): decoder, scheda audio e radio; cosa cambia è in REQUISITI-IC8TEM.md. **Resta aperto**, per una voce nuova (numero dalla sessione generale): (1) **finestre che si aprono da sole con la TX accesa e coprono Halt TX, per il disco o la rete e non per un guasto**. Le più frequenti: elenco LoTW che non si scarica (ogni ora, una sopra l'altra), `WSPR_history.txt` e «Error saving c2 file» in WSPR (a ogni periodo; il secondo ferma anche la decodifica), «Error Writing WAV File», «Log File Error» per ALL.TXT, FoxQSO.txt, file di stato, errori SSL/TLS (orologio sbagliato, Windows 7 con certificati vecchi), «Log file error» del log ADIF e di wsjtx.log (qui il QSO entra nel log ADIF solo dopo l'OK), «Invalid QSO Data» con la registrazione automatica. Basta il riquadro rosso (`nbmShowAlert`, `Kind::Once`): la TX può continuare. Nel modo Fox c'è anche l'avviso di un'altra Fox sulla frequenza, che chiede proprio di smettere di trasmettere. Alt+H la ferma anche a messaggio aperto (voce 578), ma nessun messaggio lo dice. (2) **Scheda audio che si ferma senza dare errore** (USB staccata o driver fermo a TX già partita): il PTT resta giù e in aria va silenzio fino a fine periodo; col Tune finché l'operatore non lo toglie, o fino al limite del Tune se è acceso. (3) **Scheda di trasmissione già assente**: il PTT sale lo stesso per una frazione di secondo prima dell'errore. (4) **WAV aperto dal menu File con «Abilita TX» acceso**: il pulsante sembra spento ma la TX parte ancora al suo periodo. Le righe esatte sono nella nota di consegna della sessione.

- **551**, stabilità sul Mac con altri programmi aperti (20-22/12, ramo `claude/v551-mac-processi-15b246`). FATTA, un commit per causa: elenco in REQUISITI. Da provare su un Mac vero. **Per IK0LYL la caduta del 22/12 è spiegata** («545 seguito»): è la pila dei thread di MSHV, la cui correzione (voce 545) non è nella 1.12.0 pubblicata. Tre difetti che fanno cadere il programma sono invece dimostrati su Windows (il codice è lo stesso su ogni sistema) e corretti: (1) due decoder di MSHV attivi insieme (fase tardiva, secondo canale SDR, WideWatch, QO-100) condividevano piani e buffer FFT, e un cambio di modo in uno faceva cadere l'altro, 3 volte su 3; nei modi MS bastava anche un decoder solo, cambiando modo durante la sua decodifica; (2) la tabella dei nominativi abbreviati di MSHV, comune a tutti i decoder, non aveva lucchetto: due thread insieme, 5 cadute su 5; (3) i piani FFTW del Fortran senza lucchetti, come nel programma per Mac: 3 cadute su 3. Con un solo decoder in FT8, come usa IK0LYL, i primi due non si presentano; il terzo riguarda la decodifica MSK144, la decodifica veloce JT9 e i WAV a 11025 Hz. Restano aperti:
  - **Prove su Mac e Linux mai ancora eseguite**: girano nei workflow dei pacchetti, dopo il caricamento (13 in `nbmodes-macos.yml`, 9 in `nbmodes-linux.yml`: se una fallisce il pacchetto resta). Il primo giro è la prossima compilazione. `build-macos.yml` non può farle: si ferma alla configurazione (FFTW solo in singola precisione, avvisi di Clang come errori). Su Windows le parti che valgono solo per Mac e Linux (segnali, SIGPIPE, pila dei thread) sono saltate.
  - **DECISO da IC8TEM il 22/12**: «mshv non lo devi spegnere mai». La fase tardiva di MSHV resta accesa di serie anche sul Mac.
  - **Decoder bloccato**: se non si lascia chiudere entro circa 8 s (Mac molto carico), o se la memoria condivisa non si prepara, NBMODES si chiude ancora, con un messaggio. L'avvio lento invece ora si riprova, con attese di 30, 60 e 120 s.
  - **Decoder di MSHV a più thread** (`SetThrLevel`, oggi mai usato): `end_decN_`, `have_decN_` e `_f0N_` sono comuni a tutti i decoder. Da rendere di ognuno prima di accenderlo.
  - **Scheda audio USB sparita (cavo o stop)**: nel sorgente di Qt 5.15.18 la chiusura della ricezione sul Mac aspetta la scheda senza limite, e la riapertura ogni 5 s o al risveglio ci passava. Ora una scheda che non consegna più si chiude senza aspettarla; se era viva ma il Mac era in ritardo, si riapre alla ricezione dopo. La prova automatica copre la regola, non la scheda vera: sul Mac staccare il cavo USB con Monitor acceso, aspettare 10 s, riattaccarlo, poi chiudere NBMODES.
  - **Thread con ancora 512 KB di pila sul Mac**: quelli dell'SDR (`NbmSdrInput.cpp`, `NbmSdrIcomD3xx.cpp`) e la guardia della finestra (`NbmGuiWatch.cpp`). Nessun superamento visto, non misurato. Nei thread dell'SDR un'eccezione chiude ancora il programma.
  - **Lavori in sottofondo ancora scoperti**: decodifica veloce JT9 (`watcher3.result ()` in `mainwindow.cpp`) e `NbmUpdater.cpp`. Un'eccezione chiude ancora il programma; serve un ramo che salti la copia del risultato.
  - **Audio su Windows e Linux**: la scheda resta scelta dopo un errore e si ritrova per nome anche lì (voce 571, 22/12), e la voce 593 ha aggiunto la scheda che manca all'avvio e i numeri che cambiano mentre tutto funziona. Da provare con una scheda e una radio vere: (1) Monitor acceso, staccare il cavo USB dell'interfaccia, aspettare 10 s, riattaccarlo: l'audio deve tornare da solo e la TX dopo deve uscire dall'interfaccia; (2) radio con l'audio USB interno spenta, aprire NBMODES, accenderla: entro mezzo minuto la ricezione parte da sola e la TX esce dalla radio; (3) col Monitor acceso collegare una cuffia USB, aspettare 5 s e trasmettere: la TX deve uscire dalla radio e la ricezione tornare lì; (4) radio TCI con l'audio in una sola direzione: la scheda dell'altra e il suo canale devono restare dopo un riavvio. Restano: su Windows, se i numeri delle schede cambiano nei 5 s prima di una TX, quella TX può ancora uscire da un'altra scheda; uno standby che non ferma una TX che doveva partire da sola entro 1,5 s (`TxAgainTimer`), e al risveglio la riga «Audio in ricezione tornato» con la scheda ancora muta. Su tutti i sistemi, come in WSJT-X: con due schede dallo stesso nome (sul Mac due «USB Audio CODEC») si prende la prima.
  - **CAT dopo lo stop**: possibile corsa fra la riapertura della radio e le chiamate Hamlib ancora in corso. Serve il registro di chi vede l'errore della porta USB.
  - **jt9 sul Mac**: priorità del processo sotto carico (QoS) e thread FFTW con pila da 512 KB. Un crash lì chiude solo il decoder. Da guardare se il registro mostra «hard-hang candidate» o «overrun».
  - **Tabella dei piani di `four2a`** (al massimo 2100, poi il Fortran ferma il programma senza rapporto): il pool della decodifica MSK144 (`pickPool` in `mainwindow_nbmlayout.cpp`) ricrea il suo thread dopo 30 s senza lavoro, e ogni thread nuovo può preparare piani suoi. Non misurato; correzione possibile: `p->setExpiryTimeout (-1);`.
  - **FFTW alla chiusura**: i piani si distruggono e la «wisdom» si salva mentre una decodifica può essere ancora in corso (non visto succedere).
  - **Mac Intel senza AVX2** (2012-2013): con Clang l'unità superldpc AVX2 può lasciare istruzioni AVX2 nel codice comune. Non riguarda l'iMac14,1 (Haswell, con AVX2) del rapporto del 21/12, che combacia con IK0LYL ma è da confermare (voce 549). Da riprendere solo se si chiude su un Mac senza AVX2.
  - **Qt 5.15 compilata con l'SDK di macOS 15 e usata su 10.15**: la CI non ha un Mac con Catalina, non si può provare.
  - **Trovati cercando, fuori dai processi del Mac e non corretti qui** (valgono su ogni sistema): (a) `CALL3.TXT` e `CALL3-imparati.txt` si riscrivono anche se in quel momento non si riescono a leggere (`Call3Updater::done ()`, `NbmG7.cpp`), e si perdono le voci a mano o imparate; (b) le opzioni dei ping corti FSK441 sono comuni a tutti i motori MSHV, e un motore in un altro modo le azzera all'inizio del suo periodo (`MshvEngine::applyFskRx`); (c) il motore del display MS non riceve mai `setAllowMsk144 (true)`, quindi la metà MSHV del doppio passaggio MSK144 lì non lavora; (d) l'indice di CALL3 per l'MS a priori (`mainwindow_mspriori.cpp`) non si rilegge dopo una lettura fallita.

- **507**: prova di RNNoise (Xiph, C, licenza BSD) sulle decodifiche. IC8TEM: «segna la prova rnnoise come commit per 1.12». Solo misura, nessuna modifica al programma finché i numeri non danno ragione: RNNoise è addestrato sulla voce, lavora a 48 kHz (NBMODES a 12 kHz, servono due ricampionamenti) e un filtro non lineare può deformare i segnali sotto il rumore. Banco a parte (fuori dall'installatore): stessi WAV del banco del decoder (FT8, FT4, Q65 e quelli a -20/-24 dB), decodifiche contate con e senza RNNoise, più CPU e RAM sul PC lento. Se in qualche caso aiuta, proporre a IC8TEM una casella spenta di serie. DA FARE.

- **Zone oscure decise da IC8TEM il 18/12 sera** (3 giri di 4 domande, «per la 1.12 fammi 3 giri di 4 domande per zone oscure»):
  - **509** TX non chiesto (TCI, dopo la 508): avviso a schermo dopo 10 s «La radio è in TX ma NBMODES non trasmette» e stop mandato da NBMODES dopo **20 s** (IC8TEM: «opzione A con sblocco a 20sec»), scritto nel registro; un MOX breve a mano resta libero. FATTA (22/12, dalla 556), da provare nel giro della 1.13.
  - **510** radio in USB con DATA nelle Impostazioni: NBMODES rimette DATA come per gli altri modi sbagliati (voce 497: riga «MODO RADIO:», fumetto, al massimo 2 tentativi in 10 minuti).
  - **511** radio fuori da tutte le bande (es. 14,400 MHz) con MA o Caccia: si fermano TX, MA e Caccia dopo 10 s con un messaggio; passaggi veloci sul bordo esclusi; transverter, split e QO-100 esclusi come oggi (voce 499).
  - **512** FATTA il 22/12 per la 1.13 (sessione della voce 553, prova `test_nbm_log_guard`). QSO doppio dopo un riavvio: all'avvio si leggono solo le ultime righe del log ADIF per i QSO degli ultimi 10 minuti (voce 497).
  - **510** radio in USB con DATA nelle Impostazioni: NBMODES rimette DATA come per gli altri modi sbagliati (voce 497: riga «MODO RADIO:», fumetto, al massimo 2 tentativi in 10 minuti). FATTA il 22/12 (dalla 557), per il terzo giro di prova.
  - **511** radio fuori da tutte le bande (es. 14,400 MHz) con MA o Caccia: si fermano TX, MA e Caccia dopo 10 s con un messaggio; passaggi veloci sul bordo esclusi; transverter, split e QO-100 esclusi come oggi (voce 499). FATTA il 22/12 (dalla 557), per il terzo giro di prova.
  - **506** (FATTA il 22/12; riserva di serie `dxmaps.com:7300`) cluster che tace: attese crescenti 1, 2, 4, 8 e poi ogni 15 minuti, riga Rete «DM4X non risponde: sottolineature solo da PSK Reporter», da capo appena il server manda qualcosa; riga Rete **arancione** per un servizio secondario (DM4X) con la causa, rosso solo per cluster principale, PSK Reporter, UDP, TCI/rigctld, verde da sola alla ripresa; **riserva pronta di serie** (server scelto da IC8TEM, modificabile), usata solo quando il principale tace; dalla riserva si riprova il principale **ogni 15 minuti** (IC8TEM: «ogni 15min controllo»), mai durante la TX.
  - **437** profili interi (IT9RWB): stessa finestra, le decodifiche a video restano; chiude CAT e audio della radio di prima e apre i nuovi, mai in TX; anche all'avvio con --rig-name.
  - **422** profilo leggero: DM4X **non** segue il cambio di nominativo, resta il nominativo principale.
  - **398** log per profilo: «già lavorato» e QSO doppio solo sul log del profilo attivo.
  - **507** RNNoise entra (casella spenta di serie) solo se: ogni stazione decodificata senza esce anche con, qualcuna in più, nessuna falsa in più, meno del 10% di CPU in più su un PC a 2 core.

- **Dal registro di IW2DNI del 19/12** (pacchetto di supporto 07:16 UTC, 1.10.0 e 1.11.0, SunSDR via TCI; analisi per temi e verifica sul codice). IC8TEM: «Sì, segnale» (per la 1.12.0):
  - **514** (alta) FATTA il 22/12 per la 1.13 (sessione generale, `test_nbm_saved_files`). WAV salvati: «tieni 7 giorni» si scrive in `Common/NBM/WavKeepDays` (blocco dentro `beginGroup ("Common")` in `widgets/mainwindow_settings.cpp`) e si legge come `NBM/WavKeepDays`: sui PC nuovi i WAV non si cancellano mai. Leggere e scrivere al primo livello; correzione una volta sola degli ini esistenti (segno `NBM/WavKeepDaysFixed`, `contains()` e non «vale 0»).
  - **515** (alta) TCI con split «Rig»: al cambio di banda ExpertSDR spegne lo split da solo e NBMODES chiude la radio («Errore di controllo rig»), perche' `mysleep5` non aspetta la risposta quando `tci_timer5_` e' gia' attivo (TCITransceiver.cpp). Aspettare davvero fino a 500 ms (QEventLoop locale come in `do_ptt`), ripetere una volta `split_enable:rx,true`; in `do_stop` e all'avvio `split_enable` col numero del ricevitore; con Fake It/Nessuno spegnere subito lo split rimasto acceso. Dopo la caduta la radio resta in LSB e NBMODES non rimette DIGU (0 decodifiche sulla banda nuova): se il controllo del modo e' stato ceduto solo per la chiusura, alla riconnessione tornare a Managed e chiamare `prepare_radio_mode()` una volta. Legenda del registro «Modo della radio: stato» da correggere (Configuration.cpp ~10121). FATTA (22/12, dalla 556), da provare nel giro della 1.13.
  - **516** FATTA il 22/12 (ramo `claude/v558-q65-jt65-f24895`, `test_nbm_late_batch`), per la 1.13. (alta, PC vecchi) Decodium nella fase tardiva e' il motore piu' caro e a banda tranquilla trova quasi niente: funzione pura `decodiumDue (righePrincipale, indicePeriodo)` in `NbmLateBatch.hpp` (vero se il principale ha almeno 10 righe, oppure un periodo su 4), conto delle righe col controllo del periodo vecchio (`nbm::spie::countIsStale`), una riga di registro all'ora con i periodi saltati. Insieme: righe tardive con «<...>» uguali a righe gia' mostrate contate come gia' viste, non scartate; misura oraria dell'avvio dei due processi tardivi.
  - **518** (media) FATTA il 22/12 per la 1.13 (ramo `claude/v549-mac-ik0lyl`). Pacchetto di supporto: aggiungere i `crash-*.txt` degli ultimi 7 giorni (al massimo 5) e il `.dmp` piu' recente sotto i 4 MB; in system-info.txt «crash negli ultimi 7 giorni: N».
  - **517** (media) FATTA il 22/12 per la 1.13 (sessione della voce 553, prova `test_nbm_import_dupes`). Importazione QSO nel thread della finestra: decodifica ferma e TX saltata a meta' QSO. `importQsos` in `QtConcurrent::run` con `QFutureWatcher`, voce di menu spenta e testo nella barra di stato; con QSO in corso o TX abilitata chiedere prima.
  - **519** (media) FATTA il 22/12 con la voce 549 (correzione 1). Rotazione del registro verboso: se `remove`/`rename` falliscono il blocco resta scritto due volte negli archivi del giorno e il file attuale non si sostituisce (restVerboseLog). Annotare la dimensione degli archivi e riportarli indietro (`QFile::resize`), oppure scrivere in .tmp e unire dopo; orari UTC.
  - **520** FATTA il 22/12 (ramo `claude/v555-cambio-in-corsa-d19e81`, per la 1.13; dettagli in REQUISITI). (media) Stop per ripetizioni senza risposta: oggi e' scritto «motivo di arresto 2 (watchdog)» e parte un PTT a vuoto prima dello stop. Decidere prima del PTT con una funzione pura `wouldStop` in `NbmAutoSeqRepeat.hpp`; nel registro «watchdog (limite di ripetizioni)» con un flag in MainWindow (non toccare `TxStopReason`, usato nelle diagnostiche e in JTTY). Facoltativo: non contare le chiamate fatte mentre il DX manda un rapporto a un altro (il watchdog resta il tetto).
  - **521** (media) Messaggi TCI chiari: dopo 3 «Connessione TCI chiusa durante l'avvio» di fila «il server TCI su host:porta accetta e chiude subito: controlla la porta in ExpertSDR o se un altro programma la usa»; «SDR non acceso» con la frase di Start/Power; con l'audio dal TCI e il TCI giu' niente secondo riquadro «Nessun audio», solo «anche l'audio arriva dal TCI: torna da solo». Con la TX rimandata dopo un doppio clic tardivo, «TX tra N s» sul pulsante e niente effetto da un secondo doppio clic sulla stessa riga. FATTA (22/12, dalla 556), da provare nel giro della 1.13.
  - **520** (media) Stop per ripetizioni senza risposta: oggi e' scritto «motivo di arresto 2 (watchdog)» e parte un PTT a vuoto prima dello stop. Decidere prima del PTT con una funzione pura `wouldStop` in `NbmAutoSeqRepeat.hpp`; nel registro «watchdog (limite di ripetizioni)» con un flag in MainWindow (non toccare `TxStopReason`, usato nelle diagnostiche e in JTTY). Facoltativo: non contare le chiamate fatte mentre il DX manda un rapporto a un altro (il watchdog resta il tetto).
  - **521** (media) Messaggi TCI chiari: dopo 3 «Connessione TCI chiusa durante l'avvio» di fila «il server TCI su host:porta accetta e chiude subito: controlla la porta in ExpertSDR o se un altro programma la usa»; «SDR non acceso» con la frase di Start/Power; con l'audio dal TCI e il TCI giu' niente secondo riquadro «Nessun audio», solo «anche l'audio arriva dal TCI: torna da solo». Con la TX rimandata dopo un doppio clic tardivo, «TX tra N s» sul pulsante e niente effetto da un secondo doppio clic sulla stessa riga.
  - **522** (bassa) FATTA il 22/12 per la 1.13 (ramo `claude/v549-mac-ik0lyl`). Registro verboso piu' leggero e una misura: la riga TransceiverState `#:` solo quando cambia qualcosa oltre a potenza/ROS/ALC (29% delle righe di IW2DNI) con un riepilogo a fine TX; una sola riga tardiva a periodo se non c'e' niente di nuovo; AP-filtro solo trattenuta/confermata/dubbia; trace di PSKReporter riassunte. Misura «MEMORIA: +N MB in <fase>» sopra i 50 MB attorno ad acceptQSO e alla «via completa» di CALL3 (picco di +245 MB dopo il LOG QSO di AC9C alle 06:02:59). PSK Reporter: con il DNS giu' niente socket nuovo per ogni spot per 30-60 s e spot accodati non buttati.
  - **523** (sessione a parte, 19/12; assegnata a IW2DNI e IK0NHT) IC8TEM: «ci sono ancora vuoti, assegna sessione per risolverli». Schermata di IW2DNI 09:13 UTC, 1.11.0, vista normale, finestra circa 1346x975 su schermo 1920x1080 (foto in NBMODES-build/foto-segnalazioni/vuoti-iw2dni-19dic-0913.png): colonna destra (Stato, Code e liste, Opzioni ascolto) con circa 260 px vuoti in fondo, mentre Frequenza RX e' schiacciata a 3 righe.
  - **539** (URGENTE, 19/12, ramo `claude/v539-riga-stat-4d65c9`) IC8TEM: «per tutte le GUI sono scomparse le righe di segnalazione del numero di decodifiche ed il tempo di consegna delle decodifiche, ivi includendo il calcolo della media del DT». FATTA: il rapporto delle decodifiche nella testata di Attività di banda non si nasconde più (accanto al titolo o sotto, scelto col testo più lungo) e si rimisura a ogni periodo; ctest `test_wsjtx_stat_label_*` a 1024, 1366 e 1920 px. Difetto già nella 1.11.0 (voce 399). Restano le foto dopo mezzanotte e la prova in aria.
  - Consigli dati a IW2DNI senza codice: «Pausa se il DX lavora un altro» e ripetizioni a 4-5; un altro server cluster; «Invia 73 dopo RR73» riacceso (fatto).

- **544** FATTA il 20/12 (IC8TEM: «Sì, riaccendilo»; JTTY sperimentale come Q65/JT65, correzioni beta11/beta13 portate, decoder misurato e lasciato nel thread della finestra; dettagli in REQUISITI). STUDIO FATTO il 20/12 (ramo `claude/v544-jtty-a02f57`, solo documenti), IZ5MMT e I2SVA chiedono JTTY; IC8TEM: «studia dove prenderlo». Esito in `docs/STUDIO-JTTY-544.md`: JTTY è già intero in NBMODES (base WSJT-X 3.3.0-beta8, commit `ab7d2ff90`; TX, RX, decoder, macro, N1MM, 50 prove), solo nascosto dalla voce D6 (`mainwindow.cpp:1327`, `FrequencyList.cpp:699`, `mainwindow_settings.cpp:381`). Fonte unica: github.com/WSJTX/wsjtx (GPL-3.0-or-later). Proposta, DA DECIDERE da IC8TEM (cambia la decisione del 14/12): riaccenderlo come modo sperimentale (come Q65/JT65), portare le correzioni JTTY della beta11 e della beta13, misurare il decoder (gira nel thread della finestra) su un PC vecchio; 6-9 commit.
- **541** (19-20/12, ramo `claude/sleepy-meitner-b0830e`): difetti AP trovati dalla 540, tutti e 5 corretti: 1 (`m_lapmyc` acceso dalla TX FT8), 2 («Abilita AP» anche nel multithread, accesa di serie e una volta sola anche per chi aggiorna: IC8TEM «Scelta A» e «Sì, accendila»), 3 (falsi «a9» per `iaptype2` ereditato), 4 (`-f` alla fase tardiva), 5 («aN d» per il drift con AP). Restano:
  - **`m_mslastTX` / `ltxing`, NON corretto (20/12)**: `m_mslastTX` non si aggiorna mai, quindi `ltxing` del multithread non si è mai acceso. `ltxing` è la regola di JTDX che, con l'auto-sequenza attiva e una TX negli ultimi 26 s, alza la soglia di sync (1,8 → 1,9) per le decodifiche normali dei segnali lontani più di 3 Hz dalla frequenza QSO. Aggiornare `m_mslastTX` è una riga, ma non è una correzione sicura: toglierebbe decodifiche deboli mentre si fa un QSO, e IC8TEM non vuole erodere le decodifiche. Da decidere con una prova sul banco (contare le righe con e senza).
  - **Caso da studiare (riga falsa «EN35UARL <...> 73»)**: le decodifiche normali della sottopassata 2 del multithread (quelle che prima uscivano «a9» false) non passano dal controllo di coerenza (`ft8bvar.f90`, `iaptype.gt.0 .or. iaptype2.eq.99`). Sul banco una era falsa («EN35UARL <...> 73»): prima la tratteneva il filtro a priori per la «a9» sbagliata, ora esce come riga normale.
  - **Minori lasciati**: nello streaming di jt9 una riga «aN d» esce come «aN» (la «d» si perde, `DecodeEventLine.cpp`); le regex delle righe incerte dell'ascolto largo (`\sa[0-9]+$`) non riconoscono «a3 d».

## Voce 558 (22/12, DK5EW): verifica di Q65 e JT65 — corretti gli errori certi, restano questi punti

Le correzioni fatte sono in `docs/REQUISITI-IC8TEM.md` (voce 558). Restano, dal più utile a DK5EW (stime di lavoro, prove escluse):

- **Multi Answer nel Q65 Pile-up in EME** — FATTA il 23/12, voce 677 (era: media, circa 1 giorno), insieme alle voci 553 e 564 che toccano gli stessi file: (1) dopo ogni QSO chiuso dal 73 del DX resta in silenzio per 4 periodi (4 minuti in 60A), l'attesa serve solo con l'RRR ancora in aria (`holdAfterLogMs`); (2) i periodi senza nessuna decodifica non contano come prove e si continua a chiamare chi tace fino al watchdog; (3) nessun limite durante l'RRR, la coda non avanza; (4) con le due opzioni di registrazione spente non torna al CQ.
- **Comandi che mancano in due viste** — media, circa 1 giorno, **serve un bozzetto approvato da IC8TEM**. Vista JTDX: sottomodo, T/R, F Tol, Max Drift, Sh e Clear Avg si leggono ma non si cambiano. Vista compatta: mancano Max Drift, Sync, Sh e Clear Avg.
- **JT65 deep search con CALL3** — FATTA il 23/12, voce 676. `load_jt65_calls` legge solo i primi 10.000 nominativi: col CALL3.TXT di oggi (1,3 milioni, in ordine alfabetico) si ferma a circa 8J e le stazioni EME più note non entrano. Mettere in testa un blocco con i nominativi EME (fonte W7GJ, già scaricata) e caricarlo per primo. Senza DX Call il deep search oggi non serve quasi a niente.
- **Frequenza scritta a mano col Doppler acceso** — FATTA il 25/12, voce 790 (IC8TEM: «È lo sked»). Era: oggi il numero scritto è la frequenza RX già corretta (voce 156), quindi lo sked si sposta del Doppler. L'alternativa è che il numero scritto sia lo sked.
- **«F1TTN TM3OA JN23 OOO»** (20/12 17:44 UTC): decodificato da MSHV a -24 dB, da NBMODES solo «##». Il decoder JT65 è quello di WSJT-X: serve il WAV `261220_174400.wav` di DK5EW.

## ORDINE DI LAVORO dopo la 1.10.0, CONFERMATO da IC8TEM il 14/12 («Sì, confermo l'ordine»), da mercoledì 16/12

1. **405**: prima i difetti (Auto Seq in vista compatta, potenza che cala con l'ALC, log), poi il divisore JTDX e il resto.
2. **400**: menu unico ≡ in tutte le viste. Prima del codice servono la proposta della 410 approvata (gruppi e nomi) e l'albero della 408: «dalla sessione voce 410 deve quindi derivare la materia del riordino dei menu».
3. **402**: Fox/Hound e SuperFox/SuperHound in tutte le viste.
4. **399**: pulsante Bypass in tutte le viste.
5. **410**: riordino di profondità, NB2, ZAP e filtri (posto confermato da IC8TEM: «Sì, va bene»).
6. **406**: griglia della vista MSHV.
7. **407**: griglia nelle altre viste, una alla volta.
8. Le altre voci scelte per la versione (403, 404, 409, 401 e quelle che IC8TEM aggiunge), man mano che consegnano.
9. **412**: fumetti per ogni voce dei menu, quando i nomi sono definitivi (posto confermato da IC8TEM il 14/12: «Sì, va bene»).
10. **411**: ottimizzazione di RAM, CPU e GPU sul codice completo. Ultimo lavoro sul codice: dopo, solo revisione, prove e compilazione finale.

Toccano quasi tutte `widgets/mainwindow_nbmlayout.cpp`: una sessione alla volta. Ognuna parte dal commit che contiene già la precedente, dopo revisione, prove e unione in stage1100. Le voci 403 e 404 non sono in questa fila: toccano poco quel file e si incastrano dove capita, sempre una build alla volta.

## Dopo la 1.10.0: IK0CHU nella finestra Informazioni

Aggiunto ai ringraziamenti del README il 13/12; in `widgets/about.cpp` («Tester:») va messo nella prossima versione (il programma 1.10.0 era già compilato e provato). Messo il 15/12 con la voce 417 (anche nel manuale).

## Hamlib (14/12): niente DLL della 5 in NBMODES; proposta 4.7.3 compilata da noi, dopo il 16/12

Analisi delle due `libhamlib-5.dll` indicate da IC8TEM (32 bit da SourceForge e 64 bit di JTDX rc10): più vecchie della nostra 4.7.2 e non compatibili. Non rinominarle `libhamlib-4.dll`. La 5 richiede di ricompilare e rivedere lo split. Dettagli in `hamlib5-analisi.md`, note condivise delle sessioni. Da confermare con IC8TEM.
- IC8TEM (14/12) indica anche https://github.com/jtdx-project/jtdxhamlib, la Hamlib usata da JTDX: da studiare con la sessione Hamlib (differenze dalla 4.7.2 ufficiale, licenza, se conviene partire da lì).

## Rilettura delle ultime 48 ore (16/12 notte): cose che mancavano o erano scritte male

IC8TEM: «quando hai finito questa unione, devi rileggere tutto quello che ti ho scritto nelle ultime 48 ore sia in questa sessione, sia nelle altre». Rilettura fatta con tre lettori e un confronto contro questo file, REQUISITI e i rami delle sessioni (63 messaggi). Correzioni:
- **Approvazioni** già date (scritte solo sui rami): 409 «Sì, procedi dal 16» (14/12); 410 «Sì, va bene» (14/12) e bozzetto approvato (ramo a228a8d11); 427 «APPROVATO ALLA LETTERA IL BOZZETTO» (15/12); 428 «Approvato» (15/12 22:31 UTC, da chiarire con la sessione 428: bozzetto «Stazione», correzione TCIAudioTX o tutte e due).
- **415**: il registro di IC8FAX è arrivato il 15/12 («ANALISI PROBLEMI DA IC8FAX») e conferma la causa: in vista MSHV lo spazio necessario si azzera a ogni cambio di modo (`mainwindow_nbmlayout.cpp` ~10503) e la misura con i comandi a destra viene troppo bassa (~10612). Nota completa: `voci-415-416-tester.md` fra le note condivise.
- **416**: richiesta data il 15/12, non il 14/12.
- **407**: non è più «solo proposte»: IC8TEM ha già deciso «per tutte le GUI una formattazione tabellare di base» (15/12).
- **411**: IC8TEM vuole una sessione **nuova** per l'ottimizzazione di RAM, CPU e GPU, aperta quando tutte le sessioni figlie hanno consegnato le compilazioni, «occhio che non voglio erodere le decodifiche»; poi compilazione solo in locale.
- **399 contro 410**: sul ramo della 410 c'è scritto «Bypass non scavalca DXCC, quadrati, continenti…», ma IC8TEM il 15/12 ha detto «bypass supera tutte le filtrazioni a prescindere» e Bypass e Filtri non possono essere accesi insieme. Vale la frase del 15/12, più recente: da correggere sul ramo della 410.
- **Documento tecnico sulla decodifica** (14/12): «apri nuova sessione per discussione di un documento tecnico che spieghi come sia effettuata la decodifica nei vari modi (ft8 ft4 q65 msk144 fsk441 etc)»: sessione `doc-decodifica-modi` aperta, nessun commit ancora. Decisione: «JTTY COME FST4 E QRA64 NON MI INTERESSANO DA AGGIUNGERE AL PROGRAMMA, COSì COME JS8CALL».
- **439**: i rami del cloud toccano solo FT8, nessun file FT4.

## Voce 486 (18/12): indice binario di CALL3 accanto al .txt — DA FARE solo se un tester ha poca RAM

IC8TEM, 18/12, sulla domanda dello studio `docs/studio-486-sqlite.md`: «Solo se un tester ha poca RAM».
- Cosa: l'indice di CALL3 (16 byte a voce, 19 MB) salvato in `CALL3.idx` accanto a CALL3.TXT e letto mappato in memoria
  (`QFile::map`); si rifà da solo quando il .txt cambia (timbro di dimensione e ora, come `Call3Index::stampSize`).
- Guadagno misurato (banco `tools/bench486`, modo `mmap`): circa 19 MB in meno di memoria impegnata; in uso 10-19 MB in
  meno all'avvio, che risalgono un po' con le ricerche (pagine del file che Windows riprende se servono). CPU: quasi
  niente dopo la lettura veloce della 486 (0,4 s una volta all'avvio).
- Costo: 4-6 ore; a ogni salvataggio dei locatori (ora ogni ora) va riscritto anche il .idx (19 MB).
- Quando: solo se un tester con poca RAM lo chiede o se il registro mostra la RAM al limite con il CALL3 grande.

## Voce 489 (17/12, IC8TEM): casella «Non mostrare più» della schermata d'avvio — FATTA il 17/12, resta il menu Aiuto
IC8TEM: «c'è un problema con la schermata di avvio prima della gui principale: non funziona il tickbox di eliminazione dal prossimo avvio».
- Fatto (commit 3f861ba0d, unito in rel1100 con 86ba3c4d8): la schermata si nasconde quando una finestra modale la blocca (prima restava in primo piano, disabilitata, con la casella sorda); casella tradotta; «una volta a ogni versione» con `NbmSplashOffForVersion` in [MultiSettings] (il vecchio `Splash_v1.7=false` diventa 1.10.0). Prova `test_nbm_splash_checkbox`.
- **FATTA il 18/12 nella voce 491** (Aiuto › «Mostra di nuovo la schermata d'avvio»). Era: una voce nel menu Aiuto per riaccendere la schermata d'avvio (togliere `NbmSplashOffForVersion` dal gruppo comune con `MultiSettings::remove_common_value`), con il suo fumetto in `widgets/NbmMenuTipTexts.cpp` (voce 412) e il posto nel riordino dei menu (`widgets/mainwindow_nbmmenus.cpp`, `place (ui->menuHelp, …)`). Oggi, una volta spenta, la schermata torna solo alla versione nuova successiva. Lasciata fuori stanotte perché tocca il menu ad albero e i fumetti.
## Voce 461 (secondo giro, 17-18/12): tre cose da fare dopo, non urgenti — DA FARE
Dal controllo degli errori della 461 (report `docs/verifica-461-compilazione.md` § 6); la sessione generale il 18/12:
«vanno in COMMIT-MANCANTI, non stanotte».
1. **Aggiornamenti, una data per istanza e per configurazione.** `NBM/Update/LastCheckUtc` (voce 454 seguito) sta nel
   .ini della configurazione corrente: con due radio (`--rig-name`, un .ini ciascuna) o con più configurazioni di
   MultiSettings (al cambio le chiavi si spostano) i controlli all'avvio possono essere due o più al giorno. Come
   `Rejected`, `Failed` e `Pending`. Se si vuole un solo controllo per PC: data in un valore comune
   (`MultiSettings::set_common_value`, oggi l'Updater riceve solo un `QSettings*`) o in un file accanto alla cartella
   di stage degli aggiornamenti.
2. **FATTA il 18/12 nella voce 491 (chiavi NBM/PingDisplay2, copia del primo al primo avvio; S Limit comune). Secondo display MS con le chiavi del primo.** Il secondo display (secondo canale SDR) legge e scrive le stesse
   chiavi del primo (`NBM/MsSLimit`, livelli, tono e contrasto in `widgets/NbmPingDisplay.cpp`): spostando uno
   slider del secondo cambia quello salvato del primo al prossimo avvio. Da decidere se le vuole separate (prefisso
   per canale) o uguali di proposito.
3. **FATTA il 18/12 nella voce 491 (RigPower e RigPower_off nel gruppo Radio). Import JTDX senza potenza.** `RigPower` e `RigPower_off` del JTDX.ini non sono nella tabella di
   `widgets/NbmJtdxFullImport.hpp`: la potenza in TX e quella a TX spenta non arrivano. Vedere a cosa corrispondono in
   NBMODES (potenza memorizzata per banda?) prima di aggiungerle.

## Voce 483 (17/12, IU8MHG): spettro audio di base 0-3000 Hz, «Inizio» sempre in vista — FATTA il 17/12
IC8TEM: «iu8mhg gianni non riesce a scendere di frequenza audio sotto i 500hz. sarà questa anche una impostazione modificabile, ma dobbiamo avere di base la partenza di uno spettro audio che sia 0-3000hz. va citato nei ringraziamenti. ti metto anche il verboso».
- Causa (pacchetto di assistenza di Gianni, 1.10.0, 17/12 17:22 UTC): il 16/12 alle 19:40 Gianni ha importato 276 valori dal suo WSJT-X.ini, fra cui `WideGraph/StartFreq=500` e `HideControls=true`. La casella «Inizio» stava fra i comandi nascosti dello Spettro (Vista › Comandi dello spettro, spenti di serie), quindi non la trovava; con lo spettro da 500 Hz anche il decodificatore cerca solo da 500 Hz in su (`nfa` = inizio dello spettro). Nei profili HF/VHF lo spettro non c'è.
- Fatto (`widgets/widegraph.cpp`): la casella «Inizio» è nella testata dello Spettro accanto a Palette, Velocità, Guadagno e Zero, sempre in vista, da 0 Hz. Alla prima apertura in assoluto (Bins/Pixel mai salvati) i Bins/Pixel si scelgono per vedere almeno 0-3000 Hz (mai meno: il bordo destro della cascata è anche il limite alto della decodifica) con la larghezza vera della cascata, rifatti per 5 s se la vista la ridimensiona; risoluzione di FT8, non quella di un modo lento; finché la scelta non è avvenuta i Bins/Pixel non si salvano; se l'operatore li tocca prima vale la sua scelta (`WaterfallScale::binsPerPixelForSpanHz`; FT8: 1024 px → 4, 0-3000 Hz; 1535 px → 3, 0-3373 Hz); il registro verboso scrive «Spettro alla prima apertura: …». Poi valgono i valori salvati. Partenza di serie 0 Hz, come prima.
- Non cambia: chi ha già le impostazioni (come Gianni) tiene partenza e Bins/Pixel salvati: mette «Inizio» a 0 dalla testata. L'importazione porta ancora la partenza dello spettro del file (decisione della sessione generale: «importalo pure»), ma ora lo dice: l'import di un .ini (Impostazioni › Importa, quello usato da Gianni) lo scrive nella domanda prima di applicare, l'import completo da JTDX e quello da MSHV nella nota della riga «Spettro e cascata» («⚠ lo spettro e la decodifica partiranno da N Hz: si cambia con «Inizio» nella finestra Spettro»), e il registro verboso pure (`widgets/NbmImportSpectrumStart.hpp`).
- Prova `test_waterfall_scale` (binsPerPixelForAboutThreeKilohertz, importedSpectrumStartIsReported). Revisione avversaria: corretti l'arrotondamento (al più vicino accorciava spettro e decodifica sotto 3000 Hz, ora per eccesso), la scelta persa se lo Spettro non si apriva al primo avvio, la larghezza cambiata dalle viste compatta e MSHV, la risoluzione dei modi lenti; avviso dell'import solo se l'inizio cambia davvero. Ringraziamenti: Gianni, IU8MHG già in rel1100 (sessione generale).

## Voce 464 (17/12): display MS più piccolo del 33% — FATTA il 17/12
## Ringraziamenti (17/12): Luigi IZ8DSX, Giacobbe IC8FAX, via IQ6TC — FATTA il 17/12 (solo testi)
IC8TEM: «ringraziamenti anche a Luigi IZ8DSX», «IQ6TC NON DEVE ESSERE RINGRAZIATO PERCHE E' CALL DEL CLUB DI IU6PPX», «IC8FAX GIACOBBE DEVE ESSERE RINGRAZIATO».
- `widgets/about.cpp`, `README.md` (it/en), `manual/manuale-*.md` (21 lingue), `docs/COLLABORATORI.md`. Da fare dopo l'unione: rigenerare `manual_it.html`, `manual_en.html` e i PDF (in quelli c'è ancora IQ6TC).

IC8TEM (foto del display MS): «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la grandezza delle scritte».
- Finestra a parte da 820x570 (era 1240x880, di fatto 1707x919 per la riga dei comandi), minimo circa 560x450; stessi caratteri; riga in alto a capo, frase dei clic con «…» e fumetto, scala dei secondi diradata, margine sinistro 14 px, pannelli minimi 100 px, altezza minima che segue la larghezza (`widgets/NbmPingDisplay.cpp`, funzioni pure in `widgets/NbmPingSize.hpp`).
- Prove `test_nbm_ping_size`, `test_nbm_ping_display`; foto prima/dopo in `NBMODES-build\foto-464`.
- Seguito: la misura della finestra a parte si salva (`NBM/PingDisplayGeometry`, dopo uno spostamento o ridimensionamento dell'operatore, alla chiusura e all'uscita) e «Periodo precedente» e «Finestra principale» tornano a destra.

## Voce 459 (17/12, verifica 451 punto 2): doppio clic su uno spot con Abilita TX acceso — FATTA il 17/12
IC8TEM: «Cambia e spegni TX».
- `MainWindow::nbmSpotQsy` (`mainwindow.cpp`) con la regola pura `widgets/NbmSpotQsy.hpp`: TX armata → Abilita TX spento come Halt (anche per la Multi Answer) e QSY; messaggio in aria (stessa regola di `nominal_qsy_locked`: coda del PTT, PTT della radio, TX JTTY) → Abilita TX spento, lo spot aspetta la fine del periodo (timer 250 ms, al massimo 330 s); Tune → niente; uno spot nuovo prende il posto di quello in attesa. QSY rifiutato → niente nominativo, messaggi, nota RX o Abilita TX.
- Usata dal Telnet (`mainwindow_nbm409.cpp`), dall'ascolto largo e dalla tabella cluster (`mainwindow_nbmlayout.cpp`, con il via della sessione generale; patch in `NBMODES-build/memoria/v459-nbmlayout.patch`). Revisione avversaria: corretti la MA che riaccendeva la TX, il timer che non guardava il PTT della radio, il QSY rifiutato che cambiava lo stesso nominativo e accendeva la TX sulla banda vecchia, lo spot vecchio che vinceva su quello nuovo, il testo Fox/Hound.
- Da provare a vista (Rig=None, senza TX): doppio clic con Abilita TX acceso → spento e riga nella barra di stato.
## Voce 474 (17/12, dalla 458): la pulizia P2 dei WAV cancellava anche i file non di WSJT-X — FATTA il 17/12
- `nbmPruneSavedWav` (`mainwindow_nbmlayout.cpp`, via della sessione generale per l'include e il ciclo) usa `nbm::savedfiles::removableAutomatic`: nomi del programma (regola della 458) più gli spezzoni dei ping MSK144 `yyMMdd_hhmmss_ss.ss.wav`. Elenco con Writable/NoSymLinks, data prima del nome, conteggio dei lasciati nel registro. Prova `automaticPrune` in `test_nbm_saved_files`.

## Voce 458 (17/12, dalla 412): «Remove saved files after 30 days» cancellava ogni file vecchio della cartella Save — FATTA il 17/12

- Prima: `MainWindow::remove_old_files` cancellava all'avvio TUTTI i file più vecchi di 30 giorni nella cartella di salvataggio (documenti, WAV dell'operatore, qualunque cosa).
- Ora: solo *.wav e *.c2 col nome di WSJT-X che il programma stesso dà (`widgets/NbmSavedFiles.hpp`), riga nel registro verboso con quanti cancellati; prova `test_nbm_saved_files`.
- **Resta un rischio vero (file in fila, non toccato):** `nbmPruneSavedWav` in `mainwindow_nbmlayout.cpp` (P2, «WAV salvati conservati per N giorni») è **acceso di serie a 7 giorni** (`mainwindow_settings.cpp`, `WavOnByDefault`), gira 60 s dopo l'avvio e poi ogni 6 ore e cancella ancora ogni *.wav/*.c2 scrivibile più vecchio (Salva 1/2 del Display MS, WAV dell'operatore, JTTY, WAV di altri programmi nella stessa cartella). Rimedio: usare `nbm::savedfiles::removable` anche lì (voce a sé, quando il file è libero).
- Lasciati apposta (nome non WSJT-X): spezzoni dei ping MSK144 `<periodo>_<ss.s>s.wav`, Display MS, JTTY. Se IC8TEM vuole anche gli spezzoni dei ping, si aggiunge il loro formato.

## Voce 457 (17/12, verifica 451 punti 4 e 7): tetto ALC che scende e contatori del doppio ascolto — FATTA il 17/12

- ALC automatico (voce 405): tetto dei 6 dB contato da quanto ha abbassato la guardia, salvato in `NBM/AlcDrop/<chiave>` (banda con la memoria potenza TX per banda, «tutte» senza, «<banda>-Tune» per il Tune con la sua memoria), azzerato solo da un gesto dell'operatore su Vol TX o dalla taratura ALC; avviso del limite una volta per banda. Revisione avversaria: corretti il conto per banda con un solo Vol TX (si sommava 6 dB per banda), il Tune che consumava il margine della TX, la taratura che non lo ridava, la causa «ALC automatico». Prove nuove in `test_nbm_alc_guard` (riavvio, fine Tune, banda, avviso).
- Doppio ascolto (voce 450): soglia dell'80 % del periodo SDR corretta (`nbm::diversity::sdrPeriodComplete`, prima sbagliata di un fattore 1000); prova in `test_nbm_diversity`.
- Secondo commit, verifica 451 punti R3-8, R2-5, R1-8 (R4-4 già nel primo): `DisplayText::nbmAppendLineMark` cerca solo dal fondo e si ferma alla prima riga più vecchia di un minuto (`widgets/NbmLineTime.hpp`); `nbmDivRemoteSecond` rilegge il .ini al massimo ogni 2 s (`nbm::diversity::cacheStale`; `nbmDivOn` legge sempre, così accendere il doppio ascolto vale subito); `Audio/NbmSdrInput.cpp` avvisa del secondo canale una volta per frequenza. Prove in `test_nbm_diversity` (`lineTimeStop`, `settingsCache`).
- Da provare in aria: radio con ALC vero (IC-7300/IC-9700), drive alto, poi riavvio, Tune e cambio banda: Vol TX non deve scendere oltre 6 dB dal valore scelto.

## Voce 467 (17/12): autori dei filtri ZAP e NB2 nei ringraziamenti — FATTA il 17/12 (solo testi)

IC8TEM: «inserisci nei ringraziamenti chi ha prodotto il filtro zap e chi ha prodotto il filtro nb2».
- Ramo `claude/v467-autori-zap-nb2-6e13d0` da rel1100 (1db5d293f). Nessun codice funzionale: solo testi e commenti.
- Trovato (prove scritte): **NB2** = idea del noise blanker NB2 di WDSP, Warren Pratt NR0V (GPLv2+), con il «con e senza» di MSHV-IC8TEM (IC8TEM su MSHV di LZ2HV) e la riparazione LPC come in `hvmsknoise.h` (UHSDR, Michael Wild DL2FW); **ZAP** = idea dello ZAP del vecchio WSJT (Joe Taylor K1JT e WSJT Development Group). Il codice è scritto per NBMODES.
- Aggiunto in `widgets/about.cpp` (e `translations/wsjtx_it.ts`), `README.md` (tabella e Ringraziamenti/Thanks), `manual/manuale-it.md` e `manuale-en.md` (capitoli ZAP/NB2, Provenienza, tabella, Crediti), `docs/PROVENIENZA.md`, `docs/COLLABORATORI.md`; righe di provenienza in `lib/nbm_blank.f90`, `lib/nbm_mscleaner.*`, `lib/ft8_decode.f90`.
- Da fare dopo l'unione: rigenerare `manual_it.html`, `manual_en.html` e i PDF col flusso del manuale (`manual/build-manual.sh`, CI `nbmodes-manuale.yml`); qui sono stati toccati solo i sorgenti `.md`.
- Incerto, da chiedere a IC8TEM se vuole una prova in più: l'origine del «con e senza» (nessuna prova scritta che venga da WDSP; il commento dice solo «idea di MSHV-IC8TEM»).
## Voce 465 (17/12): import da JTDX, colori e notifiche — FATTA il 17/12
IC8TEM, con la foto della scheda Notifications e il suo JTDX.ini: «studia i colori di jtdx, le impostazioni, così migliori l'import delle impostazioni». Ramo `claude/v465-import-jtdx-colori-97be5e`; studio in `docs/studio-465-import-jtdx.md`.
- **Fatto**: due serie di colori (chiara e scura), colori anche come testo, «RR73/73», filtri nascondi liberi/contest/telemetria/mio continente, liste Wanted nell'elenco Ricercati, «togli dopo il log», avvisi sonori AlertOn*, riga di riepilogo nel registro. Non tocca `mainwindow_nbmlayout.cpp`.
- **Prova in test-mode** (copia di exe e DLL, `laytest-v465`, Rig=None, radio/CAT/PTT/audio tolti dall'import): letto solo la copia del JTDX.ini messa sotto `qttest\JTDX`; registro «638 chiavi nel file, 236 importate, 402 ignorate»; le righe della demo DXCC passano da #c06060 (NBMODES) a #c09994 (colorNewState di IC8TEM); serie scura importata a parte. Foto in `NBMODES-build\foto-465\`; profilo di prova rimesso com'era, copie del JTDX.ini tolte.
- **Revisione avversaria del seguito**: tenute le correzioni su entità solo WAE in «DXCC no» (scartate col perché), «Nascondi › elenco ignorati» non acceso se l'elenco aveva già nominativi (lo dice), ignore.list non scritto segnato nel registro, «TUNE» che non sostituisce la riga TX. Detto e lasciato: «Nascondi le TX interrotte» scatta solo se la riga TX è ancora l'ultima del pannello, come in JTDX; se fra le due TX arriva una decodifica (in FT8 capita spesso) la riga resta.
- **Locatore a 8 caratteri** (JN70CN83, visto in prova): ora si importa a 4, 6 e 8 caratteri (commit 495deb092).
- **Risposte di IC8TEM alle 4 domande** (17/12, dalla sessione generale), fatte nel seguito della voce:
  - «don't show it» → «Nascondi già lavorati»: «Sì, va bene così» (niente da cambiare).
  - paesi Wanted: «i nomi dei paesi ricercati vanno secondo i prefissi, compreso della lista wae (is0 it9)». Ogni prefisso di JTDX diventa il nome del suo paese dal cty.dat che usa il programma (`widgets/NbmCtyPrefix.hpp`): IS0 → «"Sardinia"», IT9 → «"Sicily"» (WAE), I → «"Italy"», JD1/O → «"Ogasawara"»; i Ricercati confrontavano già il nome DXCC e quello WAE (voce 116). Prova sul cty.dat vero con IS0, IT9 e I8, WAE spente e accese. Una voce «"Italy"» prende anche la Sicilia (è Italia per il DXCC), non la Sardegna (paese DXCC a sé).
  - filtri per nominativo e per paese di JTDX → «Nascondere, come JTDX»: i nominativi vanno nell'elenco ignorati (`ignore.list`, confronto esatto, anche /P) con «Filtri › Nascondi › elenco ignorati»; la «lista nera» a parole di NBMODES no, perché cerca pezzi di testo (K9TD nasconderebbe anche K9TDX). I paesi vanno in «Filtri › DXCC no» col prefisso principale del cty.dat, e accendono i Filtri come «nascondi il mio continente». Filtro spento in JTDX: non si copia (in NBMODES nasconderebbe subito) e lo si dice.
  - funzioni nuove scelte «Nascondi le mie TX» e «Prefisso e stato». Nel codice di JTDX, HideTxMessages è «Hide partially transmitted messages»: se il messaggio cambia entro 2 s dall'inizio della TX, la riga di prima si sostituisce. Lo studio la descriveva male, come «non scrive le proprie TX». Ora c'è: Decodifica › Righe da mostrare › «Nascondi le TX interrotte» (stessa frequenza, mai nel Fox né con le righe della Multi Answer a più slot). Le proprie TX si tolgono del tutto con Impostazioni › «Tx messages to Rx frequency window» (Tx2QSO), che si importava già. «Prefisso accanto al paese» (Vista › Aspetto, «IT9 Sicily»): JTDX scrive il prefisso **al posto** del nome, e quello NBMODES lo aveva già (Show principal prefix instead of country name); lo stato USA (stateName) è «Map Grid locator to U.S. State», già presente e ora importato. Poi IC8TEM: «USA e Canada» (stato USA e provincia canadese, come JTDX): la provincia canadese ora c'è, dal nominativo (`nbm::canadaProvince`), alle stesse condizioni dello stato USA; lo `state_data.bin` di JTDX ha solo gli stati USA. Voci di menu con objectName, fumetto in `NbmMenuTipTexts.cpp` e italiano (regola della 412). Non tocca `mainwindow_nbmlayout.cpp`: le due voci non stanno nella finestra Filtri (costruita lì).
  - le altre funzioni mancanti (solo CQ, filtro di parole, bande a orario…): IC8TEM «le altre no».

## Voce 460 (17/12): punti bassi della verifica 451 — FATTA in parte il 17/12

Dalla verifica 451 (IC8TEM: «fra 6 ore vorrei una nuova verifica su codice principale e su tutti i commit»; report in `NBMODES-build\memoria\verifica-451-17dic.md`), la sessione generale ha assegnato a questa voce i punti bassi e le piccolezze sicure, fuori dai file su cui lavorano altre sessioni. Ramo `v460-punti-bassi` da rel1100 3c0c49cfd.
- **Fatti** (un commit per gruppo, con prove; commit 452c6c8c1, b8d2d3f43, 9d19db54c, 68a3189f8, 06c10bb13):
  - SpyServer e KiwiSDR, contro i server rotti od ostili (R1-1, R1-2, R1-3, R1-4);
  - TCI: il testo d'errore all'avvio (R1-6);
  - DX cluster: la riga segreta non mandata e la password salvata solo a un invito vero (R5-11, R5-12);
  - b8 in aggiunta (spento di serie): la Russia asiatica a est, le righe a7 fuori dalla storia FT8SD, il tempo e il caricamento (R2-2, R2-4, R2-7, R2-8);
  - `tools/recupera-qso.mjs`: MODE/SUBMODE ADIF e le date rotte (R5-14).
- **Non toccati, perché cadono su file di altre sessioni** (da fare lì):
  - aggiornatore, sessione 454 (FATTI il 17/12 nel commit «Voce 454 seguito (verifica 451)» e, per R5-17, nel commit del workflow: dettagli alla voce 454):
    - ~~R5-7~~ FATTO: un errore passeggero di I/O o di memoria scarta la release per sempre; va scartata in modo permanente solo per un digest sbagliato su un corpo completo;
    - ~~R5-8~~ FATTO (rinuncia dopo 4 minuti, niente copiato): lo script copia anche col processo vecchio vivo;
    - ~~R5-16~~ FATTO (riaccendere ripropone la domanda; il timer si ferma con gli aggiornamenti spenti): il timer da 10 s resta acceso con gli aggiornamenti spenti; costo nullo, scelta voluta;
    - ~~R5-17~~ FATTO: `nbmodes-carica-release.yml` prende solo gli artefatti `nbmodes-ic8tem-*`, quindi il `.nbmpkg2` x64 non arriva; va accettato e la pubblicazione va fermata se manca uno dei due pacchetti. È già nel «Resta» della voce 454.
  - doppio ascolto e ALC, voce 457 alla sessione 455:
    - R3-8: segni `DivMarks`, spenti di serie. `displaytext.cpp` cerca fino a 600 blocchi per segno; cercare solo dal fondo e mai nella finestra RX;
    - R2-5: impostazioni rilette per ogni riga della radio (`nbmDivRemoteSecond`); serve una cache;
    - R1-8: una riga LOG_WARN a ogni QSY col secondo canale del KiwiSDR (`NbmSdrInput.cpp:346-365`);
    - R4-4: avviso ALC a ogni TX (`warnedLimit_` azzerato da `endTx`); una volta per banda o base, insieme alla R4-1.
  - ~~`mainwindow_nbmlayout.cpp`~~ FATTO il 17/12 sul ramo v460-punti-bassi sopra rel1100 7ec47d987:
    - ~~R3-6~~ la frequenza CQ è attiva solo con «Tx CQ» acceso e usabile;
    - ~~R3-7~~ il timer da 500 ms non lavora a finestra ridotta a icona;
    - ~~R3-3~~ `stat` controllato prima di `sizeHint` (dopo la 402 il titolo si accorcia lo stesso).
  - ramo 441, all'unione (sessione 419, dettagli già mandati): R6-2 (jolly come regex), R6-3 (paesi ricalcolati a ogni nbmLoadFilter), R6-4, R6-5, R6-8 (manuale).
- **Decisi da IC8TEM e FATTI il 17/12** (commit ee75d231f, 37abcb31b, uniti in rel1100 22e56a74c):
  - R3-9, «Filtrare davvero»: nella vista SWL «Solo CQ/73» filtra come nelle altre viste (il Bypass filtrava già);
  - R3-2, «Sì, spegni il Fox»: uscendo dall'FT8 si spengono Fox, Hound, SuperFox e SuperHound, coda del Fox svuotata, messaggio nella barra;
  - R5-6, «No, solo a inizio sked»: il rotore resta com'è (voce 403);
  - trovato nella revisione di R3-9, stessa scelta «Filtrare davvero»: le righe AP confermate dal filtro a priori (`mainwindow_apfilter.cpp`, `nbmApShowReleased`) passavano sempre, anche con «Solo CQ/73» acceso. Ora passano da «Solo CQ/73» come le righe normali. Prova `test_nbm_listen` (ap_released_line_follows_cq_only).
- **Lasciati di proposito:**
  - R1-7: avviso rosso falso del KiwiSDR per qualche secondo all'avvio, solo con il centro salvato sopra 32 MHz. La correzione sicura (avvisare solo se resta fuori gamma dopo la prima sintonia) chiede un timer in più: NIT.
  - R5-13: la tabella dei Dati aerei si rilegge anche a finestra nascosta; pochi ms ogni 30 s.
  - R2-6: la fase di rc9 in singola precisione non si vede.
  - R2-9: la rilettura dei .cfg è lo schema di sempre.
  - Plausibili, da decidere se mai serviranno: R4-3, R5-5, R5-10.
## Voce 463 (17/12, IC8TEM): cascata stretta fino a 3000 Hz — FATTA il 17/12
IC8TEM: «apri una sessione per restringere la finestra del display a cascata. al momento non si restringe a meno di 5000 Hz, lo voglio che si restringa anche a 3000 Hz».
- Causa: nella 1.10.0 (df6a29) testata dello Spettro in una riga e comandi in una griglia fissa: minimo circa 1400-1470 px (4100-4300 Hz a 4 Bins/Pixel). Già sbloccata dalla voce 426 in rel1100 (minimo circa 243 px; 0-3000 Hz = 1024 px in FT8 a 4 Bins/Pixel); arriva a IC8TEM con la prossima versione.
- Fatto (ramo `v463-cascata-3000` da rel1100 3c0c49cfd): con la cascata stretta l'ultima scritta dell'asse, le etichette RX/TX e la didascalia FTOL restano dentro il bordo; Bins/Pixel di serie uguale nella casella e nella cascata (4). Prova `test_waterfall_scale`; foto in `NBMODES-build\foto-463`.
- Resta: prova a vista di IC8TEM con la sua configurazione (vista JTDX, 4 Bins/Pixel) quando la versione nuova la contiene.

## Voce 455 (16/12, IZ1DNQ): trasmette nella sotto-banda CW e non sulla frequenza di ricezione — FATTA il 16/12

IC8TEM: «commit iz1dnq: il programma va in trasmissione su sub-banda cw e non in su vfo giusto della ricezione. a prescindere da possibili errori, inserisci nei ringraziamenti anche fabrizio iz1dnq».
- Registro di IZ1DNQ (1.10.0, HRD 6.10, «Fake It», PTT via CAT, Data/Pkt): 19:01:30 UTC TX «MI0PLC IZ1DNQ JN35» a 1971 Hz con dial TX 14,020000 e RX 14,074000; tutte le 28 TX della sera escono su 14,020, anche ascoltando sui 30 m (19:12-21:50).
- Causa (difetto del programma, non della stazione): HRD legge il VFO B (14,020) e col Fake It la lettura diventava la TX in cache; il programma non la rimandava perché per lui la TX era già 14,074.
- Fatto (ramo `claude/v455-tx-vfo-iz1dnq-571331` da rel1100 b2144ea62): VFO B ignorato col Fake It, controllo della dial TX (±3 kHz attorno alla RX o allo spostamento dell'audio TX) prima di ogni TX: TX rimandata e, se non si corregge subito, TX non avviata con registro e barra di stato; prove `test_nbm_tx_window`, `test_emulate_split_transceiver`, `test_rig_frequency_change_policy`. IZ1DNQ nei ringraziamenti.
- Da provare da IZ1DNQ con la versione nuova: stesso HRD e «Fake It», VFO B lasciato su 14,020: la TX deve uscire vicino a 14,074. Subito, con la 1.10.0: mettere il VFO B uguale al VFO A (A=B) prima di avviare, o Split operation «Radio» (Rig).

## Voce 456 (16/12, IK0NHT): vista JTDX sugli schermi da 15" — STUDIO il 16/12, da scegliere il bozzetto

- IC8TEM: «commit ik0nht pierluigi». Studio `docs/studio-456-jtdx-15pollici.md`, bozzetti `docs/bozzetti/voce-456-jtdx-15.md`.
- **466 (17/12, A come seconda scelta nel menu Vista)**: FATTA nel ramo `claude/v456-jtdx-15pollici-e28c0a`: Vista › Disposizione finestra › «Vista JTDX a due colonne» (`nbmActViewJtdx2`, chiave `NBM/Jtdx/Style` = two), forma `nbm::jtdxfit::planTwo`, fascia dei comandi `mk.jtdxStrip` sotto il divisore; fumetto nella tabella della 412 e due stringhe in `wsjtx_it.ts`; provata a vista a 1280x720, 1366x697, 1536x864, 1803x925, con Multi Answer, Echo, ritorno alla vista a tre colonne, uscita e rientro. Foto in `docs/bozzetti/voce-456/prototipo-A-*.png`.
- Fatto: foto delle misure di oggi, `widgets/NbmJtdxFit.hpp` + `test_nbm_jtdx_fit`.
- SCELTO da IC8TEM il 17/12: **B (tre colonne)** e poi, su richiesta, **anche la A (due colonne come JTDX) come scelta nel menu: voce 466** (assegnata dalla sessione generale il 17/12, in un commit separato dopo la B; ordine: B con la correzione di Echo, poi la 466) (Vista › Disposizione finestra, due voci per la vista JTDX; B di serie; salvata nel .ini; se non ci sta, torna alla disposizione di oggi; ogni voce nuova con objectName e riga in NbmMenuTipTexts.cpp, voce 412). DA FARE: applicare `v456-nbmlayout.patch` (B, note fra sessioni, si applica su rel1100 3c0c49cfd) quando `mainwindow_nbmlayout.cpp` è libero, poi la A; prova sul 15" di IK0NHT.
- Da chiedere a IK0NHT: foto o registro di quando «dice che non ci entra» (il programma non ha quella scritta).
- FATTO il 17/12 (commit 4d4add4a1): la finestra principale parte ingrandita solo al primo avvio, senza geometria nel .ini (`NbmFirstStartWindow.hpp`, `NBM_NO_FIRSTMAX=1` per le prove); prova a video in coda per la build.
- Difetti già presenti nella vista JTDX, visti il 17/12: **Echo senza colonna comandi — corretto nella patch** (una riga in `nbmSetMainArrangement`: la colonna destra resta nella vista JTDX; provato a vista a 1366x697, comandi visibili con Frequenza RX nascosta); **con Multi Answer a 1366x697 Tx6 tagliato dalla scheda Multi Answer (155 px) → VOCE 475** (IC8TEM: «Scheda MA più piccola»: stringere righe, margini e spazi finché Tx1-Tx6 sono interi a 1366x697, scritte uguali, niente cambia sopra i 1366 px). Fatto il 17/12: `widgets/NbmMaCardFit.hpp` + `test_nbm_ma_card_fit` (margini 8/4, spazio 2, elenco 40 px, solo vista JTDX e finestra ≤ 1366) committati; il gancio nel layout è `v456-475-nbmlayout.patch` (note fra sessioni, si applica dopo `v456-nbmlayout.patch`), provato a vista: a 1366x697 Tx1-Tx6 e tutte le righe in alto intere, a 1280x720 intere, a 1536x864 uguale a prima. Ordine nel turno del layout: B con Echo, poi 475, poi 466.

## Voce 454 (16/12, IZ7AUH): token e aggiornamenti automatici da GitHub — STUDIO il 16/12, una correzione

IC8TEM: «commit iz7auh: dobbiamo fissare i token per aggiornamenti automatici, come procedere in autonomia tramite github?».
- Studio in `docs/studio-454-aggiornamenti.md` (ramo `claude/v454-aggiornamenti-github-996766` da rel1100 907c631ee). Nessun token per gli utenti: l'aggiornatore (`widgets/NbmUpdater.cpp`, dal 30/11) legge l'API pubblica delle release, scarica il `.nbmpkg` e lo verifica con lo SHA-256 che GitHub calcola sull'allegato; le release le pubblica GitHub Actions col `GITHUB_TOKEN`.
- Corretto: la 32 bit prendeva il pacchetto a 64 bit; ora conta l'architettura nel nome (`packageMatchesArch`, prova `test_nbm_version_compare` 66/66).
- Da fare dopo le risposte di IC8TEM (strada A consigliata), con `mainwindow_nbmlayout.cpp` libero dopo la 402: canale solo «stabile», via il campo token (e il token dal portachiavi), controllo all'avvio e ogni 24 ore con ETag, eventuale conferma dell'operatore al posto del riavvio da solo; nel workflow a 32 bit il pacchetto `…-windows-x86-update.nbmpkg`.
- Domande per IC8TEM: da solo o con conferma; strada A o anche B (`latest.json`); come proteggere le 1.9.0/1.10.0 a 32 bit già installate.
- **Risposte (16/12) e FATTO**: «Con conferma», «Nome nuovo del pacchetto» (`.nbmpkg2`), «Strada A»; il token «non serve». Domanda «Installo ora?», canale solo stabile, token cancellato al primo avvio, 24 ore con ETag, pacchetti scartati non riscaricati, `Uninstall.exe` protetto; workflow in commit a parte (pacchetto x86, `.nbmpkg2`, impronte prima della pubblicazione).
- **Seguito del 17/12 (verifica 451: R5-1, R5-2, R5-7, R5-8, R5-16, R5-17)**: lo script non copia più col processo vecchio vivo (R5-8); timer della domanda fermo con gli aggiornamenti spenti (R5-16); `carica-release` prende il `.nbmpkg2` x64 (artefatto `wsjtx-<v>-windows-x86_64-update`) e non pubblica senza tutti e due i pacchetti (R5-17). una sola copia in `%TEMP%` con il segno `<versione>.ready` (niente lavoro ripetuto all'avvio), pulizia delle cartelle per PID e delle versioni vecchie, lucchetto fra istanze; scaricamento a pezzi su file con ripresa (`Range`), SHA-256 e scompattazione a pezzi, tutto in pausa durante la TX, in un thread suo a priorità minima; errori di disco e memoria non scartano più la release. Prova di funzionamento con server locale in `scratchpad`, non nel repository.
- **Resta**: ~~la patch della finestra (`v454-nbmlayout.patch` nella cartella delle note) dopo la 402 e la 452~~ FATTA il 17/12 sopra la rel1100 cc3147c9c (finestra senza token e senza scelta delle versioni; nella build di sviluppo il testo dice che guarda le release -dev); le pagine `manual_*.html` vanno rigenerate col flusso del manuale; alla prossima release il pacchetto va chiamato `…-windows-x64-update.nbmpkg2` e `…-windows-x86-update.nbmpkg2` anche se si compila sul PC (FILE_RAMO), e le note devono dire che chi ha la 1.9.0 o la 1.10.0 reinstalla a mano una volta (frammento in `.github/note-release/frammenti/voce-454-aggiornamenti.md`); prova vera con la prima release. ~~Ancora aperto: se una copia di robocopy fallisce a metà non c'è copia di riserva~~ FATTO il 17/12 (sessione generale): copia di riserva dei soli file sostituiti in `<installazione>\.nbm-old`, rimessa se robocopy esce con 8 o più, spazio controllato prima (se manca non si aggiorna e lo dice). Limite: un file originale vuoto (0 byte) non si rimette; i file nuovi già copiati restano.

## Voce 453 (16/12, IK3BNO): la pillola «23 cm» non chiama la banda 1296 — FATTA il 16/12

IC8TEM: «COMMIT IK3BNO - NON CHIAMA LA BANDA 1296». Foto di IK3BNO: 1.10.0, IC-9700, FT8 su 432,174, clic su «23 cm» senza effetto.
- Fatto (ramo `claude/v453-banda-1296-4839f2` da rel1100 ca8169203): righe «BANDA:» nel registro a ogni clic su una pillola; controllo a 5 s e 20 s con messaggio nella barra di stato se la radio resta sulla banda di prima (consiglio MAIN/SUB per IC-9700/9100/910); frequenza per modo con `nbm::bandpill::choose` (23 cm: FT8 1296,174, FT4 1296,170 anche per elenchi salvati); FT4 1296,170 nell'elenco di serie. Prova `test_nbm_band_pill`.
- Causa probabile, non provata (nessun registro di IK3BNO con l'IC-9700: quello del 16/12 è col K4): nel programma la richiesta parte (1296,174 nell'elenco, gamme Hamlib dell'IC-9700 con i 23 cm, 1.10.0 e rel1100 uguali); la radio resta su 70 cm (banda 23 cm sul ricevitore SUB?) e la finestra la seguiva in silenzio.
- Da provare da IK3BNO: FT8 su 70 cm, clic su «23 cm»; se non va, leggere la barra di stato e mandare il registro verboso (righe «BANDA:» e «CAT»); provare anche con la banda 23 cm tolta dal SUB (tasto MAIN/SUB).

## Voce 450 (16/12, IV3DXW): combinare più ricevitori — STUDIO il 16/12, niente codice

IV3DXW: «Approfondirò principalmente cosa è possibile fare per combinare più ricevitori, questo mi sembra davvero molto innovativo. Tempo fa avevo provato i lavori di Iztok, S52D che trovi in rete, qualcosa ha funzionato, poi non ho seguito più». IC8TEM (16/12): «ricerca».
- Studio in `docs/studio-450-piu-ricevitori.md` (ramo `claude/v450-piu-ricevitori-dbc4c3`): cosa c'è già (doppio ascolto SDR + radio con unione S+R e contatore «S+R n · solo S m», una sola sorgente SDR per istanza, nessuna unione fra istanze, nessuna somma prima del decoder), fonti in rete (patch «FT8 diversity» di S52D del 2019, wsprpool, wsprdaemon, JTSkimmer) e quattro strade: (1) misurare e migliorare il doppio ascolto con l'SDR su un'altra antenna, (2) KiwiSDR come orecchie lontane, (3) unione di due istanze `--rig-name` via UDP, (4) somma dei due ricevitori prima del decoder.
- Consigliata la strada 1, a partire da una misura senza codice con IV3DXW (prima stessa antenna su radio e SDR, poi antenne diverse a blocchi alterni). Nessun codice finché IC8TEM non sceglie.
- Trovato con la verifica avversaria (già nel programma, da decidere): le righe «solo S» del secondo canale passano da `updateRespondTarget` (`widgets/mainwindow.cpp`) e con W&P o la risposta automatica possono scegliere un DX e accendere la TX; con un KiwiSDR lontano sarebbero stazioni forse non udibili da casa.
- IV3DXW nei ringraziamenti: Informazioni, README it/en, manuale it/en, `docs/COLLABORATORI.md`.
## Voce 449 (16/12, IW1ACL): tendina delle schede audio trasparente e vuota su Linux Mint — FATTA il 16/12
IW1ACL (Paolo): «quando abilito la visualizzazione di tutte le schede audio LINUX: forse appare una finestra trasparente ma vuota; tuttavia le schede si possono vedere una ad una tramite le frecce su giù». IC8TEM: correggere e ringraziare.
- Fatto (ramo `claude/v449-audio-linux-73eec7` da rel1100 d641a947f): tendine audio con elenco classico (12 voci e barra di scorrimento anche con Fusion/GTK), larghe quanto la tendina, nomi accorciati in mezzo con il nome intero nel fumetto; riga «Schede audio (voce 449)» nel registro al clic sulla casella; filtro CARD= prima di aprire i dispositivi. `widgets/NbmAudioDeviceCombo.hpp`, `test_nbm_audio_device_combo`. IW1ACL nei ringraziamenti.
- Causa probabile, non provata (sul PC non c'è Linux): popup «a menu» degli stili di Linux che con decine di nomi ALSA prende tutto lo schermo.
- Da provare da IW1ACL sul suo Linux Mint, con il pacchetto nuovo: togliere la spunta, aprire le due tendine; se resta trasparente mandare il registro verboso e dire quale pacchetto usa (.deb o AppImage) e il tema del desktop.
- Revisione avversaria: tolto il ricaricamento degli elenchi al clic sulla casella (cambiava in silenzio la scheda scelta, anche con Annulla); su Linux le due tendine audio hanno ora righe più basse delle altre (disegno delle voci «a lista»).
- **Strada 1 FATTA il 16/12** (IC8TEM: «Strada 1 subito», «Solo per KiwiSDR/remoti»): contatori S+R / solo S / solo R per periodo, banda e 15 minuti (riquadro Stato e registro), segni [S+R]/[R] e WAV dell'SDR a scelta, freno delle risposte automatiche per le righe «solo S» dei ricevitori lontani. File nuovi `widgets/NbmDiversity.hpp`, `widgets/mainwindow_v450.cpp`, prova `test_nbm_diversity`; in `widgets/mainwindow_nbmlayout.cpp` solo 8 righe di aggancio (via della generale prima del commit). Da provare: IV3DXW con un SDR vero su una seconda antenna (istruzioni nello studio, sezione 5); un KiwiSDR come secondo canale con W&P acceso (la riga «risposta automatica bloccata» nel registro).
- **UDP FATTO il 16/12** (IC8TEM: «Segnale remoto nell'UDP»): Reply, Free Text e DX call di Configure di altri programmi verso le righe «solo S» di un ricevitore remoto fermati, con riga nel registro e nella barra di stato; formato UDP invariato (nessun campo compatibile). Scelte confermate nel manuale (SpyServer sempre remoto, SDRangel come rtl_tcp, rete di casa locale). Da provare: GridTracker o JTAlert che rispondono a una riga «solo S» di un KiwiSDR.

## Voce 448 (16/12, IU1MJS): senza CAT si riparte dall'ultima QRG usata — FATTA il 16/12

IC8TEM: «se non viene individuata la radio come CAT, quindi sia al primo avvio, sia per il futuro, ricorda sempre l'ultima qrg usata quando ti chiudi. poi va nei ringraziamenti». Proposta di Maurizio, IU1MJS.
- Fatto (ramo `claude/v448-qrg-senza-cat-735695` da rel1100 6be4c607a): alla chiusura `NBM/QrgNoCat/Freq|Mode|Band`; con la radio «None» al primo collegamento si riparte da lì (prima andava a 144,174: radio finta a 145 MHz + cambio di modo rinviato); primo avvio dopo l'aggiornamento da `Common/DialFreq`; con il CAT nulla cambia. Regola in `widgets/NbmQrgNoCat.hpp` (`test_nbm_qrg_no_cat`), collegamento in `widgets/mainwindow_v448.cpp`. IU1MJS nei ringraziamenti.
- Da provare: con una radio in CAT (deve restare tutto come prima) e da IU1MJS con la sua configurazione senza CAT.
- Provato in modalità di prova (radio None): 14,080 dal vecchio DialFreq, 7,076 dalla chiave nuova, modo cambiato → 14,074, CAT su COM inesistente → resta la salvata. `test_nbm_qrg_no_cat` 18/18.
- Non toccato: con OK nelle Impostazioni e la radio «None» la radio finta si riapre a 145 MHz e il programma la segue come prima; la ripresa della 448 vale solo al primo collegamento dopo l'avvio. Da guardare se IU1MJS lo segnala.

## Voce 447 (16/12): giro di ottimizzazione CPU, GPU e RAM dopo le voci del 15-16/12

IC8TEM (notte 15-16/12): «quando tutte le sessioni figlie hanno consegnato compilazioni, apri una nuova sessione per l'ottimizzazione delle risorse cpu-gpu-ram. occhio che non voglio erodere le decodifiche». Sessione «Studio: altre ottimizzazioni di CPU e RAM».
- Fase 1 (dal 16/12 12:30): misura di partenza su 2 core, proposte file per file col guadagno misurato, codice solo nei file liberi. Comprende il punto 4 della 381 (cascata del secondo canale SDR).
- Fase 2: dopo l'unione delle voci del layout e della 439, misura di tutta la versione unita.
- Regola: nessuna decodifica vera persa sugli insiemi C, DN, N e r15 del banco, contro la 1.10.0.

## Voce 446 (16/12): volume di ricezione FT8 che cala piano piano, difetto da indagare

IC8TEM: «si nota che in ft8 c'è un progressivo abbassamento del volume di ricezione, che non trova giustificazione in un cambio delle impostazioni audio del sistema operativo: vuoi leggere nel codice se intervenga qualche comando? magari è la compensazione agc? oppure il tentativo di controllo del alc delle radio?».
- Prima lettura del codice e del registro verboso (copia): chi tocca il guadagno RX (cursore e attenuazione, AGC/normalizzazione, comandi CAT di livello AF/RF, controllo ALC della 405 «Vol TX abbassato dall'ALC», profili, Windows/mixer). Poi causa con righe del registro, proposta e correzione.
- FATTA il 16/12 nel ramo `v446-volume-rx` (vedi REQUISITI): rotella sui volumi solo dopo un clic, ogni cambio di volume nel registro con la causa, media AUDIO ogni 5 minuti. Resta da vedere in aria se il calo del 15/12 su 40 m (radio/banda) si ripete: le righe «AUDIO media» diranno da quando.

## Voce 445 (16/12): un comando, lo stesso funzionamento in tutte le viste; Hound/SuperHound nella vista JTDX; SuperFox nella Multi Answer

IC8TEM: «non risultano attivabili le funzioni hound e super hound: molti utenti adoperano la vista jtdx: bene non c'è superhound attivabile. nel multi answer possiamo inserire anche la funzione superfox, oppure dedicare porzioni di codice delle varie viste. più in generale serve armonizzazione dei comandi tra le varie gui. vero è che le GUI accessorie (vista compatta, vista mshv, vista jtdx) sono riproposizioni delle gui reali e funzionanti dei vari programmi, ma serve armonizzazione in modo che un comando qualsiasi che io uso sia effettivamente lo stesso per tutte le gui e che abbia lo stesso funzionamento in tutte le gui».
- Allarga la voce 435 (stesse opzioni in tutte le viste) e la segue: stessa sessione.
- Difetto della 402: Hound e SuperHound non si attivano nella vista JTDX (verificare anche compatta e MSHV).
- SuperFox nella Multi Answer: da studiare (oggi la MA è per la sequenza normale; SuperFox ha la sua forma d'onda e la chiave OTP).
- Regola: ogni comando presente in più viste è un solo comando (stessa azione o stessa casella vera, come la copia del Bypass nella 405), mai una seconda logica. Primo passo: inventario comando per comando e vista per vista (cosa fa davvero in ognuna), poi bozzetti, poi codice dopo la fila 399-405-410-406-407-412 su `mainwindow_nbmlayout.cpp`.

## Voce 444 (16/12): caselle di filtro a testo senza limite di lunghezza

IC8TEM alla sessione 419: «se serve inserire delle caselle di filtro con dei testi (tipo quella per alcuni call), non deve essere limitata a 32000 caratteri (come jtdx), ma avere lunghezza illimitata». Tutte le caselle di testo dei filtri (elenchi di nominativi, locatori, paesi) senza il limite di 32767 caratteri di `QLineEdit`: campo a più righe o elenco, salvataggio senza troncare. La fa la sessione 419.

## Voce 443 (16/12): le tre idee di PA1HD (QO-100)

Dall'analisi di WSJT-X 3.2.2-PA1HD (sessione «Analisi codice WSJT-X 3.2.2-PA1HD», nota `analisi-pa1hd-qo100.md`). IC8TEM: «Tutte e tre», poi «codifica». La fa quella sessione, partendo da rel1100 788b528d2.
- FREQ_RX nel log calcolata con l'audio RX (non con quello TX), anche in crossband.
- Frequenza TX visibile nella finestra Log QSO.
- Etichette RX/TX in Hz nel waterfall.
File: `NbmCrossband.hpp`, `widgets/mainwindow_qso.cpp`, `widgets/mainwindow_crossband.cpp`, `widgets/logqso.{cpp,ui}`, `widgets/plotter.cpp`, test `test_nbm_crossband`.
- **FATTA il 16/12** (ramo `claude/v443-pa1hd-idee`): FREQ_RX con l'audio RX (con gli slot simultanei della Multi Answer resta l'audio TX: il cursore RX non è sulla stazione registrata); campo «Frequenza TX» in sola lettura nella finestra Log QSO; le etichette «RX nnnn» / «TX nnnn» nel waterfall c'erano già (bozzetto Spettro), nessun cambio. PA1HD in Informazioni, README e PROVENIENZA.

## Voci 440-442 (15/12): segnalazioni di IW1DQS

Date da IC8TEM nella sessione «IW1DQS: problemi» (fermata dal limite di spesa il 15/12), mai registrate prima.
- **440**: «SULLA FINESTRA COMPATTA NON APPARE IL CAMBIO PROFILI» (15/12 17:47 UTC). Il cambio di sottoprofilo deve esserci anche nella vista compatta. Collegata alla 437 (profili di IT9RWB).
- **441**, difetto: «non funziona la segnalazione di call locatori dxcc, funzione proveniente da jtdx» (15/12 17:59 UTC, con foto). 16/12, IC8TEM alla sessione 419: «le caselle di call locatore dxcc che sono un sistema di evidenziazione proveniente dal codice di jtdx, oggi non trovano riscontro in nbmodes, non funzionano. mi serve una evidenziazione in corsivo maiuscolo ed un colore a scelta dell'utente, così come avviene nel listato di jtdx». La fa la sessione 419, dopo la 442 (stessi colori delle decodifiche) e dopo la 399 (`mainwindow_nbmlayout.cpp`). Evidenziazione di nominativi, locatori e DXCC nuovi presa da JTDX (voce 122/162). Serve il registro verboso di IW1DQS e la foto.
- **442**: «tutti i chiamanti verso la stazione che opera devono uscire sempre in rosso!» (15/12 18:33 UTC, con foto). Regola netta: ogni riga indirizzata al mio nominativo è rossa in tutte le viste e in tutte le finestre delle decodifiche, prima di ogni altro colore.

## Voci 431-439 (15-16/12): richieste della sera del 15/12

IC8TEM le ha date tutte insieme, chiudendo con: «prima di far partire tutte le sessioni, leggi il github perché da claude code in cloud ho prodotto delle modifiche alla decodifica ft8/ft4 [...] quando hai finito questa unione, devi rileggere tutto quello che ti ho scritto nelle ultime 48 ore [...] poi avvii le sessioni figlie. quando tutte le sessioni figlie hanno consegnato compilazioni, apri una nuova sessione per l'ottimizzazione delle risorse cpu-gpu-ram. occhio che non voglio erodere le decodifiche. poi puoi compilare solo in locale per me».

### Voce 431: il CQ continua dopo la risposta (IZ7AUH), difetto
IZ7AUH: «al mio cq mi ha risposto un OZ1IIL ma ho visto che NBMODES ha continuato a chiamare CQ è normale?» e «è abilitato di default Auto Seq». Con Auto Seq acceso la risposta deve far partire il QSO. Possibile legame con la voce 420 (funzioni spente dalla vista) e con la 405 punto 1. Serve il suo registro verboso con l'ora UTC.

### Voce 432: log e satellite QO-100 (IT9FTP)
IC8TEM: «nella finestra log del programma si possa cliccare con un tasto destro sulla singola riga di QSO e convertire o aggiornare il medesimo QSO alla modalità satellite QO-100 [...] per l'import nei programmi di log di stazione [...] uplink a 2,4GHz e ricezione a 10,489 GHz»; IT9FTP: «il log deve essere ordinato per data e ora correttamente; la colonna PROP deve trattare il tag ADIF PROP_MODE; poi aggiungi la colonna "SAT" per trattare il tag ADIF SAT_NAME; come avviene per Qlog quando si assegna il prop mode o il sat name, automaticamente entrambi i campi si devono popolare: [...] con popup chiedi il nome del satellite»; «una discrezione per la scelta tra satellite qo100 e banda 13cm può essere che la freq di salita del satellite qo100 è da 2400mhz a 2400,5mhz».
- Clic destro su una riga del log: «Converti in QO-100»: PROP_MODE=SAT, SAT_NAME=QO-100, FREQ uplink 2400,xxx MHz (BAND 13cm), FREQ_RX 10489,xxx MHz (BAND_RX 3cm), anche su più righe scelte.
- Ordine per data e ora vero (non come testo). Colonna PROP = PROP_MODE; colonna nuova SAT = SAT_NAME; se si sceglie SAT si chiede il satellite, se si sceglie il satellite PROP diventa SAT.
- Riconoscimento automatico: TX fra 2400,000 e 2400,500 MHz = QO-100; altrove nei 13 cm = banda normale. Vedi la voce 404 (QO-100 di PA1HD) e la nota analisi-pa1hd-qo100.

### Voce 433: deriva Doppler in FT8 con il decoder di MSHV e la deriva di IZ6NNH
IC8TEM: «per la compensazione dei segnali da doppler, verificare se in ft8 sia attivabile il misto di decoder da MSHV (non SD decoder) unito al sistema di drift di IZ6NNH». Studio con misure su registrazioni vere: nessuna decodifica persa rispetto a oggi, CPU misurata su 2 core.

### Voce 434: vista (GUI) scelta per modo digitale
IC8TEM: «permetti una impostazione per cui l'utente possa anche selezionare il layout GUI giusto per i vari modi digitali». Una tabella modo → vista (normale, compatta, MSHV, JTDX, classica), spenta di serie; al cambio di modo si cambia vista. Dopo le voci 406/407 (griglia) e la 415 (cambio di modo nella vista MSHV). Ricordo di IC8TEM: «abbiamo già detto per tutte le GUI una formattazione tabellare di base».

### Voce 435: stesse opzioni in tutte le viste
IC8TEM: «devi armonizzare tutte le opzioni delle varie gui: se una gui ha delle opzioni particolari, quelle devono essere portate nelle altre gui e viceversa. ora se sia opportuno lavorare con la tabulazione, vedo che è opportuno prima definire i bozzetti e poi provare le compilazioni». Prima i bozzetti di ogni vista (con la griglia di base delle 406/407), approvati, poi il codice. Base: l'Excel della 408 (comandi presenti solo in una vista) e la 420 (funzioni che dipendono dalla vista).

### Voce 436: decodifica sbagliata dopo vari cambi di vista, difetto
IC8TEM: «ho cambiato diverse volte la GUI, il programma ha sbagliato una decodifica». Foto: alle 19:56:00 UTC del 15/12 compare «IC8TEM JA4TKY RR73» in rosso con «? a3» (decodifica AP) prima che JA4TKY abbia mandato il rapporto; il programma risponde «73» alle 19:56:15, poi riparte; il QSO vero si chiude alle 19:57:00. Da leggere il registro verboso (copia) attorno alle 19:55-19:58 UTC: stato AP dopo i cambi di vista, perché la riga «?» è stata presa per buona da Auto Seq.

### Voce 437: profili interi di nuovo, e profilo leggero (IT9RWB)
I profili interi sono FATTI il 22/12 come voce **650** (1.13). Cluster e chat ON4KST per nominativo restano nelle voci 398 e 422.
IT9RWB: «c'è un modo con un clic cambio tutte le impostazioni (cat, audio e COM) per le diverse radio? pensavo che con i vari profili si portava dietro tutte le impostazioni. invece no». IC8TEM: «va bene ritornare [ai profili per intero], ma al contempo permettere che essi siano apribili anche con la opzione rig-name che già adesso è disponibile, e poi per la questione del mero cambio di call, crea una sorta di "profilo leggero" utile per il solo cambio di call e locatore, che però ha effetto anche sul cluster e sulle impostazioni della chat on4kst. per la chat on4kst serve memorizzare anche la password». Unisce sottoprofili (bozzetto A), 398 e 422; password nel portachiavi di Windows, mai nel .ini.

### Voce 438: Icom in rete che torna alla USB (ip-trx-ctrl)
Messaggio inoltrato da IC8TEM: «sto studiando un sistema per tornare indietro da lan a usb se si sconnette il mio software [...] per ic7300mk2 ic9700 ic705 ic7760 e tutto quello che viene pubblicato dentro ip-trx-ctrl, da poche ore online». Solo da tenere d'occhio: studio, nessun codice senza decisione di IC8TEM.

### Voce 439: modifiche al decoder FT8 fatte nel cloud (15/12)
Rami `claude/rc9-in-ft8var` (prima parte del decoder FT8 di JTDX 2.2.160-rc9 in ft8var, `NBM_RC9=0` per i confronti, WSJT-X b8 in aggiunta al multithread) e `claude/ft8sd-call-composti` (FT8SD anche per i call composti senza DX call). Da unire dopo prove A/B: nessuna decodifica persa.

### Aggiunta alla voce 399 (Bypass), 15/12
IC8TEM: «bypass e filtri sono opzioni che vanno in contrasto: bypass supera tutte le filtrazioni a prescindere, e filtri invece applica filtrazioni. va bene che il pulsante bypass superi la filtrazione, ma non posso attivarli entrambi. se attivo bypass, automaticamente disattivi il pulsante filtri. questo lo armonizzi in tutte le GUI». Bypass e Filtri esclusivi in ogni vista e nel menu.

### Dopo tutte le voci
IC8TEM: «dopo che hai completato tutti i commit assegnati, devi aprire una nuova sessione per le ottimizzazioni di RAM e CPU» (voce 411), «occhio che non voglio erodere le decodifiche», poi compilazione solo in locale.

## Voce 430 (15/12): dati di chat ON4KST, DX cluster e aerei nella scheda Segnalazioni delle Impostazioni

IC8TEM: «NELLE IMPOSTAZIONI DI SEGNALAZIONE PUOI SPOSTARE ANCHE I DATI PER CHAT ON4KST CLUSTER AEREI».
- Oggi sono tre finestre a parte in `widgets/mainwindow_nbmlayout.cpp`: `nbmKstSettings` (~18864), `nbmClusterSettings` (~14439), «Aircraft scatter options…» (~15072). Vanno nella scheda Segnalazioni (`reporting_tab` di `Configuration.ui`).
- La fa la sessione della voce 427 (stesse Impostazioni), sul suo ramo, con bozzetto da approvare. Coordinarsi con la 409 (Telnet e dati aerei), la 422 (dati di cluster e chat per sottoprofilo) e la 400/408 (menu).
- Le password restano nel portachiavi, mai nel .ini. I comandi di menu che oggi aprono le tre finestre aprono la scheda nel punto giusto.

## Voce 429 (15/12): nomi delle schede delle Impostazioni tagliati (IZ0JNY), difetto

IC8TEM: «COMMIT DA IZ0JNY: APRI SESSIONE», con le foto di IZ0JNY: in Impostazioni la scheda «Frequencies» si legge «requencie» (prima e ultima lettera tagliate). IZ0JNY: «requencie leggo [...] Frequencies dovrebbe essere».
- Dove: stile delle schede in `widgets/SettingsDialogLayout.cpp` (riga ~528, `QTabBar::tab` con `padding: 3px 11px` e `border-radius: 11px`) e `setUsesScrollButtons (true)` (~501). Probabile: larghezza della scheda calcolata con un carattere diverso da quello disegnato (scheda scelta, scala di Windows al 125-150%), oppure taglio dei bordi arrotondati.
- Controllare tutte le schede, in inglese e italiano, con la scala di Windows al 100, 125 e 150%, e le altre finestre con lo stesso stile.

## Voce 428 (15/12): richieste di IZ0JNY (rotori, amplificatore, wattmetro e antenne in una finestra; TCI come in JTDX)

IC8TEM: «COMMIT DA IZ0JNY: APRI SESSIONE», con la foto della chat di IZ0JNY col suo Claude (titolo «Unificare rotori, ampli, wattmetro e antenne in una finestra»).
- Dalla foto: IZ0JNY usa un SDR Expert Electronics (ExpertSDR) in TCI, porta 30001, PTT via CAT; il suo Claude ha allineato NBMODES a JTDX (indirizzo TCI e audio in ricezione da TCI) e gli chiede di premere DIGI per vedere se decodifica.
- Richiesta probabile: una finestra unica per rotori, amplificatore, wattmetro e commutatore d'antenna. Da confermare con IZ0JNY (cosa usa: modelli, collegamenti, programmi come PstRotator).
- Da controllare: se in TCI l'audio RX e il PTT funzionano di serie come in JTDX; eventuale importazione delle impostazioni CAT/TCI da JTDX. Collegate le voci 380 e 381 (TCI).
- **Analisi del 15/12 (sola lettura, ramo `claude/v428-iz0jny-2d74a4`)**:
  - Audio TCI: NBMODES ha due caselle, «audio TCI» in RX (`TCIAudio`) e in TX (`TCIAudioTX`), spente di serie; JTDX ne ha una sola per entrambe. Con TCI scelto l'audio non passa da TCI da solo: le caselle vanno spuntate, come in JTDX.
  - PTT via CAT con TCI: funziona (`TransceiverFactory` passa il PTT CAT a `TCITransceiver`, comando `trx`). Se l'indirizzo TCI è vuoto, all'avvio la radio torna «None» e il PTT CAT diventa VOX (`Configuration.cpp`, `read_settings`).
  - Importazione da JTDX (voce 122): porta radio (`TCI Client RX1` diventa `TCI-client1`), indirizzo `CATTCIPort`, PTT e `TCIAudio`. **Difetto**: non porta `TCIAudioTX`. Chi ha già usato NBMODES ha `TCIAudioTX` nel .ini (si scrive a ogni salvataggio): dopo l'importazione l'audio RX arriva da TCI ma quello TX resta sulla scheda audio, e in TX la radio non modula. Correzione proposta: in `widgets/NbmJtdxFullImport.hpp` il `TCIAudio` di JTDX va su `TCIAudio` e anche su `TCIAudioTX`, con un test in `test_nbm_jtdx_full_import.cpp`. Non tocca `TCITransceiver.cpp` (voci 380 e 381).
  - Finestra unica: bozzetto `docs/bozzetti/voce-428-stazione.html` (finestra «Stazione» con rotore, wattmetro dalla radio, amplificatore con `ampctld`, antenne; fase 1 con quello che c'è, fase 2 dopo i modelli di IZ0JNY; niente timer né connessioni a finestra chiusa). **Bozzetto APPROVATO il 16/12** («Approvato»); codice dopo il «procedi».
- **Fatto il 16/12** (dopo «Procedi» e il via della sessione generale), due commit:
  - correzione dell'importazione: `TCIAudio` di JTDX va su `TCIAudio` e `TCIAudioTX`, prova `tciAudioGoesToRxAndTx`;
  - finestra «Stazione», fase 1: rotore (posizione, Gira, Stop, Al DX, Percorso lungo) e wattmetro dalla radio (Potenza, ROS, ALC solo in TX), in ☰ › Strumenti; logica in `widgets/NbmStationLogic.hpp`, prova `test_nbm_station_window`. A finestra chiusa niente timer. Rotore: nuovo comando Stop (rotctld `S`, PstRotator `<STOP>`), errore nel registro solo quando cambia; la finestrella del rotore chiede anche il protocollo (PstRotator UDP o rotctld TCP).
  - **Antenna della radio via CAT rimandata alla fase 2**: il trasporto CAT di NBMODES oggi non ha un comando per cambiare antenna. Restano per la fase 2 anche amplificatore e commutatore esterno.
- Nessun percorso del PC del tester nei documenti pubblici.

## Voce 427 (15/12): macro dei messaggi Tx1-Tx7 come in MSHV

IC8TEM: «HO BISOGNO DI QUESTO TIPO DI MACRO, COME DA MSHV», con la foto della scheda «Macros» di MSHV.
- Due serie di sette messaggi modificabili: una per JTMS, FSK441, ISCAT e JT6M, l'altra per MSK144, FT, Q65 e JT65, con «SET DEFAULT MACROS» per tornare a quelle di serie.
- Segnaposto: %M mio nominativo, %T suo nominativo, %R rapporto (RST o RSQ), %G4 e %G6 locatore a 4 o 6 caratteri, %QRG frequenza casuale, %N numero progressivo, %O e %H mio e suo suffisso, %SO e %SH con il numero di separazione.
- Opzioni: per JTMS/FSK/ISCAT/JT6M rapporto, locatore oppure RSQ con numero progressivo; per MSK/FT/Q65 il tipo di attività (Standard, Field Day ARRL, Roundup, Multi-Two); macro per Regione 1, 2 o 3; unità di distanza.
- Oggi NBMODES ha solo le «macro» di WSJT-X (frasi libere in Impostazioni, `Configuration.cpp` `macros_`), non i modelli Tx1-Tx7: i messaggi li compone il programma. Le macro di serie devono dare esattamente i messaggi di oggi, così chi non le tocca non vede differenze. Attenzione a Multi Answer e Auto Seq, che riconoscono i messaggi dal loro tipo.

## Voce 426 (15/12): spettro troppo largo sui monitor 4:3 e regolazioni dello spettro come JTDX (IK3JLT)

IC8TEM: «APRI NUOVA SESSIONE», con il messaggio di IK3JLT (arrivato tramite IK3BNO): «utilizzo dei monitor 4/3 ma nella configurazione dello spettro non si riesce a stringerlo in larghezza meno della larghezza dello schermo e mancano anche le regolazioni che si trovano normalmente negli altri JTDX sempre per lo spettro [...] sono state omesse o bisogna cercarle in altre schermate?».
- La finestra dello spettro (Wide Graph) non si stringe sotto la larghezza dello schermo: trovare il minimo che lo impedisce, in ogni vista.
- Regolazioni dello spettro di JTDX: elenco di quelle che mancano o sono altrove in NBMODES; rispondere a IK3JLT dove trovarle e aggiungere quelle mancanti dove serve.
- IK3JLT da aggiungere ai tester (voce 417).

## Voci 418-425 (13-14/12): richieste date nella sessione «Recupero log ADIF dal verboso», RINUMERATE

Quella sessione le aveva chiamate 406-420, numeri già usati qui. I numeri li assegna solo la sessione generale. Testo completo, cause e file sul ramo `claude/recupero-adif-verboso-50d5b8` (docs/COMMIT-MANCANTI.md e REQUISITI, mai uniti), insieme a `tools/recupera-qso.mjs` e al bozzetto `docs/bozzetti/voce-424-425-comandi-vitali.html`. Corrispondenze:
- loro 406 (Auto Seq fermo in compatta), 407 (potenza che cala), 408 (Log QSO), 409 (recupero QSO all'avvio), 410 (riquadro Comandi), 411 (Blocca Freq TX) = punti 1, 2, 3, 7, 5, 6 della **voce 405** (resta tutto lì, come nell'ordine confermato); loro 412 (Telnet) = **voce 409**.
- **418** (loro 413): display MS, «Decodifica tutto», «Tempo reale» e «TX: messaggio» nella riga sopra; via il riquadro verde del modo (`widgets/NbmPingDisplay.cpp`).
- **419** (loro 414), **PRIORITÀ 1, difetto**: «Ricerca» non trova il locatore di circa 270.000 nominativi: `MainWindow::lookup ()` si ferma a 999.999 righe di CALL3.TXT (il file ne ha 1.270.703). Usare l'indice `NbmCall3` o una ricerca binaria.
- **420** (loro 415), **difetto**: tutte le funzioni devono andare in ogni vista: oltre ad Auto Seq dipendono dalla vista anche solo CQ, sincronismo minimo, primo periodo MSK144, F Tol, T/R, sottomodo, Fast9, **CQ su altra frequenza (`cbCQTx`, `sbCQTxFreq`)**, comandi UDP, Echo. Usare `nbm::wp::selfShown`; tabella funzione per vista. Da fare con il punto 1 della 405, stessa causa.
- **421** (loro 416): locatore nella lista utenti della chat KST.
- **422** (loro 417): il sottoprofilo porta anche cluster e chat KST (password nel portachiavi). Insieme alla 398.
- **423** (loro 418): nei modi MS i QSO persi vanno a log da soli (casella accesa di serie, ALL.TXT degli ultimi 30 giorni).
- **424** (loro 419), **PRIORITÀ 1**, bozzetto APPROVATO il 14/12: Vol RX, Vol TX e Blocca Freq TX sempre visibili in ogni vista.
- **425** (loro 420), bozzetto APPROVATO il 14/12: vista JTDX con distanza e azimut del DX (`ui->labAz`), insieme alla 419.

## Voce 417 (14/12): elenco dei nominativi che partecipano allo sviluppo

IC8TEM: «compilare la lista di call che partecipano allo sviluppo. iu5hiu per i test su linux, ik3bno per i commit che farai da mercoledì, iz0btv per la richiesta 413».
- Un file unico (proposta: `docs/COLLABORATORI.md`) con nominativo, nome solo se già pubblico, ruolo e voci collegate: IU5HIU prove su Linux (voce 147); IK3BNO segnalazioni della voce 405; IZ0BTV richiesta della voce 413; IK5AEQ voce 416; IC8FAX voce 415; IK0CHU (prima di questa voce era solo nel README), PA1HD (fra gli autori di idee, non fra i tester: la voce 404 non è ancora nel programma) e gli altri già citati in `widgets/about.cpp`, README e manuale.
- IC8TEM (15/12): «VERIFICA TUTTI I CONTRIBUTI PER I RINGRAZIAMENTI»: verifica indipendente in sola lettura (sessione `verifica-ringraziamenti`); le correzioni le applica solo la sessione della 417. Da aggiungere anche IK3JLT (voce 426).
- Nessun dato privato: niente email, telefono, percorsi del PC. Da qui si aggiornano Informazioni, README e il capitolo «Grazie ai tester» del manuale; mancano ancora IK3BNO, IZ0BTV, IK5AEQ, IK0CHU, PA1HD.
- **FATTA il 15/12** (ramo `claude/v417-collaboratori-69b86f`, senza compilare): `docs/COLLABORATORI.md` con 22 tester (ruolo e voci; IK3JLT aggiunto il 15/12, voce 426) e il richiamo agli autori; IK0CHU, IK3BNO, IK5AEQ, IZ0BTV, IK3JLT aggiunti in `widgets/about.cpp` (solo la riga dei nominativi, nessuna chiave di traduzione cambiata), README it/en e manuale it/en; IU5HIU con «prove su Linux» in README e manuale; PA1HD fra le idee in `docs/PROVENIENZA.md` (con KK7GWY, VU3EXH, F4NJU, SQ5WBW, JK1VUZ, KF0OZX, WA1HCO, F5VKV) e un grazie nel README, non fra i tester. Va compilata con la prossima versione.
- **Correzioni della verifica dei ringraziamenti (15/12)**: VU3EXH anche per la voce 185 (BMASK); IZ8DSX col suo ruolo vero (registro con l'IC-9700 in split); nel README it/en una riga «Idee per singole voci» con gli autori di idee già nel programma (VU3EXH, F4NJU, SQ5WBW, KF0OZX, WA1HCO, KK7GWY, JK1VUZ solo manuale) e PA1HD «in arrivo»; quote Copernicus GLO-30 e profili GFS/Open-Meteo letti da LIVETROPOVHF in PROVENIENZA (tabella 4) e nel README, con gli avvisi di attribuzione; DXCAL di KK7DS fra i servizi in rete di PROVENIENZA e del README.
- **Deciso da IC8TEM (15/12)**: «LORO NON HANNO COLLABORATO CON ME, DK5EW INVECE SI». Fra i tester va solo chi ha collaborato direttamente con IC8TEM: DK5EW resta, SM7FWZ e F2CT (richieste ad altri programmi su gruppi pubblici) restano fuori.
- **Da fare dopo**: (1) alla prossima versione, in Informazioni la stessa riga «Idee per singole voci», DXCAL fra i servizi e i due avvisi Copernicus e Open-Meteo, con le traduzioni in `wsjtx_it.ts`; prima riscontrare l'avviso Copernicus col PDF della licenza COPDEM-30, perché gli anni cambiano da una fonte all'altra. (2) I 19 manuali tradotti hanno ancora i ringraziamenti del 6/12 (solo IK0NHT, IZ7NLJ, IU2SLB): mancano IK7FPV, IW2DNI e gli altri tester. Va fatto col giro delle traduzioni del manuale. (3) ~~Da far decidere a IC8TEM: DK5EW è fra i tester per una richiesta a LZ2HV (MSHV #5530), mentre SM7FWZ e F2CT, con richieste simili su Moon-Net, sono esclusi.~~ DECISA il 15/12, IC8TEM: «No, lasciali fuori»: SM7FWZ e F2CT restano fuori dai tester, DK5EW resta.
- **FATTO il 16/12** (IC8TEM: «aggiorna l'elenco dei ringraziamenti»): IZ7AUH (voce 431) e IT9RWB (voce 437) fra i tester in Informazioni, README it/en, manuale it/en e COLLABORATORI (24 nominativi, uguali ovunque); nei 19 manuali tradotti l'elenco del 6/12 sostituito con quello intero (punto 2 qui sopra), solo nominativi e nomi già pubblici, senza testo nuovo da tradurre. Restano il punto 1 (Informazioni) e PA1HD, che entra con la voce 443.

## Voce 416 (15/12): segnalazioni di IK5AEQ (MSHV, MSK144)

IC8TEM: «APRI SESSIONE PER COMMIT DA IK5AEQ», con la foto del messaggio di IK5AEQ.
- IK5AEQ: «l'impressione è che decodifichi i ping meglio di mshv». Da tenere come conferma, nessun lavoro.
- **Difetto**: «non funziona la chiamata split, non cambia frequenza, mentre se rispondo a una chiamata split si muove correttamente». Quando chiama lui in split (CQ con frequenza, per esempio «CQ 370») la radio non va sulla frequenza; quando risponde a un CQ split sì. Vedere la QSY dopo il CQ (proposta 7 di FSK441, REQUISITI «QSY dopo il CQ») e la parte MSK144. Serve il suo registro verboso dell'orario della prova.
- Audio: «sul portatile [...] adesso di nuovo segnale in ingresso basso, e jtdx non funziona. Sul mini pc mshv di nuovo non funziona, mentre jtdx e nbmode a posto». Problemi che cambiano da un programma all'altro sullo stesso PC: probabilmente scheda audio o impostazioni di Windows, non NBMODES. Al massimo un consiglio scritto; da confermare col registro.
- Secondo messaggio (14/12, 22:17-23:26): «Ma è normale che si abbassi la ricezione così? [...] Lo fa sia sul tuo che su mshv normale»: succede anche con MSHV, quindi è la scheda audio o Windows (miglioramenti audio, AGC del microfono, risparmio energetico USB), non NBMODES. Va spiegato come controllare.
- «Sto anche provando nbmodes sul pc fisso, ma mi pare che la funzione tx cq non funzioni»: con ogni probabilità è la stessa cosa della chiamata split, cioè CQ su altra frequenza (`cbCQTx`, `sbCQTxFreq`), che oggi si spegne quando la vista ne nasconde i comandi: **voce 420**. Da confermare col suo registro verboso e la vista usata.
- IK5AEQ da aggiungere ai tester.

## Voce 415 (14/12): vista MSHV che non torna a MSK144 dagli altri modi (IC8FAX), difetto

IC8TEM: «da ic8fax vista mshv non rientra da altri modi verso msk144».
- Nella vista MSHV, passando da un altro modo (FT8 ecc.) a MSK144 la vista non torna come deve (display MS al posto del waterfall, comandi MS). Codice: `nbmApplyMshvLayout` e il cambio di modo in `widgets/mainwindow_nbmlayout.cpp` (O9: «cambia da solo al cambio di modo»). Serve il registro verboso di IC8FAX e, se possibile, una foto.
- Difetto della 1.10.0: proposta di farlo subito dopo i difetti della 405, prima della 400.

## Voce 414 (14/12): JTMS e ISCAT, nominativi riconosciuti dalle reti neurali invece che dal paese

IC8TEM: «jtms iscat serve togliere il riconoscimento del paese, ed affidare alle reti neurali il riconoscimento dei call. magari ci aiutiamo pure se abbiamo inserito un call nel quadrato di chiamata».
- In JTMS e ISCAT oggi un nominativo si accetta anche guardando il prefisso del paese (cty.dat): da togliere in questi due modi.
- Al suo posto la rete neurale (voci N1/N2, ancora da fare) e un aiuto forte dal nominativo scritto nel campo DX Call: se il testo ricevuto gli somiglia, vale di più.
- Prima uno studio: cosa fa oggi il codice, quante righe false o perse con e senza il paese su registrazioni vere, quanto costa la rete su PC a 2 core. Nessun cambiamento di serie senza misure.

## Voce 413 (14/12): accendere e spegnere la radio dal programma, come JTDX (IZ0BTV), da mercoledì 16/12

IC8TEM: «iz0btv chiede Costantino ma può accendere/spegnere la radio da remoto come jtdx?».
- Oggi no: `rig__power` e `rig__power_off` ci sono solo nel codice TCI e nessuna casella delle Impostazioni li accende; con Hamlib non si chiama `rig_set_powerstat`.
- Proposta: due caselle in Impostazioni › Radio, spente di serie (accendi all'avvio, spegni alla chiusura). Mai spegnere in TX, dopo un errore del CAT o se un altro programma usa la radio.
- Da vedere motore per motore (Hamlib, CAT nativo, Icom LAN, TCI, OmniRig). Prove solo con radio finte; quella vera la prova chi ce l'ha.
- IZ0BTV da aggiungere ai tester in `widgets/about.cpp` e nel README.

## Voce 412 (14/12): fumetti per ogni voce dei menu e delle tendine, da mercoledì 16/12

IC8TEM: «permetti la formazione di fumetti per ogni selezione del menu a tendina».
- Fumetto di 1-2 righe su ogni voce di menu, sottomenu, tasto destro e tendina; mai la sola ripetizione del nome. Voce grigia: il motivo.
- Oggi li mostrano solo pochi sottomenu (`setToolTipsVisible`). Un solo punto che li accende ovunque; a capo con `widgets/NbmToolTipWrap.*`.
- Inventario e testi pronti il 14/12 in `memoria/voce-412-fumetti-menu.md` e `.tsv`; 28 testi da verificare nel codice.
- I testi seguono i nomi decisi dalle voci 400 e 410. Posto nella fila confermato da IC8TEM: dopo la 407 e prima della 411.

## Voce 411 (14/12): ottimizzazione di RAM, CPU e GPU prima della compilazione finale

IC8TEM: «prima della compilazione finale, quando tutti i commit hanno completato e consegnato pezzi di codice, serve una nuova ottimizzazione di ram, cpu e gpu».
- Si parte solo quando tutte le voci della versione sono unite in stage1100. Niente funzioni nuove durante questo lavoro.
- Primo passo: misure della 1.10.0 e del codice nuovo nelle stesse condizioni (FT8, FT4, MSK144, FSK441, Q65; tutte le viste; corsa lunga; PC a 2 core e 4 GB simulato), per vedere cosa costano in più le voci nuove.
- RAM e CPU: riprendere i punti rimasti della voce 397 (C5-C10, D2, D4, D5, D6) e `memoria/studio-cpu-ram-12dic.md`; timer e ridisegni aggiunti dalle voci 405-410; il giro ogni 500 ms della vista JTDX.
- GPU: misurare prima quanto è usata davvero (cascata, spettri, mappe, ridisegni) e ridurre quello che si ridisegna senza motivo. Oggi la usa solo il waterfall, quando la sonda `widgets/NbmGpu.cpp` la trova adatta. Non spostare calcoli sulla scheda grafica: i PC vecchi con Windows 7 spesso non ne hanno una adatta. Eventuali proposte diverse solo con misure e il sì di IC8TEM.
- Le decodifiche devono restare identiche, confrontate riga per riga. Un commit per intervento, con la misura prima e dopo. Revisione avversaria.
- Sessione adatta: `studio-cpu-ram`, che ha già fatto lo studio del 12/12.

## Voce 410 (14/12): riordino di profondità, NB2, ZAP e filtri in tutte le viste, da mercoledì 16/12

IC8TEM: «riorganizza la filtrazione: mantieni le opzioni attuali ma riorganizzi per tutte le gui la visualizzazione delle questioni di normal deep, nb2, zap etc..».
- Nessuna opzione tolta o cambiata: stesso effetto, stessi valori di serie, stesse chiavi salvate. Cambia solo la disposizione.
- Prima l'inventario vista per vista, poi una proposta con tre gruppi distinti: decodifica, pulizia del segnale, righe da mostrare. Bozzetto da approvare prima del codice.
- **IC8TEM (14/12): «dalla sessione voce 410 deve quindi derivare la materia del riordino dei menu».** Inventario, gruppi e nomi della 410 si decidono per primi e valgono anche nei menu (voci 408 e 400). Il codice della 410 resta al suo posto nella fila.
- Raccordo con 399 (Bypass), 400 e 408 (menu), 406 e 407 (griglie). Posto nella fila confermato da IC8TEM: dopo la 399 e prima della 406.
- **14/12, inventario, bozzetto e menu APPROVATI da IC8TEM («Sì, va bene»)**: `docs/bozzetti/Filtri-410-inventario.md` e `Filtri-410-approvato.html/.png`, menu in `NBMODES-build/memoria/voce-410-gruppi-e-menu.md`, ramo `claude/v410-riordino-filtri-e20aff`. Un blocco solo di otto comandi in tutte le viste, il resto in un pannello «Altro…».
- **16/12, FATTA** (ramo `claude/v410-riordino-filtri-e20aff`): blocco unico in tutte le viste, pannello «Altro…», menu Decodifica in gruppi; con rel1100 dentro, 12 prove passate, foto a 1024x768 (compatta alta come prima, MSHV +36 px, JTDX +10 px). Da provare in aria. Da decidere con IC8TEM: il «Bypass» della 399 sopra Attività di banda resta accanto a quello del blocco?
- **Difetto trovato, da correggere con la 405**: CQ/73 smette di filtrare in vista compatta (`nbm::shown (ui->cbCQonly)`, `mainwindow.cpp` 4540, 11089, 20750, 20761, 20767), stessa causa di Auto Seq.
- Per la 399, corretto il 16/12: IC8TEM (15/12) ha deciso che «bypass supera tutte le filtrazioni a prescindere» e che Bypass e Filtri non possono essere accesi insieme (se si accende Bypass, Filtri si spegne). Oggi invece DXCC, quadrati, continenti e «solo nuovi» restano attivi anche col Bypass (`nbmFilterAccepts`): è da cambiare.

## Voce 409 (14/12): finestre testuali per DX cluster, airplanes.live e OpenSky, da mercoledì 16/12

IC8TEM: «visione telnet del dxcluster, visione testuale dello scambio dati con airplanes e opensky: se la visione testuale di airplanes e opensky è annidata o con dati criptati, fai una tabella di controllo. in questa sessione rispondi alle domande su copernicus».
- Telnet cluster: testo grezzo, riga di comando e risposte, sulla stessa connessione della tabella DX cluster.
- airplanes.live e OpenSky: richieste ed esiti, tabella di controllo con un aereo per riga (le risposte sono JSON annidato), testo grezzo in una scheda a parte.
- Password, client secret e token mai a schermo né nel registro. Nessuna richiesta in più ai servizi. Finestre in file nuovi, così non intralcia la fila 405-407.
- Copernicus: solo risposte alle domande di IC8TEM nella sessione; niente codice finché non decide qualcosa.
- **Bozzetti approvati da IC8TEM il 14/12: «Sì, procedi dal 16».** Codice da mercoledì 16/12. Dettagli:
  - Telnet cluster: ultime 1000 righe, storia dei comandi con le frecce, righe inviate con `>`, Ferma scorrimento, Copia, Pulisci; si apre da Accessori › Chat e Cluster e da un pulsante nella finestra DX cluster. Doppio clic su uno spot: solo QSY e nominativo, **mai la TX** (nella tabella invece la accende). Un `set/password` va nascosto anche nel registro, dove oggi i comandi sono in chiaro.
  - Dati aerei: una finestra sola per i due servizi, elenco degli scambi (ora, servizio, esito, tempo, byte, limite) e schede Tabella di controllo, Testo grezzo, Richiesta. Ultimi 100 scambi, testo grezzo solo dell'ultimo e fino a 256 KB, al massimo 500 aerei. Se è vuota dice perché.
  - **Terza fonte aerei (IC8TEM, 14/12: «studiare anche queste fonti ed inserire questo file in nbmodes per il calcolo aerei»)**: il server ADS-B di VHF e Superiori, dal file personale `.feed` (formato VRS, Virtual Radar Server). Proposta da confermare:
    - Pulsante «Importa file .feed…» nelle opzioni Airscatter: si leggono indirizzo, utente, password e `UseGeoAlt`. Password solo nel portachiavi di Windows. Il file e i suoi dati **mai** nel programma distribuito, nel repository, nei registri o nelle prove: sono personali.
    - Ordine (IC8TEM, 14/12: «No, di riserva»): airplanes.live per prima; se non risponde, VHF e Superiori se importato, poi OpenSky. Stesso giro di 30 s, una sola fonte per volta, stessa finestra Dati aerei.
    - Lettura di `AircraftList.json`: Icao, Call, Type, Lat, Long, Alt (piedi, pressione standard) oppure GAlt con `UseGeoAlt`, Spd (nodi), Trak, Gnd, PosTime (età del dato). Elenco completo a ogni giro, senza `ldv` (con `ldv` arrivano solo i campi cambiati), ristretto al percorso con `fNBnd`, `fSBnd`, `fWBnd`, `fEBnd` se il server li accetta.
    - Verificato senza credenziali: il server chiede l'accesso Basic su HTTP e sulla stessa porta non parla HTTPS, quindi la password viaggia leggibile. Avviso nella finestra di importazione; nessun reindirizzamento seguito con le credenziali.
    - Non verificato: risposta vera del server, condizioni d'uso con programmi diversi da AirScout, frequenza ammessa.
  - Da decidere a parte, non ancora approvati: scartare le posizioni vecchie (oggi l'età non si legge) e tornare da OpenSky ad airplanes.live senza riavviare.

## Voce 408 (14/12): albero dei menu e delle Impostazioni su Excel, sola lettura

IC8TEM: «albero su excel con le voci del menu attuali. se ci sono voci presenti solo in una gui lo segnali nel excel. permetterai all'utente di ricostruire l'albero più corretto delle impostazioni».
- File in `NBMODES-build/albero-menu/`: menu e Impostazioni di oggi, voci presenti in una sola vista segnalate, foglio «Albero nuovo» da compilare, anteprima e controlli.
- **Pronto il 14/12**: `Albero-menu-NBMODES-1.10.0.xlsx` (29 comandi in una sola vista; 66 righe legate alla 410; fumetti della 412). Da compilare da IC8TEM.
- L'albero approvato va in `memoria/voce-408-albero-nuovo.md` e guida la voce 400: prima di far partire la 400 controllare se IC8TEM l'ha compilato.

## Voce 407 (14/12): griglia a percentuali per le altre viste, per ora solo proposte

IC8TEM: «la gui a percentuali potrebbe interessare anche le altre sistemazioni di GUI, per cui puoi aprire una nuova sessione e proporre le modifiche».
- Viste normale, compatta, JTDX e classica: tabella con problema, proposta, guadagno e fatica; IC8TEM sceglie da quale cominciare. Nessun codice prima della scelta.
- Una sola funzione comune (quote, minimi, ordine di cosa cede), la stessa della voce 406. La vista MSHV fa da prova.
- Ordine confermato da IC8TEM il 14/12 (in testa a questo file): 405, 400, 402, 399, 410, 406, 407, 412, 411. Toccano tutte `mainwindow_nbmlayout.cpp`: una sessione alla volta.
- Da ordinare con le voci 399, 400, 402 e 405, che toccano le stesse parti.
- Nelle altre viste le linee di divisione restano trascinabili (proposta della sessione 407; serve a IK3BNO e IK0NHT).
- Riferito dalla sessione 407 (14/12): IC8TEM ha scelto di cominciare dalla vista **normale**. Due commit: prima barre e colonna Stato (con foto), poi la scheda dei comandi.

## Voce 406 (14/12): vista MSHV a griglia con percentuali e righe fittizie, da mercoledì 16/12

IC8TEM: «potresti usare una sorta di tabella percentuale con delle righe fittizie, che tornano utili per impilare bene tutti i comandi e non farli sfuggire. se hai già una sessione per la GUI MSHV, raccorda e armonizza i commit».
- Prima il raccordo: tabella di tutte le correzioni già fatte alla vista MSHV (voci 67, 84, 95, 123, 172, 220, 322, 323, 336 e commit 25bc060ed), perché nessuna vada persa. Da controllare i due commit di `mshv-67` non trovati in rel1100: d5ae17218 e 36ce5fff9.
- Poi la griglia unica con quote in percentuale e righe vuote che assorbono lo spazio, al posto degli scalini accumulati. Ordine chiaro di cosa cede sugli schermi piccoli.
- Prove da 1024x768 a 1803x925, it/en/de, FT8 e modi MS, scala 100 e 125%. Foto da far vedere prima del commit finale.
- Lasciare il posto per Bypass (399) e Fox/Hound (402); ordine con la voce 400.
- Scelta riferita dalla sessione 406 (14/12): nella vista MSHV griglia su tutta la finestra, linee di divisione fisse. Base del calcolo: `widgets/NbmCompactBarFit.hpp`; prima si misurano i minimi veri dei comandi.
- Riferito dalla sessione 406 (14/12): carattere 10 di serie, può scendere fino a **8 punti** solo dove non entra nemmeno la scritta breve; poi a capo, mai tagliata. Vale per la vista MSHV e per le Impostazioni (commit a parte).
- FATTA il 16/12 la parte a righe (ramo `claude/v406-mshv-griglia-8ecd19`): IC8TEM «Comandi tutti visibili» (Attività di banda a circa 9 righe a 1024x768 in MSK144). RESTANO, dopo che la 407 ha avuto il file: carattere fino a 8 punti e griglia delle Impostazioni.

## Voce 406b (16/12): due difetti della vista già presenti prima della 406, DA FARE

- In FT8 a 1024x768 e 1280x720, vista MSHV, la tendina «CQ: nessuno» resta alta 2 pixel sotto «Auto Seq» (scheda stretta: i due comandi vanno in colonna, `mk.seqLayout`, ma la riga tiene l'altezza di uno). Già tentati senza esito: `invalidate ()` sulla riga dei comandi e altezza minima sulla tendina.
- CORRETTO il 22/12 con la voce 562 (il riquadro scorre invece di schiacciarsi), da rivedere in foto. Passando dalla MSHV alla vista compatta (1024x768, MSK144), «Stop», «Ignora» e «Caccia W&P+» del riquadro Comandi si schiacciano; entrando nella compatta direttamente sono interi. Succede uguale con l'eseguibile di prima della 406.

## Voci 418-425 e punti della 405 (13-14/12): richieste dopo la 1.10.0, rinumerate dalla sessione generale il 15/12, DA FARE, al «vai» di IC8TEM (non compilare prima)

Testo completo in fondo a `docs/REQUISITI-IC8TEM.md`.
- **405 punto 1**: Auto Seq fermo in vista compatta (PRIORITÀ 1)
- **405 punto 2**: la potenza cala da sola (lettura ALC)
- **405 punto 3**: finestra Log e pulsante Log QSO
- **405 punto 7**: recupero dei QSO non registrati, all'avvio
- **405 punto 5**: vista compatta, riquadro «Comandi» al posto della Multi Answer spenta
- **405 punto 6**: blocco della frequenza TX nelle viste JTDX e compatta
- **409**: finestra Telnet col testo
- **418**: display MS, una riga in meno sopra le decodifiche e via il riquadro del modo
- **419**: «Ricerca» non trova il locatore di molti nominativi: si ferma a 999.999 righe di CALL3 (PRIORITÀ 1)
- **420**: tutte le funzioni devono andare in ogni vista
- **421**: locatore nella lista utenti della chat KST
- **422**: il profilo del nominativo porta anche cluster e chat
- **423**: nei modi meteor scatter i QSO persi vanno a log da soli
- **424**: volume RX, volume TX e blocco della frequenza TX sempre visibili in ogni vista (PRIORITÀ 1), bozzetto APPROVATO alla lettera (`docs/bozzetti/voce-424-425-comandi-vitali.html`)
- **425**: vista JTDX, mancano distanza e azimut del DX, stesso bozzetto APPROVATO

## Voce 405 (13/12): divisore bloccato nella vista JTDX (IK3BNO), DA FARE, al «vai» di IC8TEM (non compilare prima)

IC8TEM: «ik3bno non riesce a spostare la linea di divisione tra le finestre in vista jtdx». Difetto della 1.10.0, causa trovata leggendo `widgets/mainwindow_nbmlayout.cpp`.
- **Causa**: `fitBand` (dentro `mk.jtdxSyncs`, ogni 500 ms) e `nbmFitMainArrangement` (ramo `jtdxView`) rimettono sempre la larghezza di `nbmJtdxBandWidth`; in vista JTDX `splitterMoved` non salva la larghezza trascinata; `setMaximumWidth` ferma la corsa a 60 caratteri.
- **Soluzione**: salvare una quota propria della vista JTDX (chiave separata da quella della vista normale) e usarla in `nbmJtdxBandWidth`, fra il minimo del pannello e quanto lascia la colonna destra; niente riallineamento col tasto del mouse giù; via il massimo di 60 caratteri quando c'è una scelta; doppio clic sulla maniglia = larghezza automatica (da valutare).
- Punto 11 del revisore (da JTDX a classica il divisore resta dov'era): causa diversa, il ripristino di `mk.jtdxSplit`. Provarlo insieme.
- La posizione deve restare dopo ridimensionamento, cambio di vista e riavvio, senza tagliare i pulsanti.
- IK3BNO va aggiunto ai tester in `widgets/about.cpp` e nel README.
- **Aggiunte di IC8TEM nella stessa sessione (13/12), dettagli in `v405-divisore-jtdx.md` nelle note condivise** (la causa del divisore e' trovata: larghezza rimessa ogni 500 ms). Aspettare il suo «vai». In ordine:
  1. **Difetto, per primo: Auto Seq non va in vista compatta** (1.10.0, confermato dal registro). La logica usa `nbm::shown (ui->cbAutoSeq)` e la compatta nasconde la scheda; il pulsante «Auto» resta verde. Usare `selfShown`, provare un QSO intero FT8 e FT4 in ogni vista.
  2. **Difetto: la potenza cala da sola** (`nbmAlc`, acceso di serie): con una radio che da' ALC solo 0 o 100 % abbassa Vol TX e non lo rialza. Ignorare quella lettura, limite e avviso. Da decidere con IC8TEM: spento di serie?
  3. **Log QSO, causa non ancora certa**: i QSO risultano scritti, ma il tester non li vede. Servono il suo file del log e una foto della finestra. Intanto: aggiornare la finestra Log dopo ogni QSO, portare davanti la finestra Log QSO gia' aperta, riga nel registro a ogni clic.
  4. Divisore JTDX trascinabile e ricordato.
  5. Vista compatta, Multi Answer spento: riquadro «Comandi» con i comandi della classica (elenco approvato: «Sì, va bene»), Vol RX e Vol TX compresi. Prima il bozzetto.
  6. «Blocca Freq Tx» visibile e uguale in JTDX e compatta, in FT8 e FT4.
  7. Recupero all'avvio dei QSO non registrati, una finestra sola con l'elenco. Proposta da approvare.
  8. Finestra Telnet del cluster: passata alla voce 409 (14/12).

## Voce 404 (13/12): frequenza RX esatta e TX visibile nel log, etichette RX/TX nel waterfall, da mercoledì 16/12

IC8TEM: «Sì, segna la 404». Idee dall'analisi dei sorgenti WSJT-X di PA1HD (QO-100, GPLv3), da rifare con codice nostro.
- **Frequenza RX nel log**: in `widgets/mainwindow_qso.cpp` `nbm::crossband::logFrequencies` riceve solo `TxFreqSpinBox`, quindi FREQ_RX è calcolata col tono della TX. Se TX e RX sono su toni diversi è sbagliata di quella differenza. Passare anche il tono RX (`RxFreqSpinBox`) e usarlo per FREQ_RX; FREQ resta col tono TX.
- **Finestra del log**: mostrare la frequenza TX (e la RX quando è diversa, per esempio QO-100).
- Test sulla funzione pura: toni uguali, toni diversi, coppia QO-100 accesa e spenta, split. Controllare che BAND e BAND_RX non cambino.
- Se si copia del codice suo: citare PA1HD e DG2YCB nel codice, in Informazioni e nel README.
- **Etichette RX e TX in Hz nel waterfall** (aggiunte alla voce da IC8TEM nella sessione dell'analisi): si possono spegnere e si ridisegnano solo quando cambia qualcosa. Prima una foto da approvare.
- Con la Multi Answer va usato il tono RX della stazione giusta. I QSO normali restano come oggi.
- PA1HD nei ringraziamenti (Informazioni e README). Da non portare: il clic singolo che accende la TX.
- Scheda con file, righe e prove: `analisi-pa1hd-qo100.md`, nelle note condivise delle sessioni.

## Voce 403 (13/12): rotore sui punti HOT A/B nei modi meteor scatter, FATTA il 16/12

Fatta sul ramo `claude/v403-rotore-hot-dcb239`: decisioni e fonti in docs/REQUISITI-IC8TEM.md, voce 403. Testo originale:


IC8TEM: «in msk144 fsk441 jt6m jtms iscat quando si manda a ya-rot (o altri programmi per rotore), con un tickbox permettere all'utente di inviare al rotore non il puntamento dell'antenna giusto, ma calcolare un puntamento di antenna pari a HOTA o HOTB».
- Casella spenta di serie, solo in MSK144, FSK441, JT6M, JTMS e ISCAT. Scelta A, B o la migliore.
- Finestrella di opzioni a parte (non le Impostazioni generali): metodo (tabella di WSJT-X o geometrico), altezza media dello strato E, distanza ortogonale dal centro della tratta. IC8TEM riferisce 150 km da un bollettino AMS di W8WN: fonte da controllare.
- Studiare come lo calcola YA-MS, per avere lo stesso numero nei due programmi.
- **DECISO il 13/12**: A = sinistra e B = destra guardando verso il corrispondente, come YA-MS; scarto di serie dalla tabella AMS intera (21 gradi sotto 500 km); 150 km o altra distanza a mano nella finestrella. Nessuna scelta aperta.
- Oggi `lib/azdist.f90` calcola HotA e HotB con una tabella ma restituisce solo la migliore; il rotore si comanda da `widgets/NbmRotator.*`. Il puntamento verso un aereo non deve cambiare.

## Voce 402 (13/12): menu per Fox, Hound, SuperFox e SuperHound, per dopo la 1.10.0

IC8TEM: «voce 402: serve inserire i menu per fox-hound e super-fox + super+hound oltre al click sul bottone H dalla vista tipo JTDX».
- **Allargata il 14/12**: IC8TEM: «raccordare le opzioni di fox-hound e superfox-superhound in tutte le GUI possibili». Stesse opzioni e stessi nomi in ogni vista, stato attivo sempre visibile, coda degli Hound, log del Fox, frequenze e periodo collegati; cambiando vista lo stato resta. Tabella di partenza vista per vista, poi foto prima del commit finale. Da fare prima o dopo la voce 400, non insieme (stessi menu).
- Oggi: Hound col pulsante H (`houndButton`, nella disposizione JTDX), SuperFox col tasto destro sullo stesso pulsante (`mousePressEvent` in `widgets/mainwindow.cpp`, solo se il pulsante ha il fuoco: poco scopribile); il Fox solo dalle Impostazioni (`rbFox`, `rbHound`, `cbSuperFox`). Nei menu c'è solo «Hound automatico quando si sente un Fox» (`nbmActHoundAuto`).
- Da fare: un sottomenu «DXpedition (Fox/Hound)» con cinque scelte esclusive: Spento (FT8 normale), Hound, SuperHound, Fox, SuperFox. Raggiungibile da tutte le viste (normale, compatta, MSHV, JTDX) e anche dal menu ≡.
- Un solo stato: menu, pulsante H, casella delle Impostazioni e Hound automatico devono restare sempre d'accordo. Passare dalle funzioni esistenti (`configureHound`, `setSpecial_Hound`, `setSpecial_Fox`, `setSpecial_None`, `superFox`), senza una seconda strada.
- Solo in FT8: negli altri modi le voci passano a FT8 o restano grigie col motivo nel fumetto. La scelta non accende mai la TX e non si cambia durante la trasmissione o un QSO senza avviso. Uscendo si torna all'FT8 normale.
- Fox e SuperFox: avviso prima di attivarli (modo da DXpedition, frequenze fuori dalle FT8 normali; per il SuperFox controllare la chiave OTP se prevista).
- La posizione nel menu va decisa con la voce 400 (nuova posizione dei menu): farla dopo quella, o nello stesso elenco.
- Prove: le cinque scelte da menu, da H e da Impostazioni, in tutte le viste; riavvio; cambio di modo e di banda; Multi Answer e Caccia W&P+ accese.
- **FATTA il 16/12** nel ramo `claude/v402-menu-fox-hound-a76887` (`widgets/NbmDxped.hpp`, `widgets/mainwindow_dxped.cpp`, `test_nbm_dxped`). Resta: prova in aria; in vista JTDX a 1024x768 la scheda del Fox è stretta (titolo e «Consenti duplicati» tagliati, «Invia messaggio» sfiora «Testo libero»), com’era anche scegliendo Fox dalle Impostazioni.

## Voce 401 (13/12): ascolto a banda larga, pulsante «Porta RX2 su questi canali» (TCI), per mercoledì 16/12 (dopo la 1.10.0)

IC8TEM, con la SunSDR: «con sunsdr non ho ascolto su due bande diverse?», poi «questi comandi sono possibili da protocollo tci?» e «Sì, segna la 401».
- Oggi si fa a mano: RX2 acceso in ExpertSDR col DDS sull'altra banda, e in File › Sorgente SDR in ricezione l'indirizzo con `#2` (es. `localhost:30002#2`), doppio ascolto spento («Una fonte sola»). Da provare in aria.
- Da fare: pulsante nella finestra «Ascolto a banda larga HF», solo con la sorgente TCI: `rx_enable:1,true;`, poi `dds:1,<centro calcolato dai canali>;` e I/Q dal ricevitore 2. Se i canali non stanno tutti nella banda utile, dirlo.
- Solo al clic, solo sull'RX2, mai sull'RX1, mai in TX, mai se l'RX2 è il ricevitore del controllo (TCI-client2 o `#2` nel CAT). Alla chiusura RX2 torna com'era (acceso/spento e DDS).
- `TciIqClient` oggi accetta solo comandi I/Q (`isReceiveOnlyCommand`, `Audio/NbmTciIq.cpp`): allargare il filtro solo a questi due comandi e solo per il ricevitore 1, con test sul server finto (`nbm_fake_tci.hpp`).
- Verificare sulla documentazione TCI e su una SunSDR vera che `dds` si possa scrivere e che RX2 riceva su una banda diversa (filtri d'ingresso e antenna). Prova con IW2DNI prima di accenderlo a tutti.

## Voce 400 (13/12): nuova posizione dei menu, per mercoledì 16/12 (dopo la 1.10.0)

IC8TEM: «commit per mercoledì 16dic: riformulare posizione dei menu, nella nuova sessione metterò l'immagine dei menu da spostare».
- L'immagine arriva nella sessione «Voce 400»; l'elenco degli spostamenti va in `memoria/voce-400-posizione-menu.md`.
- **Elenco e disposizione CONFERMATI il 13/12** («Sì, va bene»; «tutte le viste, unico menu»): pulsante ≡ con lo stesso menu in tutte le viste, niente barra nella vista normale, le 8 voci in cima raccolte in «Automatismi».
- Nessuna voce persa o doppia, scorciatoie conservate, percorsi «Menu › voce» aggiornati nei fumetti e nel manuale.
- **FATTA il 16/12** (ramo `claude/v400-posizione-menu-280c67`), da provare: menu ☰ nelle quattro viste, Alt+lettera, Ctrl+Maiusc+M.
- Resta da fare, manuale it/en (e HTML/PDF rigenerati): «barra dei menu» → «☰ Menu» in alto; sezione «Operativi» → sottomenu «Automatismi»; percorsi «☰ › Multi Answer», «☰ › Caccia W&P+», «☰ › Risposta ai CQ (CQ:)» → «☰ › Automatismi › …»; Ctrl+Maiusc+M non più solo nella vista compatta. Righe di `manuale-it.md`: 120, 142, 158, 262, 418, 669, 693, 840, 970, 972, 986, 1033, 1042, 1166, 1529, 2173-2183, 2393, 2394, 4260 (le stesse cose in `manuale-en.md`). Alle righe 142, 693 e 1033 si cita anche il pulsante «▾», già tolto il 13/12.
- Resta da fare, altre lingue (37 file `.ts`): le frasi cambiate o nuove («Automation», «☰ Menu», i due fumetti di Multi Answer, «Choose it in ☰ › Automation › …», «Lists: … (☰ › Automation) …», il fumetto della vista compatta) per ora escono in inglese.
- Deciso da IC8TEM (16/12): le voci di «Automatismi» restano anche in Accessori › FT8/FT4 e Finestre, come prima (voci doppie volute).

## Voce 399 (13/12): pulsante «Bypass» dei filtri in tutte le viste, per mercoledì 16/12 (dopo la 1.10.0)

IC8TEM: «commit per mercoledì 16dic: bottone bypass per i filtri in tutte le versioni della gui».
- Oggi il pulsante «Bypass» c'è solo nella vista JTDX; nella vista normale c'è la casella «BP» in fondo alla scheda.
- Da fare: pulsante a due stati sempre visibile in normale, compatta, MSHV e JTDX, con un solo stato (`cbBypass`).
- **FATTA il 16/12** (ramo `claude/v399-bypass-viste-428617`): pulsante «Bypass» in testata ad Attività di banda (tutte le viste, JTDX coi comandi), Bypass mai acceso insieme a Filtri o CQ/73 (`widgets/NbmBypass.hpp`, prova `test_nbm_bypass`). Da confermare: spegnendo Bypass niente si riaccende; CQ/73 compreso. Da provare in aria.
- Sessione «Voce 399» aperta il 13/12 e in attesa: parte dal 16/12 quando IC8TEM scrive «procedi».
## Voce 62 (12/12 sera): segnalazione DX multimodo dall'ascolto a banda larga HF (T3), FATTA il 16/12, per dopo la 1.10.0

IC8TEM: «T3: la segnalazione DX multimodo… questo ci vorrebbe». Ramo `v62-segnalazione-dx` da `stage1100` (6eb90ab21), cartella `NBMODES-build/src-v62`. Non entra nella 1.10.0. Codice solo dopo le risposte di IC8TEM alle 4 domande (sotto).

- **Già nella 1.10.0** (T2, voci 392 e 393): finestra Ascolto a banda larga HF con colonne DXCC e Modo; scheda «DX sentiti» (un rigo per nominativo e banda, «DXCC»/«band» nuovi in viola; `WideWatch::updateHeard`); righe per me rosse e Ricercati arancio; avvisi DXCC nuovo del desktop e Telegram con le regole di Impostazioni › Notifiche (spente di serie, freno 10 minuti) e Ricercati nella barra di stato (`mainwindow_nbmlayout.cpp`, connessione a `WideWatch::spotted`); spot a mano verso cluster/DXSummit col tasto destro; PSK Reporter automatico (spento); server cluster locale porta 7300, UDP e ALL_WIDE (`widgets/NbmWideFeeds.*`).
- **Manca (proposta):**
  1. Classificatore unico in funzioni pure (`widgets/NbmDxAlertLogic.hpp`, namespace `nbm::dx`, test `test_nbm_dx_alert`): DXCC nuovo > banda nuova > modo nuovo (DXCC lavorato sulla banda ma non in FT4/FT2; oggi `countryOf` confronta già col modo ma non lo distingue) > spedizione/raro > Ricercato; solo decodifiche sicure (niente «?» né a priori, come oggi).
  2. Scheda «Segnalazioni DX» nella finestra della banda larga: un rigo per DX con le bande e i modi in cui si sente (es. «20m FT8, 17m FT4»), ultimo ascolto, dB migliore, se fa CQ o è in QSO; ordine per importanza; il rigo scade da solo (es. 15 minuti senza ascolto); al massimo 300 righe, allocata al primo uso.
  3. Doppio clic: radio sul DX, **cambio di modo** se il DX è in FT4/FT2 e la radio in FT8, DX call; mai TX (oggi `tuneRequested` cambia solo frequenza, audio e DX call).
  4. Avviso: una volta per DX|banda|modo ogni 10 minuti e al massimo uno ogni 15 s in tutto (come i Ricercati di oggi); suono a scelta con i WAV che ci sono già (`Wanted.wav`, `DXcall.wav`).
  5. Spot automatici: secondo la risposta di IC8TEM (di serie solo il server cluster locale della voce 393).
- **Costo su un PC vecchio (Windows 7, 4 GB, 2 core):** la segnalazione in sé meno di 2 MB di RAM (300 righe di tabella e una tabella di circa 2000 DX da 300 byte) e meno dello 0,1% di CPU: con 8 canali FT8 arrivano circa 8 righe al secondo e la ricerca DXCC + log per riga si fa già oggi. Il costo vero è l'ascolto, misurato il 5/12 (REQUISITI, «T3 – misura»): +40-70 MB di RAM, circa 2% dei 2 core logici per canale FT8 o FT4 e 4,4% per canale FT2, tetto di un thread; su un PC vecchio al massimo 8 canali FT8, 8 FT4 o 4 FT2 (FT8+FT4 sullo stesso canale conta 2: 4 canali). Serve un SDR.
- **Stima:** 4-6 giorni (metà c'è già), più la revisione avversaria.
- **Domande a IC8TEM (12/12):** cosa conta come DX (DXCC nuovo / banda nuova / modo nuovo / spedizione o raro / Ricercati); dove si mostra (scheda nella finestra della banda larga / anche nella finestra principale / avviso del desktop e Telegram); suono sì o no; spot automatici verso il server cluster locale, cluster pubblico/DXSummit o PSK Reporter.
- **Risposte di IC8TEM (16/12)**: cosa conta come DX (DXCC nuovo, banda nuova, modo nuovo, spedizione o stazione rara, Ricercati): «si» (tutti); dove si mostra: «solo qua» (solo una scheda nella finestra della banda larga, niente nella finestra principale); suono: «no»; spot automatici: «solo pskrep» (resta solo PSK Reporter come oggi, niente spot automatici verso cluster o DXSummit). Quindi: niente suono e niente spot automatici nuovi (il punto 5 cade); «spedizione o stazione rara» = elenco DXpedition di NBMODES (scritto a mano + calendario DXCAL della voce 235); FT2 non è un modo della finestra principale: il doppio clic su un DX in FT2 porta solo la frequenza.
- **FATTA il 16/12** (test `test_nbm_dx_alert`, 12 prove): scheda «Segnalazioni DX» nella finestra della banda larga, un rigo per DX con bande e modi («20m FT8, 17m FT4»), ordine DXCC nuovo > banda nuova > modo nuovo > spedizione > Ricercato, a parità nell'ordine del primo ascolto (le righe non saltano); esce dopo 15 minuti senza ascolto o subito dopo il QSO a log; al massimo 300 righe (escono prima i «modo nuovo»); ridisegno al massimo ogni 2 s e solo se si vede. «Modo nuovo» solo per FT8 e FT4 (FT2 e MSK144 non si lavorano dalla finestra principale). DXCC e banda nuovi ora contano tutti i modi. Doppio clic: radio sul DX nel suo modo (FT8↔FT4 con la frequenza del DX), mai in TX, con Abilita TX acceso o in Fox/Hound (lì non si muove e lo dice); FT2: solo la frequenza. Niente suono, niente spot automatici nuovi. Revisione avversaria fatta (nota audio rimessa a 1500 dal cambio di modo, Hound spento da setupFT4, tetto che buttava fuori Ricercati, righe che saltavano: corretti). Non provata in aria né a video con un SDR vero. File: `widgets/NbmDxAlertLogic.hpp` (nuovo, `nbm::dx`), `widgets/NbmWideWatch.*`, `widgets/mainwindow_nbmlayout.cpp` (countryOf, dxpedition, tuneRequested), `widgets/mainwindow.cpp` (acceptQSO → reclassifyDx), `translations/wsjtx_it.ts`. Resta: prova in aria con un SDR vero; con «evidenzia per modo» acceso il viola della banda larga può non coincidere con Attività di banda (lì «DXCC nuovo» segue il modo, qui c'è «modo nuovo»).
## Voce 44b (12/12 sera): S7 SpyServer e KiwiSDR, sorgenti di rete (per dopo la 1.10.0)

**16/12: SpyServer FATTO** (IC8TEM: «Sì, SpyServer qui»; dettagli in REQUISITI). Da provare con un server vero (livello in int16 senza `dgain=`, server che rifiuta la sintonia). Restano i due modi del KiwiSDR: le sessioni del 12/12 sono state fermate per il budget, ripartono solo su richiesta di IC8TEM.

IC8TEM: «S7: SpyServer e KiwiSDR… questa pure mi interessa». Voce S7 dei requisiti (rtl_tcp e SDRangel già fatti, SpyServer e KiwiSDR «NON ANCORA»). Ramo `v44-spyserver-kiwi` da `stage1100` (6eb90ab21), cartella `src-v44b`. Non entra nella 1.10.0. In stage1100 non c'è codice per nessuno dei due.
- **Cosa c'è già**: interfaccia `IqBackend` (`Audio/NbmSdrInput.hpp`), registrazione in `iqBackendNames`/`makeIqBackend` (`Audio/NbmSdrInput.cpp`), descrizioni in `nbmSdrDialog` (`widgets/mainwindow_nbmlayout.cpp`), modello `Audio/NbmSdrRtlTcp.cpp` + `Audio/NbmRtlTcp.*` (thread proprio, riconnessione, dati oltre 0,5 s scartati), prova con finto server `tests/unit/common/test_nbm_rtltcp.cpp`. Qt WebSockets è già collegato (`Qt5::WebSockets` in CMakeLists, usato da TCI) e `Qt5WebSockets.dll` + `libssl-4`/`libcrypto-4` sono già nel pacchetto: **nessuna libreria nuova**.
- **Da fare (un commit per sorgente)**:
  1. **SpyServer**: `Audio/NbmSpyServer.*` + `Audio/NbmSdrSpyServer.cpp`, motore «spyserver» in File › Sorgente SDR, indirizzo nel campo «File o DLL» (vuoto = 127.0.0.1:5555; opzioni `gain=`, `rate=`, `fmt=int16|uint8`). Protocollo: HELLO (versione 2.0.1700), lettura di DEVICE_INFO (frequenza massima, stadi di decimazione, limiti di sintonia), SETTING per frequenza, formato e decimazione, flusso I/Q; niente flusso FFT. Decimazione scelta dal server più vicina sopra il campionamento voluto. Prova: finto server in `tests/unit/common/test_nbm_spyserver.cpp` (hello, device info, tono, nuova frequenza, server che rifiuta la sintonia, riconnessione).
  2. **KiwiSDR**: `Audio/NbmKiwiSdr.*` + `Audio/NbmSdrKiwi.cpp`, motore «kiwisdr», indirizzo `host:8073` (opzioni `pwd=`, `mode=iq|usb`, `ritardo=`). WebSocket `ws://host:porta/<ora>/SND` (wss se il server lo chiede), messaggi `SET auth`, `SET mod=… freq=…`, `SET AR OK`, `SET agc`, `SET compression`, keepalive; campioni a 16 bit big-endian a ~12 kHz (12 kHz è già il campionamento del decoder); messaggi del server (troppi utenti, tempo scaduto, password) mostrati come avviso nella riga della sorgente, senza popup. Prova: finto server websocket (QWebSocketServer, già nel pacchetto) in `tests/unit/common/test_nbm_kiwisdr.cpp`.
  3. **Ritardo di rete** (KiwiSDR via Internet arriva 0,5-1,5 s dopo): niente scarto «oltre 0,5 s» come rtl_tcp; il DT delle decodifiche si corregge con l'ora GPS del Kiwi (modo I/Q) o con `ritardo=` a mano. Avviso se il ritardo supera 2 s (FT8 non decodifica più bene).
- **Costo su un PC vecchio (Windows 7, 4 GB, 2 core)**: tutto spento di serie e allocato solo quando si sceglie la sorgente. DLL già caricate oggi (0 MB in più). KiwiSDR: rete 48 kbit/s (audio compresso) - 192 kbit/s (audio) - 384 kbit/s (I/Q 12 kHz), CPU sotto l'1% di un core, RAM 1-2 MB. SpyServer: 48 kS/s int16 = 1,5 Mbit/s, 192 kS/s = 6 Mbit/s (3 in uint8), CPU 1-3% di un core (la decimazione verso 12 kHz c'è già), RAM 2-4 MB. Sopra 96 kS/s solo in rete locale.
- **Rischi**: i server pubblici KiwiSDR hanno 4-8 posti e limiti di tempo (va gestito il rifiuto senza tentativi a raffica: al massimo un tentativo ogni 30 s); SpyServer pubblici spesso bloccano la sintonia fuori da un intervallo; TX mai dal SDR remoto (solo ricezione).
- **Domande a IC8TEM (12/12 sera)**: (1) solo ricezione con TX dalla propria radio e SDR remoto che segue la frequenza della radio, oppure frequenza separata; (2) KiwiSDR in I/Q o audio USB già demodulato; (3) campionamento di SpyServer (48, 96 o 192 kS/s); (4) solo indirizzi scritti dall'operatore o anche l'elenco dei server pubblici. **Codice solo dopo le risposte.**
- **Decisione del 12/12 sera: IC8TEM, alla domanda «KiwiSDR in I/Q o audio USB già demodulato?»: «entrambim che vanno nelle loro sessioni, è possibile?» → KiwiSDR in due modi, I/Q a 12 kHz e audio USB compresso, ognuno nella sua sessione (rami `v44-kiwi-iq` e `v44-kiwi-audio` da `v44-spyserver-kiwi`). Le altre tre domande sono rimaste senza risposta: valgono le scelte consigliate (solo ricezione, TX dalla propria radio e SDR remoto che segue la frequenza della radio; SpyServer a 48 kS/s; solo indirizzi scritti dall'operatore, niente elenchi scaricati). Domanda 1, IC8TEM: «spesso parliamo di ricevitori. solo adalm, anan, thetis sono sdr anche in trasmissione» → KiwiSDR e SpyServer solo ricezione, la TX resta sempre alla radio dell'operatore (la trasmissione via SDR riguarda solo ADALM-Pluto, ANAN/Thetis, non questa voce).** I due modi del KiwiSDR stanno in file diversi (`Audio/NbmKiwiIq*` e `Audio/NbmKiwiAudio*`); le righe comuni (registrazione del motore, Sources.cmake, dialogo, traduzioni) si uniscono a mano; chi viene unito per secondo riusa il codice websocket dell'altro.

## Voce 397 (12/12 sera): CPU e RAM, gruppi C e D dello studio (C1-C4, D1, D3 già nella 1.10.0)

C1, C2, C3, C4, D1 e D3 sono entrati nella 1.10.0 (ramo v390-cpu-ram-studio ab4939ee5, IC8TEM nella sessione dello studio: «proponi una compilazione, non fare exe, e manda alla generale per 1.10.0»). Restano per dopo la 1.10.0 C5-C10, D2, D4, D5, D6.

IC8TEM, alle 4 domande: «Decodifica più leggera, Timer inutili, Meno RAM». Voci C1-C10 (ALL.TXT aperto una volta, `beginEditBlock` in DisplayText, «Ignora oggi» e Caccia senza rileggere il log, piccoli costi per riga, un solo giro di `nbmRefreshMockup`, fotografia delle opzioni a 60 s, misura dei soli processi di NBMODES, cascata ad anello e ferma se non si vede, timer spenti quando non servono) e D1-D6 (indice CALL3 dei modi MS liberato in FT8, indici di WorkedBefore dimezzati, Inter-Medium e `wsjtx_it.qm` caricati una volta, ALLCALL7 solo quando serve, indice dell'ADIF per Call Info, tetto alle cache nominativo → locatore). Tabella con file, risparmio e rischio in `memoria/studio-cpu-ram-12dic.md`. E1 (registro verboso svuotato una volta al secondo) ed E2 (CAT a 500 ms solo in TX) escluse per ora. Misurare prima e dopo su un PC lento simulato (2 core), ramo `v397-…`, mai durante le prove in aria.

## Voce 398 (12/12 sera): sottoprofili con file di log e Club Log/LoTW propri, per dopo la 1.10.0

IC8TEM: «Solo nominativo e locatore, Anche il file di log, Anche Club Log/LoTW». Nella 1.10.0 il profilo cambia solo nominativo e locatore. Dopo: ogni profilo può avere il suo file ADIF (per esempio il /P separato da casa) e il suo invio a Club Log (account o nominativo) e LoTW (stazione di TQSL). La configurazione di WSJT-X resta unica (decisione «poi la configurazione profilo di wsjtx io vorrei fosse unica sempre»): i campi nuovi vanno nel gruppo NBM/SubProfiles, vuoti = come oggi. Attenzione: QSO in coda per Club Log e caricamenti LoTW vanno legati al profilo del QSO, non a quello attivo.
## Voce 323 (12/12 sera): vista MSHV con lo spettro sopra e sotto Attività di banda a tutta altezza (nella 1.10.0: IC8TEM 12/12 23:00 «ok vorrei anche 397 323 380 381 46 48»)

IC8TEM, con la schermata della vista normale a 1024x768 (Attività di banda a tutta altezza a sinistra con 31 righe, scheda a destra): «una del genere con lo spettro di mshv sopra non ce la fai a produrla?»; poi «Sì, comincia». Ramo `v323-mshv-spettro-sopra` da rel1100 (0e5f27a44), cartella `src-v320`; da non unire per la 1.10.0.
- Nella vista MSHV oggi la disposizione è sempre la classica (decodifiche sopra la scheda, 4-5 righe a 1024x768). Da fare: sotto lo spettro/display MS, Attività di banda a tutta altezza a sinistra e a destra Messaggi Tx (Frequenza RX) con la scheda sotto, se entra in larghezza; altrimenti la classica di adesso.
- Non perdere le correzioni già fatte in nbmApplyMshvLayout, nbmMshvMsSide e nbmSetCardCompact (c3dac925e: JTDX con Tx1-Tx6 a 3 righe, minimi all'uscita dalla MSHV) e la MSHV ridisegnata da IC8TEM (v335).
- Prove: foto con 33 decodifiche in Courier New 10 a 1366x768 e 1024x768, it/en/de, MSK144 e FT8, nessun taglio («tagliati: nessuno»).
- **FATTA il 12/12** (vedi REQUISITI): resta da provare in aria e da far vedere a IC8TEM; non unita.

## Voci 392, 393, 394 (12/12): funzioni di JTSkimmer (VE3NEA) scelte da IC8TEM, per dopo la 1.10.0

IC8TEM: «studio per implementare le funzioni di jtskimmer di ve3nea», poi la scelta «1 2 3». Studio con 2 verifiche avversarie in `memoria/studio-jtskimmer-funzioni.md` (sezione «Scelta di IC8TEM»). Si parte dopo la pubblicazione della 1.10.0, un ramo `vNNN-…` per voce, mai durante le prove in aria. JTSkimmer è GPL-3.0 in C#: si prendono le idee riscritte in C++; se si traduce codice va conservata la nota «Copyright © 2024 Alex Shovkoplyas VE3NEA». Le voci 380 e 381 restano a parte (sono la base di F5/F7/F13).
- **Voce 392, le facili (circa 5-8 giorni):** F20 pausa delle decodifiche SDR durante la TX (accesa di serie solo se serve; JTSkimmer la tiene spenta e ferma tutto), allarmi DXCC/Ricercati sulle righe della banda larga, F14 colori e colonne della banda larga, F2 correzione ppm dell'SDR (fattore 10⁻⁶; non applicarla due volte con rtl_tcp), F4 cursore della soglia del blanker.
- **Voce 393, per altri programmi (circa 4-5 giorni):** F17 server cluster interno (TCP, porta di serie 7310), F16 UDP delle righe della banda larga (porta 7311), F15 file ALL_WIDE.TXT.
- **Voce 394, EME e 6 m (circa 6-8 giorni):** F19 uscita I/Q in formato Linrad verso QMAP/MAP65 (coniugato e segno alternato per QMAP, buffer da 512, `userx_no=-1`; aggancio fuori dal thread col mutex), F6 MSK144/Q65/JT65 sui canali larghi (sottomodi Q65 per periodo, MSK144 a blocchi da 15 s). Misurare la CPU sui PC a 2 core prima di accenderla di serie.

## Voce 390 (12/12): studio CPU e RAM sulla 1.10.0 (per la versione dopo la 1.10.0)

IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e RAM, senza distruggere le prestazioni dell'intero programma».

Studio con misure sull'eseguibile 1.10.0 (FT8, FT4, MSK144, FSK441, Q65; vista normale e compatta; corsa di 45 minuti) e sul registro dell'operatore (copia), con revisione avversaria. Nessun codice cambiato. Tabella completa: `NBMODES-build/memoria/studio-cpu-ram-12dic.md`. Da scegliere con IC8TEM; in ordine:
- **Decodifiche identiche:**
  - A1: database dei nominativi della fase tardiva (`QSet<QString>` di 1,32 M voci, `widgets/mainwindow_late.cpp:476-493`) sostituito da un vettore di hash. Risparmio −120 MB di RAM vera: nel registro il programma passa da 280 a 413 MB quando lo carica.
  - A2: lavori periodici della GUI, tutti insieme (barra del periodo 5 volte/s, `displayDialFrequency` con unpolish/polish ogni secondo, orologio e riga «periodo» senza misura fissa, pillole delle bande ogni 500 ms). Valgono 50-70% della CPU della GUI a riposo.
  - A3/A4/A6: picchi di CALL3 (`nbmVerifyCall3`, via completa di G7, reserve di `Call3Index`), da 35 a 165 MB.
  - A5: TLS di 2,5 MB per thread nella sottrazione ft8var.
  - A7: ricampionamento 11025 di MSHV fuori dalla GUI.
  - A8: `.rodata` di ICU in sola lettura (−31,6 MB di impegnata).
  - A9-A13: impegnata (d2, DecoderMs, .bss Fortran, motori MSHV non liberati).
  - A14: storico dei pannelli più corto sui PC fino a 4 GB (`widgets/displaytext.cpp:161`, oggi 5000 righe). Nella corsa di 45 minuti la GUI cresce in modo lineare (+21 MB di RAM vera, +16 MB di impegnata); da misurare per 2-3 ore prima di decidere.
- **Cambiano una funzione (decide IC8TEM):**
  - B1: motore dei caratteri FreeType (−60% dei campioni attivi della GUI, aspetto un po' diverso).
  - B2: motore MSHV della fase tardiva sui PC a 2 core (0,02 righe nuove a periodo per 1,6 s di CPU su i7).
  - B3: fase tardiva saltata nei periodi trasmessi.
  - B4: `mskrtd` fermo in TX.
  - B5: difetto dei clic MSK144 mandati a MSHV a 11025 Hz invece di 12000.
  - B6: ping automatici MSK144 più leggeri.
- **Restano aperti come prima:** #17, #22, indici del logbook, motore della fase tardiva al cambio FT8↔FT4.
- **Fatti sul ramo `v390-cpu-ram-studio`:** A1, A2, B1, B5 (scelti da IC8TEM).
- **Secondo giro (12/12 sera, IC8TEM: «cerca altri miglioramenti possibili»):** tabella in fondo allo stesso file di studio. È uno studio sul codice con revisione avversaria, senza misure nuove.
  - C1: ALL.TXT aperto e chiuso a ogni riga decodificata (`widgets/mainwindow.cpp:18440`).
  - C2: `DisplayText::insertText` senza edit block.
  - C3: «Ignora oggi» con regex su tutto wsjtx.log per riga CQ (`mainwindow.cpp:9326`).
  - C4: in Caccia, `txLog.contains` prima della politica.
  - C5-C10: piccoli costi per riga, `nbmRefreshMockup` 2 volte ogni 2 s, fotografia delle opzioni, `measureProcesses`, cascata, timer inutili.
  - D1: indice a priori MS (20 MB) mai liberato.
  - D2-D6: indici WorkedBefore, Inter-Medium e `.qm` doppio, ALLCALL7, Call Info, cache dei locatori.
  - E1: registro verboso svuotato a ogni riga (decide IC8TEM).
  - E2: Hamlib a 500 ms anche in ricezione (decide IC8TEM).

## Voce 381 (12/12 sera): sorgente SDR TCI visibile a chi la usa (IW2DNI, SunSDR), per la versione dopo la 1.10.0

IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: se attiva la sorgente sdr in ricezione, come fa ad accorgersi che sta realmente ricevendo la seconda fonte? c'è uno spettro che può vedere?». Studio sul codice con 2 verifiche avversarie. Nella 1.10.0 corretti solo l'avviso «Nessun audio» (sorgente giusta, «dalla l'SDR») e l'avviso quando «Ricevi dall'SDR» non ha effetto con l'audio TCI. Resta da fare:
1. Spia del flusso I/Q nel riquadro Stato (riga «SDR»: motore, kS/s, centro dal dds, campioni arrivati, stato della correzione): oggi `sdrStatus` non è collegato e `status` → `showStatusMessage` è commentato (`Audio/NbmSdrInput.cpp:508-509`, `widgets/mainwindow.cpp:992`); `streamHealth` arriva solo alla finestra Ascolto a banda larga HF (`widgets/mainwindow_nbmlayout.cpp:4618-4620`). La riga «SDR TCI I/Q …: centro … MHz» esce prima del dds e mostra il centro della finestra (28 MHz di serie): scriverla di nuovo quando arriva il dds.
2. Doppio ascolto: il popup 7 promette «S, R o S+R» ma a video c'è solo la « S» (`widgets/mainwindow_nbmlayout.cpp:15336-15338`, 15229-15241): contatore «S+R n · solo S m» visibile, oppure testo del popup corretto (attenzione: cambia la stringa in 19 lingue). L'abbinamento S+R guarda solo il testo entro 2 minuti, non il periodo (nasconde «solo S» vere).
3. Display MS del secondo canale: se chiuso non si riapre fino al riavvio (manca la voce di menu; `NBM/PingDisplay2Geometry` letto ma mai salvato).
4. Spettro: in HF nessuno spettro/cascata dell'I/Q né del secondo canale (FT8/FT4 alla stessa frequenza). Valutare una cascata piccola del secondo canale o della banda larga (costo CPU sui PC vecchi!). La vista larga QO-100 resta vuota senza errore con l'audio TCI o col doppio ascolto (`nbmQo100SdrRx` non guarda `m_tci_audio`).
5. Errore di apertura dell'SDR mostrato come «Errore nell'ingresso audio … riavvia da solo la scheda audio ogni 5 s» (non vero con l'SDR; testo non tradotto in inglese) (`Audio/NbmSdrTci.cpp:33-35`, `widgets/mainwindow_show_messages.cpp:18-19`); il segnale `error` dell'SDR invalida anche la scheda audio vera (`widgets/mainwindow.cpp:991`, `Configuration.cpp:2156-2159`).
6. Registro: col doppio ascolto scrive «SDR: configurazione spenta» anche se il secondo canale gira; il secondo canale tace senza dirlo nei modi diversi da MSK144/FT8/FT4 (`widgets/mainwindow_nbmlayout.cpp:15213`).
- Consiglio per IW2DNI già oggi: Strumenti › Ascolto a banda larga HF (SDR) (avvisi gialli sul flusso), « S» in Attività di banda, `localhost:40001#2` per il secondo ricevitore, righe «TCI I/Q: connesso» e «Doppio ascolto: periodo …» nel registro.
- **13/12 notte, FATTI 1, 2, 3, 5, 6** (IC8TEM: «ok vorrei anche 397 323 380 381 46 48, possibile compilare stanotte?»), ramo `claude/v381-tci-visibile-c47ce1` da stage1100 eeca70b5e, niente push:
  - c8b85f087 punti 1 e 5: riga «SDR» nel riquadro Stato (solo con l'SDR aperto): motore, uso (audio di ricezione / doppio ascolto / secondo canale / banda larga), kS/s e centro in RF, campioni al secondo, stato della correzione TCI; pallino verde/giallo/rosso (`widgets/nbm_sdr_status.hpp`, prova `test_nbm_sdr_status` 9/9). Riga del registro col centro «della finestra, in attesa del dds» e riscritta quando arriva il dds. Errori dell'SDR col segnale `sdrError`: riquadro «Errore della sorgente SDR», niente «riavvia la scheda audio», scheda audio vera non piu' invalidata; messaggi dei motori file, scheda I/Q e TCI in inglese con traduzione.
  - abb8e242f punti 6 e 2: registro «spenta per la ricezione principale, I/Q acceso per …»; doppio ascolto nei modi non gestiti detto nel registro e nella riga SDR; contatore «S+R n · solo S m» nella riga SDR (testo del popup 7 non cambiato, 19 lingue).
  - 13d163f68 punto 3: Vista › «Display MS, secondo canale» (riapre o crea), posizione salvata alla chiusura e all'uscita.
  - Revisione avversaria (2 agenti), corretti: sottomenu Vista › QSY sparito per un commento messo nella lista di place(); riga rossa «non aperto» che restava dopo aver smesso di usare l'SDR; riga rossa in ogni TX col SunSDR (ora gialla «in trasmissione»); prima misura assurda subito dopo l'apertura; kS/s interi (la griglia non si rifa' ogni 2 s); menu che riapriva il display col doppio ascolto; display del secondo canale alimentato solo se aperto e non col doppio ascolto; avviso del modo non gestito riscritto dopo una configurazione nuova; errori «motore assente»/«48 kHz» anche nel registro. Prova `test_nbm_sdr_status` 10/10.
  - Rimasti per dopo (c'erano gia'): col doppio ascolto un cambio diretto FT8↔FT4/MSK144 manda il pezzo di periodo del modo vecchio al decoder col modo nuovo; la posizione del display MS principale (NBM/PingDisplayGeometry) e' letta ma mai salvata; messaggi d'errore di ExtIO, Icom, SDRplay e rtl_tcp ancora in italiano (FATTO il 16/12, ramo `v381b-errori-motori` da rel1100 fd9ff586d: i 18 messaggi di ExtIO, Icom D3XX e SDRplay passano da QCoreApplication::translate nel contesto nbm::SdrAudioInput, inglese nel codice e italiano nel .ts; rtl_tcp era gia' tradotto).
  - **Punto 4 NON fatto, resta per dopo**: una cascata del secondo canale o della banda larga e' un widget nuovo (FFT del canale a 12 kHz e disegno di una QImage che scorre) da misurare sui PC vecchi prima di accenderlo, non da fare di notte senza misure; la vista larga QO-100 vuota senza avviso con l'audio TCI o il doppio ascolto (`nbmQo100SdrRx` non guarda `m_tci_audio`) va con lo stesso lavoro. Intanto la riga SDR dice se l'I/Q arriva davvero.
  - Da provare in aria (IW2DNI, SunSDR TCI): riga SDR verde con «arrivano 192,0 kS/s» e centro uguale al DDS del SunSDR; col doppio ascolto in FT8 il contatore S+R/solo S che cresce; Vista › Display MS, secondo canale dopo averlo chiuso. Non toccati: pump(), rebuildForRate, `Audio/NbmTciIq.cpp`, `lib/nbm_iqchan.cpp` (voce 380).
## Voce 391 (12/12): numeri diversi per LDPC e superldpc in FT8, FT4, MSK144, poi «motore sensibile» (terzo motore, spento di serie)

IC8TEM: «studia se numeri diversi applicati a ldpc o superldpc permettano comunque la decodifica del ft8, del ft4, del msk144: chiaramente se si riesca ad ottenere qualcosa di incrementale, non di decrementale rispetto all'attuale». Poi: «completa la compilazione, non fare exe, e manda alla generale per 1.10.0». Poi: «mi raccomando non voglio perdere lo status attuale. con nuovi parametri ldpc voglio un sistema alternativo ai due motori attuali».
Ramo `claude/v391-ldpc-parametri-6942c5` (anche `v391-ldpc-parametri`), non unito, niente push. Resoconto e tabelle: `NBMODES-build/memoria/studio-ldpc-parametri.md`; banco fuori dal repository in `NBMODES-build/bench-v391`.
- **Di serie non cambia nulla.** Il cambio FT4 `maxosd=3` di stamattina (0ed1c8e34) è tolto dal funzionamento di serie e spostato nel motore sensibile. A motore spento FT8 e FT4 danno righe identiche alla 1.10.0 (verificato riga per riga su set sintetici e 50 periodi veri).
- **Fatto: «Motore sensibile (sperimentale)»**, voce del menu Decodifica, spento di serie (`NBM/SensitiveEngine`). Riprova solo ciò che originale e superldpc non hanno decodificato; le sue righe escono con «?» (grigie, come le decodifiche incerte).
  - FT8 (decoder multithread, superldpc in modo 2 che è il predefinito): nell'ultimo giro di sottrazione, dopo che BP, OSD e superldpc falliscono, superldpc col preset sensibile (norder 6). Il risultato si tiene da parte e si usa solo se alla fine nessun decoder (anche SD/FT8S) ha trovato il segnale. Solo nella decodifica finale, non in quelle anticipate.
  - FT4: un giro in più dopo quelli normali, con la sola terza passata OSD fuori dalla finestra RX.
  - Si spegne da solo se «Adatta il decoder alla potenza del PC» ha già dovuto alleggerire il decoder.
  - Banco: FT8 50 periodi veri +3 righe (1 confermata in aria, 2 con nominativi noti), nessuna persa, nessuna sospetta, CPU circa +4%; set sintetici A/B/DN e rumore: identici. FT4: +5 su 966 (sintetici), +4 su 1222 (banda affollata sintetica), nessuna persa, nessuna falsa nuova, rumore 0; CPU FT4 circa +45% a motore acceso.
  - Provate e scartate per il motore: preset sensibile in tutti i giri (+7 ma 2 righe perse su 50 periodi veri), superldpc nei giri prima (anticipa righe che il decoder trova dopo la sottrazione e le segna «?» a torto).
- **MSK144: resta com'è, anche nel motore sensibile.** OSD dopo il BP: false sui ping veri. BP 30 iterazioni: +3 sintetiche, nessuna falsa (rumore e 257 ping veri), nessuna riga vera in più: troppo poco per un motore a parte.
- **FT8, numeri di serie: niente da cambiare.** BP 50 iterazioni: identico. OSD ordine 2 sempre: CPU ×4,5 e una falsa. superldpc preset 4: perde 9 righe vere. Scala LLR 3,00-3,20: più vere ma anche false nuove. superldpc spento: −42 righe su 2001 (conferma che serve).
- Limiti noti: una riga «?» alimenta come le altre lo storico del periodo (suggerimenti per SD nel periodo dopo, storico AP); in modo superldpc 0 o 1 il motore FT8 non fa nulla; MSK144 non c'entra.
- **Correzioni dopo la revisione della sera (ramo `claude/v391b-motore-sensibile-fix`, da rel1100 e09ff07cd)**: la soglia delle decodifiche anticipate era nzhsym<50 ma la finale FT8 arriva a 49 con «Inizio decodifica» di serie, quindi in aria il motore FT8 non partiva mai: ora <48 (come il bit 25). Il «go to 2» di iqso=4 (suggerimento del periodo) e i 26 «return» dei filtri di sync buttavano la parola tenuta da parte: ora passano dalla ripetizione (label 7392). Il banco su file non passava da quella soglia (usa Inizio 3, finale 49, motore acceso da NBM_SENS), quindi le misure restano valide. Verifica contro un decoder compilato da e09ff07cd: motore spento identico riga per riga (A, f4all, 49 e 148 periodi veri); acceso +3 righe su 49 periodi e +5 su 148, nessuna persa, nessuna sospetta; tempo per periodo su 2 core: CPU media 6,06 s contro 6,01 s, periodo peggiore +1,5 s al massimo. Effetto visto: una riga «?» entra nello storico, e minuti dopo la stessa stazione può uscire come riga normale invece che con «a1».
- Da provare in aria: acceso il motore, FT8 e FT4 in banda affollata: le righe «?» devono essere poche e sensate, nessuna riga senza «?» deve sparire, la decodifica deve restare nel periodo sui PC lenti.

## Voce 380 (12/12 sera): TCI I/Q a 96 kHz, idee da JTSkimmer di VE3NEA (per la versione dopo la 1.10.0)

**Resta (16/12, dopo l'unione dei punti 3 e 4, 29e1712c1):** `nbmSecondChannel` in `widgets/mainwindow_nbmlayout.cpp` assegna ancora il blocco intero al periodo (da fare quando il file è libero, dopo la fila del layout); prova FT8 a 96k dal finto server TCI fino al decoder; prova in aria in sola ricezione. La sessione della 380 è archiviata: lo riprende la generale o una sessione nuova.

IC8TEM: «per trattare il discorso di tci a 96khz: puoi usare jtskimmer come spunto di codifica di compilazione?». Studio con revisione avversaria (4 verifiche), nessun codice scritto.
- JTSkimmer (github.com/VE3NEA/JTSkimmer): GPL-3.0 (solo v3, senza «or later»), C# su .NET 7 (non gira su Windows 7), nessun TCI (solo Airspy, RTL-SDR, SDRplay), un processo jt9.exe per canale. Si prendono solo le idee, riscritte in C++; se si traduce codice va conservata la nota «Copyright © 2024 Alex Shovkoplyas VE3NEA». Niente liquid-dsp (dipendenza nuova); FFTW c'è già.
- Da fare, in ordine:
  1. Uscita diretta a 12 kHz per secondo canale e canali larghi (oggi stadio 2 a 48 kHz e poi 1 campione su 4 senza filtro: `lib/nbm_iqchan.cpp:108-126`, `Audio/NbmSdrInput.cpp:641-664`). Con il TCI fs1 è sempre 24 kHz: decimazione intera per 2 con un filtro che faccia anche da SSB (come lo Slicer di JTSkimmer) e passa-basso più stretto, se no il ripiegamento 6-6,3 kHz resta. Risparmio circa 1/2 a 96k, 1/3 a 192k (la frequenza di serie).
  2. `TciIqClient::sendStart` chiede `opt_.rate` invece della frequenza adottata `rate_` (`Audio/NbmTciIq.cpp:465-470`); arrotondamento muto 768k/2M → 384k (`Audio/NbmSdrTci.cpp:42`): avviso. Il reinvio di iq_samplerate è voluto (`test_nbm_tci_iq.cpp:349`).
  3. Canalizzazione fuori da `m_audioThread` (HighPriority, porta anche Modulator e uscita TX: `widgets/mainwindow.cpp:900-904`): un solo thread a priorità normale per tutti i canali, coda corta che scarta solo i blocchi più vecchi (JTSkimmer li butta tutti). La spia «canalizzazione lenta» (`Audio/NbmSdrInput.cpp:442`) non conta il secondo canale.
  4. Decimazione comune 192→96 una volta sola prima dei canali (con «Riempi» 11-15 canali: circa 5-8% di un core a 2 GHz).
  5. Orario del periodo preso all'arrivo del blocco I/Q, non all'uscita del segnale (`Audio/NbmSdrInput.cpp:660-666`).
  6. Avviso a 96k: banda utile solo ±45,5 kHz attorno al DDS e il TCI non sposta il centro (`widgets/NbmWideModes.hpp:143-146`).
- **Fatti il 13/12 notte per la 1.10.0** (ramo `claude/v380-tci-iq-130994`, da stage1100 eeca70b5e; IC8TEM il 12/12 alle 23: «ok vorrei anche 397 323 380 381 46 48, possibile compilare stanotte?»):
  - punto 2: `sendStart` chiede `askRate_`: quella scelta a ogni connessione nuova, quella del server solo se sulla stessa connessione la rifiuta per oltre 2 s (i primi pacchetti alla frequenza vecchia non contano; solo le 4 frequenze del TCI); `tciiq::roundRate` e avviso nel registro e nella finestra Sorgente SDR quando 768k/2M diventano 384k;
  - punto 6: nota nella finestra Sorgente SDR (col TCI il centro è il DDS; a 96000 S/s i dial da 48,0 kHz sotto a 43,0 kHz sopra il DDS) e consiglio «sposta il DDS dalla radio» nel riquadro dei canali fuori banda;
  - punto 5: ora del periodo = arrivo dell'ultimo blocco I/Q (`iqArrivalMs_`), presa nello stesso giro di mutex dei campioni; nelle corsie larghe il blocco a cavallo di due periodi si taglia al confine (`laneAddTimed`); il secondo canale (`nbmSecondChannel`) assegna ancora il blocco intero (dopo la 1.10.0);
  - punto 1: `IqChannel::OutRate12`, uscita diretta a 12 kHz per secondo canale e canali larghi (96 coefficienti, una fase col TCI), tabella dello stadio 2 in comune fra i canali. Misure (test_nbm_wide_modes, PC di sviluppo, 20 s di I/Q per canale): 96k 139,7 → 71,9 ms (51%), 192k 168,6 → 105,8 ms (63%); ripiegamento 6150 → 5850 Hz da −60,1 a −78,9 dB; immagine dell'altra banda laterale (500 Hz sotto il dial) da −19,3 a −48,3 dB; banda piatta fino a 4500 Hz (prima −1,5 dB).
  - Revisione avversaria (2 agenti): nessun difetto grave; corretti la frequenza adottata richiesta anche alle connessioni nuove e dopo pacchetti passeggeri, il consiglio «alza il campionamento» a 384000, la banda utile scritta simmetrica, il taglio del blocco al confine di periodo, il passo dello stadio 2 arrotondato con una fase, l'ora d'arrivo mai all'indietro; prova con due canali vivi insieme.
  - Prove: test_nbm_tci_iq 24/24, test_nbm_wide_modes 22/22 (compilati da soli); test_nbm_tci_wide anche a 96000 (vedi i risultati della build).
- **Fatti il 16/12 i punti 3 e 4** (ramo `claude/v380b-canalizzazione` da rel1100 fd9ff586d; sessione generale: «Se hai lavoro rimasto che non tocca i file occupati, VAI»), niente push:
  - punto 3: secondo canale, canali larghi e uscita I/Q in un `std::thread` a priorità normale (`sideLoop`); nel thread del motore (col TCI `m_audioThread`, HighPriority, con Modulator e uscita TX) restano anello QO-100, noise blanker e canale principale. Coda corta (mezzo secondo di I/Q, al massimo 1M campioni): con la coda piena si scartano i blocchi più vecchi e diventano silenzio (i tempi del periodo restano giusti); i blocchi della frequenza di campionamento vecchia si buttano, quelli del centro vecchio diventano silenzio. Lucchetti: `chanMutex_` per i canali secondari, `outMutex_` per i campioni pronti, mai `mutex_` nel thread secondario e `chanMutex_` un canale alla volta (due revisioni avversarie: applyDial, anche ogni 250 ms col QO-100, gira nel thread dell'audio TX e aspetta al massimo un canale). Spia ogni 30 s nel registro: «canali secondari lenti» oltre il 70% del tempo reale e campioni scartati;
  - punto 4: `IqDecimator` (`lib/nbm_iqchan.cpp`), passi a mezza banda da 47 coefficienti per 2^k una volta sola prima dei canali larghi; si accende da 4 canali in su, solo se tutti stanno in ±`usableHalf` (±36,8 kHz dopo 192→96k), fino a 48 kHz, con 2 kHz di margine per salire di un passo. Misure (test_nbm_wide_modes, PC di sviluppo, 10 s di I/Q a 192 kHz): 12 canali 757 → 564 ms (75%), 4 canali 231 → 186 ms (81%); stesso livello del tono (±0,2 dB) anche a due passi da 384k; un segnale a +65 kHz ripiegato sul canale a −31 kHz a −80,5 dB;
  - prove: test_nbm_wide_modes 24/24 (compilato da solo), test_nbm_tci_wide con le righe 48000, 96000, 96000 col server a 48000 e la prova nuova `wideCommonDecimation` (risultati della build in fondo al messaggio alla sessione generale);
  - resta: il secondo canale in `widgets/mainwindow_nbmlayout.cpp` (`nbmSecondChannel`, file occupato il 16/12) assegna ancora il blocco intero al periodo; FT8 vero a 96k dal finto server TCI fino al decoder; prova in sola ricezione con la radio vera (IC8TEM).
- Già fatto, non rifare: salto dei periodi se il decoder dei canali larghi è indietro (`widgets/NbmWideWatch.cpp:417-438`, «periods skipped: too many channels for this PC»).
- Prove: `test_nbm_tci_wide` anche a 96000 (oggi 48000), `test_nbm_tci_iq`, FT8 vero a 96k dal finto server TCI fino al decoder; misura di CPU per canale prima e dopo. Stima 3-5 giorni, più una prova in sola ricezione con la radio vera (IC8TEM).

## Voce 300 (11/12 sera): QO-100 con up-converter, log a 13cm e «split libero» (IT9FTP)

Ramo `v300-sat-split` (da `rel190`), cartella `src-v300`; non unito, niente push. Dettagli e frase del tester in REQUISITI («Lunga, FATTA il 11/12 (voce 300)»).
- Fatto: log QO-100 giusto anche con la coppia spenta (dial sulla discesa o sulla salita), con «già lavorato» sulla 13cm; casella «Split libero» in Strumenti › Crossband RX/TX (radio solo per il PTT, Rig «None» + DTR/RTS o VOX, Split operation «None»). Prova `test_nbm_crossband` 11/11; i file toccati compilano (-fsyntax-only con -Werror); compilazione completa e ctest non fatti (c'era un'altra build in corso).
- Da fare / da provare:
  - prova in aria di IT9FTP (Rig «None», PTT DTR/RTS, coppia QO-100 FT8 in split libero, «OK e vai alla frequenza RX»), poi ADIF caricato su LoTW;
  - (fatto, revisione di rel1100) in split libero con una radio via CAT (non «None») ora la TX è rifiutata con avviso che chiede Rig «None»: il programma spegneva lo split della radio (sync_transceiver -> RIG_SPLIT_OFF) e la TX andava sul VFO di RX, fuori trasponder. Prova `free_split_cat_rig`;
  - manuale it/en: paragrafo QO-100 con up-converter e split libero.

## Voce 156 (10/12 sera): richieste di IK0NHT (ramo `v156-ik0nht`, cartella `src-v156`)

Richieste arrivate via WhatsApp il 10/12, nessun registro verboso di IK0NHT disponibile.
- **Brevi, FATTE nella voce 156** (vedi REQUISITI): scheda «Filtri» senza doppioni; frequenza col dito (metà alta = su, metà bassa = giù, clic accanto = si scrive); frequenza e orologio 24 -> 18 pt, TX 15/45 13 -> 11 pt; doppio clic: «CQ DX HC1MD/2» (testo libero) ora si chiama e, quando Abilita TX non si accende, registro e barra di stato dicono il perché. Il doppio clic sulle righe con `<HC1MD/2>` nelle prove a programma avviato abilita sempre la TX (anche con la Multi Answer): per il caso di IK0NHT serve il suo registro verboso (riga «DOPPIO CLIC su ...: Abilita TX non attivata, ...»). Nella sua foto la versione era la 1.6.0.
- **Lunga, altezza delle decodifiche** (IK0NHT, vocali del 10/12: «la parte bassa ... non è riducibile in altezza», «si vedono pochissime stazioni»): foto della voce 156 a 1366x768, vista normale classica: Attività di banda e Frequenza RX alte ~80 px, la scheda dei comandi ~420 px. Proposta: un divisore verticale fra i pannelli delle decodifiche e la scheda dei comandi (la scheda ha già la barra di scorrimento), memorizzato per vista. Tocca tutte le viste e il calcolo «non entra»: da decidere con IC8TEM. Vista JTDX: «Attività di banda a tutta altezza» nelle foto attuali entra già a 1024x768 (i 51/79 px di IK0NHT erano con la 1.6.0); il W&P della vista JTDX lo fa la voce 162 (`v162-jtdx-plancia`): non toccare il blocco basso senza avvisarla.
- **Lunga, da diagnosticare col registro:** avviso «La radio non ha accettato via CAT la frequenza di trasmissione (split)» (14,072 con dial 14,074, e anche in 80 m). IK0NHT: «su jtdx non ho mai avuto questo problema». Serve il suo `NBMODES-verbose.log` attorno all'avviso (righe CAT, split Rig/Fake It, modello della radio).
- Solo informazioni: TO9W in 80 m ricevuto meglio che con JTDX; 9Y4MD in 10 m decodificato da NBMODES e non da JTDX.
- **11/12, nuove (ramo `ik0nht-110`):** fatta «poi attendi il DX» dopo la voce 250 (vedi REQUISITI). **Errori di controllo rig, DIAGNOSTICATI il 12/12** col registro di IK0NHT (10-11/12): l'unico errore vero è del 10/12 alle 21:37:12 UTC. Il programma CAT esterno su 127.0.0.1:4533 (Hamlib NET rigctl) smette di rispondere e poi rifiuta la connessione (errore 10061: nessun programma in ascolto); verso le 21:41 si ferma anche l'audio di VB-Audio Cable A. NBMODES ferma la TX, riprova ogni 5 s e si ricollega da solo alle 22:21:54 (407 tentativi). Da chiedere a IK0NHT quale programma serve la porta 4533. Da migliorare: il messaggio mostrato («Errore Hamlib: rig_token_lookup called for client») è testo di debug di Hamlib. Il caso split (11/12 05:48:16 UTC) è trattato: frequenza TX non confermata, ora il comando si rimanda (vedi REQUISITI del 12/12).
- **12/12, CAT di IK0NHT tolto dalla 1.10.0 e rifatto per la versione dopo** (ramo `v360-cat-fakeit`, cartella `src-v360`): Fake It che rimette la RX e rinvio della frequenza non confermata (split Rig), con le correzioni dei 9 difetti della seconda revisione (vedi REQUISITI, «RIFATTE il 12/12»). Da unire dopo la 1.10.0 e provare in aria con split Rig e con Fake It.
## Voce 210 (11/12): secondo motore FSK441 «N» e scarto degli impulsi

Ramo `v210-fsk441-n`, 5 commit (con questi documenti), non uniti; le unioni le decide IC8TEM.
- Cosa fa: secondo decoder FSK441 sullo stesso audio di MSHV. Le righe nuove escono con «(N)»; il pulsante «N» e' spento di serie. Lo scarto dei clic corti a larga banda vale per MSHV e N; il pulsante «No impulsi» e' acceso di serie.
- Confronto delle righe:
  - WAV collaudo-v10-fsk441 (5 periodi): MSHV 23, N 11 (tutte doppioni), nuove 0, impulsi scartati 0, ping persi 0;
  - sintetici, 300 periodi: N trova 148 ping contro 93 di MSHV (insieme 174), 6 righe (N) false su 123;
  - impulsi: righe false di MSHV da 12 a 7, nessuna vera persa.
- CPU: N 21 ms per periodo (i7).
- Incroci:
  - v150 tocca decoderms.cpp/.h, NbmMshvEngine e mainwindow_nbmlayout.cpp;
  - v177/178 tocca NbmPingDisplay.*, displaytext.cpp, mainwindow_nbmlayout.cpp e wsjtx_it.ts.
- Da provare in aria: FSK441 con N acceso. Righe (N) in piu' e nessun doppione; registro `FSK441-N periodo ...: righe MSHV x, righe N y (nuove z ...)`. In presenza di disturbi impulsivi, righe `IMPULSO SCARTATO` e nessun ping vero sparito.
- Aperto: le righe (N) non fanno avanzare la sequenza ne' contano come «DX sentito» (scelta di IC8TEM).

## 1.7.2 consegnata (10/12 sera)

- **Release v1.7.2** su GitHub: https://github.com/ic8tem/NBMODES-IC8TEM/releases/tag/v1.7.2, dall etichetta `v1.7.2` (1ec27ba4d, ramo `rel172`).
- Windows: `installer/NBMODES-IC8TEM-1.7.2-windows-x64-setup.exe`, SHA-256 1d4a77849b776acb434d7ae8133d69c75af58f3c99a5a9adc0904cf2130517b3.
- Linux x86_64 (prima volta, non provato su una macchina Linux vera), dal ramo `linux-pacchetti` (58f89bc45 = v1.7.2 + `.github/workflows/nbmodes-linux.yml`, Ubuntu 22.04, Qt 5.15, Hamlib 4.7), copie in `installer/linux-1.7.2/`:
  - `NBMODES-IC8TEM-1.7.2-x86_64.AppImage`, SHA-256 88fec650f400ddf6a9c3bc1fb64c941780c90829f121a15cbb4f99dfccf01467;
  - `nbmodes-ic8tem_1.7.2_amd64.deb`, SHA-256 e0746ce9cf954256573c54f66ff4f48d006c9c02abbbe7aa439ae75ee08e5628.
- Prove: 968, al primo giro 8 rosse, al secondo giro (-j 1) verdi tranne 4. Le 4 (`test_configuration_dialog_layout` e _fusion/_scaled, `test_configuration_udp_destinations`) erano rosse solo perche' `prove-172.sh` esportava `QT_QPA_FONTDIR=C:/Windows/Fonts` a tutto ctest: Helvetica di offscreen ricade sul primo carattere installato (AcadEref di AutoCAD), 'X' ~36 px. Senza la variabile 4/4 verdi (`ctest-172-senza-fontdir.log`); codice delle Impostazioni identico alla 1.7.1. **QT_QPA_FONTDIR solo alle prove che lo dichiarano in CMake, mai in globale.**
- Rami nuovi pronti, non uniti: `v112-ft8-activity` e13cf00cf, `v114-mio-continente` 1df31e9b4, `v118-striscia-istanza` 3b7d8763d.
## Voce 135 (10/12 sera): collaudo in aria RX/TX guidato, build a parte

Ramo `v135-collaudo-in-aria` (da v1.7.2), **non da unire nella versione normale per forza**: il codice sta tutto sotto l’opzione CMake `NBM_COLLAUDO_ARIA` (la build normale compila la finestra ma non la usa). Installatore `NBMODES-COLLAUDO-ARIA-1.7.2-collaudo-aria-windows-x64-setup.exe` (in `installer\`, SHA-256 491ddab1d34004b87ae81c6c7cae8ad8a72445a84f2862e64d0d042b9e99c47e; si installa accanto a NBMODES-IC8TEM, impostazioni e dati suoi). Una finestra, 25 passi per IC-7300 + microHAM USB Interface III (CAT dal router, PTT RTS, audio microHAM, USB-D/DATA MOD ACC; per 40/30/20/15/10 m ricezione FT8, Accorda a bassa e ad alta potenza, QSO facoltativo; FT4 su 40 e 20 m), valutazione automatica ogni 3 s (stato CAT, potenza/ROS/ALC, ALL.TXT, ADIF, livello dei WAV), righe INIZIO/FINE nel registro verboso, «Salva tutto» a finestra aperta, zip per Claude in `DocumentiNBMODES-COLLAUDO-ARIA` (rapporto, registro e ALL.TXT della sessione, WAV, ini senza credenziali, ADIF del collaudo, dati del PC). Non comanda la radio e non trasmette. Prova `test_nbm_air_checkup` 16/16, foto in `NBMODES-build/v135-shots`. Guida: `docs/COLLAUDO-IN-ARIA.md`. Da fare: il collaudo vero di IC8TEM e l’analisi dello zip.

## Dopo la 1.7.0 (9/12 sera): stato per ripartire

**1.7.0 consegnata** alle 15.49: `installer/NBMODES-IC8TEM-1.7.0-windows-x64-setup.exe`, SHA-256 d7adae29aaa5bb60c3c7774a5b12dc18d54b769feeaebde66150a51572311faa, sorgente lavoro-locale e134a447c (con la correzione 13 cm per IU8RYQ). Prove: 220/225; le 5 rosse (frequency_editors, operating_band, displaytext::callsMeStripFitsNarrowView, compact_controls e _scaled) lo erano già prima (virgola italiana, font in offscreen).

**Rami pronti per la prossima versione** (non uniti, niente push):
- `v250-jtdx-rc9` (voci 250-256 e 260, 11/12, da JTDX 2.2.160 rc9; dettagli in `docs/REQUISITI-IC8TEM.md`): ferma TX se il DX non è decodificato per N periodi, pausa se il DX lavora un altro, CQ direzionali, filtri <...>/DXCC sconosciuti/solo CQ-RR73-73, decodifica dentro il filtro RX della radio, buffer dell'audio TX TCI, STATE nell'ADIF, AGC TCI per banda, messaggio QSY. Voce 261 e audio TCI a 12000 Hz: fatte nel ramo `v260-jtdx-resto` (vedi sotto).
- `v260-jtdx-resto` (12/12, da `rel190`, per la 1.10.0): voce 261 (QSO fra due nominativi non standard come MSHV, anche in Multi Answer), voce 262 (Strumenti › Mappa PSK Reporter), audio TCI a 12000 Hz (spento di serie), Best S+P FT4 che salta i CQ direzionali non per me.
- `v162-jtdx-plancia` (voci 162 e 180, 11/12, bozzetto C scelto da IC8TEM): vista JTDX con W&P e DXCC… accanto a SkipTx1 (sotto le coppie se la riga non ci sta, 1024x768), niente colonna a destra (Accorda, Monitor, Bypass, 1 QSO, Risp. B4, Stop a coppie sotto Abilita TX), Vol TX verticale stretto accanto allo S-meter. Foto in `v162-shots/dopo` e, con le decodifiche del WAV FT8 di esempio, in `v162-shots/wav` (1366x768/728, 1440x900: niente righe tagliate, Tx1-Tx6 regolari). Tocca solo widgets/mainwindow_nbmlayout.cpp.
- `v175-ft8-sync8` (voce 175 = ex 144 del piano `docs/memoria/20-commit-10dic.md`, resto della voce 1 «più decodifiche
  deboli»; da non confondere con la Q4 «Multiple FTOL» della tabella D12, 11/12): **un solo cambio in
  `lib/ft8/sync8.f90`**, decoder beta8 a un thread (multithread `ft8var` non toccato).
  - **Difetto**: sync8 ordinava i bin per `red` (finestra stretta del ritardo, DT −0,58…+0,46 s) e ne guardava solo i primi
    1000 (`MAXPRECAND`). Con più di 3125 Hz di banda (la fase tardiva lancia `nbmodes-decoder -8 -d 3` senza `-L/-H`:
    200-4000 Hz = 1217 bin; anche una cascata larga nella decodifica principale) gli ultimi bin non si guardavano mai, e un
    segnale con DT fuori dalla finestra stretta ha `red` basso: il suo candidato della finestra larga (`red2`) si perdeva
    anche se forte. Con `-H 3000` la base li trovava già tutti (A 307 righe come la correzione).
  - **Correzione**: si guardano tutti i bin; per quelli oltre il millesimo (sotto soglia nella finestra stretta, conta solo
    `red2`) la soglia sale da 1,3 a 1,6. Sui candidati in più della passata 1 (insieme A) taglia l'81% di quelli di rumore
    (420 → 79) e tiene 31 veri su 35. Il limite di 1000 candidati resta.
  - **Banco** (fuori dal repository, `NBMODES-build/bench-v175`): decoder `-8 -d 3` legato a 1 core, ricollegato dagli stessi
    oggetti con solo sync8 (o ft8b) cambiato; WAV ft8sim con verità nota (`gen.js` della voce 1): A e B (30+30, semi 7 e 11),
    C (40, seme 23), D (30, seme 31, DT da −0,8 a +0,2 s), E (30, seme 41, del revisore), N (40 di solo rumore), S
    (`samples/FT8/210703_133430.wav`), R (40 registrazioni dell'operatore, lette da una copia poi cancellata: solo conteggi).
  - **Prima → dopo** (righe vere; le false sono quelle di prima, A0 B1 C1 D0 E1): A 303 → 307 (+5 −1), B 294 → 300 (+6),
    C 421 → 431 (+10), D 323 → 327 (+4), E 302 → 309 (+7); totale **1643 → 1674 (+31, +1,9%)**; N 0 false → 0; S 21 righe
    identiche; R 930 → 933 righe. Cascata larga (`-L 100 -H 5000`): C 409 → 430 (+21, +5%), N 0 false. Le righe in più hanno
    tutte DT 0,55-0,79 s (in D −0,73…−0,77 s); tornano anche segnali forti persi (B −7/−12/−13 dB: forti 117 → 120/120).
  - **CPU** (media di 2 giri intercalati, 1 core): A 46,1 → 45,8 s, B 44,5 → 44,6 s, C 61,3 → 62,0 s: **+0,4%**.
    Cascata larga: C 68,0 → 69,3 s (+1,9%), solo rumore 40,9 → 41,9 s (+2,4%).
  - **Diagnosi**: dei segnali decodificabili persi (−18…−22 dB) il 90-95% aveva già un candidato sync8 vicino (A 71 su 75,
    B 79 su 86, C 95 su 106): li perde ft8b, non la ricerca. Tetto «oracolo» (candidati veri iniettati in testa): A +11,
    B +13, C +19. Quelli senza candidato (A 4, B 10, C 11, da −7 a −22 dB) avevano tutti DT tra +0,52 e +0,79 s.
  - **Provate e scartate**: tutti i bin con soglia 1,3 (+2 righe in più, ma CPU +5% di serie e +8,5…+15% con la cascata
    larga); soglia 1,5 (come 1,6, CPU un po' più alta); finestra stretta spostata di +2 passi (A +1, B +4, C +7, ma sulle
    registrazioni perde 3 righe, una a −15 dB con DT −0,6 s); finestra allargata a −13…+17 (+22, ma 1 falsa AP nuova) o
    −13…+15 (+15, perde un −11 dB a DT 0,76 s); DT del candidato corretto di −0,04 s (A −1, B +1); DT interpolato (A −2);
    DT e frequenza interpolati (B +6 ma 1 falsa nuova); ft8b con frequenza interpolata (A −5, 1 falsa); ft8b con 2 prove a
    ±0,25 Hz (A +1, B +5, C −1: rumore).
  - **Revisione avversaria** (agente): nessun difetto Fortran (`indx` fino a NH1, `candidate0` protetto da `k`; i chiamanti
    della deriva ±200 Hz e di SuperFox 500-2500 Hz hanno meno di 1000 bin, quindi invariati); guadagno vero; ha segnalato il
    costo CPU della versione senza soglia (+5-13%), da qui la soglia 1,6.
  - **Da fare da IC8TEM**: collaudo in aria e sul PC vecchio (fase tardiva: righe in più con DT alto, tempo invariato).
- `v174-airscatter-thread` (voce 174 = ex 143 del piano del 10/12, resto della voce 19; 11/12, **non unita**; attenzione: il numero 174 e' anche quello della voce Q65 «RAM a 120/300 s» qui sotto, che dovra' prendere un altro numero e altre cartelle): le finestre di Airscatter per i locatori della tabella KST si calcolano in un thread di lavoro (`nbm::aircraft::GridWindowsJob`, `widgets/NbmAircraftAsync.{hpp,cpp}`): un lotto alla volta in un pool proprio a un thread che scade dopo 10 s (il pool globale resta a decodifica veloce, clic MSK144 e WAV), priorita' bassa, solo copie; la tabella si mostra subito (intanto solo il pallino arancio «aereo sul percorso») e quando il lotto e' pronto si rifa' solo il pallino aereo delle righe di quei locatori (niente secondo giro sul log), e solo se nel frattempo non e' arrivato un giro nuovo. Giro nuovo durante il calcolo: il lotto vecchio si scarta. KST chiusa o Airscatter spento: il lotto si ferma; chiusura del programma: il thread si ferma al locatore dopo. Riga nel registro verboso «finestre KST di N locatori calcolate nel thread di lavoro in X ms». QtTest `test_nbm_aircraft_async` (dati finti): 16 percorsi 0 differenze col calcolo in linea; 150 aerei x 100 locatori: prima 298-317 ms nel thread della finestra (con prefiltro, PC di sviluppo carico da altre compilazioni), ora la richiesta 0 ms; mai due lotti insieme; arresto in 66-731 ms. Revisione avversaria: nessun difetto grave; corretti pool condiviso, righe peggiorate da un lotto di un giro vecchio, doppio giro sul log. **Collaudo a 144 MHz con la KST vera: lo fa IC8TEM.**
- `v182-ms-etichetta-periodo` (voce 182 = voce 139 del piano 20-commit-10dic, «WAV MSK144 col nome del periodo dopo»; i numeri 173, 177 e 181 erano già presi), 11/12: **in sostanza un doppione della voce 96**, più un ritocco piccolo del nome. Il nome del WAV è GIUSTO: sui dati del tester del 9/12 (NBMODES 1.6.0) l'ora di scrittura nel blocco INFO dei WAV (ICRD) è la fine del periodo del nome (161630 → 16:16:59.985Z, 161700 → 16:17:29.973Z); i file sono continui e i loro confini coincidono con le TX di IK8IUQ; `nbm_msk144_bench` decodifica IK8IUQ in tutti i WAV :00 da 161700 a 162300 e in nessun :30, anche proprio negli istanti delle righe «161630 14.7/2.5/13.4», «162030 20.6/7.7», «162130 2.8/29.4»; nel registro le sue decodifiche dal vivo (~25 al minuto) cadono solo nei secondi :00-:29. Sbagliata era l'etichetta della decodifica automatica di fine periodo del display (righe del periodo nuovo con l'ora del vecchio), cioè il guasto di `mskrtd` non rientrante già corretto dalla voce 96 (`40963d21f`, lock comune e stato del tempo reale rimesso), presente in `lavoro-locale` ma non nella 1.6.0 del tester. Ritocco (dalla revisione avversaria): `fastSink` calcolava il nome con l'orologio grezzo del PC, mentre Detector e `nutc0` usano quello corretto (voce 2, fino a ±3 s): con T/R 5 s e PC indietro di oltre ~1,6 s il nome era del periodo prima, e cambiava a metà finestra di salvataggio (due serie di spezzoni dei ping); T/R 10-30 s erano giusti. Ora `nbm::wavPeriodName` (funzione pura in `widgets/NbmPingWav.hpp`, regola di WSJT-X a secondi interi) sull'orologio corretto; vale anche per i WAV corti dei ping. Prove: `test_nbm_ping_wav` (5 casi nuovi: fine periodo, salvataggio in ritardo, T/R 5/10/15/30, mezzanotte UTC, correzione di -2,5 s, stessa regola di WSJT-X su 2 minuti a passi di 0,1 s), `ctest -R 'ping_wav|msk'`. Da fare solo il collaudo in aria della voce 96 (MSK144 senza TX, con una stazione vicina).
- `v171-info-hamqth` (voce 171 = voci 136 + 137 del piano del 10/12, resto della voce 66; attenzione: in questo file il numero 171 e' anche la proposta Q5 di Q65): fumetto Info nominativo sul Nominativo DX della vista compatta (calcolo pigro, log liberato dopo 60 s, nessuna rete in piu') e HamQTH come fonte quando QRZ.com non e' configurato (maschera «Accesso HamQTH…», portachiavi NBMODES-IC8TEM/hamqth, sessione rinnovata). Rete in `widgets/NbmCallInfoOnline.*`, provata con un gestore di rete finto. Da fare: prova con un accesso HamQTH vero (IC8TEM), foto a vista del fumetto (`NBM_CALLINFO_TIP_GRAB`) e della maschera (`NBM_HAMQTHFORM_GRAB`).
- `v180-t1-secondo-giro` (voce 180, 11/12, da lavoro-locale 28040c859, **non unito**): T1 secondo giro, un commit per punto (#9 sotto-decoder MSHV liberati: 0 MB a ciclo invece di +25,8 prenotati/+6,6 veri; #10 parte sicura 6,41 -> 0,86 MB; #11 CALL3 picco 703 -> 596 MB; #12 LoTW 7,29 -> 2,73 MB; #13 stati JTDX 13,06 -> 0,71 MB e picco +21 -> +0,7 MB; #14 -4,84 MB a sorgente; #15 -2,4 MB e 0,213 -> 0,018 ms; #16 0,133 -> 0,038 ms a riga; #19 stili 0,421 -> 0,004 ms/s e NTP a 1 s; #20 -0,95 ms a richiesta; #21 19,38 -> 0,106 ms a periodo). Lasciati: #17 (decisione di IC8TEM e misura sul PC lento), #22, indici di #10, motore della fase tardiva al cambio FT8<->FT4, limite di 10.000 righe in jt65_host_support. Build completa e ctest da finire dopo la 1.9.0 (sospesi alle 12.28); poi misura sul PC vecchio come da piano.
- `v116-wae-ih9` (voce 116 = voce 35, da rel172): WAE con IH9/IG9 (African Italy) e IT9 (Sicily) sul cty.dat vero del programma. `AD1CCty` era gia' giusto; corretto «Info nominativo», che con le entita' WAE accese scriveva «Italy — nuovo» per IH9 in 20 m con l'Italia gia' lavorata in 20 m (nome DXCC, «nuovo» WAE): ora una sola scelta, `LogBook::entity_view()`. Ricercati/DXpedition accettano anche il nome WAE fra virgolette. Prova `test_nbm_wae_ih9` 6/6 (log finto, WAE spente e accese: colori DXCC/DXCCBand, avviso ATNO/nuovo sulla banda che resta DXCC, Info nominativo; controprova: senza la correzione fallisce), test_ad1c_cty 81/81, test_nbm_dxcc_alert 13/13, test_nbm_callinfo 11/11. Non provato a vista (exe non compilato, solo le prove a -j 1); ctest completo non lanciato.
- `v113-rotella` (voce 113 = voce 32 V6, da rel172) COMPLETA 10/12, non unita: filtro unico sull applicazione `widgets/NbmWheelGuard` (installato in main.cpp): caselle numeriche e tendine cambiano con la rotella solo dopo un clic o col Tab; senza fuoco la rotella passa al genitore e fa scorrere la pagina. Waterfall, spettro, liste, QRG e Vol RX/TX non toccati. nbmodes.exe compilato in `wsjtx-build-v113`. QtTest `test_nbm_wheel_guard` 11/11 (eventi spontanei come il mouse vero; «senzaGuardia» vede il difetto) e `test_configuration_dialog_layout` con la nuova `wheelEventsScrollThePageWithAppGuard` (filtro del programma + vecchia FieldWheelGuard insieme). ctest completo -j1: 965/969 al primo giro (scadute per carico q65sim_usage, configuration_radio, mapsim_usage; TCI characterization instabile nota), 4/4 verdi al secondo. Foto in --test-mode (normale e compatta) a posto in `v113-shots`. MANCA: prova col mouse vero di IC8TEM (caselle Tx/Rx, F Tol, Watchdog, tendine; Impostazioni; waterfall). Memoria: `memoria/voce-113-rotella.md`.
- `v115-applica-5` (voce 115 = resto della voce 22, 10/12, **completa, non unita**): «Applica» 4 su 5. Causa trovata: «14074» senza unità diventava un canale a 14 GHz, fuori dalla banda dell'SDR e saltato in silenzio; ora i numeri che letti in kHz cadono in una banda HF, 6 m, 4 m, 2 m o 70 cm sono kHz (10100-10150 = 30 m). SDR solo per la banda larga: il centro va dove stanno tutti i canali. I canali fuori banda si dicono in un riquadro rosso nella finestra (quale canale, quale banda riceve l'SDR) e nel registro. Compilata in `wsjtx-build-v115`; test_nbm_wide_modes 15/15; ctest 968: 963 al primo giro, le 5 scadute per carico (echocallsim/echosim/fst4sim_usage, wsjtx_operating_band, configuration_radio) verdi rilanciate. Foto in `--test-mode` con SDR finto (`NBM_WIDE_BAND_DEMO`): `NBMODES-build/v115-shots`. Non provata con un SDR vero. Memoria: `memoria/voce-115-applica-5.md`.
- `v117-superfox` (voce 117 = resto della voce 7, ripresa 10/12 sera): SuperFox riconosciuto anche in FT8 normale (prova `sfrx_decode` nei periodi pari, solo nell'ultima decodifica del periodo; righe gialle «SuperFox» in Attivita' di banda, doppio clic = Hound SuperFox col TX spento, Hound automatico anche per il SuperFox). Compila; test_hound_auto_tracker 20/20 (7 nuove superFox*), test_nbm_sfprobe verde (SuperFox finto a -13 dB: 4 messaggi + firma; rumore e portanti: nessuna riga); ctest vicine FT8/Fox/Hound/SuperFox 59/59 eseguite verdi (ft8sim_usage al secondo giro), 34 non eseguite (simulatori e modelli streaming non compilati in wsjtx-build-v117). Foto in --test-mode normale e compatta: `v117-shots/dopo/`. Corretti nella ripresa: sink che non scriveva mai (newunit negativo), pila 16 MB della prova, nzhsym 48/49 dell'FT8 MTD. Mai in aria. Vedi `memoria/voce-117-superfox.md`.
- `v101-wp-collaudo` (da v99-wp-menu): collaudo di W&P e del tasto destro su Abilita TX, tabella `docs/COLLAUDO-WP.md`. Corretti: ripetizioni senza risposta che fermavano la chiamata dell aggancio prima del watchdog; W&P e risposta automatica ai CQ mai scattati nelle viste compatta/MSHV/JTDX (ora anche «CQ:» nel menu); clic W&P con Abilita TX acceso senza avviso; fumetto di Abilita TX; `test_wsjtx_best_sp` rotta dalla voce 99. Prova a vista con `NBM_TEST_NO_TX` (mai TX), foto in `v101-shots/dopo`.
- `v103-prove-rosse` (voce 103): verdi le 5 prove rosse da tempo (frequency_editors, wsjtx_operating_band, displaytext::callsMeStrip, compact_controls e _scaled); sbagliavano le prove, non il programma (virgola italiana, font in offscreen, finestra di errore radio tolta dalla voce 31). ctest 955: unica rossa fissa best_sp (la corregge v101); 4 cadute per carico passano rilanciate.
- **Voce 102** `v102-collaudo-ic7300` (SOLO 1.7.1, non nella 1.7.0): Strumenti › «Collaudo guidato IC-7300 (HF)…», 16 passi (CAT USB Hamlib 3073, frequenza 20/40 m, USB-D, PTT CAT, Potenza voce 47, audio RX, Accorda su carico fittizio, ALC, FT8 su 14,074 e DT, QSO con Auto Seq, watchdog, tasto destro su Abilita TX, split/Simula, frequenza dopo il cambio banda) con Riuscito / Non riuscito / Salta e nota; rapporto di testo nella cartella del log. Non comanda la radio e non trasmette mai: i passi in TX nominano il pulsante che preme l operatore. QtTest test_nbm_ic7300_checkup 7/7; foto `NBMODES-build/v102-shots/it`; `docs/COLLAUDO-IC7300.md`. Non provato con l IC-7300 vero.
- `v110-fsk441-resto` (voce 110 = resto della voce 10, 10/12 mattina, dopo l'unione delle 6.30): FSK441 con periodo T/R suo (15/30 s per banda, 30 di serie su 2 m, MSK144 non toccato), casella «Soglia» dei ping nella riga del modo del display MS (−2..+6 dB, di serie −1, MSHV +1; il motore ora chiama SetDfSdb) e «Parziali» (ping corti fino a 120 ms mostrati con le soglie del clic di MSHV, larghezza minima 20 ms). QtTest `test_nbm_fsk441_resto` 9/9 con segnali sintetici: ping deboli 0 → 12 su 48, ping corti 20-40 ms 8 → 11 su 36, 0 righe false su 20 periodi di rumore. Foto in `v110-shots`. Da provare in aria (nessun WAV FSK441 vero). Memoria: `memoria/voce-110-fsk441-resto.md`.
- `v89-voci`: ottimizzazioni CPU v34/v7/v66/v6/v40/v4/v90 + MSHV al primo uso (e1cf38392, 119f9bca7) + onda TX al primo uso (b31ff9f83); privata 615 -> 215 MB, exe 420 -> 62 MB; contiene già lavoro-locale e134a447c; prove verdi. Tabelle in `v89-risorse` (c8609f88c).
- `v91-tci-agc` 575c1c4dd: AGC automatico via TCI (spunta, spento di serie); non provato con SunSDR vera.
- `v92-qo100-offset` 31a03069f: frequenza decodificata sotto zero = non nota (non si avvolge). Il caso IU8RYQ era l offset +1967 con il segno sbagliato.
- `v94-primo-avvio-istanze` 00ecb0167: promemoria multi-istanza nel benvenuto (non visto a schermo).
- `v45-lingue` 155a35db6: 37 lingue, destra-sinistra, «160 m» in arabo.
- `v108-lingue-nuove`: le 15 lingue nuove (cs el ko lt nb nl ro sk ar he hi id is th ur) dal 6,3% al 90,0% delle 2676 stringhe NBMODES (catalogo intero dal 7,1% al 51,5%); aggiunte le 318 voci che mancavano rispetto a wsjtx_it.ts; lrelease senza errori. Script node in `tools/traduzioni-v108/`. Traduzioni automatiche: da far rileggere a un madrelingua.
- `v66-info` 00502e7a6: maschera Accesso QRZ.com (da provare con accesso vero).
- `v39-impostazioni` 83e95c7e4: NbmTheme nella libreria (già fatto anche in lavoro-locale).
- `v100-schede-finestra` a0cead085: voce 100, schede Stato / Code e liste / Decodifica in una finestra separata (Vista › Disposizione finestra e ☰, spenta di serie, NBM/Layout/AsideWindow). Foto in `v100-shots/dopo`.
- `v120-tci-robusto` (voce 120 = resto della voce 36, 10/12 sera, provato SOLO col server TCI finto, mai con un SDR vero): server TCI riavviato → riconnessione da sola; frequenza RX rifiutata dall'SDR → niente caduta del TCI, avviso non bloccante «via TCI», la finestra torna da sola alla frequenza vera dell'SDR (punto verde) e torna a seguirne il VFO; dopo un rifiuto la TX non parte su quella frequenza; eco della frequenza TX con Fake It sul percorso TX solo dall'inizio della TX finché la manopola non si muove; potenza dell'SDR (`drive`) sul cursore Potenza della voce 47, scritta solo su richiesta. Corretti in chiusura: `new_connection()` dopo il rifiuto rendeva la finestra sorda all'SDR (ora `FrequencyAdapter::clear_refusal`, stessa generazione); l'eco Fake It rompeva `test_emulate_split_transceiver::manualQsyAcrossTransmitCycle`; prova instabile `test_tci_transceiver_characterization`: causa la conferma tardiva di `split_enable:false` (corretta), più un controllo dei tempi troppo stretto nella prova nuova del riavvio (QTimer «coarse» fino al 5 % in anticipo). Esito: 20/20 da sola e 24/24 sotto carico (3 copie × 8, prima 30/32 e circa 1 su 9); ctest TCI e frequenza 18/18; prova a vista con `nbmodes --test-mode` e server TCI finto in node (foto e script in `NBMODES-build/v120-prove`). Da provare con SunSDR/ExpertSDR/Thetis veri: `drive:0;` e scala, come rifiutano davvero una frequenza, quando arriva l'eco TX. Memoria: `memoria/voce-120-tci-robusto.md`.
- **Voce 104** `v104-compatta-750`: vista compatta G19 in 750 px. Se la fascia in alto non ci sta cedono, in ordine: spazi, scritta «DXCC…», «nessuna radio», livello, pulsante Locatori e DXCC (resta nel ☰), cifre di frequenza e orologio da 18 a 14 punti, W&P (resta nel ☰). Prima a 750 px la frequenza diventava «14», e in tedesco a 960 px «144,174». La disposizione MSHV, che usa la stessa fascia, non cambia (in tedesco a 960 px la frequenza resta tagliata anche li': voce aperta). Nuovo `widgets/NbmCompactBarFit.hpp`, prova `test_nbm_compact_bar_fit` (17 casi) e riga «LAYOUTDBG fascia». Foto in `v104-shots/prima` e `dopo`.
- **Voce 172 (viste MSHV, ex 134 + parte MSHV della 138)** `v172-mshv-viste` (da lavoro-locale, worktree src-v172): nella vista MSHV in tedesco a 960 px la frequenza era tagliata («144,174»): li' cedevano solo spazi e scritta. Ora gli scalini della voce 104 valgono anche nella MSHV; il livello che cede li' e' «● NN dB» (`Parts::inView` dice al Fitter quale pezzo c'e' nella vista). Prova `test_nbm_compact_bar_fit` estesa (inglese, francese, russo; mshvFits it/de/en/fr/ru a 960 e 1366; cambio di vista). ATTENZIONE: il numero 172 e' anche la voce Q65 «DT sospetto in EME» (tabella sotto, ramo `v172-dt-eme`, che pensava di usare src-v172 e wsjtx-build-v172, gia' presi da questa): alla Q65 serve un altro numero o altre cartelle.
- `v109-righe-banda` (voce 109, foto IU1TKT/IW1DQS): in Attività di banda e Frequenza RX la riga più larga del pannello si taglia con «…» e il pallino della notifica resta sempre in vista (anche i segni di fine riga); niente scorrimento orizzontale; fumetto con la riga intera. QtTest `test_nbm_band_line_fit` 20/20. Foto in `v109-shots/prima` e `dopo`. Tocca displaytext.cpp/.h, mainwindow.cpp (2 righe), mainwindow_nbmlayout.cpp (gancio NBM_BAND_DEMO), CMakeLists delle prove.
- `v114-mio-continente` (voce 114 = verifica e resto della voce 37): filtro «nascondi il mio continente» (pillola nella finestra Filtri, `NBM/Filter/HideMyContinent` spenta di serie, continente del mio nominativo da cty.dat) compilato e provato per la prima volta. Regola ferma: le righe per me non si nascondono MAI, ora anche col nominativo base (`nbm::addressedToMe`/`nbm::alwaysShown` in `logbook/NbmFilters.hpp`: prima «IC8TEM/P» perdeva «K1ABC IC8TEM -10»). Pillole accese della finestra Filtri non più tagliate (grassetto). QtTest test_nbm_decode_filter 8/8. Foto in `v114-shots/` (`foto-v114.sh`). Da provare in aria.
- `v106-offset-aiuto` (voce 106): segno dell offset del transverter spiegato nelle Impostazioni › Frequenze › Stazioni (offset = radio − mostrata, es. 144 per mostrare 10368 → −10224 MHz): riga d aiuto, anteprima «la radio andrà a X MHz» della riga scelta, avviso se il segno porta sotto zero, fumetti su Offset/TX offset. QtTest test_transverter_offset 9/9, test_frequency_adapter 114/114. Foto in `v106-shots/dopo`.

- `v93-msk144-rt` a920aff94 (voce 93, IC8FAX senza decodifiche MSK144): nessun difetto del decodificatore, la causa era F Tol 50 salvato. MSK144 ora riparte sempre da F Tol 500 (avvio e ingresso nel modo), QtTest `test_nbm_ftol_start` 9/9. Unito nella 1.7.1 il 10/12.

**Unione verso la 1.7.1 (9/12 sera)**: in lavoro-locale v89-voci, v89-risorse, v91, v92, v93-qo100-banda (QO-100), v94, v80, v45, v66, v39 (fino a 9282f886e). Compila; ctest 937/946, rosse solo le gia note (displaytext, frequency_editors, operating_band, compact_controls e _scaled); prove grafiche best_sp, wait_features, operating_band_echo verdi con WSJT_ENABLE_TESTS=ON. Pronte da unire: v95, v96, v97, v98, v99 (80ba826e0), v100; in corso: v93-msk144-rt.
- `v97-rx-un-periodo` (voce 97, IC8TEM 9/12 sera, urgente): in MSK144 e FSK441 «RX: entrambi i periodi / solo 1° (dispari) / solo 2° (pari)», salvato per modo, di serie entrambi. Nel periodo escluso niente mskrtd, ping automatici, fine periodo MSHV né righe in Attività di banda; il display MS lo vela «RX escluso», il clic decodifica lo stesso; con Abilita TX acceso decide la sequenza. QtTest test_nbm_rx_period 22/22, prova in --test-mode con i WAV (120500 saltato con «solo 2°», decodificato con «solo 1°»; 120530 decodificato con «solo 2°»). Da provare in aria; manuale HTML/PDF da rigenerare (pandoc).
- **Voce 98** `v98-jtdx-900` (IZ7NLJ 1.6.0, vista JTDX a 1440x900). Tx1-Tx6 non più schiacciati: la scheda aveva il massimo di 3 righe della compatta o della classica. Le scritte dei filtri restano intere: Attività di banda scende sotto i 49 caratteri se la colonna destra non ci sta. Righe alte quanto un campo di testo; sotto 800 px i filtri vanno su una riga sola (1366x768 ora entra). In Attività di banda e Frequenza RX solo righe intere. Prova `test_nbm_jtdx_tx_rows` 49/49; foto `NBMODES-build/v98-shots` (prima/dopo); `memoria/voce-98-jtdx-900.md`. La prima riga tagliata non è verificata a vista con decodifiche vere.
- **Voce 105** `v105-indirizzi` (resto della voce 30): indirizzo di rete scritto male detto accanto al campo, senza finestre e senza bloccare (UDP e multicast, inoltro ADIF, rete CAT, TCI, DX cluster e riserva, KST). Regole in `NbmAddressCheck.hpp`; `test_nbm_address_check` 86/86, `test_nbm_kst_parse` 7/7, `test_configuration_udp_destinations` 37/38 (la rossa fallisce identica in `wsjtx-tests-fix`, senza la modifica). Foto `NBMODES-build/v105-shots`; non provati a mano la digitazione e il nome DNS inesistente; `memoria/voce-105-indirizzi.md`.
- **Voce 107** `v107-echo-cfom` (voce 79, Echo con CFOM). Le correzioni RX/TX date alla radio passano da `widgets/nbm_doppler_step.hpp` (`RxTxHold`): passo della radio come prima (1/10/20/100 Hz, troncato se la risoluzione è negativa), arrotondamento simmetrico; della TX si arrotonda solo la parte Doppler (TX − Tx Shift), così con CFOM RX e TX restano speculari anche a metà passo. Novità: la correzione segue subito la Doppler nella sua direzione, ma torna indietro solo se il valore grezzo si muove all'indietro di più di 2 Hz. Prima un tremolio di 1 Hz di dop00 (nint di astrosub, metà intera di CFOM) mandava alla radio un passo avanti e indietro a ogni aggiornamento (in 60 s: 59 cambi a 1, 10, 20 e 100 Hz; ora 1). Si riparte da zero quando cambiano il metodo, il Tx Shift o il passo, o quando la correzione si spegne. Lo scarto dell'eco in audio resta misurato sulle correzioni date (voce 27). Prova `test_doppler_step` 26/26; `test_echo_txshift` 13/13 e `test_astro` 24+1 saltata invariate. Non provata in --test-mode né in aria; `memoria/voce-107-echo-cfom.md`.

- **Voce 133** `v133-wp-rispondi-tutti` (IC8TEM 10/12, da lavoro-locale + v101): spunta «Quando chiamo CQ, rispondi a tutti (anche già a log, su questa o altre bande)» nella finestra ⚙ di Caccia W&P+, in Accessori › FT8/FT4 e nel menu ☰; spenta di serie (NBM/Hunt/AnswerAllCallers). Accesa: le risposte dirette al mio CQ (ultima TX un CQ, locatore o rapporto) non sono nascoste né ignorate dai filtri già a log (B4/Today, anche MSK144) e la Caccia non le scarta; i CQ degli altri e l ordine della coda non cambiano; Multi Answer «salta già lavorati» resta com è. QtTest test_nbm_wp_answer_all 20/20, collaudo W&P verde, prova a vista NBM_WP133 tutto OK, foto in `v133-shots/dopo`. Da provare in aria.
- **Voce 118** `v118-striscia-istanza` (10/12, da lavoro-locale): con più istanze (`-r`) quelle con nome si riconoscono in ogni vista, non solo nella compatta: striscia di 3 px nel colore dell istanza in cima allo Spettro e icona col quadratino colorato (finestra principale e Spettro); su Windows ogni istanza con nome ha il suo gruppo nella barra delle applicazioni (`SetCurrentProcessExplicitAppUserModelID`, Windows 7, cercata a mano in shell32). Istanza senza nome: aspetto di sempre. Colore = Vista › Colore dell istanza… (`NBM/Instance/Color`) oppure stabile dal nome. QtTest `test_nbm_instance` 7/7; foto `v118-shots/dopo` (prova-a arancio, prova-b rosso, vista normale e compatta). Non visto sulla barra delle applicazioni vera.

- **Voce 112** `v112-ft8-activity` (voce 15 completata, audit 3/12): FT8 Activity con UN solo comando (menu FT8/FT4). Tolta l azione nascosta del tabellone (`m_nbmActAct`, chiave `NBM/Activity/On`, con il suo auto-mercoledì e popup): tabellone, scheda, 1 slot del Multi Answer, già lavorato dalla serata e Caccia spenta seguono tutti il comando. Il programma non usa più `setChecked(false)` nudi: passa da `nbmSetFt8Activity` (salva) o `nbmFt8ActivityOffForEvening` (spenta per la serata, non salva), con QSignalBlocker, quindi niente riparte da solo. Auto-mercoledì sul comando vero all avvio e ogni minuto (anche col programma aperto da martedì); un altro giorno all avvio spenta per oggi con l avviso; serata chiusa da «Stop a fine orario» non si riaccende (e si rispegne se riaperta dopo la fine). Corretto l inizio serata della ripartenza automatica (leggeva `NBM/Activity/Start`, ora locale, che nessuno scrive più; ora `StartUtc`). Logica in `widgets/NbmFt8Activity.hpp`, QtTest `test_nbm_ft8_activity` 14/14; prova in --test-mode con data finta (`NBM_FT8ACT_NOW`, solo in prova) mercoledì/giovedì/fine orario, foto in `v112-shots`; `memoria/voce-112-ft8-activity.md`. Da provare a mano il clic sul menu e un mercoledì vero.

- **Voce 149** `v149-compatta-larga` (**unita in lavoro-locale l'11/12**; IC8TEM 10/12 sera, foto 21:53 a 40 m: «vista compatta mi piacerebbe allargarla di più»; alla domanda «cosa vuoi allargare?» -> «Colonna destra»): nella vista compatta la colonna destra (Frequenza RX, DX, Tx1-Tx6, pulsanti, Multi Answer) non è più fissa a 379 px: si allarga trascinando il divisore verso sinistra; il minimo resta quello di prima (Tx e pulsanti interi). La finestra che cresce o cala cambia solo Attività di banda (minimo 150 px). Larghezza ricordata per istanza, una per la finestra larga e una sotto 900 px (`NBM/Layout/CompactRightW`, `CompactRightWNarrow`; riportando il divisore al minimo torna quella di serie); scritta nel .ini a trascinamento finito. Uscendo dalla compatta tornano le misure del divisore della vista di prima. Aggancio di prova `NBM_GRAB_DRAG`. Foto in `v149-shots` (1130, 1600, 1366x728, 750x728). Da vedere in aria.

**In corso** (salvataggio «(in corso)» chiesto alle sessioni): voce 80 Own Echo con Tx Shift (`v80-echo-txshift`); bozzetto QO-100 della sessione 92 (attende l approvazione di IC8TEM).

**Già nella 1.7.0, solo da provare in aria**: voci 73, 74, 78 (FSK441 blocco 1-4), 81.

**Pronta sul ramo** `v95-mshv-msk144-compatta` (src-v95 / wsjtx-build-v95, niente push): voce 95, vista MSHV in MSK144 piu' compatta (riga 95 qui sotto).

**Da fare**: vista compatta (prima riga di Frequenza RX tagliata a metà, Tx1-Tx6 troppo strette, fascia a 960 px); aiuto sul segno dell offset transverter.

## 1.7.0 (9/12, ore 13, IC8TEM: «per le 14 vorrei una nuova versione; se hai modifiche impattanti facciamo 1.7»)

**Unite** in lavoro-locale (compilate, prove passate, prova a vista in --test-mode): voci 89 (CPU/RAM: riquadro rosso, attesa del decoder, aggancio NBM_TEST_WAVSTART), 88 (fumetti a capo), 1 (FT8 3ª passata), 53 (solo banco: il decoder FT4 di JTDX NON entra, perde decodifiche), 48 (banco ripulito, v48-banco-2), 8 (striscia «chi mi chiama»), 10 (FSK441 da file), 60 O4 (Vol RX −60 dB), 60c (compatta 1366×768), 19 (Airscatter: prefiltro e cache), 2 (orologio: traduzioni, due righe), 56 (fumetto data), 12 (PSK Reporter), 6 (Wanted), 4 (risposte al CQ), 7 (Hound automatico), 66 (info nominativo), 40 («Mi chiama» nel riquadro TX, variante A), 36 (TCI, in parte), 47 (Potenza via CAT), 50 (NB smart), 34 (DXCC/ATNO dal log locale), 45 (lingue: qtbase e 8 lingue nuove, in parte), 87 (stringhe senza tr()), 39 (Impostazioni), 58 (PKGBUILD Arch: NON provati, serve un push e il workflow su GitHub, decide IC8TEM); fascia compatta adattiva (NbmCompactBarFit).

**Entrata alle 13.20**: voce 90 (tasto destro su Abilita TX: aggancio del nominativo, TX per la durata del watchdog e poi di nuovo in attesa; ramo v90-aggancio 325c85b3d, provata a vista in --test-mode, test 8/8).

**Da provare in aria / con hardware vero (IC8TEM)**: Wanted, Hound, Potenza via CAT (IC-7300/7610/9700), NB smart (RSP1), TCI (SunSDR), KST con Airscatter, notifica DXCC di Windows.

**Restano aperti**: compatta larga almeno 750 px (fascia in alto: far cedere «nessuna radio» e il livello, frequenza tagliata a 960 px in tedesco); scala dello Spettro 500-3000 Hz (decisione di IC8TEM); lingue nuove tradotte al 7%; QRZ/HamQTH per l'info nominativo; SuperFox in FT8 normale.

## 1.6.0 (9/12, ore 6.30, IC8TEM: «compila la 1.6.0 con tutte le novità»)

**Unite** in lavoro-locale (commit completi e validi entro le 6.30): voci 0, 2, 5, 8, 9, 10, 18, 31, 60 (notte); 14, 19, 29, 46, 48, 55, 56, 84; c9f8ad812 «Vista JTDX: CL, AutoTX e Tx/Rx Split» (ramo jtdx-fase1). Conflitti risolti: voce 0 + voce 23 + voce 10 nella riga di auto_sequence; voce 55 sull'orologio corretto della voce 2; bordo della compatta a 3 px solo per le istanze con nome (O3 + voce 60).

**Fuori dalla 1.6.0** (restano sui loro rami, da unire quando compilati e provati): voce 1 (v1-ft8, 7e2df328b), 4 (v4-risposte, ecef8e383), 6 (v6-wanted, cbffe6780), 7 (v7-hound, 88655c8ec), 12 (v12-pskr, bdccb9780), 36 (v36-tci, ae84a4ef1), 66 (v66-info, aeac5db65): programma non compilato per il disco C: pieno. Voce 53 (v53-ft4): c'è solo il banco, manca il decoder JTDX. Voce 46: PDF e HTML del manuale da rigenerare (manca pandoc).

## IN TESTA (8/12 pomeriggio, IC8TEM: «questi 16 punti li scrivi nel file MD dei commit, mettendoli davanti?»)

**A. Scritti su `rel142` (e `cloud-claude`), non ancora compilati dopo la 1.4.2** — da compilare senza pubblicare:

| N. | Commit | Voce | Collaudo |
|---|---|---|---|
| A1 | e78b334 Linux: niente piu' pacchetto aarch64, resta x86_64 | 69 | a vista (CI) |
| A2 | ea8cc9f Casella «Tx pari/1°» mai visibile; in MSK144/FSK441 il riquadro dice «TX 1st/odd» / «TX 2nd/even» | 69 | a vista |
| A3 | 28d7093 Display MS: tolto l'ingrandimento del ping selezionato, livello della riga bianca | 69 | a vista |
| A4 | 85b7737 Display MS: tolto il pannello «Decodifiche dei ping» | 69 | a vista |
| A5 | 4282000 Menu Vista: «Grafico veloce» -> «Display meteor scatter» | 69 | a vista |
| A6 | bbdc3ae Chat KST: finestra nuova dal bozzetto approvato | 72 | in aria (ON4KST) |
| A7 | c9efecb Display MS: decodifica del clic in un thread a parte (blocchi in MSK144) | 73 | in aria (MSK144) |
| A8 | 64c8e62 MSK144: ogni ping subito a WSJT-X e MSHV, sempre in Attivita' di banda col motore; log verboso a 1 giorno | 74, 75 | in aria (MSK144) |
| A9 | 93aa079 Modi MS: nessun filtro toglie righe da Attivita' di banda | 74 | in aria (MSK144) |

**C. Valutazioni (8/12, 15:31)**

| N. | Cosa | Voce | Collaudo |
|---|---|---|---|
| C1 | ~~Valutare LDPC(128,90) contro LDPC(174,91)~~ FATTA 8/12: `docs/LDPC-128-90-vs-174-91.md` | 76 | solo prove al banco (niente aria) |

**B. Facili, senza collaudo in aria (dall'Excel dei menu e dalla voce 65)** — da scrivere quando IC8TEM sceglie i numeri:

| N. | Cosa | Da dove | Collaudo |
|---|---|---|---|
| B1 | «Wednesday FT8 Activity» -> «FT8 Activity», tradotto in 20 lingue (il giorno si sceglie nelle opzioni) | Excel proposta 1 | a vista |
| B2 | «Compensazione AGC FT8» dal fondo del menu Decodifica sotto «Riduci decodifiche false» | Excel proposta 2 | a vista |
| B3 | Nomi dei temi (WSJT-X classico, Chiaro, Notte, Nero, Pastello azzurro, Malva, Scia meteorica) tradotti in 20 lingue | Excel proposta 4 | a vista |
| B4 | Scritte italiane: Salva («Non salvare l'audio», «Salva l'audio dei periodi decodificati», «Salva tutto l'audio»), Calibrazione all'imperativo, «Apri la cartella del log», «Log Fox», un solo nome per l'elenco esclusi | Excel proposte 15-20, 26 | a vista |
| B5 | «Benchmark a priori» e «Benchmark dei decoder FT8» da Vista a Strumenti › Prove e confronti | Excel proposta 8 | a vista |
| B6 | «Ripara Edge / WebView2» nascosta su Linux | Excel proposta 25 | a vista |
| B7 | Finestra Filtri unica (bozzetto `docs/bozzetti/Filtri-unica-approvato.*`) al posto della linguetta Filtri di WSJT-X | voce 65 | a vista |


Elenco di tutti i commit ancora da fare (aggiornato 8/12 mezzogiorno: 1.4.2 compilata e pubblicata in bozza, voci 67-71 per la 1.5.0; prima 7/12 sera: voci 16, 17, 30, 33 fatte nella 1.4.0/1.4.1, voci 52-58 nuove dal confronto con JTDX 2.2.160 rc9 e dalle richieste del 7/12; prima: 6/12 sera voci 14, 15, 32, 35 fatte e 29, 46 in parte; voci 50-51 dal tracker Excel), ricavato da `docs/REQUISITI-IC8TEM.md`. Ogni voce è stata confrontata con
`git log --oneline -300` e con il codice. Base: commit **a7f89c534** (installatore 1.3.28), 6/12/2026.

Codici: tutte le voci hanno un numero, in ordine (7/12 sera: aggiunte 61 Qt6, 62 segnalazione DX HF multimodo, 63 X8, i
lavori lunghi rimasti fuori dall'elenco; 7/12: la voce «B» del benchmark dei decoder e' diventata 59, la voce
«VC» della vista compatta e' diventata 60; gli altri numeri restano quelli citati nei commit).

Come leggere i riferimenti:
- i numeri di riga sono **indicativi** («~riga»). Un'altra sessione sta modificando adesso
  `widgets/mainwindow_multianswer.cpp`, `widgets/NbmMaLogic.hpp`, `widgets/mainwindow_nbmlayout.cpp`,
  `widgets/mainwindow.h` e le prove MA, quindi le righe si spostano: fa fede il **nome della funzione**;
- «laytest» = avvio senza radio con `nbmodes --test-mode --rig-name=laytest` (configurazione di prova separata);
- «banco QtTest» = `tests/unit/common/test_*.cpp`, compilati ed eseguiti con `NBMODES-build/build-tests.sh`;
- dimensione: **breve** (mezza giornata), **media** (1-2 giorni), **lunga** (più giorni o dipende da materiale esterno);
- «PC vecchio» = Windows 7, 4 GB, 2 core: ogni voce va misurata lì (righe RISORSE e `NBM decode load level` nel
  registro verboso).

Struttura (7/12, IC8TEM): tre capitoli in testa — 1) compilati e da collaudare in aria, 2) da scrivere senza collaudo in
aria, 3) da scrivere con collaudo in aria. Sotto restano le schede dettagliate di ogni voce (Parte A: i 13 commit lunghi
«in testa», decisione di IC8TEM del 5/12 notte; Parte B: le altre; Parte C: solo prove; Parte D: gia' fatte).

### Versione 1.5.0 (8/12, IC8TEM: «si va bene, inizia a compilare. questa sarà quindi la versione 1.5.0»)

Ramo da creare: `rel150` da `rel142` (che ha gia' le voci 69). Si compila con bozza=false e si pubblica solo dopo «sì, pubblica».
Collaudo in aria della 1.4.2 (8/12 10:52 UTC): **MSK144 a 50,280 MHz favorevole** (IC8TEM, QSO con DM5KM).

| N. | Titolo | Stato | File principali |
|---|---|---|---|
| 67 | Disposizione MSHV: finestra singola come MSHV-IC8TEM, con i colori di adesso (scelta in Vista › Disposizione finestra, accanto a normale e compatta). Bozzetto `docs/bozzetti/MSHV-approvato.*`. Scritta 8/12 sul ramo `mshv-67`: in fondo a Vista › Disposizione finestra tre voci esclusive «Vista normale / Vista compatta / Vista MSHV» (la «Vista compatta» con Ctrl+Maiusc+P resta e va d'accordo; scelta in NBM/Layout/Mshv). Nella vista MSHV: fascia della vista compatta in alto (☰ con tutti i menu, banda, modo, frequenza, ora UTC, TX 1st/odd, Filtri, audio, CAT) senza barra dei menu; sotto, dentro la finestra, il display MS (periodo corrente e precedente) con a destra Tono/Contrasto, 2D/1D e D1/D2 come MSHV (1D = un display solo alto il doppio, D1 corrente o D2 precedente), sotto la riga Velocita' (1-9, ogni quanto si ridisegna), Inizio e Banda (0-6000 Hz, waterfall ora a 256 righe), Salva 1/Salva 2 (periodo corrente/precedente in WAV nella cartella Save, nome data_ora_nominativo_modo come «SAVE DISPLAY 1/2» di MSHV), livello della riga bianca, ZAP, NB2; poi la riga del modo con Decodifica tutto (= «Auto» della rete N1), Tempo reale (decodifica del ping appena finito, prima sempre accesa), testo TX e livello audio RX a barrette (non lo S-meter: NBMODES non lo legge); pillole dei modi e delle bande sempre in alto; Attivita' di banda e Frequenza RX affiancate con la scheda dei comandi sotto (disposizione classica, la scelta salvata torna all'uscita); frequenza, orologio e TX 00/30 della scheda non si ripetono; niente colonna Stato/Code/Decodifica, Multi Answer sotto Frequenza RX come nella compatta. Uscendo il display torna una finestra a se' (aperta solo se lo era prima). Tono/Contrasto/Inizio/Banda cambiano solo il disegno, non la decodifica. Il display riceve audio solo in MSK144 e nei modi MS di MSHV: negli altri modi resta in attesa. 30 stringhe in 20 lingue. Fuori dal bozzetto (riquadro rosso «Icom LAN»): e' la voce 68 In vista MSHV le due finestre di decodifica stanno a metà e metà (50/50); uscendo torna la divisione di prima, che non viene salvata mentre la vista è attiva. Per le prove senza mani: `NBM_GRAB_VIEW=mshv,normal,compact` (con `NBM_TEST_GUI`) cambia vista ogni 2 s prima della foto `NBM_GRAB`. | scritto, compilato e provato in laytest a vista (8/12); da provare in aria | `widgets/mainwindow_nbmlayout.cpp` (`nbmApplyMshvLayout`, `nbmSyncViewActions`, `nbmEnsurePingDisplay`, parti comuni in `nbmApplyCompact`/`nbmApplyLayout`/`nbmRefreshCompactBar`), `widgets/NbmPingDisplay.*` (`setEmbedded`, `applyPanels`, `rebuildImage`, `savePeriod`) |
| 68 | Icom LAN da MSHV-IC8TEM: nucleo del protocollo (UDP 50001/50002/50003, login, gettone, CI-V, audio 48 kHz) portato in `Audio/NbmIcomLan.cpp` (connessione unica `IcomLanSession`); radio «Icom LAN» in Impostazioni › Radio (indirizzo nel campo Network Server, riquadro Icom LAN con porte CI-V/audio, utente, password nel portachiavi, audio in rete); CAT e PTT via CI-V (`1C 00`), modello riconosciuto dall'indirizzo CI-V annunciato dalla radio; audio RX/TX a 48 kHz sul cavo di rete al posto della scheda audio (ingresso e uscita in `Audio/NbmIcomLanAudio.cpp`). Prove `test_nbm_icomlan` con una finta radio UDP. Riconoscimenti: wfview, kappanhang, AetherSDR, S53ZO. **Da collaudare con la radio vera**: login, modello, frequenza/modo, PTT, livelli audio RX/TX, split | scritta e compilata in locale, da collaudare con la radio (ramo `icom-lan`) | `Audio/NbmIcomLan.*`, `Audio/NbmIcomLanAudio.*`, `Transceiver/IcomLanTransceiver.*`, `Transceiver/TransceiverFactory.cpp`, `widgets/NbmIcomLanSettings.*`, `Configuration.cpp`, `widgets/mainwindow.cpp` (2 righe), `tests/unit/common/test_nbm_icomlan.cpp` |
| 69 | Dopo la 1.4.2 (gia' su `rel142` e `cloud-claude`, scritte, da compilare): casella «Tx pari/1°» mai visibile, il pulsante TX 00/30 la sostituisce e in MSK144/FSK441 dice «TX 1st/odd» / «TX 2nd/even»; display MS senza ingrandimento del ping selezionato, con il cursore «Livello della riga bianca» (±20 dB) e senza il pannello «Decodifiche dei ping»; Linux aarch64 tolto dalle build; menu Vista «Grafico veloce» → «Display meteor scatter» (20 lingue) | scritto, da compilare | `widgets/NbmPingDisplay.cpp`, `widgets/mainwindow.cpp`, `widgets/mainwindow_nbmmenus.cpp`, `.github/workflows/nbmodes-archlinuxarm.yml` |
| 70 | Revisione dei menu a tendina: 28 proposte (rinomine, spostamenti, voci nuove, traduzioni) in `docs/Menu-proposte-2026-12-08.xlsx`, colonna «Decisione» da compilare da IC8TEM; si scrivono solo le voci con «Sì» | in attesa delle decisioni | `widgets/mainwindow_nbmmenus.cpp`, `widgets/mainwindow.ui`, `translations/wsjtx_*.ts` |
| 72 | Chat KST nuova (bozzetto `docs/bozzetti/KST-approvato.*`, sintesi di KstApp, DXLog KSTChat, KST4Contest, colrdx e KST2You): stanza a tendina, filtri distanza / Per me / Solo QRV nel modo / Nascondi lavorati; messaggi in tabella a righe strette (per me arancione, QSO giallo, miei grigio), righe di servizio in una riga sola, menu delle stanze e inviti nascosti; conversazione con la stazione e pulsanti DX call, Sked?, QRV qui, rotore, aircraft scatter, Lavorato, Salta; utenti con nome, km, az, aereo, PSK, bande lavorate, ultimo messaggio, assenti in grigio; messaggio diretto con /cq; testo grezzo dal menu ⋯. Parser delle righe vere di ON4KST (nome, destinatario «(CALL)», utenti fra parentesi) con QtTest. 59 stringhe in 20 lingue | scritto, da compilare; da provare in aria | `widgets/NbmKstDialog.*`, `widgets/NbmKstChat.*`, `widgets/mainwindow_nbmlayout.cpp` `nbmSetupKst`/`nbmKstRows`/`nbmKstWindow`, `tests/unit/common/test_nbm_kst_parse.cpp` |
| 73 | Blocchi in MSK144 (log 1.4.2 dell'8/12): la decodifica del clic sul display MS (e quella automatica del ping appena finito) girava nel thread principale, 3-5 s col clic destro; finestra ferma e una TX finita 12 s tardi (11:23:00 -> 11:23:27, PTT tenuto nel periodo di ricezione). Ora gira in un thread a parte, una alla volta, al piu' 12 in coda. Da guardare ancora: il blocco totale delle 11:24:12 (log finito in TX) e la scelta «PC lento -> solo MSHV» su un PC a 8 core | scritto, da compilare; da provare in aria | `widgets/mainwindow_nbmlayout.cpp` `nbmPingPick` |
| 74 | MSK144 (log 1.4.2 dell'8/12, 11:30-11:37): DL5WP decodificato dal display ma non in Attivita' di banda (dopo il QSO delle 11:30 lo nascondeva «nascondi gia' lavorati»): nei modi MS un ping decodificato si mostra sempre, nessun filtro toglie righe (come con «Bypass»: parole, territori, continenti, gia' lavorati, lavorati oggi, esclusi, solo LoTW, casella Filtri DXCC/quadrati; IC8TEM: «deve scrivere tutto nella finestra principale, senza scuse o altro»); ogni ping va subito a WSJT-X e a MSHV e la riga di MSHV si stampa subito (prima aspettava la fine del periodo); segno (W)/(M)/(WM) sempre in MSK144; «Automatico» = sempre tutti e due i decoder (niente piu' «PC lento -> solo MSHV») | scritto, da compilare; da provare in aria | `widgets/mainwindow.cpp` `nbmFastDecodeLine`, `widgets/mainwindow_nbmlayout.cpp` `nbmPingPick`, `widgets/NbmMskDecoders.hpp`, `widgets/displaytext.cpp` |
| 75 | Log verboso: all'avvio il file attuale tiene solo l'ultimo giorno, il resto va a riposo in `verbose-archive` (un file per giorno), archivio sfoltito dopo 30 giorni; menu File › Log verboso (giorni nel file 1/3/7, archivio 30/90/sempre, CAT in dettaglio, cartelle); scelte in NBMODES-verbose.cfg, valgono dal prossimo avvio. QtTest test_nbm_verbose_rest | scritto, da compilare | `NbmVerboseRest.hpp`, `WSJTXLogging.cpp`, `widgets/mainwindow_nbmmenus.cpp` |
| 76 | Valutazione LDPC(128,90) (MSK144, 77 bit + CRC13) contro LDPC(174,91) (FT8/FT4, 77 bit + CRC14) — IC8TEM 8/12: «inserisci un commit per valutare la differenza tra LDPC(128,90) contro LDPC(174,91)». Banco con i due simulatori gia' presenti (`lib/ldpcsim128_90.f90`, `lib/ft8/ldpcsim174_91.f90`): stessa griglia di Eb/N0, BP e BP+OSD (profondita' 0-3), probabilita' di decodifica, falsi decodificati e tempo di CPU per parola; conversione in SNR su 2500 Hz per un frame MSK144 (128 bit a 2000 baud = 64 ms + sync) e per un ipotetico frame MSK144 con 174 bit (87 ms + sync): guadagno di codifica contro durata del ping necessaria. Risultato in un rapporto (tabella + grafico) in `docs/`, nessun cambio al protocollo in aria. Codici LDPC intermedi (144,90), (160,90), a strati per un modo NBMODES nuovo: discussi 8/12 15:32-15:35, CHIUSI da IC8TEM («allora niente»): non compatibili in TX con WSJT-X/MSHV/JTDX | FATTA 8/12 (ramo locale `banco-25-27-76`): rapporto `docs/LDPC-128-90-vs-174-91.md`. Il (174,91) guadagna 0,3-0,5 dB a parita' di Eb/N0 e circa 1,7 dB a parita' di SNR in 2500 Hz (frame 95 ms contro 72); sui ping che si spengono il vantaggio va da 0,5 dB (τ 10 ms) a 1,5 dB (τ 200 ms), sui ping «a scalino» fra 72 e 95 ms decodifica solo il (128,90). Falsi dal rumore con OSD: (128,90) 24, (174,91) 8 su 50000x4; con BP nessuno. Nessun cambio in aria, nessun file di `lib/` toccato | `tools/ldpc_compare/` (nuovo), `lib/ldpcsim128_90.f90`, `lib/ft8/ldpcsim174_91.f90`, `lib/osd128_90.f90`, `lib/ft8/osd174_91.f90` |
| 71 | Versione 1.5.0: numero di versione, note di rilascio, traduzioni delle stringhe nuove nelle 20 lingue, manuale it/en (capitolo «Novità 1.5.0»), compilazione CI senza pubblicare | da fare per ultima | `.github/workflows/nbmodes-collaudo.yml`, `manual/manuale-*.md` |

Contenuto deciso da IC8TEM l'8/12 sera: A1–A9, B1–B7 (65), 68 Icom LAN, 25/27/76 banco, 67 vista MSHV. Uniti in `lavoro-locale` (rami `b7-filtri-unica`, `icom-lan`, `mshv-67`, `banco-25-27-76`).

### Versione 1.5.1 (8/12, IC8TEM: «Sì, nella 1.5.1»)

| N. | Titolo | Stato | File principali |
|---|---|---|---|
| 77 | Disposizione JTDX, fase 1 (bozzetto `docs/bozzetti/JTDX-approvato.*`): quarta scelta in Vista › Disposizione finestra con i widget esistenti; Attività di banda 49 caratteri, pallino e paese dopo 45. Fasi 2 (pulsanti mancanti) e 3 (CL, DT, AGCc, Bypass, 1 QSO, Risp. B4) da concordare | scritta (commit e00a869d2, ramo `jtdx-fase1`), unita in `lavoro-locale` per la 1.5.1; provata in laytest a 1600×1040 e 1366×768, da collaudare a vista | `widgets/mainwindow_nbmlayout.cpp`, `widgets/displaytext.cpp` |
| 78 | FSK441: 19 proposte con le risposte di IC8TEM in `docs/FSK441-proposte.md`. Ordine scelto da IC8TEM (8/12): blocco 1→2→3→4 (auto-sequenza IARU come MSHV, messaggi FSK441 propri, rapporto automatico dai ping, log a RRR+73), poi 6, 5, 15, 8, 7, 16, 17, 18, 9, 10, 14, 19, 12, 11 → 13 | blocco 1-4 in scrittura nella sessione della voce 10 (ramo `v10-fsk441`), non ancora compilato | vedi il file e la voce 10 |
| 78 | FSK441: 19 proposte con le risposte di IC8TEM in `docs/FSK441-proposte.md`. Scelte da IC8TEM l'8/12 sera: blocco 1-4 (auto-sequenza IARU come MSHV, messaggi FSK441, rapporto dai ping, log a RRR + 73); le altre restano da scegliere | 1-4 scritte (ramo `v10-fsk441`), QtTest `test_nbm_fsk441_seq` 22/22 e QSO simulato `nbm_fsk441_qso_sim` riuscito su 8 semi su 8 (9/12); da collaudare a vista in laytest | `widgets/NbmFsk441Seq.*`, `widgets/mainwindow_nbmlayout.cpp` `nbmFsk441*`, `widgets/mainwindow.cpp` |
| 79 | Echo con CFOM (trovato dal banco 27): con radio a passi di 100 o 10 Hz l'eco si perde; le correzioni RX/TX arrotondate (negativi arrotondati male) lasciano uno scarto (-45 / -15 Hz) che con CFOM non si toglie. Togliere lo scarto e correggere l'arrotondamento; prova del banco Echo | FATTA: scarto e arrotondamento simmetrico dall'8/12 (voce 27, banco-25-27-76, già in lavoro-locale); 10/12 voce 107 (ramo `v107-echo-cfom`): niente passi avanti e indietro fra un aggiornamento e l'altro, TX speculare a RX anche col Tx Shift, `test_doppler_step` 26/26 | `widgets/mainwindow.cpp`, `widgets/nbm_doppler_step.hpp`, `tests/unit/common/test_doppler_step.cpp` |
| 145 | MSK144 (IC8TEM 10/12 sera: «l'esclusione dei filtri, ad esempio DL, OK, HB9 ecc., credo che non funzioni in MSK»): la finestra Filtri era saltata nei modi MS (voce 74) e «HB9» non trovava la Svizzera (prefisso principale «HB») | FATTA 10/12 (ramo `v145-filtri-ms`, cartelle src-v136/wsjtx-build-v136): DXCC si'/no della finestra Filtri anche in MSK144, solo dalla vista; righe per me/DX/dubbie/tardive e modi a caratteri sempre visibili; continenti, quadrati e «solo nuovi» spenti nei modi MS; prefissi scritti risolti nel loro paese (ambigui ignorati); revisione avversaria (globale «filtered» non toccato) | `widgets/mainwindow.cpp`, `widgets/mainwindow_nbmlayout.cpp`, `logbook/NbmFilters.hpp`, `tests/unit/common/test_nbm_decode_filter.cpp` |
| 146 | JT6M (IC8TEM 10/12 sera: «commit in urgenza, jt6m rapporti come fsk441») | FATTA 10/12 (ramo `v146-jt6m-rapporti`, sopra la 145): messaggi IARU e rapporto dai ping di FSK441 anche in JT6M, modo JT6M nel log; installatore di prova 1.7.2-v146 | `widgets/mainwindow_nbmlayout.cpp`, `widgets/mainwindow_qso.cpp` |
| 147 | Parametri da riga di comando (IU5HIU 10/12: «--force-setup e --view-cfg tipo», «i soliti minimali di tutti i sw») | FATTA 10/12 (ramo `v147-parametri`, sopra la 146): --force-setup e --view-cfg (solo lettura); --help e --version c'erano; revisione avversaria | `main.cpp`, `widgets/mainwindow_nbmlayout.cpp` |
| 153 | Pacchetto per l'assistenza (IC8TEM 10/12 sera: «ok apri sessione e compila», idea di AetherSDR di KK7GWY, solo l'idea): i collaudatori oggi mandano a mano il registro verboso | FATTA 10/12 (ramo `v153-assistenza-pota`, cartelle src-v153/wsjtx-build-v153): Aiuto › Crea pacchetto per l'assistenza… e `--support-bundle`: un .zip (zip a mano di NbmCollaudo, si apre con Esplora risorse di Win7) con NBMODES-verbose.log (ultimi 32 MB), gli ultimi 2 giorni di verbose-archive (16 MB l'uno), NBMODES-verbose.cfg, il .ini senza segreti (filtro sul nome della chiave, e-mail e «key=» nei valori: `<removed>`, nomi delle chiavi tolte nel file di informazioni) e system-info.txt (versione, commit, Windows, CPU, RAM, schermi, audio, radio, CAT, PTT); niente ADIF, WAV, ALL.TXT, database; la cartella utente diventa %USERPROFILE%; prima dello zip l'elenco di cosa contiene; zip preparato in un thread a bassa priorita' (la finestra principale e la TX non si fermano); revisione avversaria: il registro non scrive piu' password, chiavi, utenti ed e-mail (righe OPZIONE, elenco delle impostazioni all'avvio, seme OTP di WSJT-X) e quelle dei registri vecchi si tolgono; dati personali di EmeCabrillo tolti; QtTest `test_nbm_support_bundle`; installatore di prova 1.7.2-v153 | `widgets/NbmSupportBundle.*`, `main.cpp`, `widgets/mainwindow_nbmlayout.cpp`, `widgets/mainwindow_nbmmenus.cpp`, `tests/unit/common/test_nbm_support_bundle.cpp` |
| 154 | Spot POTA nella finestra del cluster (IC8TEM 10/12 sera, idea di AetherSDR): accanto a DX cluster, RBN, DM4X e ON4KST | FATTA 10/12 (ramo `v153-assistenza-pota`): pulsante «POTA» (spento di serie) nella finestra del cluster; https://api.pota.app/spot/activator ogni 90 s solo con la finestra aperta e POTA acceso (la lettura vive con la finestra, rete creata al primo uso, tetto 2 MB e 20 s); righe con sfondo verde e «POTA» come spotter, filtri banda/modo/solo nuovi come gli altri; nuovo pulsante «HF» (160-10 m) acceso da solo quando si accende POTA; corretto il filtro delle bande che dopo un clic salvava «6 m» e svuotava la tabella (i valori vecchi si leggono ancora); revisione avversaria: doppio clic su uno spot CW/SSB solo QSY e nominativo, mai TX automatica; tabella ridisegnata al massimo ogni 1,5 s e in un colpo solo; tetti separati (500 cluster, 300 POTA); niente lettura con la finestra ridotta a icona; attivatore accettato solo con lettere, cifre e «/»; POTA fuori dalla tabella EME; QtTest `test_nbm_pota` col JSON finto `pota-activator-finto.json` (niente rete) | `widgets/NbmPota.*`, `widgets/mainwindow_nbmlayout.cpp`, `tests/unit/common/test_nbm_pota.cpp` |
| 160 | Ottimizzazione CPU e RAM (IC8TEM 10/12: «una nuova ottimizzazione delle risorse cpu e ram»), proposte 1-6 del piano `studi/OTTIMIZZAZIONE-CPU-RAM-10dic.md`; poi IC8TEM 11/12: «in JT6M mi serve solo JT6M. in FSK441 mi metti opzionale con tickbox sulla GUI il decoder MSK144», «anche per JTMS ISCAT» | FATTA 11/12 (ramo `v160-ottimizza`, cartella src-v160): colonne di pingSegments una volta sola; display MS ridisegnato a strisce; bande nascoste non piu' mostrate ogni 100 ms; buffer di ZAP/NB2 da 43 a 1,4 MB; cascata in «Auto» con la CPU sotto i 6 GB; Fast Graph disegnata solo se aperta; mskrtd mai in JT6M, casella «Anche MSK144» in FSK441/JTMS/ISCAT. Test test_nbm_ping_columns, test_nbm_ping_display (scale 1-2,25), test_nbm_fastplot; misura in `docs/V89-RISORSE.md` (MSK144 a riposo -62% CPU, JT6M -91%, -63 MB). Riferita alla sessione generale per la 1.9.0. Restano le proposte 7-21 e le misure della sezione 4 del piano | `lib/nbm_pingfeatures.*`, `lib/nbm_pingcolumn.hpp`, `widgets/NbmPingDisplay.*`, `widgets/mainwindow.cpp`, `widgets/NbmGpu.*`, `widgets/fastplot.*`, `widgets/fastgraph.*`, `translations/*.ts`, `tests/unit/common/` |
| 148 | JT6M, seguito della 146: rapporto sempre «26» (MSHV non da' la durata del ping), scala dei dB, TX via MSHV | IN CORSO in una sessione a parte (ramo `v148-jt6m`, cartella src-v148) | `widgets/NbmPingDisplay.*`, `widgets/mainwindow_nbmlayout.cpp` |
| 146 | JT6M (IC8TEM 10/12: «commit in urgenza, jt6m rapporti come fsk441»; foto: Tx2 JT6M «IV3KKW IC8TEM +02»): JT6M con i messaggi IARU, il rapporto dai ping e l'auto-sequenza di FSK441 | FATTA 10/12 (ramo `v146-jt6m-rapporti`, 64cdcc92e): nbmFsk441Active vale anche col display MS in JT6M; ADIF con modo JT6M; periodo T/R della voce 110 solo FSK441; installatore di prova 1.7.2-v146 | `widgets/mainwindow_nbmlayout.cpp`, `widgets/mainwindow_qso.cpp` |
| 148 | Correzioni JT6M della voce 146 e prove in aria del 10/12 (IC8TEM: «voglio prove di miglioramento del jt6m»): rapporto sempre «26» (durata letta come 0); decoder6m dipendente dal livello dell'audio (righe di 15 s di caratteri a caso, 41 periodi letti solo da MSHV); caratteri non JT6M in TX; cambio di modo a meta' QSO | FATTA 10/12 (ramo `v148-jt6m`, cartelle src-v148/wsjtx-build-v148): durata = larghezza di MSHV, riga mediata esclusa; rumore a livello fisso prima di decoder6m (`NbmJt6mLevel.hpp`); forza JT6M 5/11/15 dB; `clean` prima di gen6m; ping azzerati solo fra JT6M e gli altri modi; nbm_ms_ndecode legge WAV a 12 kHz (NBM_SDB, NBM_GAIN, NBM_NORM); test_nbm_fsk441_seq reportJt6m e jt6mLevel. WAV «solo i ping» da 5 s (prima 2 s, JT6M ne vuole 3,9; IC8TEM: «ma possiamo correggere il salvataggio dei wave a 5sec?»). Resta da fare: i clic automatici da 0,2 s del display MS sono inutili in JT6M | `widgets/NbmJt6mLevel.hpp`, `widgets/NbmMshvEngine.cpp`, `widgets/NbmFsk441Seq.*`, `widgets/mainwindow_nbmlayout.cpp`, `tools/mshv_ms/ms_ndecode.cpp`, `CMake/Mshv.cmake`, `tests/unit/common/test_nbm_fsk441_seq.cpp`, `widgets/NbmPingWav.hpp`, `tests/unit/common/test_nbm_ping_wav.cpp` |
| 190 | Q65, proposta Q7 di `studi/PROPOSTE-Q65.md` (IC8TEM 10/12 sera: «Q1 Q2 Q5 Q7 sono d'accordo»): sequenza EME piu' sicura. Con «Decode after EME delay» acceso: chiusura RRR (niente RR73), «Ripeti TX» acceso di serie, avviso se «Disabilita TX dopo il 73» e' acceso (DXpedition W7GJ p.2) | DA FARE (ramo `v190-q65-eme-seq`, cartella src-v190, build wsjtx-build-v190; QtTest + prova in --test-mode; revisione avversaria; installatore di prova) | `widgets/mainwindow_qso.cpp`, `widgets/mainwindow_modes.cpp` |
| 191 | Q65, proposta Q5 (stessa frase): Q65 sui PC lenti. Se la decodifica Q65 sfora (es. oltre 3 s nei 15 s) si abbassano da soli profondita' o candidati, riga nel registro; avviso se F Tol e' piu' largo del necessario (Aircraft scatter VK7MO/W3SZ p.6, Primer p.22). Riusa `nbmAdaptActive`/`nbm::depth_at` (oggi solo FT4/FT8, `mainwindow.cpp:6790`) | DA FARE (ramo `v191-q65-carico`, src-v191, wsjtx-build-v191; stesse prove) | `widgets/mainwindow.cpp`, `lib/decoder_engine.f90` se serve il numero di candidati |
| 192 | Q65 e JT65, proposta Q12 (IC8TEM 10/12 sera: «Q12 mi interessa (Q12 lo estendi anche al JT65)»): DT sospetto in EME. Con «Decode after EME delay» acceso le decodifiche con DT lontano da ~2,5 s hanno un segno «?» (non vengono nascoste); per Q65 (q1-q3) e JT65 (Deep Search/AP) (Primer p.13) | DA FARE (ramo `v192-dt-eme`, src-v192, wsjtx-build-v192; QtTest della regola + foto in --test-mode) | `widgets/displaytext.cpp`, funzione pura nuova `widgets/NbmEmeDt.hpp` |
| 193 | Q65, proposta Q1 («sono d'accordo»): preimpostazioni Q65 per uso (6 m ionoscatter 30A, TEP 15C/30C, QRP 120E, 144 MHz 60C, EME 6 m/2 m 60A, 432 60B, 1296 60C, 10 GHz 60D, aircraft scatter 15B + Max Drift 50 + F Tol 200 + Tx 1000) e riga di avvisi (TX fuori dal filtro, Max Drift 0 sopra 5 GHz con 15 s, F Tol troppo largo su PC lento). Fonti: Quick Start p.2 e p.4, Aircraft scatter p.6, Primer p.10/p.23/p.24. Non cambia la frequenza della radio | DA FARE (ramo `v193-q65-usi`, src-v193, wsjtx-build-v193; QtTest della tabella, foto in --test-mode nelle quattro viste) | `widgets/NbmQ65Presets.hpp` (nuovo), `widgets/mainwindow_nbmmenus.cpp`, `widgets/mainwindow_nbmlayout.cpp` (pillola Aircraft scatter), `translations/wsjtx_it.ts` |
| 194 | Q65, proposta Q2 («sono d'accordo»): meno RAM a 120/300 s. Prima si misura (oggi stimati ~240 MB a 300 s: `s1`, `s1a` x2, `prepared`, `s1w`, tutti fino a 5000 Hz, `q65.f90:387-412`); poi array fino al bordo alto della cascata, `s1a` solo con la media accesa, `s1w` solo con Max Drift 50 | DA FARE (ramo `v194-q65-ram`, src-v194, wsjtx-build-v194; `test_q65_60d_eme`, q65sim a 120/300 s, confronto delle decodifiche prima/dopo sugli stessi file, misura della RAM privata) | `lib/qra/q65/q65.f90`, `lib/q65_decode.f90` |
| 195 | Q65, proposta Q4 (IC8TEM 10/12 sera: «Q4 te l'ho detto io, e lo devi fare»): «Multiple FTOL Q65», oggi solo annunciato nel menu (`mainwindow_nbmlayout.cpp:3130`). Fino a 4 finestre strette (max 8) sulle frequenze dei chiamanti del Pile-up o scelte sulla cascata, in ognuna una decodifica Single con la media; finestre tratteggiate sulla cascata (bozzetto G2). Con 15/30 s su 2 core si saltano le ultime se il tempo finisce (DXpedition W7GJ p.1, JT65A e Q65 p.2) | FATTA il 22/12 con la voce 564 (ramo `claude/v564-q65-multiftol-13a554`): finestre strette su tutta la banda, non solo 4-8 (REQUISITI, voce 564). Da provare in aria | `widgets/mainwindow.cpp`, `widgets/plotter.cpp`, `widgets/mainwindow_nbmlayout.cpp`, `lib/decoder_engine.f90` |
| 196 | Q65, proposta Q3 (IC8TEM 10/12 sera: «Q3 mi serve per il pileup mode»): coda «chi mi chiama» per il Q65 Pile-up, Multi Answer seriale a un solo segnale: prima chi e' a meta' QSO (R+locatore o RRR), poi chi ha piu' periodi in media; dopo N periodi senza risposta (2-4) si passa al successivo; gia' a log esclusi (DXpedition W7GJ p.2-3). Logica pura in `NbmMaLogic.hpp` | DA FARE dopo la 195 (ramo `v196-q65-coda`, src-v196, wsjtx-build-v196; `test_nbm_multianswer_sim` con casi Q65 da 60 s, prova in --test-mode, revisione avversaria) | `widgets/NbmMaLogic.hpp`, `widgets/mainwindow_multianswer.cpp`, `tests/unit/common/test_nbm_multianswer_sim.cpp` |
| 148 | Correzioni JT6M della voce 146 e prove in aria del 10/12 (IC8TEM: «voglio prove di miglioramento del jt6m»): rapporto sempre «26» (durata letta come 0); decoder6m dipendente dal livello dell'audio (righe di 15 s di caratteri a caso, 41 periodi letti solo da MSHV); caratteri non JT6M in TX; cambio di modo a meta' QSO | FATTA 10/12 (ramo `v148-jt6m`, cartelle src-v148/wsjtx-build-v148): durata = larghezza di MSHV, riga mediata esclusa; rumore a livello fisso prima di decoder6m (`NbmJt6mLevel.hpp`); forza JT6M 5/11/15 dB; `clean` prima di gen6m; ping azzerati solo fra JT6M e gli altri modi; nbm_ms_ndecode legge WAV a 12 kHz (NBM_SDB, NBM_GAIN, NBM_NORM); test_nbm_fsk441_seq reportJt6m e jt6mLevel. WAV «solo i ping» da 5 s (prima 2 s, JT6M ne vuole 3,9; IC8TEM: «ma possiamo correggere il salvataggio dei wave a 5sec?»). Anche ISCAT (A e B) e MSKMS come FSK441 (IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»): colonne ISCAT giuste in MshvEngine, scala del rapporto per modo (`Scale`, MSKMS come GetStandardRPT di MSHV), `cleanTx` per ISCAT, ADIF ISCAT/MSK144, test reportMskms e reportIscat, nbm_ms_txgen_prova con argomenti e NBM_AMP/NBM_GAIN/NBM_SEED/NBM_WAV. Resta da fare: i clic automatici da 0,2 s del display MS sono inutili in JT6M | `widgets/NbmJt6mLevel.hpp`, `widgets/NbmMshvEngine.cpp`, `widgets/NbmFsk441Seq.*`, `widgets/mainwindow_nbmlayout.cpp`, `tools/mshv_ms/ms_ndecode.cpp`, `CMake/Mshv.cmake`, `tests/unit/common/test_nbm_fsk441_seq.cpp`, `widgets/NbmPingWav.hpp`, `tests/unit/common/test_nbm_ping_wav.cpp`, `widgets/mainwindow_qso.cpp`, `tools/mshv_ms/prova_txgen.cpp` |
| 150 | FSK441: somma dei ping deboli e vincolo del QSO, idee di FSK441-PLUS di GW4WND (MIT) (IC8TEM 10/12: «ok apri una nuova sessione e compila») | FATTA 11/12 (ramo `v150-fsk441-accum`, cartelle src-v150/wsjtx-build-v150): MSHV da' le probabilita' dei 48 caratteri per ogni ping (`longx`); funzioni pure `NbmFsk441Accum.hpp` (allineamento sul periodo del messaggio, somma pesata, vincolo IARU x2,5/x0,15); righe «★» fuori da auto-sequenza, rapporto, PSKReporter e apprendimento MS; interruttore `NBM/Fsk441Somma`; installatore di prova 1.7.2-v150 | `widgets/NbmFsk441Accum.hpp`, `mshv/HvDecoderMs/decoderms.*`, `mshv/HvDecoderMs/decoderfsk441.cpp`, `widgets/NbmMshvEngine.*`, `widgets/mainwindow_nbmlayout.cpp`, `widgets/mainwindow.cpp`, `tests/unit/common/test_nbm_fsk441_accum.cpp` |
| 152 | Invio a Club Log/QRZ piu' accorto con le idee di IK2JUB (Club Log Universal Listener, licenza MIT): stop su credenziali rifiutate, 5 s fra gli invii, blocchi putlogs con coda lunga, riprova automatica | FATTA 10/12 (ramo `v152-clublog`) | `widgets/NbmLogUploadPolicy.hpp`, `widgets/NbmLogUpload.*`, `widgets/NbmLogBatchUpload.*`, `widgets/mainwindow_nbmnew.cpp`, test_nbm_log_upload_policy |
| 155 | Provenienza (IC8TEM 10/12 sera: «riconoscere tutti i pezzi di altri software presi, di modo che tutto quello che ho prodotto sia riconoscibile») | FATTA 10/12 (ramo `v155-provenienza`, cartelle src-v155/wsjtx-build-v155): `docs/PROVENIENZA.md`, Crediti in tr nella finestra Informazioni, manuale it/en, README, intestazioni di provenienza, licenze Inter e QDarkStyleSheet installate. Da decidere con IC8TEM (sezione 8 e 9 di PROVENIENZA.md): guida di WSJT-X modificata (CC BY-ND), `dsound.h` di Microsoft in `mshv/`, MAP con «Sblocca» e Caccia rispetto alle condizioni QEX sui nomi FT8/FT4. Resta: PDF del manuale da rifare con pandoc; quando si uniscono le voci 150 e 152 i crediti GW4WND e IK2JUB ci sono gia' | `docs/PROVENIENZA.md`, `widgets/about.cpp`, `translations/wsjtx_it.ts`, `README.md`, `manual/manuale-{it,en}.md`, `manual/manual_{it,en}.html`, `CMake/Install.cmake`, `lib/ft8var/ORIGINE.txt`, `lib/superldpc/*`, `mshv/*.h` |
| 170 | Q65, proposta Q7 di `studi/PROPOSTE-Q65.md` (IC8TEM 10/12 sera: «Q1 Q2 Q5 Q7 sono d'accordo»): sequenza EME piu' sicura. Con «Decode after EME delay» acceso: chiusura RRR (niente RR73), «Ripeti TX» acceso di serie, avviso se «Disabilita TX dopo il 73» e' acceso (DXpedition W7GJ p.2) | DA FARE (ramo `v170-q65-eme-seq`, cartella src-v170, build wsjtx-build-v170; QtTest + prova in --test-mode; revisione avversaria; installatore di prova) | `widgets/mainwindow_qso.cpp`, `widgets/mainwindow_modes.cpp` |
| 171 | Q65, proposta Q5 (stessa frase): Q65 sui PC lenti. Se la decodifica Q65 sfora (es. oltre 3 s nei 15 s) si abbassano da soli profondita' o candidati, riga nel registro; avviso se F Tol e' piu' largo del necessario (Aircraft scatter VK7MO/W3SZ p.6, Primer p.22). Riusa `nbmAdaptActive`/`nbm::depth_at` (oggi solo FT4/FT8, `mainwindow.cpp:6790`) | DA FARE (ramo `v171-q65-carico`, src-v171, wsjtx-build-v171; stesse prove) | `widgets/mainwindow.cpp`, `lib/decoder_engine.f90` se serve il numero di candidati |
| 172 | Q65 e JT65, proposta Q12 (IC8TEM 10/12 sera: «Q12 mi interessa (Q12 lo estendi anche al JT65)»): DT sospetto in EME. Con «Decode after EME delay» acceso le decodifiche con DT lontano da ~2,5 s hanno un segno «?» (non vengono nascoste); per Q65 (q1-q3) e JT65 (Deep Search/AP) (Primer p.13) | DA FARE (ramo `v172-dt-eme`, src-v172, wsjtx-build-v172; QtTest della regola + foto in --test-mode) | `widgets/displaytext.cpp`, funzione pura nuova `widgets/NbmEmeDt.hpp` |
| 173 | Q65, proposta Q1 («sono d'accordo»): preimpostazioni Q65 per uso (6 m ionoscatter 30A, TEP 15C/30C, QRP 120E, 144 MHz 60C, EME 6 m/2 m 60A, 432 60B, 1296 60C, 10 GHz 60D, aircraft scatter 15B + Max Drift 50 + F Tol 200 + Tx 1000) e riga di avvisi (TX fuori dal filtro, Max Drift 0 sopra 5 GHz con 15 s, F Tol troppo largo su PC lento). Fonti: Quick Start p.2 e p.4, Aircraft scatter p.6, Primer p.10/p.23/p.24. Non cambia la frequenza della radio | DA FARE (ramo `v173-q65-usi`, src-v173, wsjtx-build-v173; QtTest della tabella, foto in --test-mode nelle quattro viste) | `widgets/NbmQ65Presets.hpp` (nuovo), `widgets/mainwindow_nbmmenus.cpp`, `widgets/mainwindow_nbmlayout.cpp` (pillola Aircraft scatter), `translations/wsjtx_it.ts` |
| 174 | Q65, proposta Q2 («sono d'accordo»): meno RAM a 120/300 s. Prima si misura (oggi stimati ~240 MB a 300 s: `s1`, `s1a` x2, `prepared`, `s1w`, tutti fino a 5000 Hz, `q65.f90:387-412`); poi array fino al bordo alto della cascata, `s1a` solo con la media accesa, `s1w` solo con Max Drift 50 | DA FARE (ramo `v174-q65-ram`, src-v174, wsjtx-build-v174; `test_q65_60d_eme`, q65sim a 120/300 s, confronto delle decodifiche prima/dopo sugli stessi file, misura della RAM privata) | `lib/qra/q65/q65.f90`, `lib/q65_decode.f90` |
| 175 | Q65, proposta Q4 (IC8TEM 10/12 sera: «Q4 te l'ho detto io, e lo devi fare»): «Multiple FTOL Q65», oggi solo annunciato nel menu (`mainwindow_nbmlayout.cpp:3130`). Fino a 4 finestre strette (max 8) sulle frequenze dei chiamanti del Pile-up o scelte sulla cascata, in ognuna una decodifica Single con la media; finestre tratteggiate sulla cascata (bozzetto G2). Con 15/30 s su 2 core si saltano le ultime se il tempo finisce (DXpedition W7GJ p.1, JT65A e Q65 p.2) | FATTA il 22/12 con la voce 564 (e' la stessa della 195) | `widgets/mainwindow.cpp`, `widgets/plotter.cpp`, `widgets/mainwindow_nbmlayout.cpp`, `lib/decoder_engine.f90` |
| 176 | Q65, proposta Q3 (IC8TEM 10/12 sera: «Q3 mi serve per il pileup mode»): coda «chi mi chiama» per il Q65 Pile-up, Multi Answer seriale a un solo segnale: prima chi e' a meta' QSO (R+locatore o RRR), poi chi ha piu' periodi in media; dopo N periodi senza risposta (2-4) si passa al successivo; gia' a log esclusi (DXpedition W7GJ p.2-3). Logica pura in `NbmMaLogic.hpp` | DA FARE dopo la 175 (ramo `v176-q65-coda`, src-v176, wsjtx-build-v176; `test_nbm_multianswer_sim` con casi Q65 da 60 s, prova in --test-mode, revisione avversaria) | `widgets/NbmMaLogic.hpp`, `widgets/mainwindow_multianswer.cpp`, `tests/unit/common/test_nbm_multianswer_sim.cpp` |
| 179 | Riquadro rosso (ex 135): nella compatta 1500x950 alto 1-2 righe e non ~100 px; vista normale dopo la compatta non tagliata | FATTA 12/12 (correzione 9646de232 gia' nella 1.9.0, misura nel registro NBM_GRAB 770413079 in rel1100). Foto e misure con `foto-v179.sh dopo` sull'eseguibile 1.10.0: compatta 1500x950 riquadro 27 px (2 righe da 13), 750x726 40 px, normale 1366x728 46 px, normale dopo compatta 1130x700 46 px (alto quanto il testo, non tagliato), compatta 1366x768 27 px. Foto in NBMODES-build/v179-shots/dopo | `widgets/mainwindow_nbmlayout.cpp` (NBM_GRAB) |
| 200 | Tratta aperta come spareggio nella coda MA e nella Caccia (idea da F4NJU/FT8-Autopilot, GPL-3; solo l'idea): a parita' di punteggio prima il CQ con la tratta piu' aperta adesso (ora UTC, banda, distanza, giorno/notte ai due capi); spunta per spegnerlo | FATTA 10/12 notte (ramo `v200-idee-github`, src-v200, installatore di prova 1.7.2-v200), da collaudare | `widgets/NbmSolar.hpp` (nuovo), `widgets/NbmMaLogic.hpp`, `widgets/mainwindow_multianswer.cpp`, `widgets/mainwindow_nbmlayout.cpp`, `widgets/NbmMultiAnswer.*`, `widgets/NbmHunt.*` |
| 201 | «Solo DXCC non confermati su LoTW» (idea da F4NJU/FT8-Autopilot): avanti nella coda MA, filtro nella Caccia; conferme gia' presenti, nessuna credenziale | FATTA 10/12 notte (ramo `v200-idee-github`, src-v200, installatore di prova 1.7.2-v200), da collaudare | `WorkedBefore.*`, `widgets/NbmMaLogic.hpp`, `widgets/NbmHunt.*`, `widgets/NbmMultiAnswer.*` |
| 202 | Ascolto a rotazione delle bande, solo RX (idea da sq5wbw/BANDHOPPER): banda ogni N periodi per notte/alba/giorno/tramonto al mio locatore; TX bloccata (Abilita TX, Tune, CQ) | FATTA 10/12 notte (ramo `v200-idee-github`, src-v200, installatore di prova 1.7.2-v200), da collaudare | `widgets/NbmRxHop.*` (nuovi), `widgets/mainwindow_rxhop.cpp` (nuovo), `widgets/mainwindow_slots.cpp`, `widgets/mainwindow_bandhopping.cpp` |
| 203 | QSO a Wavelog (idea da wavelog/WaveLogGate): coda persistente con nuovi tentativi, niente popup, chiave API nel portachiavi. Da unire in `NbmLogUpload.cpp` (Service::Wavelog) dopo la sessione 152 | FATTA 10/12 notte (ramo `v200-idee-github`, src-v200, installatore di prova 1.7.2-v200), da collaudare | `widgets/NbmWavelogQueue.*` (nuovi), `Configuration.*`, `main.cpp`, `Network/Cloudlog.*` |
| 204 | Manuale: Yaesu FTX-1 MAIN e SUB con due NBMODES e il proxy ftx1_rigwrap di JK1VUZ | FATTA 10/12 notte (ramo `v200-idee-github`, src-v200, installatore di prova 1.7.2-v200) | `manual/manuale-it.md`, `manual/manuale-en.md` |
| 181 | TX nel buco libero (idea «txbest» del firmware sBITX di VU3EXH, scelta da IC8TEM 10/12: «ok apri sessione e compila») | FATTA 10/12 notte (ramo `v181-idee-sbitx`, cartella src-v181, installatore di prova 1.7.2-v181; idea di VU3EXH, codice scritto da zero): pulsante ◀▶, Strumenti, Ctrl+Maiusc+T; centro del buco piu' largo fra 250 e 2950 Hz con le decodifiche degli ultimi 4 periodi, solo a richiesta | `widgets/NbmTxGap.hpp` (nuovo), `widgets/mainwindow_sbitx.cpp` (nuovo), `widgets/mainwindow.{cpp,h}`, test_nbm_sbitx_ideas |
| 182 | Andamento dell'SNR nella coda di Multi Answer e Caccia (idea di VU3EXH: bonus a chi sale, malus a chi cala) | FATTA 10/12 notte (ramo `v181-idee-sbitx`, cartella src-v181, installatore di prova 1.7.2-v181; idea di VU3EXH, codice scritto da zero): +3/-5 (x10 con i km) solo dentro il gruppo, precedenze invariate, opzione in Multi Answer e Caccia | `widgets/NbmMaLogic.hpp`, `widgets/mainwindow_multianswer.cpp`, `widgets/NbmMultiAnswer.*`, `widgets/NbmHunt.*`, `widgets/mainwindow_nbmlayout.cpp`, test_nbm_multianswer_sim |
| 183 | «CQ persi» (idea «Missed CQs» di VU3EXH) | FATTA 10/12 notte (ramo `v181-idee-sbitx`, cartella src-v181, installatore di prova 1.7.2-v181; idea di VU3EXH, codice scritto da zero): Accessori › Finestre, 500 voci al massimo, raccolta solo a finestra aperta, doppio clic per chiamare | `widgets/NbmMissedCq.hpp`, `widgets/NbmMissedCqWindow.*` (nuovi), test_nbm_sbitx_ideas |
| 184 | Protezione SWR: sopra soglia per N secondi -> TX fermata (idea «SWR guard» di VU3EXH) | FATTA 10/12 notte (ramo `v181-idee-sbitx`, cartella src-v181, installatore di prova 1.7.2-v181; idea di VU3EXH, codice scritto da zero): soglia e secondi in Impostazioni › Radio (spenta di serie), timer di ricontrollo; mai provata con la radio (solo test con valori finti) | `widgets/NbmSwrGuard.hpp` (nuovo), `widgets/mainwindow.cpp`, `Configuration.cpp`, test_nbm_sbitx_ideas |
| 185 | Maschera delle portanti fisse nella cascata (idea «BMASK» di VU3EXH) | FATTA 10/12 notte (ramo `v181-idee-sbitx`, cartella src-v181, installatore di prova 1.7.2-v181; idea di VU3EXH, codice scritto da zero): Vista › Aspetto, spenta di serie, solo disegno, salvata fra gli avvii, costo nel log verboso | `widgets/NbmCarrierMask.hpp` (nuovo), `widgets/plotter.{cpp,h}`, `widgets/widegraph.*`, test_nbm_sbitx_ideas |
| 211 | Controllo della stazione (idea da Shack-Doctor di KF0OZX; IC8TEM 10/12: «si procedi»): Aiuto › Controllo della stazione… e `--check`; legge soltanto porte COM, schede audio, altri programmi radio e istanze sulla stessa COM, servizio orario, UDP; «Cosa è cambiato?» con impronta salvata alla prima chiusura regolare (mai password) | FATTA 11/12 (ramo `v211-stazione`, src-v211, wsjtx-build-v211): test_nbm_station_check | `widgets/NbmStationCheckLogic.hpp`, `widgets/NbmStationCheck.*`, `widgets/mainwindow_station.cpp`, `main.cpp`, `Configuration.*` |
| 212 | Blocco della TX fra istanze (idea dal «transmit interlock» di WS-Hub di WA1HCO): opzione spenta di serie, gruppo di blocco, memoria condivisa con nome senza semafori, `TX BLOCCATA DA ISTANZA` nel registro, scadenza da sola (PID sparito: subito; istanza ferma: 20 s) | FATTA 11/12 (ramo `v211-stazione`): test_nbm_tx_lock; prova a vista solo col finto «sto trasmettendo» | `widgets/NbmTxLock.hpp`, `widgets/NbmTxLockShared.*`, `widgets/mainwindow_txlock.cpp`, `widgets/mainwindow.cpp` |
| 213 | Guida «come compilare NBMODES» (idea da JTSDK64 Tools) | FATTA 11/12 (ramo `v211-stazione`): `docs/COMPILARE.md` in italiano e inglese | `docs/COMPILARE.md` |
| 220 | «S Limit» di MSHV per JTMS, ISCAT («Sync») e JT6M nel display MS (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `widgets/NbmMshvEngine.*`, `widgets/NbmPingDisplay.*`, `widgets/NbmMshvSettings.hpp` |
| 221 | Equalizzazione Rx del MSK144 di MSHV: NON FATTA, MSHV la usa solo in tempo reale (revisione avversaria) (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | NON FATTA 11/12: il decoder di MSHV qui gira a fine periodo e msk_144_40_decode tiene spenta l'equalizzazione | nessuno |
| 222 | Riga «nessuna decodifica» nei modi meteor scatter (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `widgets/mainwindow_mshvset.cpp`, `mainwindow.cpp`, `mainwindow_nbmlayout.cpp` |
| 223 | Copia giornaliera del log (14 giorni) ed esporta/importa le impostazioni senza password (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `widgets/mainwindow_mshvset.cpp` |
| 224 | Avvisi ALC sopra meta' scala e potenza sotto la meta' (spenti di serie) (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `widgets/mainwindow_mshvset.cpp`, `mainwindow.cpp` (updateRigMeters) |
| 225 | «Invia 73 dopo RR73» (acceso di serie; spento = log all'RR73 senza 73) (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `DecodedMessageReaction.*`, `mainwindow.cpp` |
| 229 | Avviso «gia' nel log su questa banda e modo» al doppio clic (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `widgets/mainwindow_mshvset.cpp`, `mainwindow.cpp` |
| MSHV 230 | Rapporto di crash (minidump + testo + ultime righe del registro) (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `widgets/NbmCrashReport.*`, `main.cpp` |
| MSHV 231 | Caselle Sh e SWL anche per il MSK144 di MSHV (con gli hash del mio QSO) (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `widgets/NbmMshvEngine.*` |
| MSHV 232 | «Riconosci il periodo» dal doppio clic: gia' presente, aggiunta la prova (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `tests/unit/common/test_qso_reaction.cpp` |
| MSHV 233 | JT65: massimo di decodifiche per periodo (4/8/16/32) (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `lib/jt65_decode.f90`, `lib/decoder_engine.f90`, `DecoderEngine.h` |
| MSHV 234 | Display MS: tavolozza e riga Rx (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | FATTA 11/12 (ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), test `test_nbm_mshv_settings` | `widgets/NbmPingDisplay.*` |
| 178 | FSK441, proposte ancora aperte di `docs/FSK441-proposte.md` (risposte di IC8TEM dell'8/12): 5 CW ID a fine QSO, 7 144,370 di serie e QSY su «CQ 375», 8 sked con 1st/2nd fisso e fine a tempo, 9 durata e tipo del ping, 14 spot a PSK Reporter e cluster, 15 DF massimo nel waterfall, 17 sked da KST e messaggi QRV/TNX; difetto della voce 110 (periodo FSK441 coi tasti di banda). Numero 177 gia' preso (traduzioni) | FATTA 11/12 (ramo locale `v178-fsk441-proposte`, un commit per proposta), da provare in aria: CW ID sentito in radio, QSY con la radio vera, spot su PSK Reporter, sked da KST vero | `widgets/NbmFsk441Seq.{hpp,cpp}`, `widgets/NbmFsk441Rx.hpp`, `widgets/mainwindow.cpp`, `widgets/mainwindow_nbmlayout.cpp`, `widgets/mainwindow_band.cpp`, `widgets/mainwindow.h`, `widgets/NbmPingDisplay.{hpp,cpp}`, `widgets/NbmKstDialog.{hpp,cpp}`, `widgets/plotter.{h,cpp}`, `widgets/widegraph.{h,cpp}`, `widgets/displaytext.cpp`, `widgets/NbmPskHeard.{hpp,cpp}`, `tests/unit/common/test_nbm_fsk441_seq.cpp` |
| 177 | Traduzioni (ex voce 119 di `RIPRENDERE.md` §6 e traduzioni della voce 100 §5): voci nuove dall'ultimo giro in tutte le lingue di `translations/*.ts` e contesto alle voci «senza contesto». Il numero 176 era gia' preso (Q65 Q3) | FATTA 11/12 (ramo `v177-traduzioni`, src-v177, non unito, niente installatore): strumenti node in `tools/traduzioni-v177/` (lupdate con i sorgenti di CMake, senza -no-obsolete, controlli e ritorno indietro se una voce finita si perde; 77 `<message>` fusi separati; copia fra contesti gemelli; verifica di segnaposto, tag, &, spazi e plurali). 233 voci nuove in 19 lingue (de fr es da sv lv pl et ja tr zh zh_TW uk hr ca hu pt pt_BR ru), 77 nelle 15 nuove (nb cs is ro ko th he id ur lt nl ar hi el sk), 3 in italiano; voci senza contesto riempite 23 (6 nelle nuove). Un traduttore e una verifica avversaria per lingua: 152 correzioni in tutto (ro 15, ru 15, pt_BR 10, nl 9, pl 9, sv 8...). xmllint e lrelease senza errori, 0 unfinished in tutte (it 5063, storiche 5031, nuove 2640). Le 128 voci italiane sparite sono testi tolti davvero dal codice. Il setText("Tune") senza tr() segnalato in RIPRENDERE: controllato, ha gia' tr() dal 5/12 (mainwindow.cpp:1780, 5746, 14190, 14575; mainwindow_slots.cpp:616, 667), nessuna voce aperta | `translations/wsjtx_*.ts`, `tools/traduzioni-v177/` |
| 177a | Dubbio trovato dalle traduzioni: la tendina del display MS dice «RX: 1st (odd) only» / «RX: 2nd (even) only» (`widgets/mainwindow_rxperiod.cpp:77-78`), mentre `NbmRxPeriod.hpp` fa «primo» = indice pari | CHIUSA 12/12, non è un difetto: è la scelta di IC8TEM dell'8/12 «TX 1st/odd» / «TX 2nd/even» fissa sul pulsante TX (`widgets/mainwindow_nbmlayout.cpp:9318-9321`); la tendina RX resta coerente col pulsante. Nessun cambio | — |
| 177b | Le 15 lingue nuove (nb cs is ro ko th he id ur lt nl ar hi el sk) avevano ancora 2388 testi originali di WSJT-X non tradotti (2640 voci contro 5031 delle storiche), soprattutto fumetti lunghi | FATTA 12/12 (IC8TEM: «completa, poi archivia»; ramo `v177b-traduzioni` da `rel1100`, worktree src-v177b, un commit per lingua da `1b38b6e71` a `c68c63f7a`, non unito, niente installatore). Ogni lingua divisa in due parti (id 1-1194 e 1195-2388): un traduttore e una verifica avversaria per parte, con regola di coerenza fra le parti (vince la forma del .ts, poi la voce isolata) e allineamento dei nomi dell'interfaccia citati nelle frasi. 658 correzioni delle verifiche (is 107, ar 67, he 58, cs 57, sk 53, lt 51, nb 43, hi 41, th 34, ko 31, ur 28, id 25, nl 25, ro 25, el 13). Tutte 5044 finished e 0 unfinished, xmllint e lrelease senza avvisi. Restano fuori (voci nuove sotto): stringhe già tradotte che citano ancora in inglese nomi ora tradotti; circa 905 voci di it.ts non ancora portate con lupdate nelle altre lingue su `rel1100` | `translations/wsjtx_{ar,cs,el,he,hi,id,is,ko,lt,nb,nl,ro,sk,th,ur}.ts` |
| 177c | Dopo la 177b: nelle 15 lingue nuove alcune stringhe già tradotte prima (fuori dal lotto) citano ancora in inglese nomi dell'interfaccia ora tradotti (es. «Enable Wait features», «My Call», in islandese «Bandavirkni»), e in alcune lingue l'uso di TX/Tx maiuscolo non è uniforme. Da allineare lingua per lingua | DA FARE | `translations/wsjtx_*.ts` |
| 177d | Su `rel1100` it.ts ha 5936 voci, le altre lingue 5031 (nuove 5044): circa 905 voci recenti non sono ancora state portate con lupdate nelle altre lingue, quindi appaiono in inglese. Giro di lupdate (`tools/traduzioni-v177/`) e traduzione come la 177 | DA FARE | `translations/wsjtx_*.ts` |
| 148 | Correzioni JT6M della voce 146 e prove in aria del 10/12 (IC8TEM: «voglio prove di miglioramento del jt6m»): rapporto sempre «26» (durata letta come 0); decoder6m dipendente dal livello dell'audio (righe di 15 s di caratteri a caso, 41 periodi letti solo da MSHV); caratteri non JT6M in TX; cambio di modo a meta' QSO | FATTA 10/12 (ramo `v148-jt6m`, cartelle src-v148/wsjtx-build-v148): durata = larghezza di MSHV, riga mediata esclusa; rumore a livello fisso prima di decoder6m (`NbmJt6mLevel.hpp`); forza JT6M 5/11/15 dB; `clean` prima di gen6m; ping azzerati solo fra JT6M e gli altri modi; nbm_ms_ndecode legge WAV a 12 kHz (NBM_SDB, NBM_GAIN, NBM_NORM); test_nbm_fsk441_seq reportJt6m e jt6mLevel. WAV «solo i ping» da 5 s (prima 2 s, JT6M ne vuole 3,9; IC8TEM: «ma possiamo correggere il salvataggio dei wave a 5sec?»). Anche ISCAT (A e B) e MSKMS come FSK441 (IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»): colonne ISCAT giuste in MshvEngine, scala del rapporto per modo (`Scale`, MSKMS come GetStandardRPT di MSHV), `cleanTx` per ISCAT, ADIF ISCAT/MSK144, test reportMskms e reportIscat, nbm_ms_txgen_prova con argomenti e NBM_AMP/NBM_GAIN/NBM_SEED/NBM_WAV. Macro come MSHV (IC8TEM 11/12: «per i modi MSKMS JT6M ISCAT JTMS prendi da MSHV il sistema delle macro»): finestra Strumenti › Macro MS e pulsante «Macro» (`NbmMsMacrosDialog`), espansione e macro di serie in `NbmFsk441Seq` (gruppo A JTMS/FSK441/ISCAT/JT6M, gruppo B MSKMS), auto-sequenza con locatori, RSQ e RR73, JTMS come FSK441; JT65 A/B/C e short anche senza funzioni VHF (`nbmJt65Vhf`). Resta da fare: i clic automatici da 0,2 s del display MS sono inutili in JT6M; macro per Q65 e MSK144 a 77 bit se servono; Tx7 di MSHV (CQ con la QRG e QSY automatico) | `widgets/NbmJt6mLevel.hpp`, `widgets/NbmMshvEngine.cpp`, `widgets/NbmFsk441Seq.*`, `widgets/mainwindow_nbmlayout.cpp`, `tools/mshv_ms/ms_ndecode.cpp`, `CMake/Mshv.cmake`, `tests/unit/common/test_nbm_fsk441_seq.cpp`, `widgets/NbmPingWav.hpp`, `tests/unit/common/test_nbm_ping_wav.cpp`, `widgets/mainwindow_qso.cpp`, `tools/mshv_ms/prova_txgen.cpp`, `widgets/NbmMsMacrosDialog.*`, `widgets/mainwindow.cpp`, `widgets/mainwindow.h`, `widgets/mainwindow_modes.cpp`, `widgets/mainwindow_nbmmenus.cpp`, `CMake/Sources.cmake`, `translations/wsjtx_it.ts` |
| 230 | Taratura automatica dell'ALC col Tune (idea da Decodium 4 di IU8LMC; IC8TEM 11/12: «... 230 , procedi»): Strumenti › Taratura dell'ALC col Tune…, ALC voluto nella scheda Varie, al massimo 25 s, Vol TX rimesso com'era se non riesce | FATTA 11/12 (ramo `v230-decodium`, src-v230, wsjtx-build-v230): test_nbm_decodium | `widgets/NbmDecodiumIdeas.hpp` (alccal), `widgets/mainwindow_decodium.cpp`, `widgets/mainwindow_nbmlayout.cpp` (nbmAlc) |
| 231 | Vol RX automatico e avviso di ingresso saturo (idea da Decodium 4) | FATTA 11/12 (ramo `v230-decodium`, src-v230, wsjtx-build-v230): test_nbm_decodium | `Audio/RxGain.hpp`, `Audio/AudioDevice.hpp`, `widgets/mainwindow_decodium.cpp`, `widgets/mainwindow.cpp` (dataSink) |
| 232 | Priorita' dei processi su Windows (idea da Decodium 4): NBMODES e decoder sopra il normale, fase tardiva sotto | FATTA 11/12 (ramo `v230-decodium`, src-v230, wsjtx-build-v230): test_nbm_decodium | `widgets/mainwindow_decodium.cpp` |
| 233 | «Cerca nelle impostazioni» sopra le schede (idea da Decodium 4) | FATTA 11/12 (ramo `v230-decodium`, src-v230, wsjtx-build-v230): test_nbm_decodium | `widgets/NbmSettingsSearch.*`, `Configuration.cpp` |
| 234 | Storico delle decodifiche da ALL.TXT con filtri ed esportazione CSV (idea da Decodium 4) | FATTA 11/12 (ramo `v230-decodium`, src-v230, wsjtx-build-v230): test_nbm_decodium | `widgets/NbmDecodeHistory.*`, `widgets/mainwindow_decodium.cpp` |
| 235 | DXpedition in corso dal calendario DXCAL/NG3K nell'elenco DXpedition (idea da Decodium 4) | FATTA 11/12 (ramo `v230-decodium`, src-v230, wsjtx-build-v230): test_nbm_decodium | `widgets/mainwindow_decodium.cpp`, `widgets/mainwindow_nbmlayout.cpp` (finestra Ricercati), `widgets/mainwindow.cpp` (nbmDailyUpdates) |
| 236 | Fino a 3 destinatari UDP in piu' (idea da Decodium 4) | FATTA 11/12 (ramo `v230-decodium`, src-v230, wsjtx-build-v230): test_nbm_decodium | `Network/MessageClient.*`, `widgets/NbmExtrasPage.*` |
| 237 | RR73 ripetuto al corrispondente debole, FT8/FT4/FT2, spento di serie (idea da Decodium 4) | FATTA 11/12 (ramo `v230-decodium`, src-v230, wsjtx-build-v230): test_nbm_decodium | `widgets/mainwindow.cpp` (guiUpdate, blocco is_73), `widgets/mainwindow_qso.cpp` (pulizia DX rimandata), `widgets/mainwindow_decodium.cpp` |
| 291 | Vista JTDX: casella «Nascondi» accanto a «Ricercati» per togliere le righe nominativi/locatori/paesi (IC8TEM 11/12: «mi metti un tickbox che faccia scomparire le righe del wanted») | FATTA 11/12 (ramo `v291-nascondi-filtri` da rel190, src-v291, wsjtx-build-v291): foto in --test-mode righe visibili/nascoste a 1440x900, 1366x768, 1024x768; non provato il clic dal vivo | `widgets/mainwindow_nbmlayout.cpp` (nbmApplyJtdxLayout), `translations/wsjtx_it.ts` |
| 90 | IC8TEM 9/12: «se io clicco con tasto destro su Abilita TX ed il campo del nominativo è compilato con un call, appena vedi quel call prima di applicare i filtri, passi in trasmissione per un numero di volte pari al watchdog. Poi riprendi ad attendere». Aggancio del nominativo: tasto destro su Abilita TX (stesso pulsante in tutte le viste) con Nominativo DX pieno arma/disarma (bordo arancione, scritta «In attesa di …» nella barra in basso, fumetto); ogni riga decodificata passa PRIMA dei filtri (`nbmCallArmCollect` prima di `nbmDecodeStatsLine`); a fine decodifica lo scatto prepara la chiamata come il doppio clic (`processSyntheticMessage`) e accende Abilita TX; al massimo watchdog×60/(2×periodo) cicli (watchdog spento = 6 min), poi TX spenta e di nuovo in attesa (resta armato); se il QSO va avanti prosegue l'auto-sequenza normale; disarmo con QSO nel log, Halt TX o tasto destro; non scatta con Fox/Hound, Multi Answer, Caccia o QSO in corso con un altro. Righe «AGGANCIO:» nel registro | scritto (ramo `v90-aggancio`), QtTest `test_nbm_call_arm`; da provare in aria | `widgets/NbmCallArm.*`, `widgets/mainwindow_nbmcallarm.cpp`, agganci di una riga in `mainwindow.cpp`/`mainwindow_slots.cpp` |
| 91 | Proposta di IZ0JNY Ivan De Cesaris: con la radio collegata via TCI (SunSDR/ExpertSDR) NBMODES regola da solo il guadagno di ricezione per avere il livello d'ingresso giusto. Spunta «Allow NBMODES to adjust AGC» / «Consenti a NBMODES di regolare l'AGC» in Impostazioni › Radio sotto il riquadro CAT (solo TCI, `NBM/TciAutoAgc`, **spenta di serie**). Regolatore lento in `Audio/NbmTciAgc.hpp` (funzione pura): media della barretta (`m_px`) per periodo, bersaglio 30 dB, isteresi ±6/±3 dB, un passo (max 3 dB) ogni 2 periodi di sola ricezione, periodi con TX/Tune scartati, sovraccarico (picco ≥ 85) sempre in giù. Il TCI applica il passo a `agc_gain:<rx>,<dB>;` entro ±20 dB dal valore letto all'avvio (se manca lo chiede con `agc_gain:<rx>;`), mai in TX; manopola girata dall'operatore = il suo valore resta e la regolazione si ferma finché la spunta non si spegne o la radio non si richiude (10/12, scelta di IC8TEM; la risposta al nostro comando, anche se la radio la limita, non conta come manopola); spegnendo la spunta o chiudendo la radio il valore torna com'era | scritto (ramo `v91-tci-agc`), QtTest `test_nbm_tci_agc`; da provare su SunSDR/ExpertSDR veri (portata di `agc_gain` da verificare) | `Audio/NbmTciAgc.hpp`, `Transceiver/TCITransceiver.*` (+ slot in `Transceiver.hpp` e involucri), `Configuration.*`, `mainwindow_nbmlayout.cpp` (`nbmTciAgcFeed`), 1 riga in `mainwindow.cpp` (`dataSink`) |
| 96 | MSK144, display MS: il clic e la decodifica automatica di fine periodo davano righe del periodo nuovo con l'ora del periodo vecchio (log di IC8FAX del 9/12: «161630 … CQ IK8IUQ» alle 16:17:00, ma IK8IUQ trasmetteva nei periodi :00 e il suo segnale è solo nei WAV 161700/161800/161900; i nomi dei WAV erano giusti, controllati con le righe W 151800, 160100, 174930 e con i periodi di TX). Causa: `nbm_msk144_pick` gira in un thread a parte e chiama lo stesso `mskrtd` di `hspec` (tempo reale), che ha stato `save` (cdat, rumore, dupe-check); il `pickMutex` serializzava solo i clic fra loro. Correzione: lock comune `lib/nbm_mskrtd_lock.c` per ogni chiamata a `mskrtd` (il clic lo prende per finestra, non per clic intero, e cede il passo quando `hspec` aspetta: il tempo reale aspetta al più una finestra); in modalità clic `mskrtd` rimette a fine chiamata lo stato del tempo reale (tsec0, periodo, rumore, dupe-check) | scritto (ramo `v96-wav-nome`), QtTest `test_mskrtd_threads` (senza correzione: il tempo reale perde la sua decodifica; con: righe identiche, nessuna riga rubata, `hspec` fermo al più 574 ms con clic di 22 s); prova in --test-mode (clic in thread sul WAV di esempio: 094000 K1JT WA4CQG); da provare in aria in MSK144 senza TX | `lib/mskrtd.f90`, `lib/hspec.f90`, `lib/nbm_mskpick.f90`, `lib/nbm_mskavg.f90`, `lib/nbm_mskrtd_lock.c`, `CMake/Sources.cmake`, `tests/unit/msk/` |
| 95 | IC8TEM 9/12 sera: «ti devo chiedere un ridimensionamento della finestra per msk144 con stile mshv: troppo spazio perso» (foto di IC8FAX: Tx1-Tx6 lunghi tutta la riga, comandi su 4 righe con la meta' destra vuota, decodifiche basse, colonna Tono/Contrasto quasi vuota) | FATTA 9/12 (ramo locale `v95-mshv-msk144-compatta`): solo nella vista MSHV con un modo MS (MSK144, FSK441, JTMS, ISCAT...) i comandi (F Tol/Rx/Rapporto/T-R, Auto Seq/Log QSO/Cancella/Ignora, Genera messaggi/BP/Menu'/Watchdog) passano a destra di Tx1-Tx6, che diventano larghi quanto «SM7WW IC8FAX R-03»; via il nome della radio (doppione della fascia), il buco dopo «F Tol» (allineamento di colonna) e i collegamenti «Vista ›» delle righe Modo/Banda; display MS da 112 px a 129 (finestra 1000) - 144 (1080), colonna Tono/Contrasto da 112 a 86 px. Se la finestra non e' abbastanza larga (misura della scheda, 24 px di margine) resta la scheda di prima. Attivita' di banda/Messaggi Tx: 1920x1080 da ~160 a ~300 px, 1600x1000 da ~180 a ~250 px, 1366x768 la scheda prima scorreva (comandi fuori vista), ora entra tutta. Altre viste e altri modi invariati (foto di controllo). QtTest `test_nbm_mshv_ms_card` | `widgets/NbmMshvMsCard.hpp` (nuovo), `widgets/mainwindow_nbmlayout.cpp`, `widgets/mainwindow.h`, `widgets/NbmPingDisplay.{cpp,hpp}`, `tests/unit/common/test_nbm_mshv_ms_card.cpp` (nuovo), `tests/unit/common/CMakeLists.txt` |
| 99 | IC8TEM 9/12 sera: «il bottone wait and pounce va inserito ovunque, così come il bottone locatori e dx. poi questi bottoni vanno anche inseriti nel menu a tendina. se mancano altre impostazioni dal menu a tendina, verifica e le inserisci». Una sola azione Wait and Pounce (`nbmActWaitPounce`, spunta = `pounce` di WSJT-X, prima solo tasto destro su Abilita TX, ora aggancio voce 90): pulsante «W&P» nelle quattro viste (normale accanto a Caccia, fascia compatta/MSHV, griglia JTDX riga 5) e voce con spunta nel ☰ e in Accessori › FT8/FT4; solo nei modi con risposta al CQ (FT8, FT4, FST4, Q65, MSK144 e modi MS, JT65, JT9). Locatori e DXCC: azione `nbmActGridWindow` nel ☰ e pulsante «DXCC…» nella vista JTDX (mancava). Verifica del ☰ (`docs/MENU-VERIFICA-99.md`): aggiunte NB2, recupero drift e drift massimo, AP storico (Decodifica), Filtri accesi e Lavorato per gruppo (Strumenti), modi MS di MSHV ed EME (Decodifica › Modo), durata di Accorda (Strumenti › Potenza TX e ROS); Log… in File › Log, benchmark e «Chi mi chiama» al loro posto (niente più «voce non prevista») | scritto (ramo `v99-wp-menu`), QtTest `test_nbm_wait_pounce`, prova a programma avviato `NBM_WP_CHECK` TUTTO OK a 1920×1080 e 1366×768; da provare in aria | `widgets/NbmWaitPounce.hpp`, `widgets/mainwindow_waitpounce.cpp` (nuovi), poche righe in `mainwindow.cpp`/`.h`, `mainwindow_nbmlayout.cpp`, `mainwindow_nbmmenus.cpp` |
| 9 | MSK144, resto della voce 9 (IC8TEM 8/12): interruttore «Somma delle trame dentro il ping» (di serie acceso) per WSJT-X e MSHV, mai medie fra ping o periodi; scritta «Automatico (WSJT-X + MSHV)» corretta; prova `test_msk144_frame_sum`, banco con `NBM_MSK_SINGLE` | scritta, compila, 46 prove MSK144 passano, provata in laytest 9/12 (menu, log, WAV decodificato accesa e spenta) (ramo `v9-msk144`); somma accesa = decodifiche identiche alla 1.5.0, spenta a −2 dB 9/280 contro 264 (ping 0,1 s) e 23 contro 280 (0,3 s) | `lib/nbm_mskavg.f90`, `lib/mskrtd.f90`, `lib/msk144spd.f90`, `lib/msk40spd.f90`, `mshv/HvDecoderMs/decodermsk144.cpp`, `decodermsk40.cpp`, `widgets/mainwindow_nbmlayout.cpp` |
| 80 | ~~Own Echo come MSHV-IC8TEM (IC8TEM 8/12: «Come MSHV»): aggiungere il Tx Shift alla correzione, come fa MSHV~~ FATTA 9/12 (ramo locale `v80-echo-txshift`): la formula (RX = Sked + eco propria, TX = Sked + Tx Shift) c'era gia' dal banco 25-27-76 (4bdf5904d); ora sta in un header puro `widgets/nbm_echo_txshift.hpp` usato da `Astro::dopplerCorrection` e provato con `test_echo_txshift` (shift 0, +2 MHz, -600 MHz, ±999,999 MHz, con e senza Doppler, scarto dell'eco in audio, passo della radio). **Trovato e corretto**: `correction.shift` copiava `ibShift` prima di leggerlo (e `ibShift` non era inizializzato): al primo aggiornamento o appena si accendeva o cambiava il Tx Shift lo scarto dell'eco (CFOM/Own Echo) usciva di milioni di Hz per un giro. Corretta anche la riga «Tx» dello sked nella finestra Astro, che seguiva il Tx Shift solo al cambio di frequenza (`show_sked_tx`). Manuale it/en e guida en (Own Echo) aggiornati; nessuna stringa nuova | scritta, compila, `test_echo_txshift` 13/13 e `test_astro` 24 passate (1 saltata come prima), provata in --test-mode 9/12: modo Echo, Proprio Eco, Tx Shift 2 MHz, sked Rx 144,120 / Tx 146,120 (foto in `NBMODES-build/v80-shots`) | `widgets/astro.cpp`, `widgets/astro.h`, `widgets/nbm_echo_txshift.hpp`, `tests/unit/common/test_echo_txshift.cpp` |
| 81 | Osservazione O1 di IC8TEM: a «MIOCALL DX R <locatore>» Tx4 risponde sempre RR73 per quel QSO, qualunque sia la scelta RRR/RR73 salvata (effetto `ForceRr73ForPartner`). O2 (righe grigie) non e' un difetto: «Colora ogni riga» era stato riacceso a mano dopo la revisione 2 delle impostazioni di serie | fatta 8/12 (55a662494 + 747ac4887), QtTest `rogerGridForcesRr73`; da collaudare in aria | `DecodedMessageReaction.cpp`, `widgets/mainwindow.cpp` |
| 82 | Osservazione O5 di IC8TEM: il DX in corso spariva da Attività di banda con i Filtri e «solo novità». Ora il DX in corso (casella DX Call o QSO aperto) passa sempre; «R-10», «73», «RR73» non contano più come locatori, quindi con «solo novità» rapporti e 73 seguono il mittente come i CQ | fatta 8/12 (1576f6839), QtTest in `test_nbm_decode_filter`; da collaudare a vista | `logbook/NbmFilters.hpp`, `widgets/mainwindow_nbmlayout.cpp` `nbmFilterAccepts` |
| 83 | Osservazione O9 di IC8TEM (in testa alla compilazione): disposizione MSHV con lo spettro (waterfall) di WSJT-X/JTDX dentro la finestra fuori dai modi MS, il display MS solo nei modi MS (si riallinea a ogni cambio di modo); margini a zero e spaziature a 2 pixel in tutta la finestra | scritto e compilato, provato a vista (FT8, MSK144, ritorno alla vista normale) | `widgets/mainwindow_nbmlayout.cpp` `nbmApplyMshvLayout`/`nbmMshvSyncContent`/`nbmMshvTighten`, `widgets/widegraph.cpp` `nbmSetHost` |
| 84 | Osservazione O9, punto 3: Strumenti › Prove e confronti › MSHV in parallelo, gemella di JTDX in parallelo: copia dell'MSHV scelto (fra quelli trovati in C:/MSHV*, D:/MSHV*, Programmi) con CAT e PTT a None, senza file di rete/misuratore/LoTW, confronto delle decodifiche dal suo AllTxtMonthly nel registro, copia cancellata alla chiusura | **provato con MSHV vero il 9/12 (ramo `v84-mshv`)**: copia di C:/MSHV-IC8TEM-NEW (2.76.7) avviata da `--test-mode --rig-name=laytest-v84`, finestra sullo schermo (non iconizzata), file originali di MSHV invariati (md5). Corretti: (1) l'uscita audio veniva tolta dalla configurazione, e senza la riga MSHV sceglie da se' l'uscita (la USB Audio CODEC della radio): ora `default_out_dev=None`; (2) controllo della copia prima dell'avvio (`mshvSettingsAreSafe`: COM, radio, uscita audio a None, niente `net_rig_srv_port`, niente chiavi doppie; se fallisce MSHV non parte e la copia si cancella); (3) senza decodifiche di MSHV il verboso lo dice una volta al minuto; (4) allo spegnimento MSHV puo' non chiudersi al WM_CLOSE: 2 s di attesa invece di 8 (programma fermo), poi chiusura forzata, e la cancellazione della copia si ritenta. Provati: spegnimento come dal menu (`NBM_MSHVPAR_STOP_S`, MSHV chiuso in 0,4 s, copia cancellata, nessun processo MSHV rimasto) e chiusura di NBMODES (copia cancellata). **Non provato**: le righe «CONFRONTO MSHV» con decodifiche vere (di notte la radio era su una frequenza muta e laytest non ha scheda audio: MSHV non ha scritto AllTxtMonthly, nessun errore); scelta fra piu' MSHV dal menu (serve il clic) | `widgets/NbmMshv.*`, `widgets/NbmMshvConfig.hpp`, `widgets/mainwindow_nbmlayout.cpp`, prova `test_nbm_settings_keep_keys` (2 casi nuovi) |
| 85 | Osservazione O10 di IC8TEM: casella «poi CQ» accanto a «Ripetizioni senza risposta» (Impostazioni › Generale, `NBM/AutoSeqRepeatsCq`, **spenta di serie**): spenta = finite le ripetizioni si ferma la TX (Abilita TX spento, DX resta); accesa = come la 1.5.0 (DX cancellato e CQ). Cambia il comportamento di serie rispetto alla 1.5.0 | scritto e compilato, da provare in aria | `Configuration.cpp`, `widgets/mainwindow.cpp` (`guiUpdate`, partenza TX), manuali it/en |
| 86 | IC8TEM 9/12 (urgenza massima, «0 mostrate su 59» con i Filtri della 1.5.1): la causa era «solo nuovi (banda)» acceso, che dopo O5 nasconde tutti i paesi e quadrati gia' lavorati (RR73/73/rapporti non contano come locatori). Ora nella vista compatta il tasto destro su Filtri apre il menu con Finestra Filtri, Solo stazioni LoTW, Nascondi gia' lavorati, Lavorato = gruppo di bande e Solo nuovi DXCC o quadrati; «Locatori e DXCC…» accanto a Filtri (O8); nella finestra Filtri la riga «Lavorati» con il gruppo di bande; il registro scrive continenti, solo nuovi e solo LoTW quando i filtri si accendono | scritto e compilato (ec0145d63), provato a vista | `widgets/mainwindow_nbmlayout.cpp` `nbmAddGeneralFilterActions`, `nbmBuildCompact` |

Bozzetti salvati l'8/12 (ricostruiti da quelli mostrati in chat): `docs/bozzetti/MSHV-approvato.*` (voce 67),
`docs/bozzetti/Compatta-v4-approvato.*` (voce 64, gia' compilata nella 1.4.2), `docs/bozzetti/Filtri-unica-approvato.*`
(voce 65). Il bozzetto di «Info nominativo» (voce 66) non e' ancora stato fatto: si disegna su richiesta.

## Capitolo 1 – commit compilati (o in compilazione) e da collaudare in aria

Gia' nelle versioni 1.4.0/1.4.1 o sul ramo `cloud-claude`. Si provano in aria (o a vista, dove indicato) e si
segnalano i difetti. Le voci marcate «scritto, da compilare» sono finite ma non ancora passate dalla CI.

| N. | Titolo | Dimensione | File principali |
|---|---|---|---|
| 14 | ~~Traduzioni delle stringhe nuove nelle 19 lingue straniere~~ FATTA 6/12 (2af220b, cloud-claude) — collaudo a vista. Ripresa 9/12 notte (ramo `v14-traduzioni`): le 21 stringhe entrate dopo la 1.5.x solo in italiano (ripetizioni senza risposta «poi CQ» O10, Filtri della compatta voce 86, MSHV in parallelo e `nbm::MshvCompanion`) tradotte in tutte le 19 lingue (21 per lingua, 399 in tutto); lrelease senza errori, ogni lingua da 4707 a 4728-4729 voci. Restano vuote di proposito solo voci non da tradurre (numeri, bande, nomi di modi, scorciatoie: hu 58, ja 92, ru 88, zh 88, zh_TW 161) e i 5 duplicati gia' presenti in MainWindow (Hunt W&&P+, Shift+F6, FT8 Activity, Forever, %1 days) che lrelease scarta | media | `translations/wsjtx_*.ts`, `tools/update-translations.py` |
| 15 | ~~FT8 Activity: togliere il doppione e auto-mercoledì sul comando vero~~ FATTA 6/12 (13dbbd3 + 32d089f), finita 10/12 con la voce 112 (ramo `v112-ft8-activity`) | breve | `widgets/mainwindow_nbmlayout.cpp` `nbmSetFt8Activity`/`nbmSetupAircraft`/`nbmActivityCheckWindow` |
| 16 | ~~Modi per regolamento applicati davvero + estratto ADIF del mercoledì~~ FATTA 7/12 (1.4.0): avviso all'avvio della TX ed estratto FT8Activity_<data>.adi; aperta la domanda «solo avviso o blocco» | media | `widgets/mainwindow_nbmlayout.cpp` `nbmFirstRun`, `widgets/mainwindow.cpp` `set_mode`, `widgets/mainwindow_band.cpp` |
| 17 | ~~Pillola EME nelle bande (solo Q65/JT65, airscatter spento)~~ FATTA 7/12 (1.4.0) | breve | `widgets/NbmStrips.cpp`, `widgets/mainwindow.cpp` (pillole), `widgets/mainwindow_nbmlayout.cpp` `nbmSetupAircraft` |
| 30 | ~~V4 errori di rete nel riquadro Stato, niente popup~~ FATTA 7/12 (84016b6 + d7abd35, 1.4.0/1.4.1); resta il controllo degli indirizzi a fine modifica | media | `widgets/mainwindow.cpp` `networkError`, `Network/PSKReporter.*`, `widgets/mainwindow_nbmlayout.cpp` |
| 32 | ~~V6 rotella sui campi solo dopo un clic~~ FATTA 6/12 (7fed7bf + 32d089f) | breve | `widgets/SettingsDialogLayout.cpp`, `Configuration.cpp` `register_settings_focus_page` |
| 33 | ~~V7 righe nuove di serie aggiunte una volta sola~~ FATTA 7/12 (8dc3152, 1.4.0) | media | `models/FrequencyList.cpp`, `models/FrequencySuggestions.hpp`, `Configuration.cpp` |
| 35 | ~~V10 prova WAE con IH9 e cty.dat vero~~ FATTA 6/12 (1cdaedc) — solo prova automatica | breve | `tests/unit/logbook/test_ad1c_cty.cpp` |
| 37 | ~~JTDX-2: filtro «nascondi il mio continente»~~ FATTA 6/12 (c9a9147, cloud-claude) | breve | `widgets/mainwindow_nbmlayout.cpp` `nbmFilterAccepts`, `logbook/NbmFilters.hpp` |
| 38 | ~~D4 verifica di decoder SD e superldpc~~ FATTA 6/12 (prova test_nbm_ft8_sd_sldpc, cloud-claude) — solo prova automatica | breve | `lib/ft8var/ft8bvar.f90`, `lib/superldpc/`, test nuovo |
| 46 | ~~L4 manuale in tutte le lingue~~ FATTA 6-7/12: 20 lingue (cloud-claude, ultima 17d6c3f), PDF + finestra Aiuto › Manuale NBMODES… — 9/12 notte (ramo v46-manuale): le 19 lingue diverse da it/en portate in pari con manuale-en 1.5.0 (capitoli «Novità 1.5.0» e «Novità 1.4.1/1.4.2», ripetizioni/poi CQ, FT8 Activity giorno-orario/ADIF/locatore, cluster DM4X, CALL3 fissi); **HTML e PDF da rifare**: manca pandoc sulla macchina (qt-anchors ora è in node, 21bd5a660) — collaudo a vista | lunga | `manual/` |
| 59 | ~~Benchmark dei decoder FT8 (totale, passate beta8, SD, LDPC) — richiesto 6/12 «appena dopo le traduzioni»~~ FATTO 6/12 (3aa6789, cloud-claude) | media | `lib/nbm_srcstat.f90`, `widgets/NbmDecoderBench.*` |
| 60 | ~~Vista compatta per due istanze affiancate (chat NBMODES-MINIMAL, «dopo le traduzioni, prima del 37»)~~ FATTA in parte 6/12 (cloud-claude): riga dei comandi con ☰, tendine Banda/Modo, colore dell'istanza, colonna destra stretta con Multi Answer; **8/12 sera (ramo locale `v60-istanze`): corpo G19 (scelto da IC8TEM come il piu' compatto) — colonna destra 316 px con DX, Tx1-Tx6 su due colonne, 8 pulsanti e scheda Multi Answer del bozzetto, colonna Paese, titolo e icona nel colore dell'istanza, fascia in basso, livello a barretta accanto a Filtri**; 9/12: provata a 1920 con due istanze, corretti crash e pulsanti sopra Tx3-Tx6; restano scala 500-3000 Hz, striscia dello Spettro e 1366x768 (vedi «Vista compatta: cosa manca») | media | `widgets/mainwindow_nbmlayout.cpp` `nbmBuildCompact`/`nbmApplyCompact`, `widgets/NbmInstance.hpp` |
| 52 | ~~FT8 da JTDX rc9: compensazione AGC (AGCc) e DT center automatico~~ FATTA 7/12 (34e6fdc); IC8TEM 8/12: «Nella 1.4.2» — **compilata nella 1.4.2** (bozza v1.4.2, run 48020166204), spenta di serie | media | `lib/ft8_engine_kernel.f90`, `widgets/mainwindow.cpp` |
| 54 | ~~Passate SWL separate quando si e' solo in ascolto~~ FATTA 7/12 (cloud-claude) — **scritto, da compilare** | breve | `widgets/mainwindow.cpp` (menu cicli FT8), `lib/ft8var/ft8_decodevar.f90` |
| 64 | ~~Correzioni dopo l'uscita della 1.4.1 (8/12 mattina, schermate di IC8TEM)~~ FATTA 8/12 (cloud-claude) — **compilata nella 1.4.2** (bozza v1.4.2): righe FT8 col DT negativo in colonna e pallino dopo 22 caratteri; colore delle novita' nel carattere col pallino anche senza «colora ogni riga»; vista normale con volumi in colonna a destra di Tx1-Tx6; vista compatta (bozzetto v4): pulsanti 2x3 al posto di frequenza/orologio doppi, Tx1-Tx6 stretti, volumi in colonna, pulsante «Filtri» nella fascia (clic accende/spegne, tasto destro apre la finestra) — **aggiunte 8/12 mattina, compilate nella 1.4.2**: novita' con lo sfondo su tutta la riga; manuale «tema scuro: righe grigie e in grassetto» (21 lingue); pulsanti grandi piu' piccoli (10 pt); sigla a priori dopo il paese anche quando arriva prima; pallino nel primo carattere dopo la riga grigia del periodo | media | `widgets/NbmJtdxLine.hpp`, `widgets/displaytext.cpp`, `widgets/mainwindow_nbmlayout.cpp` `nbmApplyCompact`/`nbmSetCardCompact`/`nbmBuildCompact` |
| 55 | ~~Avviso dei blocchi audio persi~~ FATTA 7/12 (cloud-claude): avviso a video; ~~decodifica comunque con 46 blocchi su 52~~ FATTA 9/12 (ramo v55-blocchi): fino a 6 blocchi su 52 mancanti (FT4: 1 prima del passo di decodifica) riempiti di silenzio e decodifica con l'ora del periodo giusto, solo per periodi cominciati al cambio di periodo; barra di stato e registro «Decodifica con N/52 blocchi» — **compilato, da collaudare in aria** | media | `Detector/Detector.cpp`, `widgets/mainwindow.cpp` `dataSink` |
| 56 | ~~Azzeramento fittizio del log valido anche per il «gia' lavorato»~~ FATTA 7/12 (d97cab3, cloud-claude) — **scritto, da compilare** | media | `widgets/NbmLogWindow.*`, `logbook/logbook.*`, `DecodeClassification.hpp` |
| 55 | ~~Avviso dei blocchi audio persi~~ FATTA in parte 7/12 (cloud-claude): avviso a video; resta la decodifica comunque con 46 blocchi su 52 (IC8TEM 8/12: «Decodifica lo stesso», con avviso) — **scritto, da compilare** | media | `Detector/Detector.cpp`, `widgets/mainwindow.cpp` `dataSink` |
| 56 | ~~Azzeramento fittizio del log valido anche per il «gia' lavorato»~~ FATTA 7/12 (d97cab3, cloud-claude); **verificata e provata 9/12 (ramo `v56-azzera`)**: tutti i punti del «gia' lavorato» passano da `LogBook::match` sul database di `WorkedBefore`, che con l'azzeramento acceso non carica i QSO prima della data (colori DXCC/quadrato nuovi, Nascondi e Ignora lavorati prima, gruppi di bande HF/VHF-up, Filtri «solo nuovi», cluster). Corretti: la data si legge in un modo solo (`nbm::parseLogResetUtc`, solo cifre: prima «2026-12-05 12:00» filtrava la vista ma era scartata dal «gia' lavorato»; data impossibile = nessun filtro, in rosso nella finestra Log, fumetto nuovo in 20 lingue); data combinata con Impostazioni › Generale in `nbm::logResetFrom`; cache degli stati gia' lavorati rifatta a ogni ricarica del log. Prova `test_nbm_log_reset_sim` (log finto, azzeramento acceso/spento, stesso giorno al secondo, gruppi di bande, guardia VHF-up, QSO nuovo durante l'azzeramento) passata con `test_nbm_worked_group_sim` e `test_worked_before_adif`; a vista in laytest-v56: caricati solo i 2 QSO dopo la data | media | `logbook/WorkedBefore.*`, `widgets/NbmLogWindow.cpp`, `widgets/mainwindow_nbmlayout.cpp` (`nbmApplyLogFilter`), `tests/unit/common/test_nbm_log_reset_sim.cpp` |
| 57 | ~~Finestra Log: invio a Club Log, LoTW ed eQSL~~ FATTA 7/12 (cloud-claude; anche QRZ Logbook) — **scritto, da compilare** | media | `widgets/NbmLogWindow.*`, `widgets/NbmLogUpload.*` |
| 58 | Linux: Arch Linux ARM aarch64 e Arch/Manjaro/EndeavourOS x86_64, installatore e archivio portatile con Qt 5.15 e OpenSSL 3.5 propri — IN COMPILAZIONE 7/12 (1.4.1); **9/12 (ramo `v58-arch`): un PKGBUILD per architettura** (`packaging/archlinux/PKGBUILD` x86_64, `packaging/archlinuxarm/PKGBUILD` aarch64, file comuni qt5-build.sh/nbmodes.sh/LEGGIMI in `packaging/archlinux/`), pkgver 1.6.0; workflow rinominato `nbmodes-archlinux.yml`, **solo a mano** (workflow_dispatch: architettura entrambe/x86_64/aarch64, aarch64 su macchina GitHub arm64 o, a scelta, con QEMU) o chiamato dal collaudo (che chiede solo x86_64, come voleva IC8TEM l'8/12); niente piu' partenza da sola sul push di cloud-claude. Qt5 non e' nei repository di Arch, quindi niente qt5-base/qt5-multimedia/qt5-serialport fra le dipendenze: Qt 5.15 e Hamlib 4.7 vanno dentro il pacchetto. Provato qui solo: `bash -n` dei due PKGBUILD e degli script, lettura del YAML con node, matrice per le 6 combinazioni. **NON VERIFICATO: serve un push e un'esecuzione del workflow su GitHub per sapere se i pacchetti si compilano davvero (la prima Qt 5.15 aarch64 1-2 ore; con QEMU rischia il limite di 6 ore); il push lo decide IC8TEM** | lunga | `packaging/archlinux/`, `packaging/archlinuxarm/`, `.github/workflows/nbmodes-archlinux.yml`, `.github/workflows/nbmodes-collaudo.yml` |

Fatte nella 1.4.1 senza un numero proprio (richieste del 7/12), anch'esse da collaudare in aria:
- Hamlib ramo 4.7 (4.7.3 in prova): correzioni Elecraft K3/K3S/K4 (problema `OM;` del K3: prima Handshake «Nessuno»);
- Notifiche come JTDX (serie chiara/scura, «Colori predefiniti», «Mostra DX»); file delle impostazioni di serie;
- vista compatta 2x3 con ☰ Operativi, frequenza e orologio grandi, «TX 00/30» cliccabile;
- righe di decodifica in stile JTDX (carattere di controllo, LoTW, paese, sigla a priori);
- finestra Log come MSHV-IC8TEM; importazione ADIF senza doppioni; RX che segue il DX;
- MSK144: ping di WSJT-X subito, decodifica automatica dei ping appena finiti, decodifiche dei clic in Attivita' di
  banda, pannello «Periodo precedente», 0 dB mobile sulla barra MS (MSK144, FSK441).

Dal tracker Excel `NBMODES-commit-tracker-2026-12-04.xlsx` (foglio «Compilati», fermo al 5/12 ore 13:50, 1.3.20-local):
commit gia' compilati nelle 1.3.x e mai segnati come provati. Accanto: il residuo stimato nel tracker e
[RX]/[TX] = collaudo in ricezione / in trasmissione.

Da provare in aria:
- **doppia passata** – MSK144 WSJT-X+MSHV, marcatori; — (compilato, da provare) [RX]
- **B1** – 4m FT4 70194; — (fatto) [RX+TX]
- **#8** – chat KST ON4KST; ~2 h (rifiniture + taratura comandi) [RX]
- **#9** – validazione PSKReporter su richiesta; ~1 h [RX]
- **#13** – chat EME emechat + finestra Luna/Dgrd; ~1 h (taratura URL/spot) [RX]
- **D9** – FT8/FT4 in tre tempi; ~0 (solo prova in aria) [RX]
- **D9-FT4** – fase tardiva anche FT4; ~0 (solo prova in aria) [RX]
- **W1** – Caccia W&P+; ~0 (solo prova in aria) [RX+TX]
- **HOT A/B** – angoli hot-spot meteor scatter; ~0 (solo prova in aria) [RX]
- **M1/M2/M4** – Multi Answer; ~0 (prova in aria: R+rapporto, CQ a coda vuota in seriale, «Rispondi subito» col tasto des [RX+TX]
- **MAP-73** – Multi Answer MAP: niente disable-TX-su-73 con slot simultanei; ~0 (solo prova in aria, guarda il log verboso) [RX+TX]
- **PSK-20** – validazione PSKReporter; ~0 (solo prova in aria) [RX]
- **COLL MA-MAP** – build di collaudo mirato Multi Answer + MAP: si installa accanto; — (build 1.3.1-collaudo) [RX+TX]
- **IK0NHT** – correzioni dal log di IK0NHT; prova in aria: Multi Answer con 2 risposte e coda vuota; Caccia con Halt, watchdog e DX oc [RX+TX]
- **N7** – «chi mi sente»; ~0 (solo prova in aria) [RX]
- **N8** – avviso apertura tropo/Es; ~0 (solo prova in aria) [RX]
- **R12** – rotore rotctld; ~0 (solo prova con il rotore) [RX]
- **MA collaudo 4/12** – Multi Answer: CQ a coda vuota, niente QSO doppi, una riga TX per slot, card Decodifica; ~0 (prova in aria) [RX+TX]
- **Filtri UDP** – come JTDX: niente decodifiche incerte, solo CQ e messaggi per me verso gli altri programmi; ~0 (prova con JTAlert/GridTracker) [RX]
- **MA pomeriggio 4/12** – Multi Answer: niente doppi log, timeout Wait ignorati, clic azzera watchdog e riabilita TX, Abilita TX serve l; ~0 (prova in aria) [RX+TX]
- **MA doppio log** – Multi Answer: niente doppio log dello stesso nominativo per 10 minuti; ~0 (prova in aria) [RX+TX]
- **Finestra TX** – SMSG scomposto su due righe come le decodifiche composte; ~0 (prova a vista) [TX]
- **Fase tardiva** – le righe per me si vedono; ~0 (prova in aria) [RX+TX]
- **TX 1/6 periodo** – FT8/FT4: niente partenza della TX oltre 1/6 del periodo; ~0 (prova in aria) [TX]
- **Testo bianco** – righe delle decodifiche mai bianche su fondo bianco; ~0 (prova a vista) [RX]
- **Decodium crash** – nessuna finestra «Errore di applicazione» quando il jt9 di Decodium va in crash all'uscita; ~0 (prova a vista) [RX]
- **Verboso T1/C16** – righe T1 MSHV / T1 LOG / T1 CALL3, picchi RAM in RISORSE; C16 GRUPPO BANDE; ~0 (leggere il verboso) [RX]
- **Risorse %** – Aiuto › Risorse e riga RISORSE: RAM e CPU in % del PC, riga totale, rosso dal 30%; allarme RISORSE ALLARME sul; ~0 (prova a vista + verboso) [RX]
- **Ricercati locatori** – JTDX-2: elenco Ricercati anche con locatori di 4 caratteri; voci; ~0 (prova in aria o simulata) [RX]
- **Bande programmate** – JTDX-2: tabella 24 ore UTC -> banda FT8, cambio al minuto mai in TX/QSO/Monitor spento; motivo dei rinvii nel ; ~0 (prova con radio o CAT finto) [RX]
- **b026758d9 + 298f8b1e7** – T2 segnalazione: scheda DX sentiti, spot cluster/DXSummit con conferma, PSK Reporter facoltativo; 0 (prova con SDR) [RX]
- **ae35b7c07 + b35d2372e** – Tx1 dal clic destro: «Chiama con il locatore; ~0 (prova in aria) [RX+TX]
- **C15** – rete dei locatori cambiati: il neurone si addestra da solo sugli esiti veri; ~0 (prova in aria, righe LOCATORI nel verboso) [RX]
- **MS-dB** – doppia passata MSK144: dB di MSHV sulla scala di WSJT-X; ~0 (prova in aria MSK144) [RX]
- **D11** – riduzione candidati FT8; ~0 (prova su PC lento vero) [RX]
- **B2 + V9** – crossband RX/TX; ~0 (prova in aria via satellite / 160 m) [RX+TX]
- **Prove simulate MA/RR73** – banco di prove con decodifiche finte: Multi Answer e RR73 tardivo; ~0 [RX+TX]
- **S4** – sorgente SDR rtl_tcp; ~0 (prova con RTL-SDR vero) [RX]
- **T3** – ascolto a banda larga: blocco MSHV corretto, multimodo FT8+FT4; ~0 (prova con l'SDR vero) [RX]
- **Filtro a priori** – decodifiche a priori trattenute finché PSKReporter; ~0 (prova in aria) [RX]
- **D2 ±5 Hz/s** – recupero del drift FT8 fino a ±5 Hz/s; ~0 (prova in aria VHF) [RX]

Da provare a vista (senza aria):
- **Ripara Edge** – voce di menu «Ripara Edge / WebView2…»; — (compilato, da provare)
- **Menu Accessori** – menù unico con sottomenù tematici; — (compilato, da provare)
- **Barre volumi** – valore dB editabile + larghezza minima; ~1 h (eventuale scorrimento)
- **L7** – log a QRZ Logbook + Club Log; ~0 (solo prova con le credenziali)
- **T1** – meno RAM/CPU; misura sul PC vecchio: RAM e CPU con 2 core; le decodifiche devono restare uguali
- **Layout 2** – due layout alternativi: pillole bande/modi in alto OPPURE a destra; — (compilato, da provare)
- **Menu FT8/FT4** – menu FT8/FT4, FT8 Activity nel menu, pillola opzioni Multi Answer; — (compilato, da provare)
- **Stato griglia** – card Stato a griglia; — (compilato, da provare)
- **Filtri trad.** – Stato «Ricevendo, filtri accesi/scavalcati» tradotto; — (compilato)
- **Rig avvio** – Rig: la lettura di frequenza all'avvio non fa più chiudere il controllo CAT; ~0 (riaprire il programma con la radio accesa)
- **Opzioni JTDX** – tre opzioni da JTDX, spente di default: distanza in km/mi nel commento del QSO registrato; doppio clic copia i; ~0 (prova a vista: salvare un QSO, doppio clic, uscire e riaprire)
- **Filtri messaggi** – nascondi messaggi liberi, di contest; ~0 (prova a vista: accendere i tre filtri in banda)
- **Layout B** – bande e modi a destra in colonna, stessi pulsanti della barra in alto; ~0 (prova a vista)
- **Grafica 4/12** – legenda segni rosso/blu; Impostazioni › Registro e LoTW a tutta altezza; ~0 (prova a vista)
- **Cerca CAT** – ricerca automatica impostazioni CAT; ~0 (prova con radio vera)
- **Colonna unica** – layout B: pillole Modo e Banda una per riga, colonna stretta, scorre con la rotellina; ~0 (prova a vista)
- **Spot DXSummit** – JTDX-2: tasto destro su una decodifica › Spot su DXSummit, con conferma; spento di serie. Indirizzo e campi de; ~1 h (verificare il modulo di dxsummit.fi)
- **JTDX-2** – altre funzioni da JTDX 2.2.160-rc9: filtri sui messaggi; ~0 (prove)
- **2936b3347** – Colonna: scelta di quali pillole di Modo e Banda mostrare; 0 (prova a vista)
- **b0d41ddd6** – #14 Impostazioni: finestra sempre dentro lo schermo, pagine scorrevoli, Notifiche più strette; 0 (prova a vista 1366x768 / 150%)
- **6c0c3a32d + 7183113d8** – Import impostazioni da WSJT-X / JTDX / MSHV al primo avvio e da File; 0 (prova con i propri ini)
- **e1f5057e2** – Prove simulate: banco QtTest senza radio; 0
- **8d2050e73 + fc4bfc8d3** – Layout 1.3.14: disposizione scelta per larghezza e altezza, scheda del bozzetto; ~0 (prova a vista + riga «Disposizione finestra»)
- **Traduzioni 5/12** – 20 lingue: voci non finite tradotte e tutte le voci ripassate; 0 (prova a vista nelle varie lingue)
- **Tune tr()** – pulsante «Tune» traducibile; 0 (prova a vista in un'altra lingua)
- **Disposizione: scelta dal menu** – la scelta da Vista › Disposizione finestra vale davvero; ~0 (prova a vista)
- **Colonna destra** – colonna Modo/Banda scura nei temi scuri, striscia trascinabile per allargare/restringere le card Stato/Code/De; ~0 (prova a vista)
- **Menu ad albero** – menu corti con sottomenu per argomento; ~0 (prova a vista)
- **Tema scuro 1.3.20** – barra del periodo, Nominativo DX, Caccia W&P+; ~0 (prova a vista in onda)
- **rtl_tcp nome** – nome leggibile «RTL-SDR via rete; ~0
- **test_displaytext** – prova corretta; 0

## Capitolo 2 – commit da scrivere che non richiedono collaudo in aria

Si verificano con le prove automatiche, con «laytest» (`nbmodes --test-mode --rig-name=laytest`) o a vista.

| N. | Titolo | Dimensione | File principali |
|---|---|---|---|
| 66 | Info nominativo come WSJT-Z «Call Info» (8/12): finestra a parte (Vista › Info nominativo), DXCC/continente/zone/distanza/azimut da cty.dat e log (in grassetto cio' che e' nuovo), nome/indirizzo/email/locatore da QRZ.com XML se c'e' l'abbonamento, altrimenti HamQTH; nella vista compatta fumetto sul Nominativo DX — FATTA 9/12 (ramo locale `v66-info`): finestra *Vista › Info nominativo…* che segue il Nominativo DX (DXCC, continente, zone, distanza/azimut dal locatore o dal centro cty.dat, QSO gia' fatti letti dal log ADIF in sola lettura; nuovo in grassetto); riquadro QRZ.com XML solo con accesso gia' nel programma (`NBM/QrzXml/User` + portachiavi `NBMODES-IC8TEM/qrz-xml`), altrimenti «non configurato». QtTest `test_nbm_callinfo` su log e XML finti. Maschera *Accesso QRZ.com…* nella finestra (utente nelle impostazioni, password nel portachiavi, «Togli accesso»), 9/12. Mancano: HamQTH, fumetto nella vista compatta | media | nuovi `widgets/NbmCallInfo.*`, `widgets/NbmCallInfoData.hpp`, `widgets/mainwindow_nbmcallinfo.cpp`; `mainwindow.h` (+6 righe), `mainwindow.cpp` (+1 riga dopo `nbmMenuTree`) |
| **65** | **IN TESTA, prossima versione (8/12, bozzetto approvato):** finestra Filtri unica — la linguetta Filtri delle Impostazioni (da WSJT-X) sparisce; nella finestra NBMODES entrano parole chiave (nascondi / mostra solo / passa sempre, «solo il nominativo di chi chiama»), «solo per W&P e CQ: il primo (si vede tutto)» in «Si applica a», «lavorati oggi vale anche per ieri», le definizioni dei territori 1-4 | media | `widgets/mainwindow_nbmlayout.cpp` `nbmFilterDialog`, `logbook/NbmFilters.hpp`, `Configuration.cpp`/`Configuration.ui` (linguetta Filtri) |
| 18 | ~~Linguetta Frequenze: mostra/nascondi bande come MSHV~~ FATTA 9/12 (ramo `v18-bande`, da unire): casella «Bande mostrate» in Impostazioni › Frequenze, stessa scelta delle pillole (`NBM/HiddenBands`); le bande spente spariscono da fascia Banda, tendina della fascia compatta e disposizione MSHV; le frequenze restano nell'elenco (la tendina delle frequenze di WSJT-X non cambia). Prova `test_nbm_band_visibility` + laytest | media | `widgets/NbmBandVisibility.hpp`, `Configuration.cpp`, `widgets/mainwindow_nbmlayout.cpp` `nbmApplyHiddenBands` |
| 19 | Airscatter + KST in un processo esterno (valutazione) | media | `widgets/mainwindow_nbmlayout.cpp` `nbmSetupAircraft`/`nbmSetupKst`, `main.cpp`, `widgets/NbmGpu.cpp` |
| 20 | ~~Margini vuoti ai lati di Attività di banda~~ FATTA 8/12 (cloud-claude): margini laterali del corpo 6 px (4 con la fascia compatta) invece di 16/12 — **in compilazione**, collaudo a vista | breve | `widgets/mainwindow_nbmlayout.cpp` `nbmBuildMockupLayout`/`nbmFitMainArrangement` |
| 21 | ~~C15: fonte secondaria dei locatori VHF (vhf.csv)~~ FATTA 8/12: vhf.csv (solo univoci) messo dentro il CALL3.TXT installato col programma, insieme ai locatori fissi dei log di IC8TEM e al call3.txt di JTDX — **compilata nella 1.4.2** | media | `CALL3.TXT`, `widgets/NbmCall3.cpp` `merge` |
| 25 | ~~F2 Doppler EME: confronto numerico con MSHV-IC8TEM~~ FATTA 8/12 (ramo locale `banco-25-27-76`): `test_astro` confronta il Doppler di NBMODES (JPL) con le funzioni astro di MSHV-IC8TEM (3 date, 4 DX, 144/432/1296/10368 MHz) e con un terzo calcolo (SLALIB senza JPL). NBMODES = SLALIB entro 0,4 Hz/GHz; MSHV si stacca fino a 3,8 Hz/GHz (40 Hz a 10 GHz): e' la formula approssimata `moon2` di MSHV, NBMODES non si corregge. Metodi Full/CFOM/On DX Echo uguali; differenze volute fissate (Call DX, On DX Echo non congelato); Own Echo col Tx Shift come MSHV dall'8/12 (decisione IC8TEM). In aria nulla cambia | media | `widgets/astro.cpp` `Astro::dopplerCorrection`, `tests/unit/common/test_astro.cpp` |
| 26 | ~~F3 Tx Shift fino a ±999,999 MHz~~ FATTA 8/12 (cloud-claude): passi di 1 kHz, frequenza di TX vera al posto di «N/A Tx Shift!» — **in compilazione**, collaudo a vista (EME) | breve | `widgets/astro.ui` `sbibShift`, `widgets/astro.cpp` `nominal_frequency` |
| 27 | ~~F4 collaudo automatico Echo/CFOM e Q65-60D~~ FATTA 8/12 (ramo locale `banco-25-27-76`): `test_echo_cfom` (eco simulata con CFOM, Own Echo, senza correzione, media di 5 periodi) e `test_q65_60d_eme` (periodo Q65-60D da genq65 a -20 dB, spread 10 e 40 Hz, +37 Hz di Doppler, decoder vero; solo rumore = niente). **Trovato e corretto 8/12**: con CFOM e radio a passi di 100 Hz (o 10 Hz) l'eco si perdeva: MainWindow passava nDop = 0 e il resto dell'arrotondamento (negativi arrotondati verso lo zero) usciva dalla finestra di avecho. Ora nDop = resto vero e arrotondamento simmetrico | media | `tests/unit/echo/test_echo_cfom.f90`, `tests/unit/q65/test_q65_60d_eme.f90`; `widgets/mainwindow.cpp` (blocco Echo, `astroUpdate`), `widgets/astro.cpp` |
| 28 | ~~V1 impostazioni che non perdono chiavi (verifica)~~ FATTA 7/12 (`test_nbm_settings_keep_keys`) — **in compilazione 8/12** | breve | `widgets/NbmJtdx.cpp`, file dati NBM |
| 29 | ~~V2 controllo aggiornamenti come VU2CPL~~ FATTA 8/12 (1cdaedc + ramo locale `v29-aggiornamenti`): IC8TEM ha scelto il **canale «sviluppo»**: opzione CMake `NBM_SVILUPPO` (marca «sviluppo»), queste build si aggiornano solo dalle release `-dev` e le altre non le vedono mai; prova `test_nbm_version_compare` (dev_releases, channels) | breve | `widgets/NbmUpdater.cpp`, `widgets/NbmVersionCompare.hpp` |
| 31 | ~~V5 riconnessione ogni 5 s e controllo dell'audio della scheda~~ FATTA 9/12 (ramo locale `v31-riconnessione`): CAT e scheda audio ripartono da soli ogni 5 s senza finestre (mai in TX), stato nella riga Radio/Audio del riquadro Stato e nel registro, link Impostazioni e «Trova impostazioni CAT» nel riquadro rosso; prova `test_nbm_reconnect`; collaudo a vista CAT con laytest-v31 (porta locale vuota), audio solo con la prova | media | `widgets/mainwindow_nbmlayout.cpp` `nbmRefreshStatusCard`, `widgets/mainwindow.cpp` `startSoundcardInputStream` |
| 29 | ~~V2 controllo aggiornamenti come VU2CPL~~ FATTA 8/12 (1cdaedc + ramo locale `v29-aggiornamenti`): IC8TEM ha scelto il **canale «sviluppo»**: opzione CMake `NBM_SVILUPPO` (marca «sviluppo»), queste build si aggiornano solo dalle release `-dev` e le altre non le vedono mai; prova `test_nbm_version_compare` (dev_releases, channels). **Provata 9/12** (anche a vista) senza release vere (ramo locale `v29b-aggiorna`): corrette le `-devN` (`1.6.0-dev1` non era -dev e valeva quanto `1.6.0`), scelta della release su JSON finto (`pick`), elenco finto con `--test-mode` + `NBM_UPDATE_RELEASES_FILE` | breve | `widgets/NbmUpdater.cpp`, `widgets/NbmVersionCompare.hpp` |
| 31 | V5 riconnessione ogni 5 s e controllo dell'audio della scheda | media | `widgets/mainwindow_nbmlayout.cpp` `nbmRefreshStatusCard`, `widgets/mainwindow.cpp` `startSoundcardInputStream` |
| 34 | V8 Club Log: stato DXCC, avvisi ATNO, desktop e Telegram — **parte senza rete scritta 9/12** (ramo locale `v34-atno`: stato DXCC dal log locale e notifica del desktop); restano Club Log online e Telegram | lunga | `logbook/NbmDxccStatus.hpp`, `widgets/NbmDxccAlert.*`, `widgets/NbmLogUpload.*`, `widgets/NbmKeychain.*` |
| 39 | G5 Impostazioni nello stile dei bozzetti | lunga | `Configuration.ui`, `Configuration.cpp` (manca il bozzetto) |
| 34 | V8 Club Log: stato DXCC, avvisi ATNO, desktop e Telegram | lunga | `widgets/NbmLogUpload.*`, `widgets/NbmKeychain.*` |
| 39 | G5 Impostazioni nello stile dei bozzetti — **scritta 9/12, bozzetto da approvare** (ramo locale `v39-impostazioni`, `docs/bozzetti/Impostazioni-proposta.*`) | lunga | `widgets/SettingsDialogLayout.cpp`, `Configuration.cpp` |
| 40 | U7 «Mi chiama» nel riquadro TX | media | `widgets/mainwindow_nbmlayout.cpp`, `widgets/displaytext.cpp` (bozzetto da approvare) |
| 45 | L2a resto + L2b lingue extra (fino a 37): **fatta 9/12** (ramo locale `v45-lingue`): qtbase, 15 lingue nuove (37); restano le stringhe non tradotte delle 15 e la prova a vista | lunga | `translations/`, `CMakeLists.txt` (LANGUAGES), `L10nLoader` |
| 48 | ~~Benchmark WAV di fine progetto~~ FATTA 9/12 (ramo locale `v48-banco`): `tools/mshv_ms/banco_fine_progetto.js`, risultati in `docs/BENCHMARK-FINE-PROGETTO.md`; 460 WAV simulati, nessuna falsa, MSK144 MSHV ~2 dB sotto WSJT-X | media | `tools/mshv_ms/`, banco `nbm_msk144_bench` |
| 49 | ~~Difetto MA: RR73 a log oltre gli slot trasmessi~~ FATTA 8/12 (cloud-claude): composeTx registra solo gli RR73 che vanno in aria (prima i gia' decisi nel periodo, poi i QSO nuovi, per ultimi gli RR73 ripetuti); la prova non e' piu' XFAIL — **in compilazione** | breve | `widgets/NbmMaLogic.hpp` `composeTx`, `widgets/mainwindow_multianswer.cpp` |
| 63 | ~~X8 collaboratori l-papadopol e IZ0JNY~~ CHIUSA 7/12 da IC8TEM: «non risponderanno»; niente da fare | — | — |

Resti di voci gia' fatte, senza collaudo in aria: voce 30 (controllo degli indirizzi a fine modifica), voce 60
(vista compatta: i punti di «Vista compatta: cosa manca»).

## Capitolo 3 – commit da scrivere che richiedono collaudo in aria

Toccano trasmissione, decodifica dal vivo, radio o SDR: dopo la compilazione servono prove in aria (con la radio
e, dove serve, sul PC vecchio).

| N. | Titolo | Dimensione | File principali |
|---|---|---|---|
| 0 | (6/12, in testa) Cambio della TX già in aria quando la fase tardiva trova la risposta del DX — IC8TEM 8/12: «Cambiare la TX in aria» (confermato) — **SCRITTA 8/12 sera** (ramo `v0-tx-tardiva`, misure in `docs/TX-IN-ARIA-MISURE.md`), da collaudare in aria | media | `widgets/mainwindow_multianswer.cpp` `nbmMaCollect`, `widgets/NbmMaLogic.hpp` `lateLine`, `widgets/mainwindow.cpp` `nbmFastDecodeLine`/`auto_sequence`, `Modulator/Modulator.cpp` |
| 1 | FT8: più decodifiche deboli e più leggero sui PC vecchi | lunga | `widgets/mainwindow.cpp` `decode`, `NbmDecodeLoad.hpp`, `widgets/mainwindow_late.cpp`, `lib/ft8_decode.f90`, `lib/ft8var/` |
| 2 | Orologio/DT: avviso e correzione — FATTA 9/12 (ramo `v2-orologio-dt`): avviso su una riga sotto la testata di Attività di banda (non un popup che blocca) quando lo scarto NTP o il DT medio FT8/FT4 (mediana degli ultimi 8 periodi con almeno 3 decodifiche) supera ±0,5 s, o NTP oltre ±1 s; «⚠ Orologio avanti/indietro … s (NTP/DT medio)» con Correggi, ✕ e, col tasto destro, «Correggi da solo» (`NBM/ClockFixAuto`, spento di serie). La correzione (fino a ±3 s, non salvata) sposta solo l'ora di NBMODES: periodi RX (Detector), TX (guiUpdate, Modulator con l'anticipo a fine periodo), ora UTC delle decodifiche, orologio grande; Windows non si tocca. QtTest `test_nbm_clockfix` (15 prove); provata in laytest con `NBM_TEST_CLOCK_NTP` (+0,72 e -1,40 s); il clic su Correggi e la TX con la correzione sono da provare in aria. Solo italiano nelle traduzioni | media | `widgets/NbmClockFix.hpp` (nuovo), `widgets/mainwindow_nbmlayout.cpp` `nbmClockFixRefresh`/`nbmClockFixApply`/`nbmDecodeStatsDone`, `widgets/mainwindow.cpp` `guiUpdate`/`decode`/`fastSink`, `Modulator/Modulator.cpp`, `Detector/Detector.cpp`, `tests/unit/common/test_nbm_clockfix.cpp` |
| 2 | Orologio/DT: avviso e correzione — FATTA 9/12 (ramo `v2-orologio-dt`): avviso su una riga sotto la testata di Attività di banda (non un popup che blocca) quando lo scarto NTP o il DT medio FT8/FT4 (mediana degli ultimi 8 periodi con almeno 3 decodifiche) supera ±0,5 s, o NTP oltre ±1 s; «⚠ Orologio avanti/indietro … s (NTP/DT medio)» con Correggi, ✕ e, col tasto destro, «Correggi da solo» (`NBM/ClockFixAuto`, spento di serie). La correzione (fino a ±3 s, non salvata) sposta solo l'ora di NBMODES: periodi RX (Detector), TX (guiUpdate, Modulator con l'anticipo a fine periodo), ora UTC delle decodifiche, orologio grande; Windows non si tocca. QtTest `test_nbm_clockfix` (15 prove); provata in laytest con `NBM_TEST_CLOCK_NTP` (+0,72 e -1,40 s); il clic su Correggi e la TX con la correzione sono da provare in aria. Tradotto in italiano e nelle altre 19 lingue (en/en_GB usano il testo inglese) | media | `widgets/NbmClockFix.hpp` (nuovo), `widgets/mainwindow_nbmlayout.cpp` `nbmClockFixRefresh`/`nbmClockFixApply`/`nbmDecodeStatsDone`, `widgets/mainwindow.cpp` `guiUpdate`/`decode`/`fastSink`, `Modulator/Modulator.cpp`, `Detector/Detector.cpp`, `tests/unit/common/test_nbm_clockfix.cpp` |
| 3 | ~~Frequenza TX automatica (cerca un buco a ogni CQ)~~ CHIUSA 8/12 da IC8TEM: «No, la scelgo io» | — | — |
| 4 | Più risposte al CQ senza MA: prima nuovi DXCC/banda, poi il più lontano | media | `widgets/mainwindow.cpp` `updateRespondTarget`, `AutoRespondPolicy.hpp`, `widgets/NbmHunt.cpp` |
| 5 | ~~Registrazione del QSO quando parte il mio RR73 (+ V11 niente doppio log)~~ FATTA 9/12 (ramo locale `v5-log-rr73`): scritto e compilato, da provare in aria; QtTest `test_nbm_log_guard` | breve | `widgets/mainwindow.cpp` `guiUpdate`/`acceptQSO`, `widgets/mainwindow_qso.cpp` `scheduleLogQso` |
| 4 | ~~Più risposte al CQ senza MA: prima nuovi DXCC/banda, poi il più lontano~~ FATTO 9/12 (ramo v4-risposte, «CQ: DXCC+Dist») | media | `widgets/mainwindow.cpp` `updateRespondTarget`, `AutoRespondPolicy.hpp`, `widgets/NbmHunt.cpp` |
| 5 | Registrazione del QSO quando parte il mio RR73 (+ V11 niente doppio log) | breve | `widgets/mainwindow.cpp` `guiUpdate`/`acceptQSO`, `widgets/mainwindow_qso.cpp` `scheduleLogQso` |
| 6 | Wanted: chiamata automatica quando fanno CQ | media | `logbook/NbmLists.hpp`, `widgets/mainwindow_nbmlayout.cpp` `nbmHuntComplete`, `widgets/mainwindow.cpp` `readFromStdout` |
| 5 | Registrazione del QSO quando parte il mio RR73 (+ V11 niente doppio log) | breve | `widgets/mainwindow.cpp` `guiUpdate`/`acceptQSO`, `widgets/mainwindow_qso.cpp` `scheduleLogQso` |
| 6 | ~~Wanted: chiamata automatica quando fanno CQ~~ SCRITTA 9/12 (ramo `v6-wanted`): casella nella finestra Ricercati, spenta all'inizio; da provare in aria | media | `logbook/NbmLists.hpp`, `widgets/mainwindow_nbmlayout.cpp` `nbmHuntComplete`, `widgets/mainwindow.cpp` `readFromStdout` |
| 7 | Hound automatico con coda del Fox e ritorno all'FT8 normale | lunga | `widgets/mainwindow_slots.cpp` `configureHound`, `widgets/mainwindow.cpp` `readFromStdout`, `HoundTransmissionPolicy.*` |
| 8 | ~~Attività di banda: evidenze e «chi mi chiama» sempre visibile~~ FATTA 9/12 (ramo locale `v8-evidenze`): DXCC/banda, quadrato nuovo e LoTW c'erano già; nuova striscia «chi mi chiama» in cima ad Attività di banda quando la riga non è in vista o è nascosta da «solo CQ» (max 3 stazioni, 4 periodi, rosso/blu DX, ≤ 1/3 dell'altezza; clic = va alla riga, doppio clic = risponde); prove laytest 1366/1920 — **da provare in aria** | media | `widgets/displaytext.cpp` `displayDecodedText`, `widgets/mainwindow.cpp` `readFromStdout`/`nbmFastDecodeLine` |
| 7 | ~~Hound automatico con coda del Fox e ritorno all'FT8 normale~~ FATTA 9/12 (ramo locale `v7-hound`): Fox riconosciuto dai messaggi composti in due periodi, passaggio in Hound senza cambiare frequenza radio (TX resta spento), coda del Fox stimata nel riquadro «Code e liste» (vista compatta: sotto l'orologio; vista JTDX: barra di stato), ritorno da solo all'FT8 normale dopo l'RR73 o con il Fox muto 5 minuti; prova `test_hound_auto_tracker`, prova a vista laytest — **da provare in aria**; SuperFox non riconosciuto in FT8 normale | lunga | `widgets/mainwindow_slots.cpp` `configureHound`, `widgets/mainwindow.cpp` `readFromStdout`, `HoundTransmissionPolicy.*` |
| 8 | Attività di banda: evidenze e «chi mi chiama» sempre visibile | media | `widgets/displaytext.cpp` `displayDecodedText`, `widgets/mainwindow.cpp` `readFromStdout`/`nbmFastDecodeLine` |
| 9 | MSK144: ping in WAV, rinuncia QSO random, decoder automatici, display MS, mai medie | lunga | `widgets/mainwindow.cpp` `fastSink`/`nbmFastDecodeLine`, `widgets/NbmPingDisplay.*`, `lib/mskrtd.f90` |
| 10 | FSK441: periodo, auto-sequenza IARU con rete, soglia bassa, testo parziale — auto-sequenza IARU, messaggi, rapporto e log scritti 8/12 (ramo `v10-fsk441`, proposte 1-4 della voce 78); restano periodo, soglia, testo parziale e rete | lunga | `widgets/NbmMshvEngine.cpp`, `mshv/HvDecoderMs/decoderms.cpp`, `widgets/mainwindow.cpp` `genStdMsgs` |
| 11 | Reti neurali: registrazioni vere, apprendimento locale, segnare e non togliere, max 5% CPU | lunga | `widgets/NbmFalseDecode.*`, `lib/nbm_pingfeatures.*`, `widgets/NbmWideWatch.cpp`, `widgets/NbmG7.cpp`, `widgets/NbmResources.hpp` |
| 12 | PSK Reporter come conferma delle decodifiche, allargato — scritta e provata 9/12 sul ramo `v12-pskr` (bdccb9780; archivio comune `NbmPskConfirm`, banda larga e fase tardiva; 65 prove su 65 con risposte finte, compilata 1.6.0-v12 e provata a vista in `--test-mode`), da unire e provare in aria | media | `widgets/NbmApFilter.*`, `widgets/NbmApBenchmark.cpp`, `widgets/mainwindow_apfilter.cpp` |
| 13 | ~~Banda larga + TCI sullo stesso canale, con rete che osserva e corregge~~ FATTA 11/12 (ramo `v13-tci-banda`): I/Q TCI anche con la sola banda larga, ricevitore del controllo, `iq_start` a ogni riconnessione, osservatore che riavvia/riconnette/cambia sorgente (solo RX, tutto nel verboso); test_nbm_tci_iq, test_nbm_tci_wide; senza installatore proprio (va nella versione intera) — **da provare con una SunSDR/ExpertSDR vera** | lunga | `Audio/NbmSdrTci.cpp`, `Audio/NbmSdrInput.*`, `widgets/mainwindow_nbmlayout.cpp` `nbmApplySdrConfig` |
| 22 | ~~T3, seguiti: righe doppie fra canali vicini, «Applica» 4 su 5~~ FATTA 8/12 (cloud-claude): righe doppie (7/12) + campo Frequenze che capisce «7.074.000», «14074 kHz», «18.100MHz», «21074000», «24,915», «28.074FT4» e dice cosa non ha capito (log 5/12: 5 scritte, 4 accettate, fuori banda 0) — **in compilazione** | breve | `widgets/NbmWideModes.hpp` `parseDials`, `widgets/NbmWideWatch.cpp` |
| 23 | ~~#12 riconoscitore MS a priori~~ FATTA 8/12 (ramo locale `v23-ms-priori`): pezzi FSK441/JTMS completati «?IC8TEM», righe MS dubbie grigie con «?» senza auto-sequenza; banco: vere grigie 0-0,7%, rumore grigio 89-94% — **da provare in aria** | lunga | `widgets/NbmMsPriori.*`, `widgets/mainwindow_mspriori.cpp`, `widgets/mainwindow.cpp` `nbmFastDecodeLine`, `widgets/displaytext.cpp` |
| 24 | ~~N5 decodifiche false nei modi MS~~ FATTA 8/12 (ramo locale `v24-false-ms`): regola, non rete; JTMS/FSK441/ISCAT/JT6M, righe sospette grigie con ⚠, mai tolte | lunga | `tools/mshv_ms/`, `widgets/displaytext.cpp`, `widgets/NbmFalseDecode.*` |
| 36 | V12 TCI robusto come JTDX-VU — resto FATTO 10/12 nella voce 120 (ramo `v120-tci-robusto`, non unito; da provare con SDR vero) | lunga | `Transceiver/TCITransceiver.cpp`, `widgets/mainwindow.cpp` `handle_transceiver_failure` |
| 41 | R6 elenco radio unificato e driver nativi | lunga | `Transceiver/TransceiverFactory.cpp` |
| 42 | ~~R8 QMAP/MAP65 con I/Q TCI~~ FATTA 22/12 (voce 565, ramo `claude/v565-sdr-map65-qmap-78e48a`), insieme a SDRplay, ExtIO e IC-7610 — **da provare con i ricevitori veri** | lunga | `Audio/NbmIqOut.hpp`, `Audio/NbmSdrInput.*`, `widgets/NbmMap65Window.*`, `map65/`, `qmap/` |
| 43 | R9 IC-7610 Main+Sub insieme | lunga | `Audio/NbmSdrIcomD3xx.cpp`, `widgets/mainwindow_nbmlayout.cpp` `nbmSecondChannel` |
| 44 | S3/S4/S6 + SpyServer/KiwiSDR: altre sorgenti SDR | lunga | `Audio/NbmSdrInput.*`, `CMake/Sources.cmake` |
| 47 | ~~Slider di potenza via CAT~~ FATTA 9/12 (ramo locale `v47-potenza`): cursore «Potenza» accanto a Vol TX, solo se la radio offre RIG_LEVEL_RFPOWER; da collaudare con IC-7300/7610/9700 | media | `Transceiver/HamlibTransceiver.cpp`, `Transceiver/Transceiver.hpp`, `Configuration.cpp` |
| 50 | NB-smart: noise blanker «smart» stile Linrad SM5BSZ sul percorso SDR (dal tracker Excel 5/12) | media | `Audio/NbmSdrInput.*` (calibrazione con RSP1) |
| 47 | Slider di potenza via CAT (in fondo alla coda) | media | `Transceiver/HamlibTransceiver.cpp`, `Transceiver/Transceiver.hpp`, `Configuration.cpp` |
| 50 | ~~NB-smart: noise blanker «smart» stile Linrad SM5BSZ sul percorso SDR (dal tracker Excel 5/12)~~ SCRITTA 9/12 (ramo locale `v50-nbsmart`): classe `nbm::SmartBlanker` sull'I/Q a banda larga prima di ogni canale (fondo = media della potenza fuori dagli impulsi, 50 ms; impulso = tratto sopra il fondo di 14 dB, allargato finche' resta 6 dB sopra + 10 µs per lato; solo tratti fino a 1 ms, quelli piu' lunghi sono segnali e non si toccano; tratto sostituito con interpolazione lineare, non azzerato; ritardo ≤ 1 ms). Spento di serie: casella «Noise blanker › NB-smart» nella finestra File › Sorgente SDR in ricezione (chiavi NBM/Sdr/NbSmart e NbSmartDb, 14 dB), 3 stringhe in 20 lingue; senza chiave vale `NBM_SDR_NBSMART`. Banco `test_nbm_smart_blanker` (I/Q sintetici a 192 kS/s): portante debole SNR pulito -5,0 dB, con 100 impulsi/s -20,8 dB, con NB -5,1 dB (+15,7 dB); con portante forte in banda +16,9 dB (perdita 0,8 dB sul pulito); 400 impulsi/s +15,4 dB; senza impulsi uscita identica bit per bit (48 k, 192 k, 2,048 M); segnale forte manipolato lasciato stare. FT8 vero (210703_133430) in I/Q a 96 kS/s con 100 impulsi/s: 20 decodifiche pulito, 5 con impulsi, 18 con NB, nessuna inventata. **Da calibrare con l'RSP1 vero** | media | `Audio/NbmSmartBlanker.*` (nuovo), `Audio/NbmSdrInput.*`, `widgets/mainwindow_nbmlayout.cpp` `nbmSdrDialog`/`nbmApplySdrConfig`, `tests/unit/common/test_nbm_smart_blanker.cpp` |
| 51 | IC-7300 IF: uscita IF 12 kHz dell'IC-7300 come sorgente I/Q, versione dedicata (dal tracker Excel 5/12) | media | `Audio/NbmSdrInput.*` (prova con la radio) |
| 53 | Decoder FT4 di JTDX (OSD4, AGC, scarto false decodifiche) con benchmark contro il FT4 attuale (7/12: «ok compila»). 9/12: FATTA, banco e confronto (ramo `v53-ft4`): attuale 971/1440 vere, 1 falsa, 47 s; JTDX 931, 1 falsa, 129 s: **JTDX non entra** (port nella storia, `f7aa58533`) | lunga | `lib/ft4/`, sorgente JTDX `lib/ft4_decode.f90`, `osd4_174_91.f90`, `agccft4.f90` |
| 62 | T2/T3: segnalazione DX dall'ascolto a banda larga HF multimodo (FT8, FT4, FT2) — «super sistema di segnalazione DX»; 12/12 IC8TEM: «T3: la segnalazione DX multimodo… questo ci vorrebbe» → **in testa** (sezione «Voce 62» all'inizio, ramo `v62-segnalazione-dx`); una parte c'è già (voci 392-393) — stima: 4-6 giorni | lunga | `widgets/NbmWideWatch.*`, `Audio/NbmSdrInput.*`, cluster/PSK Reporter |

Resti di voci gia' fatte, con collaudo in aria: voce 55 (decodifica comunque con 46 blocchi audio su 52, come JTDX: fatta 9/12, ramo v55-blocchi, da collaudare in aria).

---

## Parte A – i 13 commit lunghi in testa (ordine di IC8TEM)

### 65. (8/12, IN TESTA, prossima versione) Finestra Filtri unica
- **Stato (8/12 sera, B7): scritta e compilata in locale, da collaudare a vista** (ramo locale `b7-filtri-unica`).
  `nbmFilterDialog` (widgets/mainwindow_nbmlayout.cpp) disposta come il bozzetto; chiavi lette e scritte da
  `widgets/NbmKeywordFilters.hpp` tramite `Configuration::keyword_filters` / `set_keyword_filters` (gruppo
  «Configuration», stesse chiavi Blacklist1-12, Whitelist1-12, Pass1-12, Territory1-4, Blacklisted, Whitelisted,
  AlwaysPass, FiltersForWaitAndPounceOnly, FiltersForWord2, TwoDays). La linguetta e' tolta dalle Impostazioni
  all'avvio (i suoi campi restano nascosti come appoggio). Ogni lista ha una spunta davanti (accende la lista come la
  casella di WSJT-X; scrivere nel campo la accende). Oltre 12 parole: l'ultima casella le tiene separate da virgola e il
  filtro le riapre. 15 stringhe nuove in 20 lingue. Prova: `test_keyword_filters`. Cattura a vista: `NBM_TEST_GUI=1
  NBM_FILTER_DEMO=1 NBM_FILTER_GRAB=<file.png> nbmodes --test-mode --rig-name=laytest`.
- **Richiesta di IC8TEM** (8/12): «io direi che la finestra dei filtri proveniente da wsjt-x la puoi abbandonare»;
  «bozzetto approvato, metti in testa ai commit per prossima versione».
- **Bozzetto approvato** (8/12): la finestra «Filtri: DXCC, quadrati, continenti» di NBMODES con in piu':
  - riquadro **Parole chiave** (nominativi o parole nel messaggio): «nascondi», «mostra solo», «passa sempre», un campo
    per riga con le parole separate da virgola (al posto delle 3x12 caselle di WSJT-X), spunta «guarda solo il
    nominativo di chi chiama»;
  - in **Si applica a** la pillola «solo per W&P e CQ: il primo (si vede tutto)»;
  - sotto **Stazioni lavorate e ignorate** la spunta «lavorati oggi vale anche per ieri (UTC)»;
  - nel riquadro **Territori**, sotto le pillole Nascondi/Evidenzia 1-4, i quattro campi delle definizioni;
  - DXCC e Quadrati affiancati, cosi' la finestra non cresce in altezza.
- La linguetta Filtri delle Impostazioni sparisce. Le chiavi salvate restano le stesse (chi aggiorna ritrova i filtri);
  la finestra nuova le legge e le scrive. Le 12 caselle per lista diventano un campo unico (si uniscono con la virgola
  e si ridividono quando si salva, cosi' il filtro vecchio continua a funzionare).
- **Prova**: QtTest sulla conversione caselle <-> campo unico e sui filtri a parole chiave; laytest a vista.
- **Dimensione**: media.

### 0. (6/12, in testa) Cambio della TX già in aria quando la fase tardiva trova la risposta del DX
- **SCRITTA 8/12 sera** sul ramo `v0-tx-tardiva` (da `lavoro-locale`), compilata, QtTest `test_nbm_tx_switch` (10/10);
  **da collaudare in aria**. Decisioni di IC8TEM (8/12, domande della sessione v0): limite «Finché si decodifica»;
  registrazione «A fine periodo di TX»; Multi Answer «puoi cambiare entro 4,4sec in ft8 e 2,1sec in ft4 se non hai attivi
  SMSG per quella stazione»; CQ → risposta della 1.3.31: «Sì, stessa regola».
  - Scoperta: nello stesso QSO (-05, R-05, RR73, 73) i nominativi occupano i primi 58 bit, i simboli coincidono fino al 26
    (FT8) / 37 (FT4): un cambio entro 4,42 s / 2,05 s manda in aria **esattamente** il messaggio nuovo. Il Modulator non
    salta simboli: continua con l'onda nuova, quindi i simboli già andati non mancano ma sono **sbagliati** se diversi.
  - Misure con `ft8sim`/`ft4sim` + decoder NBMODES, `jt9` di WSJT-X 2.7 e MSHV, senza a priori (`docs/TX-IN-ARIA-MISURE.md`):
    NBMODES regge tutto, WSJT-X perde da 5,5 s nello stesso QSO, **MSHV è il più sensibile**: a -20 dB cala appena il
    cambio non è esatto (1-2/15 a 5 s) e dal CQ alla risposta scende a 6/15 a 3 s già a -17 dB.
  - Regole (`widgets/NbmTxSwitch.hpp`), tarate sul decoder più debole (MSHV): stesso QSO, singolo e MA, **solo cambio
    esatto** (FT8 4,42 s per R-xx, 4,90 s per RR73; FT4 2,05 / 2,29 s); MA in più mai oltre 4,4 / 2,1 s e mai con SMSG per
    quella stazione; nominativi diversi (CQ → risposta, anche la 1.3.31 a coda vuota) fino a 2,0 s FT8 (prima 3,0) /
    1,5 s FT4 (prima 1,8); con più slot cambia solo lo slot interessato
    (l'onda si rifà, gli altri slot restano identici). I tempi sono
    quelli dell'audio in uscita: si contano 0,5 s di ritardo (guiUpdate + buffer audio). Oltre il limite il vecchio finisce
    intero, il nuovo parte al periodo dopo (riga «CAMBIO TX IN ARIA» nel registro, avviso nella barra di stato, tradotto
    nelle 22 lingue). RR73/73 cambiato in aria: QSO registrato a fine periodo di TX (`stopTx`), annullato da Halt.
  - File: `widgets/NbmTxSwitch.hpp`, `widgets/mainwindow_txswitch.cpp` (nuovi), `widgets/mainwindow.cpp`
    (`nbmFastDecodeLine`, `guiUpdate`, `stopTx`), `widgets/mainwindow_slots.cpp` (`requestTxStop`),
    `widgets/mainwindow_multianswer.cpp` (`nbmMaCollect`, `nbmMaServeInPeriod`), `tests/unit/common/test_nbm_tx_switch.cpp`.
  - Collaudo: laytest con WAV, poi in aria (QSO singolo, MA seriale, MA a 2-3 slot, RR73 trovato tardi a 3-5 s).
- **Richiesta di IC8TEM** (6/12): «commit da mettere in testa: ... poi anche una partenza tardiva entro metà periodo ha
  senso». La parte breve è fatta nella 1.3.30 (partenza tardiva ammessa fino a 4,5 s in FT8 e 1,8 s in FT4, il massimo ancora
  decodificabile: `nbmTxTooLate`/`nbmTxLateLimitS`). Resta la
  parte lunga: quando la fase tardiva trova, 2-5 s dopo l'inizio della mia TX, la risposta del DX (per esempio il suo
  R-03 o il suo RR73), cambiare il messaggio della TX già in aria invece di ripetere quello vecchio per un periodo intero.
- **Dove intervenire**:
  - `widgets/mainwindow_multianswer.cpp` `nbmMaCollect`: oggi lo slot avanza al periodo dopo («la TX già in aria non si
    tocca»); `widgets/NbmMaLogic.hpp` `nbm::ma::lateLine` decide il passo.
  - `widgets/mainwindow.cpp` `nbmFastDecodeLine` (blocco `lateForMyQso`) e `auto_sequence` per il QSO singolo.
  - Ripartenza del modulatore a metà periodo: `Modulator/Modulator.cpp` (salta i simboli già passati) e il limite
    `nbmTxLateLimitS` (FT8 4,5 s, FT4 1,8 s).
- **Rischi**: un messaggio FT8 ripartito a 5 s perde i primi simboli: va verificato con WAV di prova fino a che punto il
  corrispondente lo decodifica ancora. Con più slot si cambia solo lo slot interessato, gli altri restano.

### 1. FT8: più decodifiche deboli e più leggero sui PC vecchi
- **Decisione di IC8TEM**: «piu' decodifiche deboli E piu' leggero sui PC vecchi (Win7 / 4 GB / pochi core) - le due cose
  insieme: ogni passata in piu' va pagata con risparmi altrove e misurata sul PC vecchio».
- **Cosa deve fare**: tirare fuori più stazioni deboli in FT8 senza far perdere periodi a un PC a 2 core. Ogni passata
  in più va compensata, per esempio con meno candidati inutili o con le passate pesanti solo dove c'è un segnale.
- **Dove intervenire**:
  - `widgets/mainwindow.cpp` `MainWindow::decode` (~6182): profondità col regolatore (~6293-6301), AP `lft8apon`
    (~6347), blocco multithread (~6393-6474: `nft8cycles`, `ncandthin`, `lft8lowth`/`lft8subpass`, `napwid`). A ~6446
    `ndepth=m_ndepth` viene rimesso senza regolatore: da controllare.
  - `NbmDecodeLoad.hpp` (nella radice del repo): `ft8_work_at`, `candthin_at`, `ft8_thin_steps`, `ft8_max_level`,
    `depth_at`, `decode_budget_ms`; passo del regolatore in `widgets/mainwindow.cpp` `nbmObserveDecodeTime` (~19103).
  - `widgets/mainwindow_late.cpp` `nbmLateMaybeStart` (~116) e `nbmLateSnapshot` (~98): la fase tardiva, prima fonte di
    righe deboli in più.
  - Fortran: `lib/ft8_decode.f90` (ciclo delle passate `npass`/`syncmin`/`maxc`), `lib/ft8/sync8.f90`,
    `lib/ft8/ft8b.f90` (AP e `maxosd`); multithread `lib/ft8var/ft8_decodevar.f90` (cicli→passate) e
    `lib/ft8var/sync8var.f90` (riduzione dei candidati).
- **Già presente / riusabile**: regolatore D11 a gradini (`nbm::Ft8Work`, `m_nbmLoad`, `nbmAdaptActive`,
  `nbmUsesFt8Mtd`); fase tardiva D9 (beta8 + MSHV + Decodium); D2 drift; AP storico; tabella «D11 – prova su PC lento
  simulato» in REQUISITI come riferimento dei tempi.
- **Rischi**: è il punto più delicato per i PC vecchi. Una passata in più che sfora i 4 s fa perdere l'auto-sequenza.
  Possibili decodifiche AP false: tenere il controllo D7 e il filtro a priori. Il Fortran è condiviso con le prove
  WSJT-X.
- **Prova senza trasmettere**: WAV FT8 affollati (cartella `samples/FT8` e i 30 WAV del 1/12). Confronto righe e
  tempo prima/dopo con il processo legato a 1 core (come per D11) e con 2 core. Righe `NBM decode load level` nel
  verboso. Banco `tests/unit/common/test_nbm_decode_load.cpp` per il regolatore.
- **Dimensione**: lunga.
- **Stato (9/12, ramo `v1-ft8`)**: FATTA LA PARTE «PIÙ LEGGERO», compilata e misurata. Le decodifiche deboli in più
  restano da fare con un'altra strada (vedi sotto).
  - **Cosa fa**: solo `lib/ft8_decode.f90` (decoder beta8 a un thread: FT8 senza multithread e fase tardiva, che lancia
    `-8 -d 3`). La 3ª passata usa la stessa metrica e la stessa soglia della 2ª: se la 2ª non ha sottratto nessun
    segnale il residuo è identico e la 3ª darebbe le stesse righe, quindi si salta. Multithread (`ft8var`), regolatore
    e fase tardiva lato C++ non sono toccati.
  - **Banco** (fuori dal repository, `NBMODES-build/bench-v1`): A e B = 30+30 WAV ft8sim (`gen.js`, semi 7 e 11),
    14-19 stazioni per WAV (4 forti da -4 a -13 dB, le altre da -18 a -24 dB), rumore gaussiano, verità nota;
    «real» e «real2» = 2×30 registrazioni FT8 di IC8TEM (sola lettura, non copiate). `nbmodes-decoder -8 -d 3`,
    processo legato a **1 core**; tempo = CPU del processo per tutti i 30 WAV, media di 2 giri intercalati
    prima/dopo (PC molto carico).
  - **Prima → dopo**: righe **identiche** in tutti e 4 gli insiemi, in entrambi i giri (A 303/482 vere, 0 false; B
    294/485 vere, 1 falsa già presente `K1ABC FB9JIS DN24`, AP col nominativo di prova; real 657; real2 687).
    CPU: A 57,3 → 51,1 s (**-11%**), B 57,9 → 51,3 s (**-11%**), real 90,1 → 86,5 s (**-4%**), real2 95,0 → 82,8 s
    (**-13%**).
  - **Provata e scartata: 4 passate con la 3ª e la 4ª a soglia 1,1** (compilata e misurata, commit 7e2df328b): A 305
    (+2), B 297 (+3), real 660 (+3: `AK8A R7LK LN07`, `CQ PA0GSP JO21`, `KN4VTX KB8NEV -17`), real2 687; nessuna
    riga persa, nessuna falsa nuova. Ma CPU A +31%, B +31%, real +11%, real2 +8%, anche saltando i candidati già
    provati (dopo la 3ª passata il residuo è quasi sempre cambiato). Circa lo 0,5% di righe per fino al 31% di CPU:
    sui PC vecchi farebbe spegnere più spesso la fase tardiva. Scelta di IC8TEM: tenere solo il salto.
    Scartata anche la 3ª passata a soglia 1,2 (+1 riga su B, CPU +17%).
  - **Da fare** per le decodifiche deboli: cercarle dove costano poco (passate pesanti solo vicino ai segnali, meno
    candidati inutili in `sync8`), sempre col banco qui sopra.

### 2. Orologio/DT: popup di avviso e correzione
- **Decisione di IC8TEM**: «se le mie DT sono elevate e non ho NTP allora popup di avviso e correzione. se le DT del dx
  che cerco sono elevate, chiedi con un popup se si deve spostare solo la RX come orari o anche il TX».
- **Cosa deve fare**:
  - se il DT medio delle mie decodifiche è alto e l'NTP non è valido, un popup avvisa e propone di correggere l'orario
    del programma;
  - se è alto solo il DT del DX che sto chiamando, un popup chiede se spostare solo la ricezione o anche la
    trasmissione.
- **Dove intervenire**:
  - `widgets/NbmNtp.hpp` `NtpCheck` (`offsetSeconds`, `valid`, segnale `measured`), creato in
    `widgets/mainwindow_nbmlayout.cpp` `nbmBuildMockupLayout` (~3012-3044).
  - DT medio: `widgets/mainwindow_nbmlayout.cpp` `nbmDecodeStatsLine` (somma `m_nbmStatDtSum`) e `nbmDecodeStatsDone`
    (~8770, calcolo del DT ~8813): qui va il controllo «i miei DT sono alti».
  - DT del DX: `DecodedText::dt()` in `widgets/mainwindow.cpp` `readFromStdout`, confrontato con `nbm::currentDxCall()`.
  - Spostamento TX: `Modulator/Modulator.cpp` `Modulator::startAt` (allineamento `mstr`, `delay_ms` FT8). Spostamento
    RX: `Detector/Detector.cpp` (`mstr` calcolato da `day_ms % period_ms`). Partenza TX in `widgets/mainwindow.cpp`
    `guiUpdate`.
- **Già presente / riusabile**: misura NTP con orologio rosso oltre ±0,5 s; DT medio nella testata di Attività di banda;
  il decoder multithread centra già la ricerca sul DT medio (`avexdt` in `lib/ft8var/ft8_decodevar.f90`);
  `dec_data.params.ndtcenter` (gancio di JTDX, oggi a 0).
- **Rischi**: spostare l'orario di TX vuol dire trasmettere fuori periodo. Lo scarto va limitato (es. ±2 s), scritto nel
  verboso e azzerato a ogni avvio o col ritorno dell'NTP. Non deve mai cambiare l'orologio di Windows (su Win7 servono
  diritti di amministratore). Non va confuso col blocco «TX oltre 1/6 del periodo» (`nbmTxTooLate`).
- **Prova senza trasmettere**: WAV FT8 riletti con DT spostato (un WAV registrato con +1,5 s), NTP finto con un server
  irraggiungibile. Prova pura del calcolo dello scarto nel banco QtTest. In laytest: controllare che il popup compaia e
  che il Modulator parta spostato (righe nel verboso, senza PTT).
- **Dimensione**: media.

### 3. Frequenza TX automatica (cerca un buco a ogni CQ)
- **Decisione di IC8TEM**: «NBMODES cerca da sola un buco - a ogni CQ il tratto piu' libero dei periodi recenti».
- **Cosa deve fare**: a ogni CQ, se «Tieni la frequenza TX» è spento, spostare la TX sul tratto più libero degli ultimi
  periodi.
- **Dove intervenire**:
  - `widgets/mainwindow.cpp` `guiUpdate`, alla partenza della TX (~8874-8920, prima di `setXIT`), quando `m_ntx==6`.
  - Punti in cui si torna al CQ: `guiUpdate` dopo il 73, `widgets/mainwindow_qso.cpp` (fine delle ripetizioni),
    `widgets/mainwindow_slots.cpp` `selectTx6Message`, Auto CQ della Caccia in `widgets/mainwindow_nbmlayout.cpp`.
  - Dati: `dec_data.savg` (`commons.h`), già letto da `widgets/plotter.cpp`; frequenze occupate dalle decodifiche
    (`DecodedText::frequencyOffset`).
- **Già presente / riusabile**: frequenza casuale del Fox (300-599 Hz) e dell'Hound (1000-2999 Hz) in `guiUpdate`;
  `ui->cbHoldTxFreq`; `WideGraph::setTxFreq`. **Manca** uno storico dei periodi recenti: va costruito (pochi KB).
- **Rischi**: non spostarsi durante un QSO (solo con `m_ntx==6`); rispettare i limiti di Hound e Fox e le tacche della
  MA. Il calcolo deve restare leggero (un vettore per periodo).
- **Prova senza trasmettere**: funzione pura «tratto più libero» provata nel banco QtTest con spettri e decodifiche
  finte. In laytest con un WAV affollato: guardare dove si sposta la TX (riga nel verboso) senza abilitarla.
- **Dimensione**: media.

### 4. Più risposte al mio CQ senza Multi Answer: prima nuovi DXCC/banda, poi il più lontano
- **Decisione di IC8TEM**: «l'auto-sequenza prende prima i nuovi DXCC/banda, poi il piu' lontano».
- **Cosa deve fare**: quando più stazioni rispondono al mio CQ, l'auto-sequenza normale sceglie per prima quella con un
  DXCC nuovo (o nuovo sulla banda), poi la più lontana, invece della prima arrivata.
- **Dove intervenire**:
  - `widgets/mainwindow.cpp` `updateRespondTarget` (~18767, blocchi First/Distance/MaxdB/MindB) e il ramo «prima che
    arriva vince» in `readFromStdout` (~8386-8400, `processSyntheticMessage`).
  - `AutoRespondPolicy.hpp` (aggiungere la scelta «DXCC poi distanza»), `AutoRespondScoring.hpp`,
    `AutoRespondPeriod.cpp` `isDirectAutoRespondCandidate`.
  - Combo della scelta in `widgets/mainwindow.cpp` (~1740) e `autoRespondPolicy`.
- **Già presente / riusabile**: `classifyDecode` (`DecodeClassification.hpp`), già usata in `nbmHuntComplete`;
  `nbm::gridDistanceKm` (`widgets/NbmHunt.hpp`); `nbm::ma::pickBest` in `widgets/NbmMaLogic.hpp` (in modifica
  dall'altra sessione: riusarla solo dopo il suo commit).
- **Rischi**: la scelta oggi è per riga e non per periodo. Una scelta per periodo deve aspettare la fine delle passate
  senza far partire tardi la risposta (limite di 1/6 del periodo). Con la MA accesa resta tutto come oggi («Sempre
  Multi Answer»).
- **Prova senza trasmettere**: banco QtTest (`tests/unit/common/test_auto_respond_scoring.cpp`,
  `test_auto_respond_selection_latch.cpp`) con un periodo finto di 3 risposte (vecchio vicino, DXCC nuovo, lontano).
- **Dimensione**: media.
- **Fatto (9/12, ramo `v4-risposte`)**: nuova scelta **CQ: DXCC+Dist** nel menu delle risposte al CQ (valore 5 in
  `RespondCQ`). Ordine: DXCC nuovo, DXCC nuovo in banda, nominativo non lavorato in banda, poi distanza (locatore
  della riga o noto, `nbm::gridDistanceKm`); a parità resta il primo arrivato. Logica in `AutoRespondPriority.hpp`
  (nuovo), classifica in `AutoRespondScoring.hpp` (si azzera dove si azzerano Max Dist/dB), aggancio in
  `updateRespondTarget` come Max Dist: la scelta migliora riga per riga nel periodo, la TX non parte più tardi.
  Le novità vengono dai colori delle notifiche (`classifyDecode`, «per modo» compreso). Con la MA accesa
  `effectivePolicy` la tratta come First (tutto come prima). «First» resta com'era: la nuova scelta va presa a mano.
  Prova: `tests/unit/common/test_auto_respond_priority.cpp` (periodo finto con vecchio vicino, DXCC nuovo,
  lontano, DXCC nuovo in banda, già lavorato, parità, MA accesa).
  Esito 9/12: compilato in `wsjtx-build-v4`; test_auto_respond_priority, _period, _scoring passati; nbmodes.exe
  parte con `avvia-prova.sh` (--test-mode, laytest-v4). Prova a vista con la foto interna (NBM_TEST_GUI +
  NBM_CQ_MENU_DEMO=<png>: sceglie la voce, fotografa il menu aperto e il fumetto), in italiano e in tedesco: voce
  e fumetto tradotti. Foto nella cartella delle note della sessione (v4-risposte/). Il menu mostra tutte le voci
  senza scorrere (setMaxVisibleItems). Voce e fumetto tradotti in tutte le 22 lingue (lrelease-qt5 senza errori).

### 5. Registrazione del QSO quando parte il mio RR73 (con V11)
- **Stato (9/12 notte): scritto e compilato, da provare in aria** (ramo locale `v5-log-rr73`). Decisioni in
  `widgets/NbmLogGuard.hpp` (`endLog`, `allowLog`/`noteLogged`), prova `tests/unit/common/test_nbm_log_guard.cpp`.
- **Decisione di IC8TEM**: «Registrazione del QSO quando parte il mio RR73 (come il Fox)».
- **Cosa deve fare**: il QSO va nel log appena parte la mia trasmissione di RR73, senza aspettare il 73 dell'altro e
  senza la finestra di conferma, e mai due volte. Va fatto insieme a **V11**: «lo stesso nominativo, banda e modo entro
  10 minuti si registra una volta sola; il pulsante Log QSO registra sempre».
- **Dove intervenire**:
  - `widgets/mainwindow.cpp` `guiUpdate`: `message_is_73` e `m_sentFirst73` → `scheduleLogQso` (~9229-9250); oggi
    succede solo se sono accesi `prompt_to_log` o `autoLog`.
  - `widgets/mainwindow_qso.cpp` `scheduleLogQso`, `on_logQSOButton_clicked`; `widgets/mainwindow.cpp` `acceptQSO`
    (~12098): il punto giusto per la guardia V11 su nominativo + banda + modo.
- **Già presente / riusabile**: il percorso upstream del log all'RR73; nella MA `nbmMaLogSlot` e la guardia di 10 minuti
  (`nbm::ma::recentlyLogged`/`noteLogged`, `kRelogGuardMs` in `widgets/NbmMaLogic.hpp`, oggi solo sul nominativo); la
  guardia della Caccia in `widgets/mainwindow_nbmlayout.cpp`.
- **Rischi**: un QSO a log senza che l'altro abbia ricevuto l'RR73 (accettato da IC8TEM, come il Fox). Non deve
  raddoppiare il log della MA. `NbmMaLogic.hpp` è in modifica nell'altra sessione: coordinarsi.
- **Prova senza trasmettere**: banco QtTest sulla guardia V11 (stesso nominativo, altra banda, dopo 10 min, pulsante
  manuale). Prova simulata con decodifiche finte come `tests/unit/common/test_nbm_multianswer_sim.cpp`.
- **Dimensione**: breve.

### 6. Wanted: chiamata automatica quando fanno CQ
- **Decisione di IC8TEM**: «quando una fa CQ NBMODES la chiama da sola (TX abilitata e nessun QSO in corso), come
  l'autocall di JTDX».
- **Cosa deve fare**: se una stazione dell'elenco Ricercati chiama CQ, Abilita TX è acceso e non c'è un QSO in corso,
  NBMODES la chiama da solo.
- **Dove intervenire**:
  - `logbook/NbmLists.hpp` `nbm::wantedList()` (`CallList::matches`).
  - Raccolta dei CQ in `widgets/mainwindow.cpp` `readFromStdout` (vicino a `nbmHuntCollect`); decisione a fine periodo
    accanto alla chiamata di `nbmHuntComplete` (~8600).
  - Modello di chiamata automatica: `widgets/mainwindow_nbmlayout.cpp` `nbmHuntComplete` (`processSyntheticMessage`
    poi `auto_tx_mode`, guardie `m_nbmHuntTxBlocked`/`m_QSOProgress`).
- **Già presente / riusabile**: elenco Ricercati con locatori e voce tolta al log (`nbmWantedQsoLogged`); prova
  `tests/unit/common/test_nbm_wanted_sim.cpp`; coda della Caccia (`nbm::huntScore`, `m_nbmHuntDropped` per non
  insistere).
- **Rischi**: è una TX automatica. Solo con Abilita TX già acceso, mai con Caccia o MA attive (si escludono fra loro),
  rispettare il watchdog e non insistere dopo un rifiuto (blocco di 10 min).
- **Prova senza trasmettere**: estendere `test_nbm_wanted_sim.cpp` con un CQ di un ricercato e controllare il messaggio
  scelto. In laytest con un WAV: riga nel verboso, senza PTT.
- **Dimensione**: media.
- **Stato (9/12, ramo `v6-wanted`)**: SCRITTA. Decisione in `widgets/NbmWantedCall.hpp` (`nbm::decideWantedCall`), agganci in `widgets/mainwindow_nbmwanted.cpp` (`nbmWantedCollect` accanto a `nbmHuntCollect`, `nbmWantedComplete` dopo `nbmHuntComplete`). Casella «Chiama da solo un Ricercato quando fa CQ» nella finestra Ricercati (`NBM/WantedAutoCall`, spenta all'inizio). Regole: solo FT8/FT4, solo con Abilita TX gia' acceso (non la accende mai), niente con QSO in corso, RR73 in aria, operatore che chiama un altro, Caccia o MA accese; CQ diretti rispettati (DX = altro continente, continente = il mio, POTA/SOTA/WWFF/IOTA/QRP si', numeri/TEST/altro no); gia' lavorato sulla banda = no; fra piu' Ricercati il piu' forte. Rinuncia dopo 3 chiamate (un periodo prima del watchdog) o se risponde a un altro: 10 minuti di blocco, ritorno al CQ (o TX spenta se prima non si faceva CQ). Righe «RICERCATI auto» nel registro. Prova: `tests/unit/common/test_nbm_wanted_call.cpp` (CQ finti: nominativo, DXCC, locatore, CQ diretti, QSO in corso, gia' lavorato, opzione spenta, rinuncia): 14 su 14. Compilazione 9/12 ore 10 (`wsjtx-build-v6`, -j3): `nbmodes.exe` collegato senza errori, test 14 su 14. Avvio in laytest-v6 con `avvia-prova.sh wsjtx-build-v6 --test-mode --rig-name=laytest-v6`: parte, decoder avviato, nessun errore (i primi tentativi fallivano solo per il PATH senza hamlib/fftw). Prova a vista con foto interna (`NBM_TEST_GUI=1 NBM_WANTED_TEST=<prefisso>`, aggancio `nbmWantedGuiTest`, solo --test-mode): finestra Ricercati con la casella accesa e K1ABC; CQ finto «CQ K1ABC FN42» con Abilita TX acceso -> chiamata partita (DX K1ABC, Tx1 «K1ABC I0TST JN70»), nessuna PTT. Da provare in aria.

### 7. Hound automatico con coda del Fox e ritorno all'FT8 normale
- **FATTA 9/12** (ramo `v7-hound`): logica pura `HoundAutoTracker.*` (riconoscimento del Fox, coda stimata, decisioni di passaggio e ritorno), agganci in `widgets/mainwindow_houndauto.cpp` (menu Modo › «Hound automatico quando si sente un Fox», `NBM/HoundAuto` acceso di serie; etichetta della coda in «Code e liste», ripiego sotto l'orologio e poi nella barra di stato; senza nominativo non parte; salvataggio e ripristino di Tx/Rx e «Tieni Tx»), una riga in `readFromStdout` e una in `nbmSetupNewFeatures`; `configureHound` usato con `RetunePolicy::Preserve`, quindi la radio non cambia frequenza. Prova `test_hound_auto_tracker` (Fox finto: riconoscimento, coda e posizione, RR73 composto e semplice, Fox muto, uscita a mano, nessun passaggio con DX diverso o TX acceso). Prova a vista: `--test-mode` con `NBM_HOUND_DEMO=1` (decodifiche finte, periodo finto, schermate con `NBM_HOUND_DEMO_GRAB`). Prova a vista fatta 9/12 con laytest-v7: passaggio in Hound al secondo periodo, ritorno all'FT8 normale un periodo dopo l'RR73 per me (QSO finito). Prova a vista rifatta 9/12: coda del Fox visibile in «Code e liste» durante l'Hound, nascosta al ritorno (il riquadro si richiude); foto anche nella vista compatta a 1500 e 960 px (coda sotto Ricerca/Aggiungi, senza tagli) e nella vista JTDX (coda nella barra di stato); la prova usa il nominativo finto I0TST solo con `--test-mode` + `NBM_TEST_GUI` + `NBM_HOUND_DEMO`. **Manca**: SuperFox in FT8 normale (non si decodifica fuori dall'Hound), prova in aria con un Fox vero; la posizione in coda è una stima (il Fox sceglie a caso, per SNR o per distanza).
- **Decisione di IC8TEM**: «passaggio automatico in Hound quando c'e' un Fox/SuperFox (sopra i 1000 Hz), coda del Fox
  visibile con la mia posizione stimata, ritorno da solo all'FT8 normale finito il QSO col Fox».
- **Cosa deve fare**: riconoscere un Fox o un SuperFox, passare in Hound, mostrare la coda del Fox con la mia posizione
  stimata e tornare all'FT8 normale finito il QSO.
- **Dove intervenire**:
  - Riconoscimento: `widgets/mainwindow.cpp` `readFromStdout`, dove i messaggi composti del Fox sono già riconosciuti
    fuori dall'Hound (~8511-8525).
  - Cambio di modo: `widgets/mainwindow_slots.cpp` `configureHound` (~956), `on_ft8Button_clicked`.
  - Fine del QSO col Fox: `widgets/mainwindow.cpp` (~8459-8490), `hound_reply`, `processSFoxVerification`.
  - `HoundTransmissionPolicy.hpp/.cpp`, prova `tests/unit/common/test_hound_transmission_policy.cpp`.
- **Già presente / riusabile**: tutto il modo Hound di WSJT-X; la coda (`houndQueueTextBrowser`, `m_houndQueue`)
  esiste solo dal lato Fox. Il SuperFox si decodifica solo in Fox/Hound con `superFox()`, quindi in FT8 normale **non si
  riconosce**: serve una decodifica di prova o il riconoscimento dai messaggi normali.
- **Rischi**: cambiare modo in automatico cambia la frequenza TX e le regole di TX (limite dei 1000 Hz). Il ritorno
  deve rimettere frequenza e opzioni di prima. Decodifica SuperFox in più = CPU in più sui PC vecchi.
- **Prova senza trasmettere**: WAV con un Fox (WSJT-X ha WAV di prova Fox/Hound); banco QtTest per la policy; laytest
  per controllare il passaggio e il ritorno senza PTT.
- **Dimensione**: lunga.

### 8. Attività di banda: nuovi DXCC/banda, chi chiama me sempre visibile, locatori nuovi, utenti LoTW
- **FATTA 9/12** (ramo `v8-evidenze`): striscia `nbmCallsMeStrip` in `DisplayText` (solo Attività di banda), elenco `nbm::CallsMeList`; prove `callsMe*` in `test_displaytext.cpp`; dimostrazione `NBM_TEST_GUI` + `NBM_CALLSME_DEMO`. LoTW resta il pallino (acceso di serie).
- **Decisione di IC8TEM**: «in evidenza: nuovi DXCC/banda, chi chiama me (sempre visibile anche se scorre), locatori
  nuovi, utenti LoTW - tutte e quattro».
- **Cosa deve fare**: le quattro evidenze ben visibili in Attività di banda. Le righe di chi mi chiama non devono uscire
  dalla vista quando la lista scorre (riga fissa in alto o riquadro dedicato).
- **Dove intervenire**:
  - `widgets/displaytext.cpp` `DisplayText::displayDecodedText` (~716) e il blocco stile NBM (~886-972: grassetto,
    sfondo, segni rosso/blu); `appendWorkedB4` (~621); puntino LoTW (`nbmLotwDot`).
  - Scorrimento: `stickyScrollEnabled`, `userScrolledTo`, `scrollToLiveActivity` in `widgets/displaytext.cpp`.
  - Alimentazione del riquadro «mi chiama»: `widgets/mainwindow.cpp` `readFromStdout` (vicino a `nbmMaCollect`) e
    `nbmFastDecodeLine` (~3618) per i modi MS.
- **Già presente / riusabile**: classificazione DXCC/banda/quadrato (`classifyDecode`); righe rosse per me; coda MA in
  `widgets/mainwindow_nbmlayout.cpp`; `m_nbmHuntCallers` (chiamanti tenuti 4 periodi); `DecodeHighlightingModel`.
  LoTW oggi è solo un puntino: decidere con IC8TEM se basta o se serve un colore (G21 chiede «niente arlecchino»).
- **Rischi**: rispettare G21 e C13. Un riquadro in più toglie righe agli schermi piccoli.
- **Prova senza trasmettere**: `tests/unit/common/test_displaytext.cpp` e `test_decode_highlighting_model.cpp`; laytest
  con un WAV affollato, schermate a 1366x768 e 1920x1040.
- **Dimensione**: media.

### 9. MSK144: ping WAV, rinuncia QSO random, decoder automatici, display MS, mai medie
- **Decisione di IC8TEM**: ping in WAV «solo i ping decodificati, uno spezzone corto per decodifica»; QSO random «si
  rinuncia dopo un tempo regolabile senza ping del corrispondente, 10 minuti di serie»; decoder «automatico - tutti e due
  sui PC veloci, solo MSHV su quelli lenti»; «mai una media in msk144 o fsk441»; display MS con «elenco dei ping del
  periodo (… anche non decodificati), statistica della sessione …, clic per ridecodificare piu' comodo».
- **Cosa deve fare**: cinque parti separabili in cinque commit:
  - **(a)** salvare in WAV solo uno spezzone breve per ogni ping decodificato — FATTA 6/12 (cloud-claude: `nbmSavePingWavs`,
    `widgets/NbmPingWav.hpp`, 0,5 s prima e 1,5 s dopo ogni decodifica, nome `<periodo>_<ss.s>s.wav`; «Salva tutto» resta il periodo intero);
  - **(b)** in un QSO random, rinunciare dopo N minuti senza ping del corrispondente (10 di serie, regolabile) — FATTA 6/12 (cloud-claude: `NBM/MsGiveUpMin`, Impostazioni › Generale accanto a «Ripetizioni, poi CQ»; vale
    in tutti i modi MS con Auto acceso mentre si chiama il DX, non col CQ);
  - **(c)** doppia passata WSJT-X + MSHV scelta da sola in base alla velocità del PC — FATTA 6/12 (cloud-claude: sottomenu
    «Decoder MSK144», `NBM/Msk144Decoders`, `widgets/NbmMskDecoders.hpp`; lento = 2 core o mskrtd oltre il 35%);
    dall'8/12 (voce 74) Automatico = sempre tutti e due, la misura del PC resta solo nel log;
  - **(d)** nel display MS anche i ping non decodificati e la statistica della sessione — FATTA 6/12 (cloud-claude:
    elenco con righe «—» per i ping non decodificati, doppio clic/tasto destro per decodificarli, `widgets/NbmPingStats.hpp`);
  - **(e)** garantire che nessuna media fra ping o fra periodi entri mai in gioco — VERIFICATA 6/12 (niente codice):
    la media fra periodi («Includi la media», `m_msgAvgWidget`) e' visibile solo in JT4/Q65/JT65 e il bit 16 di
    profondita' si toglie quando la voce e' nascosta (`mainwindow.cpp`, «depth &= ~16»); `mskrtd.f90` tiene fra un
    blocco e l'altro solo la stima del rumore e i messaggi gia' visti (per non ripetere le righe), mai l'audio. Le
    sole medie sono quelle delle trame **dentro un blocco di 0,6 s** (2-3 trame in `msk144spd`, 4/5/7 in Deep in
    `mskrtd`; NAVG=7 in `decodermsk144.cpp` di MSHV), cioe' dentro lo stesso ping. Domanda a IC8TEM (6/12 sera):
    togliere anche queste? **Risposta 8/12: interruttore, di serie acceso** — FATTO 8/12 (ramo `v9-msk144`):
    Decodifica › Decoder MSK144 › «Somma delle trame dentro il ping» (`NBM/Msk144FrameSum`, di serie acceso = come
    prima). Spento = solo trame singole in WSJT-X (`lib/nbm_mskavg.f90`: `msk144spd`/`msk40spd` saltano le maschere
    di 2-3 trame, `mskrtd` niente 4/5/7) e in MSHV (`DecoderMs::SetMskSingleFrames`: `msk144spd`, `msk40spd`,
    `detectmsk144`/`detectmsk40` senza le somme, `msk_144_40_rtd` senza 4/5/7, `opdetmsk144` saltato). Riga nel
    log verboso a ogni cambio. Solo ricezione, protocollo in aria invariato. Prova `test_msk144_frame_sum`; banco
    `nbm_msk144_bench` con `NBM_MSK_SINGLE=1` nell'ambiente.
  - **(c bis)** 8/12: la scritta «Automatic: both on fast PCs, MSHV only on slow PCs» era rimasta dalla 9c, ma dalla
    voce 74 Automatico = sempre tutti e due: ora «Automatic (WSJT-X + MSHV)» (20 lingue). Comportamento invariato.
  - **Numeri del banco (8-9/12)**: ping simulati `msk144sim` (14 ping per file da 15 s, 20 file per livello),
    ping decodificati su 280, finestra di 0,3 s per ping come il clic. Da 0 a +8 dB, ping da 0,1 e 0,3 s: 280/280
    sempre (1.5.0). Ping da 0,1 s: −2 dB 264, −4 dB 53, −6 dB 1, −8/−10 dB 0, identici fra 1.5.0 e ramo nuovo con
    la somma accesa. WAV `samples/MSK144`: 1 e 2 messaggi.
    Somma accesa contro somma spenta (ramo nuovo), ping decodificati su 280:

    | Ping | −2 dB | −4 dB | −6 dB |
    |---|---|---|---|
    | 0,1 s, somma accesa (= 1.5.0) | 264 | 53 | 1 |
    | 0,1 s, somma spenta | 9 | 0 | 0 |
    | 0,3 s, somma accesa | 280 | 273 | 218 |
    | 0,3 s, somma spenta | 23 | 0 | 0 |

    WAV `samples/MSK144` uguali (1 e 2 messaggi). Spegnerla costa quasi tutti i ping vicini alla soglia: per
    questo resta accesa di serie.
- **Dove intervenire**:
  - (a) `widgets/mainwindow.cpp` `fastSink` (~3422, oggi `save_wave_file` dell'intero periodo); spezzoni da
    `PingPeriod::samples` con `PingDecode.t`/`durationMs` (`widgets/NbmPingDisplay.hpp`); `Audio/WavFile.hpp`.
  - (b) stesso blocco della partenza TX delle ripetizioni FT8 in `guiUpdate` (`NBM/AutoSeqRepeats`, `nbmRepeatReset`);
    l'ora dell'ultimo ping del DX va aggiornata in `nbmFastDecodeLine` (~3618); impostazione in `Configuration.cpp`
    accanto alle ripetizioni (commit a7f89c534).
  - (c) `NBM/Msk144Dual` (menu in `widgets/mainwindow_nbmlayout.cpp`), fusione `nbmDualAdd`/`nbmDualFlush` in
    `widgets/mainwindow.cpp`; misura del PC da `m_fCPUmskrtd` e `widgets/NbmResources.hpp` (`cpuCount`).
  - (d) `widgets/NbmPingDisplay.cpp` `refreshList`, `pingDurationMs`, `select`; ping non decodificati da
    `nbm::pingSegments` (`lib/nbm_pingfeatures.hpp`); ridecodifica `MainWindow::nbmPingPick`.
  - (e) verificare `lib/mskrtd.f90` (media coerente di 4/5/7 trame **dentro un ping**, legata alla profondità),
    `lib/msk144spd.f90`, `mshv/HvDecoderMs/decodermsk144.cpp` (NAVG). La media fra periodi (`m_msgAvgWidget`) è solo
    dei modi lenti.
- **Già presente / riusabile**: periodo MSK144 per banda e Sh spenti (già fatti); F Tol 500 Hz (a7f89c534); doppia
  passata e MS-dB (badac0987); elenco dei ping per periodo; reti N1.
- **Rischi**: (c) la doppia passata raddoppia la CPU: il passaggio a solo MSHV deve essere rapido e scritto nel
  verboso. (e) chiarire con IC8TEM se la media delle trame dentro lo stesso ping conta come «media»: toglierla può
  costare decodifiche. (a) i WAV piccoli riducono il disco usato.
- **Prova senza trasmettere**: WAV MSK144 in `samples/MSK144` e il pacchetto di WAV MS dell'operatore;
  `nbm_msk144_bench`; laytest col display MS aperto; banco QtTest per la rinuncia a tempo (orologio finto).
- **Dimensione**: lunga (cinque commit; (b) e (e) brevi).

### 10. FSK441: periodo, auto-sequenza IARU con rete neurale, soglia bassa, testo parziale
- **Decisione di IC8TEM**: periodo T/R regolabile; «Auto-sequenza con la procedura classica IARU (rapporti 26/27, R26,
  RRR, 73 come MSHV)»; «Soglia di rilevamento dei ping bassa»; «anche il testo parziale»; rete «per comprendere se nel
  ping mi posso aspettare un messaggio che sto perdendo e per effettuare l'auto sequence».
- **Cosa deve fare**: in FSK441:
  - periodo scelto dall'operatore;
  - auto-sequenza IARU (26 → R26 → RRR → 73);
  - più ping rilevati;
  - righe anche coi pezzi di messaggio;
  - una rete che segnala i ping che probabilmente contengono un messaggio per me non decodificato, li fa ridecodificare
    e guida l'auto-sequenza sui pezzi.
- **Dove intervenire**:
  - Periodo: `widgets/mainwindow_modes.cpp` (valori di `sbTR`), `widgets/mainwindow.cpp` `on_sbTR_valueChanged`.
    Oggi il motore MSHV **non riceve il periodo**: `widgets/NbmMshvEngine.cpp` chiama solo `setMode`/`SetDecode`.
  - Soglia: `mshv/HvDecoderMs/decoderms.cpp` (`G_MinSigdB`, `DecoderMs::SetDfSdb`, mai chiamata dal motore;
    `SetWords` per il mio nominativo, mai chiamata).
  - Testo parziale: lambda delle righe in `MshvEngine::ensure` (`widgets/NbmMshvEngine.cpp`).
  - Auto-sequenza: le righe FSK441 arrivano a `nbmFastDecodeLine` (~3618) e poi a `processWaitReplyCall`, che si
    aspetta messaggi a 77 bit; i messaggi TX vanno in `widgets/mainwindow.cpp` `genStdMsgs`; generatore
    `nbmGenMsTxWave` (`widgets/mainwindow_nbmlayout.cpp`) → `nbm_ms_txgen_48k` (`mshv/nbm_ms_txgen.hpp`).
  - Rete: accanto a N1 (`lib/nbm_pingfeatures.*`, `PingDisplay::runAuto` in `widgets/NbmPingDisplay.cpp`), strumenti di
    addestramento in `tools/nbm_pingnet/`.
- **Già presente / riusabile**: FSK441 RX/TX con i decoder e i generatori di MSHV; display MS e N1 (spento di serie,
  `NBM/MsAutoNet`); prova andata/ritorno `nbm_ms_txgen_roundtrip`.
- **Rischi**: un'auto-sequenza nuova trasmette: provarla prima tutta in simulazione. La soglia bassa porta più falsi
  (lega con N5, voce 24). La rete deve stare nel 5% di CPU della voce 11.
- **Prova senza trasmettere**: `tools/mshv_ms/ms_gen.cpp` (periodi FSK441 simulati, anche con scintille) e
  `ms_ndecode.cpp`; banco QtTest per la macchina a stati IARU con righe finte; prova andata/ritorno del generatore.
- **Dimensione**: lunga.
- **Stato (8/12 sera, ramo `v10-fsk441`)**: scritta la parte «auto-sequenza IARU» senza rete, come MSHV (IC8TEM: «prima
  come MSHV, poi la rete»), con messaggi FSK441 propri, rapporto automatico dai ping e log a RRR ricevuto + 73: proposte
  1-4 di `docs/FSK441-proposte.md` (dettagli lì). Restano: periodo (proposta 6), soglia bassa (10), testo parziale (9),
  rete (11, 13).
  Verifica (9/12 notte): compila ed è collegato in `nbmodes.exe`; `test_nbm_fsk441_seq` 22/22; `nbm_fsk441_qso_sim` (generatore e
  decoder FSK441 di MSHV, rumore e ping simulati, senza radio) completa il QSO CQ → 27 → R27 → RRR → 73 con log e fine TX
  su 8 semi su 8. Il simulatore ha trovato un difetto del doppio clic (con il seme 2026 prendeva «Q1IC8TEM» da una riga
  rovinata dal rumore): ora vince il nominativo dopo CQ che ricorre più volte. Da collaudare a vista in laytest.

### 11. Reti neurali: registrazioni vere, apprendimento locale, segnare e non togliere, max 5% CPU
- **Decisione di IC8TEM**:
  - «Addestramento con REGISTRAZIONI VERE»;
  - «Le reti imparano anche IN LOCALE … il file appreso sta nella cartella dati e si puo' azzerare»;
  - «Decodifica giudicata falsa (N2/N5): SEGNARLA, NON TOGLIERLA»;
  - «tutte le reti insieme al massimo il 5% sui PC vecchi; oltre il limite si spengono da sole».
- **Cosa deve fare**:
  - riaddestrare N1, N2, N5, N6 e C15 su WAV veri raccolti, prima di ogni installatore;
  - un file appreso per stazione, azzerabile;
  - righe dubbie segnate (grigie o «?»), mai nascoste;
  - un limite comune di CPU con spegnimento automatico scritto nel verboso.
- **Dove intervenire**:
  - N2: `widgets/NbmFalseDecode.cpp` (`n2Features`, `n2TrueProbability`), `widgets/NbmFalseDecodeWeights.hpp`, aggancio
    in `widgets/displaytext.cpp` (~1090-1108). Oggi **forzata spenta** in `widgets/mainwindow_nbmlayout.cpp`
    (`st.n2Mode = 0`): scrive solo «N2 DUBBIA» nel registro.
  - N1: `lib/nbm_pingfeatures.*`, `lib/nbm_pingnet_weights.hpp`, `PingDisplay::runAuto`.
  - N6: `widgets/NbmWideWatch.cpp` (pesi in QSettings `NBM/N6/w`, non in un file né azzerabili).
  - C15: `widgets/NbmG7.cpp` (file `C15-rete-locatori.txt`, `neuronFile`).
  - Limite CPU: `widgets/NbmResources.hpp` (`cpuCount`, `jobCpuSeconds`, `ResourceAlarm`), `widgets/NbmSysStats.hpp`
    `processStat`.
  - Addestramento: `tools/n2/`, `tools/nbm_pingnet/`.
- **Già presente / riusabile**: C15 impara già in locale con esiti veri (modello da copiare); N6 impara in linea; il
  modo «grigie con ⚠» di N2 esiste già (`n2Mode` 1).
- **Rischi**: le registrazioni dei tester vanno raccolte col loro permesso e mai nel repository (come il log C16). La
  misura del 5% va fatta sul PC vecchio. Un apprendimento locale sbagliato non deve peggiorare il decoder: le reti
  segnano soltanto.
- **Prova senza trasmettere**: WAV veri (pacchetto MS dell'operatore, WAV FT8 del 1/12); banco QtTest con un orologio di
  CPU finto per lo spegnimento; prova di azzeramento del file appreso.
- **Dimensione**: lunga (un commit per rete, più quello del limite di CPU).
- **Fatto (11/12, ramo `v11-reti`, installatore di prova 1.7.3-v11)**:
  - **tetto comune del 5% di CPU** (`widgets/NbmNetLearn.*`, `nbm::NetBudget`): N1, N2, N5 e C15 misurano il loro
    calcolo (la N6 si misura ma resta fuori: spenta, il decoder MSHV dovrebbe decodificare tutti i canali, costa di piu'); se nell'ultimo minuto insieme superano il 5% di tutta la CPU del PC, si spegne la piu' pesante per 10 minuti
    (alla terza volta fino al riavvio), riga «RETI CPU» nel verboso; ogni 5 minuti, con le righe RISORSE, la quota di
    ogni rete. Spenta, una rete non segna e non salta nulla. Il riconoscitore MS a priori resta fuori («CPU: nessun
    limite», IC8TEM 8/12). Misura (test_nbm_net_learn::costo, i7-7700): N2 21 us per riga (FT8 affollato 0,006% di un
    nucleo), N1 49 ms per periodo MS di 30 s (0,16% di un nucleo): anche con un PC 4 volte piu' lento restano sotto lo
    0,4% di un PC a 2 nuclei, lontano dal 5%. Manca la misura sul PC vecchio vero (righe «RETI CPU» del verboso);
  - **file appreso azzerabile**: `Reti-apprese.txt` nella cartella dati dell'istanza (N1, N2, N6; scritto con
    QSaveFile ogni 10 minuti e alla chiusura; righe rovinate scartate, la rete riparte dai pesi di serie); i pesi N6
    lasciano QSettings (`NBM/N6/w`, portati nel file una volta). Aiuto › «Azzera l'apprendimento delle reti neurali»
    cancella anche `C15-rete-locatori.txt` e `MS-priori-appreso.txt` (`widgets/mainwindow_reti.cpp`);
  - **N2**: mai piu' nascosta (tolto `n2Mode` 2); segna in grigio con ⚠ solo con i pesi riaddestrati
    (`n2::kTrainedOnReal`, `static_assert` sulla soglia), se no solo il registro. Impara in locale (correzione a*z+b
    dentro 0,5..2 e -2..+2, in uso dopo 300 esiti): il mittente torna in un altro periodo entro 30 minuti, o era gia'
    stato sentito in un periodo prima = vera; non torna = falsa solo se sconosciuto (non lavorato, non LoTW, non in
    CALL3); un esito per stazione ogni 30 minuti; cambio di banda o modo, 3 minuti senza righe, orologio indietro o rete
    spenta dal tetto = attese scartate senza imparare; anche le righe che «solo CQ» non scrive dicono che il mittente e'
    tornato. Riaddestrata su decodifiche vere
    (`tools/n2/LEGGIMI.md`: `etichette.js`, `nbm_n2_features` con lo stesso codice del programma, `addestra.js`):
    dati: 516 WAV FT8 dell'operatore decodificati con nbmodes-decoder (12393 righe) piu' le righe ricevute dei registri
    ALL.TXT (dicembre e generale, una vera ogni 40, tutte le false); etichette: 38085 vere, 50 false (37456 incerte
    fuori). Prova incrociata in 5 parti: rete nuova, soglia 0,01: vere segnate 33/38085 (0,09%), false prese 17/50 (34%);
    rete di prima (simulazioni del 30/11, soglia 0,2): vere segnate 37/38085 (0,10%), false prese 5/50 (10%). La rete di
    prima segnava soprattutto nominativi speciali veri (<EM35UARL>, <A61DD/55>, <R1941MB>...: il «troppe e buone» del
    30/11); la nuova segna le false evidenti (VB2CBI OU2ICA QN00, J30XOW 3L8FWW RH65, CQ X8DG 3LRR1, 6X1CTP FI91) e lascia
    le «false» del registro che sono stazioni vere con locatore giusto (W9DHI PD0AAZ JO22, CQ HG3KA JN95). Le false sono
    poche e in parte sbagliate (circa meta' delle 50 sono stazioni vere sentite una volta sola): con piu' registri e WAV
    dei tester la rete si puo' riaddestrare con la stessa procedura.
  - **N1**: sotto il tetto; la seconda rete ha una correzione appresa sulle zone che fa provare (esito = una decodifica
    nella zona quando il periodo esce del tutto, in uso dopo 60 zone; non contano le zone che la finestra non decodifica
    davvero: periodo escluso, TX, coda piena); una zona si scarta solo se la danno per persa
    sia la rete di serie sia quella corretta. Sui 649 WAV veri dei ping decodificati (8/12 MSK144, 10/12 JT6M) la N1
    proporrebbe 491 zone su 595 (83%), ma sui JT6M chiama «rumore» il 59% dei ping buoni: **il riaddestramento offline
    della N1 non si puo' fare con questi WAV** (contengono solo i ping decodificati, niente negativi): servono periodi MS
    interi registrati;
  - **N5**: sotto il tetto; regola ritoccata sulle 649 righe JT6M vere del 10/12: «RRRR» vale RRR e il mio nominativo o
    quello del DX intero dentro un pezzo rovinato conta («IZ8DSX RRRR RRRR», «…/UDH8BQA RRRR RRRR» non piu' segnate);
    575 righe su 649 restano segnate (quasi tutte caratteri a caso), mai tolte;
  - **N6**: pesi nel file appreso, dentro limiti; un canale si salta solo se lo danno per vuoto sia i pesi di serie sia
    quelli imparati, e con la coda piena si toglie il canale con la piu' bassa fra le «p piu' alta delle due»
    (l'apprendimento puo' solo far saltare meno canali); passo piu' piccolo sul picco in dB, vecchi pesi di QSettings
    portati dentro i limiti. Sui 516 periodi FT8 veri (WAV dell'operatore,
    tutti con decodifiche) i pesi di serie non ne salterebbero nessuno (p media 0,95);
  - **C15**: sotto il tetto (spenta, nessun locatore cambia) e azzerabile dal menu.
  - Prove: test_nbm_net_learn (orologio finto per il tetto, N6 mai spenta, file rovinato, limiti dell'apprendimento,
    esiti N2 con stazione nota, gia' sentita, cambio di banda e silenzio, N6 «entrambe»), test_displaytext, test_nbm_colors::n5MsSuspectRule (righe JT6M vere). Restano: misura sul PC vecchio vero; periodi MS
    interi per la N1; WAV e registri dei tester (col loro permesso) per allargare le false della N2.

### 12. PSK Reporter come conferma delle decodifiche, allargato
- **Decisione di IC8TEM**: «solo come conferma delle decodifiche (filtro a priori), da allargare; niente mappa ne'
  suggerimenti di propagazione».
- **Cosa deve fare**: usare la conferma PSK Reporter su più decodifiche di oggi (altri percorsi, banda larga, fase
  tardiva sotto la soglia attuale), sempre e solo come conferma.
- **Dove intervenire**:
  - `widgets/NbmApFilter.cpp` `ApFilterCore::onDecode` (oggi solo righe a priori a1..a9/q1..q3 sotto la soglia
    `NBM/ApFilter/HoldBelowSnr` = -22).
  - `widgets/NbmApBenchmark.cpp` `ApFilterService::check`/`setHoldBelow`.
  - `widgets/mainwindow_apfilter.cpp` `nbmApFilterHold` (chiamato da `readFromStdout` e dalla fase tardiva).
  - Banda larga: `WideWatch::onDecoded` e `ApRepeatGate` in `widgets/NbmMshvEngine.*` (oggi solo ripetizione, niente
    PSK).
  - #9: `widgets/mainwindow_late.cpp` (solo righe tardive ≤ -20 dB, `PskValidate::request`).
- **Già presente / riusabile**: `widgets/NbmApPskQuery.cpp` `requestIfAllowed`; limite di frequenza comune
  `pskMayRequest`/`pskNoteRequest` (`widgets/NbmPskHeard.cpp`); `parsePskReceivers`; finestra Benchmark a priori.
- **Rischi**: PSK Reporter limita le richieste (429): allargare senza superare il limite comune di 10 minuti. Niente
  rete se l'operatore non ha dato il permesso di lettura.
- **Prova senza trasmettere**: `tests/unit/common/test_nbm_ap_filter.cpp` con risposte PSK finte; finestra Benchmark
  sui WAV.
- **Dimensione**: media.
- **Fatto (9/12, ramo `v12-pskr`)**: `widgets/NbmPskConfirm.*` (nuovo): archivio comune delle risposte PSKReporter per
  banda (`pskConfirmCache`), alimentato dalle risposte (e dagli errori) che il filtro a priori riceve gia'
  (`ApFilterService`, `widgets/NbmApBenchmark.cpp`): **nessuna richiesta di rete in piu'**, limite comune invariato.
  Esiti: confermato, non nell'elenco, elenco troncato, elenco vecchio (> 5 min), nessun dato, rete assente, mittente
  non verificabile. Usi nuovi, sempre e solo conferma:
  - banda larga (`widgets/NbmMshvEngine.cpp`, decoder MSHV FT8/FT4 della banda larga e del secondo canale):
    `apWidePass` = ripetizione come prima, oppure mittente nell'elenco fresco della banda (canali vicini dello stesso
    modo entro 5 kHz); le "a7" mai; riga "AP-filtro: MSHV ... confermata (X attivo su PSKReporter)" nel verboso;
  - fase tardiva sotto la soglia (`widgets/mainwindow_late.cpp`, righe <= -20 dB): mittente gia' nell'elenco fresco
    della banda -> confermato subito (`pskValidated`) senza accodare la richiesta per nominativo di `PskValidate`;
  - `Network/PSKReporter.cpp`: con `--test-mode` niente spot ne' collegamento a PSK Reporter.
  Prove: `tests/unit/common/test_nbm_ap_filter.cpp` (`pskConfirmFromFakeAnswer`, `pskConfirmPartialAndEmpty`,
  `pskConfirmNetworkDown`, `widePassConfirmsByPsk`, `sharedCacheIsOne`): risposte XML finte in stringa; conferma,
  mancata conferma, dati vecchi, rete assente; niente rete. Nessuna stringa nuova visibile (solo registro).
  Esito 9/12: `test_nbm_ap_filter` 65 superate, 0 fallite; `nbmodes.exe` 1.6.0-v12 compilato senza errori; prova a vista
  con `--test-mode --rig-name=laytest-v12` riuscita (nessuna radio, PSK spento, finestra Benchmark a priori con dati
  finti, righe [BIS]/[MAN] visibili); nessuno spot inviato a PSK Reporter. Non unita in `lavoro-locale` (la 1.6.0 e'
  uscita senza questa voce).
  Resta: prova in aria (banda larga accesa sulla stessa banda della radio) e, se serve, richieste PSK anche per le
  bande della sola banda larga (oggi solo la banda della radio, per non superare il limite).

### 13. Banda larga + TCI sullo stesso canale, con rete che osserva e corregge
- **FATTA 11/12, ramo `v13-tci-banda`** (senza installatore proprio: va nella versione intera; da provare con una SunSDR/ExpertSDR vera):
  - `nbmApplySdrConfig` avvia l'I/Q accanto all'audio TCI anche con la sola banda larga (`tciiq::startIqBeside`);
  - nuovo `Audio/NbmTciIq.*`: indirizzo e ricevitore presi dal controllo TCI (`#N` vince), `iq_start:N` dopo `ready;`
    e a ogni riconnessione, frequenza di campionamento del server adottata;
  - la «rete» e' un osservatore a regole (`tciiq::Observer`): flusso fermo 5 s → riavvio del flusso, poi riconnessione
    con attesa 2-4-8-16-30 s (max 8), poi cambio sorgente sul server del controllo, poi resa (o un `iq_start` al minuto
    se il server risponde ma non manda I/Q); in TX si ferma; ogni correzione e' una riga «TCI I/Q: correzione n. K»
    nel verboso; solo comandi `iq_samplerate`/`iq_start`/`iq_stop`;
  - avviso giallo/rosso nella finestra della banda larga (flusso non collegato, senza I/Q, altro ricevitore, muto,
    abbandonato); conteggio dei campioni I/Q nel verboso (al minuto se zero, se no ogni 10 minuti);
  - prove: test_nbm_tci_iq (finto server TCI che cade, si ferma, torna, manda zeri o l'altro ricevitore),
    test_nbm_tci_wide (banda larga vera dentro `SdrAudioInput` col finto server).
- **Decisione di IC8TEM**: «la rete OSSERVA (campioni in arrivo, stato del TCI, errori) e CORREGGE DA SOLA; … solo azioni
  di ricezione (riavvio del flusso SDR, riconnessione TCI, cambio sorgente), mai trasmissione ne' impostazioni TX della
  radio, ogni correzione scritta nel registro verboso».
- **Cosa deve fare**: con l'ascolto a banda larga acceso e il TCI già aperto sulla stessa radio, controllare che il
  flusso I/Q arrivi e, se si ferma, correggere da solo: riavviare il flusso, riconnettere il TCI o cambiare sorgente.
- **Dove intervenire**:
  - `Audio/NbmSdrTci.cpp` `TciIqBackend::open`. È una seconda connessione WebSocket, separata da quella di
    `Transceiver/TCITransceiver.cpp` `do_start`. Manda sempre `iq_start:0` e tiene solo il ricevitore 0, ignorando il
    `#N` scelto per il controllo. Alla chiusura manda `iq_stop:0`. Quando cade scrive solo nel registro, senza
    riconnessione.
  - **Probabile difetto da controllare per primo**: `widgets/mainwindow_nbmlayout.cpp` `nbmApplySdrConfig` chiama
    `startSecondOnly` solo con `m_tci_audio && ch2Enabled`. Con l'audio TCI e soltanto la banda larga,
    `SdrAudioInput::setConfig` (`Audio/NbmSdrInput.cpp`) non ha `lastSink_` e il flusso I/Q non parte mai.
  - Contatori: `frames_`/`overflows_` in `Audio/NbmSdrInput.hpp`, contati solo per il canale principale in `pump`; i
    canali larghi (`wideChannel`) non sono contati.
  - Avvio della banda larga: `MainWindow::nbmWideWatch` (`widgets/mainwindow_nbmlayout.cpp`).
- **Già presente / riusabile**: il controllo di stallo di rtl_tcp (`RtlTcpClient::tick` e `scheduleReconnect` in
  `Audio/NbmRtlTcp.cpp`, 10 s senza dati → riconnessione); `LOG_INFO`/`LOG_WARN` per il verboso.
- **Rischi**: riaprire il TCI non deve mai toccare PTT o TX. Una riconnessione sbagliata può far cadere il controllo
  CAT via TCI, quindi la «rete» va limitata ad azioni RX con un limite di tentativi. Si lega a V12 (voce 36).
- **Prova senza trasmettere**: finto server TCI (come per S2) che a comando smette di mandare I/Q o chiude; banco
  QtTest sul modello `tests/unit/common/test_nbm_rtltcp_collaudo.cpp`; laytest con la sorgente TCI.
- **Dimensione**: lunga.

---

## Parte B – le altre voci ancora in coda

### 14. Traduzioni delle stringhe nuove nelle 19 lingue straniere
- **Fonte**: L1/L2a in REQUISITI («le stringhe NUOVE di NBMODES … restano in inglese finché non tradotte a parte»).
- **Cosa deve fare**: portare nelle 19 lingue straniere (ca, da, de, es, et, fr, hr, hu, ja, lv, pl, pt, pt_BR, ru, sv,
  tr, uk, zh, zh_TW) i testi nuovi entrati dopo l'ultimo giro.
- **Situazione verificata**: dopo aa56b6b08 (ultimo ritocco straniero) `translations/wsjtx_it.ts` ha **circa 135 voci
  nuove o cambiate** (T3 multimodo, schermi piccoli, Schermo automatico/piccolo/normale, ripetizioni poi CQ, CAT, MA CQ
  in slot libero, filtro a priori). Le altre lingue hanno 0 voci «unfinished» solo perché `lupdate` non è più stato
  lanciato. Restano anche le **33 voci italiane senza posizione** (stesso testo in un altro contesto, es. `QObject::tr`
  in `widgets/NbmHunt.cpp`, «Latitude:» in `Configuration.cpp`).
- **Dove intervenire**: `tools/update-translations.py` (lupdate protetto), poi `translations/wsjtx_*.ts`; per le 33 voci
  i `tr()` nei contesti giusti o `QT_TRANSLATE_NOOP` nei sorgenti indicati.
- **Riusabile**: gli strumenti e il metodo delle passate del 4-5/12 (unione, rilettura dei testi misti, nomi dei comandi
  allineati).
- **Rischi**: nessuno su TX o PC. Attenzione a segnaposto, scorciatoie ed entità (controlli già nello script).
  `widgets/*` è in modifica nell'altra sessione: lanciare lupdate dopo i suoi commit.
- **Prova**: `lrelease` senza voci non finite; `tests/unit/common/test_l10n_loader.cpp`; laytest in 2-3 lingue.
- **Dimensione**: media.

### 15. FT8 Activity: togliere il doppione e auto-mercoledì sul comando vero
- **Decisione di IC8TEM** (audit 3/12): «RESTA: rimuovere il doppione di menu e portare l'auto-mercoledì anche sul
  toggle comportamentale».
- **Cosa deve fare**: un solo comando «FT8 Activity». Lo spegnimento automatico fuori dal mercoledì vale anche per il
  comportamento: 1 slot e già lavorato dalla serata.
- **Dove intervenire** (`widgets/mainwindow_nbmlayout.cpp`):
  - `m_nbmFt8Activity` (chiave `NBM/Ft8Activity`, creato in `nbmBuildMockupLayout`, collegato a `nbmSetFt8Activity`);
  - `m_nbmActAct` (chiave `NBM/Activity/On`, creato in `nbmSetupAircraft`), con la logica del mercoledì che oggi vale
    solo per lui;
  - **difetto trovato**: `nbmActivityCheckWindow` e l'annullamento in `nbmSetFt8Activity` usano
    `m_nbmFt8Activity->setChecked(false)`. L'azione è collegata a `triggered`, quindi `nbmSetFt8Activity` non riparte,
    e il limite del già lavorato e `NBM/Ft8Activity` restano accesi.
- **Riusabile**: la sincronizzazione già presente in `nbmSetFt8Activity`; `nbmMaSlotsEffective` in
  `widgets/mainwindow_multianswer.cpp` (in modifica nell'altra sessione).
- **Rischi**: compatibilità con le impostazioni salvate (due chiavi da fondere una volta). Tocca la MA a 1 slot.
- **Prova**: banco QtTest con data finta (mercoledì / giovedì) e controllo delle due chiavi; laytest.
- **Dimensione**: breve.

### 16. Modi per regolamento applicati davvero + estratto ADIF del mercoledì
- **FATTA 7/12** (cloud-claude): solo **avviso** (barra di stato e registro, una volta per banda/modo) alla partenza
  della TX durante la FT8 Activity; estratto `FT8Activity_<data>.adi` a fine orario. `widgets/NbmBandRules.hpp`,
  test_nbm_band_rules.
- **Fonte**: «DA FARE: applicare davvero i modi per banda (warn/restrizione) leggendo questi default, e l'export ADIF
  dell'estratto».
- **Cosa deve fare**: su 144/432 avvisare (o impedire) se il modo non è FT8/FT4 durante FT8 Activity, e a fine serata
  esportare in ADIF i QSO del mercoledì.
- **Dove intervenire**:
  - chiavi scritte in `widgets/mainwindow_nbmlayout.cpp` `nbmFirstRun` (`NBM/Rules/Modes/144` ecc.), oggi **mai
    lette**;
  - controllo in `widgets/mainwindow.cpp` `set_mode`, in `widgets/mainwindow_band.cpp` `applyOperatingBandPlan`, o
    alla partenza della TX in `guiUpdate`;
  - estratto: popup di fine serata in `nbmActivityCheckWindow`/`nbmActivityOptions`.
- **Riusabile**: lettura ADIF in `widgets/NbmImport.cpp` e `logbook/WorkedBefore.cpp`.
- **Rischi**: un blocco della TX va scritto nel registro e deve dire chiaramente perché.
- **Prova**: banco QtTest per la regola banda/modo; estratto da un ADIF di prova (mai il log vero nel repository).
- **Dimensione**: media.

### 17. Pillola EME nelle bande
- **FATTA 7/12** (cloud-claude): pillola «EME» in un gruppo suo in fondo alla fascia dei modi (non fra le bande: le
  pillole delle bande sono i pulsanti di WSJT-X adottati); `nbmSetEmeView`, `TopBars::addToggle`, NBM/EmeView/On e PrevAS.
- **Fonte**: «Pillola EME nelle bande: attiva solo Q65 e JT65 e toglie l'airscatter».
- **Cosa deve fare**: una pillola «EME» che lascia solo Q65 e JT65 tra i modi e spegne l'aircraft scatter.
- **Dove intervenire**:
  - pillole dei modi create in `widgets/mainwindow.cpp` (`addModeGroup`, `setHiddenModes`);
  - `widgets/NbmStrips.cpp` (`addModeGroup`, `setHiddenModes`, `adoptBandButtons`, `setHiddenBands`, `eventFilter`);
  - airscatter in `widgets/mainwindow_nbmlayout.cpp` `nbmSetupAircraft`. Oggi l'azione è locale e non un membro: va
    tenuta come membro, oppure bisogna scrivere `NBM/AS/On` e fermare il timer. Gate ≥50 MHz in `nbmAircraftPoll`.
- **Riusabile**: `MainWindow::nbmModeFamily` (famiglia eme = Q65, JT65, JT4, Echo).
- **Rischi**: nessuno sulla TX. Ricordare lo stato di prima per tornare indietro.
- **Prova**: laytest a vista.
- **Dimensione**: breve.

### 18. Linguetta Frequenze: mostra/nascondi le bande come MSHV
- **Fonte**: «permettere di mostrare/nascondere le bande (non solo i preferiti WSJT-X), come MSHV-IC8TEM».
- **Situazione**: 2936b3347 sceglie solo quali **pillole** mostrare (`nbmModeButtonsDialog`, `NBM/HiddenBands`,
  26 pulsanti fissi). Nella linguetta Frequenze delle Impostazioni e nella tendina delle bande non c'è niente.
- **Dove intervenire**: `Configuration.cpp` (`select_frequencies_tab`, `frequencies_table_view`, filtro
  `filtered_bands_`); `models/FrequencyList.cpp/.hpp` (colonna nuova accanto a `preferred_`); `models/Bands.cpp`.
- **Rischi**: compatibilità del modello salvato (`FrequencyList_v2_101`): una colonna nuova va letta anche dai file
  vecchi.
- **Prova**: `tests/unit/common/test_frequency_list.cpp`, `test_configuration_dialog_layout.cpp`; laytest.
- **Dimensione**: media.

### 19. Airscatter + KST in un processo esterno (valutazione)
- **Fonte**: «valutare lo split (meno risorse impegnate) oltre al gating ≥50 MHz».
- **Situazione**: tutti e due nascono all'avvio dentro il programma (`nbmSetupAircraft`, `nbmSetupKst` in
  `widgets/mainwindow_nbmlayout.cpp`). L'airscatter ha QNetworkAccessManager e timer creati subito (il timer parte solo
  se acceso); la KST ha un QTcpSocket che si connette solo a richiesta.
- **Dove intervenire**: le due funzioni sopra; modello di processo figlio in `main.cpp` (`--nbm-gpu-probe`) e
  `widgets/NbmGpu.cpp`; `DecoderProcessSupervisor.cpp` per il riavvio sorvegliato.
- **Rischi**: un processo in più su Win7 costa più RAM di quanta ne risparmia. **Prima misurare** con Aiuto › Risorse,
  poi decidere. Una prima mossa più semplice: creazione pigra degli oggetti.
- **Prova**: righe RISORSE con airscatter acceso/spento in laytest.
- **Dimensione**: media (breve se basta la creazione pigra).
- **VALUTATA 9/12** (ramo locale `v19-esterno`, niente push): documento `docs/V19-PROCESSO-ESTERNO.md`.
  - A riposo Airscatter/KST non costano niente di misurabile (laytest: 606,7 MB impegnati / 101 MB in uso da spento,
    606,1 / 98,5 da acceso); un processo Qt minimo in piu' costa 35 MB impegnati / 13 MB in uso: **processo esterno
    sconsigliato**, e anche la creazione pigra (meno di 1 MB).
  - Costo vero: `aircraft::windows()` sul thread della GUI, ~1,2 ms per aereo e per percorso; `nbmKstRows` lo ripete
    per ogni utente KST (ogni 120 s e a ogni utente che entra): 150 aerei x 100 utenti = ~19 s di finestra bloccata.
  - Prototipo: prefiltro prudente `aircraft::mayGiveWindow` (stesse finestre, 27-63x piu' svelto), **acceso** in
    `nbmSetupAircraft` (9/12, richiesta IC8TEM; `NBM/AS/Prefilter=false` lo spegne); QtTest `test_nbm_aircraft_prefilter` (16 percorsi, 0 differenze).
  - Laytest 9/12 a 144 MHz in `--test-mode` senza radio, `nbmodes.exe` collegato per intero: prefiltro acceso e
    avviso demo regolare, nessun crash. Manca la prova in aria con la KST.
  - Cache per locatore (9/12, richiesta IC8TEM): `aircraft::GridWindowsCache` in `AsState`; `nbmKstRows` calcola
    una volta per locatore e per giro di Airscatter (30 s) invece che a ogni elenco utenti/utente che entra.
  - Thread per il primo calcolo del giro: FATTO 11/12, voce 174 (ramo `v174-airscatter-thread`, vedi «Rami pronti»).
  - Resta: prova in aria a 144 MHz con la KST aperta (IC8TEM).

### 20. Margini vuoti ai lati di Attività di banda
- **Fonte**: «commit di grafica non impattante (in fondo alla coda)».
- **Dove intervenire**: `widgets/mainwindow_nbmlayout.cpp` `nbmBuildMockupLayout` (`bodyLayout->setContentsMargins`,
  spaziature, intestazione del pannello) e `nbmFitMainArrangement` (rimette i margini compatti/normali);
  `nbmBandPaneMinWidth`; `widgets/mainwindow.ui` `verticalLayout_3`.
- **Rischi**: la disposizione è stata corretta molte volte (1.3.12-1.3.14): rifare le schermate a 1920x1040,
  1366x728, 1024x728 e schermo piccolo.
- **Prova**: laytest con le schermate; `tests/unit/common/test_mainwindow_compact_controls.cpp`.
- **Dimensione**: breve.

### 21. C15: fonte secondaria dei locatori VHF (vhf.csv)
- **Fonte**: «fonte secondaria VHF SOTTO CALL3 e sotto le decodifiche vere; usare il quadrato della CSV solo se UNIVOCO
  per quel call».
- **Situazione**: nessun codice legge vhf.csv.
- **Dove intervenire**: `widgets/NbmG7.hpp/.cpp` (`nbm::Call3Index` `load`/`lookup`, `G7Locator::known`); indice
  secondario usato solo quando CALL3 e le decodifiche non sanno. File dati imbarcato come ALLCALL7/CALL3 (~1 MB).
- **Rischi**: circa il 19% dei nominativi ha quadrati diversi: tenere solo quelli univoci. +1 MB di RAM: caricarlo solo
  da 50 MHz in su.
- **Prova**: banco QtTest con un CSV piccolo (univoco, doppio, assente).
- **Dimensione**: media.

### 22. T3, seguiti: righe doppie fra canali vicini e «Applica» 4 su 5
- **Fonte**: «Da valutare: con «Riempi» a passi di 2,8 kHz un segnale … si vede anche nel canale sotto»; il caso
  «Applica ha preso 4 frequenze su 5» «resta da guardare».
- **Dove intervenire**:
  - righe: `widgets/NbmWideWatch.cpp` `WideWatch::onDecoded` (inserimento della riga e segnale `spotted`, nessun
    controllo fra canali), `updateHeard`. Togliere il doppione con frequenza RF + messaggio nello stesso periodo, oppure
    tenere solo DF 200-3000 Hz quando c'è il canale sopra;
  - Applica: lambda in `widgets/NbmWideWatch.cpp` → `wide::parseDials` (`widgets/NbmWideModes.hpp`) → `setChannels` →
    `nbmApplySdrConfig`. Sospetti: `SdrAudioInput::applyDial` (`Audio/NbmSdrInput.cpp`) salta in silenzio i canali
    fuori banda (riga «fuori banda N»), e `parseDials` scarta i valori ≤ 0,1.
- **Righe doppie: FATTA 7/12** (cloud-claude): `wide::DupFilter` in `widgets/NbmWideModes.hpp` (stesso periodo, stesso
  messaggio, RF entro 50 Hz = doppia, resta la prima, niente spot ripetuto), caso in `test_nbm_wide_modes`.
- **«Applica» 4 su 5: resta** — serve il log verboso di quella prova: la riga «SDR: N canali a banda larga, fuori banda M»
  dice se il quinto canale era fuori dalla banda dell'SDR (oggi lo salta in silenzio).
- **Prova**: `tests/unit/common/test_nbm_wide_modes.cpp` (aggiungere il caso dei due canali vicini e quello dei 5 dial);
  SDR finto «file» come nella misura T3.
- **Dimensione**: breve.

### 23. #12 Riconoscitore MS a priori
- **Fonte**: «PIANO APPROVATO (v1 = gate di confidenza appreso sulle decodifiche marginali, candidati = DX del QSO +
  banda recente + CALL3 locali + attivi su PSKReporter)».
- **Scelte di IC8TEM (8/12)**: «anche testo FSK441 completato»; candidati «prima dx del qso in corso, poi attivi su
  pskreporter, poi call3 locale»; riga sospetta «mostrata, segnata, no auto-seq»; CPU «nessun limite».
- **Situazione**: FATTA 8/12 (ramo locale `v23-ms-priori`, niente push). Nei modi MS non c'era nessuna decodifica a
  priori (MSK144 di WSJT-X e di MSHV: `apmask=0`): il riconoscitore non decodifica di piu', giudica e completa le righe.
  - Ogni riga MS che passa da `nbmFastDecodeLine` (MSK144 W/M/WM, display MS, secondo canale SDR; FSK441 della radio
    quando la voce 10 le manda li') si confronta coi candidati: DX del QSO + mio nominativo + slot MA, poi PSKReporter
    (`pskValidated`, `pskHeardMe`, elenco di banda del filtro a priori), poi CALL3.TXT (1,26 milioni di nominativi con
    la forma di un nominativo, indice compatto ~20 MB costruito in un thread a parte in 0,3-0,4 s).
  - Modi a caratteri (FSK441, FSK315, JTMS, ISCAT, JT6M): un pezzo storpiato o tagliato si completa col candidato
    («C8TEM» -> «?IC8TEM» in fondo alla riga; il testo decodificato non cambia). Prima i nominativi gia' scritti nella
    riga, poi le fonti in ordine; con piu' candidati ugualmente vicini nessuna proposta.
  - Gate di confidenza (piano v1): regressione logistica a 8 ingressi per famiglia (MSK, testo), pesi di partenza a
    mano, appresi in linea (nominativo che torna in un altro periodo entro 10 min = vera; riga senza nessun candidato
    che non torna = falsa; pesi entro +-3 da quelli di partenza), file `MS-priori-appreso.txt` nella cartella dati,
    si azzera cancellandolo.
  - Riga dubbia: mostrata sempre (voce 74), grigia con «?»; non passa da Wait, risposta al CQ, auto-sequenza e
    PSKReporter. Registro: righe «MS a priori».
- **Prova**: `test_nbm_ms_priori` (QtTest, 10 prove: MSK144 vere/false, ordine delle fonti, pezzi, rumore, gate,
  salvataggio). Banco `nbm_ms_priori_bench` (tools/mshv_ms, fuori da «all»): periodi simulati come `nbm_ms_gen` ->
  DecoderMs -> riconoscitore, CALL3.TXT vero:
  - FSK441 seme 1 (150 periodi): righe vere 135, grigie 1 (0,7%); rumore 35, grigie 33 (94%); pezzi 5 giusti, 1 sbagliato;
  - FSK441 seme 2: vere 133, grigie 0; rumore 38, grigie 34 (89%); pezzi 13 giusti, 0 sbagliati (2 su righe di rumore);
  - JTMS (90 periodi): vere 80, grigie 0; rumore 27, grigie 24 (89%); pezzi 6 giusti, 0 sbagliati;
  - MSK144, `samples/MSK144` (2 WAV veri): 3 righe, nessuna grigia; periodi di solo rumore: nessuna riga da MSHV.
  - Tempo: 3-7 ms in media per riga FSK441, 21 ms JTMS; al massimo 0,6 s su una riga JTMS lunga di rumore (scansione di
    CALL3 nel thread della GUI; «nessun limite» di CPU, ma se in aria si sente va spostata in un thread).
- **Resta**: prova in aria e su registrazioni MS vere con false decodifiche (nessun WAV FSK441/JTMS vero disponibile);
  le righe FSK441 della radio arrivano in Attivita' di banda solo con la voce 10. Con la voce 24 (N5) i due segni si
  sommano in fondo alla riga (`nbm::msPrioriMark` e' separato da `NbmFalseDecode.*`, non toccati).
- **Dimensione**: lunga.

### 24. N5 decodifiche false nei modi MS
- **Fonte**: «servono registrazioni vere dei modi MS con false decodifiche».
- **Situazione**: ci sono solo gli strumenti (`tools/mshv_ms/ms_gen.cpp`, `ms_ndecode.cpp`, `gen_fsk441.py`, target in
  `CMake/Mshv.cmake`). Nessuna rete, nessun peso, nessun aggancio.
- **Dove intervenire**: rete sul modello di N2 (`widgets/NbmFalseDecode.*`), aggancio in `widgets/displaytext.cpp`
  allargato ai modi MS; regola «segnare, non togliere» della voce 11.
- **Prova**: WAV MS veri con false decodifiche e periodi simulati con `qrm=1`.
- **Dimensione**: lunga, bloccata dai WAV.
- **Esito 8/12 (FATTA, ramo locale `v24-false-ms`)**:
  - **Misura prima** (banco fuori dal repository: 200 periodi da 15 s di solo rumore e 200 di rumore con scintille,
    impulsi e portanti come `qrm=1`, a 11025 e 12000 Hz; 240 periodi simulati veri per modo con `nbm_ms_gen`, 8
    messaggi, ampiezza 300/1000/3000, con e senza qrm; i 50 ping MSK144 veri salvati l'8/12 10:51-12:03 con DM5KM,
    DL5WP, IT9BDM). Solo rumore: **0 false** in tutti i modi e con tutti e due i decoder. Con le scintille il decoder
    di MSHV da' righe false in JTMS 97 (75 periodi su 200), FSK441 89 (67/200), ISCAT-A 124 (107/200), ISCAT-B 111
    (92/200): testo senza senso (`0# V !*0 K31 ,WX!3`, `VVVV…`, `EJ9EGKVJDLG1WDHG8EUX`, `333`); anche nei periodi veri
    escono pezzi rovinati accanto al messaggio. MSK144: 0 false sia con WSJT-X (`nbm_msk144_bench`, la decodifica del
    ping, non `mskrtd`, con e senza pulizia ZAP/NB) sia con MSHV, sul rumore e sulle scintille; sui 50 ping veri
    WSJT-X da' 44 righe e MSHV 37, tutte giuste. Le
    115 righe MSK144 di ALL.TXT dell'8/12 sono tutte vere: nei dati veri non c'e' nessuna falsa.
  - **Decisione di IC8TEM**: regola «meno di due nominativi» («ma in fsk441 si può anche usare RRR TEM»), segno
    grigio con ⚠ come la N2, solo JTMS, FSK441, ISCAT, JT6M (MSK144 resta com'e').
  - **Fatto**: `nbm::n5MsSuspect` / `n5MsTextMode` in `widgets/NbmFalseDecode.*`: sospetta la riga con meno di due
    nominativi; con CQ, QRZ, RRR, RR73, RO, 73 o un rapporto MS (26..39, R26..R39) ne basta uno; conta anche un pezzo
    finale (da 3 caratteri) del mio nominativo o del DX in corso («RRR TEM»); RRR, 73, R27 da soli non sono sospetti.
    Aggancio in `widgets/displaytext.cpp` subito dopo la N2: grigia, niente grassetto ne' sfondo, «⚠» in fondo, riga
    «N5 SOSPETTA» nel verboso; la riga resta sempre in Attivita' di banda (voce 74). Le righe di MSHV entrano con
    `m_mode` = MSK144: il modo vero lo passa `nbmFastDecodeLine` (una riga in `widgets/mainwindow.cpp`,
    `nbm::n5LineMode`). Una rete come la N2 non si e' fatta: senza false vere da imparare la regola basta.
  - **Misura dopo** (stessa regola sulle righe del banco): segnate JTMS 147/151 false (97%) e 0/261 righe con il
    messaggio; FSK441 134/137 (98%) e 1/257; ISCAT-A 268/269 e 6/179 (3,4%, righe gia' rovinate come
    «IZ8XYZ IK/ABC R-6»); ISCAT-B 196/198 e 3/313. **Vere perse: 0** (niente si nasconde). Scappano false con due
    «nominativi» per caso («K9EL LM5WP 15I», «RRR FL5WP»).
  - **Prove**: `test_nbm_colors` (`n5MsSuspectRule`, righe del banco), `test_displaytext`
    (`n5MsSuspectLinesMarkedNotHidden`: FSK441/ISCAT sospette grigie con ⚠ e mostrate, buone e MSK144 intatte).
    `nbm_ms_gen` e `nbm_ms_ndecode` ora si compilano anche su Windows (fuori da «all»); `nbm_ms_ndecode` passa al file
    dopo la fine della decodifica invece di aspettare 5 s.
  - **Da provare in aria**: FSK441/JTMS veri con scintille (nessun WAV vero di questi modi c'e' ancora).

### 25. F2 Doppler EME: confronto numerico con MSHV-IC8TEM
- **Fonte**: «Collaudo automatico senza radio che calcola RX e TX per ogni metodo … e li confronta con quelli di
  MSHV-IC8TEM» (DA VERIFICARE).
- **Dove intervenire**: `widgets/astro.cpp` `Astro::astroUpdate` (switch per metodo, chiamate ad `astrosub`);
  `tests/unit/common/test_astro.cpp` oggi prova solo la posizione della finestra.
- **Rischi**: i numeri di riferimento di MSHV-IC8TEM vanno presi fuori dal repository (i sorgenti astro di MSHV non ci
  sono).
- **Prova**: QtTest con data e due locatori fissi, 5 metodi (Full Doppler, Own Echo, CFOM, On DX Echo, Call DX).
- **Dimensione**: media.
- **Esito 8/12 (FATTA, ramo locale `banco-25-27-76`)**: numeri MSHV-IC8TEM presi compilando da sole le sue funzioni astro
  (`hvastrodataw.cpp`: astro, MoonDop, moon2) fuori dal repository; in `test_astro` 48 righe fisse (2026-12-08 12:00,
  2027-03-21 18:30, 2026-06-15 03:15; JN70ES contro FN42LL, PM95VQ, QF56OD, KP20LE; 144, 432, 1296, 10368 MHz).
  Scarto NBMODES-MSHV: entro 1 Hz a 144 MHz, fino a 3,8 Hz per GHz (38-40 Hz a 10368 MHz, circa 0,5 m/s di velocita'
  radiale). Terzo calcolo, NBMODES senza file JPL (SLALIB `sla_DMOON`): uguale a JPL entro 0,4 Hz per GHz. Quindi lo
  scarto e' della formula approssimata `moon2` di MSHV (Luna di bassa precisione, derivata a 100 s); NBMODES non si
  corregge. Metodi: le due switch di `astroUpdate` stanno in `Astro::dopplerCorrection` (stesse righe); Full Doppler,
  CFOM, On DX Echo e «nessuno» danno gli stessi RX/TX di `HvAstroDataW::ComputeDoppler` (entro 1 Hz della divisione
  intera); differenze volute fissate in `doppler_methods_differences_from_mshv`: Call DX (NBMODES come WSJT-X: RX sullo
  sked, TX = -eco propria; MSHV sposta lo sked e fa On DX Echo), On DX Echo (MSHV congela l'eco del DX a inizio QSO,
  NBMODES la ricalcola). Own Echo: prima NBMODES non aggiungeva il Tx Shift (MSHV si'); dall'8/12, su decisione
  di IC8TEM, TX = Tx Shift come MSHV (commit sul ramo `banco-25-27-76`).

### 26. F3 Tx Shift fino a ±999,999 MHz
- **Fonte**: «fino a +/-999,999 MHz a passi di 1 kHz come MSHV-IC8TEM … va mostrata la frequenza di trasmissione
  vera».
- **Dove intervenire**: `widgets/astro.ui` `sbibShift` (QSpinBox da -30 a 30 MHz, passo 1 MHz → QDoubleSpinBox con 3
  decimali); `widgets/astro.cpp` (lettura/scrittura, `ibShift = value*1000000`), `Astro::nominal_frequency` (oggi
  «N/A Tx Shift!»); `widgets/astro.h` `ibShift` (l'int basta per 999.999.000 Hz).
- **Rischi**: la frequenza TX sbagliata in EME va fuori banda: controllare il limite «TX fuori dai limiti di banda»
  (popup 8).
- **Prova**: QtTest sul calcolo; laytest a vista.
- **Dimensione**: breve.

### 27. F4 collaudo automatico Echo/CFOM e Q65-60D
- **Fonte**: «eco con CFOM e Q65-60D nel collaudo automatico (eco simulata, WAV Q65-60D)».
- **Dove intervenire**: `tests/unit/echo/`, `tests/unit/streaming/test_streaming_echo.cpp`, `tests/unit/q65/`,
  `tests/unit/common/test_operating_frequency.cpp` (`cfomCorrectionDeferredDuringStopTail`); collaudo al primo avvio
  in `widgets/NbmCollaudo.cpp`.
- **Prova**: eco simulata e WAV Q65-60D generato.
- **Dimensione**: media.
- **Esito 8/12 (FATTA, ramo locale `banco-25-27-76`)**: `test_echo_cfom` (eco simulata a 1500 Hz + resto Doppler,
  rumore e allargamento, passata ad `avecho` con nDop come in MainWindow): CFOM, Own Echo e nessuna correzione trovano
  l'eco (dfreq entro 3 Hz, nqual 9-10); a -23 dB un periodo non basta (nqual 0), la media di 5 si' (nqual 4).
  `test_q65_60d_eme`: periodo da 60 s fatto con `genq65`, sottomodo D, -20 dB in 2500 Hz, spread 10 e 40 Hz, +37 Hz di
  Doppler, decoder Q65 vero: decodifica giusta (f 1036,7 Hz, snr -21); solo rumore: niente. Le prove esistenti (echo,
  q65, `test_operating_frequency` con `cfomCorrectionDeferredDuringStopTail`) passano. **Trovato un difetto**: con CFOM e
  radio a passi di 100 Hz (anche 10 Hz) l'eco si perde (nqual 0): `MainWindow::astroUpdate` arrotonda RX e TX
  (i negativi verso lo zero: -4972 -> -4960 a passi di 10 Hz) e il blocco Echo passa nDop = 0 con CFOM, cosi' il resto
  (-45 Hz / -15 Hz) esce dalla finestra di `echo_snr`. Con il resto in nDop l'eco torna (provato). **Corretto l'8/12** (IC8TEM: «correggi»,
  ramo `banco-25-27-76`): con CFOM nDop = TX - Tx Shift + eco propria - RX sulle correzioni date alla radio
  (`Astro::echoAudioOffset`), arrotondamento al passo simmetrico sui negativi (`Astro::roundToStep`); provato in
  `test_astro` e `test_echo_cfom`. Il collaudo al primo avvio (`widgets/NbmCollaudo.cpp`) non e' stato toccato.

### 28. V1 impostazioni che non perdono le chiavi che non conoscono (verifica)
- **Fonte**: «DA VERIFICARE: QSettings di WSJT-X le conserva gia'; controllare i file propri NBM che si riscrivono
  interi».
- **Situazione**: nessuna riscrittura intera di un file di impostazioni trovata. Si riscrivono interi solo file dati
  (`widgets/NbmCall3.cpp`, `widgets/NbmG7.cpp` con QSaveFile). `JtdxCompanion::prepareConfig`
  (`widgets/NbmJtdx.cpp`) copia JTDX.ini riga per riga e tiene le righe sconosciute.
- **Cosa resta**: una prova automatica che lo confermi, poi la voce si chiude. — FATTA 7/12 (cloud-claude): `test_nbm_settings_keep_keys`
  (QSettings tiene le chiavi sconosciute; la copia di JTDX.ini, ora `widgets/NbmJtdxConfig.hpp`, tiene ogni riga sconosciuta).
- **Dimensione**: breve.

### 29. V2 controllo degli aggiornamenti come VU2CPL
- **FATTA 8/12** (ramo locale `v29-aggiornamenti`, sopra 1cdaedc). Decisione di IC8TEM (8/12, domanda a scelta su
  «cosa deve fare la build di sviluppo»): **canale «sviluppo» separato**, invece di spegnere il controllo.
  - Opzione CMake `NBM_SVILUPPO` (spenta di norma; si accende con
    `NBM_EXTRA_CMAKE="-DNBM_SVILUPPO=ON" build-local.sh configure`): finisce in `nbm_variant.h` e cambia la marca della
    build in «sviluppo» (titolo, registro, Informazioni).
  - Canale «sviluppo» = release con il suffisso che finisce in `-dev` (`1.5.1-dev`, `1.5.1-rc2-dev`,
    `1.5.1-rc2-local-dev`), bozze e pre-release comprese (per le bozze serve il token, come il collaudo).
  - La build di sviluppo vede **solo** il canale «sviluppo» (canale fisso, menu Aggiornamenti con una sola voce
    spenta, il canale salvato non si tocca); le build normali (stabile/collaudo) **non vedono mai** le release `-dev`.
    Il suffisso senza `-dev` (`-local`, `-h5`) deve coincidere come prima. Regola in
    `nbm::version::channelAccepts` (`widgets/NbmVersionCompare.hpp`), usata da `Updater::onReleases`.
  - Il controllo automatico resta come per le altre build (90 s, poi 30 min, 60 min dopo un errore; spento in
    `--test-mode`). Le build delle sessioni (senza l'opzione) non cambiano.
  - Prova: `test_nbm_version_compare` → `dev_releases` e `channels` (17 casi stabile/collaudo/sviluppo).
  - Per pubblicare una build di sviluppo: compilare con `-DNBM_SVILUPPO=ON` e versione con `-dev` o `-devN`, release
    GitHub con tag `v<versione>-dev` (o `-dev2`, `-dev3`...) e il `.nbmpkg` allegato.
  - **PROVATA 9/12** (ramo locale `v29b-aggiorna`, nessuna release creata, nessuna richiesta a GitHub):
    - Difetto trovato e corretto: `1.6.0-dev1` non era riconosciuta come -dev (il canale sviluppo la ignorava) e
      `1.6.0-dev1`, `-dev2` e `1.6.0` valevano uguali (dopo la -dev1 la -dev2 della stessa versione non arrivava mai).
      Ora a parita' di versione e rc la -dev viene prima: `1.5.1 < 1.6.0-dev1 < 1.6.0`, `-dev < -dev1 < -dev2 < -dev10`,
      `1.6.0-rc1-dev < 1.6.0-rc1` (come prima `1.5.1-rc2-dev < 1.5.1-dev`).
    - La scelta della release dall'elenco GitHub e' tolta da `Updater::onReleases` e messa in
      `nbm::version::pickRelease` (stesso codice), provata in `test_nbm_version_compare` → `dev_order` (9 casi),
      `pick` (8 casi: stabile e collaudo ignorano le -dev, sviluppo propone la -dev piu' nuova anche se bozza, niente
      proposta se gia' all'ultima o col suffisso diverso), `pick_edge_cases` (versione fallita saltata, ordine
      qualsiasi, risposta vuota o non valida).
    - Prova a vista senza rete: con `--test-mode` e la variabile `NBM_UPDATE_RELEASES_FILE=<file .json>` (stesso
      formato di `/releases`) «Controlla ora» legge il file al posto di GitHub e scrive nello stato «Prova: sarebbe
      scaricata la X (canale Y)»: non scarica nulla. Senza `--test-mode` la variabile non conta.
    - **Prova a vista FATTA 9/12** (build `1.6.0-dev1` con `-DNBM_SVILUPPO=ON`, `--test-mode --rig-name=laytest-v29`,
      `NBM_TEST_GUI=1`, elenco finto con 1.5.2, 1.6.0-rc1, 1.6.0-dev1/2/3): Aiuto › Aggiornamenti automatici mostra il
      canale fisso «Solo build di sviluppo (release con -dev)»; «Controlla ora» → «Prova: sarebbe scaricata la
      1.6.0-dev3 (canale sviluppo)». Nota: con `--test-mode` senza `NBM_TEST_GUI=1` la disposizione NBMODES (e con
      lei il menu Aggiornamenti) non si costruisce: la voce non c'e' nel menu Aiuto.
- **Fonte**: «se GitHub non risponde tace e riprova dopo un'ora; versioni in ordine anche con rc …; le compilazioni di
  sviluppo non controllano da sole; una finestra aperta dal controllo automatico non ruba la tastiera».
- **Situazione**: `widgets/NbmUpdater.cpp` `compareVersions` ordina già bene (numerico, rc prima della finale) ma
  **senza prova**. Ritenta ogni 30 min invece di 1 h. Solo la build `NBM_COLLAUDO` salta il controllo: le build di
  sviluppo no. Non apre finestre da solo (`nbmUpdaterDialog` è manuale).
- **Dove intervenire**: `widgets/NbmUpdater.cpp` (timer, percorso di errore `onReleases`), riconoscimento della build di
  sviluppo dalla marca della build (V3).
- **Prova**: QtTest su `compareVersions` (rc1 < rc2 < finale, 1.0.3 < 1.0.10).
- **Dimensione**: breve.

### 30. V4 errori di rete nel riquadro Stato, mai un popup a ogni invio
- **FATTA in parte 7/12** (cloud-claude): UDP, N1MM e PSK Reporter vanno nella riga Rete (ora, ultimo riuscito per
  N1MM, «Riconnetti»), niente popup; `nbmNetProblem`/`nbmNetOk`/`nbmNetReconnect`.
- **Seconda parte FATTA 7/12**: DX cluster (segnali `ClusterClient::problem`/`healthy`), server rigctld e TCI nella
  riga Rete; all'avvio una porta occupata non apre piu' il popup; «Riconnetti» riprova rigctld/TCI accesi e il
  cluster. Resta: controllo degli indirizzi con editingFinished.
- **Fonte**: «nel riquadro Stato con l'ora dell'ultimo invio riuscito e un pulsante Riconnetti, mai un popup a ogni
  invio; indirizzi e porte controllati … (editingFinished)».
- **Situazione**:
  - UDP: `MessageClient::error` → `MainWindow::networkError` (`widgets/mainwindow.cpp`) = popup modale;
  - N1MM: popup a ogni invio fallito;
  - `PSKReporter::errorOccurred` (`Network/PSKReporter.hpp`) non collegato nella finestra principale;
  - cluster: lo stato si vede solo nella sua finestra;
  - server rigctld: solo registro (`widgets/NbmRigServer.cpp`).
- **Dove intervenire**: riga «Rete» del riquadro Stato (`mk.statusNet` in `widgets/mainwindow_nbmlayout.cpp`,
  aggiornata in `nbmRefreshMockup`); `nbmShowError`; `Configuration.cpp` (c'è già
  `on_udp_server_line_edit_editingFinished`).
- **Prova**: laytest con porta UDP sbagliata e cluster irraggiungibile.
- **Dimensione**: media.

### 31. V5 riconnessione ogni 5 s e controllo dell'audio della scheda
- **FATTA 9/12** (ramo locale `v31-riconnessione`): logica in `widgets/NbmReconnect.hpp` (prova `test_nbm_reconnect`), `nbmReconnectTick` ogni 500 ms; `rigFailure` senza finestra modale (`nbmCatReconnectStart`/`nbmCatReconnectDone`), `showSoundInError` senza finestra; riavvio con `startSoundcardInputStream` dopo 10 s senza audio, poi ogni 5 s. Nel registro i primi 5 tentativi, poi uno al minuto. TCI e SDR esclusi (TCI: voce 36).
- **Fonte**: «10 s senza audio (trasmissione esclusa) -> lo richiede una volta, poi lo segnala … il controllo
  dell'audio della **scheda audio** (non solo TCI) va fatto in NBMODES».
- **Situazione**:
  - il cluster si riconnette già (`widgets/NbmCluster.cpp`, attese da 30 s a 15 min);
  - TCI e CAT di rete no: un errore porta a `handle_transceiver_failure`/`rigFailure` in `widgets/mainwindow.cpp`
    (un nuovo tentativo, poi finestra modale);
  - l'audio: `nbmRefreshStatusCard` avvisa dopo 10 s senza audio ma **non riavvia**. L'ora dell'ultimo audio è
    `m_nbmLastRxAudioMs`, aggiornata nel sink dei dati in `widgets/mainwindow.cpp`.
- **Dove intervenire**: `nbmRefreshStatusCard` (un riavvio con `MainWindow::startSoundcardInputStream`, poi l'avviso);
  `Audio/soundin.cpp`; per la riconnessione vedi voce 36.
- **Rischi**: un riavvio dell'audio durante la TX va escluso (già escluso dal controllo).
- **Prova**: laytest con la scheda audio staccata (o il dispositivo finto `FixtureAudioInput`).
- **Dimensione**: media.

### 32. V6 la rotella cambia caselle e tendine solo dopo un clic
- **Fonte**: «la rotella cambia caselle numeriche e tendine solo dopo un clic sul campo».
- **Situazione**: `WheelEventForwarder`/`forwardWheelEvents` in `widgets/SettingsDialogLayout.cpp` vale solo per
  l'elenco dei colori. `register_settings_focus_page` (`Configuration.cpp`) non filtra la rotella.
- **Dove intervenire**: le due funzioni sopra; prova `wheelEventsScrollThePage` in
  `tests/unit/common/test_configuration_dialog_layout.cpp` da allargare a spinbox e tendine.
- **Dimensione**: breve.

### 33. V7 righe nuove di serie aggiunte una volta sola agli elenchi personalizzati
- **FATTA 7/12** (cloud-claude) per le frequenze: `FrequencySuggestions::unseen_additions` all'avvio (solo chi ha già
  `SeenSuggestedFrequencyKeys`); bande e modi erano già a posto con gli elenchi dei nascosti.
- **Fonte**: «Righe nuove di serie (frequenze, bande, modi) aggiunte una volta sola agli elenchi gia' personalizzati,
  senza rimettere quelle che l'utente ha cancellato».
- **Situazione**: per le frequenze c'è solo l'avviso dei suggerimenti di WSJT-X (`models/FrequencySuggestions.hpp`,
  `seen_keys`, `show_suggested_frequencies` in `Configuration.cpp`), senza aggiunta automatica. Le pillole hanno già un
  elenco dei nascosti, quindi i modi e le bande nuovi compaiono da soli.
- **Dove intervenire**: `models/FrequencyList.cpp` (tabella di serie), `Configuration.cpp`, chiave
  `SeenSuggestedFrequencyKeys`.
- **Prova**: `tests/unit/common/test_frequency_suggestions.cpp`, `test_frequency_list.cpp`.
- **Dimensione**: media.

### 34. V8 Club Log: stato DXCC, avvisi ATNO/nuova banda, desktop e Telegram
- **Fonte**: «scarico dello stato DXCC … avvisi per ATNO, nuova banda, nuova banda+modo, con notifica sul desktop e su
  Telegram (… nel portachiavi del sistema)».
- **Situazione**: `widgets/NbmLogUpload.hpp` `Service::ClubLog` fa solo l'invio dei QSO.
  — 9/12 (ramo locale `v34-atno`), **parte senza rete fatta**: `logbook/NbmDxccStatus.hpp` (stato DXCC dal log locale:
  lavorato / confermato LoTW / mai lavorato = ATNO, per banda e in totale, con `WorkedBefore::counts`/`distinct_counts`,
  quindi con filtro e azzeramento fittizio del log), `widgets/NbmDxccAlert.*` (notifica del desktop **senza suono**:
  su Windows `Shell_NotifyIcon` con `NIIF_NOSOUND`, perché `QSystemTrayIcon::showMessage` di Qt 5 farebbe suonare
  Windows; altrove `QSystemTrayIcon`; più la barra di stato e una riga nel registro), freno di 10 minuti per paese e
  banda. Caselle in Impostazioni › Notifiche, spente di serie (`NBM/Notify/DesktopAtno`, `NBM/Notify/DesktopNewBand`).
  La riga resta evidenziata dai colori «DXCC nuovo» / «DXCC nuovo sulla banda» di `classifyDecode`. Prova
  `test_nbm_dxcc_alert` (ADIF e cty.dat finti, righe decodificate finte). Testi in inglese con `tr`/`translate`
  (contesti `nbm::DxccAlert` e `nbm::NotifyPage`): la traduzione italiana va aggiunta in `translations/wsjtx_it.ts`
  (file della sessione 87, non toccato).
  **Resta (parte online, con credenziali)**: (1) scarico dello stato DXCC da Club Log (chiave API e password
  dell'utente in `NbmKeychain`, mai nel registro), al più una volta al giorno, salvato su disco e unito allo stato del
  log locale (Club Log conta anche le QSL cartacee); (2) avviso «nuova banda+modo» (oggi solo banda; il modo si aggiunge
  con le colonne FT8/FT4/altri di `WorkedBefore::counts`); (3) Telegram: token del bot e chat id nel portachiavi, invio
  con `QNetworkAccessManager` dello stesso testo della notifica, col freno già scritto; (4) risposte Club Log e Telegram
  finte nel banco QtTest.
  — 11/12 (ramo locale `v34b-clublog-dxcc`), **parte online fatta**: (1) stato DXCC da Club Log all'avvio e ogni 6
  ore, cache `clublog-dxcc.txt`, unito al log locale per gli avvisi (`logbook/NbmClubLogDxcc.hpp`,
  `widgets/NbmClubLogDxccFetch.*`, tabella prefisso -> numero ADIF `logbook/NbmDxccAdif.hpp`); (3) Telegram
  (`widgets/NbmTelegram.*`, token nel portachiavi, «Prova»); finestra `widgets/NbmDxccOnline.*` nel menu dell'invio
  del log; (4) prove `test_nbm_clublog_dxcc` con server finto. **Resta**: (2) «nuova banda+modo»; verificare la
  risposta di Club Log con un account vero (formato non pubblico); colori di `classifyDecode` ancora dal solo log locale.
- **Dove intervenire**: nuovo modulo accanto a `widgets/NbmLogUpload.*`; credenziali con `widgets/NbmKeychain.*`;
  avvisi in `classifyDecode`/`DecodeClassification.hpp`. Gli avvisi **sonori** restano spenti («avvisi sonori mai»):
  solo notifica visiva e Telegram.
- **Rischi**: rete e chiavi API (portachiavi, mai nel registro). Lo scarico va fatto poco spesso (un PC vecchio non deve
  rifarlo a ogni avvio).
- **Prova**: risposte Club Log e Telegram finte nel banco QtTest.
- **Dimensione**: lunga.

### 35. V10 prova WAE con IH9 e cty.dat vero
- **Fonte**: «PROBABILMENTE GIA' COSI' … aggiungere un test con IT9, IG9 e IH9».
- **Situazione**: logica fatta in `logbook/AD1CCty.cpp` (`wae_parents_`). Prove in
  `tests/unit/logbook/test_ad1c_cty.cpp` con dati sintetici per IG9 e IT9. **Manca IH9** e manca una prova sul cty.dat
  vero (VER20250613).
- **Dimensione**: breve.

### 36. V12 TCI robusto come JTDX-VU
- **Fonte**: «riconnessione automatica ogni 5 s … audio di trasmissione di nuovo attivo … un cambio di frequenza
  rifiutato … non fa cadere il collegamento; Fake It: l'eco della frequenza TX … non va presa come nuova frequenza RX;
  il cursore TX mostra la potenza del programma SDR».
- **Situazione** (`Transceiver/TCITransceiver.cpp`):
  - `onDisconnected` azzera solo `inConnected`;
  - `do_poll` lancia un errore su `error_` o `!tci_Ready`, che porta a `handle_transceiver_failure`/`rigFailure`;
  - un cambio di frequenza rifiutato in `do_frequency` fa cadere il collegamento;
  - nel gestore `vfo` ogni frequenza RX passa a `update_rx_frequency`;
  - `drive_` è letto ma non arriva alla finestra;
  - `do_txvolume` imposta solo `txAtten`.
- **Dove intervenire**: le funzioni sopra, più `do_start`, `stream_audio`, `do_audio`, `do_tx_frequency`.
- **Rischi**: tocca la TX (Fake It, potenza). Alla riconnessione la TX deve restare ferma finché l'operatore non la
  riabilita. Provare con SunSDR/ExpertSDR prima di spedire.
- **Prova**: finto server TCI (come per S2) che chiude e riapre, rifiuta una frequenza, rimanda la frequenza TX
  all'inizio della TX; nessun PTT vero.
- **Dimensione**: lunga.
- **Stato (9/12, ramo `v36-tci`)**: FATTA IN PARTE.
  - Server TCI caduto in ricezione: nessun guasto e nessuna finestra; un tentativo ogni 5 s (stessi tempi della
    voce 31, `Transceiver/NbmTciLink.hpp` `nbm::TciReconnect`), con un timer suo da 1 s: l'intervallo di poll del
    TCI porta i flag (audio, potenza...) e `do_poll` in pratica non gira. Alla ripresa `tci_resume` rifa' l'avvio di
    `do_start` (split spento, accensione, RX2, audio, sensori) e rimette la frequenza RX dell'operatore.
  - Caduta in trasmissione: la TX si ferma subito (modulatore a riposo) e la finestra riceve un solo guasto
    («TCI connection lost during transmission»), che passa da `handle_transceiver_failure`: TX, Caccia e MA restano
    ferme finche' l'operatore non le riabilita. `mainwindow.cpp` non e' toccato.
  - Cambio di frequenza interrotto dalla caduta: rimandato (`defer_frequency`) invece di un guasto.
  - Frequenza rifiutata: non avvelena piu' il collegamento (`error_`/`tci_Ready` restano buoni); resta l'avviso non
    bloccante, ma `Configuration::handle_frequency_result` chiude ancora la radio sui «Failed» (da fare: per il TCI
    non chiudere).
  - Messaggi spezzati: `nbm::TciMessageBuffer` riunisce i pezzi; un pezzo senza «;» passa al comando dopo o entro 50 ms.
  - Prove: `test_nbm_tci_link` (logica pura) e `server_drop_in_receive_reconnects_without_failure` nel banco
    `test_tci_transceiver_characterization` (simulatore che chiude e riapre).
  - Esito del banco (9/12, PC molto carico): `test_nbm_tci_link` 10/10, `test_tci_sim_smoke` 13/13, caratterizzazione
    44/45. Il caso `split_and_tx_vfo_settle_before_ptt` e' instabile (passa a PC scarico, fallisce sotto carico) e
    fallisce allo stesso modo con i file della base `lavoro-locale`: non e' della voce 36 (`mysleep5` esce subito se
    un'altra attesa e' gia' in corso). Il nuovo caso di caduta fallisce sulla base e passa sul ramo.
  - Prova a vista (`--test-mode --rig-name=laytest-v36`, finto server `127.0.0.1:40991`): server caduto, tentativi
    ogni 5 s senza finestre, ripristino da solo al ritorno del server. Corretto un doppio ripristino (`tci_link_poll`
    chiamato sia da `link_tick` sia da `do_poll` durante le attese di `tci_resume`): ora una guardia unica.
  - Mancano: eco TX con Fake It (gia' coperta in `EmulateSplitTransceiver::handle_update`, da verificare con TCI vero),
    potenza dell'SDR (`drive_`) sul cursore TX, `do_txvolume`, prova su SunSDR/ExpertSDR veri.

### 37. JTDX-2: filtro «nascondi il mio continente»
- **Fonte**: voce JTDX-2 («nascondi il proprio continente»). «Solo CQ» esiste già (`cbCQonly` di WSJT-X, anche
  sull'UDP con e3fb9584b).
- **Dove intervenire**: `widgets/mainwindow_nbmlayout.cpp` `nbmLoadFilter`/`nbmFilterAccepts` (`NBM/Filter/Continents`),
  `logbook/NbmFilters.hpp` `nbm::DecodeFilter`. Riusare `"!MY"` della Caccia (`widgets/NbmHunt.hpp`).
- **Rischi**: i messaggi per me non vanno mai nascosti (come per gli altri filtri).
- **Prova**: banco QtTest sui filtri.
- **Dimensione**: breve.

### 38. D4 verifica di decoder SD di MSHV e superldpc
- **Fonte**: D4 «decoder SD MSHV e superldpc Decodium da verificare».
- **Situazione**: tutti e due presenti (`lib/ft8var/ft8bvar.f90`, `mshv/HvDecoderMs/decoderft8.cpp`; `lib/superldpc/`
  con `nbm_sldpc.cpp` e `decodium_bridge*.cpp`, compilati da `CMakeLists.txt`) e indicati «sempre accesi» in
  `widgets/mainwindow_nbmlayout.cpp`. Manca una prova dedicata.
- **Cosa resta**: una prova sui WAV (righe con e senza) per chiudere la voce. — FATTA 6/12 (cloud-claude):
  `test_nbm_ft8_sd_sldpc` (`tests/unit/common/check_ft8_sd_sldpc.cmake`) decodifica `samples/FT8/210703_133430.wav`
  tre volte (multithread con superldpc, multithread senza con NBM_SLDPC=0, beta8 a un thread) e legge le colonne del
  benchmark dei decoder: colonne che tornano col totale, superldpc assente quando e' spento, mai meno righe con
  superldpc, fonti non mescolate, SD/FT8S/superldpc al lavoro nel multithread. Da eseguire sul PC (jt9 compilato).
- **Dimensione**: breve.

### 39. G5 Impostazioni nello stile dei bozzetti
- **Fonte**: «NON ANCORA (bozzetto mancante)».
- **Blocco**: in `docs/bozzetti/` non c'è un bozzetto delle Impostazioni: prima va disegnato e approvato da IC8TEM.
  — 9/12 (ramo locale `v39-impostazioni`): bozzetto `docs/bozzetti/Impostazioni-proposta.html/.png` **da approvare**, e
  stile già scritto: `SettingsDialogLayout::styleSheet/applyStyle` (foglio di stile della sola finestra, colori del tema
  scelto, rifatto a ogni apertura; vuoto col tema «WSJT-X classico»): linguette a pillola, riquadri come schede, caselle
  col segno del Display MS, OK col colore d'accento; margini di pagina 9/10 px e 9 px ai lati dentro i riquadri. Nessuna
  impostazione tolta o spostata, chiavi salvate invariate. Foto (1350x720 = spazio utile di 1366x768, temi Chiaro e
  Notte): `NBM_TEST_GUI` + `NBM_SETTINGS_DEMO=<linguetta>` + `NBM_SETTINGS_GRAB=<file.png>` + `NBM_SETTINGS_W/H`, script
  `NBMODES-build/run-v39-test.sh`. Ridisposizione automatica alla larghezza (`GridReflow`, pagina Generale):
  se la pagina e' piu' stretta del contenuto i riquadri a griglia passano a meno colonne (ogni riga del .ui resta
  una riga o va a capo, ordine di lettura invariato, etichetta accanto al campo) e Nominativo/Locatore/Regione IARU
  vanno uno per riga; con spazio sufficiente torna esattamente il .ui. A 1350x720 niente barra orizzontale.
- **Dove intervenire**: `Configuration.ui`, `Configuration.cpp`.
- **Rischi**: dialogo grande, legato a #14 (adattamento al contenuto) e agli schermi piccoli.
- **Dimensione**: lunga.

### 40. U7 «Mi chiama» nel riquadro TX
- **FATTA 9/12** (ramo `v40-michiama`, bozzetto nuovo `docs/bozzetti/MiChiama-proposta.html`, variante A «sobria», da far vedere a IC8TEM): label `nbmTxCallsMe` sotto «TX 00/30» nella scheda QSO con le righe di chi mi chiama dell'ultimo periodo decodificato (elenco della voce 8, `nbm::callsMeLastPeriod`, max 3, rosso / blu se DX del QSO, via dopo 2 periodi); clic = `DisplayText::nbmAnswerCallsMe` = doppio clic in Attività di banda. Spenta di serie: Vista › «Chi mi chiama sotto il riquadro TX» (`NBM/TxCallsMe`) o tasto destro su «TX 00/30». Prove `txCallsMe*` in `test_displaytext.cpp`; demo `NBM_TEST_GUI` + `NBM_TXCALLSME_DEMO`. Niente lampeggio, suono o segni C13 nuovi; la coda MA non è toccata.
- **Fonte**: «avviso «mi chiama» nel riquadro TX (bozzetto MiChiama, da approvare)».
- **Blocco**: `docs/bozzetti/MiChiama-proposta.*` esiste ma non è approvato.
- **Dove intervenire**: riquadro TX in `widgets/mainwindow_nbmlayout.cpp`; segni C13 in `widgets/displaytext.cpp`; coda
  MA. Si sovrappone in parte alla voce 8 (chi mi chiama sempre visibile): farle insieme.
- **Dimensione**: media.

### 41. R6 elenco radio unificato e driver nativi
- **Fonte**: «Elenco radio = WSJT-X + JTDX + MSHV; driver nativi MSHV / Icom LAN» (0%).
- **Dove intervenire**: `Transceiver/TransceiverFactory.cpp` (oggi Hamlib, TCI, Commander, HRD, OmniRig); classi nuove
  sul modello di `Transceiver/HamlibTransceiver.cpp`/`PollingTransceiver.cpp`.
- **Rischi**: controllo radio e PTT nuovi = rischio TX alto. Va provato su ogni radio vera.
- **Dimensione**: lunga.
- **FATTA IN PARTE 11/12 (ramo locale `v41-radio`, da unire; installatore di prova 1.7.3-v41)**:
  - **Elenco unico** (`Transceiver/NbmRigCatalog.*`, `Configuration.cpp`): il testo delle voci resta il nome del .ini, il
    motore è solo disegnato a destra (delegato) e nel suggerimento. Alias presi da `rigctl-jtdx --list` di JTDX 159-32A e
    160-rc4…rc10 e dai nomi radio di MSHV 2.76.7, confrontati a mano col nostro Hamlib 4.7.2: niente alias per numero
    (il 1051 è «Guohe Q900» in JTDX e «Yaesu FTX-1» da noi), niente alias per Guohe Q900/PMR-171 (driver diverso),
    «Yaesu FT-DX101» e «Elecraft K3/KX3» (più modelli). All'avvio solo nome uguale e alias; il confronto senza spazi e
    trattini solo nell'importazione da JTDX/MSHV, e allora la radio non è spuntata.
  - **CAT nativo** (`Transceiver/NbmNativeCat.*` protocollo, `Transceiver/NbmNativeCatTransceiver.*` adattatore):
    Icom CI-V (indirizzo da 19 00 o dalle 25 radio più comuni, frequenza a 5/6 byte, modo dati 1A 06, PTT 1C 00),
    Kenwood/Elecraft (ID, FA a 11 cifre, MD/DA, K3 MD6, PTT TX/TX1/RX, stato da IF), Yaesu NEWCAT (ID, FA a 8 o 9 cifre
    come risponde la radio, MD0x, PTT TX1/TX0, stato da TX;). PTT via CAT, DTR/RTS sulla porta del CAT (linea bassa
    all'apertura e alla chiusura, niente ripristino delle linee di Qt) o Hamlib «None» su un'altra porta.
  - **Revisione avversaria** (11/12, due agenti): corretti ritorno in RX non verificato (ora riletto, 3 tentativi, poi
    errore a schermo), RX all'avvio se la radio era rimasta in TX, scritture seriali non controllate, letture in TX che
    ritardavano l'RX, RTS con handshake hardware (rifiutato), porta PTT vuota/«None», driver della famiglia sbagliata,
    alias Guohe/FT-DX101/K3-KX3, codifica dei commenti, nome sotto la scritta del motore.
  - **Mancano**: FlexRadio/PowerSDR/Thetis, Ten-Tec, Alinco, Xiegu, Lab599 e le altre famiglie native di MSHV; potenza e
    ROS con il CAT nativo; split sulla radio. **Nessuna famiglia nativa è stata provata con una radio vera**: prima di
    consigliarle, prova di ricezione e di PTT (carico fittizio) su IC-7300, TS-590 e FT-991.

### 42. R8 QMAP/MAP65 con I/Q TCI — FATTA il 22/12 (voce 565)
- **Fonte**: «QMAP/MAP65 con IQ TCI (EME 10 GHz)» (nel piano); IC8TEM, 22/12: «poi ho ancora sempre da inserire sdrplay, le extio,
  ic7610 per uso di map65 e qmap».
- **Fatto**: SDRplay, DLL ExtIO (anche a 32 bit, col ponte), IC-7610 e TCI verso MAP65 e QMAP, da una finestra sola. Tabella e misure
  in `docs/MAP65-QMAP-DA-SDR.md`.
- **Manca la prova con i ricevitori veri**: lista per IC8TEM e IK0NHT nello stesso documento.
- **QMAP in tutti i pacchetti**: con la voce 706 (22/12) c'è anche in quelli di Windows a 32 bit, Linux, Arch e Mac. Vuole 850 MB di RAM.
- **Due polarizzazioni con l'RSPduo** (solo valutata, 22/12): si può. L'RSPduo in «dual tuner» dà due flussi sullo stesso orologio, 2 MS/s
  per ricevitore, e MAP65 legge già il formato Linrad con due ricevitori (nrx −2) e ha «Find Delta Phi». Mancano: il modo doppio nel
  motore SDRplay, un secondo flusso in `IqBackend` e in `NbmIqOut` (stesso guadagno per i due canali), una casella nella finestra; QMAP
  deve continuare a ricevere un canale solo. Stima: 2-3 giorni di lavoro, più la prova con un RSPduo e due antenne.

### 43. R9 IC-7610 Main+Sub insieme
- **Fonte**: «doppia decodifica in UNA sola finestra (due pannelli, due decoder)».
- **Valutazione del 22/12 (voce 557)**: la radio manda un solo flusso I/Q per volta, Main **o** Sub (1A 0B 01 o 02, guida
  Icom A7380-10EX): due flussi insieme non esistono.
  - Stessa banda, entro ±830 kHz: c'è già, con il secondo canale o la banda larga. Niente da fare.
  - Due bande diverse, strada consigliata (lavoro medio): Main dall'audio USB di sempre, I/Q sul Sub (1A 0B 02), centro
    letto da 25 01, Dualwatch acceso solo se l'operatore lo chiede. Prima serve la prova di IK0NHT sull'I/Q del Main.
  - Main e Sub da sinistra e destra dell'audio USB: lavoro medio, da verificare con la radio.
  - Alternare Main e Sub a ogni periodo: sconsigliato, si perdono decodifiche.
  - Due pannelli con due decoder: lungo, e pesante per i PC vecchi.
- **Situazione**: `Audio/NbmSdrIcomD3xx.cpp` dà solo il Main. Il doppio ascolto esistente è riusabile:
  `nbmSecondChannel`, `m_nbmMshv2`, `m_nbmPing2`, `nbmDualSameFreqPopup` in `widgets/mainwindow_nbmlayout.cpp`;
  `startSecondOnly` in `Audio/NbmSdrInput.cpp`.
- **Rischi**: due decoder FT8 = CPU doppia, quindi solo sui PC veloci (regolatore).
- **Dimensione**: lunga (serve l'IC-7610).

### 44. S3/S4/S6 + SpyServer/KiwiSDR: altre sorgenti SDR
- **Fonte**: S3 SoapySDR, S4 librerie dirette, S6 OpenHPSDR, S7 SpyServer e KiwiSDR «NON ANCORA».
- **Dove intervenire**: classe `IqBackend` (`Audio/NbmSdrInput.hpp`); registrazione in `Audio/NbmSdrInput.cpp`
  (`iqBackendNames`, `makeIqBackend`) e nelle etichette di `MainWindow::nbmSdrDialog`/`nbmDualSameFreqPopup`;
  `CMake/Sources.cmake`. Modello: `Audio/NbmSdrRtlTcp.cpp` + `Audio/NbmRtlTcp.*`.
- **Rischi**: le librerie esterne non vanno incluse se la licenza lo vieta (P3); su Win7 controllare le DLL.
- **Prova**: finto server come `tests/unit/common/test_nbm_rtltcp.cpp`.
- **Dimensione**: lunga (una sorgente per commit; SpyServer e KiwiSDR sono le più brevi).
- **12/12**: SpyServer e KiwiSDR spostati in testa come voce 44b (ramo `v44-spyserver-kiwi`); qui restano S3, S4, S6.

### 45. L2a (resto) e L2b lingue extra
- **Fonte**: L2a «manca solo qtbase» (pacchetto MSYS2 da installare a cura di IC8TEM, poi una build). L2b: «il resto del
  set YA-NEC/YAEC (fino a 37 totali … con scrittura da destra a sinistra per arabo/ebraico/urdu)».
- **Dove intervenire**: `translations/`, `CMakeLists.txt` (LANGUAGES), `L10nLoader`; per arabo, ebraico e urdu
  controllare la disposizione da destra a sinistra della finestra principale.
- **Fatto il 9/12** (ramo locale `v45-lingue`, da unire):
  - **L2a qtbase**: i `qtbase_*.qm` di Qt 5.15.13 (22 lingue, da un'installazione di QGIS 3.44, LGPL come Qt) sono in `translations/qtbase/` con un LEGGIMI; `CMakeLists.txt` li usa quando in `QT_TRANSLATIONS_DIR` manca il file (pacchetto MSYS2 `qt5-translations` assente). Il portoghese europeo usa `qtbase_pt_BR`. Senza qtbase in Qt 5.15: et, sv, nb, ro, el, lt.
  - **L2b, primo gruppo**: cs, el, ko, lt, nb, nl, ro, sk (set YA-NEC, nessuna da destra a sinistra) in LANGUAGES; `wsjtx_<lingua>.ts` creati con `lupdate-qt5` (stessi sorgenti di `tools/update-translations.py`, euristiche spente), 4720 voci. Tradotte 333 voci (7,1%) per lingua: menu principali di `mainwindow.ui`, voci di menu aggiunte nel codice (`mainwindow*.cpp`) e testi della vista compatta (`nbmBuildCompact`, `nbmApplyCompact*`, `nbmRefreshCompact*`, `nbmFillCompactCombos`, `nbmTxSecsText`); il resto è «unfinished» e si vede in inglese. `lrelease-qt5`: nessun errore. Il menu Impostazioni › Generale › Lingua dell'interfaccia le elenca da solo (L10nLoader::available_languages). Manuale: queste lingue usano quello inglese; nota in manuale-it/en.
  - **L2b, secondo gruppo** (si arriva a 37): ar, he, hi, id, is, th, ur, stesso metodo e stesse 333 voci (7,1%). qtbase anche per ar e he. Da destra a sinistra: `L10nLoader` installa un traduttore minimo che risponde «RTL» a `QT_LAYOUT_DIRECTION` e fissa la direzione quando la lingua scelta si scrive da destra a sinistra (serve per l'urdu, che non ha qtbase: senza, Qt 5.15 rimetteva la finestra da sinistra a destra a ogni cambio di traduzione). Provato con NBM_GRAB: ar (vista normale e compatta) e ur (compatta) a specchio. Pulsanti delle bande: in arabo si leggevano «m 160» (numero + unità girati dal bidi); ora, solo con l'interfaccia da destra a sinistra, un segno LRM invisibile precede il numero (`NbmStrips.cpp` bandLabel, `nbmBuildMockupLayout` per i pulsanti pbXXX e quindi la tendina Banda della compatta). Provato in arabo (normale e compatta) e in italiano (invariato).
  - **Restano**: le stringhe non tradotte delle 15 lingue nuove (af, bn, tl del set YA-NEC non entrano: si è scelto ur, hi, id, th, is), la prova a vista dei pulsanti di Qt e della disposizione da destra a sinistra.
- **Dimensione**: lunga.

### 46. L4 manuale in tutte le lingue
- **Fonte**: «Riscrittura completa del manuale in tutte le lingue di L2».
- **Situazione** (9/12 notte): `manual/manuale-<lingua>.md` in 21 lingue, tutte con gli stessi 71 titoli di manuale-en/it 1.5.0 (stessi livelli e stesse righe). Etichette dei menu prese dai `translations/wsjtx_<lingua>.ts` dove esistono; nuove etichette («Ripetizioni senza risposta», «poi CQ», comandi della vista MSHV) tradotte a mano finché non entrano nei .ts.
- **Resta**: rifare `manual_<lingua>.html` e `NBMODES-manuale-<lingua>.pdf` con `sh manual/build-manual.sh`: servono pandoc (assente), node e Chrome (ci sono); `qt-anchors.js` è già in node. Poi aggiungere le novità della 1.6.0 a tutte le lingue.
- **Dimensione**: lunga.

### 47. Slider di potenza via CAT (in fondo alla coda)
- **Fonte**: «IN FONDO AI COMMIT (bassa priorità, deciso da IC8TEM il 3/12)».
- **Situazione**: si legge soltanto (`Transceiver/HamlibTransceiver.cpp`: `RIG_LEVEL_SWR`,
  `RIG_LEVEL_RFPOWER_METER_WATTS`); manca il `RIG_LEVEL_RFPOWER` in scrittura.
- **Dove intervenire**: stessa catena di `set_agc_off` (`Transceiver/Transceiver.hpp`,
  `Transceiver/EmulateSplitTransceiver.hpp`, `Transceiver/TxInhibitTransceiver.hpp`,
  `HamlibTransceiver::set_agc_off`, collegamento in `Configuration.cpp`); riga Potenza in `nbmRefreshStatusCard`.
- **Rischi**: comando che cambia la potenza della radio: provarlo su IC-7300/7610/9700 prima di spedire.
- **Prova**: `tests/unit/common/test_hamlib_transceiver.cpp` con una radio finta (rig 1 di Hamlib), senza PTT.
- **Dimensione**: media.
- **FATTA 9/12 (ramo locale `v47-potenza`)**: slot `query_rf_power` / `set_rf_power` e segnale
  `rf_power_level (disponibile, percento)` in `Transceiver.hpp`, inoltrati da `EmulateSplitTransceiver` e
  `TxInhibitTransceiver`; `HamlibTransceiver` li offre solo se la radio legge e scrive `RIG_LEVEL_RFPOWER`
  (mai con CAT «None», OmniRig, DX Lab, HRD, TCI: restano «non disponibile»). `Configuration` chiede una sola
  lettura appena la radio va in linea (nessuna scrittura) e nasconde il cursore alla chiusura;
  `Configuration::transceiver_rf_power` parte solo dal cursore. Cursore «Potenza» 0-100 % in
  `widgets/NbmRfPowerControl.*` accanto a Vol TX (una riga in `mainwindow_nbmlayout.cpp`): un comando quando il
  cursore si ferma (300 ms), poi rilettura del valore preso dalla radio. QtTest
  `rfPowerIsReadAndWrittenOnlyOnRequest` con la radio finta (nessuna scrittura all'apertura ne' nel polling, 40 % →
  0,40, fuori scala → 100 %, senza RFPOWER in scrittura → nascosto, nessun PTT). Cattura a vista:
  `NBM_RFPOWER_DEMO=60 NBM_GRAB=<file.png> nbmodes --test-mode --rig-name=laytest-v47`. Manuali it/en e
  le 3 stringhe di `nbm::RfPowerControl` tradotte in tutte le 20 lingue (lrelease-qt5 senza voci incompiute).
  **Da collaudare con la radio vera** (IC-7300/7610/9700) prima di spedire.

### 48. Benchmark WAV di fine progetto
- **Fonte**: «verificare che le decodifiche riportate siano corrette e quante ne prendono in più altri decoder … Da fare
  A FINE PROGETTO».
- **Dove intervenire**: strumenti in `tools/mshv_ms/` (`ms_ndecode.cpp`, `msk144_dbcal.cpp`) e il banco
  `nbm_msk144_bench`; zip dei WAV dell'operatore fuori dal repository.
- **Dimensione**: media.
- **FATTA 9/12 notte (ramo locale `v48-banco`)**: banco ripetibile `tools/mshv_ms/banco_fine_progetto.js` (node) che
  genera WAV simulati (`ft8sim`, `ft4sim`, `msk144sim`, `nbm_ms_gen` FSK441 di MSHV) a livelli scelti, li decodifica
  (`nbmodes-decoder`, `nbm_msk144_bench`, `nbm_ms_ndecode`) e scrive per modo vere, false e tempo. Nessuna
  registrazione dell'operatore: i WAV stanno fuori dal repository e si rigenerano. Risultati e istruzioni in
  `docs/BENCHMARK-FINE-PROGETTO.md`: 460 WAV, nessuna falsa in FT8, FT4, MSK144 e sul solo rumore (FSK441: 2 frammenti
  corrotti su 100 WAV); FT8 pieno fino a -19 dB (12/20 a -21), FT4 fino a -15 (14/20 a -17), MSK144 WSJT-X e pulizia
  NBMODES pieni da -4 dB, MSHV da -2 dB (circa 2 dB in meno), FSK441 19/20 ad ampiezza 1000 su rumore 300. Messaggi di
  prova solo con nominativi e locatori inventati.
- **9/12 mattina, WAV veri** (operatore: «rifai il banco sui miei WAV veri, fuori dal repository», «includi anche gli zip
  e i WAV di JTDX»): `tools/mshv_ms/banco_wav_veri.js` confronta la decodifica di oggi con l'ALL.TXT dell'aria; WAV,
  ALL.TXT e dettaglio con i nominativi restano fuori dal repository. Save (300 FT8, 148 FT4, 50 MSK144), 832 WAV degli
  zip e 21 di JTDX: 96-99% uguale all'aria, righe dall'aspetto falso solo nel banco circa 1 su 3.000; in aria NBMODES
  prende di più del decodificatore da riga di comando (multithread, AP, hash). Numeri in `docs/BENCHMARK-FINE-PROGETTO.md`.

### 49. Difetto Multi Answer: RR73 a log oltre gli slot trasmessi
- **Fonte**: nota delle prove simulate del 5/12 (395d281b5), prova `rr73BeyondSlotsLoggedWithoutTx` segnata
  `QEXPECT_FAIL` in `tests/unit/common/test_nbm_multianswer_sim.cpp`: con più RR73 che slot, `composeTx` registra tutti
  gli slot, ma in aria vanno solo i primi.
- **Nota**: la Multi Answer è in lavorazione adesso nell'altra sessione. Questa voce va **solo segnalata** a quella
  sessione, non fatta in parallelo.
- **Dimensione**: breve.

### 53. Decoder FT4 di JTDX (OSD4, AGC, scarto delle false) con banco contro il FT4 attuale
- **Fonte**: riga 53 del Capitolo 3 (7/12: «ok compila»).
- **Banco (9/12, ramo locale `v53-ft4`)**: `tools/ft4_bench/ft4_bench.mjs` (node). Nove stazioni FT4 (CQ, rapporto,
  R+rapporto, RR73, 73, /P, CQ DX) da 400 a 2400 Hz, DT a caso fra -0,2 e +0,2 s, tutte allo stesso livello SNR_2500;
  segnali puliti da `ft4sim` (SNR 99), rumore e scala identici a `lib/ft4/ft4sim.f90`, seme fisso: i WAV si generano
  una volta e tutti i decodificatori vedono gli stessi file. 20 file per livello, livelli -12, -14, -15, -16, -17, -18,
  -19, -20 dB (1440 decodifiche attese). Vera = testo uguale a quello trasmesso; falsa = qualsiasi altro testo.
  Uso: `node tools/ft4_bench/ft4_bench.mjs --ft4sim <ft4sim.exe> --decoder <nbmodes-decoder.exe> --out <cartella>
  [--files 20] [--levels ...] [--args "-5 -d 3"] [--label nome]` (nel PATH le DLL di fftw-prefix e ucrt64).
- **FT4 attuale (nbmodes-decoder 1.5.x, `-5 -d 3`, PC carico)**:

  | livello dB | -12 | -14 | -15 | -16 | -17 | -18 | -19 | -20 | totale |
  |---|---|---|---|---|---|---|---|---|---|
  | vere (su 180) | 180 | 180 | 180 | 177 | 158 | 79 | 15 | 2 | **971/1440** |
  | di cui con AP (CQ) | 0 | 0 | 0 | 0 | 12 | 21 | 8 | 2 | 43 |
  | false | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | **1** («K1ABC <...> R QC32») |
  | tempo s (20 file) | 4,9 | 5,1 | 5,1 | 5,3 | 6,1 | 4,9 | 3,4 | 2,9 | 37,7 |

  Con `-d 2` (senza OSD): 843 vere, 0 false, 36,3 s.
- **Decoder JTDX (9/12, via di IC8TEM: «sì, scarica il sorgente FT4 di JTDX per la voce 53»)**: file FT4 scaricati da
  https://github.com/jtdx-project/jtdx (commit `2a0e2bea8`, licenza GNU GPL v3 come WSJT-X/NBMODES) in una cartella a
  parte fuori dal repository, letti, mai eseguiti. Portati nel commit `f7aa58533` in `lib/ft4_jtdx/` (nomi `jx4_`,
  provenienza e licenza in testa a ogni file): dati a 73728 campioni, AGCc (`agccft4`), spettri FFT 2560, DT in tre
  segmenti, scarto dei candidati con meno di 20/32 bit di sincronismo, BP + OSD4, sottrazione. Non portati: i controlli
  delle false con l'archivio nominativi di JTDX (`chkfalse8`, `chkflscall`, ALLCALL7: troppi file) e il DT medio.
  Acceso solo con la variabile `NBM_FT4_DECODER=jtdx|jtdx-agcc`. Stesso banco, stesso decoder compilato (1.6.0-v53):

  | decoder (`-5 -d 3`) | vere su 1440 | di cui AP | senza AP | false | tempo s |
  |---|---|---|---|---|---|
  | FT4 attuale | **971** | 43 | 928 | 1 | 47,0 |
  | JTDX | 931 | 2 | 929 | 1 | 128,7 |
  | JTDX + AGCc | 915 | 2 | 913 | 1 | 144,3 |

  Per livello (attuale / JTDX): -16 dB 177/178, -17 158/142, -18 79/64, -19 15/7, -20 2/0; da -12 a -15 tutti e due
  180/180. In QSO (mio IC8TEM, DX W9XYZ, -17..-20 dB, 720 attese): attuale 249 vere (40 AP), JTDX 214 (2 AP), 0 false
  tutti e due; tempo 23,2 s contro 61,0 s. Le false (a -15 dB) sono diverse: attuale «K1ABC <...> R QC32» (file 5), JTDX (file 8)
  un testo libero «068DF36489C1938E5D».
  Senza AP il JTDX decodifica come l'attuale (929 contro 928), ma l'AP di NBMODES (CQ anche fuori QSO, contest) gli
  da' +40 sotto -16 dB; JTDX e' 2,7 volte piu' lento e l'AGCc qui peggiora (i WAV del banco non hanno salti di
  livello). **Esito: il decoder JTDX NON entra** (perde vere): tolto di nuovo dal ramo nel commit successivo, nessuna
  opzione nell'interfaccia, nessuna stringa nuova, manuali invariati. Il port resta nella storia (`f7aa58533`) se si
  volesse riprovare con registrazioni vere (AGCc su segnali con salti di livello) o portare `chkfalse8`.
- **Dimensione**: lunga.

---

### 552. Flathub e Snap: valutazione (20/12, non fatti)

IC8TEM ha chiesto: «si può usare update manager su linux per le distro?». La voce 552 ha fatto i repository APT e
pacman e lo .zsync dell'AppImage. Flathub e Snap sono stati solo valutati, come chiedeva la voce.

- **Flathub (Flatpak).**
  - Pro: un solo pacchetto per quasi tutte le distribuzioni. Gli aggiornamenti arrivano da soli in GNOME Software,
    KDE Discover e nel Gestore aggiornamenti di Mint, che ha Flathub già acceso.
  - Contro, i lavori:
    - un manifest `io.github.ic8tem.NBMODES` con Hamlib 4.7, FFTW, Boost e portaudio compilati dentro;
    - Qt 5.15 dal runtime KDE 5.15, che però è a fine vita: Flathub lo sta togliendo e accetta a fatica le app nuove
      su Qt 5;
    - i permessi `--device=all` per le porte seriali e l'USB del CAT, PulseAudio/PipeWire per l'audio, la rete per
      UDP, TCI e LoTW;
    - il file AppStream (metainfo) con le schermate;
    - una revisione umana di Flathub e un repository `flathub/io.github.ic8tem.NBMODES` da tenere aggiornato a ogni
      release (una pull request per versione, o il bot `flatpak-external-data-checker`).
  - Rischio pratico: CAT seriale e Hamlib dentro la sandbox danno spesso problemi di permessi (gruppo `dialout`/`uucp`
    non visibile). Per molti radioamatori è peggio del .deb.
  - Proposta: farlo solo dopo il passaggio a Qt 6, o se più utenti Linux lo chiedono.
- **Snap (Snapcraft).**
  - Pro: aggiornamento automatico su Ubuntu senza fare niente.
  - Contro:
    - serve un account Snapcraft e la registrazione del nome;
    - per CAT e audio la confinement `strict` richiede le interfacce `serial-port` (connessione a mano o approvazione
      dello Store), `audio-playback`/`audio-record` e `raw-usb`;
    - con `classic` serve la revisione manuale dello Store;
    - Mint blocca snapd di serie, quindi proprio chi usa Mint (la distribuzione citata da IC8TEM) non lo vedrebbe.
  - Proposta: non farlo. Il repository APT copre Ubuntu e Mint con lo stesso .deb di oggi.

Se IC8TEM ne vuole uno, Flathub è il più utile dei due. Serve però una voce a parte, con l'account e la revisione di
Flathub a cura sua.

**Da fare per accendere i repository della voce 552 (solo IC8TEM):**
- creare la chiave e il secret `APT_GPG_KEY`;
- mettere GitHub Pages su «GitHub Actions»;
- ammettere il ramo `carica-release` nell'ambiente github-pages;
- la prima volta, fare un push con `SOLO_REPOSITORY=1`.

I passi sono in `packaging/repository/LEGGIMI-CHIAVE.md`. Il repository pacman e lo .zsync dell'AppImage si provano
solo sulla CI.

## Vista compatta: cosa manca (dopo il commit del 6/12) — voce 60

Bozzetto `docs/bozzetti/Istanze-compatte-proposta.html` (nella copia locale di IC8TEM, non nel repository).
Fatto: Vista › Compatta (Ctrl+Maiusc+P, `NBM/Layout/Compact`), riga dei comandi con ☰ (tutti i menu, Ctrl+Maiusc+M),
nome e colore dell'istanza (`-r`, Vista › Colore dell'istanza…, `NBM/Instance/Color`), tendine Banda e Modo, frequenza,
ora UTC, periodo TX, livello audio, CAT; spariscono barra dei menu, pillole, legenda e colonna Stato/Code/Decodifica
(in WSPR la colonna resta); Attività di banda a tutta altezza; Multi Answer sotto i comandi, oppure il riquadro piccolo
con «Accendi».
Restano (da fare dopo la prova a vista):
- colonna «Paese» nell'Attività di banda come JTDX;
- Tx1–Tx6 su due colonne con il prossimo messaggio evidenziato e gli 8 pulsanti (Abilita TX, Ferma TX, Monitor, Accorda,
  Log QSO, Decodifica, Auto, Pulisci) nella colonna stretta: oggi resta la scheda dei comandi com'è;
- scheda Multi Answer nella forma del bozzetto (stato «3/3 slot · coda 2 · −4,8 dB/slot», tabella degli slot con barra
  delle prove, coda con dB/Hz/km ed etichette «nuovo DXCC»/«nuovo quadrato», piè di pagina dei clic): oggi è la scheda
  «Code e liste» spostata;
- colore dell'istanza anche sulla finestra dello spettro e sulla barra delle applicazioni, tacche degli slot nello spettro;
- dal G19 in REQUISITI (bozzetto `docs/bozzetti/Istanze-compatte-approvato.*`, «alla lettera»): titolo «NBMODES ·
  <istanza>» con banda · modo · «vista compatta» e striscia di 3 px; frequenza grande nella riga, «TX 15/45 · 1°/2°»,
  barretta del livello, «● CAT <porta>»; colonna destra di circa 316 px; RX «slot Multi Answer» con MA accesa;
  fascia in basso (barra del periodo, Ricezione, modo · profondita', numero di decodifiche, scheda audio); finestra
  principale circa 950x640 e Spettro separato circa 950x350 con scala 500-3000 Hz e tacche degli slot; impostazioni
  MA in ☰ › Decodifica › Multi Answer.
- La gestione delle istanze (File › Istanze…, Istanze-proposta) NON e' approvata e non fa parte di G19.
Prova: laytest con `-r` e due finestre affiancate a 1920x1080; Ctrl+Maiusc+P avanti e indietro, WSPR, Multi Answer
acceso/spento, scorciatoie dei menu con la barra nascosta.

**8/12 sera (ramo locale `v60-istanze`)** — IC8TEM, alla domanda «G19 o v4?»: «quale delle due e' piu' compatta?»:
la piu' compatta e' Istanze-compatte (G19, mezzo schermo con lo Spettro a parte), quindi il corpo della vista compatta
ora segue G19 e la griglia 2x3 / Tx1-Tx6 stretti / volumi della v4 (voce 64) escono dalla compatta (la vista normale
non cambia). Sulla riga in alto IC8TEM: «il livello lo sposti affianco a filtri e riformuli compattando».
Fatto (`nbmApplyCompactSide`, `nbmRefreshCompactMa`, `nbmApplyInstanceLook`, `nbmRefreshCompactBar`):
- colonna destra di circa 316 px: Frequenza RX (3 righe; la testata dice «slot Multi Answer» con MA accesa),
  DX Call e Locatore con Az/km, Tx1-Tx6 su due colonne con il prossimo messaggio bordato di blu, 8 pulsanti su due
  righe (Abilita TX, Ferma TX, Monitor, Tune / Log QSO, Decodifica, Auto = Auto Seq, Pulisci), poi la scheda Multi
  Answer. I widget sono prestati (come nella vista JTDX) e tornano al loro posto uscendo; in WSPR non si applica;
- Attivita' di banda con colonna Paese (pallino e paese dopo 45 caratteri, come la vista JTDX); l'elenco delle colonne
  nella testata resta nascosto (scelta di IC8TEM del 30/11);
- finestra Spettro nella compatta senza la sua testata (sottotitolo, Tavolozza, Velocita'): non entra in mezzo schermo;
- scheda Multi Answer del bozzetto: interruttore e stato «N/N slot · coda N · −x dB/slot», tabella degli slot
  (#, Nominativo, Hz, Passo, Prove con barretta verde/arancio), CODA (nominativo, dB, Hz, km, etichetta della novita'
  arancio per DXCC, blu per le altre), piè di pagina dei clic; spenta: interruttore e una riga. Fox e Pile-up Q65:
  la scheda «Code e liste» di sempre; il riquadro piccolo con «Accendi» non c'e' piu';
- riga in alto: barretta del livello e dB in piccolo accanto a Filtri, «● CAT <porta>» (LAN per le radio in rete),
  nome dell'istanza solo nel titolo; striscia di 3 px nel colore dell'istanza;
- titolo «NBMODES · <istanza>   banda · modo · vista compatta»; icona con il quadratino del colore dell'istanza
  (barra di Windows) anche sullo Spettro, titolo «Spettro · <istanza>»; alla prima entrata lo Spettro va sotto la
  finestra, largo uguale, alto circa 350 px (`NBM/Layout/CompactSpectrumPlaced`);
- fascia in basso: barra del periodo (rosso TX, verde mio periodo, grigio), Ricezione/Trasmissione, modo · profondita',
  decodifiche del periodo, scheda audio;
- 18 scritte nuove tradotte in 20 lingue. Le viste MSHV e JTDX non cambiano (la riga in alto della MSHV resta com'era).
Restano:
- scala dello Spettro 500-3000 Hz: non forzata (cambierebbe Inizio/Bin scelti dall'operatore): da decidere;
- striscia colorata di 3 px sulla finestra Spettro (c'e' solo icona e titolo);
- impostazioni MA in ☰ › Decodifica › Multi Answer: restano in cima al ☰ (decisione del 7/12: «multi answer e
  wait-pounce si chiama dal menù a tre barrette»);
- piè di pagina MA: il bozzetto dice «doppio clic = in coda · Ctrl+doppio clic = slot subito», ma nell'elenco della
  coda il doppio clic risponde subito e Ctrl+clic toglie (comportamento di sempre): scritto quello vero;
- **1366x768 (IC8TEM 9/12: «per ora va così»)**: la compatta non scende sotto circa 750x726 px (la tengono larga
  la riga in alto e la colonna destra di 316 px); a mezzo schermo servirebbero 683x768 con lo Spettro sotto. Da fare
  a parte (idee: riga in alto su due righe e colonna ~280 px sotto 760 px di larghezza, caratteri piu' piccoli).
Corretti nella prova (9/12):
- crash rientrando nella compatta dopo esserne usciti (il pulsante Auto veniva cancellato con il contenitore dei pulsanti);
- con la compatta all'avvio o con l'avviso rosso a capo i pulsanti coprivano Tx3-Tx6: i testi a capo (scheda Multi
  Answer, riquadro rosso degli errori) chiedevano a Qt l'«altezza per larghezza» e la colonna finiva sotto il suo
  minimo. Multi Answer sta in un contenitore che non la passa (`NbmNoHfwBox`), il riquadro rosso e' un
  `NbmBannerLabel` che si mette da solo il minimo giusto alla larghezza attuale (vale per tutte le viste);
- «Monitor» e «Abilita TX» tagliati nei pulsanti da ~75 px: meno margine dentro.
- dopo la vista normale la compatta restava alta 865 px (il minimo della scheda Tx arrivava a ~250): ora il minimo e' solo quello delle tre righe di pulsanti, finestra ~750 px (foto v60-1920m).
Provata solo in `--test-mode`, a 1920x1080 con due istanze (`--rig-name=v60a` e `v60b`: normale→compatta e compatta con
MA all'avvio; foto nella cartella delle note della sessione) e la sequenza normale→compatta→JTDX→compatta→MSHV→
compatta→normale→compatta senza errori.

O4 (9/12, commit a parte): Vol RX da -60 a +20 dB in tutti i modi (prima -20); niente piu' caselle numeriche per
Vol RX, AGC e Vol TX: il valore e' scritto sotto l'etichetta e si cambia col cursore, con la rotella sopra il valore o
col doppio clic (piccolo campo: Invio conferma, Esc chiude); in WSPR il valore di Vol RX resta visibile. Provata a
vista solo in `--test-mode` (`--rig-name=v60a`, 1500x950) nelle viste normale, MSHV, JTDX e compatta: valori sotto le
etichette, viste a posto. Doppio clic e rotella non provati a mano. Da guardare a parte (non O4): nella compatta
allargata a 1500x950 il riquadro rosso prende ~100 px di altezza.

## Parte C – voci che chiedono solo una prova (niente codice)

Non sono commit: restano da provare in aria, con hardware o a vista. Elencate per non perderle.

| Voce | Cosa manca |
|---|---|
| #14 Impostazioni | prova a vista (render già verificato) |
| Barre volumi | prova a vista |
| D9 / D10 fase tardiva, Decodium | prova in aria (D10 non parte su Win7) |
| D11 | prova su un PC lento vero |
| T1 | misura sul PC vecchio |
| T2, T3, N6 | prova con un SDR vero e sul PC vecchio |
| B1, B2 + V9 | prova in aria (QO-100 con transverter/LNB, RS-44 in LSB) |
| C13 | prova a vista |
| M1/M2/M4 Multi Answer | prova in aria (in lavorazione nell'altra sessione) |
| N7, N8, R12, L7 | prova in aria / col rotore / con le credenziali |
| S4 rtl_tcp | prova con una chiavetta vera |
| S7 SDRangel | SDRangel vero |
| S8 IC-7610 D3XX (codice verificato il 22/12, voce 557) | prova guidata di IK0NHT con la radio vera: I/Q dalla [USB 2], percentuale di I/Q ricevuta, cavo staccato, banda Sub scelta (con «CAT nativo» e «Icom LAN» 03 e 05 forse seguono il Sub: se è così, usare 25 00 e 26 00), split, DATA MOD. Restano: leggere il centro dell'I/Q dalla radio invece che dal CAT, più letture USB in coda se l'I/Q perde campioni, AGC via CAT con «CAT nativo» e «Icom LAN», avviso a video del secondo canale fuori banda (oggi solo nel registro) |
| Voce 565, MAP65 e QMAP dall'SDR | SDRplay, una DLL ExtIO a 32 bit, IC-7610 (con e senza transverter) e SunSDR veri: lista in `docs/MAP65-QMAP-DA-SDR.md` |
| F1 rotella | prova con rotella e touchpad |
| L2a qtbase | prova a vista di OK/Annulla/Sì/No in it, de, zh, pt (i qtbase_*.qm ora sono in `translations/qtbase`, il pacchetto MSYS2 non serve più) |
| X8 collaboratori | conferma GitHub di IC8TEM |
| Schermi piccoli | prova a vista a 1366x768, 1280x720, 1600x900 sul PC dell'operatore |

## Parte D – voci in coda già fatte (tolte da questo elenco)

Verificate in `git log`:
- 7/12 (1.4.1, ramo collaudo): Hamlib ramo 4.7 (4.7.3 in prova, correzioni K3/K3S); Notifiche come JTDX con serie
  chiara/scura; vista compatta 2x3 con ☰ Operativi; righe di decodifica in stile JTDX con «Mostra DX»; finestra Log
  come MSHV-IC8TEM; importazione ADIF senza doppioni; RX che segue il DX; file delle impostazioni di serie; JTTY tolto
  dall'ini; MSK144: ping di WSJT-X subito, decodifica automatica dei ping appena finiti, decodifiche dei clic in
  Attivita' di banda, pannello «Periodo precedente», 0 dB mobile sulla barra MS;
- voci brevi del 5/12: ripetizioni poi CQ, avvisi sonori mai, F Tol MSK144 al massimo (a7f89c534); fase tardiva
  automatica, periodo MSK144 per banda e Sh spenti erano già nel codice;
- schermi piccoli sotto 1600x900 (72505caec, 836f0b0b2) e scelta Schermo automatico/piccolo/normale (70dc37546);
- Multi Answer: CQ in uno slot libero (603066966); CAT: risposte di un altro programma ignorate (f1f01edcc);
- V9 log QO-100 (245b1d9c3), V3 versione nel titolo, V10 logica WAE (resta solo la prova, voce 35);
- Layout del bozzetto 3/12, G4 popup 3/7/9, «Solo CQ» di JTDX-2, filtri messaggi/UDP, ricercati, bande programmate,
  DXSummit;
- T4 VKVSkimmer: chiusa da IC8TEM il 5/12, niente codice.

Voce 61 (Portare NBMODES a Qt6): ANNULLATA 11/12 da IC8TEM: «la voce che chiede qt6 la cancelli» (Qt6 non gira su Windows 7); i commit Qt6 restano sul ramo `origin/cloud-dev`.

Escluse per decisione di IC8TEM: X8 collaboratori l-papadopol e IZ0JNY (7/12: «non risponderanno», voce 63 chiusa); V13 FlexRadio («ESCLUSO finche' IC8TEM non lo chiede»), gruppo C di VU2CPL («non
riproporlo»).
