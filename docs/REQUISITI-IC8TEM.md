# NBMODES-IC8TEM – requisiti approvati da IC8TEM

Lista di controllo obbligatoria: prima di ogni versione di collaudo (RC) ogni voce va segnata
come FATTO, PARZIALE o NON ANCORA, e l'elenco va riportato a IC8TEM con la versione.
Stato aggiornato al 29/11/2026 (rc3). **Ultimo aggiornamento: 5/12/2026, dopo la 1.3.20-local (609417ae1)** (1.3.0: build collaudo run 47169155004).

- **Lunga, FATTA il 11/12 (voce 300, ramo `v300-sat-split` da `rel190`, per la 1.10.0)**: IT9FTP (tester, QO-100 con up-converter), 11/12: «il programma vede la frequenza dell rtx a 432 e quindi mi manda a log un collegamento a 70cm piuttosto che a 13cm dei 2400» e «Sarebbe interessante una funzione sat con split libero in modo che l'rtx sia visto solo come porta COM cui mandare il segnale di trasmissione e la qrg quella corretta dello split o del transponder»; IC8TEM: «commit per IT9FTP». Perché finiva a 70cm: il log scrive «dial + audio»; la coppia di Strumenti › Crossband RX/TX (13cm/3cm/SAT) vale solo col dial sulla discesa 10489,5-10490 e con lo split acceso; con la radio a 432 senza offset del transverter il dial è 432. (1) **Log**: `nbm::crossband::logFrequencies` (NbmCrossband.hpp): con la coppia spenta, un dial sulla discesa QO-100 o sulla salita 2400,000-2400,500 (solo offset TX) dà comunque FREQ/BAND salita 13cm, FREQ_RX/BAND_RX discesa 3cm, PROP_MODE SAT, SAT_NAME QO-100; un dial a 432 resta 70cm (il programma non può sapere che è un up-converter). (2) **Split libero** (casella nel dialogo Crossband, `NBM/Crossband/FreeSplit`, spenta di serie): la radio fa solo il PTT (Rig «None» + PTT DTR/RTS sulla porta COM, o VOX); Split operation «None» (con la radio «None» lo è sempre; se resta Rig o Fake It la TX è rifiutata con avviso: revisione 11/12, con Fake It e una radio CAT la radio sarebbe andata sulla media frequenza di discesa), nessun dial TX mandato, nessun rifiuto per scarti di lettura del dial TX (era il «ballare»: TX fermata a metà QSO); resta il rifiuto della salita fuori trasponder e, se il modo va davvero alla radio, del trasponder invertente in USB. Riga sotto la frequenza «⇄ TX … MHz (QO-100) · split libero» (con la linguetta QO-100 accesa e l'offset TX della 13cm: «TX 2400,040 · radio 432,040 · split libero»). Testi in italiano in `wsjtx_it.ts`. Revisione avversaria 11/12 (due agenti): corretti split libero con lo split acceso (ora rifiutato), controlli di frequenza non accettata saltati solo con la radio «None», «già lavorato»/banda nuova sulla 13cm anche a coppia spenta (alias di banda `nbmSatBandAlias`), campi SAT/QO-100/FREQ_RX che restavano nel QSO successivo con la registrazione senza finestra (`LogQSO::restoreCrossbandFields`, difetto della V9). Prova `test_nbm_crossband` 11/11 (free_split_refusal, log_frequencies). Non ancora provato in aria.
- **Brevi, FATTE il 11/12 (voce 340, ramo `v340-manuale-wp` da `rel190`)**: IC8TEM: «commit di urgenza: un manuale dedicato al wait and pounce». Nuovo manuale a sé, italiano e inglese: `manual/manuale-wp-it.md` e `manual/manuale-wp-en.md`, con HTML (`manual_wp-it.html`, `manual_wp-en.html`, dentro l'eseguibile: il manuale generale li apre con un collegamento, tasto Indietro per tornare) e PDF (`NBMODES-manuale-wp-it.pdf`, `NBMODES-manuale-wp-en.pdf`). Contenuto, scritto leggendo il codice di rel190: che cos'è il W&P e differenze con aggancio, Ricercati, Caccia W&P+ e Multi Answer; impostazioni passo per passo; pulsante W&P (dove sta, clic caso per caso, «a colpo singolo»: si spegne 3 s dopo la scelta, attesa della risposta 6,2 periodi); tendina «CQ:» voce per voce (chi sceglie e chi salta, già a log = wsjtx.log); opzioni con i valori di serie (Funzioni di attesa, CQ direzionali, Pausa DX occupato, DX non decodificato, Ripetizioni, watchdog); tabella delle opzioni della Caccia; vista JTDX; cinque esempi di QSO; errori comuni e domande frequenti. Schermate in modalità di prova (build 1.9.0, `foto-v340.sh`, NBM_TEST_NO_TX) in `manual/wp-img/`, aggiunte a `nbm_manual.qrc` da `build-manual.sh`; `print.css` tiene le immagini entro la pagina. Collegamento nel manuale generale it/en (introduzione e capitolo Caccia W&P+). Revisione avversaria contro il codice applicata in it/en: «Ignora le stazioni lavorate prima sulla banda», «Ignora oggi/ignorati» e Risp. B4 per ora valgono per il W&P solo in MSK144 (in FT8/FT4 il manuale consiglia «Nascondi le stazioni lavorate prima sulla banda»; correggere il codice è da decidere con IC8TEM); elenco completo di cosa spegne il W&P (Stop, clic su Tx1-Tx6, Alt+G/Ctrl+L, UDP); voce W&P nel ☰ dopo Multi Answer e Caccia; etichetta «Tx watchdog»; ordine della riga sotto il watchdog; Ripetizioni solo FT8/FT4/FT2 con Auto Seq; 3-4 chiamate prima che Abilita TX si spenga; «già nel log» per testo contenuto; sostituzione di «distanza massima» solo nella stessa passata. Da provare: Pausa e «DX non decodificato» nelle viste compatta/MSHV/JTDX (usano nbm::shown su Auto Seq). HTML e PDF rigenerati, PDF e HTML del manuale W&P aggiunti a nbm_manual.qrc. Non ancora provato a vista il collegamento interno nella finestra Aiuto › Manuale.
- **Brevi, FATTE il 11/12 (revisione del manuale W&P, ramo `ik0nht-110`, per la 1.10.0)**: la revisione avversaria del manuale W&P (voce 340) ha trovato che in FT8/FT4 (e negli altri modi a periodi) «Ignora le stazioni lavorate prima sulla banda», «Ignora oggi» e «Ignora gli ignorati» non toccavano la risposta automatica (W&P, «CQ:»): «ignored» restava falso, solo MSK144 e la Best S+P lo usavano. Quindi anche il pulsante Risp. B4 della vista JTDX in FT8 non cambiava nulla. Ora valgono anche lì, con la stessa regola di MSK144 (B4 solo con W&P armato o TX accesa, non con Bypass né con «rispondi a tutti»; l'elenco degli ignorati vince sempre); calcolo solo per i CQ e le righe dirette a me. La sessione generale ha chiesto di procedere («continua pure»). Regola in `nbm::wp::ignoredForAutoAnswer`, prova `test_nbm_wait_pounce` (ignoreRowsForAutoAnswer). Non ancora provato in aria.
- **Brevi, FATTE il 11/12 (IK0NHT, ramo `ik0nht-110`, per la 1.10.0)**: IK0NHT (WhatsApp, girato da IC8TEM): «Se io ti chiamo per x volte senza averti decodificato nbmode si dovrebbe mettere in waiting anziché necessariamente fermarsi». Nuova casella «poi attendi il DX e richiamalo appena è decodificato» (NBM/DxNotDecodedWait, spenta di serie) sotto «Ferma la TX se il DX non è decodificato per:» (voce 250, Impostazioni › Generale). Accesa: quando la voce 250 scatta la TX si ferma come prima, poi si arma l'aggancio della voce 90 (tasto destro su Abilita TX, cornice arancione) sul DX: appena il DX torna a farsi decodificare viene richiamato per i cicli del watchdog, poi di nuovo in attesa, finché il QSO va a log, Halt TX o tasto destro. Se l'aggancio è già armato su un altro nominativo, o con Caccia W&P+, Multi Answer, Fox/Hound, resta il solo stop. Dalla revisione avversaria: l'attesa armata così si chiude se l'operatore chiama un altro, scrive un altro nominativo nel campo DX o fa CQ, e dopo 3 richiami senza QSO (mai TX senza fine con nessuno alla radio). Decisioni in `nbm::jtdxseq` (notHeardAction, autoWaitOperatorMoved, autoWaitExhausted), prova `test_nbm_call_arm` (notHeardThenWaitChoice, notHeardAutoWaitLimits, notHeardThenWaitCallsAgain). Risposte senza codice: l'aggiornamento alla 1.9.0 è quello automatico (Aiuto › Aggiornamenti automatici, acceso di serie); W&P risponde da solo ai CQ secondo la tendina «CQ:» (con «Nessuna» non si accende), per chiamare una stazione precisa quando compare si usa l'aggancio (nominativo nel campo DX + tasto destro su Abilita TX) o la chiamata automatica dei Ricercati. Non ancora provato in aria.
- **Brevi, FATTE il 11/12 (1.8.0, ramo `rel180`)**: IC8TEM: «mi serve comunque che ci sia un installatore con versione 1.7.3 o 1.8.0 che inglobi tutto il lavoro della notte». Il ramo `rel180` parte da `lavoro-locale` (1.7.3) e unisce i rami della notte 10-11/12: v148, v149, v150, v152, v153-154, v155, v162+180, v174, v175, v178, v182 (WAV MSK144), v190-191, v200-204, v181-185 (sBITX), v41, v34 seguito, v156 (IK0NHT), v211-213, v210, v177 (traduzioni), v160 (1-2 di 6), v11, v13. Conflitti risolti tenendo entrambe le parti; nella coda della Multi Answer prima il punteggio con l'andamento dell'SNR (182), a pari punteggio la tratta piu' aperta (200), poi chi chiama da piu' tempo. Manuale it/en rigenerato. Non ancora provato in aria.
- **Brevi, FATTE il 11/12 (voce 270, ramo `v270-q65-jt65-spenti`, per la 1.9.0 prima release ufficiale)**: IC8TEM: «dato che non è mai avvenuto un collaudo in q65 jt65, questi modi restano spenti, e si avvisa con fumetto e popup se l'operatore li vuole abilitare. nel popup chiedi pazienza all'utente ed invitalo a collaborare con una mail a ic8tem@gmail.com e ko-fi». Q65 e JT65 si vedono ma con lucchetto, grigi/tratteggiati e fumetto «non ancora collaudato in aria» (menu Modo, pulsanti della vista classica, pillole, tendina Modo delle viste compatta e MSHV). Tutti i cambi di modo passano da `requestModeChange`: al clic dell'operatore (anche Q65 Pile-up, Ctrl+clic destro su Q65, pillola EME accesa a mano, QO-100) popup gentile con pazienza, ic8tem@gmail.com e Ko-fi cliccabili, «Abilita comunque (sperimentale)» / «Annulla»; da UDP, pillola EME all'avvio o Q65 Pile-up rimasto nelle impostazioni niente popup, solo barra di stato. Sblocco nel .ini, separato e valido per tutte le configurazioni (revisione 11/12: dentro [MultiSettings], come UiLanguage, perché alla radice valeva per un solo profilo): `MultiSettings/NbmModoSperimentaleQ65` e `MultiSettings/NbmModoSperimentaleJT65`, con riga LOG_INFO; caselle in Impostazioni › Generale › «Modi non ancora collaudati in aria» (togliendo la spunta sul modo in uso si torna a FT8). Avvio con Q65/JT65 salvati e bloccati: si parte in FT8 con messaggio nella barra di stato, niente popup. Logica in `widgets/NbmExperimentalModes.hpp` (`nbm::expmodes`), prova `test_nbm_experimental_modes`. Nota nel manuale it/en (EME). Revisione 11/12: stile dei pulsanti Q65/JT65 messo una volta sola per giro (prima 40 setStyleSheet al secondo); pillola EME che non trova Q65/JT65 sbloccati si spegne (con JT65 sbloccato e Q65 no va su JT65); Q65 Pile-up rimasto nelle impostazioni con Q65 bloccato si spegne; bypass del collaudo automatico solo attorno al suo cambio di modo; lucchetto visibile nei menu anche su macOS. Non ancora provato in aria.
- **Brevi, FATTE il 11/12 (revisione 1.9.0, voci 250-251, ramo `rel190`)**: dalla revisione avversaria della 1.9.0 (prima release ufficiale). «Pausa mentre il DX lavora un'altra stazione» (voce 251) ora è **spenta di serie** (NBM/HoldWhenDxBusy = false, fumetto invariato): chi l'aveva già salvata accesa la tiene. Quando è accesa: un DX a slot multipli (Multi Answer di MSHV, SMSG «A RR73; B <DX> -nn», oppure due destinatari nello stesso periodo, anche una chiusura RR73/73, in qualunque ordine delle righe) non mette in pausa per 9 periodi; una riga tardiva di un periodo già superato non riaccende «DX occupato»; il periodo di TX saltato per la pausa non conta come chiamata per Caccia e Ricercati, e allunga di due periodi il timer del W&P Pounce. Voce 250: gli RR73 (Tx4, anche quelli in più della voce 237) non contano come «DX non decodificato». «CQ direzionali solo se per me» vale anche per la Caccia W&P+ (prima chiamava «CQ NA ...» dall'Europa). Prova: test_nbm_jtdx_rc9 (busyMultiSlotSmsg, busyMultiSlotSamePeriod, busyStaleLateLine, notDecodedSkipsRr73). Non ancora provato in aria.

## COMMIT PENDENTI — vista aggiornata post-1.3.0 (3/12)
Le voci già al 100% in codifica **e** consegnate sono considerate chiuse e tolte da questa vista (restano negli elenchi storici più sotto, per memoria). Qui solo ciò che è **pendente in codifica** (A) e ciò che è **finito in codifica ma da collaudare in radio** (B). «% cod.» = quanta parte è scritta e compilata (prove in simulazione/CI). Percentuali segnate «~» = da confermare con IC8TEM.

### A. Pendenti in codifica (< 100%)
| Commit | Descrizione | % cod. | Cosa manca | Build |
|---|---|---|---|---|
| Menu Accessori | menù unico «Accessories» con sottomenù FT8/FT4, EME, Aircraft scatter, Chat&Cluster, Finestre (mappa approvata 3/12) | 100% | prova a vista (46f048a, cloud dc1f9af) | 1.3.0-local (46f048a) e successive |
| Barre volumi RX/TX | lunghezza minima fissa, niente restringimento proporzionale su finestra piccola, valore in dB editabile | 90% | eventuale scorrimento + prova a vista (46f048a, cloud 5eba89e) | 1.3.0-local (46f048a) e successive |
| #14 | audit formattazione Impostazioni (dialogo vuoto/scroll → adatta al contenuto) | 90% | render verificato (NBM_DUMP_TABS a 1366x728 e 960x520) + prova a vista; audit 4/12 fatto: posizione tenuta nello schermo utile, scheda Notifiche conta nella dimensione (segni su 2 righe), etichette lunghe a capo; dimensione ricalcolata dal contenuto, posizione ricordata (46f048a, cloud 1bc16de, 4/12) | 1.3.0-local (46f048a) e successive |
| S8 | IC-7610 diretto (D3XX) e censimento | 70% | hardware | — |
| S7 | SDRangel (REST + I/Q UDP) | 80% | SDRangel vero | — |
| D9 | FT8/FT4 in tre tempi (fase tardiva) | 95% | prova in aria (già +3,9%/+2,1%) | 1.3.0 |
| B1 | bande nuove (4m FT4 70194) | 95% | usare davvero in aria | 1.3.0 (dalla 1.2.2, 6b795ed4b) |
| C16 | «lavorati» per gruppo di bande | 100% | provato col log vero (5/12): 55.623 QSO, 26.927 nominativi, 1.831.036 casi su 17 bande con opzione spenta/accesa, tutti corretti; resta solo l'uso in aria | — |
| D11 | riduzione candidati FT8 (PC lenti) | 98% | provato in simulazione (1 core, 5/12, tabella «D11 – prova su PC lento simulato»); resta la prova su un PC lento vero | — |
| C13 | Notifiche: 4 voci (Other std msg, RR73/73, invertiti, Markers); Show DX tolta, non identificata (4/12) | 98% | prova a vista | — |
| M1/M2/M4 | Multi Answer (slot simultanei, SMSG) | 90% | prova in aria delle correzioni MA/MAP (a2a8799, 715145a, a3799420d, e5e9df9c2); 51652b43c e 70857978c (4/12) | 1.3.4-local (6897c0f48) / 1.3.3-collaudo (9a747f68b) |
| T1 | meno RAM/CPU | 80% | misura sul PC vecchio | 1.3.1 (3ff27d4) |
| T2 | ascolto HF a banda larga | 100% (da provare) | — | — |
| C15 | rete dei locatori cambiati | 100% | — (si addestra da sola in aria; da guardare le righe «LOCATORI rete» nel registro) | — |
| N6 | canali dell'ascolto banda larga | 90% | prova con SDR | — |
| N7 | «chi mi sente» (PSKReporter) | 90% | prova in aria | 1.3.0 (cdbf37b) |
| N8 | avviso tropo/Es dalle decodifiche | 90% | prova in aria | 1.3.0 (cdbf37b) |
| R12 | rotore rotctld (clic→azimut, «fuori lobo») | 90% | prova col rotore | 1.3.0 (cdbf37b) |
| L7 | log a QRZ Logbook + Club Log | 90% | prova con credenziali | 1.3.0 (cdbf37b) |
| D10 | Decodium (Qt6) fase tardiva | 90% | prova in aria (non parte su Win7) | — |
| L2a | lingue da WSJT-X/JTDX/MSHV: 14 WSJT-X + 8 nuove da JTDX (fr, pt, pt_BR, sv, tr, et, hr, lv; parziali) in 9047d929d; lupdate protetto su tutte le 22 in 5b49ed13b (revisione: testi di T()/TR::tr ora in tutte le lingue, voci morte lasciate vanished, 33 voci italiane ancora fuori da lupdate); MSHV verificato (nulla di compatibile) | 90% | manca solo qtbase: serve il pacchetto MSYS2 mingw-w64-ucrt-x86_64-qt5-translations (lo installa IC8TEM), poi una build | 1.3.4-local (6897c0f48); 5b49ed13b non ancora in build |
| N5 | falsi nei modi MS | 15% | WAV MS reali con false decodifiche | — |
| B2 | crossband RX/TX (QO-100/RS-44/160m Asia) + V9 log LoTW | 90% | prova in aria (QO-100 con transverter/LNB; RS-44 in LSB) | commit B2/V9 del 5/12, non ancora in build |
| #12 | riconoscitore MS a-priori | 5% | WAV veri (piano approvato) | — |
| G5 | Impostazioni in stile bozzetto | 0% | bozzetto da disegnare | — |
| U7 | «Mi chiama» nel riquadro TX | 0% | bozzetto da approvare | — |
| R6 | elenco radio unificato + driver nativi | 80% (voce 41, 11/12, ramo `v41-radio`) | prova delle tre famiglie native con radio vere (nessuna provata in aria) | 1.7.3-v41 (prova) |
| R8 | QMAP/MAP65 (I/Q TCI) | 0% | — | — |
| R9 | IC-7610 Main+Sub insieme | 0% | — | — |
| L2b | lingue extra (set YA-NEC/YAEC, fino a 37) | 0% | dopo L2a | — |
| L4 | manuale in tutte le lingue | 0% | — | — |
| G19 | Vista compatta per istanze affiancate, alla lettera del bozzetto Istanze-compatte (approvato 6/12); va dopo le traduzioni (L2a, L2b, L4) | 40% (prima parte b80a5c7 su cloud-claude) | tutto: vedi G19 in «Finestra principale e bozzetti» | — |
| T3 | misura RAM/CPU dei 3 modi banda larga + ascolto multimodo | 100% (misura 5/12); multimodo FT8+FT4(+FT2) fatto 5/12 (8c5ed22f1, 2e34cf32e) | resta una prova su un PC vecchio vero e con un SDR vero; vedi «T3 – misura» | 19090bba2, 8c5ed22f1, 2e34cf32e non ancora in un installatore |
| T4 | idee VKVSkimmer | chiusa | chiusa 5/12: nessuna innovazione da VKVSkimmer per NBMODES (decisione IC8TEM), niente codice | — |
| S4 rtl_tcp | sorgente SDR rtl_tcp (chiavette RTL-SDR via rete) | 92% | collaudo automatico senza chiavetta passato (test_nbm_rtltcp_collaudo: server rtl_tcp finto in tempo reale, periodo FT8 a 240k e 2,048 MS/s, riconnessione, PC fermo 3 s: 20-21 decodifiche su 21 come il WAV); manca la prova con una chiavetta RTL-SDR e rtl_tcp; nome leggibile nell'elenco Sorgente (oggi «rtl_tcp») | commit S4 del 5/12, non ancora in build |
| S3/S6 | sorgenti SDR aggiuntive (SoapySDR, OpenHPSDR, SpyServer, KiwiSDR…) | 0% | dopo il 4/12 | — |

### B. Finiti in codifica (100%), da collaudare in radio
| Commit | Descrizione | Build | RX | TX |
|---|---|---|---|---|
| MSK144 «tutti i ping» | mskrtd: ogni ping con SNR diverso, come MSHV | 1.3.0 | sì | — |
| MSK144 doppia passata | (W)/(M)/(WM) WSJT-X+MSHV, fusione a tolleranza | 1.3.0-local (46f048a) e successive | sì | — |
| MS-dB | doppia passata: dB di MSHV riportati sulla scala WSJT-X (tabella misurata con il banco offline nbm_msk144_dbcal su 244 ping: scarto rms 3,4 dB invece di 8,7); le righe (WM) tengono dB, T e DF di WSJT-X; doppia passata spenta = nessun cambiamento | build dopo il 5/12 | sì | — |
| Modi MS via MSHV | FSK441/JTMS/JT6M/ISCAT (decoder unico MSHV, tutti i ping nativi) | runtime | sì | — |
| AGC −60 / attenuazione RX per banda | slider per banda | 1.3.0 | sì | — |
| EME Trx per banda | temp. rumore regolabile nel Dgrd nativo | 1.3.0 | sì (EME) | — |
| #8 KST chat | ON4KST, 3 pannelli, distanza/azimut, indicatori | 1.3.0 | sì | — |
| #9 validazione PSKReporter | su richiesta, throttle 10 min, ✓PSK | 1.3.0 | sì | — |
| #13 EME chat emechat.com | Edge esterno + finestra Luna/Dgrd (astrosub) | 1.3.0 | sì | — |
| W1 Caccia W&P+ | fix auto-sequenza (BG0FQU/JQ7GAD) | 1.3.0 | sì | sì |
| #5/#6/#7 aircraft scatter | maschera orizzonte, rotore PstRotator UDP 12040, angolo d'arrivo | 1.3.0 | sì | — |
| HOT A/B modi MS | angoli hot-spot MS davanti ai commit | 1.3.0 | sì | — |
| U8 profili stazione | menù Profili (switch MultiSettings sicuro) | 1.2.0 (272df8462) | — | — |

> Nota: l'all-ping sui **modi veloci** (fast9) del 3/12 è stato **annullato** nella build 1.3.0 — non serve: in NBMODES FSK441/JTMS/JT6M/ISCAT passano già dal decoder MSHV, che mostra tutti i ping nativamente. Resta l'all-ping **MSK144** (mskrtd). Chiusi e tolti da questa vista anche (ora 100%): #17 import logbook, #18 wizard re-init, layout (striscia pillole + card comprimibili), colori finestra Locatori, #15/#16 installatore/crediti.

### C. Commit del 4/12 dopo la 1.3.0 (installatori locali)
Installatori locali: 1.3.0-local 46f048a, 1.3.1 a2a8799, 1.3.2-local e0965bb, 1.3.2-collaudo f4ad1f6, 1.3.3-collaudo 9a747f68b, 1.3.3-local 950c5c404, 1.3.4-local 6897c0f48, 1.3.5-local 20dcb7e9e, 1.3.7-local da0828854 (la 1.3.6 non e' uscita: confluita nella 1.3.7), 1.3.8-local 356e3c55c, 1.3.9-local 71a1a6ac2, 1.3.10-local 2936b3347, 1.3.11-local 0bcf36cc2, 1.3.12-local 504e0236d, 1.3.13-local 7675088f5 (non distribuita: layout ancora errato alla prova a video), 1.3.14-local fc4bfc8d3, 1.3.15-local 9ea8f4ced (+ D11 PC lento, italiano ripassato), 1.3.16-local 172981345 (+ Tune traducibile), 1.3.17-local 245b1d9c3 (non distribuita: barra del periodo fuori posto), 1.3.18-local ed6a63fb2 (+ B2 crossband, V9), 1.3.19-local 4916fb7da (+ filtro a priori con Benchmark, menu ad albero, colonna destra scura con striscia delle card, D2 drift fino a ±5 Hz/s, T3 banda larga senza blocchi e multimodo FT8+FT4, S4 rtl_tcp; T4 cestinata), 1.3.20-local 609417ae1 (+ tema scuro completo: barra del periodo, Nominativo DX, Caccia W&P+, livello, barre di scorrimento; nome leggibile rtl_tcp; prova test_displaytext corretta). Dettaglio nel tracker Excel.

| Commit | Descrizione | Hash | Build | Cosa manca |
|---|---|---|---|---|
| LOGV | log verboso: file unico NBMODES-verbose.log, sempre in append | b1203cb | 1.3.0-local (46f048a) e successive | prova |
| MAP-73 | MAP: niente disable-TX-su-73 con slot simultanei | 5c07ee8 | 1.3.0-local (46f048a) e successive | prova in aria |
| MA-clic | Multi Answer: doppio clic su un segnale = in coda MA | 9066bde | 1.3.0-local (46f048a) e successive | prova in aria |
| PSK-20 | validazione PSKReporter (#9) solo per SNR <= -20 dB | 91070b3 | 1.3.0-local (46f048a) e successive | prova in aria |
| Card Stato | card Stato comprimibile che si apre davvero | becb7b1 | 1.3.0-local (46f048a) e successive | prova a vista |
| COLL MA-MAP | build di collaudo mirato Multi Answer + MAP (NBMODES-COLLAUDO) | 4a2ebb0 + 447bc9b | 1.3.1-collaudo (a2a8799) | prova in aria |
| IK0NHT | correzioni dal log di IK0NHT (Multi Answer, Caccia, MAP, TX dopo Halt/watchdog) | c86bd5d + b551ebc + ec28de3 + a2a8799 | 1.3.1 (a2a8799) | prova in aria |
| #15 nome pacchetto | il nome del pacchetto d'installazione non dice più «wsjtx» | 99ca1edf4 | 1.3.0-local (46f048a) e successive | — |
| Stato griglia | card Stato a griglia (Radio, TX, Potenza, Attività, …) | e0965bb | 1.3.2-local (e0965bb) | prova a vista |
| MA collaudo 4/12 | Multi Answer: CQ a coda vuota, niente QSO doppi, una riga TX per slot | 715145a | 1.3.2-collaudo (f4ad1f6) e successive | prova in aria |
| Filtri trad. | Stato «Ricevendo, filtri accesi/scavalcati» tradotto | f4ad1f6 | 1.3.2-collaudo (f4ad1f6) e successive | — |
| MAP/SMSG + Impostazioni | MAP: passate tardive, SMSG con rapporto pari, «?» accettati; Impostazioni OK senza perdere il periodo | a3799420d | 1.3.3-collaudo (9a747f68b) e 1.3.3-local | prova in aria |
| MAP slot | MAP: chi aspetta solo la chiusura non occupa uno slot | e5e9df9c2 | 1.3.3-collaudo (9a747f68b) e 1.3.3-local | prova in aria |
| Ripara Edge | voce «Ripara Edge / WebView2…» (Accessori ▸ EME) | 46f048a + 9a747f68b | 1.3.3-collaudo (9a747f68b) e 1.3.3-local | prova |
| KST Low Band | chat KST: stanza Low Band su 160/80 m, numerazione vera delle stanze | 950c5c404 | 1.3.3-local (950c5c404) | prova |
| Rig avvio | la lettura di frequenza all'avvio non fa più chiudere il CAT | 73fa2a53d | 1.3.4-local (6897c0f48) | prova |
| Decodium stack | tools/pe-stack-reserve.py applicato a mano all'exe installato (stack 64 MB) | 4e387d2b4 | nessun installatore (tool) | prova in aria |
| C16 etichetta | etichetta «Lavorato = gruppo di bande» accorciata | 24f365947 | 1.3.4-local (6897c0f48) | prova a vista |
| MA rFirst + CQ | R+rapporto a chi risponde al CQ col rapporto; in seriale a coda vuota si torna in CQ | 51652b43c | 1.3.4-local (6897c0f48) | prova in aria |
| MA rispondi subito | «Rispondi subito» dal tasto destro non cancella più la stazione | 70857978c | 1.3.4-local (6897c0f48) | prova in aria |
| C13 Notifiche | 4 voci come JTDX (Show DX tolta) | ea5d42fa8 | 1.3.4-local (6897c0f48) | prova a vista |
| cty.dat | paesi DXCC VER20250613 (da JTDX) | de515ddae | 1.3.4-local (6897c0f48) | — |
| L2a lingue | 8 lingue nuove da JTDX + voci mancanti in 7; lupdate protetto su 22 lingue + qtbase zh_CN in CMake | 9047d929d, 5b49ed13b | 1.3.4-local (6897c0f48); 5b49ed13b no | prova a vista |
| Opzioni JTDX | distanza nel commento del QSO, doppio clic copia il nominativo, DX Call/Grid vuoti all'uscita (spente di default) | 6897c0f48 | 1.3.4-local (6897c0f48) | prova a vista |
| Filtri messaggi | come JTDX: nascondi messaggi liberi, di contest e di telemetria (FT8/FT4); il proprio nominativo resta visibile | 20dcb7e9e | 1.3.5-local (20dcb7e9e) | prova a vista |
| Layout B | bande e modi a destra in colonna, stessi pulsanti della barra in alto | bac45015f | 1.3.7-local (da0828854) | prova a vista |
| Filtri UDP | come JTDX: niente decodifiche incerte, solo CQ e messaggi per me verso gli altri programmi | e3fb9584b | 1.3.7-local (da0828854) | prova con JTAlert/GridTracker |
| MA 4/12 pomeriggio | niente doppi log (G3TKT), timeout Wait ignorati, clic che azzera il watchdog e riabilita la TX, Abilita TX serve subito la coda, slot chiuso/coda tolta -> CQ, prove 1-20 (minimo 4 una volta), fase tardiva fa avanzare gli slot, la MA si ferma solo per Halt/watchdog/errori | b2d3f5e35, 8792e2cdf, 95be3e1ac, 409ad575a, da0828854 | 1.3.7-local (da0828854) | collaudo in aria |
| Grafica 4/12 | legenda segni rosso/blu; scheda Registro e LoTW a tutta altezza | f26e162d3, 2902ffd70 | 1.3.7-local (da0828854) | prova a vista |
| MA doppio log | Multi Answer: niente doppio log dello stesso nominativo per 10 minuti | 95ae81cc6 | 1.3.8-local (356e3c55c) | collaudo in aria |
| Finestra TX | SMSG scomposto su due righe come le decodifiche composte | 3eff01d3d | 1.3.8-local (356e3c55c) | prova a vista |
| Fase tardiva | le righe per me si vedono (filtri ereditati, finestra a destra) | 23244e2b1 | 1.3.8-local (356e3c55c) | collaudo in aria |
| TX FT8/FT4 | niente partenza della TX oltre 1/6 del periodo (2,5 s / 1,25 s) | be4e55cc7 | 1.3.8-local (356e3c55c) | collaudo TX |
| Testo bianco | righe delle decodifiche mai bianche su fondo bianco (primo avvio) | 27975174b | 1.3.8-local (356e3c55c) | prova a vista |
| Banda VHF | banda rifiutata dal CAT: avviso subito e frequenza cambiabile | db23edea3 | 1.3.8-local (356e3c55c) | prova con radio HF senza VHF |
| Cerca CAT | ricerca automatica delle impostazioni CAT (porta, velocità, handshake, RTS), anche dal popup di errore radio; non trasmette mai (caso IQ6TC FTDX-10) | 356e3c55c | 1.3.8-local (356e3c55c) | prova con radio vera (IQ6TC) |
| Decodium crash | nessuna finestra «Errore di applicazione» quando il jt9 di Decodium va in crash all'uscita | 55dca6b4a | 1.3.9-local (71a1a6ac2) | prova a vista |
| Colonna unica | layout B: pillole Modo e Banda una per riga | 2ac40943b | 1.3.9-local (71a1a6ac2) | prova a vista |
| Verboso T1/C16 | righe T1 (MSHV, LOG, CALL3, picchi RAM) e C16 GRUPPO BANDE nel verboso | e85993a72 + 56e987274 | 1.3.9-local (71a1a6ac2) | leggere il verboso |
| Risorse % | RAM e CPU in % del PC (finestra e RISORSE), allarme al 30% sulla media di 60 s, decoder contati con Job Object | 4db55fdd4 + 0e71eab36 + 71a1a6ac2 | 1.3.9-local (71a1a6ac2) | prova a vista + verboso |
| JTDX-2 ricercati | locatori nell'elenco Ricercati, voci tolte al log del QSO | 10db8a8c9 + 879bce24c | 1.3.9-local (71a1a6ac2) | prova in aria o simulata |
| JTDX-2 bande | bande programmate FT8 per ora UTC, mai in TX/QSO | dc666f077 + 60aa594c5 | 1.3.9-local (71a1a6ac2) | prova con radio o CAT finto |
| JTDX-2 DXSummit | spot su DXSummit dal menu delle decodifiche, spento di serie; modulo web NON verificato | 6c29a068c + 9391ffd42 | 1.3.9-local (71a1a6ac2) | verificare il modulo di dxsummit.fi |
| Modi e bande | scelta di quali pillole di Modo e Banda mostrare (Vista > Pulsanti dei modi e delle bande), colonna con pillole larghe uguali | 2936b3347 | 1.3.10-local (2936b3347) | prova a vista |
| #14 Impostazioni | finestra Impostazioni sempre dentro lo schermo, pagine scorrevoli | b0d41ddd6 | 1.3.11-local (0bcf36cc2) | prova a vista a 1366x768 / 150% |
| T2 segnalazione | ascolto a banda larga: scheda DX sentiti, spot al cluster/DXSummit con conferma, PSK Reporter facoltativo (spento) | b026758d9 + 298f8b1e7 | 1.3.11-local (0bcf36cc2) | prova con SDR |
| Import impostazioni | primo avvio e menu File: importa da WSJT-X / JTDX / MSHV (solo lettura e copia, anteprima, valgono con OK) | 6c0c3a32d + 7183113d8 | 1.3.11-local (0bcf36cc2) | prova con i propri ini |
| Impostazioni e decodifiche | aprire le Impostazioni non fa piu' perdere il periodo (porte lette una volta, misura cache, apertura rinviata a fine periodo), righe nel verboso | 943779402 + 0bcf36cc2 | 1.3.11-local (0bcf36cc2) | PROVATO 4/12: funziona |
| Layout banda | Attivita' di banda a tutta altezza, Frequenza RX e comandi a destra, Tx1-Tx6 in colonna; ripiego automatico sulle finestre strette | 044bc5aaf + 504e0236d | 1.3.12-local (504e0236d) | prova a vista a 1920 e 1366 + riga «Disposizione finestra» nel verboso |
| Layout 1.3.14 | scelta per larghezza E altezza, scheda del bozzetto (Tx1-Tx6 a destra di frequenza/orologio) con varianti basse, niente sovrapposizioni, ricontrollo al ridimensionamento | 8d2050e73 + fc4bfc8d3 | 1.3.14-local (fc4bfc8d3) | provata a video in modalita' prova a 1920x1040, massimizzata, 1366x728, 1177x1000, 1024x728; da provare sul PC vero |
| Tx1 dal clic destro | clic destro su una decodifica: «Chiama con il locatore (Tx1)» / «Chiama col rapporto (Tx2)» solo per quel QSO | ae35b7c07 + b35d2372e | 1.3.14-local (fc4bfc8d3) | prova in aria |
| Prove simulate | banco QtTest senza radio: C16, risorse, ricercati, bande programmate (104 controlli, tutti passati) | e1f5057e2 | non serve installatore | NBMODES-build/build-tests.sh |

---

## Elenco delle funzioni: codifica e inserimento nelle release (2/12 07:00)
> [storico, superato dalla vista «COMMIT PENDENTI» qui sopra — tenuto per memoria]
Codifica = quanta parte della funzione e' scritta e compilata (con prove in simulazione o nei test automatici).
Release = quanta parte e' gia' in una versione di collaudo pronta da scaricare (bozza su GitHub). Pronte: rc5d, rc5e, rc5f (bozze). Prossime: 1.0.1 (2/12 13:30: C14, N5, T1, M1, M2, M4 + correzioni), 1.0.2 (T2, S7, B1, B2), poi 1.0.3...

| Funzione | Codifica | Release | Dove |
|---|---|---|---|
| G1-G3, G6-G18 finestra principale, bozzetti Main/Main-comandi/Spettro/PingMS/WSPR/Locatori, temi, barre, orologio NTP, popup di chiusura | 100% | 100% | rc4a-rc4g |
| G19 orologio UTC grande, riquadro «TX 15/45», clic sulle cifre della frequenza come JTDX | 100% | 100% | rc5d |
| G20 pulsante Cancella nei due pannelli, fumetti di spiegazione | 100% | 100% | rc5d |
| G21 colori solo per le cose da lavorare (niente arlecchino) | 100% | 100% | rc5e |
| Bordi, testata con le decodifiche, A5, U1 stati come JTDX, nascondi gia' lavorati | 100% | 100% | rc4n |
| U3 barra di stato tolta, riquadro Stato compatto in cima, scheda «Code e liste» (coda Fox) | 100% | 100% | rc4q; Stato in cima e Code e liste dalla rc5d |
| Filtri in stile YA-NEC (pillole) | 100% | 100% | rc5d |
| WAV registrati di partenza (7 giorni) | 100% | 100% | rc5d |
| Modi tolti fuori dalle frequenze; 8 m e 4 m; pulsanti dei modi come MSHV | 100% | 100% | rc5d |
| C1-C12 colori delle decodifiche come JTDX | 100% | 100% | rc4a |
| A2-A4 doppio clic con LoTW, DXCC su ogni riga, registro dettagliato, JTDX in parallelo | 100% | 100% | rc4i-rc4j |
| A6 collaudo automatico completo (senza radio) | 100% | 100% | rc5d (con ALLCALL7 al decoder) |
| L5 filtro del log come JTDX (nominativo attuale, da data/ora) | 100% | 100% | rc5d |
| W2 auto-sequenza che segue chi risponde dopo un cambio di chiamata | 100% | 100% | rc5f (bozza pronta); 1.0.1 per il collaudo del 2/12 in 144 con il K3 |
| U2 aggiornamenti silenziosi con riavvio automatico | 100% | 100% | rc5d (va installata a mano una volta) |
| R1-R5, R7 TCI, split, ALC/ROS, offset transverter, server rigctld e TCI | 100% | 100% | rc2-rc4a |
| R10 Hamlib 5 facoltativo | 100% | 100% | rc4k-h5 (prova) |
| M3 FT8 Activity del mercoledi' | 100% | 100% | rc4a |
| E1-E5 errori, log, primo avvio, importazione | 100% | 100% | rc3-rc4a |
| X1, X3, X7 bozze, collaudi automatici, CI per Windows 7 | 100% | 100% | rc3-rc4j; rc5c fermata al pacchetto .nbmpkg, corretta nella rc5d |
| L1 italiano e inglese | 100% | 100% | rc4a |
| L3 Fox e Hound mai tradotti | 100% | 100% | rc4f |
| D1-D6 Q65, drift, Pile-up, modi MS di MSHV, NB2, AP storico, decoder SD, superldpc | 100% | 100% | rc4a-rc4k |
| D7 controllo contro i falsi a9 (zip delle decodifiche dubbie) | 100% | 100% | rc5d; da confermare in aria |
| P1, P2 sonda GPU, ALL.TXT mensile, WAV | 100% | 100% | rc4a |
| N1 reti dei ping MSK144 | 100% | 100% | rc4l-rc4m |
| N2 decodifiche dubbie FT8/FT4 (solo nel registro) | 100% | 100% | rc4l-rc4p |
| S1, S2, S5 SDRplay, TCI I/Q, ExtIO | 100% | 100% | rc4b (ExtIO da provare con la DLL Icom) |
| C14 colore che resta: locatore dalla memoria (in aria, poi CALL3.TXT) | 100% | 100% | rc5f |
| L6 utenti LoTW per data dell'ultimo caricamento | 100% | 100% | rc5f |
| R11 IC-7300: un errore isolato del CI-V chiudeva il controllo della radio (13:19:48 UTC) | 100% | 100% | 1.0.1: Hamlib riprova 3 volte invece di 1; consiglio: CI-V Transceive OFF e nessun altro programma sullo stesso CI-V |
| X9 cluster S50CLX: accessi troppo rapidi e blocco del server | 100% | 100% | 1.0.1: attese crescenti, rispetto del «banned for N s», avviso se un altro programma usa lo stesso nominativo |
| G22 decodifiche nere, stile scuro = tema Notte, orologio tolto dalla legenda, scheda Registro e LoTW riordinata e tradotta | 100% | 100% | 1.0.1 |
| U5 Segnala problema (zip con registro, ALL.TXT e schermate) | 100% | 100% | 1.0.1 |
| U6 ogni opzione cambiata nel registro dettagliato (OPZIONE prima -> dopo) | 100% | 100% | 1.0.2 |
| D8 FT8 multithread: recuperare le righe che la passata singola trova e il multithread perde (confronto dei 5 decoder del 1/12: 181 righe in 350 periodi) | 100% | 100% | 1.0.2 |
| U4 spia del livello audio nel riquadro Stato (1.0.3) | 100% | 90% | da vedere in aria |
| G4 popup del bozzetto Popup (13 voci) | 100% | 85% | 1-2, 4-8, 10-13 dalla rc4a; 3 LIVETROPOVHF e 9 SDRangel dalla rc5d (SDRangel da provare con il programma vero) |
| W1 Caccia W&P+ | 100% | 98% | rc4o-rc5d; 1.0.1 dal registro del 1/12: chi chiama resta 4 periodi, QSO contato una volta, prove entro il watchdog; 2% = prova in aria |
| C13 scheda Notifiche come JTDX. 4/12: aggiunte «Other standard message» (colore + evidenzia), RR73/73 (stessa spunta di Colori), testo/sfondo invertiti, Markers (rosso/blu/nascondi carattere AP/altri standard); Show DX tolta, non identificata | 98% | 90% | rc5d; 1.0.1: scheda «Alerts» rinominata «Avvisi sonori» (c'erano due «Notifiche»); «non mostrarli» e «Nascondi gia' lavorati» sono la stessa opzione (verificato) |
| M1, M2, M4 Multi Answer di MSHV | 90% | 90% | rc5f coda e uno slot; 1.0.1 slot simultanei FT8 come il Fox, SMSG, sblocco; 10% = prova in aria |
| T1 meno RAM/CPU (GUI -40 MB) | 80% | 80% | rc4k; 1.0.1: onda di trasmissione da 348 a 58 MB (FST4 lunghi tolti), registro dettagliato 12 volte piu' piccolo; secondo giro 3ff27d4 compilato nella 1.3.1; misura sul PC vecchio |
| T2 ascolto HF a banda larga | 90% | 100% | rc4b + rc4m + b026758d9/298f8b1e7: scheda DX sentiti, spot con conferma, PSK Reporter facoltativo |
| C15 locatori cambiati (dal registro 1/12: UX7QV, 9A4ZM, PD1UM aggiornati in aria) | 100% | 100% | 1.0.3: un neurone (regressione logistica, pesi a mano) al posto della soglia fissa, segnaposto di CALL3 riconosciuti (es. PM86TF su 447 JA), CALL3-imparati.txt tenuto sopra le fonti quando CALL3.TXT si riscrive. 5/12: pesi provati sui registri veri del 2-5/12 (282 casi, 217 cambi, 87 confermati dalle decodifiche dopo, nessuno smentito con certezza; solo 28 nominativi su 11.949 hanno trasmesso piu' di un locatore in una settimana): troppo pochi errori per un adattamento fuori linea, quindi il neurone si addestra da solo sugli esiti veri (C15-rete-locatori.txt accanto a CALL3.TXT; pesi imparati in uso dopo 40 esiti, limiti stretti, possono solo rendere la rete piu' severa: un cambio deve passare anche coi pesi a mano, mai meno di 3 periodi in 2 minuti diversi, 2 con un segnaposto) |
| D9 FT8/FT4 in tre tempi: fase tardiva sul periodo completo (idea JTDX_CONTEST), PRIORITA' 1/12 20:20 | 95% | 90% | 1.0.1 beta8 a una passata (+3,9%); 1.0.3 MSHV (+2,1%); 1.0.4: anche FT4 (7,5 s) con la stessa catena e terza fonte Decodium (D10); 5% = prova in aria |
| S7 SDRangel (API REST + I/Q UDP) | 80% | 80% | rc5d; da provare con SDRangel vero |
| S8 IC-7610 diretto (D3XX) e censimento | 70% | 70% | rc4c |
| X8 collaboratori l-papadopol e IZ0JNY | chiusa | chiusa | CHIUSA 7/12 da IC8TEM: «non risponderanno» (era IN CODA dal 3/12 in attesa di conferma su GitHub) |
| B1 bande nuove (dial singolo) | 95% | 95% | 60/40/70 MHz in elenco; 4m FT4 70194 aggiunto 3/12 (compilato dalla 1.2.2, 6b795ed4b) |
| B2 coppie RX/TX crossband | 90% | 0% | FATTO 5/12: Strumenti › Crossband RX/TX (QO-100 FT8/FT4, RS-44 invertente, 160m Asia, personale), TX = f(RX) sul percorso split; manca la prova in aria |
| N5 decodifiche false nei modi MS | 15% | 0% | servono registrazioni vere dei modi MS con false decodifiche; in 1.0.1 se arrivano i WAV |
| G5 Impostazioni nello stile dei bozzetti | 0% | 0% | il bozzetto non esiste: va disegnato |
| R6 elenco radio WSJT-X+JTDX+MSHV, driver nativi | 80% | 0% | voce 41 (11/12): elenco con motore, alias JTDX/MSHV, CAT nativo Icom CI-V, Kenwood/Elecraft, Yaesu NEWCAT; provati solo su radio finte |
| R8 QMAP/MAP65 con I/Q TCI | 0% | 0% | nel piano |
| R9 IC-7610 Main+Sub insieme | 0% | 0% | nel piano |
| L2 le 37 lingue di YA-NEC | 0% | 0% | da fare |
| L4 riscrittura completa del manuale in tutte le lingue | 0% | 0% | da fare |
| N6 canali dell'ascolto a banda larga | 90% | 90% | 1.0.4: un neurone sullo spettro di ogni canale (occupazione, picco, persistenza), impara da solo dalle decodifiche; decodifica prima i canali con segnale e salta quelli vuoti quando il PC non sta al passo (1 su 5 lo prova lo stesso); sui WAV: segnale 0,99, rumore 0,01, scariche 0,25; 10% = prova con l'SDR |
| T3 segnalazione DX multimodo HF | 0% | 0% | — |
| T4 idee VKVSkimmer | chiusa | chiusa | chiusa 5/12: nessuna innovazione da VKVSkimmer per NBMODES (decisione IC8TEM), niente codice |
| S3, S4, S6 SoapySDR, librerie dirette, OpenHPSDR; rtl_tcp/SpyServer/KiwiSDR | 15% | 15% | 5/12: rtl_tcp fatto (Audio/NbmRtlTcp.*, test_nbm_rtltcp con un finto server rtl_tcp); il resto dopo il 4/12 |
| U7 avviso «mi chiama» nel riquadro TX (bozzetto MiChiama, da approvare) | 0% | 0% | |
| D10 Decodium (Qt6) nella fase tardiva | 90% | 90% | 1.0.7: jt9 di Decodium 94c6f44 compilato a parte con Qt6 dalla CI (cartella decodium, Hamlib 4.6.5 compilato apposta), terza fonte della fase tardiva FT8/FT4, regolatore proprio; Windows 7: non parte (Qt6), la fase tardiva va avanti con beta8 e MSHV; 10% = prova in aria |
| C16 Gia' lavorati per gruppi di bande (HF 1,8-28 MHz / VHF-up da 50 MHz), richiesta 2/12 08:39 | 100% | 100% | 1.1.0: casella nel riquadro Filtri «Lavorato = tutto il gruppo di bande»: un nominativo lavorato su una banda del gruppo vale come lavorato su tutte (Nascondi/Ignora gia' lavorati, colori nuovo nominativo); da 50 MHz in su non si sovrappone a DXCC e quadrati (2/12 09:56: DXCC o quadrato nuovo sulla banda = resta da lavorare); 8 m resta banda per banda; 5/12 provato col log vero (test_nbm_worked_group_reallog, log da NBM_C16_REAL_ADIF, mai nel repository): 55.623 QSO / 26.927 nominativi, 1.831.036 casi (tutto l'HF, 8 m, 6/4/2 m, 70/23 cm, 630 m; con e senza locatore; opzione spenta e accesa) tutti uguali all'oracolo; 447.330 diventano «lavorato» per gruppo, 256 restano nuovi per la guardia VHF-up; minuscole, banda vuota, /P /M /QRP EA8/ (221.272 casi) e righe verbose (307) tutti corretti. Nel verboso vero l'opzione risulta sempre spenta (7 avvii): nessuna decisione in aria da controllare |
| D11 Candidate list thinning (JTDX) per PC lenti, richiesta 2/12 08:39 | 98% | 98% | 1.1.0: primi tre gradini del regolatore (60/40/25% dei candidati) prima di togliere sensibilita' e cicli; menu Decodifica › Riduzione dei candidati FT8: Automatica, Spenta o fissa; misura 40 WAV: 40% -13% tempo -0,2% righe, 25% -26% tempo -0,9% righe; 5/12: provato in simulazione (1 core, tabella «D11 – prova su PC lento simulato»), corretti due difetti trovati dalla prova (reazione lenta all'avvio, gradini a vuoto con riduzione fissata); 2% = prova su un PC lento vero |
| R12 rotore: clic su un nominativo = antenna verso il suo azimut (rotctld di Hamlib); avviso quando il DX e' fuori dal lobo (2/12 07:04) | 90% | 90% | richiesta originale; doppione della riga «R12 rotore (rotctld)» 1.1.1 |
| N7 chi mi sente (PSK Reporter) | 90% | 90% | 1.1.1: finestra Vista, paese/stazioni/distanza/SNR/azimut ultima mezz'ora, interroga PSK Reporter ogni 5 min; 10% = prova in aria |
| N8 avviso tropo/Es dalle decodifiche | 90% | 90% | 1.1.1: soglie 2 m >800 km, 6 m >1500 km; avviso con direzione e stazioni, solo decodifiche ricevute, niente rete; 10% = prova in aria |
| R12 rotore (rotctld) | 90% | 90% | 1.1.1: doppio clic su una decodifica gira l'antenna sul suo azimut; avviso «fuori dal lobo»; server e lobo in Aiuto; 10% = prova col rotore |
| L7 invio log a QRZ Logbook e Club Log | 90% | 90% | 1.1.1: a fine QSO, credenziali nel portachiavi, coda se un invio fallisce; menu Aiuto; 10% = prova con le credenziali |
| U8 profili di stazione con un clic | 100% | 100% | 1.2.0 (272df8462, in tutti gli installatori): menu «Profili» sulla barra con l'elenco delle Configurazioni di WSJT-X; l'attiva e' spuntata, le altre si cambiano con un clic che chiama MultiSettings::select_configuration (lo stesso switch sicuro del menu Configurazioni: radio, audio e tutto il profilo; nessuna impostazione toccata a mano); provato all'avvio senza crash |
| N7 «chi mi sente» da PSK Reporter: paese, distanza, SNR medio per banda e direzione d'antenna, ultima mezz'ora (2/12 07:04) | 90% | 90% | richiesta originale; doppione della riga «N7 chi mi sente» 1.1.1 |
| L7 caricamento automatico del log su QRZ Logbook e Club Log (oltre a LoTW) a fine QSO, credenziali nel portachiavi (2/12 07:04) | 90% | 90% | richiesta originale; doppione della riga «L7 invio log» 1.1.1 |
| N8 avviso di apertura tropo/Es: grafico delle distanze dell'ultima ora per banda, avviso con direzione (2 m oltre 800-1000 km, 6 m oltre 1500 km); meno di 3 MB, niente rete (2/12 07:05) | 90% | 90% | richiesta originale; doppione della riga «N8 avviso tropo/Es» 1.1.1 |
| **Media delle 67 righe** | **70%** | **69%** | 1.0.3 consegnata il 2/12 alle 01:06 |

### D11 – prova su PC lento simulato (5/12) — provato in simulazione (1 core)
Decoder FT8 multithread della 1.3.13/1.3.14 (stesso codice di decodifica), 2 thread come sceglie NBMODES con 4 GB di RAM,
30 WAV FT8 affollati del 1/12 (circa 53 righe a periodo), processo legato a **un solo core logico** dell'i7-7700 con priorita'
sotto il normale (≈ un dual core vecchio con l'altro core occupato da audio, cascata e Windows). Misura intercalata: per ogni
WAV tutte le configurazioni una dopo l'altra, ripetuta se nel frattempo partiva un compilatore. Tempo disponibile FT8 = 4 s.

| Gradino | Candidati / cicli / sensibilita' | Tempo medio | % dei 4 s | Periodi oltre 4 s | Righe (perse rispetto al 100%) | Stesso gradino SENZA riduzione dei candidati |
|---|---|---|---|---|---|---|
| 0 | 100% / 3 / 3 (impostazioni utente) | 5,36 s | 134% | 28 su 30 | 1588 (riferimento) | — |
| 1 | 60% / 3 / 3 | 5,00 s | 125% | 28 su 30 | 1589 (nessuna) | — |
| 2 | 40% / 3 / 3 | 4,73 s | 118% | 25 su 30 | 1589 (nessuna) | — |
| 3 | 25% / 3 / 3 | 4,20 s | 105% | 18 su 30 | 1592 (nessuna) | — |
| 4 | 25% / 3 / 2 | 2,71 s | 68% | 0 | 1575 (-0,8%) | 3,33 s (83%), 1573 righe (-0,9%) |
| 5 | 25% / 2 / 2 | 1,81 s | 45% | 0 | 1546 (-2,6%) | 2,26 s, 1555 righe (-2,1%) |
| 6 | 25% / 1 / 2 | 0,94 s | 23% | 0 | 1445 (-9,0%) | 1,21 s, 1478 righe (-6,9%) |
| 7 | 25% / 1 / 1 | 0,72 s | 18% | 0 | 1412 (-11,1%) | 0,97 s, 1451 righe (-8,6%) |

- I tre gradini dei candidati non perdono righe (anzi +0,3%) e tolgono fino al 22% del tempo; al gradino 4 la riduzione
  fa risparmiare un altro 19% a parita' di righe. Su un core fisico intero (2 core logici) il 25% basta da solo:
  4,15 s → 3,31 s (83%, 1 periodo su 30 oltre), 1576 righe contro 1579 (-0,2%).
- Regolatore vero (NbmDecodeLoad.hpp) rigiocato sui tempi misurati: 90 periodi a 1 core, poi il carico cala (4 core, 240 periodi).
  Automatica: si ferma al gradino 4 (68% del tempo) con il 99,2% delle righe, niente oscillazioni; quando il carico cala torna
  al gradino 3 (25% dei candidati, cicli e sensibilita' dell'utente) con il 99,7% delle righe. Non scende sotto il 3 finche'
  la decodifica resta sopra 1,8 s (45%): e' la soglia voluta contro le oscillazioni, e al gradino 3 non si perde nulla.
- Difetti trovati e corretti (IC8TEM-Claude 5/12, D11): **reazione lenta all'avvio** — i gradini 60% e 40% tolgono solo il
  7-12% l'uno, salirli uno per periodo dava 4 periodi in ritardo; ora se due decodifiche di fila superano il tempo di oltre il 25%
  si salta al 25%: 3 periodi. Una sola decodifica lenta (antivirus, primo avvio) alza di un gradino solo, come prima: col salto
  immediato un PC che di solito sta nel tempo sarebbe rimasto al 25% per tutta la sessione (trovato dalla revisione). **Riduzione fissata o Spenta** — il regolatore saliva lo stesso i tre gradini dei candidati, che non
  toglievano nulla: 5 periodi in ritardo; ora li salta (2 periodi) e il cambio di voce riparte dal livello 0.
- Lo scenario "1 core + un programma che tiene occupato lo stesso core" ha dato tempi irregolari (carico di fondo del PC) e non e'
  in tabella. Resta la prova su un PC lento vero (Windows 7, 4 GB): guardare nel registro le righe «NBM decode load level».

### T3 – misura RAM/CPU dei tre modi a banda larga (5/12) — misurato in simulazione (2 core logici)
Programma della 1.3.18-local con la correzione 19090bba2 (copia a parte, `--test-mode`, configurazione di prova), ascolto
a banda larga dall'SDR finto «file»: I/Q a 192 kS/s ripetuto ogni 15 s, centro 14,100 MHz, canali ogni 2,8 kHz da 14,040 MHz,
in ogni canale 8 segnali FT8, FT4 o FT2 generati (SNR da -20 a -4 dB). Processo legato a **2 core logici dell'i7-7700, cioe'
un solo core fisico con Hyper-Threading**; 300 s per prova, ogni 2 s RAM (working set e impegnata) e CPU di nbmodes.exe e
nbmodes-decoder.exe, piu' le righe RISORSE del log verboso. La CPU e' contata solo sui tratti senza compilazioni delle altre
sessioni (le prove con meno di 150 s puliti sono state rifatte). Canale-periodi decodificati = righe «N6 canale» del log;
offerti = canali × durata / periodo (15 s, 7,5 s, 3,75 s).

| Modo | Canali | RAM nbmodes media / picco | Impegnata picco | CPU media (% dei 2 core logici) | Picco su 10 s | Canale-periodi decodificati / offerti | Saltati |
|---|---|---|---|---|---|---|---|
| — (programma senza ascolto) | 0 | 109 / 110 MB | 620 MB | 1,0% | 2% | — | — |
| FT8 | 5 | 163 / 174 MB | 719 MB | 8,5% | 13% | 85 / 86 | 0 |
| FT8 | 10 | 165 / 177 MB | 723 MB | 17,4% | 25% | 174 / 178 | 0 |
| FT8 | 20 | 177 / 186 MB | 732 MB | 39,0% | 53% | 353 / 350 | 0 |
| FT4 | 5 | 149 / 151 MB | 688 MB | 6,2% | 10% | 180 / 185 | 0 |
| FT4 | 10 | 151 / 153 MB | 691 MB | 16,8% | 24% | 375 / 375 | 0 |
| FT4 | 20 | 158 / 164 MB | 702 MB | 38,4% | 52% | 730 / 735 | 0 |
| FT2 | 5 | 147 / 148 MB | 687 MB | 17,8% | 22% | 384 / 385 | 0 |
| FT2 | 10 | 151 / 152 MB | 691 MB | 43,9% | 50% | 763 / 772 | 0 |
| FT2 | 20 | 158 / 159 MB | 698 MB | 50,3% | 55% | 952 / 1538 | circa 590 (38%) |

(nbmodes-decoder.exe resta a 18 MB e 0% in tutte le prove: i modi a banda larga li decodifica MSHV dentro nbmodes.exe.
Le piccole differenze decodificati/offerti sono i bordi della prova, non periodi persi.)

- **La RAM non e' un limite**: +40-70 MB rispetto al programma fermo e quasi indipendente dai canali (meno di 1 MB per canale);
  circa 23 MB sono il file I/Q tenuto in memoria dall'SDR finto, che con un SDR vero non c'e'. Su 4 GB nessun problema.
- **La CPU cresce con i canali**: circa 2% dei 2 core logici per canale FT8 o FT4, circa 4,4% per canale FT2 (periodi quattro
  volte piu' frequenti di FT8).
- **Il tetto e' un solo thread**: MSHV decodifica la coda un periodo alla volta, quindi oltre il 50% dei 2 core logici (un thread
  pieno) non si va. FT2 a 20 canali ci sbatte: decodificato il 62% dei canale-periodi, gli altri li salta la rete N6 (quelli con
  meno probabilita' di segnale). FT2 a 10 canali e' al limite (44%, picchi al 50%).
- **Raccomandazione per un PC vecchio (2 core, 4 GB, Windows 7)**: un core di un Core 2 / Pentium dual core vale circa meta' di un
  thread dell'i7-7700 (stima, non misura), e l'altro core serve alla decodifica principale, alla cascata e a Windows. Quindi al
  massimo **8 canali FT8, 8 canali FT4, 4 canali FT2**; con modi misti contare 1 per canale FT8 o FT4 e 2 per canale FT2, fino a 8.
  Su un PC recente (classe i5/i7 dal 2017): fino a 20 canali FT8 o FT4, 8 canali FT2.
- **Difetto trovato e corretto (19090bba2)**: con il binario 1.3.18 l'ascolto a banda larga si fermava per sempre (5 canali FT8
  dopo 148 s, 10 canali dopo 37 s): MSHV segnala la fine della decodifica prima di liberare il suo thread, il periodo dopo chiesto
  subito veniva ignorato in silenzio e la coda restava ferma, con la scritta «N periodi saltati: troppi canali per questo PC» e la
  CPU a zero. Ora MshvEngine aspetta il thread (al massimo 2 s); nelle prove e' servito 2-40 volte per prova, senza perdite.
  Riguarda anche la fase tardiva (stesso motore). Revisione indipendente fatta.
- Sistemati con il multimodo (8c5ed22f1): il modo scelto riparte all'avvio; la riga di stato tiene «N periodi saltati».
  Il caso «Applica ha preso 4 frequenze su 5» (1 prova su 11, poi 3 su ~14 col clic simulato) non si e' piu' visto in 7 prove
  con la lettura del campo prima e dopo: resta da guardare, probabilmente il clic simulato.
- **Ascolto multimodo FATTO (8c5ed22f1, 2e34cf32e)**: nella finestra i modi «FT8+FT4» e «FT8+FT4+FT2», e un modo per frequenza
  scritto nel campo Frequenze («14.074, 14.080 FT4, 14.090 FT8+FT4»). Ogni canale ha una corsia per modo con il suo periodo
  (15 s, 7,5 s, 3,75 s); la coda unica di MSHV cambia modo a thread fermo; i periodi in coda da piu' di due periodi si saltano
  (contati nei saltati). Prove pure in tests/unit/common/test_nbm_wide_modes.cpp (6/6).
  Misura col file misto (canali a giro solo FT8, solo FT4, FT8+FT4, 8 segnali ciascuno), stesso banco della tabella sopra:

| Modo | Canali | RAM media / picco | Impegnata picco | CPU media (% dei 2 core logici) | Saltati |
|---|---|---|---|---|---|
| FT8+FT4 | 10 | 170 / 181 MB | 729 MB | 19,3% | 0 |
| FT8+FT4 | 20 | 186 / 200 MB | 750 MB | 43,6% | 27 periodi su circa 1200 (2%) |

  FT8+FT4 su N canali costa circa quanto N canali FT8 piu' N canali FT4 (2% + 2% per canale): sul PC vecchio al massimo
  **4 canali FT8+FT4** (conta 2 per canale, come sopra).
- **Secondo difetto trovato e corretto (2e34cf32e)**: le righe FT8/FT4/FT2 di MSHV fanno un passaggio di coda in piu' del segnale
  di fine, cosi' le ultime righe di un periodo finivano sul periodo dopo (altra frequenza o altro modo). Ora la fine si segnala
  dopo le righe e conta solo per la decodifica partita davvero. Verifica a 20 canali FT8+FT4 letta dalla tabella (500 righe,
  messaggio e DF confrontati con i segnali del file): 489 al canale giusto, 9 del canale vicino (DF oltre 3000 Hz, frequenza RF
  giusta), 2 decodifiche a priori sbagliate dello stesso segnale; **nessuna sul periodo o sul modo sbagliato**; ogni riga FT8 cade
  sui 15 s, ogni FT4 sui 7,5 s. Revisione indipendente fatta.
- Da valutare: con «Riempi» a passi di 2,8 kHz un segnale a 400 Hz di un canale si vede anche nel canale sotto a 3200 Hz (riga doppia,
  stessa frequenza RF). Le RISORSE e il carico vero restano da provare su un PC vecchio e con un SDR vero.

## Tabella commit 3/12 (richiesta IC8TEM: codice, descrizione, % build attuale, % totale, collaudo RX/TX)
«Build attuale» = **1.3.12-local** (504e0236d; 1.3.3-collaudo da 9a747f68b): contiene tutti i commit di codice del ramo; 4e387d2b4 è uno strumento applicato a mano. Al 3/12 era la **1.2.3 collaudo** (commit a1c51f3, run 47105856069) — conteneva TUTTI i commit del 3/12 + la correzione del fallimento della 1.2.2 (test_displaytext). Non ancora dentro: Layout (card comprimibili/pillole, in corso), R6, L2a, barra. RX = serve collaudo in ricezione; TX = serve collaudo in trasmissione. [aggiornata 3/12 14:30; 4/12: #17, #18, DGRD, Layout, AGC −60 e barra segnati come fatti, vedi colonne]

| Codice | Descrizione | % build attuale | % totale | Coll. RX | Coll. TX |
|---|---|---|---|---|---|
| #13 | Chat EME emechat.com (Edge esterno, per banda) + finestra Luna | 100% | 90% | sì | no |
| DGRD | tr (temp. rumore) regolabile per banda nel motore nativo (default 80 K come WSJT-X/MSHV); Dgrd tolta dalla finestra chat — FATTO (a1c51f3, 1.2.3) | 100% | 100% | no | no |
| #8 | Chat KST ON4KST (3 pannelli, distanza/azimuth, pallino aereo, ✓ PSK) | 100% | 90% | sì¹ | no |
| #9 | Validazione PSKReporter su richiesta delle righe tardive/deboli | 100% | 90% | sì | no |
| B1 | 4m FT4 70194 (60m 5357 e 8m 40680 già presenti) | 100% | 95% | sì² | sì² |
| W1 | Caccia W&P+ (fix auto-sequenza che si sballava) | 100% | 98% | sì | sì |
| HOT A/B | angoli hot spot meteor scatter davanti ai commit | 100% | 95% | sì | no |
| D9-FT4 | fase tardiva anche FT4 (7,5 s) | 100% | 95% | sì | no |
| LOC10 | validatore locatore a 10 caratteri | 100% | 100% | no | no |
| #14 | audit formattazione finestra Impostazioni | 90% | 90% | no | no |
| #17 | import log CQRLOG + altri logbook (ADIF; eventualmente Chrome) — FATTO (a1c51f3, 1.2.3) | 100% | 100% | no | no |
| #18 | wizard di re-inizializzazione a step — FATTO (a1c51f3 + 8e5513640, 1.3.0) | 100% | 100% | no | no |
| G5 | finestra Impostazioni nello stile del bozzetto | 0% | 0% | no | no |
| R6 | elenco radio (WSJT-X + JTDX + MSHV, driver nativi) | 0% | 0% | no | no |
| R8 | QMAP/MAP65 | 0% | 0% | sì³ | no |
| R9 | IC-7610 Main+Sub insieme | 0% | 0% | sì³ | no |
| L2a | lingue dai sorgenti WSJT-X + JTDX + MSHV (attuale): JTDX importato il 4/12 (9047d929d), compilato nella 1.3.4-local; lupdate protetto 5b49ed13b; MSHV senza voci compatibili | 70% | 90% | no | no |
| L2b | ulteriori lingue (set YA-NEC/YAEC, fino a 37) | 0% | 0% | no | no |
| L4 | manuale riscritto in tutte le lingue | 0% | 0% | no | no |
| JTDX-2 | altre funzioni da JTDX 2.2.160-rc9 (4/12): filtri sui messaggi (nascondi messaggi liberi, solo CQ, nascondi contest e telemetria, nascondi il proprio continente); liste di paesi, prefissi e locatori cercati che si svuotano al log; filtri sui messaggi UDP verso gli altri programmi; bande programmate per FT8; spot su DXSummit — filtri sui messaggi FATTI (20dcb7e9e, 1.3.5-local), il resto da codificare | 20% | 20% | no⁵ | no |

| T3 | misura RAM/CPU dei tre modi a banda larga (5/12, vedi «T3 – misura»; trovato e corretto il blocco dell'ascolto a banda larga, 19090bba2); ascolto multimodo FT8+FT4(+FT2) fatto (8c5ed22f1) con la correzione delle righe sul periodo dopo (2e34cf32e); tutti da mettere in build | 100% | 80% | no | no |
| T4 | idee VKVSkimmer: chiusa 5/12: nessuna innovazione da VKVSkimmer per NBMODES (decisione IC8TEM), niente codice | — | — | no | no |
| S3/S4/S6 | sorgenti SDR aggiuntive (rtl_tcp fatto il 5/12) | 15% | 15% | sì³ | no |
| U7 | «Mi chiama» (già fatto in area U1-U7? da riverificare) | 0% | 0% | no | no |
| Layout | layout della finestra principale (bozzetto 3/12): striscia pillole + card comprimibili — FATTO (1.3.0; due layout alternativi nella 1.3.1) | 100% | 100% | no | no |
| AGC−60 | ripiego AGC −60 dB quando non si cambia via CAT — FATTO (a1c51f3; slider per banda nella 1.3.0) | 100% | 100% | no⁴ | no |
| barra | correzione formattazione barra di livello audio («Barre volumi»: valore dB editabile + larghezza minima, nella 1.3.0-local, 46f048a, e successive) | 90% | 90% | no | no |

¹ #8: la chat è di rete e funziona senza TX/RX radio; «sì» solo per gli indicatori aereo/PSK, da vedere in aria.
² B1: la voce di frequenza in sé non chiede collaudo; «sì» solo per usarla davvero in aria sulla banda.
³ R8/R9/S3-S6: niente TX, ma la verifica finale vuole la radio/SDR in ricezione.
⁴ AGC−60: nessun TX; si prova solo che il comando CAT abbassi il guadagno in RX.
⁵ JTDX-2: non serve collaudo in aria, ma una prova a vista (righe nascoste, liste, UDP verso un altro programma, cambio banda all'ora, spot visibile su DXSummit).

**Definizione dei due commit lingue (richiesta IC8TEM 3/12):**
- **L2a (attuale)** — le lingue già presenti nei codici di compilazione di WSJT-X, JTDX e MSHV. **WSJT-X: 14 lingue già attive e compilate** in NBMODES (CMakeLists LANGUAGES: ca, da, de, en, en_GB, es, hu, it, ja, pl, ru, uk, zh, zh_TW — file in translations/wsjtx_*.ts, selezionabili via UiLanguage/L10nLoader). **Da aggiungere**: le lingue che JTDX e MSHV hanno in più (dai loro repo: JTDX tipicamente aggiunge fr, cs, nl, pt, bg e varianti; MSHV aggiunge il bulgaro bg e altre), recuperando i loro .ts e mettendoli in LANGUAGES. Nota: le stringhe NUOVE di NBMODES (funzioni MSHV/IC8TEM) restano in inglese finché non tradotte a parte. Nessun collaudo RX/TX. **4/12 (9047d929d):** i 21 cataloghi dentro l'eseguibile di JTDX 2.2.160-rc9 estratti e importati con tools/import-jtdx-translations.py (solo stesso contesto, controlli su tag/entità/segnaposto/scorciatoie): 8 lingue nuove (fr 447, pt 488, pt_BR 479, sv 427, tr 437, et 465, hr 453, lv 170 voci) e voci vuote riempite in ca, hu, pl, ru, uk, zh, zh_TW; L10nLoader carica davvero pt_BR quando è scelto. Restano: lingue di MSHV (bg…), lupdate su tutte le lingue, traduzioni di base di Qt (qtbase_*.qm). **4/12 (5b49ed13b):** (1) **MSHV**: la cartella mshv/ non ha cataloghi (solo tabelle in config_str_sk.h per scorciatoie e mesi, non usate); i 15 cataloghi Qt di MSHV-IC8TEM (C:/LUNACALC/MSHV_2767_IC8TEM_v2/MSHV_2767/src/HvTranslations: bg, ca, cs, da, es, fr, it, nb, pl, pt, pt_BR, ro, ru, zh, zh_HK) hanno contesti di MSHV (Main_Ms, HvTxW, SettingsMs…) e **zero voci con lo stesso contesto e testo** di NBMODES: con la regola di 9047d929d non si importa nulla; bg, cs, nb, ro non si aggiungono (sarebbero ~99% inglese ma comparirebbero nell'elenco lingue). (2) **lupdate**: tools/update-translations.py (sorgenti come CMake, euristiche spente, mai -no-obsolete, ripristino delle voci che lupdate non vede dietro T()/translate(), controlli con rimessa automatica dalla copia). Le nuove sono «unfinished» vuote. Italiano 3857 finite prima e dopo, .qm identico. **4/12 (revisione L2a):** la frase «tutte le 22 lingue hanno le 4092 stringhe» era esagerata: i testi passati a T() (NbmUpdater.cpp, 19) e a TR::tr (NbmSettingsImport.cpp, 64 assenti + 25) lupdate non li vedeva, c'erano solo in italiano (TR::tr finiva in un contesto vuoto inutile). Ora il codice usa QCoreApplication::translate ("MainWindow", ...) e nbm::SettingsImportDialog::tr scritti per intero, e anche widgets/mainwindow_qso.cpp (aggiunto con target_sources) e' tra i sorgenti di lupdate (script e CMakeLists.txt): le 83/84 stringhe sono entrate in tutte le altre 21 lingue. Lo script ripristina una voce «vanished» solo se il testo inglese e' ancora nei sorgenti: le voci morte (testo tolto o riformulato nel codice: it 152, de 50, JTDX 10-16) restano «vanished» come le segna lupdate e non contano piu' tra le finite. Italiano: 3705 finite vive (prima 3857 contavano le morte), nessuna voce nuova. Restano **33 voci italiane senza posizione** ancora invisibili a lupdate (stesso testo usato in un altro contesto, es. QObject::tr in NbmHunt.cpp, Configuration «Latitude:»): mancano nelle altre lingue finche' il codice non le traduce nel contesto giusto o con QT_TRANSLATE_NOOP. Per rifarlo: `C:/msys64/ucrt64/bin/python.exe tools/update-translations.py --backup <cartella> --qm <cartella>`. Da fare poi: le 33 voci italiane senza posizione (vedi revisione sotto). (3) **qtbase**: CMake e L10nLoader li prendono gia' da QT_TRANSLATIONS_DIR (ora anche zh → qtbase_zh_CN), ma in MSYS2 la cartella share/qt5/translations non c'e': IC8TEM deve installare `mingw-w64-ucrt-x86_64-qt5-translations` (5.15.19) e ricompilare; dopo, controllo a vista di OK/Annulla/Si'/No in it, de, zh, zh_TW, pt. Senza file qtbase: et, sv, pt europeo (Qt potrebbe caricare qt_pt_BR per «pt»: da verificare nel programma), en_GB usa qt_en.
- **L2b (ulteriori)** — il resto del set YA-NEC/YAEC (fino a 37 totali: fr, pt, pt-br, nl, sv, nb, is, et, lv, lt, cs, ro, el, tr, af, ar, he, ur, hi, bn, id, tl, th, ko, sk — con scrittura da destra a sinistra per arabo/ebraico/urdu). Dopo L2a.

## Lista unificata (lettera + #) ordinata per percentuale (3/12)
Fusione dei commit a lettera e a numero, dal più completo al meno. «Coll.» = chiede collaudo in aria.

| % cod. | Commit | Coll. | Stato |
|---|---|---|---|
| 100% | W&P+ fix, #1 Sempre MA, HOT A/B, D9-FT4 | sì | in build dalla 1.2.2 (6b795ed4b; in tutte le 1.3.x fino a 950c5c404), resta la prova in aria |
| **oggi** | Locatore 4/6/8/10, riquadro+fumetto QRG, airscatter ≥50MHz, auto-mercoledì FT8 Activity, esclusione Caccia↔MA, sync FT8 Activity, opzioni FT8 Activity, modi regolamento default | no | FATTI, in build dalla 1.2.2 (6b795ed4b) e in tutte le 1.3.x |
| 100% | **#1-#7, #11, #15, #16, #19** (FT8 Activity, filtri off, consegne 2 righe, FL+metri, orizzonte, rotore PstRotator, angolo arrivo, no Grafico veloce, installatore, VU2CPL, menu) | #5/#6/#7 sì, altri no | FATTI |
| 100% | **G1-G22, C1-C12, C14, C16, D1-D8, R1-R11, A2-A6, U1-U6, L1/L3/L5/L6, X1/X3/X7/X9, E1-E5, N1-N2, S1/S2/S5, P1-P2, W2, M3** | no (chiusi) | FATTI |
| 100% | U8 profili stazione | no | FATTO (1.2.0) |
| 98% | W1 Caccia W&P+ | sì | codice completo (6b795ed4b, 1.2.2); 2% prova in aria |
| 98% | C13 Notifiche (4 voci; Show DX tolta) | no | codice in ea5d42fa8, non ancora in nessun installatore (dopo 950c5c404): restano compilazione, 7 test nuovi e prova a vista |
| 95% | D9 tre tempi · D11 riduzione candidati (provata in simulazione 1 core il 5/12, 98%) · B1 4m FT4 (in build dalla 1.2.2) | sì | 5% prova (aria/log/PC lento) |
| 90% | M1/M2/M4 Multi Answer · C15 locatori · D10 Decodium · N6 canali banda larga · N7 chi mi sente · N8 tropo/Es · R12 rotore rotctld · L7 log QRZ/ClubLog · U4 spia audio · G4 popup | sì | 10% prova (aria/SDR/rotore/credenziali) |
| 90% | T2 segnalazione banda larga | no | serve codice/scelta (non prova in aria) |
| 80% | S7 SDRangel · T1 RAM/CPU (secondo giro 3ff27d4, 1.3.1) | sì | con SDRangel vero / misura sul PC vecchio |
| 70% | S8 IC-7610 D3XX | sì | hardware |
| 90% | #14 audit formattazione Impostazioni (46f048a + audit 4/12) | no | render verificato (NBM_DUMP_TABS) + prova a vista |
| chiusa | X8 collaboratori | no | chiusa 7/12: «non risponderanno» |
| 15% | N5 falsi modi MS | sì | servono WAV MS veri |
| 90% | B2 coppie RX/TX crossband (+V9) | sì | prova in aria con split su bande diverse |
| 5% | #12 riconoscitore MS a-priori | sì | piano approvato |
| 100% | **#9 validazione PSKReporter** (su richiesta, throttle 10 min, ✓PSK) | sì | FATTO, compilato (1.2.3 a1c51f3, 1.3.0 e tutte le 1.3.x); resta la prova in aria |
| 100% | **#8 chat KST** (client telnet + finestra 3 pannelli + indicatori) | sì | FATTO, compilato (1.2.3 a1c51f3, 1.3.0 e tutte le 1.3.x); resta la prova in aria |
| 100% | **#13 chat EME** (emechat.com in Edge esterno + finestra Luna/Dgrd) — IN TESTA (richiesta IC8TEM 3/12) | sì | FATTO, compilato (1.2.3 a1c51f3, 1.3.0 e tutte le 1.3.x); resta la prova in aria |
| 100% | #17 import CQRLOG + altri logbook · #18 wizard re-init · DGRD tr per banda · Layout finestra · AGC −60 dB (aggiornato 4/12) | no | FATTI |
| 90% | correz. formattazione barra audio («Barre volumi», 1.3.0-local 46f048a e successive) | no | da provare |
| 0% | G5 Impostazioni bozzetto · R6/R8/R9 · L2/L4 (L2a 90%) · T3/T4 · S3/S4/S6 · U7 MiChiama · JTDX-2 (filtri messaggi, liste cercati, filtri UDP, bande programmate FT8, spot DXSummit) · benchmark WAV fine progetto | varia | DA FARE |

Media complessiva: **70%**.

## Avanzamento al 30/11 sera (stima della compilazione delle funzioni, rc4m)
Percentuali = quanta parte della funzione e' scritta, compilata e provata almeno in simulazione o in CI.
100% = fatta e consegnata in una rc; le prove sul campo dell'utente restano a parte.

| Area | Funzioni | Avanzamento |
|------|----------|-------------|
| Finestra principale e bozzetti (G1-G18) | tutte fatte tranne G5 (Impostazioni nello stile, bozzetto mancante), G4 popup 3 e 9, G19 da chiarire | 90% |
| Colori delle decodifiche (C1-C12) | tutte | 100% |
| Radio, audio, TCI (R1-R10) | mancano R6 (elenco radio WSJT-X+JTDX+MSHV, driver nativi), R8 (QMAP/MAP65), R9 (IC-7610 Main+Sub insieme) | 70% |
| Multi Answer MSHV (M1-M4) | solo M3 FT8 Activity; M1, M2, M4 nella rc5 | 25% |
| Bande (B1-B2) | 5/40/70 MHz e crossband da chiarire; coppie RX/TX | 0% |
| Errori, log, avvio (E1-E5, A3) | tutte | 100% |
| Distribuzione e collaudo (X1-X8) | X8 in attesa della conferma GitHub | 95% |
| Lingue e manuale (L1-L4) | IT/EN fatte; mancano le altre lingue di YA-NEC (L2) e il manuale riscritto in tutte (L4) | 30% |
| Decoder e modi (D1-D6) | manca D4: decoder SD di MSHV e superldpc da portare | 85% |
| Prestazioni (P1-P2, T1) | T1 primo giro fatto (GUI -40 MB); secondo giro sul PC vero | 80% |
| Reti neurali (N1, N2, N5, N6) | N1 100% (due reti, 48/60 come il periodo intero con il 4% della CPU); N2 FT8/FT4 90% (manca la prova sul campo con JTDX); N5 MS 15% (in simulazione FSK441 quasi senza false: servono disturbi o registrazioni vere); N6 0% | 50% |
| Ascolto a banda larga e DX (T2, T3, T4) | T2 80% (manca la segnalazione); T3 misura RAM/CPU e ascolto multimodo FT8+FT4(+FT2) fatti il 5/12; T4 0% | 30% |
| Sorgenti SDR (S1-S8) | S1, S2, S5 fatte; rtl_tcp fatto il 5/12; S3, S6 e il resto di S4/S7 dopo il 4/12 | 50% |
| Richieste del 30/11 (W, U, A, R10, X7, X8, G19) | A2-A5, U1, R10, X7 fatte; W1 Caccia fatta (da provare sul campo); W2, G19 da decidere; X8 in attesa | 80% |
| **Totale (media delle aree)** | | **circa 65%** |

### Funzioni mancanti, in ordine di scaletta (aggiornata 1/12 15:45)
**1.0.1 — consegna mercoledi' 2/12 ore 13:30 (collaudo in 144 MHz con il K3)**
0. **PRIORITA' (1/12 20:20, richiesta di IC8TEM): D9 decodifica FT8 in tre tempi** — vedi D9 in «Decoder e modi» (era D7 nel commit 23850da; rinominata perche' D7 e' gia' il controllo dei falsi a9)
1. M1, M2, M4 Multi Answer completo (slot simultanei, SMSG, sblocco) — FATTO, da provare in aria
2. C14 colore che resta — FATTO (rc5f)
3. T1 meno RAM/CPU — onda di TX ridotta, registro piu' leggero; resta la misura sul tuo PC
4. N5 decodifiche false nei modi MS — servono registrazioni vere (WAV MSK144/FSK441 con false)
5. Correzioni gia' fatte: Caccia dal registro, cluster S50CLX, IC-7300 CI-V, decodifiche nere, tema scuro, scheda Registro e LoTW, «Avvisi sonori»

**1.0.2**
6. T2 segnalazione dell'ascolto HF a banda larga
7. S7 SDRangel provato con il programma vero
8. B1, B2 bande nuove e coppie RX/TX (servono le frequenze: 5, 40, 70 MHz, crossband Corea)
8b. C15 rete neurale dei locatori cambiati (anticipata alla 1.0.2 il 1/12 15:42)

**Dopo (1.0.3 e seguenti)**
9. W1 prova in aria della Caccia; C13 prova a vista delle 4 voci nuove in Notifiche (Show DX tolta, non identificata)
10. G5 Impostazioni nello stile dei bozzetti (il bozzetto va disegnato)
12. N6, T3, T4 ascolto e segnalazione a banda larga
13. R6 elenco radio e driver nativi; R9 IC-7610 Main+Sub; R8 QMAP/MAP65
14. S3, S4, S6 altre sorgenti SDR
15. L2 traduzioni nelle 37 lingue di YA-NEC; L4 manuale riscritto in tutte le lingue
15b. G19 vista compatta per istanze affiancate (bozzetto Istanze-compatte approvato 6/12), dopo le traduzioni
16. ~~X8 collaboratori~~ chiusa 7/12 («non risponderanno»); zip «save» a fine progetto

## 3/12/2026 — sessione mattina in aria (IC8TEM, 144 e 15 m)

### IN TESTA AI COMMIT (3/12): audit delle interferenze fra variabili/feature (Q&A con IC8TEM)
Processo richiesto da IC8TEM: verificare le variabili e le porzioni di codice che fanno interferire fra loro i comportamenti del programma; per OGNI interferenza una domanda a IC8TEM sul comportamento da assumere, poi inserire la programmazione adatta.
Interferenze individuate nella catena di controllo TX (chi decide cosa trasmettere):
1. **auto-sequenza normale** (`auto_sequence`) **vs Multi Answer** (`nbmMaComplete`): entrambe reagiscono su `m_QSOProgress`/`m_hisCall`/`dxCallEntry`. Quando una stazione risponde al mio CQ, oggi spesso la gestisce l'auto-seq normale e Multi Answer conta 0.
2. **FT8 Activity vs slot Multi Answer**: FT8 Activity ON forza `nbmMaSlotsEffective`=1.
3. **fase tardiva D9 vs auto-sequenza**: una riga "L" (es. RR73 trovato solo tardi) può comandare/chiudere il QSO (`lateForMyQso`, `mainwindow.cpp:3747`).
4. **Caccia W&P+ vs Multi Answer**: `if (!nbmMaComplete()) nbmHuntComplete()` — priorità nel scegliere il prossimo QSO.
5. **filtri** (Nascondi già lavorati, Solo LoTW, Filtri) **vs** scelta dei chiamanti in Multi Answer (`skipWorked`) e righe tardive.
Risposte di IC8TEM (3/12) e logica inserita:
- #1 auto-seq vs MA → **"Sempre Multi Answer"**: FATTO — quando MA è attivo e c'è un QSO in corso senza target, lo adotta dal `dxCallEntry` così lo gestisce e lo conta (`nbmMaQsoLogged`) anche se la risposta al CQ l'ha avviata l'auto-seq normale. `nbmMaComplete`.
- #2 FT8 Activity vs slot → **"1 slot"**: già così (`nbmMaSlotsEffective`→1), nessuna modifica.
- #3 fase tardiva → **"Sì, può chiudere"**: già così (`lateForMyQso`), nessuna modifica.
- #4 Caccia vs MA → **"Non insieme"**: FATTO — esclusione reciproca in `nbmHuntSet`/`nbmMaSet` (accenderne uno spegne l'altro); inoltre FT8 Activity ON spegne la Caccia.
- **Interferenza trovata durante l'audit**: esistono DUE toggle "FT8 Activity" — `m_nbmFt8Activity` (comportamento: 1 slot, worked-before, CALL3; `nbmSetFt8Activity`) e `m_nbmActActive`/`m_nbmActAct` (tabellone #19). Sync a una via FATTO (3/12): il toggle principale «Wednesday FT8 Activity» ora guida anche il tabellone #19 e la sua scheda, così si accende una sola FT8 Activity. RESTA: rimuovere il doppione di menu e portare l'auto-mercoledì anche sul toggle comportamentale.

FATTO e compilato (entra nel prossimo build della cadenza 12 h ~05:00 e ~17:00):
- **W1 Caccia W&P+**: corretto l'autoseq che "si sballava dopo l'aggancio" in sequenziale (BG0FQU/JQ7GAD: ripeteva Tx1/R-rapporto ignorando report e RR73). L'aggancio al target si rileva dal `dxCallEntry` (che l'iniezione sintetica imposta sempre), non da `m_hisCall` che restava indietro: così non si re-inietta la riga vecchia e la progressione non si azzera a Tx1. `widgets/mainwindow_multianswer.cpp`. Codice W1 completo; resta il 2% "prova in aria".
- **HOT A/B nei modi MS** (MSK144/FSK441/JTMS/JT6M/ISCAT): sulla riga di decode, azimut diretto ± δ con la tabella AMS di YA-MS (13° a 1000 km, 11° a 1250, 10° a ≥1500 km); hot spot classici AMS 203/W8WN, come MSHV. `widgets/mainwindow.cpp`.
- **D9 FT4**: la fase tardiva FT4 passava `-p 7` (periodo 7,0) invece di 7,5 e la correzione automatica del decoder scatta solo se il periodo è il default 60 → finestra sbagliata; ora `-p 7.5` (beta8 e Decodium). `widgets/mainwindow_late.cpp`.
- **Locatore 4/6/8/10**: il validatore accetta anche 8 e 10 caratteri (es. JN70CN83CL), subquadro esteso in maiuscolo. `validators/MaidenheadLocatorValidator.*`, `Configuration.cpp`.
- **F1 riquadro + fumetto sul QRG**: bordo attorno alla frequenza (colore muted del tema) per far vedere dove agisce la rotella, e tooltip che spiega rotella e clic. `widgets/mainwindow_nbmlayout.cpp`.
- **T1 airscatter ≥50 MHz**: soglia abbassata da 144 a 50 MHz (attivo solo da 50 MHz in su, spento in HF). `widgets/mainwindow_nbmlayout.cpp`.
- **FT8 Activity solo di mercoledì**: se all'avvio è accesa ma oggi non è mercoledì, viene spenta per oggi (senza salvare, così torna attiva il prossimo mercoledì) con un popup di avviso — evita di restare bloccati a 1 slot nel Multi Answer un giorno qualsiasi. `widgets/mainwindow_nbmlayout.cpp`.
- **Esclusione Caccia W&P+ ↔ Multi Answer** (#4 audit): accenderne uno spegne l'altro; FT8 Activity ON spegne la Caccia. `nbmHuntSet`/`nbmMaSet`, handler FT8 Activity.
- **Opzioni FT8 Activity** (Strumenti › FT8 Activity options…): casella "Confina negli orari" con inizio/fine (ora locale); a fine orario FT8 Activity si ferma da sola (tabellone + comportamento 1 slot) e mostra un popup col riassunto di sessione (QSO/Mult/Score) indicando che l'estratto di log sono i QSO del mercoledì nel log ADIF e in ALL.TXT. Info sui modi per regolamento (144/432 FT8/FT4; 1296 libero). `nbmActivityOptions`/`nbmActivityCheckWindow`. **Modi per regolamento: default al primo avvio FATTO** (3/12) — `nbmFirstRun` scrive `NBM/Rules/Modes/144`=`FT8,FT4`, `/432`=`FT8,FT4`, `/1296`=libero. DA FARE: applicare davvero i modi per banda (warn/restrizione) leggendo questi default, e l'export ADIF dell'estratto.

T1 memoria (dati reali dal PC: nbmodes.exe 429 MB in uso / 1066 MB impegnata / 24 thread; decoder tardivi ~177 MB + CPU): il buffer audio `d2` da 43 MB è già lazy (non residente per i modi corti), l'airscatter è leggero e già gated; l'impegnata alta è committata non residente. Snellimenti ulteriori (regolatore decoder tardivi più aggressivo, split airscatter/KST in processo esterno) da fare con profilo sul PC, non alla cieca su build live. La strumentazione Aiuto › Risorse / righe RISORSE È il deliverable di misura di T1.

### IN TESTA AI COMMIT DEI PROSSIMI GIORNI (decisione di IC8TEM 5/12 notte: «le parti brevi del commit le sviluppi adesso. le parti lunghe le metti in testa ai commit che produrrai nei prossimi giorni»)
Brevi, FATTE il 5/12 notte (1.3.28): avvisi sonori mai; F Tol MSK144 di serie al massimo (500 Hz); ripetizioni senza risposta poi CQ regolabili (4 di serie, Impostazioni > Generale accanto al watchdog). Gia' presenti nel codice, nessuna modifica: fase tardiva automatica (accesa di serie, regolatore che la salta se la finale arriva tardi o il PC e' al limite); periodo MSK144 per banda (2 m 30 s, 6/4 m 15 s); Sh MSK144 spenti di serie.
Brevi, FATTE il 6/12 (1.3.30), richieste di IC8TEM («commit da mettere in testa», «poi il blocco delle decodifiche apriori è disattivato di default dai 50mhz a salire», «decod tardiva non ha messo in lista on4ya»): le righe della fase tardiva hanno «(L)» nella colonna delle annotazioni AP (dove WSJT-X scrive a1, a3, a9...) e non piu' una «L» attaccata al messaggio, cosi' si possono di nuovo cliccare; la partenza tardiva della TX e' ammessa piu' a lungo, verso meta' periodo ma solo finche' il messaggio tagliato si decodifica ancora: FT8 fino a 4,5 s (prima 2,5), FT4 fino a 1,8 s (prima 1,25) - oltre i 6 s in FT8 il codice LDPC perde piu' di 83 bit e nessuno lo decodifica; il blocco delle decodifiche a priori e' spento di serie da 50 MHz in su (casella «Anche da 50 MHz in su» nella finestra del filtro AP); con gli slot simultanei della MA chi mi chiama va in coda anche se e' nel campo DX call (ON4YA restava fuori). Poi («non va il multi answer con i call composti», OZ99X 10:25-10:40): la MA manda i nominativi non standard o composti fra < > come WSJT-X («<OZ99X> IC8TEM -09» invece di «OZ99X IC8TEM -09», che non si codificava e partiva senza rapporto); niente /P o /R accanto a un nominativo fra < > nel rapporto; SMSG solo con nominativi standard; un «<...>» non risolto non va in coda.

Brevi, FATTE il 6/12 (1.3.31), richiesta di IC8TEM («se entro 3 secondi prelevi una decodifica in multianswer la puoi inserire in chiamata sul periodo, se hai la coda vuota. poi anche le decodifiche lente puoi inserirle in coda sempre»): una chiamata trovata dalla fase tardiva nei primi 3 secondi del periodo (FT4: 1,8 s) del periodo appena finito, con la coda della MA vuota, ha risposta subito in questo periodo (TX che parte o riparte con il messaggio nuovo; con gli slot simultanei solo se nessuno slot e' occupato); le decodifiche tardive di periodi gia' passati vanno sempre in coda (per il periodo dopo), senza cancellare lo stato del periodo in corso, senza riaprire uno slot e senza valere come risposta in arrivo; registro: righe «MULTI ANSWER ... coda vuota». Test: answerInPeriodWithin3s.

Brevi, FATTE il 6/12 (1.3.32), segnalazione di IC8TEM («sta funzionando male multianswer», 30 m 13:11-13:13 UTC, 1.3.30, slot 2, ordine per distanza): (1) chi mi ha gia' mandato R+rapporto o RRR (QSO a meta') passa davanti nella coda, dopo solo «rispondi subito»: DL5EAG mandava R+16 da quattro periodi e gli slot andavano a EX8ABQ e UK8APK, cliccati e lontani; lo slot parte dall'RR73 anche se nel periodo in cui si libera non e' stato decodificato; (2) con gli slot simultanei W2 («non risponde, risponde chi avevo chiamato prima: lo seguo») non cambia piu' il QSO dell'auto-sequenza normale sotto la MA; (3) dopo la registrazione fatta dalla MA a slot la pulizia del campo DX call (impostazione «Pulisci DX call dopo la registrazione») non spegne piu' la TX: si perdeva il periodo dopo (DL3VLL, TX riabilitata a mano 3 s dopo). Test: queueQsoInProgressFirst.
Brevi, FATTE il 6/12 sera nella sessione cloud (ramo `cloud-claude`, non ancora compilate: nessun Qt nel cloud), richiesta di IC8TEM («procedi con le traduzioni e con i commit che non richiedono collaudo», «anche il manuale non richiede collaudo. lo compili come un file PDF visionabile dentro il programma»): traduzioni delle 185 voci nuove in 19 lingue (2af220b); V2 riprova dopo un'ora + prove dell'ordine delle versioni (test_nbm_version_compare) e V10 prova WAE sul cty.dat vero (counts_bundled_wae_areas_as_their_dxcc) (1cdaedc); FT8 Activity un solo comando, auto-mercoledi' anche sul comando vero, spegnimento a fine orario solo per oggi, inizio serata di oggi (13dbbd3 + 32d089f); V6 rotella sui campi delle Impostazioni solo dopo un clic (wheelChangesFieldsOnlyAfterClick) (7fed7bf + 32d089f); L4 manuale italiano in PDF e finestra Aiuto › Manuale NBMODES… (fd2c141). V2 «le build di sviluppo non controllano da sole» NON fatto: gli installatori -local sono build «di prova», da decidere con IC8TEM.

Brevi, FATTE il 6/12 sera (cloud-claude, 3aa6789), richiesta di IC8TEM («commit da inserire appena dopo le traduzioni: inserire anche un benchmark che mi indichi: data e ora del periodo, banda, modo, numero di decodifiche totali, numero di decodifiche provenienti dalle tre passate di wsjtx 3.3.0 b8, numero di decodifiche provenienti da sd decoder, numero di decodifiche provenienti da ldpc»): il decoder conta da dove viene ogni riga FT8 (lib/nbm_srcstat.f90: passate 1-3 di beta8 a un thread; nel multithread SD, FT8S, superldpc, BP+OSD; altre = drift, NB2, a7, a8) e la GUI scrive una riga a periodo in NBMODES-decoder-benchmark.csv e nel registro («BENCHMARK DECODER»); finestra Vista › Benchmark dei decoder FT8…. Test: test_nbm_decoder_bench.

Brevi, FATTE il 10/12 sera (voce 149, ramo `v149-compatta-larga`), richiesta di IC8TEM («vista compatta mi piacerebbe allargarla di più», foto 21:53 con le frecce sul divisore; domanda «cosa vuoi allargare?» -> «Colonna destra»): nella vista compatta il divisore fra Attività di banda e la colonna destra si trascina verso sinistra e la colonna si allarga (Tx1-Tx6, pulsanti, Multi Answer); minimo come prima; la finestra che cambia misura cambia solo Attività di banda; larghezza ricordata per istanza (finestra larga e sotto 900 px separate), al minimo torna quella di serie; uscendo tornano le misure della vista di prima. Prova a vista: NBM_GRAB_DRAG, foto in `v149-shots`.

In testa alle lunghe (6/12, IC8TEM): A. quando la fase tardiva trova la risposta del DX mentre la mia TX e' gia' in aria, cambiare il messaggio della TX in corso entro meta' periodo (oggi la MA aspetta il periodo dopo: «la TX gia' in aria non si tocca»; vale anche per l'auto-sequenza del QSO singolo).
Lunghe, in quest'ordine (dettagli nelle voci «risposte di IC8TEM» qui sotto):
1. FT8 piu' decodifiche deboli insieme a piu' leggerezza sui PC vecchi (misure su Win7 / 4 GB).
2. Orologio/DT: popup di avviso e correzione se il mio DT e' alto senza NTP; popup se spostare solo RX o anche TX per il DT del DX cercato.
3. Frequenza TX automatica (cerca un buco a ogni CQ).
4. Piu' risposte al CQ senza MA: prima nuovi DXCC/banda, poi il piu' lontano.
5. Registrazione del QSO quando parte il mio RR73.
6. Wanted: chiamata automatica quando fanno CQ.
7. Hound automatico con coda del Fox e ritorno all'FT8 normale.
8. Attivita' di banda: evidenza di nuovi DXCC/banda, chi chiama me sempre visibile, locatori nuovi, utenti LoTW.
9. MSK144: ping WAV solo decodificati; rinuncia QSO random regolabile (10 min); decoder WSJT-X+MSHV automatici per velocita' del PC; display MS con elenco ping, statistica e ridecodifica piu' comoda; mai medie.
10. FSK441: periodo regolabile, auto-sequenza IARU guidata dalla rete neurale (messaggi persi nei ping), soglia ping bassa, testo parziale.
11. Reti neurali: addestramento su registrazioni vere, apprendimento locale azzerabile, segnare e non togliere, massimo 5% di CPU.
12. PSK Reporter come conferma delle decodifiche, allargato.
13. (gia' in testa dal 5/12 sera) Banda larga + TCI sullo stesso canale con rete che osserva e corregge.

IN CODA (confermati da IC8TEM il 3/12, da fare nei prossimi build):
- **[IN CODA, risposte di IC8TEM alle 4 domande sull'FT8, 5/12 notte] Migliorie FT8**:
  1. Priorita': piu' decodifiche deboli E piu' leggero sui PC vecchi (Win7 / 4 GB / pochi core) - le due cose insieme: ogni passata in piu' va pagata con risparmi altrove e misurata sul PC vecchio.
  2. Fase tardiva (MSHV + beta8, circa 2,3 s a periodo; nel log del collega 93 decodifiche nuove su 221 periodi): AUTOMATICA - accesa sui PC veloci, si spegne da sola se la decodifica arriva tardi rispetto al periodo (e si riaccende quando torna in tempo); scritto nel registro verboso.
  3. Auto-sequenza: ripetizioni dello stesso messaggio senza risposta prima di tornare al CQ REGOLABILI, 4 di serie (campo nelle impostazioni, come le prove del Multi Answer); il watchdog dei minuti resta.
  4. Attivita' di banda, in evidenza: nuovi DXCC/banda, chi chiama me (sempre visibile anche se scorre), locatori nuovi, utenti LoTW - tutte e quattro.
- **[IN CODA, seconde risposte di IC8TEM sull'FT8 (due serie), 5/12 notte] Migliorie FT8 (2)**:
  1. Frequenza TX: NBMODES cerca da sola un buco - a ogni CQ il tratto piu' libero dei periodi recenti.
  2. Piu' risposte al mio CQ senza Multi Answer: l'auto-sequenza prende prima i nuovi DXCC/banda, poi il piu' lontano.
  3. Avvisi SONORI MAI (parole di IC8TEM: «avvisi sonori mai»).
  4. Orologio/DT (parole di IC8TEM): «se le mie DT sono elevate e non ho NTP allora popup di avviso e correzione. se le DT del dx che cerco sono elevate, chiedi con un popup se si deve spostare solo la RX come orari o anche il TX».
  5. Registrazione del QSO quando parte il mio RR73 (come il Fox).
  6. Stazioni cercate (wanted): quando una fa CQ NBMODES la chiama da sola (TX abilitata e nessun QSO in corso), come l'autocall di JTDX.
  7. Hound: passaggio automatico in Hound quando c'e' un Fox/SuperFox (sopra i 1000 Hz), coda del Fox visibile con la mia posizione stimata, ritorno da solo all'FT8 normale finito il QSO col Fox.
  8. PSK Reporter: solo come conferma delle decodifiche (filtro a priori), da allargare; niente mappa ne' suggerimenti di propagazione.
- **[IN CODA, risposte di IC8TEM su MSK144 e FSK441, 5/12 notte] Migliorie meteor scatter**:
  MSK144:
  1. Periodo T/R per banda (es. 15 s su 144/432, 30 s su 50), regolabile.
  2. Messaggi corti Sh: di serie spenti, l'operatore puo' accenderli.
  3. Ping in WAV: solo i ping decodificati, uno spezzone corto per decodifica (come MSHV).
  4. QSO random: si rinuncia dopo un tempo regolabile senza ping del corrispondente, 10 minuti di serie.
  5. F Tol di serie: il massimo consentito dal modo.
  6. Decodificatori WSJT-X + MSHV (fusione WM): automatico - tutti e due sui PC veloci, solo MSHV su quelli lenti.
  7. MEDIA DEI PING MAI, ne' in MSK144 ne' in FSK441 (parole di IC8TEM: «mai una media in msk144 o fsk441»).
  8. Display MS: elenco dei ping del periodo (ora, durata ms, dB, DF, anche non decodificati), statistica della sessione (ping al minuto, durata media), clic per ridecodificare piu' comodo.
  FSK441:
  9. Periodo T/R regolabile.
  10. Auto-sequenza con la procedura classica IARU (rapporti 26/27, R26, RRR, 73 come MSHV); in FSK441 non era prevista.
  11. Soglia di rilevamento dei ping bassa (piu' ping).
  12. Riga del ping: anche il testo parziale (pezzi di messaggio).
  13. Rete neurale (parole di IC8TEM: «ti ho committato la rete neurale per comprendere se nel ping mi posso aspettare un messaggio che sto perdendo e per effettuare l'auto sequence, che nel fsk441 non era stata prevista»): la rete guarda i ping (vicina a N1/N5) e dice se in un ping c'e' probabilmente un messaggio per me che il decoder non ha tirato fuori (lo si ridecodifica / si segnala), e guida l'auto-sequenza FSK441 sui pezzi ricevuti. Nel registro non c'era una voce scritta per questo: aggiunta qui.
- **[IN CODA, risposte di IC8TEM sulle reti neurali, 5/12 notte] Miglioramento delle reti (N1, N2, N5, N6, C15 e le nuove)**:
  1. Addestramento con REGISTRAZIONI VERE (WAV e decodifiche dei QSO di IC8TEM e dei tester, col loro permesso), raccolte in una cartella e usate per riaddestrare prima di ogni installatore; le simulazioni non sono piu' la base.
  2. Le reti imparano anche IN LOCALE sul PC dell'operatore mentre lavora (rumore, radio, antenna della stazione); il file appreso sta nella cartella dati e si puo' azzerare.
  3. Decodifica giudicata falsa (N2/N5): SEGNARLA, NON TOGLIERLA (riga grigia o «?», decide l'operatore).
  4. CPU: tutte le reti insieme al massimo il 5% sui PC vecchi; oltre il limite si spengono da sole (riga nel registro verboso).
- **[IN CODA, richiesta 5/12 sera] Schermi piccoli**: se lo schermo e' piu' piccolo di 1600x900, come valori di serie tutti i pulsanti il 25% piu' piccoli e carattere dell'interfaccia MS Shell Dlg 2 a 8 punti (scelte dell'operatore gia' salvate restano sue). Dal registro della 1.3.22 dell'operatore (5/12 18:02): parte centrale 950x477 px, la disposizione «banda a tutta altezza» scelta non entra (mancano 188 px di larghezza e 3 di altezza) e ripiega sulla classica. Verifica con schermate a 1366x768, 1280x720 e 1600x900. Foto dell'operatore 5/12 sera (1.3.22, tema chiaro, FT-991, schermo piccolo): disposizione classica, Attivita' di banda con 7 righe visibili e Frequenza RX con 2, mentre la scheda dei comandi occupa circa due terzi dell'altezza (pulsanti grandi Abilita TX/Monitor ecc. alti ~45 px): l'obiettivo e' ridare righe alle decodifiche.
- **[FATTA 11/12, ramo `v13-tci-banda`, vedi «Brevi, FATTE il 11/12 (voce 13)»; richiesta 5/12 sera] Banda larga + TCI sullo stesso canale**: quando si attiva l'ascolto a banda larga e il TCI e' gia' aperto per lo stesso canale (stessa radio/SDR), verificare che all'ascolto a banda larga arrivi comunque il flusso I/Q dall'SDR; se il flusso non arriva, analizzare la causa con una rete neurale (da definire con IC8TEM: quali segnali osservare - contatori dei campioni, stato TCI, errori - e cosa deve proporre). Scelta di IC8TEM (5/12 sera): la rete OSSERVA (campioni in arrivo, stato del TCI, errori) e CORREGGE DA SOLA; limiti da rispettare: solo azioni di ricezione (riavvio del flusso SDR, riconnessione TCI, cambio sorgente), mai trasmissione ne' impostazioni TX della radio, ogni correzione scritta nel registro verboso.
- **Dialogo Impostazioni (vuoto + scroll)**: nasce perché il dialogo si ridimensiona a una dimensione salvata (default 1000×760, `Configuration.cpp:2552` per il dump, geometria salvata in `window/geometry`) e non si adatta al contenuto del tab. Fix approvato: adattare al contenuto. Fatto nel commit 46f048a (cloud 1bc16de, nella 1.3.0-local e successive); restano la verifica del render (NBM_DUMP_TABS) e il resto dell'audit.
- **Linguetta Frequenze**: permettere di mostrare/nascondere le bande (non solo i preferiti WSJT-X), come MSHV-IC8TEM.
- **Pillola EME nelle bande**: attiva solo Q65 e JT65 e toglie l'airscatter.
- **Airscatter + KST in processo esterno**: valutare lo split (meno risorse impegnate) oltre al gating ≥50 MHz; KST chat (#8) ancora da implementare, nascerà già gated.
- **Margini vuoti ai lati dell'Attività di Banda**: commit di grafica non impattante (in fondo alla coda).
- Restano come da scaletta: **T2** (spot al cluster della banda larga), **C15** (rete neurale locatori). **C13** (4 voci Notifiche) codificato il 4/12 in ea5d42fa8: da compilare e provare a vista.
- **Fonte locatori candidata (C15) — STUDIATA (3/12, vhf.csv caricato)**: `call;locatore` 6-car, sep. `;`. 60.245 righe → 60.071 valide, 46.424 call unici. MA 8.940 call (~19%) hanno quadrati diversi (portatili/QTH diversi in contest). Uso proposto: fonte secondaria VHF SOTTO CALL3 e sotto le decodifiche vere; usare il quadrato della CSV solo se UNIVOCO per quel call, altrimenti non decidere dalla CSV (al massimo segnalare). Imbarcabile come file dati (~1 MB) caricato come ALLCALL7/CALL3.
- **Power slider CAT**: slider potenza TX nel pannello Stato per le radio che supportano la potenza via CAT. Fattibile ma richiede di aggiungere `RIG_LEVEL_RFPOWER` (set) nel layer Transceiver (base + HamlibTransceiver), oggi non collegato (si legge solo "TX power · SWR"). Tocca il controllo radio: da provare sulle IC-7300/7610/9700 prima di spedire. **IN FONDO AI COMMIT** (bassa priorità, deciso da IC8TEM il 3/12).
- **Layout finestra principale (bozzetto 3/12, IN CODA)** — immagine salvata: `docs/bozzetti/Layout-main-2026-12-03.png`. Schema: fascia sopra e fascia sotto da lasciare com'è; colonna sinistra = finestre decod (grande) con sotto la zona per messaggi/controlli; colonna destra = pannelli impilati Stato della radio, Multi Answer, FT8 Activity, Filtri; striscia verticale stretta all'estrema destra «1» = bande e modi SEMPRE a pillole. Da rileggere l'immagine quando si implementa.
- **Multi Answer "non parte la risposta al CQ" — CHIARITO (3/12)**: era **FT8 Activity ON** (che di progetto forza 1 slot), attivata per errore dall'utente ("è stato errore mio a dirti di attivare la ft8 activity"). Comportamento atteso, NON un bug: con FT8 Activity spenta Multi Answer usa tutti gli slot e risponde al CQ. Il fix autoseq W1 migliora comunque la sequenziale a 1 slot. Nessuna correzione necessaria.

### Commit della sessione non ancora tracciati nel doc (recuperati dalla conversazione, 3/12)
Ritrovati rileggendo la conversazione compattata; aggiunti qui per non perderli:
- **#3** Rapporto consegne su DUE righe nell'intestazione Attività di Banda (per poter stringere la finestra) — FATTO (`mainwindow_nbmlayout.cpp`, riga stato con DT medio e consegne su due righe).
- **#4** Nel popup aircraft scatter: FL **più** la conversione in metri — FATTO (`In %1 s · … · FL%5 (~%6 m)`).
- **#5** Maschera d'orizzonte: non calcolare l'aereo sotto l'orizzonte della stazione — FATTO (NBM/AS/HorizonMask; scarta le finestre con elevazione < orizzonte).
- **#6** "Punta il rotore" = PstRotator via UDP porta **12040**, formato `<PST><TRACK>0</TRACK><AZIMUTH>az</AZIMUTH><ELEVATION>el</ELEVATION></PST>` — FATTO (`NbmRotator`, protocollo PstRotatorUdp; default porta 12040).
- **#7** Filtro angolo di arrivo (~3° ottimale, scarta l'aereo troppo alto) + pannello Opzioni aircraft a linguette (Aircraft/Rotore) — FATTO (NBM/AS/MaxArrivalDeg, maxFL).
- **#11** Rimosso il "Grafico veloce" (FastGraph) di WSJT-X; nei modi MS (MSK144/FSK441/JTMS/JT6M/ISCAT) apre di default il display MS ideato — FATTO (`nbmShowMsDisplaySoon`).
- **#13** Chat **N0UK** per EME 144 (finestra Luna comune, Dgrd, puntamento) — **FATTO nel sorgente 3/12**, da compilare e provare. Scelta IC8TEM 3/12: le chat EME sono web → si aprono in **browser esterno (Edge)**, niente client telnet né Qt WebEngine (pesante sul PC); a parte una **finestra EME locale**. Richiesta IC8TEM 3/12: usare **emechat.com** (aggregatore delle chat testuali EME: ON4KST, N0UK, HB9Q...) al posto della sola N0UK — messo in testa. Menu Strumenti: «EME window…» e «Open EME chat (emechat.com)». `nbmEmeChat()` apre `https://www.emechat.com` (NBM/EME/ChatUrl, modificabile) con `start msedge` su Windows, ripiego `QDesktopServices::openUrl`. `nbmEmeWindow()`: finestra con tabella (Call/Loc/Az°/El°/DX El°/Dgrd/Luna) sugli spot cluster VHF+ (6m/2m/70cm/23cm, ultimi 30 min), doppio clic→dxCall, pulsanti «Open N0UK chat (Edge)» e «Refresh», aggiornamento ogni 60 s. Dati Luna/Dgrd dal motore astronomico ereditato: chiama `astrosub` (lib/astrosub.f90) con mygrid+hisgrid → az/el Luna mia, elevazione Luna del DX, Dgrd; «Luna» ✓ verde quando entrambi vedono la Luna (finestra comune). Gate ≥50 MHz. File: agganci in mainwindow.{h,_nbmlayout}. **Build+link locali OK.** Da tarare: URL chat (campo in NBM/EME/ChatUrl) e se vuoi anche gli spot da UDP oltre al cluster.
- **#8** Chat **KST** testuale (ON4KST telnet www.on4kst.info:23000), 3 pannelli, distanza/puntamento + indicatori (pallino viola/rosso/arancio, quadrato verde PSKReporter) — **FATTO nel sorgente 3/12**, da compilare e provare in aria. File nuovi: `widgets/NbmKstChat.{hpp,cpp}` (client telnet sul modello di NbmCluster: login nominativo+password, selezione gruppo di chat ~2,5 s dopo il login, riconnessione, parser tolleranti di messaggi e tabella utenti, ogni riga grezza comunque emessa), `widgets/NbmKstDialog.{hpp,cpp}` (3 pannelli: messaggi a sinistra, tabella stazioni a destra con Call/Loc/km/Az/Aereo/PSK e doppio clic→dxCall, riga input con Invia/Utenti). Agganci in mainwindow.{h,cpp,_nbmlayout}: menu Strumenti «KST chat…» + «KST chat settings…», gate ≥50 MHz (su HF un popup spiega che resta spenta per risparmiare, T1), impostazioni in NBM/KST/* (server, gruppo, comando utenti, nome) con password SOLO nel portachiavi (NBMODES-KST). Indicatori: distanza/azimuth da `nbmGridDistAz`; pallino aereo da aircraft scatter se acceso (`aircraft::windows`: viola=ora, rosso=≤3 min, arancio=vicino al cammino ma senza finestra); quadrato verde = `pskHeardMe()` o `pskValidated()` (#9). Da tarare in aria: comando esatto della tabella utenti ON4KST e numeri dei gruppi di chat (campo modificabile nelle impostazioni). CMake aggiornato. **Build+link locali OK.**
- **#12** Riconoscitore MS a-priori (apprendimento online) per i call a fondo nei ping tagliati — PIANO APPROVATO (v1 = gate di confidenza appreso sulle decodifiche marginali, candidati = DX del QSO + banda recente + CALL3 locali + attivi su PSKReporter).
- **#15** Installatore: nomina solo NBMODES (crediti WSJT-X mantenuti) — FATTO (1.2.1 + 99ca1edf4, in build da 1.3.0-local 46f048a).
- **#16** Giro di verifica crediti ad altri — FATTO (aggiunto VU2CPL in about.cpp).
- **#17** CQRLOG ha sorgenti pubbliche (GPL-2.0, repo ok2cqr/cqrlog, MySQL, modalità WSJT remota, API REST): import QSO possibile via ADIF/REST — FATTO (a1c51f3, 1.2.3).
- **#18** Reinizializzazione da capo del programma con **popup a step** (wizard) — FATTO (a1c51f3 + 8e5513640, 1.3.0).
- **#1/#2/#19** Tabellone FT8 Activity (QSO, moltiplicatori = quadrati a 4, punteggio = QSO×mult), disabilita "solo LoTW" e i filtri, si attiva SOLO dal menu a tendina — FATTO.
- **#9** Validazione PSKReporter delle decodifiche tardive/deboli: solo conferma (non comanda la sequenza); inoltre le stazioni attive sulla banda su PSKReporter come fonte candidata per il riconoscitore MS (#12). FATTO nel sorgente (3/12), da compilare e provare in aria. Scelta IC8TEM 3/12: **validazione SU RICHIESTA** (non query periodica di banda): quando nasce una riga "L" tardiva, il mittente (non-CQ, non il mio call) viene accodato; `NbmPskValidate` interroga retrieve.pskreporter.info solo quando serve, con intervallo minimo 10 min fra richieste (lo stesso limite della C8 che condivide il collegamento), backoff a 40 min sul 429, cache 30 min per call. Esito nel registro ("PSK #9: CALL confermato attivo / nessuna conferma"), segno ✓PSK a fine riga sulle decodifiche successive del call, insieme `nbm::pskValidated()` condiviso (fonte per #12). Abilitato sotto lo stesso permesso di lettura PSKReporter della C8 (st.pskUnderline). File: widgets/NbmPskValidate.{hpp,cpp} (nuovi), agganci in mainwindow.{h,cpp}, mainwindow_nbmlayout.cpp, mainwindow_late.cpp, displaytext.cpp, CMake/Sources.cmake.
- **AGC −60 dB (ripiego)**: quando non si riesce a cambiare l'AGC via CAT, dare comunque la possibilità di abbassare a −60 dB il rumore. (Richiesta interrotta la sera del 2/12, da riprendere.) FATTO (a1c51f3; slider per banda nella 1.3.0).
- **Correzione formattazione barra di livello audio**: problemi di formattazione segnalati insieme all'AGC −60 dB. (Richiesta interrotta.) 90% — «Barre volumi» nella 1.3.0-local (46f048a) e successive; si lega al #14 audit Impostazioni.
- **Benchmark WAV di fine progetto** (zip caricato dall'utente, 241 MB di WAV MSK144/FSK441): verificare che le decodifiche riportate siano corrette e quante ne prendono in più altri decoder (falsi/recuperati). Da fare A FINE PROGETTO (regola zip dell'utente). L'utente ha anticipato il 3/12 la richiesta di "addestrarti a verificare le decodifiche".

### Commit a numero (#) — percentuali e collaudo (per valutazione complessiva, 3/12)
| # | Cosa | Cod. | Rel. | Collaudo in aria | Stato |
|---|---|---|---|---|---|
| #1 | Tabellone FT8 Activity (QSO/mult/punteggio) | 100% | 100% | no (già in uso) | FATTO 1.2.1 |
| #2 | Disabilita "solo LoTW" e tutti i filtri | 100% | 100% | no (logica) | FATTO |
| #3 | Rapporto consegne su due righe | 100% | 100% | no (visivo) | FATTO |
| #4 | FL + conversione in metri nel popup aereo | 100% | 100% | no (visivo) | FATTO |
| #5 | Maschera d'orizzonte | 100% | 100% | sì (con aerei) | FATTO |
| #6 | "Punta il rotore" → PstRotator UDP 12040 | 100% | 100% | sì (col rotore) | FATTO |
| #7 | Filtro angolo di arrivo + pannello opzioni | 100% | 100% | sì (in aria) | FATTO |
| #8 | Chat KST (ON4KST) | 100% | 100% | sì (in aria) | FATTO (1.2.3 a1c51f3, 1.3.0 cdbf37b; Low Band 160/80 m + numerazione stanze in 950c5c404, 1.3.3-local): client telnet + finestra 3 pannelli + indicatori + portachiavi + gate ≥50 MHz; resta la prova in aria |
| #9 | Validazione PSKReporter decodifiche tardive/deboli | 100% | 100% | sì (in aria) | FATTO (1.2.3 a1c51f3, 1.3.0 cdbf37b): validazione su richiesta, throttle 10 min, segno ✓PSK; resta la prova in aria |
| #11 | Tolto "Grafico veloce", display MS di default | 100% | 100% | no (visivo/logica) | FATTO |
| #12 | Riconoscitore MS a-priori (apprendimento online) | 5% | 0% | sì (su WAV veri) | PIANO APPROVATO |
| #13 | Chat EME 144 (emechat.com) | 100% | 100% | sì (in aria) | FATTO (1.2.3 a1c51f3 URL per banda, nella 1.3.0 cdbf37b e successive): emechat.com in Edge esterno + finestra Luna/Dgrd via astrosub; resta la prova in aria |
| #14 | Audit formattazione Impostazioni | 90% | 90% | no (build+render) | PARZIALE (46f048a; audit 4/12: posizione nello schermo, Notifiche nella dimensione, etichette a capo; manca render NBM_DUMP_TABS) |
| #15 | Installatore nomina solo NBMODES | 100% | 100% | no (verifica subito) | FATTO (1.2.1 + 99ca1edf4, in build da 1.3.0-local 46f048a) |
| #16 | Credito VU2CPL nell'About | 100% | 100% | no (visivo) | FATTO 1.2.1 |
| #17 | Import QSO da CQRLOG | 100% | 100% | no (prova import) | FATTO (a1c51f3) |
| #18 | Reinizializzazione da capo con popup a step | 100% | 100% | no (logica) | FATTO (a1c51f3 + 8e5513640) |
| #19 | FT8 Activity si accende solo dal menu | 100% | 100% | no (logica) | FATTO 1.2.1 |

## Finestra principale e bozzetti
| # | Requisito | Stato |
|---|-----------|-------|
| G1 | Bozzetto Main applicato ALLA LETTERA nella rc4 (29/11, "poche storie"): nella finestra principale solo cio' che e' nel bozzetto, stesso ordine, stessi testi; cio' che non c'e' esce dalla finestra (menu o finestra Altri comandi) | FATTO rc4a (finestra come il bozzetto: griglia Tx1-Tx6 senza pallini con il prossimo evidenziato, strumento verticale sostituito dalla barretta compatta, scheda QSO compatta, Stato con CAT collegata e LoTW aggiornato; il resto in Altri comandi) |
| G2 | Bozzetto Spettro (finestra separata, FTOL multiplo, suggerimenti clic) | FATTO rc4a (testata con tavolozza Blu notte, velocita' e Finestra principale; etichette RX/TX; finestra FTOL tratteggiata; scala in basso; riga dei comandi del mouse; comandi di WSJT-X da Vista › Comandi dello spettro). Le finestre FTOL del Pile-up arrivano col Pile-up Q65 |
| G3 | Bozzetto PingMS (display MS stile MSHV, clic sul ping: sinistro stretta, destro doppia) | FATTO rc4a per MSK144 (pulsante «Apri display MS»: ingrandimento del ping, periodo intero con waterfall e curva di potenza, linee rosse = decodifiche, elenco con durata del ping; clic sinistro/destro = decodifica della zona con mskrtd a profondita' piena, provato su un WAV di msk144sim; periodo precedente; MSKMS, FSK441, JTMS, ISCAT, JT6M grigi finche' non ci sono i decoder). Per il 30/11: ZAP portanti e NB2 che risparmia i ping per MSK144 (notch sulle portanti fisse da ~2 s, azzerati solo impulsi fino a ~8 ms; prova con msk144sim + 3 portanti e/o 30 impulsi/s: da 0/1 a 1/1 in 7 casi su 9, nessun peggioramento sull'audio pulito; strumento nbm_msk144_bench) |
| G4 | Bozzetto Popup APPROVATO il 29/11 per la rc4, tutte le finestre (docs/bozzetti/Popup-approvato.png): 1 Aircraft scatter finestra in arrivo; 2 invio finestre al DX (KST); 3 dati LIVETROPOVHF trovati; 4 fonte aerei non disponibile (airplanes.live -> OpenSky); 5 spot al DX cluster; 6 importazione da MSHV-IC8TEM voce per voce; 7 doppio ascolto RSP1 + radio; 8 TX fuori dai limiti di banda; 9 SDRangel avvio non riuscito; 10 DX cluster in finestra; 11 impostazioni DX cluster; 12 opzioni di decodifica a tendina con carico CPU; 13 filtri DXCC/quadrati/continenti | PARZIALE rc4a: fatti 1 (finestra AS in arrivo: aereo, FL, volume comune, inizio e durata, Doppler 144/432, rotore; «Punta il rotore» grigio finche' non c'e' il controllo del rotore), 2 (messaggio KST con le finestre: «Invia» per ora copia il messaggio da incollare nella chat KST), 4 (airplanes.live -> OpenSky anonimo o con OAuth2 nel portachiavi), 6 (importazione da MSHV-IC8TEM voce per voce, menu File: nominativo, locatore, radio, porta CAT, PTT, schede audio, profondita', porta server; le Impostazioni si aprono gia' compilate e si conferma con OK; i file di MSHV non si toccano), 5 (spot al DX cluster dal tasto destro), 10 (DX cluster in finestra: bande, modi, solo nuovi, clic = QSY e DX call, doppio clic = chiamata), 11 (impostazioni DX cluster: server, riserva, riconnessione, comandi all'avvio, prova collegamento; password solo nel portachiavi del sistema: Gestione credenziali di Windows, Portachiavi di macOS, secret-tool su Linux; senza portachiavi vale solo per la sessione), 8 (avviso TX fuori limiti: Annulla / Trasmetti comunque / Correggi limiti), 12 (menu Decodifica ▾ con carico CPU), 13 (filtri DXCC/quadrati/continenti + casella Filtri). Mancano 3 (dati LIVETROPOVHF per l'AS), 7 (doppio ascolto RSP1 + radio), 9 (SDRangel): richiedono funzioni non ancora presenti |
| G5 | Finestra Impostazioni nello stile dei bozzetti | NON ANCORA (bozzetto mancante) |
| G12 | Bozzetto WSPR (rc4) (docs/bozzetti/WSPR-approvato.png, approvato 29/11) applicato ALLA LETTERA: Spot WSPR con colonne Drift/dBm/km/Az e colori (nuovo quadrato, nuovo DXCC, record di distanza, gia' ricevuto barrato, LoTW); Chi ti ha ricevuto (WSPRnet, sola lettura, disattivabile); Ciclo 2 min con periodi TX/RX e % TX; Trasmissione (frequenza, messaggio tipo 1, Hz/MHz, dBm/W, TRV, caselle WSPRnet/tipo 1/nascondi mie); Salti di banda bande x notte/alba/giorno/tramonto e bande sottolineate arancio; pulsanti Abilita TX, Ferma TX, Monitor, Trasmetti al prossimo ciclo; Vol RX, Pwr TX, barretta livello; pulsante Mappa spot | FATTO rc4a (tutti gli elementi del bozzetto; WSPRnet letto da wspr.live; "prossima TX prevista" stimata dalla % perche' WSJT-X decide a inizio ciclo; "prossima banda" sostituita da "ora: periodo"; Mappa spot apre wspr.rocks) |
| G6 | Temi Chiaro/Notte/Nero/Pastello azzurro/Scia meteorica, Inter al 90% | FATTO |
| G7 | Nel bozzetto Main vanno aggiunti i cursori dei volumi RX e TX come in MSHV | FATTO rc4a (Vol RX e Vol TX orizzontali nella fila dei pulsanti grandi, barra MS nei modi meteor scatter, barretta verde/rossa negli altri) |
| G8 | Si conserva la barra del livello (qualita' del volume) | FATTO rc4a (barretta verde/rossa compatta nei modi FT8/FT4/Q65/JT65/WSPR) |
| G9 | Modi MS (MSK144, MSKMS, FSK441, JTMS, ISCAT, JT6M): barra di livello come MSHV con riferimento 0 dB a un livello corretto | FATTO rc4a (barra MS come MSHV con 0 dB di riferimento, AGC spento con popup e CAT) |
| G10 | FT8, FT4, Q65, JT65 (e PI4, WSPR, Echo): barretta verde/rossa di WSJT-X | FATTO (e' quella attuale) |
| G11 | Nei modi MS l'AGC va spento: aiuto con un popup e con il comando CAT (Hamlib RIG_LEVEL_AGC = OFF, TCI se il server lo accetta) | FATTO rc4a (Hamlib RIG_LEVEL_AGC = OFF dal popup, poi automatico a ogni passaggio a un modo MS; TCI: comando non documentato, resta il popup) |

| G9 | Bozzetto Main-comandi APPROVATO 29/11 23:44 (docs/bozzetti/Main-comandi-approvato.*), da applicare alla lettera: comandi di «Altri comandi» nella scheda del QSO sotto i Tx (Tx pari/1°, Blocca Freq Tx, Tx/Rx Hz, frecce, Rapporto; Auto Seq, CQ:, Genera messaggi standard, Log QSO, Cancella, Ignorare; CQ/73, BP, Menu'), Az/km con Ricerca e Aggiungi sotto DX; Stop tra i pulsanti grandi; volumi sulla riga dei pulsanti; finestra «Altri comandi» tolta | FATTO rc4f |
| G10 | Rapporto decodifiche nella testata Attivita' di banda: numero, consegna dopo la fine del periodo (e media), DT medio | FATTO rc4f |
| G11 | Orologio UTC in basso a destra con scarto dal server NTP (rosso oltre ±0,5 s; tasto destro = server, di serie pool.ntp.org) | FATTO rc4f |
| G12 | Filtro «Solo stazioni LoTW» sulla schermata principale; pallino LoTW in fondo alla riga, senza colore | FATTO rc4f |
| G13 | Carattere e stile YA-NEC (Inter, Fluent) ovunque: finestre di dialogo e finestra principale | FATTO rc4f |
| G14 | Barra del periodo rossa mentre si trasmette (verde nel mio periodo, grigia in ascolto) | FATTO rc4f |
| G15 | Popup di chiusura alla lettera con l'icona NBM (non il globo di WSJT-X) | FATTO rc4f |
| G16 | Finestra «Locatori e DXCC» come JTDX (bozzetto Locatori approvato 30/11 00:54): stazione, tendina Locatore/DXCC/Nominativo/Zone/Continente, colonne FT8 FT4 Altri Tot., righe verdi = quadrato nuovo sulla banda, viola = DXCC nuovo, banda in uso col bordo blu, «solo confermati (LoTW)» da LOTW_QSL_RCVD | FATTO rc4g |
| G17 | Watchdog TX sulla finestra principale (stesso valore delle Impostazioni) | FATTO rc4g |
| G18 | Pulsante Monitor verde (non giallo anche col salvataggio dei WAV) | FATTO rc4g |
| G19 | Bozzetto Istanze-compatte APPROVATO 6/12 (docs/bozzetti/Istanze-compatte-approvato.png e .html, «esatto»), da applicare ALLA LETTERA dopo le traduzioni (L2a, L2b, L4). Modello: due JTDX affiancati su uno schermo 1920x1080 (foto di IC8TEM 6/12 17:47). Vista › Compatta, scelta per istanza (-r <nome>): finestra principale di mezzo schermo (circa 950x640) e finestra Spettro separata sotto (circa 950x350), stesso colore dell'istanza. (1) Titolo «NBMODES · <istanza>» + banda · modo · «vista compatta», quadratino e striscia di 3 px sotto il titolo nel colore dell'istanza; stesso colore nella finestra Spettro e nella barra di Windows. (2) Una sola riga di comando: pulsante ☰ con dentro tutto il menu (File, Configurazione, Vista, Decodifica, Strumenti, Aiuto), frequenza grande, banda e modo a tendina (niente file di pillole), orologio UTC, «TX 15/45 · 1°/2°», barretta del livello, «● CAT <porta>» a destra. (3) Corpo: a sinistra Attivita' di banda con colonna Paese a destra (colori delle decodifiche di oggi); a destra colonna di circa 316 px con, dall'alto: RX 1500 Hz (3 righe), DX Call + Locatore con km, Tx1-Tx6 su due colonne con il prossimo evidenziato, 8 pulsanti su 2 righe (Abilita TX, Ferma TX, Monitor, Tune / Log QSO, Decodifica, Auto, Pulisci), scheda Multi Answer nello spazio che resta. (4) Multi Answer acceso: interruttore e stato «N/N slot · coda N · −x dB/slot», tabella slot (#, Nominativo, Hz, Passo, Prove con barretta verde/arancio), CODA (nominativo, dB, Hz, km, etichette nuovo DXCC / nuovo quadrato), riga dei comandi del mouse; RX 1500 Hz diventa «slot Multi Answer» con slot N e SMSG. Spento: solo interruttore e una riga di spiegazione. Impostazioni della MA nel ☰ › Decodifica › Multi Answer. (5) Fascia in basso: barra del periodo, «Ricezione», modo · profondita', numero di decodifiche, scheda audio. (6) Spettro: scala 500-3000 Hz, linee RX verde e TX rossa, tacche degli slot MA colorate con etichetta «N CALL · passo · prove», chi e' in coda tratteggiato grigio con «coda N · CALL»; riga sotto: Bin, Inizio, Media, Tavolozza, Guadagno, RX/TX. Tutto cio' che non e' nel bozzetto (pannelli Decodifica, Q65 Pile-up, Stato, file di pillole) resta fuori dalla vista compatta e raggiungibile dal ☰. La vista normale non cambia. Gestione istanze (docs/bozzetti/Istanze-proposta.*: finestra File › Istanze con conflitti di porta) NON approvata: non fa parte di G19. | NON ANCORA |
| L3 | Fox e Hound non si traducono mai (niente «volpe», «cane da caccia») | FATTO rc4f |
| X6 | Consegna rc4f lunedi' 30/11 ore 7:00 (funzioni FT8 immediate prima di T1) | VINCOLO |

## Richieste del 30/11 (giornata)
| # | Requisito | Stato |
|---|-----------|-------|
| W1 | Caccia W&P+ (dai fork di WSJT-Z: sq9fve/wsjt-z, SpudGunMan/WSJT-Zed, sblanchard/wsjt-z, alanmimms/WSJT-Z; W7PP/Fork vuoto): un pulsante accende/spegne Pounce, coda di priorita', Auto Call Next (nuovo DXCC/quadrato/banda, LoTW, SNR, continenti), prima chi mi riceve (PSKReporter), Auto CQ, Auto Answer, alternanza, limiti QSO, ascolto senza TX, RR73 rapido, stop per inattivita' (facoltativo) | BOZZETTO APPROVATO 30/11 20:29; FATTO in nbm-base (rc4o): pulsante «Caccia W&P+» con spia e ⚙ nella scheda QSO, riga di stato, finestra delle opzioni come il bozzetto, coda con Ctrl+doppio clic (▶ n a fine riga), 📶 per chi mi riceve, Pounce (8 chiamate, 3 senza), scelta del prossimo per nuovo DXCC / quadrato / banda con SNR, LoTW, continenti e priorita' PSKReporter, mai doppi sulla banda, Auto CQ N volte, Auto Answer, alternanza, limite QSO, ascolto senza TX, RR73 rapido, stop per inattivita'; ogni scelta nel registro (righe CACCIA). Da provare sul campo |
| W2 | Auto-sequenza come JTDX: seguire chi risponde poco dopo che ho cambiato chiamata | FATTO rc5f (se chi chiamo non risponde e risponde una stazione chiamata negli ultimi 2 minuti, l'auto-sequenza passa a lei; non segue chi manda 73/RR73; opzione nelle opzioni Multi Answer, accesa; righe W2 nel registro). Richiesto per il collaudo del 2/12 |
| U1 | Stati USA corretti con state_data.bin di JTDX | FATTO in nbm-base (rc4n): il file (qCompress di un QHash locatore -> stato) e' incluso; 92058 locatori a 6 caratteri con lo stato esatto e 696 quadrati a 4 caratteri, anche a cavallo («KS-MO») come JTDX; senza il file resta grid.dat |
| A5 | Messaggi DXpedition su due righe: anche la seconda riga con la stessa intestazione (ora, dB, DT, DF) | FATTO in nbm-base (rc4n) |
| A2 | Doppio clic che ricopia nominativo e locatore anche con il pallino LoTW; DXCC su ogni riga (anche rapporti) | FATTO rc4i |
| A3 | Registro dettagliato: caratteristiche del PC all'avvio, CPU/RAM per decodifica, righe per sistema, ogni decodifica per intero (RX), messaggi per me con esito dell'auto-sequenza, doppio clic | FATTO rc4i/rc4j |
| A4 | JTDX in parallelo nei collaudi, aperto in automatico senza CAT/PTT, confronto per periodo, ripristino alla chiusura | FATTO rc4j (da provare sul PC con JTDX) |
| R10 | Hamlib 5 facoltativo (compilazione separata «-h5»: IC-7610/IC-9700 in rete LAN) | FATTO rc4k-h5 (prova; Hamlib 5 non ancora pubblicata) |
| X7 | CI: libwinpthread 14.0.0.r757 di MSYS2 importa API di Windows 8: riportata alla versione compatibile con Windows 7 | FATTO (passo «Pin winpthreads») |
| X8 | Collaboratori l-papadopol e IZ0JNY con permesso Write su NBMODES-IC8TEM | IN ATTESA della conferma di accesso GitHub dell'utente |
| G19 | Orologio/periodo «come JTDX» (chiarito 1/12 07:38: orologio di JTDX, clic sinistro su una cifra della QRG la abbassa, destro la alza) | FATTO rc5d (orologio UTC grande, riquadro «TX 15/45», barra del periodo sotto) |
| G20 | Pulsante Cancella le decodifiche (1/12 07:30: c'era solo il tasto destro) e fumetti di spiegazione | FATTO rc5d (pulsante «Cancella» nella testata di Attivita' di banda e di Frequenza RX; fumetti su bande, Tx1-6, NB, filtri, decoder, spettro, display MS; nel registro l'elenco dei comandi ancora senza fumetto) |
| W3 | Caccia (1/12 08:44-08:49): «fuori dal proprio continente» al posto di «fuori Europa»; criterio «il piu' lontano»; rispondere a chi mi chiama; dopo l'RR73 il Pounce passava al CQ dopo 1 s | FATTO rc5d (continente dal mio nominativo; distanza dal mio locatore; chi risponde al mio CQ viene subito dopo la coda; RR73/73 tenuto per tutto il periodo) |
| L5 | Filtro del log di JTDX (1/12 08:14): «Usa il nominativo attuale» e «Filtra il log a partire da data/ora (AAAAMMGGHHMMSS)» | FATTO rc5d (Impostazioni › Generale, sotto i dati della stazione; STATION_CALLSIGN o OPERATOR; i QSO senza questi campi contano; test automatico) |
| D7 | Decodifiche dubbie (zip del 1/12, «NO ANTICIPA»): falsi a9 che coprono un segnale reale | FATTO rc5d: controllo di coerenza dopo ogni decodifica AP/suggerita (accordo dei toni sui 58 simboli dati, soglie per SNR 0,35/0,28/0,22); sui 184 WAV dello zip nessuna decodifica vera persa; NBM_APCHK=0 lo spegne, =2 lo traccia |

## Colori delle decodifiche (stile JTDX, bozzetto Colori)
| # | Requisito | Stato |
|---|-----------|-------|
| C1 | Il colore si applica SEMPRE all'intera riga, qualunque messaggio (CQ, rapporti, RRR, 73): ogni riga ha un colore | FATTO rc4a |
| C2 | Testo = tipo di messaggio (CQ nero, a me rosso grassetto, QSO del mio DX con altri grigio) | FATTO rc4a (a me rosso grassetto; righe del mio DX con altre stazioni in grigio) |
| C3 | Sfondo = cosa è nuovo, con varianti "sulla banda" | FATTO (rc3, preset NBMODES) |
| C4 | Priorità scelte dall'utente (ordine trascinabile) | FATTO (ordine in Impostazioni › Colori) |
| C5 | Impostazioni generali o per gruppi di bande: HF 1,8-30 MHz con 5 MHz; VHF 40/50/70/144; UHF 432/1296; Up 2,3 GHz e oltre con QO-100 | FATTO rc4a (Impostazioni › Colori › "Colori per": tutte le bande o HF/VHF/UHF/Up con colori e regole propri; Nuovo nel gruppo) |
| C6 | "Nuovo nel gruppo" come categoria | FATTO rc4a (DXCC, quadrato e nominativo nuovi nel gruppo di bande) |
| C7 | Già lavorato: predefinito sfondo verde JTDX (#00ff00 / scuro #00bf00) + barrato, modificabile (verde, barrato, sottolineato); poi Ricercato W&P, DXpedition, Decodifica incerta, Mia TX gialla | FATTO rc4a (gia' lavorato verde+barrato modificabile; Ricercato W&P e DXpedition da elenchi in Strumenti (nominativo, prefisso*, "entita'"); Decodifica incerta in grigio; Mia TX gialla) |
| C8 | Sottolineatura riservata a PSKReporter (gialla) | FATTO rc4a (PSKReporter in sola lettura ogni 5 min, ultimi 30 min; Vista › Già lavorato) |
| C9 | Segno LoTW a fine riga, facoltativo | FATTO rc4a (● a fine riga, Vista › Già lavorato, spento di serie) |
| C10 | Tavolozza come JTDX (valori predefiniti JTDX, chiari e _dark), modificabile dall'utente | FATTO rc4a (preset NBMODES chiaro e scuro con i valori JTDX, modificabili in Impostazioni › Colori) |
| C12 | Categoria Nuovo prefisso (JTDX: #00a040 / #50e090) e grassetto sulle novità come JTDX | FATTO rc4a (Nuovo prefisso WPX #00a040 / #50e090, grassetto sulle novità) |
| C11 | Chiamate dirette CQ EU/DX/POTA/SOTA/... riconosciute, etichette e azioni | FATTO rc4a (CQ continente/DX non per me in grigio con ⊘ e avviso al doppio clic; ▲ POTA/SOTA/WWFF/IOTA; ⚑ contest) |

## Radio, audio, TCI
| # | Requisito | Stato |
|---|-----------|-------|
| R1 | TCI con TCI-client1 e TCI-client2 | FATTO |
| R2 | Audio TCI misto come MSHV (RX e TX separati, senza riavvio) | FATTO (confermato il 28/11 con SunSDR) |
| R3 | Split Fake It e Rig; split acceso da ExpertSDR rispento | FATTO (rc2) |
| R4 | ALC coordinato col volume, misura ROS, blocco TX oltre ROS scelto (spento con transverter) | FATTO rc4a (ROS massimo 1,5/2,0/2,5/3,0 in Strumenti, controllo spento sulle bande col transverter; ALC letto via Hamlib e mostrato in Stato; oltre il 30 % Vol TX scende di 0,5 dB al secondo, disattivabile) |
| R5 | Offset transverter per ogni apparato, separati RX/TX | FATTO rc4a (colonna Offset TX in Impostazioni › Frequenze per ogni configurazione/apparato; vuota = come RX; vale con Split Operation Rig o Fake It; scheda QSO mostra RX e TX) |
| R6 | Elenco radio = WSJT-X + JTDX + MSHV; driver nativi MSHV / Icom LAN | FATTO IN PARTE 11/12 (voce 41, ramo `v41-radio`): Icom LAN era la voce 68. Impostazioni › Radio: accanto a ogni nome il motore (Hamlib, CAT nativo, Icom LAN, TCI, OmniRig, DX Lab, HRD); nomi di JTDX 159/160 e di Hamlib vecchi portati sulla voce giusta (all'avvio e nell'importazione), nomi di MSHV solo nell'importazione e non spuntati; nessun doppione, i nomi già salvati non cambiano. Tre radio nuove «Icom CI-V (native)», «Kenwood/Elecraft (native)», «Yaesu NEWCAT (native)»: CAT sulla seriale senza Hamlib, modello riconosciuto dalla radio, ritorno in RX riletto dalla radio, split solo «Simula». I sorgenti CAT di MSHV non sono nel progetto: i driver sono scritti di nuovo dai manuali CAT pubblici. Test `test_nbm_native_cat` (radio finte), `test_configuration_radio` (savedRigNamesReadUnchangedAndAliasesResolve, unifiedRigListHasNoDuplicatesAndShowsEngines). Mancano: FlexRadio/PowerSDR/Thetis, Ten-Tec, Alinco, Xiegu e le altre famiglie native di MSHV; nessuna famiglia nativa provata con una radio vera |
| R7 | Server rigctld e TCI verso altri programmi | FATTO rc4a (Strumenti: server rigctld su 127.0.0.1:4532, provato con rigctl -m 2 di Hamlib 4.7; server TCI 1.9 su ws://127.0.0.1:41001, provato con un client WebSocket: saluto, frequenza in lettura/scrittura, modo; PTT in sola lettura in entrambi) |
| R9 | IC-7610: decodifica di due bande insieme (Main e Sub, audio USB sinistro/destro o due flussi LAN). Scelta del 29/11: doppia decodifica in UNA sola finestra (due pannelli, due decoder) – opzione da tenere in conto, versione da decidere | IN PIANO |
| R8 | QMAP/MAP65 con IQ TCI (EME 10 GHz) | NEL PIANO (non subito) |

## Multi Answer (MSHV)
Pianificazione approvata da IC8TEM il 29/11: la sezione M va nella **rc5**, dopo l'approvazione del bozzetto M4, TRANNE l'opzione FT8 Activity (M3, M3b) che IC8TEM vuole nella **rc4** (29/11).

| # | Requisito | Stato |
|---|-----------|-------|
| M1 | Multi Answer Auto Seq Protocol di MSHV (risposta a piu' stazioni, TX Slots, messaggio composto SMSG come il Fox di WSJT-X, protocollo standard e non standard) – richiesto il 29/11 | PARZIALE rc5f: Decodifica › Multi Answer; coda di chi mi chiama (novita' poi il piu' lontano, il piu' forte o in ordine di arrivo), uno slot alla volta senza CQ in mezzo, prove per slot, salta i gia' lavorati, doppio clic = subito, Ctrl+clic = togli, tutto nel registro (righe MULTI ANSWER). 1.0.1: slot simultanei (fino a 5, segnali sommati a 60 Hz come il Fox) e SMSG "C1 RR73; C2 <MIO> rapporto"; da provare in aria il 2/12 |
| M2 | Con lo sblocco di MSHV-IC8TEM: casella "Unlock TX Slots" che toglie i limiti di LZ2HV (1 slot su sottobande HF, Q65, VHF EU, protocollo standard) – stesso comportamento di MSHV-IC8TEM | FATTO 1.0.1: casella Sblocca negli Opzioni Multi Answer; senza sblocco piu' slot solo in HF a oltre 4 kHz dalle frequenze standard; in VHF (>= 50 MHz), vicino alle frequenze standard e con FT8 Activity 1 slot (FT8 Activity sempre 1). Tacche degli slot e della coda sul waterfall (bozzetto 4 approvato 1/12 20:11) |
| M3 | Opzione "FT8 Activity del mercoledi'" (ft8activity.it): niente doppio slot in TX FT8/FT4, niente SMSG; annullamento fittizio del log alla data/ora della serata (gia' lavorato dalla serata) | FATTO rc4a (Strumenti › FT8 Activity del mercoledi': orario di inizio serata, gia' lavorato solo da allora, doppio slot e SMSG spenti) |
| M3b | All'attivazione dell'opzione FT8 Activity: verifica generale di CALL3.TXT (formato, doppioni, locatori, regole di LIVETROPOVHF) e avvio di TUTTI gli aggiornamenti: CSV LoTW, CALL3, ricerca G7VRD dei locatori mancanti, correzioni da cluster; esito in un riepilogo e nel log verboso | FATTO rc4a (verifica di CALL3.TXT, CSV LoTW, aggiornamento CALL3, G7VRD; riepilogo a video e nel log) |
| M4 | Bozzetto della finestra Multi Answer da approvare prima del codice | APPROVATO 1/12 10:32 (docs/bozzetti/MultiAnswer-proposta.*) |

## Bande
| # | Requisito | Stato |
|---|-----------|-------|
| B1 | Bande a dial singolo (voci semplici in FrequencyList.cpp). **60m (5 MHz)**: 5357 FT8/FT4 default — GIA' PRESENTE (riga 112). **8m (40 MHz)**: 40680 FT8 default, 40662 WSPR, 40680 FT4 — GIA' PRESENTE (commit 1/12, righe 320-323); IC8TEM: «solo quando attivata dal ministero, quindi inseriscila» → inserita come default. **4m (70 MHz)**: 70154 FT8 R1 default GIA' PRESENTE; MSK144 70230 R1 GIA' PRESENTE; **70194 FT4 R1 AGGIUNTO 3/12** (non-default, da EUROPEAN_SUGGESTED_FREQUENCIES). | FATTO (compilato dalla 1.2.2, 6b795ed4b; resta solo la prova in aria) |
| B2 | Coppie RX/TX crossband (RX e TX su bande diverse → serve meccanismo split/transverter separato, NON una voce di lista). **QO-100** (non-invertente, offset +8089,500 MHz): FT8 TX 2400,040 / RX 10489,540; FT4 TX 2400,044 / RX 10489,544. **RS-44** (invertente): up 145,935-995 / down 435,610-670. **160m Asia/Corea** (split): TX 1840 / RX 1908. Logging QO-100 → vedi V9. | FATTO 5/12 (da provare in aria): Strumenti › «Crossband RX/TX (satelliti, split)...» sceglie la coppia (spenta di serie). La coppia vale solo con il dial RX nella sua finestra (QO-100 10489,500-10490,000; RS-44 435,610-670; 160m 1905-1912 kHz): allora il dial TX = f(dial RX + XIT) va alla radio sul percorso TX dello split (Rig o Fake It), f = +valore (QO-100 -8089,5 MHz, 160m -68 kHz) o somma - x (RS-44, 581,605 MHz, salita in LSB: serve Modo «Nessuno»). Offset di transverter/upconverter/LNB = quelli per banda di Impostazioni › Frequenze (RX sulla banda di discesa, TX su quella di salita, R5); correzione RX per coppia (deriva LNB) col meccanismo del Doppler. Sotto la frequenza «⇄ TX ... MHz» (arancione se la TX sarebbe rifiutata). TX solo dal solito Abilita TX/Tune; rifiutata (registro + riquadro rosso) senza split, con la radio non sul dial TX calcolato o in attesa di recupero, salita fuori trasponder, RS-44 col modo via CAT; anche a PTT gia' premuto. Doppler della Luna (Astro) e «CQ su frequenza di chiamata» spenti finche' la coppia e' attiva. Test: test_nbm_crossband. |

## Errori, log, avvio
| # | Requisito | Stato |
|---|-----------|-------|
| E1 | Log verboso in ogni versione di collaudo | FATTO |
| E2 | Errori scheda audio / COM / CAT anche in un riquadro di testo nella finestra principale | FATTO (rc3) |
| E3 | Quel riquadro tradotto in tutte le lingue | FATTO rc4a (IT/EN; le altre lingue con L2) |
| E4 | Log vuoto all'installazione; popup iniziale: importazione QLog/Log4OM (sola lettura, ADIF di riserva), impostazioni generali, scheda audio mancante | FATTO rc4a (popup di primo avvio con importazione QLog/Log4OM/ADIF in sola lettura, impostazioni generali, avviso scheda audio) |
| E5 | Già lavorato da lettura diretta ADIF, annullamento fittizio per la serata FT8 Activity | FATTO rc4a (gia' lavorato dal log ADIF; FT8 Activity con orario di inizio serata, log non modificato) |

## Distribuzione
| # | Requisito | Stato |
|---|-----------|-------|
| X2 | rc4a intermedia entro le 20:30 del 29/11 con cio' che e' pronto, poi la rc4 completa | IN CORSO |
| X5 | Consegne fissate il 29/11: rc4a domenica 29/11 ore 16:30; prossima consegna lunedi' 30/11 ore 18:30; consegna della rete neurale (N1, N2) martedi' 1/12 ore 13:30; altre consegne mercoledi' 2/12 ore 13:30 e giovedi' 3/12 ore 18:30 (contenuto da fissare) | VINCOLO |
| X3 | Test di collaudo automatici che partono con l'installazione/primo avvio e scrivono nel log verboso (audio, CAT/TCI, decoder su WAV di prova, cartelle, rete) | FATTO rc4a (test di collaudo al primo avvio di ogni versione e da Aiuto: righe COLLAUDO nel log verboso) |
| X4 | Il log verboso resta integro e attivo com'e' fino alla versione definitiva | VINCOLO |
| X1 | Bozza della release su GitHub creata dal workflow: i collaboratori devono poter scaricare l installer | FATTO (rc3, dopo Workflow permissions = Read and write) |

## Lingue
| # | Requisito | Stato |
|---|-----------|-------|
| L1 | IT/EN complete; testi NBM come sorgenti tr() in inglese | FATTO rc4a (testi NBM con sorgente inglese; italiano 2380 messaggi; restano in inglese solo messaggi interni dei test) |
| L2 | Traduzioni nelle lingue di YA-NEC (1/12 09:25; prima erano 24 lingue di WSJT-X): it en de fr es pt pt-br nl sv nb da is et lv lt pl cs hu ro el ru uk tr af ar he ur hi bn id tl zh zh-tw th ja ko sk (37, con le scritture da destra a sinistra di arabo, ebraico e urdu) | NON ANCORA |
| L2b | Brevi, FATTE il 11/12 (voce 177, ex 119 di RIPRENDERE §6): voci nuove dall'ultimo giro tradotte in tutte le lingue (233 in 19 lingue, 77 nelle 15 nuove, 3 in italiano), contesto alle voci «senza contesto», 77 voci fuse separate; verifica avversaria per lingua (152 correzioni) | FATTO nel ramo `v177-traduzioni` (non unito): xmllint e lrelease senza errori, 0 unfinished; prove `test_l10n_loader`, `test_displaytext`. Restano i ~2390 testi originali di WSJT-X nelle 15 lingue nuove (voce 177b) e il dubbio «1st (odd)» (177a) |
| C14 | Colore che resta (1/12 12:10): se una stazione ha preso un colore per una condizione (es. nuovo quadrato), le sue righe successive senza locatore lo mantengono; locatore dal database | FATTO rc5f (locatore dalla memoria: prima quello sentito in aria in questa sessione, poi CALL3.TXT) |
| C15 | Locatori cambiati imparati dalle decodifiche e tenuti aggiornati in CALL3.TXT (1/12 12:10, rete neurale richiesta) | FATTO 5/12: neurone con le prove (periodi, minuti, incerte, segnaposto, SNR; voci a mano e del cluster intoccabili, sempre almeno 3 periodi in 2 minuti diversi, 2 se in CALL3 c'e' un segnaposto), ogni caso nel registro (righe LOCATORI). Ogni caso resta in attesa di esito: torna il locatore di CALL3 = errore, torna il nuovo un altro giorno (almeno 20 ore dopo) = giusto, e il cambio resta sorvegliato 30 giorni; ogni esito sposta un poco i pesi (un errore pesa 4 volte), righe «LOCATORI rete» nel registro, file C15-rete-locatori.txt. Pesi imparati in uso dopo 40 esiti, e solo per essere piu' severi (un locatore sovrascritto a torto e' peggio di uno mancato) |
| L6 | Utenti LoTW per data (1/12 12:15): chi ha l'ultimo caricamento prima di una data scelta non conta come utente LoTW | FATTO rc5f (Impostazioni › Registro e LoTW: «oppure caricato dal» + data) |
| L4 | Riscrittura completa del manuale in tutte le lingue di L2 (1/12 09:25) | NON ANCORA |
| G21 | Meno colori (1/12 09:24, «arlecchino eccessivo»): colori solo per le cose da lavorare | FATTO rc5e (colori solo sulle righe CQ, 73 e di chi mi chiama; «nuovo nominativo» spento; gia' lavorato senza sfondo, solo barrato; si riattiva in Impostazioni › Notifiche) |

## Decoder e modi
| # | Requisito | Stato |
|---|-----------|-------|
| D1 | Q65: correzioni 1-7 dalla revisione del 28/11 | FATTO rc4a (correzioni 1-7; simulazioni: piu' decodifiche con spread largo, nessuna falsa) |
| D2 | FT8 recupero drift (MadModem) | FATTO rc4a (metodo MadModem nel decoder FT8: da 144 MHz, solo se il DX o un segnale vicino a RX non e' decodificato; ricerca sui sincronismi, de-chirp, LDPC+CRC normali; righe con "d". Simulazioni: drift 1,0 Hz/s 1->10/10, 1,8 Hz/s 0->10/10, -1,5 Hz/s a -20 dB 0->9/10, nessuna decodifica falsa in piu', +0,07 s). 5/12 drift ampio: drift massimo a scelta nella scheda Decodifica (±2..±6 Hz/s, NBM/DriftMax, predefinito ±5, passato al decoder in nbm_drift.cfg; finestra di frequenza, passi di drift e tempo massimo della ricerca crescono col valore; a ±2 tutto come prima). Simulazioni 10 file per caso: ±3 Hz/s a -20 dB 0->10/10 (±2 -> ±5), ±4 0->10/10, ±5 0->10/10, -4 Hz/s 0->9/10; nessuna decodifica "d" falsa su 240 file di solo rumore e 60 di banda affollata (a ±2 invece una falsa su un segnale a +3 Hz/s fuori campo); tempo del recupero per periodo nel caso peggiore 0,13 s a ±2, 0,22 s a ±5 (i7-7700) |
| D3 | Q65 Pile-up da MSHV-IC8TEM | FATTO rc4a: menu Decodifica › Q65 Pile-up, elenco chiamanti nella scheda Q65 (clic = chiama, # = ti ha copiato, FTOL multiplo) |
| D4 | NB2 con e senza, AP storico, decoder SD MSHV, superldpc Decodium | PARZIALE rc4a: NB2 "con e senza" FT8 (impulsi 0/10 → 10/10 in simulazione, nessun falso), AP storico = hint JTDX; decoder SD MSHV e superldpc Decodium da verificare |
| D5 | Modi MSKMS, FSK441, JTMS, ISCAT, JT6M | FATTO per 2/12 (MSKMS escluso): ricezione e trasmissione di JTMS, FSK441, FSK315, ISCAT-A/B, JT6M con i decoder e i generatori di MSHV (LZ2HV) dentro NBMODES; il modo scelto nel display MS vale in RX e TX; righe in Attivita' di banda e in ALL.TXT col nome del modo; collaudo automatico andata/ritorno dei 6 modi (nbm_ms_txgen_roundtrip) e test del Modulator. MSKMS (MSK144 con rapporti in dB dei modi MS, MSHV) fatto il 29/11 sera in RX e TX, collaudo andata/ritorno OK |
| D6 | Modi tolti: FST4, FST4W, JT4, QRA64, JTTY e JT9 (29/11) – niente nella fascia Modo ne' nei menu | FATTO rc4a (FST4, FST4W, JT4, JTTY, JT9 nascosti da fascia Modo e menu; QRA64; JT9 salvato torna a FT8) |
| D12 | Q65 dallo studio dei documenti (`studi/PROPOSTE-Q65.md`, 10/12 sera). IC8TEM: «Q4 te l'ho detto io, e lo devi fare. Q1 Q2 Q5 Q7 sono d'accordo. Q3 mi serve per il pileup mode, Q12 mi interessa (Q12 lo estendi anche al JT65)» | DA FARE: voci 190 (Q7 sequenza EME), 191 (Q5 PC lenti), 192 (Q12 DT sospetto EME, anche JT65), 193 (Q1 preimpostazioni per uso), 194 (Q2 RAM a 120/300 s), 195 (Q4 Multiple FTOL), 196 (Q3 coda Pile-up). Q10 (fusione dei bin e fading nel menu) da spiegare meglio; Q6, Q8, Q9, Q11, Q13, Q14 non scelte |
| D9 | FT8 in tre tempi (1/12 20:20, FATTO 1.0.1 con D8: Decodifica › Fase tardiva FT8, accesa; il decoder della beta8 a una passata rilegge lo stesso audio in un processo separato dopo la finale; righe «L» dopo il filtro anti-falsi (formato + ALLCALL7/CALL3 + nominativi sentiti nell'ultima ora), niente auto-sequenza ne' PSK Reporter; regolatore: salta se la finale ha superato 3,5 s, se la tardiva precedente e' ancora in corso o se dura oltre 10 s; righe FASE TARDIVA nel registro. Misura sui 350 periodi: +3,9% di righe (1,9 per periodo), 193 scartate dal filtro. Richiesta originale: PRIORITA' per la prossima compilazione): 1) decodifiche anticipate a ~11,8 e ~13,5 s come oggi, per vedere subito i forti e preparare la risposta; 2) decodifica finale a ~14,7 s come oggi, entro i 4 s utili, per l'auto-sequenza; 3) NUOVA fase in piu' facoltativa (idea di JTDX_CONTEST, +24% FT8 nella prova sui 66 periodi): continua sullo stesso audio completo durante il periodo successivo, su un thread separato, senza togliere tempo alle fasi 1 e 2; righe marcate come «tardive», filtro anti-falsi (formato + database + storico) attivo solo su quelle; si accende solo se il PC ha margine (governatore del carico), spenta sui PC lenti; tutto nel registro verboso. Verificare nel sorgente beta8 i tempi reali delle passate (nzhsym) | FATTO (1.0.1 95baf80d6, 1.0.3 f0789a166, 1.0.4 7b2e37416 anche FT4): 95%, resta la prova in aria |

## Prestazioni e varie
| # | Requisito | Stato |
|---|-----------|-------|
| P1 | Sonda GPU in processo separato (-50 MB) | FATTO rc4a (nbmodes --nbm-gpu-probe in un processo figlio; il driver OpenGL entra nel programma solo se il waterfall usa la GPU; ripiego nel processo se la sonda non risponde) |
| P2 | ALL.TXT mensile, conservazione WAV 3/7/14/30 giorni, finestre memorizzate per famiglia di modi | FATTO rc4a (ALL.TXT diviso per mese di serie, aaaa-mm-ALL.TXT, e «Cancella ALL.TXT» cancella il file in uso; File › Conserva i WAV salvati: per sempre, 3, 7, 14, 30 giorni, di serie per sempre; spettro, display MS, astro ed eco aperti/chiusi e posizione memorizzati per famiglia FT, MS, EME, WSPR) |
| P3 | Niente spot RBN; credenziali nel portachiavi; API SDRplay mai inclusa; VB-CABLE solo link | VINCOLI SEMPRE VALIDI |

## Rete neurale (richiesta del 29/11, consegna martedi' 1/12 ore 13:30)
| # | Requisito | Stato |
|---|-----------|-------|
| N1 | Rete neurale piccola (solo CPU) che riconosce i ping nel display MS (meteora, aereo, scintilla, portante) e sceglie da sola le zone da ridecodificare; da accendere/spegnere, mai al posto del decoder | IN CORSO per 1/12: prima versione funzionante (casella «Auto (rete neurale)» nel display MS, rete 12-24-5 su periodi simulati: meteore 75%, scintille 93%, portanti 90%); da migliorare e misurare prima/dopo Misura 30/11 sera (60 periodi MSK144 simulati, 30 s, meteore/aerei/scintille/portanti, bench nbm_msk144_bench con zona): decodifica Deep del periodo intero 46/60 (48/60 con ZAP+NB2) in 686 s di CPU; solo le zone scelte dalla rete (meteora/aereo) 39/60 (40/60) in 9 s, cioe' l'85% delle decodifiche con l'1,3% della CPU; tutte le zone tranne le portanti 41/60 (42/60) in 50 s. I periodi mancanti avevano ping sotto la soglia di 4 dB della segmentazione: con 3 dB 41/60 (42), con 2 dB 43/60 (44/60 con ZAP+NB2) in 13-17 s, cioe' il 93% delle decodifiche con il 2% della CPU; nel programma la rete ora usa 2 dB e fino a 12 zone per periodo. Seconda rete (30/11 sera, richiesta di IC8TEM): impara se una zona si decodifica (200 periodi simulati, 3123 zone provate nel decoder, rete 20-16-1); il periodo si taglia a 1,5 dB, le zone si ordinano per probabilita' e si provano le prime 4: 48/60 decodificati con ZAP+NB2, uguale alla decodifica Deep del periodo intero (48/60), in 30 s invece di 686 s. |
| N2 | Rete neurale per il filtro delle false decodifiche (SNR, errori corretti, DT, nominativo in CALL3, locatore plausibile, distanza); prima della consegna, prova su WAV con numeri prima/dopo; si tiene solo se migliora | PRIMA VERSIONE 30/11 sera (nbm-base): rete 21-8-1 su CPU (widgets/NbmFalseDecode, strumenti in tools/n2). Addestrata su 400 periodi FT8 simulati (8-35 stazioni di CALL3 per periodo, SNR -25..-3) + 200 periodi di solo rumore, decodificati con jt9 Deep: 4467 vere, 51 false. Prova incrociata 5 parti: false riconosciute 50/51, vere perse 1/4467 (una regola semplice sulle cifre ne perdeva 1632). Mai giudicati: messaggi per me, DXpedition «RR73;», portatili «/», testo libero normale. Colori › Decodifiche dubbie: mostra / grigie con ⚠ (predefinito) / nascondi; ogni riga dubbia nel registro «N2 DUBBIA». Da confermare sul campo con JTDX in parallelo prima di renderla piu' severa. 30/11 21:01 IC8TEM: in aria le righe grigie erano troppe e, controllate, buone: regola tolta dallo schermo (rc4p); la rete scrive solo nel registro («N2 DUBBIA») per riaddestrarla sui dati veri |
| N5 | (accettata 30/11) N2 per i modi MS di MSHV (FSK441, FSK315, JTMS, ISCAT, JT6M): rete che stima le righe false, riaddestrata su periodi simulati con i generatori e i decoder di MSHV; segna, non cancella; misura prima/dopo | IN CORSO 30/11 sera: strumenti nbm_ms_gen e nbm_ms_ndecode, 600 periodi FSK441 (meta' solo rumore) |
| N6 | (accettata 30/11) T2/T3: rete leggera che guarda lo spettro di ogni canale dell'ascolto a banda larga prima di decodificarlo e da' la precedenza a quelli con segnale FT8/FT4/FT2 | FATTO 1.0.4 (7b2e37416, NbmWideWatch): 90%, resta la prova con l'SDR |

## Lista delle cose da fare (richiesta del 29/11, in ordine di priorita')
| # | Requisito | Stato |
|---|-----------|-------|
| T1 | IN CIMA: ulteriore snellimento dell'uso delle risorse (RAM, CPU), preservando la qualita' delle decodifiche (misure prima/dopo sugli stessi WAV) | 30/11 pomeriggio (rc4k): trovato e tolto lo spreco piu' grosso della GUI: il Detector nasceva con il periodo massimo (1800 s) e il primo azzeramento rendeva residenti tutti i 43 MB del buffer audio; ora si azzera solo fin dove l'audio e' arrivato. Misura sullo stesso profilo (Linux, Xvfb, 25 s dall'avvio): GUI 203 -> 163 MB, CPU a riposo invariata 1,2%; decoder invariato (FT8 Deep sul WAV 210703_133430: 21 decodifiche, 1,9 s CPU, prima e dopo). Il resto del decoder (~50 MB) e' la memoria condivisa e i buffer temporanei di sync8. Precedente: IN CORSO per il 30/11: Aiuto › Risorse (RAM in uso, impegnata, CPU per processo) e righe RISORSE nel log verboso ogni 5 minuti per misurare sul PC vero; misure di partenza: GUI ~1% CPU a riposo, 135-185 MB; decoder FT8 ~65 MB, ~1 s CPU in Deep con 40 stazioni; 29/11 sera: canalizzatore I/Q 12 volte piu' veloce (2 canali a 192 kS/s ~1% di un core); decoder MSHV con sotto-decoder solo per il modo usato (FSK441: 14 MB invece di 104 MB) |
| T2 | Ascolto FT8 a banda larga (wideband) con SunSDR, SDRplay, Thetis e simili, per scoprire dove lavorano le spedizioni in FT8, FT4, FT2 in HF | PARZIALE (29/11 sera, nbm-base 3f9345d): Strumenti > Ascolto a banda larga HF: elenco di frequenze (FT8 standard e F/H), un canale I/Q per frequenza, decoder FT8/FT4 di MSHV in fila, tabella con DXCC nuovo evidenziato, doppio clic = QSY. FT2 c'e' gia' (MSHV, periodo 3,75 s). 30/11 sera: «Segmento intero» riempie l'elenco con un canale ogni 2,8 kHz su tutto il segmento digitale della banda (40-10 m), per scoprire le spedizioni fuori frequenza; la riga di stato dice quanti periodi il PC non riesce a decodificare in tempo. Manca la segnalazione al cluster/mappa (lo spot al cluster solo a mano, con conferma) |
| T3 | Per l'HF, super sistema di segnalazione DX con l'ascolto contemporaneo di modi diversi (FT8, FT4, FT2); prima valutare quanta RAM e risorse chiedono i tre modi a intervalli diversi, dopo gli snellimenti di T1 | MISURA FATTA 5/12 (sezione «T3 – misura»): la RAM non e' un limite (+40-70 MB), la CPU cresce di circa 2% dei 2 core logici per canale FT8 o FT4 e 4,4% per canale FT2, e la decodifica va su un solo thread; su un PC vecchio al massimo circa 8 canali FT8, 8 FT4, 4 FT2 (o un misto equivalente). Trovato e corretto il blocco per sempre dell'ascolto a banda larga (19090bba2). Ascolto contemporaneo FATTO 5/12 (8c5ed22f1 + 2e34cf32e): modi FT8+FT4 e FT8+FT4+FT2 nella finestra o per frequenza; FT8+FT4 conta 2 per canale (PC vecchio: 4 canali) |

## Scaletta delle consegne (proposta del 29/11)
| Consegna | Contenuto |
|----------|-----------|
| lun 30/11 18:30 | T1 snellimento, primo giro (misure RAM/CPU prima/dopo sugli stessi WAV); ZAP portanti e NB2 per MSK144 nel display MS |
| mar 1/12 13:30 | N1 riconoscimento dei ping, N2 filtro false decodifiche (reti piccole su CPU, prova prima/dopo) |
| mer 2/12 13:30 | Modi MS da MSHV nel display MS: FSK441, JTMS, ISCAT, JT6M (ricezione e trasmissione) |
| gio 3/12 18:30 | Sorgente SDR: S1 SDRplay/RSP1, S2 TCI I/Q, S5 ExtIO con I/Q dell'IC-7610 (anticipata); T2 ascolto FT8/FT4/FT2 a banda larga in HF per le spedizioni, popup 7 doppio ascolto SDR + radio |
| ven 4/12 13:30 | Doppio ascolto MSK144 (144.360) + FSK441 (144.370, indicata dall'utente) dall'RSP1 (SDRplay) sull'uscita del transverter: due canali dallo stesso flusso IQ, due decoder in parallelo, due display MS; la trasmissione resta una sola (radio) nel modo della stazione chiamata. Dipende da mer 2/12 (FSK441) e gio 3/12 (sorgente SDR) |
| dopo | popup 9 SDRangel (spostato per fare posto all'ExtIO dell'IC-7610), T3 segnalazione DX multimodo (dopo le misure di T1), decoder SD di MSHV, popup 3 LIVETROPOVHF, B1/B2 (frequenze da chiarire), rc6 Multi Answer |

## Sorgenti SDR (richiesta del 29/11: inserire tutte le estensioni)
| # | Requisito | Stato |
|---|-----------|-------|
| S1 | SDRplay API diretta (RSP1 e famiglia RSP); l'API non si include nell'installer, solo il collegamento al sito SDRplay | FATTO rc4b (29/11 sera): API SDRplay 3.x caricata a runtime (non inclusa), primo RSP, IF zero, decimazione, LNA/riduzione/AGC dal dialogo File > Sorgente SDR; da provare sull'RSP1 reale |
| S2 | TCI con flusso I/Q (ExpertSDR/SunSDR e compatibili), oltre all'audio gia' presente | FATTO rc4b: connessione TCI propria, iq_samplerate/iq_start, centro dai messaggi dds; provato con un finto server TCI |
| S3 | SoapySDR: RTL-SDR, Airspy, HackRF, LimeSDR, PlutoSDR e gli altri moduli Soapy | NON ANCORA – dopo 4/12 |
| S4 | Librerie dirette dove servono: librtlsdr, libairspy / libairspyhf (Airspy HF+), libhackrf, LimeSuite, libiio (PlutoSDR), UHD (USRP) | NON ANCORA – dopo 4/12 |
| S5 | ExtIO (Windows, DLL di HDSDR), compresa l'uscita I/Q dell'IC-7610 con la DLL Icom (non inclusa nell'installer); anticipata su richiesta del 29/11. Valutare anche la lettura diretta della porta [USB 2] dell'IC-7610 con il driver FTDI D3XX del pacchetto Icom (senza ExtIO, anche su Linux) e l'IC-7760, come fa VKVSkimmer di F5VKV | FATTO rc4b (ExtIO Windows, formati 16/24/32 bit e float, SetHWLO per risintonizzare); da provare con la DLL Icom dell'IC-7610; D3XX diretto e IC-7760 dopo |
| S6 | Protocollo OpenHPSDR 1 e 2 (ANAN, Hermes-Lite 2) senza passare da Thetis | NON ANCORA – dopo 4/12 |
| S7 | Sorgenti di rete: rtl_tcp, SpyServer (Airspy), KiwiSDR (websocket, anche per l'ascolto remoto delle spedizioni), API REST di SDRangel (popup 9) | rtl_tcp FATTO 5/12: sorgente «rtl_tcp» in File › Sorgente SDR, indirizzo e opzioni nel campo «File o DLL» (vuoto = 127.0.0.1:1234 con guadagno automatico; es. «192.168.1.20:1234 gain=30 ppm=-2 agc=0 direct=2»); frequenza di campionamento portata a un valore accettato dalla chiavetta (240000 per 48-192 kHz, 960000 per 384-768 kHz, 0,9-2,4 MS/s cosi' com'e'); connessione in un thread proprio, riconnessione da sola, dati oltre 0,5 s di ritardo scartati (l'FT8 vuole l'orario giusto); provato senza chiavetta con un finto server (test_nbm_rtltcp: comandi, tono, nuova frequenza, riconnessione); da provare con una chiavetta vera. Nell'elenco Sorgente compare come «rtl_tcp»: la descrizione si aggiunge in nbmSdrDialog (mainwindow_nbmlayout.cpp). SpyServer e KiwiSDR NON ANCORA |
| S8 | Decisione 29/11: gli SDR comandabili direttamente li serve NBMODES, gli altri si comandano con SDRangel; scritto in README, Informazioni su, dialogo Sorgente SDR e note delle versioni. Censimento degli apparecchi (soprattutto solo ricezione) che possono fare da canale secondario (richiesta del 29/11): docs/CENSIMENTO-RICEVITORI.md; S8b ponte a 32 bit per le ExtIO (NBMODES e' a 64 bit, le ExtIO per HDSDR quasi tutte a 32 bit); SDRangel via API come ponte per i dispositivi che supporta (non carica le ExtIO) | IN CORSO: censimento scritto il 29/11; IC-7610 diretto (D3XX) fatto in nbm-base |
| T4 | Idee da VKVSkimmer di F5VKV (29/11): controllo dei nominativi con cty.dat e Super Check Partial oltre a CALL3 (per T3 e N2); decoder neurale con un secondo parere classico (come DeepCW + Viterbi, per N1/N2); cluster telnet locale con le segnalazioni di T3 per N1MM, DXLog, QLog. Niente invio alla RBN | CHIUSA 5/12: resoconto letto, chiusa 5/12: nessuna innovazione da VKVSkimmer per NBMODES (decisione IC8TEM), niente codice |

## Note di lavoro per mercoledi' 2/12 (modi MS da MSHV)
- Decoder in MSHV-IC8TEM 34 (`src/HvDecoderMs`): decoderfsk441.cpp, decoderjtms.cpp, decoderiscat.cpp, decoder6m.cpp, con l'aiuto comune di decoderms.cpp (classe DecoderMs, Qt, pthread; FFT propria, FFTW non usata).
- Generatori TX in `src/HvMsPlayer/libsound` (genmesage_ms.cpp, HvGenMsk).
- Piano: libreria statica "mshvms" dentro NBMODES con solo i file MS, decoder in un thread, righe nel display MS e in Attivita' di banda; TX dal generatore MSHV.
- 29/11 sera, prova di fattibilita': con -std=gnu++11 e -D_LINUX_ tutti i 28 file di HvDecoderMs, dei generatori e di HvPackUnpackMsg si compilano senza errori (anche fuori da MSHV); con moc e un piccolo programma di prova mancano solo: genpom.cpp, HvTxW/hvqthloc.cpp, days/tmoonsub (HvAstroDataW), gen_pulse_gfsk e FFTW in doppia precisione (libfftw3). Nessuna riscrittura dei decoder.
- 29/11 18:00: sorgenti copiati in `mshv/` (con COPYING di MSHV e crediti); FFTW di sistema in doppia precisione, funzioni astronomiche estratte senza la finestra. Collegamento completo riuscito: un DecoderMs si crea e si distrugge. Pesa 117 MB (buffer di tutti i modi): in NBMODES va creato solo quando si passa a un modo MS di MSHV e liberato all'uscita (T1).

## Note del 29/11 sera (rc4b)

- Doppio ascolto (ven 4/12) gia' funzionante nella rc4b: secondo canale dallo stesso I/Q (File > Sorgente SDR >
  Doppio ascolto: frequenza e modo), decoder di MSHV, secondo display MS, righe in Attivita' di banda e ALL.TXT con
  modo e frequenza propri, senza comandare la TX. Anche con la radio come ricevitore principale e l'SDR solo per
  il secondo canale.
- Popup 7 del bozzetto e' un'altra cosa: la STESSA frequenza da due fonti (SDR + radio), decodifiche unite con
  S, R o S+R, carico doppio, riga "Doppio ascolto SDR + radio" nel menu Decodifica. Da fare per mer 2/12:
  secondo canale agganciato alla frequenza della radio + unione delle decodifiche (stesso messaggio entro
  +-1 s e +-10 Hz = S+R). Per FT8/FT4/Q65 il secondo decoder puo' essere quello di MSHV (DecoderMs: FT8 id 11,
  FT4 id 13, Q65 14-..): stessa strada per T2 (ascolto HF a banda larga, piu' fette dallo stesso I/Q).
- Canalizzatore I/Q: 2 canali a 192 kS/s circa 1% di un core (tabella polifase); a 2 MS/s lo stadio FIR
  intero pesa di piu': per T1 valutare un decimatore a meta' banda in cascata.
- MSHV DecoderMs occupa ~117 MB per istanza: con doppio ascolto e display MS in un modo MSHV sono due istanze.
  Per T1 valutare di ridurre i buffer statici (STATIC_DAT_COUNT 12000*130) per i soli modi MS.

- 30/11 07:32: IC-7300, audio TX insieme al PTT CONFERMATO dall'utente sul campo (rc4e e successive).
- 30/11 08:00 misura T1 di partenza (rc4g, Windows, i5 9a gen., FT8 40 m in ricezione): nbmodes.exe 212,5 MB e 4% CPU, nbmodes-decoder.exe 70,8 MB e 0% CPU fra un periodo e l'altro.

## Rotella sulla frequenza ed EME (richiesta del 2/12 07:43: funzioni di MSHV-IC8TEM da avere anche in NBMODES)
Funzioni gia' fatte in MSHV-IC8TEM e chieste in pubblico a LZ2HV o su Moon-Net: IC8TEM le assegna anche a NBMODES.
Versione proposta: la prossima dopo la 1.0.6 (la 1.0.4 e' uscita il 2/12 alle 8:00 senza queste voci; da confermare da IC8TEM). Da riportare nell'elenco in cima al prossimo aggiornamento dello stato.
Stato del codice verificato il 2/12 sul commit f0789a1 (1.0.3).

| # | Requisito | Stato |
|---|-----------|-------|
| F1 | Rotella del mouse sulla frequenza (QRG) come MSHV-IC8TEM 2.76.7-ic8tem.37. Origine: richiesta pubblica di DK5EW a LZ2HV (gruppo MSHV, #5530, 10/10/2025, senza risposta). Comportamento: funziona appena il mouse e' sopra la frequenza, senza clic prima; sopra una cifra la rotella alza o abbassa quella cifra (coerente con i clic di G19), altrove +/-1 kHz a scatto con i Hz che restano; passi di 120 sommati (rotelle ad alta risoluzione e touchpad mandano frazioni); la frequenza nuova si vede subito e va alla radio 150 ms dopo l'ultimo scatto, solo la frequenza (il modo non si tocca); per 2 s la frequenza letta dalla radio non sovrascrive quella mostrata, cosi' gli scatti rapidi si sommano; niente durante la trasmissione; senza radio cambia solo la frequenza del programma; con il Doppler tracking acceso sposta la frequenza di sked, come una frequenza scritta. Ogni cambio nel registro dettagliato | FATTO in nbm-base (1.1.2, da pubblicare): la rotella agisce appena il mouse e' sopra la QRG, senza clic prima; sopra una cifra cambia quella cifra (stesso peso dei clic G19), altrove +/-1 kHz; niente in trasmissione; i 120 per scatto si sommano (rotelle hi-res e touchpad); la frequenza nuova si vede subito e va alla radio una sola volta 150 ms dopo l'ultimo scatto con requestNominalFrequencyChange (il Doppler la tratta come una frequenza scritta); ogni cambio nel registro. Non tocca il percorso di lettura dalla radio. 5% = prova in aria con rotella e touchpad |
| F2 | Doppler tracking EME con gli stessi risultati di MSHV-IC8TEM. Origine: richieste su Moon-Net di SM7FWZ (ottobre 2025, tracking Doppler con MSHV) e F2CT (26/4/2026, Q65D, CFOM ed eco). Formule di MSHV-IC8TEM (D = Doppler di andata me-Luna-DX, E = Doppler della mia eco): Full Doppler RX = Sked + D, TX = Sked - D; Own Echo RX = Sked + E, TX = Sked; CFOM RX = Sked + E/2, TX = Sked - E/2; On DX Echo RX = Sked + D, TX = Sked + eco del DX (fissata all'inizio) - D; Call DX: Sked = RX attuale - D, poi come On DX Echo. Collaudo automatico senza radio che calcola RX e TX per ogni metodo, per una data e due locatori fissi, e li confronta con quelli di MSHV-IC8TEM | DA VERIFICARE. I metodi ci sono gia' dalla base WSJT-X (finestra Astro: Full Doppler to DX Grid, Own Echo, Constant frequency on Moon, On DX Echo, Call DX, None); manca il confronto dei numeri |
| F3 | Tx Shift della finestra Astro (CFOM con frequenze di trasmissione e ricezione diverse) fino a +/-999,999 MHz a passi di 1 kHz come MSHV-IC8TEM; minimo richiesto +/-100 MHz (in 10 GHz lo shift del bandplan arriva a circa 82 MHz; in 13 cm i giapponesi stanno oltre 2425 MHz contro 2320). Con lo shift acceso va mostrata la frequenza di trasmissione vera | NON ANCORA. Oggi sbibShift va da -30 a +30 MHz a passi di 1 MHz (QSpinBox intero) e con lo shift acceso la frequenza TX mostra «N/A Tx Shift!» |
| F4 | Echo e Q65-60D (Q65D) per l'EME, come chiesto da F2CT: eco con CFOM e Q65-60D nel collaudo automatico (eco simulata, WAV Q65-60D) e prova in aria | PRESENTI dalla base WSJT-X (modo Echo con il suo grafico, pulsante 60D); manca il collaudo automatico |

## Base comune da VU2CPL (approvata da IC8TEM il 2/12: gruppi A, B e D)
Modifiche viste nei port di VU2CPL (Manoj Kumar R): MSHV per macOS (github.com/vu2cpl/mshv-macos-port, GPLv3) e
JTDX-VU (github.com/vu2cpl/jtdx-vu, JTDX per macOS, Windows e Raspberry). IC8TEM le vuole di base in tutti i suoi
programmi. Crediti a VU2CPL nel README, nel wiki e nell'About per ogni voce ripresa, dicendo se e' un'idea o codice.
Il gruppo C (TX tardiva solo nel primo quinto del periodo, spia del modo della radio, cambio banda che spegne gli
automatismi, «ignora» e «ferma e metti in coda») NON e' stato approvato il 2/12: non riproporlo.
Versioni da assegnare. Stato verificato il 2/12 sul commit f0789a1 (1.0.3). Stessi codici V in MSHV-IC8TEM.

**A. Base comune**
| # | Requisito | Stato |
|---|-----------|-------|
| V1 | Impostazioni che non perdono le chiavi che non conoscono: chi riscrive un file di impostazioni conserva le voci che non sa leggere (versione piu' vecchia o piu' nuova, due copie che condividono un file) | DA VERIFICARE: QSettings di WSJT-X le conserva gia'; controllare i file propri NBM che si riscrivono interi |
| V2 | Controllo degli aggiornamenti come quello di VU2CPL, dentro l'aggiornamento silenzioso U2: se GitHub non risponde tace e riprova dopo un'ora; versioni in ordine anche con rc o collaudo (rc1 < rc2 < finale, 1.0.3 < 1.0.4 < 1.0.10); le compilazioni di sviluppo non controllano da sole; una finestra aperta dal controllo automatico non ruba la tastiera e non ha pulsante predefinito (Invio non installa) | DA CONFRONTARE con widgets/NbmUpdater.cpp (primo controllo a 90 s, poi a intervalli) |
| V3 | Versione esatta, con il numero di collaudo o la rc, nel titolo della finestra e nell'About, per sapere sempre quale versione gira | FATTO in nbm-base (1.1.2, da pubblicare): il titolo della finestra ora riporta anche la marca della build (ufficiale / di prova / modificata, con «#<numero CI>» sulle build della CI) oltre alla versione e alla base WSJT-X 3.3.0-beta8; l'About gia' dalla 1.1.1 |
| V4 | Errori di rete (UDP verso i log, PSK Reporter, cluster, TCI, rigctld) nel riquadro Stato con l'ora dell'ultimo invio riuscito e un pulsante Riconnetti, mai un popup a ogni invio; indirizzi e porte controllati quando si finisce di scriverli (editingFinished), non a ogni tasto | NON ANCORA |
| V5 | Riconnessione automatica ogni 5 s (CAT di rete, TCI, cluster) con TX fermata, messaggio di stato e ritorno all'ultima frequenza; controllo dell'audio ricevuto: 10 s senza audio (trasmissione esclusa) -> lo richiede una volta, poi lo segnala. 2/12 08:32 IC8TEM: il controllo dell'audio della **scheda audio** (non solo TCI) va fatto in NBMODES; in MSHV-IC8TEM .39 c'e' solo quello del TCI (audio_stop + audio_start dopo 10 s, avviso dopo 20 s) e la riconnessione ogni 5 s delle radio di rete | NON ANCORA |
| V6 | Schermi piccoli: Impostazioni e finestre di dialogo che stanno in 1366x768 e scorrono; la rotella cambia caselle numeriche e tendine solo dopo un clic sul campo (scorrendo la pagina non si cambia niente per sbaglio) | DA VERIFICARE (c'e' il test wheelEventsScrollThePage) |
| V7 | Righe nuove di serie (frequenze, bande, modi) aggiunte una volta sola agli elenchi gia' personalizzati, senza rimettere quelle che l'utente ha cancellato. 2/12 08:32 IC8TEM: assegnata a NBMODES (in MSHV-IC8TEM non si fa) | NON ANCORA |

**B. Log e DXCC**
| # | Requisito | Stato |
|---|-----------|-------|
| V8 | Club Log: scarico dello stato DXCC (tutti i log dell'utente su Club Log) e avvisi per ATNO, nuova banda, nuova banda+modo, con notifica sul desktop e su Telegram (bot e chat dell'utente; chiave API di Club Log e token Telegram nel portachiavi del sistema) | FATTA in parte (9/12 `v34-atno`: avvisi dal log locale; 11/12 `v34b-clublog-dxcc`: stato DXCC da Club Log e Telegram). Manca «nuova banda+modo» |
| V9 | QO-100 nel log come lo vuole LoTW: FREQ e BAND = salita (2400 MHz, 13cm), FREQ_RX e BAND_RX = discesa (10489 MHz, 3cm), PROP_MODE SAT, SAT_NAME QO-100; nuova banda, avvisi e colori calcolati sulla salita (13cm), non sulla discesa | FATTO 5/12 con B2 (da provare in aria): con la coppia crossband attiva il QSO va nel log con FREQ/BAND della salita, FREQ_RX/BAND_RX della discesa, PROP_MODE SAT e SAT_NAME (finestra Log QSO gia' compilata, modificabile; dopo il QSO tornano i valori di prima); gia' lavorati, nuova banda, stato/prefisso per banda e colori per banda calcolati sulla banda di salita (LogBook::alert_band). Senza crossband nessun cambiamento (niente BAND_RX). |
| V10 | Zone «*» di cty.dat (solo WAE: IT9, IG9, IH9, GM/s, 4U1V...) contate come il loro DXCC (Italia ecc.) per «nuovo DXCC», avvisi e colori | PROBABILMENTE GIA' COSI' (AD1CCty separa le viste DXCC e WAE): aggiungere un test con IT9, IG9 e IH9 |
| V11 | Niente doppio log automatico: lo stesso nominativo, banda e modo entro 10 minuti si registra una volta sola (chi non ha sentito l'RR73 e ripete R+rapporto); il pulsante Log QSO registra sempre | PARZIALE (solo nella Caccia W1) |

**D. TCI e radio**
| # | Requisito | Stato |
|---|-----------|-------|
| V12 | TCI robusto come in JTDX-VU: riconnessione automatica ogni 5 s quando il programma SDR si chiude o riparte (TX fermata, messaggio); audio di trasmissione di nuovo attivo dopo la riconnessione; attesa del programma SDR ancora in avvio; un cambio di frequenza rifiutato dal programma SDR non fa cadere il collegamento; Fake It: l'eco della frequenza TX all'inizio della trasmissione non va presa come nuova frequenza RX (la frequenza scivolava verso l'alto); il cursore TX mostra la potenza del programma SDR e la cambia solo quando lo si muove | NON ANCORA (Transceiver/TCITransceiver.cpp: onDisconnected segna solo «disconnesso») |
| V13 | FlexRadio VITA-49 senza SmartSDR (pannello Flex, antenne per banda, accordatore, piu' copie sulla stessa radio) | ESCLUSO finche' IC8TEM non lo chiede (in MSHV-IC8TEM c'e' gia' da LZ2HV 2.76.7) |

## Vista compatta per due istanze (6/12, chat NBMODES-MINIMAL)

- 6/12 IC8TEM: «dopo le traduzioni prima del commit 37 inserisci il commit della finestra minimale». Bozzetto
  Istanze-compatte-proposta: due NBMODES affiancati su 1920x1080, ciascuno col suo spettro sotto.
- Vista › Compatta: una riga di comandi (☰ con tutti i menu, tendine banda e modo al posto delle pillole, frequenza,
  ora UTC, periodo TX, livello audio, stato CAT); Attività di banda a sinistra a tutta altezza; colonna destra stretta
  con RX, comandi e Multi Answer (spento = riquadro piccolo con l'interruttore). Pannelli Decodifica, Pile-up, Stato e
  pillole spariscono ma restano raggiungibili da ☰. Impostazioni MA in ☰ › Accessori › FT8/FT4.
- Colore per istanza (titolo, bordo in alto, spettro, barra delle applicazioni) e tacche degli slot sullo spettro.
- La gestione istanze (Istanze-proposta: File › Istanze… con avvisi di conflitto) NON e' approvata (G19).
- 6/12 (scelte di Claude, da confermare a vista): la vista è una scelta salvata (NBM/Layout/Compact) con scorciatoia
  Ctrl+Maiusc+P; il ☰ si apre anche con Ctrl+Maiusc+M; colore automatico dal nome dato con -r (Vista › Colore
  dell'istanza… per sceglierlo); la disposizione «banda» vale solo nella vista compatta e all'uscita torna quella
  salvata; in WSPR la colonna delle schede resta. Cosa manca: docs/COMMIT-MANCANTI.md, «Vista compatta: cosa manca».

## Numero di versione (6/12 sera)

- 6/12 20:53 IC8TEM: «potrai gia' chiamare 1.4.x». Le compilazioni da qui sono 1.4.0, 1.4.1... (workflow di collaudo
  e manuale aggiornati; lo script di compilazione sul PC passa -DNBM_VERSION=1.4.x).

## Pillola EME e modi per regolamento (7/12 notte)

- Voce 17: la pillola «EME» sta in fondo alla fascia dei modi, in un gruppo suo (le pillole delle bande sono i
  pulsanti di WSJT-X). Accesa: solo Q65 e JT65, aircraft scatter spento; spenta: torna tutto com'era.
- Voce 16 (scelta di Claude, da confermare): durante la FT8 Activity un modo fuori regolamento su 144/432 dà solo un
  **avviso** (barra di stato e registro), la TX **non** viene fermata. A fine orario l'estratto ADIF della serata va in
  `FT8Activity_<data>.adi` nella cartella dei dati; il log vero si legge soltanto.

## Vista compatta: carattere e pillole (7/12 pomeriggio)

- IC8TEM: «metti di default nella versione compatta il carattere ms shell dlg». Nella vista compatta il carattere
  dell'interfaccia è `NBM/Layout/CompactFont` (di serie MS Shell Dlg 2, 8 punti); fuori dalla vista compatta resta
  quello delle Impostazioni.
- IC8TEM: «riformula le pillole». Sugli schermi piccoli le pillole delle finestre di dialogo (Filtri) erano tagliate
  a metà (max-height 17 px dei pulsanti dei dialoghi con l'imbottitura 3 px delle pillole): regola propria per
  `QDialog QPushButton[nbmPill]`.

## Importazione da JTDX: scheda Notifications (7/12)

- IC8TEM: «nell'importazione delle opzioni da jtdx devi studiare pure come si importano i colori della linguetta
  notifications» (con il suo JTDX.ini per il confronto, letto solo dalla copia).
- Colori: serie chiara (`colorX`) o scura (`colorX_dark`) secondo il tema di NBMODES; CQ e MyCall come colore del
  testo, Tx e le novità come sfondo, «già lavorato» e «altri messaggi standard» nelle chiavi NBM. Scelte: controlla,
  per banda, per modo, bip, stile del già lavorato, marcatori. Il profilo `JTDX_contest\...` non si legge.
- Tutto finisce nella scheda Notifiche già compilata: si salva con OK, Annulla scarta.

## Impostazioni di serie (7/12)

- IC8TEM: «vedo più semplice l'uso del file jtdx.ini come sintesi … revisionare il file ini, che poi diviene
  operativo quando si installa una versione nuova»; «tutto quello che memorizzi come dati»; «anche chi aggiorna
  da file vecchi».
- File `defaults/nbmodes-defaults.ini` (dentro il programma), leggibile e commentato, revisione numerata. Si
  applica una volta per revisione: copia dell'ini, voci mai cambiate dall'operatore oppure obbligatorie («!»),
  elenco mostrato una volta. Revisione 1: colori (due serie) e scelte della scheda Notifiche dal JTDX.ini di
  IC8TEM, tutte obbligatorie (valgono anche per chi aggiorna).
- Da fare nelle revisioni dopo: le altre impostazioni lette all'avvio dai controlli (filtri, menu): vanno
  applicate prima della lettura delle impostazioni, se no l'uscita del programma le riscrive.

## Righe di decodifica in stile JTDX (7/12)

- IC8TEM: «la stampa delle decodifiche non deve essere secondo lo stile di wsjtx, ma secondo lo stile di jtdx».
- FT8, FT4, Q65, JT65, FST4: un solo spazio fra dB e DT (col DT negativo resta uno spazio prima del segno meno) e
  dopo il segno del modo; dopo il messaggio, in colonna, un carattere di controllo con lo sfondo del colore della
  notifica e dentro il pallino LoTW; poi il paese DXCC e la sigla a priori (a1..a9, q, d, (L)).
- La riga resta leggibile dal doppio clic e dal menu del tasto destro: si rimettono gli spazi tolti
  (proprieta' del blocco) prima della lettura a colonne fisse.

## Decoder da JTDX 2.2.160 rc9 e finestra Log (7/12 sera)
- JTDX e' GPL come NBMODES: il codice si puo' copiare (sorgente pubblico del 2022; le aggiunte della rc9 non sono pubblicate).
- FT8: compensazione AGC (AGCc) e DT center automatico fatti (34e6fdc) ma vanno nella versione DOPO la 1.4.1.
- Da fare e compilare (senza pubblicare): decoder FT4 di JTDX (OSD4, AGC, scarto false decodifiche) col
  benchmark contro il FT4 attuale; passate SWL separate; avviso dei blocchi audio persi.
- Azzeramento fittizio del log: deve valere «soprattutto» anche per il «gia' lavorato».
- Finestra Log: aggiungere l'invio a Club Log, LoTW ed eQSL.

## Correzioni dopo la 1.4.1 e versione 1.4.2 (8/12 mattina)
- Righe FT8: «serve ritornare ad uno spazio in più per tenere conto del DT negativo» (lo spazio fra dB e DT resta
  sempre), «riaccorciare lo spazio tra il testo della decodifica ed il pallino» (22 caratteri di messaggio), «manca la
  visualizzazione dei colori» (novita' nel carattere col pallino anche senza «colora ogni riga»). Prova:
  test_nbm_jtdx_line `sameColumnWithNegativeDt`. CQ di EP2AES bianco: giusto (Iran sui 30 m gia' lavorato, «nuovo
  nominativo su banda» spento di serie).
- Vista normale: «correggi alla lettera» la riga dei volumi va in colonna a destra di Tx1-Tx6.
- Vista compatta, bozzetto v4 approvato: pulsanti 2x3 al posto di frequenza/orologio doppi, Tx1-Tx6 stretti (spazio
  inutile), volumi in colonna; «Filtri» accanto a «TX 00/30»: clic accende/spegne («no il contrario»), tasto destro
  apre la finestra, «accompagna con un fumetto».
- Voci 20, 22, 26, 28, 49 compilate su richiesta («compila il commit 28», «anche 20 22 26», «compila i commit 17 e
  49»; la 17 era gia' nella 1.4.0).
- «pubblica ... anche le distribuzioni linux»: scelta «Nuova 1.4.2 con le correzioni», senza l'AGC (dopo).
- Filtri (8/12): «la finestra dei filtri proveniente da wsjt-x la puoi abbandonare»; bozzetto approvato della finestra
  unica (parole chiave, «solo per W&P», «oggi e ieri», definizioni dei territori nella finestra NBMODES); «metti in testa
  ai commit per prossima versione» -> COMMIT-MANCANTI voce 65.
- Righe colorate (8/12): «bisogna colorare tutto il rigo»: la novita' (DXCC, quadrato, prefisso, nominativo) di una
  riga non CQ/73 colora lo sfondo dell'intera riga, con o senza «colora ogni riga» e anche con «segno altri messaggi
  standard» acceso (niente piu' segno a fine riga). Prova: test_displaytext `otherStandardColorsWholeLine`.
- Domande FT8 (8/12, 09:00): AGC di JTDX «Nella 1.4.2»; fase tardiva che trova la risposta del DX a TX iniziata:
  «Cambiare la TX in aria» (voce 0, entro meta' periodo); blocchi audio persi (voce 55): «Decodifica lo stesso» (con
  avviso a video); frequenza TX automatica (voce 3): «No, la scelgo io» -> voce 3 chiusa.
- Info nominativo (8/12): «questo mi viene chiesto, ed il codice lo trovi da wsjt-z. trovami un modo per renderlo
  opzionale da vedere a schermo» -> «Finestra a parte»; vista compatta: «Fumetto sul nominativo»; fonte: «Tutti e due»
  (QRZ.com XML con abbonamento, altrimenti HamQTH). Voce 66.
- CALL3 (8/12): «esistono altre fonti per aggiornare call3? grid_data.bin viene adoperata?» (si', terza fonte). Poi i log ADIF
  ita144/ita50/ita432: «estrai i locatori da qua e procedi all'aggiornamento. metterai fissi nel database call3 questi» ->
  `defaults/call3-fissi.txt` (2.231 nominativi, locatore dell'ultimo QSO, 6 caratteri se nello stesso quadrato), blocco
  «// [NBMODES-FISSI]» di CALL3.TXT sotto le voci a mano e sopra cluster e fonti; vhf.csv mandato da IC8TEM come ultima
  fonte (voce 21, solo univoci). CALL3.TXT si riscrive una volta al primo avvio della versione nuova.
- CALL3 (8/12, seguito): «tutti i dati che ti sto mettendo adesso li traduci ed aggiorni il call3 che ti porti nelle
  installazioni. non voglio altri files testuali. solo call3.txt». Il CALL3.TXT installato (1.324.009 nominativi) nasce dal
  CALL3.TXT di LIVETROPOVHF del 4/12 mandato da IC8TEM, con il blocco // [NBMODES-FISSI] (2.231 locatori dei log ADIF),
  vhf.csv (13.806 nuovi univoci) e il call3.txt di JTDX/UA3DJY (1.179 nuovi). Niente altri file: l'aggiornamento prende i
  locatori fissi e le voci in piu' dal CALL3.TXT installato. Corretto il riconoscimento dei segnaposto di LIVETROPOVHF
  (con la spiegazione dopo il segnaposto il file precedente si perdeva).
- DM4X (8/12): «da https://github.com/ic8tem/liVETROPOVHF/ ti prendi la routine di aggiornamento dei locatori. puoi inserire
  anche il cluster dm4x come ulteriore login per le sottolineature gialle. mi raccomando allunga i tempi di timeout. da li puoi
  ricavare aggiornamenti per il call3». Secondo collegamento cluster a dm4x.ddns.net:8500 (login nominativo-7), acceso con la
  sottolineatura PSKReporter: chi mi spotta e' sottolineato subito per 30 minuti; il locatore a 6 caratteri dichiarato da chi
  spotta corregge CALL3.TXT (regola CallDb.SetCluster di LIVETROPOVHF, niente centri LL/MM). Collegamento atteso 60 s, nuovi
  tentativi da 60 s; download delle fonti di CALL3 fino a 5 minuti ciascuna.
- Attivita' del mercoledi' (8/12): «il locatore giusto lo ricavi prima dalle decodifiche, poi dalla chat on4kst (se l'utente ti
  connette), poi da pskreporter, poi dal cluster dm4x. tutto viene confrontato». `nbm::LocatorVote`: ultimo locatore per
  fonte e nominativo (decodifiche sicure, utenti ON4KST, receiverLocator di PSKReporter, spot DM4X); con FT8 Activity acceso
  il locatore del QSO e' quello della fonte piu' alta (6 caratteri da una fonte piu' bassa dello stesso quadrato); confronto
  nel registro («FT8 Activity, locatore ...»). Nessun processo esterno necessario. Prova test_nbm_locator_vote.
- FT8 Activity, estratto e orario (8/12, «tutto questo va nella 1.4.2»): nel popup di chiusura, se l'attivita' e' accesa,
  casella «Vuoi l'estratto ADIF del log da inviare?» (accesa di serie): si sceglie dove salvarlo e si apre; senza chiusura,
  a fine orario un popup con la stessa domanda (una volta per serata, controllo anche ogni minuto senza decodifiche).
  Opzioni: giorno e orario in UTC (di serie mercoledi' 17:00-21:00 UTC), testo fisso che consiglia sempre mercoledi'
  17:00-21:00 UTC, pulsante per tornarci; «ferma da sola a fine orario» facoltativo. L'estratto non si scrive piu' da solo
  nella cartella dei dati.
- Linux (8/12): «arch64 linux non mi serve più» -> dalle prossime versioni solo il pacchetto x86_64 (Arch, Manjaro, EndeavourOS); la bozza 1.4.2 resta com'e'.
- Tx pari (8/12): «tx pari non ne ho più bisogno in qualsiasi versione, perché rendi abilitato a questo servizio il bottone
  tx 00/30 15/45; in msk144 e fsk441 il bottone indica 1st/odd o 2nd/even (a prescindere dalle traduzioni)».
- Display MS (8/12): niente spettrogramma del ping selezionato; controllo del livello solo per la riga bianca (alzare e
  abbassare); niente pannello «Decodifiche dei ping». Nel menu Vista «Grafico veloce» si chiama «Display meteor scatter».
- Collaudo (8/12, 1.4.2): MSK144 a 50,280 MHz favorevole.
- Versione 1.5.0 (8/12): «Disposizione MSHV» a finestra singola come MSHV-IC8TEM con i colori di adesso, scelta in Vista
  accanto a normale e compatta (bozzetto `docs/bozzetti/MSHV-approvato.*`); controllo LAN delle radio Icom preso da
  MSHV-IC8TEM.
- Menu a tendina (8/12): «se vuoi revisionare i menù a tendina per tutte le versioni, puoi procedere: mi fai un excel con
  le proposte» -> `docs/Menu-proposte-2026-12-08.xlsx`; si applicano solo le proposte con «Sì».
- Bozzetti (8/12): «salva i bozzetti» -> ogni bozzetto mostrato va salvato in `docs/bozzetti/` (html + png).
- Chat KST (8/12): sintesi di KstApp, DXLOG_KSTChat, kst4contest, colrdx, kst2you -> bozzetto; IC8TEM: «io vorrei
  applicare questo bozzetto, con l'evidenziazione arancione dei messaggi verso di me, ed una sintesi più stretta delle
  righe» (`docs/bozzetti/KST-approvato.*`, voce 72).
- MSK144 (8/12): «la stazione decodificata dl5wp non viene più mostrata nella finestra principale ... questo non lo voglio.
  se incontra un ping lo deve decodificare all'istante con il sistema mshv e wsjtx e poi stampare la decodifica. poi non
  mi sta indicando con quale motore lo decodifica» (voce 74).
- Log verboso (8/12): «tronca il log verboso a 1 giorno quello attuale, e gli altri li metti a riposo. nel menù file
  metti una opzione per la formazione del log verboso» (voce 75).

Brevi, FATTE il 10/12 sera (voce 145, ramo `v145-filtri-ms`), segnalazione di IC8TEM («l'esclusione dei filtri, ad esempio DL, OK, HB9 ecc., credo che non funzioni in MSK: da me le stazioni passano comunque»):
- la finestra Filtri, quando e' accesa, nei modi MS esclude i paesi (DXCC si'/no) anche in MSK144, solo dalla vista (Attivita' di banda), come in FT8;
- passano sempre le righe per me e del DX in corso, le righe dubbie (voce 74), le righe tardive e i modi a caratteri (FSK441/JTMS/ISCAT/JT6M);
- continenti, quadrati e «solo nuovi» nei modi MS restano spenti (decisione dell'8/12, voce 74);
- un prefisso scritto vale per il suo paese anche se non e' il prefisso principale di cty.dat («HB9» -> Svizzera); le voci ambigue (VK9, KH, IT9) si ignorano e lo dice il registro verboso.
Prova: test_nbm_decode_filter (prefixLikeEntries, excludesCountriesByWrittenPrefix, onlyCountriesByWrittenPrefix, countriesOnlyInMsModes).

Brevi, FATTE il 10/12 sera (voci 153 e 154, ramo `v153-assistenza-pota`), IC8TEM: «ok apri sessione e compila» (due idee prese da AetherSDR di KK7GWY, GPLv3: solo l'idea, non il codice):
- voce 153, Aiuto › Crea pacchetto per l'assistenza… (anche `--support-bundle`, che lo crea ed esce senza toccare registro, .ini e blocco dell'istanza): un .zip sul Desktop (o nella cartella scelta) con data e ora UTC nel nome, con il registro verboso (attuale e ultimi 2 giorni a riposo, con un limite di peso), la configurazione .ini senza password, chiavi API, token, e-mail e altri segreti (lista di parole nel nome della chiave, piu' e-mail e «key=» nei valori), NBMODES-verbose.cfg e un testo con versione, commit, Windows, CPU, RAM, schermi, audio, radio e porte; niente ADIF, WAV, ALL.TXT; prima di crearlo mostra l'elenco; zip a mano che si apre anche con Esplora risorse di Windows 7; il registro verboso non scrive piu' password, chiavi API, utenti ed e-mail (righe OPZIONE, elenco all'avvio, seme OTP) e nei registri vecchi si tolgono quando si crea il pacchetto;
- voce 154, finestra del cluster: pulsante «POTA» (spento di serie) per gli attivatori di api.pota.app, letti ogni 90 s solo con la finestra aperta e POTA acceso; righe verdi con «POTA» come spotter; stessi filtri di banda, modo e «solo nuovi»; pulsante «HF» per le bande 160-10 m; il doppio clic su uno spot CW/SSB fa solo QSY e nominativo, senza TX automatica.
Prova: test_nbm_support_bundle (secretKeys, redactIni, scrubText, zipContents), test_nbm_pota (parseSample, badInput, bandsAndModes), prova a vista in --test-mode, revisione avversaria.
Brevi, FATTE il 10/12 sera (voce 147, ramo `v147-parametri`), IU5HIU tramite IC8TEM: «un parametro che forza il setup», «uno che tipo --display che gli fa dire dove prende i vari cfg di setup», «--force-setup e --view-cfg tipo», «e anche un --help», «e --version», «i soliti minimali di tutti i sw»:
- --help e --version c'erano gia';
- --force-setup riapre la finestra del primo avvio (import di QSO e impostazioni, Impostazioni) una volta sola: non si ripresenta al cambio di configurazione ne' dopo l'aggiornamento automatico; non cancella niente;
- --view-cfg mostra istanza, configurazione, file .ini, cartella dati, log ADIF (anche se scelto dall'operatore), registro verboso, cartella WAV, cartella temporanea e del programma, poi esce; solo lettura: si ferma prima del registro, di MultiSettings e del blocco dell'istanza, funziona con NBMODES gia' aperto (anche in aria), con --rig-name mostra l'altra istanza, -c <nome> non cambia la configurazione, un'istanza mai avviata e' segnalata e non viene creata.
Prova: a vista in --test-mode (finestra letta con UI Automation), revisione avversaria (4 difetti confermati e corretti).
Brevi, FATTE il 10/12 sera (voci 146 e 148, rami `v146-jt6m-rapporti` e `v148-jt6m`), richiesta di IC8TEM («commit in urgenza, jt6m rapporti come fsk441»; nella foto in JT6M Tx2 era «IV3KKW IC8TEM +02»):
- JT6M usa i messaggi IARU in testo libero di FSK441 («IV3KKW IC8TEM 26», «R26», «RRR», «73», «CQ IC8TEM»), il rapporto automatico dai ping e la stessa auto-sequenza; nel log ADIF il modo e' JT6M; il periodo T/R proprio (voce 110) resta solo di FSK441 (voce 146);
- MSHV in JT6M da' la durata del ping come larghezza in secondi (colonna 2), letta come 0: il rapporto restava sempre «26». Ora durata = larghezza*1000 (e' la somma dei pezzi del periodo, come in MSHV: con piu' ping separati esce piu' lunga); la riga mediata («* N», larghezza 0) non entra nel rapporto (voce 148);
- IC8TEM: «voglio prove di miglioramento del jt6m» (ALL.TXT di MSHV e di NBMODES del 10/12 19:16-20:09, stessa radio): nominativi letti in 41 periodi solo da MSHV, 5 solo da NBMODES, 12 da entrambi. NBMODES dava una riga di 15 s di caratteri a caso a 55-93 dB, MSHV i pezzi veri a 0-44 dB. Causa: decoder6m (come decode6m di WSJT6) dipende dal livello dell'audio. Ora in JT6M il rumore si porta a un livello fisso prima di MSHV (`NbmJt6mLevel.hpp`); banco offline nbm_ms_gen + nbm_ms_ndecode: righe da 15 s sparite, nominativi uguali, dB come MSHV; corretto anche un overflow in dtrim di MSHV che a quel livello azzerava il primo secondo (voce 148);
- i dB di JT6M (scala di MSHV dopo la normalizzazione) usano le soglie 5/11/15 dB del rapporto FSK441 di MSHV (forza 6/7/8/9) (voce 148);
- TX JT6M: i caratteri che gen6m non conosce («+», «-» scritti a mano) si tolgono prima della TX, prima uscivano come il carattere precedente (voce 148);
- cambio a meta' QSO fra JT6M e un altro modo MS: se il rapporto non e' ancora partito, i ping del modo prima si azzerano (scale diverse); FSK441 <-> MSK144 li tiene (voce 148).
- IC8TEM: «ma possiamo correggere il salvataggio dei wave a 5sec?»: i WAV «solo i ping» passano da 2 s (0,5 prima + 1,5 dopo la decodifica) a 5 s (1 + 4), e al bordo del periodo la finestra si sposta per restare di 5 s; i 53 WAV JT6M del 10/12 21:27-21:33 erano da 2,01 s e decoder6m ne vuole almeno 3,9 (voce 148).
- IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»: messaggi IARU in testo libero, rapporto dai ping, stessa auto-sequenza anche in ISCAT (A e B) e MSKMS; il periodo T/R della voce 110 resta solo FSK441. MshvEngine leggeva le righe ISCAT con le colonne di FSK441 (durata = dB, dB = tempo): ora dB = colonna 2, tempo 3, DF 4, durata = tempo analizzato (colonna 10). MSKMS (MSK144 v1 di MSHV, 72 bit come JT65) ha durata in ms e dB come FSK441 e il rapporto con le soglie di GetStandardRPT di MSHV (0,5/1/5 s, 5/11/15 dB: 640 ms 20 dB -> 39 come MSHV); ISCAT forza -6/-2/+1 dB. Nessun livello fisso: dB di ISCAT e MSKMS uguali col guadagno da 0,1 a 30. TX ISCAT: caratteri fuori da 0-9 A-Z spazio / . ? - tolti. ADIF: ISCAT e MSK144 (ISCAT-B e MSKMS non sono modi ADIF). Prove: test_nbm_fsk441_seq reportMskms e reportIscat, andata e ritorno dei messaggi IARU con nbm_ms_txgen_prova, demo NBM_FSK441_DEMO_MODE=ISCAT («IC8TEM IV3KKW 26», 4500 ms 0 dB -> Tx2 «IV3KKW IC8TEM 28») e =MSKMS (840 ms 8 dB -> «IV3KKW IC8TEM 37»). Revisione: il DF delle righe MSK144/MSKMS con «^» o «$» nell'ultima colonna veniva letto 0 (voce 148).
- IC8TEM (11/12): «per i modi MSKMS JT6M ISCAT JTMS prendi da MSHV il sistema delle macro», «porti anche la finestra delle macro ... una finestra diversa dalle impostazioni generali, con un bottone macro», «in JT65 mi devi permettere A B C ed i messaggi short». FATTE l'11/12 (voce 148): Strumenti › Macro MS e pulsante «Macro» accanto a «Genera messaggi std» (acceso in MSK144), la finestra Macros di MSHV: regione IARU 1/2/3, tipo rapporto / locatore / RSQ e numero progressivo, 7 macro per JTMS/FSK441/ISCAT/JT6M e 7 per MSKMS (il gruppo MSK di MSHV), segnaposto %M %T %R %G4 %G6 %QRG %N %O %H %SO %SH come DecodeMacros di MSHV, TX RSQ (di serie 599), numero progressivo (sale a ogni QSO registrato) e QRG (vuota = kHz della radio). Di serie le macro di MSHV per la Regione 1 col rapporto: Tx2 «K1ABC IC8TEM 26 26», Tx4 «RRRR RRRR IC8TEM», Tx5 «73 IC8TEM». La Tx7 di MSHV resta nella finestra (sei righe Tx). In MSHV i modi FSK/JTMS/ISCAT/JT6M non hanno auto-sequenza: resta quella di NBMODES, che ora segue anche locatori («RR JN70»), RSQ a 3 cifre e RR73. JTMS come FSK441 (rapporto con le soglie di MSHV 0,5/1/5 s e 5/11/15 dB, alfabeto TX). JT65: A/B/C e messaggi short anche senza «Abilita funzioni VHF/UHF/Microonde» (JT65A senza short = come prima; B, C o short = JT65 VHF di WSJT-X, `nbmJt65Vhf`). Q65 e MSK144 a 77 bit non usano ancora le macro. Locatori solo col tipo locatore e RSQ solo col tipo contest; RR73 vale RRR + 73. Prove: test_nbm_fsk441_seq 33/33 (macroDefaultsAsMshv, macroExpand, macroFieldsByKind, macroRegion1QsoFollows, macroGridQsoFollows, macroContestQsoFollows, macroMskmsRr73). Revisione avversaria: corretti JT65 B/C riportato ad A all'avvio e dopo OK nelle Impostazioni, locatore della chiamata preso per rapporto (saltava il Tx2), numero progressivo che saliva anche con log annullato (ora in acceptQSO), nominativi come DL75AB letti come locatori. Niente installatore per voce (regola dell'11/12): entra nella 1.9.0.
Prova: test_nbm_fsk441_seq (reportJt6m, jt6mLevel), test_nbm_ping_wav; banco offline nbm_ms_ndecode con NBM_NORM=1; a vista NBM_TEST_GUI=1 NBM_FSK441_DEMO=IV3KKW NBM_FSK441_DEMO_MODE=JT6M.

Brevi, FATTE l'11/12 (voce 61 annullata), IC8TEM: «la voce che chiede qt6 la cancelli»:
- la voce 61 «Portare NBMODES a Qt6» esce da COMMIT-MANCANTI (Parte D, annullata): Qt6 non gira su Windows 7 e gli utenti hanno PC vecchi; NBMODES resta su Qt 5.15, anche su Linux (Qt 5.15 portata nel pacchetto);
- i commit Qt6 su `origin/cloud-dev` restano dove sono.
Prova: nessuna (solo documenti).
Brevi, FATTE il 11/12 (voce 150, ramo `v150-fsk441-accum`), richiesta di IC8TEM («ok apri una nuova sessione e compila»): due idee di FSK441-PLUS (GW4WND, licenza MIT) nel decoder FSK441:
- somma dei ping deboli: i pezzi dello stesso periodo alla stessa DF (±40 Hz) si allineano sulla fase del messaggio che si ripete e le probabilita' dei caratteri si sommano pesate con l'energia; la riga esce con «★» in fondo (in ALL.TXT «[somma]»). Esce solo se aggiunge qualcosa alle righe gia' mostrate, se viene da almeno 2 ping distinti con almeno 4 caratteri confermati da 2 ping, e se contiene un nominativo, RRR, 73 o un rapporto;
- vincolo del QSO: con il mio nominativo e il DX noti, nella scelta finale del carattere quelli possibili nei messaggi IARU valgono x2,5 e gli altri x0,15 (la confidenza si misura senza vincolo, cosi' non inventa); senza nominativi non cambia nulla;
- le righe «★» si vedono ma non muovono l'auto-sequenza, il rapporto dei ping, l'apprendimento MS, PSKReporter e i timer del QSO: le righe dei ping singoli restano identiche. Si spegne con `NBM/Fsk441Somma=false` nel .ini;
- costo: nessuna FFT in piu'; sul PC di sviluppo 0,8-1 ms per periodo nella prova a vista (14 ping), 28 ms nel caso peggiore (24 ping in 3 gruppi di DF), una volta ogni 30 s nel thread del decoder.
Prova: test_nbm_fsk441_accum (shiftedFragmentsMerge, twoDfTwoGroups, constraintFixesUncertainChar, noCallsNoInvention, samePingNotEnough, nothingNewNotShown, strongPingsUnchanged, weakPingsAccumulate, noiseNoStar, timing); a vista NBM_TEST_GUI=1 NBM_FSK441_DEMO=OH5K con i WAV di NBM_FSK441_ACCUM_WAV.
Brevi, FATTE il 10/12 (voce 152, ramo `v152-clublog`), IC8TEM: «prendi, cita e compila in nuova sessione». Idee riprese da «Club Log Universal Listener» di IK2JUB (github.com/ik2jub/Club-Log-Universal-Listener, licenza MIT, (c) 2026 IK2JUB), riscritte in C++/Qt senza copiarne il codice:
- invio automatico a Club Log e QRZ: credenziali rifiutate (HTTP 403, «Login rejected», QRZ AUTH o chiave non valida) fermano l'invio con un solo avviso; la coda resta salvata e riparte quando si cambiano le credenziali dal menu o al prossimo avvio (voce 152);
- almeno 5 s fra due invii; con 20 o piu' QSO in coda Club Log manda a blocchi con putlogs.php (al massimo 1000), almeno 5 minuti fra due blocchi; un blocco non accettato fa continuare uno per uno (voce 152);
- errori di rete o 5xx: si riprova da soli con un ritardo crescente (10 s, 20 s, ... fino a 5 minuti), con un solo timer acceso e solo a coda non vuota; i QSO rifiutati (400, QRZ FAIL) vanno in `uploads-rifiutati.adi` e dopo 3 rifiuti di fila l'invio si ferma (voce 152).
Prova: test_nbm_log_upload_policy; a vista con --test-mode e un server finto su 127.0.0.1 (25 QSO -> un blocco putlogs; 403 -> un solo invio e stop, coda di 3 rimasta; 503 -> riprova dopo 10 s e 20 s).
Brevi, FATTE il 10/12 sera (voce 155, ramo `v155-provenienza`), IC8TEM: «riconoscere tutti i pezzi di altri software presi, di modo che tutto quello che ho prodotto sia riconoscibile»:
- nuovo `docs/PROVENIENZA.md` (installato anche con il programma): ogni pezzo preso da altri con file, origine, autore, licenza e modifiche di IC8TEM; idee riprese e riscritte; librerie, dati e servizi; elenco delle funzioni originali di IC8TEM; compatibilita' delle licenze con la GPLv3; dubbi; confronto con le condizioni QEX 2020 sui nomi FT8/FT4 (nessun comportamento cambiato);
- finestra Informazioni: Crediti riscritti in tr (contesto CAboutDlg, traduzione in wsjtx_it.ts), aggiunti Inter, QDarkStyleSheet, ALLCALL7, WDSP, Linrad, wfview, kappanhang, GW4WND, IK2JUB, servizi in rete; testo in un'area che scorre (al massimo l'85% dello schermo);
- manuale italiano e inglese (md e html; i PDF non rifatti: pandoc non c'e' su questo PC) e README aggiornati;
- riga di provenienza in testa ai file presi che non l'avevano (intestazioni di MSHV, superldpc di Decodium, shim macOS, boost_14, hvmsknoise.h), `lib/ft8var/ORIGINE.txt`;
- installati con il programma anche `LICENSE-Inter.txt` (OFL 1.1) e `LICENSE-QDarkStyleSheet.md` (MIT): prima erano dentro l'eseguibile senza licenza;
- licenze di MadModem, Decodium e WSJT-Z verificate sui loro repository: GPL-3.0.
Prova (11/12): compilazione riuscita; finestra Informazioni fotografata in --test-mode con NBM_GRAB_ABOUT (testo in italiano, a capo, scorrevole, alta l'85% dello schermo al massimo).
Brevi, FATTE l'11/12 notte (voci 211-213, ramo `v211-stazione`), idee scelte da IC8TEM fra i progetti GitHub (IC8TEM: «si procedi»). Si e' presa solo l'idea, il codice e' scritto da zero:
- voce 211, da Shack-Doctor di KF0OZX (github.com/BlueKF0OZX/Shack-Doctor): Aiuto › Controllo della stazione… e `--check` da riga di comando (accanto a `--view-cfg`, funziona anche con l'istanza aperta e in aria). Legge soltanto: porte COM del CAT e del PTT presenti, schede audio di ingresso e uscita presenti (anche coi nomi tagliati a 31 caratteri di Windows 7), altri programmi radio aperti solo per nome (WSJT-X, JTDX, MSHV, JS8Call, fldigi, flrig, rigctld, OmniRig, HRD, DXLab Commander; in verde se sono il collegamento della radio scelta), altre istanze NBMODES aperte con la stessa COM (dai loro file .lock e .ini, senza toccarli), servizio Ora di Windows e tipo di sincronizzazione (NoSync = rosso), scarto NTP misurato da NBMODES se e' aperto, invio UDP al log (spento, porta non valida o di sistema, multicast senza interfaccia, N1MM sulla stessa porta). «Cosa è cambiato?»: alla prima chiusura regolare si salva `nbm-station-reference.ini` nella cartella dati con radio, porte, audio e UDP (elenco chiuso di chiavi, mai password, chiavi o nominativo; un'impronta per configurazione), poi la finestra mostra le differenze; pulsante «Usa le impostazioni di adesso come riferimento». Verde/giallo/rosso con un rimedio per riga, «Copia il resoconto», righe `CONTROLLO STAZIONE` nel registro verboso. Dopo la revisione avversaria: col programma aperto legge dal suo QSettings (mai un secondo QSettings sullo stesso .ini), niente raccolta durante la TX, radio di rete con la COM di prima rimasta nel .ini (Icom LAN) non piu' in rosso, PID riusato dopo un crash non conta come istanza, porta PTT «None» come vuota. L'ora dell'ultima sincronizzazione su Windows 7 non si legge senza amministratore: la finestra lo dice. Costo nullo se non si apre. Prova: test_nbm_station_check.
- voce 212, dal «transmit interlock» di WS-Hub di WA1HCO (github.com/wa1hco/WS-Hub): Strumenti › Blocco della TX fra istanze…, spento di serie (`NBM/TxLock/Enabled`, gruppo `NBM/TxLock/Group`, es. «antenna 1»). Le istanze dello stesso gruppo non trasmettono mai insieme: una parola atomica in una memoria condivisa con nome (Windows: CreateFileMapping nello spazio Local, niente semafori, niente rete); chi parte prende il gruppo, fa il battito ogni 100 ms e lo libera 500 ms dopo la fine della TX. TX impedita: avviso nella barra di stato e riga `TX BLOCCATA DA ISTANZA` nel registro verboso; si riprova ogni 100 ms (parte appena l'altra finisce, se e' ancora in tempo). Mai bloccata per sempre: istanza chiusa male = gruppo libero subito (PID sparito), istanza ferma = libero dopo 20 s (e lei, se si risveglia, ferma la sua TX). Dopo la revisione avversaria: turno alternato fra istanze sulla stessa parita' (chi ha trasmesso per ultimo cede a chi aspetta, al massimo 2 s se l'altra non si fa viva), gruppo tenuto finche' la radio dice PTT ancora su (al massimo 5 s), bloccati anche l'accordatore interno della radio e l'avvio diretto di JTTY, permessi espliciti della memoria condivisa (istanza «come amministratore» insieme a una normale). Limite: il pulsante «Prova PTT» delle Impostazioni non passa dal blocco. Prova: test_nbm_tx_lock (anche 8 thread che partono insieme: ne vince uno solo); prova a vista solo con un finto «sto trasmettendo» in --test-mode.
- voce 213, da JTSDK64 Tools (github.com/JTSDK/jtsdk64-tools): `docs/COMPILARE.md`, in italiano e in inglese, per chi vuole contribuire: MSYS2 UCRT64 e pacchetti (Qt 5.15), blocco di winpthreads per Windows 7, Boost/FFTW/Hamlib con gli script del repository, cmake, prove, installatore, prova sicura in `--test-mode`. Solo segnaposti, nessun percorso personale.
Brevi, FATTE l'11/12 (voci 230-237, ramo `v230-decodium`), idee scelte da IC8TEM dallo studio di Decodium 4.0 Core Shannon di IU8LMC (GPLv3; `memoria/studio-decodium.md`; IC8TEM: «235 236 237 233 234 232 231 230 , procedi»). Si e' presa l'idea, il codice e' scritto da zero; la logica pura e' in `widgets/NbmDecodiumIdeas.hpp`, prova `test_nbm_decodium`. Le opzioni stanno nella scheda nuova «Varie» delle Impostazioni, tutte spente di serie tranne l'avviso di ingresso saturo:
- voce 230, taratura automatica dell'ALC col Tune: Strumenti › Taratura dell'ALC col Tune… (chiede conferma, mai da sola). Tune acceso al massimo 25 s; a ogni lettura dell'ALC (CAT, con «Leggere e visualizzare PWR e SWR») Vol TX si muove di err*2 decimi di dB (al massimo 2 dB per passo, un passo ogni 0,7 s) finche' l'ALC sta per 2 letture nella fascia voluta (`NBM/AlcTarget`, 5-25 %, di serie 20 %). Alla fine il Tune si ferma e Vol TX resta quello trovato; non riuscita, fermata o nessuna lettura: Vol TX rimesso com'era. ALC sempre a 0 (radio che non lo manda): al massimo 12 dB di pilotaggio in piu', poi «nessuna lettura dell'ALC». Durante la taratura la regolazione automatica dell'ALC (R4, `NBM/AlcAuto`) resta ferma. Avvisi «alza/abbassa il livello USB/ACC della radio» quando Vol TX e' al limite. Righe `TARATURA ALC` nel registro verboso.
- voce 231, livello RX: «Regola Vol RX da solo» (`NBM/RxAutoLevel`) usa lo stesso regolatore lento dell'AGC TCI (voce 91) sul cursore Vol RX: un passo di 3 dB al massimo ogni due periodi, solo in ricezione, non con l'AGC TCI ne' coi file WAV. «Avvisa quando l'ingresso e' saturo» (`NBM/RxClipWarn`, acceso): conta i campioni a fondo scala della scheda audio PRIMA del volume RX; da 40 in su in un periodo senza TX, messaggio nella barra di stato (al massimo ogni 5 minuti) e riga `INGRESSO SATURO`.
- voce 232, priorita' (`NBM/ProcPriority`, solo Windows): NBMODES e i decoder figli (nbmodes-decoder, jt9, wsprd) a «superiore al normale», la fase tardiva (beta8/MSHV e Decodium) a «inferiore al normale»; ricontrollato ogni 10 s (il decoder puo' ripartire), spegnendo l'opzione si torna tutto a normale. API di Windows XP (SetPriorityClass, Toolhelp32): va su Windows 7.
- voce 233, «Cerca nelle impostazioni»: casella sopra le schede delle Impostazioni; indice fatto alla prima lettera (etichette, caselle, pulsanti, riquadri visibili, piu' i fumetti con peso minore), senza accenti e senza maiuscole; scelto un risultato si apre la scheda, la casella si vede e lampeggia in arancio. Niente costo finche' non si scrive.
- voce 234, File › Storico delle decodifiche (ALL.TXT)…: cerca in ALL.TXT e nei file divisi per anno o mese per nominativo (parola intera, anche fra < > e con /P), testo, banda, modo (prefisso: «Q65» trova Q65-60A), date UTC, solo ricevute. Legge solo quando si preme Cerca, in un thread a priorita' bassa, riga per riga (RAM: solo le ultime 5000 righe trovate); pulsante Ferma, riassunto (righe trovate, prima/ultima volta, segnale migliore), esportazione CSV.
- voce 235, DXpedition in corso: nella finestra Ricercati e DXpedition un riquadro «DXpedition attive oggi (calendario NG3K, DXCAL)» con «Aggiungile all'elenco DXpedition» (`NBM/Ng3kUse`), «Scarica una volta al giorno» (`NBM/Ng3kAuto`) e «Aggiorna ora». Calendario iCalendar `danplanet.com/dxcal.ics` (KK7DS, dati NG3K ADXO, circa 12 KB) salvato come `dxcal.ics` nella cartella dati; si aggiungono i nominativi delle operazioni in corso oggi (dal giorno prima dell'inizio alla fine), senza scriverli in `NBM/DXpeditions` (il riquadro mostra solo quelli scritti a mano). Niente rete se l'opzione e' spenta e mai nelle prove --test-mode.
- voce 236, destinatari UDP in piu' (`NBM/UdpExtra`): fino a 3 «indirizzo:porta» numerici (o localhost) che ricevono gli stessi messaggi del server UDP principale (JTAlert, GridTracker e un log insieme senza multicast); solo unicast, solo quando il server principale e' impostato; il «replay» chiesto dal server principale resta suo. La scheda dice subito quali voci sono scartate.
- voce 237, RR73 ripetuto al corrispondente debole (`NBM/WeakRr73`, soglia `NBM/WeakRr73Snr` -17 dB, RR73 in piu' `NBM/WeakRr73Extra` 1-3): solo FT8/FT4/FT2 con Abilita TX acceso, non con Multi Answer, Fox e Hound. Dopo il primo RR73 a una stazione a cui ho mandato un rapporto uguale o sotto la soglia la TX resta accesa e l'RR73 si ripete; si ferma subito se lei manda 73/RR73, chiama un altro o chiama CQ. Il QSO va nel log una volta sola, al primo RR73; la pulizia del DX call dopo il log aspetta la fine della ripetizione (altrimenti spegneva la TX, trappola gia' vista con la MA). Righe `RR73 AI DEBOLI` nel registro verboso. Non e' automazione senza operatore: allunga di 1-3 periodi un QSO che l'operatore ha gia' avviato.
- numeri: lo studio MSHV (`memoria/studio-impostazioni-mshv.md`) usa anch'esso 230-234 per le sue voci «Le altre»; queste 230-237 sono quelle di Decodium.
Brevi, FATTE l'11/12 (voce 162, ramo `v162-jtdx-plancia`, bozzetto C scelto da IC8TEM), richiesta di IC8TEM («vista jtdx: se inserisci i bottoni di wait and pounce negli spazi liberi a centro plancia, sposti gli altri bottoni di destra, sotto le coppie di bottoni e rimpicciolisci lo slide del livello di trasmissione, mi sa che andiamo meglio»):
- vista JTDX: W&P e DXCC… nella riga di «Genera messaggi standard», accanto a SkipTx1; se la riga non ci sta (1024x768) scendono sotto le coppie di pulsanti, con un margine di 12 px per non saltare avanti e indietro;
- la colonna stretta a destra non c'e' piu': Accorda, Monitor, Bypass, 1 QSO, Risp. B4 e Stop vanno a coppie sotto Abilita TX / Ferma TX, Log QSO / Cancella, AGCc / Filtri, Decodifica / Pulisci DX;
- Vol TX diventa un cursore verticale stretto accanto allo S-meter (nella vista JTDX il cambio di modo non lo riallarga a 90 px); uscendo dalla vista tutto torna com'era.
Prova: foto con NBM_GRAB_VIEW=jtdx a 1366x768, 1024x768 e 1440x900 (`v162-shots/dopo`), revisione avversaria (3 difetti corretti: freccia di Accorda allargata anche fuori dalla vista, W&P nascosto contato nella larghezza, Vol TX a 90 px dopo il cambio di modo).
Brevi, FATTE l'11/12 (voce 180, stesso ramo): vista JTDX con decodifiche vere del WAV FT8 di esempio (`samples/FT8/210703_133430.wav`, NBM_TEST_WAVSTART, NBM_TEST_NO_TX, nominativo finto) a 1366x768, 1366x728 e 1440x900: nessuna riga tagliata in Attivita' di banda e Frequenza RX, Tx1-Tx6 non schiacciati (`v162-shots/wav`); test_nbm_jtdx_tx_rows, test_nbm_compact_bar_fit, test_nbm_band_line_fit.
Brevi, FATTE l'11/12 (voce 175 = ex 144 del piano del 10/12, ramo `v175-ft8-sync8`; non è la Q4 «Multiple FTOL» di D12), dalla voce 1 di IC8TEM («piu' decodifiche deboli E piu' leggero sui PC vecchi … ogni passata in piu' va pagata con risparmi altrove e misurata»):
- FT8 beta8 (`lib/ft8/sync8.f90`): oltre 3125 Hz di banda (la fase tardiva usa 200-4000 Hz) sync8 non guardava gli ultimi ~200 bin, e i segnali con DT oltre +0,46 s (o sotto −0,58 s) si perdevano, anche forti. Ora tutti i bin, con soglia 1,6 per quelli in più. Banco ft8sim A-E: righe vere 1643 → 1674 (+31, +1,9%), nessuna falsa nuova, solo rumore 0 false, `samples/FT8/210703_133430.wav` identico; cascata 100-5000 Hz +21 righe su 40 WAV. CPU +0,4% (cascata larga +2%). Il resto delle deboli perse lo perde ft8b, non sync8 (90-95% aveva già il candidato): tabella e varianti scartate in COMMIT-MANCANTI.
Prova: ctest -R ft8 (decodifica dorata di 210703_133430 e MTD); banco `NBMODES-build/bench-v175` (cnt.sh, ana.js, dtb.js). Collaudo in aria e sul PC vecchio: IC8TEM.
Brevi, FATTE il 11/12 (voce 174 = ex 143, ramo `v174-airscatter-thread`), resto della voce 19 (IC8TEM: «valutare lo split (meno risorse impegnate) oltre al gating ≥50 MHz»; la valutazione ha scartato il processo esterno e lasciato da fare il «thread per il primo calcolo del giro»): con la KST aperta il primo calcolo di Airscatter bloccava la finestra:
- le finestre degli aerei per i locatori della tabella KST si calcolano in un thread di lavoro, un lotto alla volta, a priorita' bassa, nessun thread sempre vivo (PC vecchi a 2 core); la finestra non calcola piu' e si aggiorna quando il lotto e' pronto;
- aerei nuovi durante il calcolo: il lotto vecchio si scarta; KST chiusa o Airscatter spento: il calcolo si ferma; chiusura del programma col calcolo in corso: niente chiamate dopo;
- finestre identiche a prima (stessa funzione, stessi dati).
Prova: test_nbm_aircraft_async (sameAsInline, guiDoesNotCompute, oneBatchAtATime, newRoundDuringBatch, cancelWhileRunning, destroyWhileRunning, destroyBeforeStart), solo dati finti; collaudo con la KST vera a 144 MHz: IC8TEM.
Brevi, FATTE l'11/12 (voce 182 = voce 139 del piano, ramo `v182-ms-etichetta-periodo`), dalla voce 93 («in tratti senza TX il WAV prende il nome del periodo DOPO: l'audio del periodo 161630 del log è nel file 161700»):
- il nome del WAV MSK144 è giusto: l'ora di scrittura nei WAV (ICRD) è la fine del periodo del nome, i confini dei file coincidono con le TX di IK8IUQ, `nbm_msk144_bench` lo trova in tutti i WAV :00 (161700-162300) e in nessun :30, e le sue decodifiche dal vivo nel registro cadono solo nei secondi :00-:29;
- sbagliata era l'etichetta delle righe della decodifica automatica di fine periodo del display MS (righe del periodo nuovo con l'ora del vecchio): è il guasto già corretto dalla voce 96 (`40963d21f`, `mskrtd` con lock comune fra clic e tempo reale), che non era nella 1.6.0 del tester;
- ritocco: il nome del WAV si calcola con l'orologio corretto (voce 2) come i periodi del Detector, non con quello grezzo del PC (con T/R 5 s e PC indietro di oltre ~1,6 s il nome era del periodo prima; T/R 10-30 s erano giusti).
Prova: test_nbm_ping_wav (wav_name_*), test_mskrtd_threads (ctest -R 'ping_wav|msk').
Brevi, FATTE il 10/12 notte (voci 200-204, ramo `v200-idee-github`), idee prese da progetti su GitHub (solo le idee, codice riscritto da zero; mai l'automazione dei QSO), IC8TEM: «Sì, apri e compila»:
- tratta aperta come spareggio: a parita' di punteggio, nella coda MA e nella Caccia passa prima il CQ con la tratta piu' aperta adesso (ora UTC, banda, distanza, giorno/notte ai due capi); le precedenze restano «rispondi subito» > a meta' QSO > punteggio; spunta per spegnerlo. Idea da F4NJU/FT8-Autopilot (GPL-3). Funzioni pure `nbm::ma::pathScore`, `pathBreaksTie`, `widgets/NbmSolar.hpp`; test `pathScoreDayNightBands`, `pathOnlyBreaksTies` in `test_nbm_multianswer_sim` (voce 200);
- «solo DXCC non confermati su LoTW»: nella MA passano avanti (+1000), nella Caccia restano solo loro; conferme gia' in NBMODES (LOTW_QSL_RCVD o rapporto LoTW), nessuna credenziale nuova, mai TX automatica. Idea da F4NJU/FT8-Autopilot; test `test_nbm_lotw_unconfirmed` (voce 201);
- ascolto a rotazione delle bande, solo RX: cambio banda ogni N periodi scelto per notte, alba, giorno, tramonto (alba e tramonto calcolati al mio locatore, linea grigia regolabile); con il modo acceso Abilita TX, Tune e CQ sono spenti con la scritta che lo dice, e la TX non parte nemmeno da guiUpdate; non insieme a WSPR Band Hopping. Idea da sq5wbw/BANDHOPPER; test `test_nbm_rxhop` (voce 202);
- QSO a Wavelog: l'invio c'era gia' (Cloudlog.cpp, con pulsante Test); aggiunti coda persistente `wavelog-in-coda.adi` con nuovi tentativi, niente finestre modali, tempo massimo 30 s, chiave API nel portachiavi (tolta dal .ini) e mai nei messaggi. Idea da wavelog/WaveLogGate; test `test_nbm_wavelog_queue`. NbmLogUpload.cpp non toccato (sessione 152): la coda si unira' li' come Service::Wavelog (voce 203);
- manuale: Yaesu FTX-1 con due NBMODES (`--rig-name=MAIN` e `SUB`) e il proxy ftx1_rigwrap di Takeshi Mishima, JK1VUZ (takeshi-mishima/ftx1_rigwrap); solo testo (voce 204).
Brevi, FATTE il 10/12 notte (voci 181-185, ramo `v181-idee-sbitx`), IC8TEM: «ok apri sessione e compila». Cinque IDEE scelte da IC8TEM nel firmware sBITX di VU3EXH (FEATURES.md di github.com/vroOoms/sbitx-vu3exh); la licenza di quel repository non e' chiara, quindi solo le idee: il codice e' scritto da zero. Esclusa la modalita' ROBO/HUNT di VU3EXH (QSO senza operatore: le condizioni di K1JT sul nome FT8 la vietano).
- 181 TX nel buco libero: pulsante ◀▶ accanto a ▲▼, Strumenti › «TX nel buco libero più largo», Ctrl+Maiusc+T. La frequenza TX va al centro del tratto libero piu' largo fra 250 e 2950 Hz (Hound: da 1000 Hz), guardando le decodifiche degli ultimi 4 periodi; solo FT8/FT4, non da Fox. Solo a richiesta dell'operatore, mai da sola; cambia solo la casella Tx (come ▲). Funzione pura `nbm::txgap::pickFreeGap` (`widgets/NbmTxGap.hpp`).
- 182 andamento dell'SNR nella coda di Multi Answer e Caccia: ultimi 4 passaggi di ogni stazione (uno per periodo, ultimi 8 periodi); +3 dB o piu' sale (+3 sul punteggio, +30 con l'ordine per distanza), -3 dB o meno cala (-5, -50). Solo dentro lo stesso gruppo: «rispondi subito» > a meta' QSO > punteggio restano come prima; niente con «in ordine di arrivo». Opzione per spegnerlo nelle finestre Multi Answer e Caccia (accesa di serie). `nbm::ma::SnrTrend`, `rankedScore`/`better` in `widgets/NbmMaLogic.hpp`.
- 183 «CQ persi» (Accessori › Finestre): chi ha chiamato CQ e non e' nel log su quella banda, con banda, ultimo SNR, quante volte sentito, da quanto tempo; doppio clic = doppio clic sulla riga decodificata. Al massimo 500 voci (esce la sentita meno di recente); raccoglie solo a finestra aperta (PC vecchi), la finestra si crea al primo uso.
- 184 protezione SWR: c'era gia' «Ferma la TX oltre il ROS» (R4, 30/11, due letture alte di fila). Ora: Impostazioni › Radio, «Ferma la TX se il ROS resta sopra» [soglia] per [secondi] (2 s di serie; 0 = due letture come prima), la soglia e' la stessa di Strumenti › Potenza TX e ROS. Spenta di serie (serve la lettura PWR/SWR o TCI). Ferma la TX, avvisa e scrive nel log verboso «TX fermata per ROS ... per 2 s di fila». Un timer ricontrolla allo scadere perche' Hamlib manda solo i cambiamenti. Non provata con la radio: solo test con valori finti.
- 185 maschera delle portanti fisse nella cascata: Vista › Aspetto › Disegno di waterfall e spettro › «Nascondi le portanti fisse (maschera imparata)», spenta di serie. Impara i tratti da 4 Hz accesi a lungo sopra il rumore (circa 200 righe), il cambio di frequenza della radio e' la prova decisiva; li disegna al livello del rumore; si spegne da sola quando la portante sparisce; salvata fra un avvio e l'altro (NBM/CarrierMaskScores). Solo il disegno: swide, i dati salvati della cascata e l'audio dei decoder non si toccano. Costo misurato nel test e scritto nel log verboso ogni minuto con la maschera accesa.
Revisione avversaria (11/12), corretti: maschera col rumore LOCALE (mediana a tratti di 100 Hz) e solo portanti STRETTE (con un filtro della radio da 2,7 kHz la mediana di tutta la riga faceva mascherare l'intera banda passante), non in FreqCal ed Echo, salvataggio solo dei tratti da 100 in su (l'.ini non si riscrive ogni minuto); andamento SNR azzerato al cambio di banda/modo/periodo (da FT4 a FT8 si bloccava); Caccia: il malus non porta piu' sotto 0 (la stazione veniva scartata); CQ persi: righe riordinate solo con il mouse fuori dalla tabella (il doppio clic poteva chiamare la stazione sbagliata) e controllo della banda; SWR: il tempo vale almeno un polling CAT e mezzo secondo (con polling lento un picco isolato fermava la TX) e orologio monotono; TX nel buco libero rifiutata durante la TX.
Prova: test_nbm_sbitx_ideas (txGap*, missedCq*, swrGuard*, swrGuardSlowPolling, carrierMask*, carrierMaskRadioFilter, carrierMaskWideSignalEveryPeriod), test_nbm_multianswer_sim (snrTrendRisingFallingFlat, snrTrendPeriodIndex, snrTrendModeChangeRestarts, snrTrendInsideGroupsOnly); a vista in --test-mode.
Brevi, FATTE il 11/12 (seguito della voce 34 / V8, ramo `v34b-clublog-dxcc`), richiesta di IC8TEM («scarico dello stato DXCC … avvisi per ATNO, nuova banda … con notifica sul desktop e su Telegram (… nel portachiavi del sistema)»):
- stato DXCC da Club Log (lavorato / confermato per entita' e banda, QSL cartacee comprese) scaricato all'avvio (dopo 90 s) e ogni 6 ore, mai piu' spesso di 30 minuti; dopo un errore pausa di 30 minuti (429: Retry-After, 503: un'ora); 401/403/444: fermo fino a nuove credenziali. Cache su disco `clublog-dxcc.txt` (accanto al log, legata al nominativo, senza credenziali). Spento di serie (`NBM/ClubLogDxcc/On`);
- credenziali gia' nel portachiavi per l'invio dei QSO (`NBMODES-IC8TEM/clublog`: email, password, api-key; nuovo facoltativo api-token per la API v1 di Club Log con «Authorization: Bearer»). Senza token: `json_dxccchart.php`. Il formato esatto della risposta non e' pubblico: la lettura accetta piu' forme (1 = confermato, 2 = lavorato, 3 = verificato). **Da verificare con un account vero**;
- unione con il log locale: lavorato = log OPPURE Club Log; un paese lavorato secondo Club Log non da' piu' l'ATNO. Numero DXCC ADIF dal prefisso primario del cty.dat (tabella `logbook/NbmDxccAdif.hpp`, 346 prefissi);
- Telegram: bot e chat ID scelti dall'operatore, token SOLO nel portachiavi (mai nel .ini ne' nel registro: nel registro non va l'URL, che contiene il token), avvisi ATNO e nuova banda separati, spenti di serie (`NBM/Telegram/On`); pulsante «Prova»; freni: 3 s fra due messaggi, 30 all'ora, coda di 5, piu' il freno di 10 minuti per paese e banda;
- finestra «Stato DXCC Club Log e avvisi Telegram…» nel menu dell'invio del log (QRZ, Club Log). `NbmLogUpload.cpp` e `NbmLogBatchUpload.cpp` (sessione 152) non toccati: si incrociano solo nel portachiavi.
- revisione avversaria: rete propria (il gestore di rete di WSJT-X, su un errore TLS, apriva un dialogo con l'URL, cioe' token o password); fermo dopo 401/403 salvato nel .ini con un'impronta delle credenziali (un riavvio non riprova); pausa che raddoppia fino a 24 h (404/400/redirezione: 24 h subito); orologio avanti corretto; Telegram fermo dopo 401/404 e rispetto del retry_after; nessun conteggio nel log quando Club Log basta a escludere l'avviso (CPU); tabella ricaricata se cambia il mio nominativo.
- seconda revisione: una «Prova» Telegram riuscita con gli stessi token e chat toglie il fermo (403 risolto in Telegram senza cambiare credenziali); 400 «chat not found» ferma come un 403; una sola prova in coda alla volta; Club Log ricorda l'ultima richiesta anche nel .ini e al cambio di nominativo (mai sotto i 30 minuti). Restano piccoli oggetti creati anche a funzioni spente (un timer al minuto, nessuna richiesta) (test telegramRefusedAndQueue, callChange).
Prova: test_nbm_clublog_dxcc (JSON finto, cache, orari, Telegram, server finto 127.0.0.1, nessun segreto nel registro), test_nbm_dxcc_alert (clubLogJoin, telegramSink); a vista NBM_TEST_GUI=1 NBM_DXCC_ONLINE_DEMO=1 con NBM_TEST_CLUBLOG_URL / NBM_TEST_TELEGRAM_URL su un server finto locale (11/12: scarico ok, Bouvet lavorato in 20m su Club Log diventa «nuovo in 2m» invece di ATNO, tre messaggi Telegram a 3 s l'uno dall'altro, zero segreti nel registro; la finestra ora si allunga quando lo stato va a capo).
Brevi, FATTE l'11/12 notte (voce 156, ramo `v156-ik0nht`), IK0NHT tramite IC8TEM (WhatsApp del 10/12, nessun registro):
- «nel decodifica a sinistra ... Io metterei a dx ap storico nb2 profondità e recupero drift ... lascerei in quello di sx i filtri (e forse il menù lo puoi chiamare filtri)», «di label decodifica ce ne sono 4 ... Decisamente troppi»: la scheda a sinistra si chiama «Filtri» («Filtri accesi»); NB2, recupero del drift, AP storico e Profondità restano solo in «Decodifica ▾» e nel menu Decodifica (i controlli della scheda restano nascosti: tengono l'impostazione che menu e tendina comandano) (001d189c5);
- «cliccando vada su ma non giù. Idealmente ... direttamente editabile»: clic sulla metà alta di una cifra della frequenza = su di uno, metà bassa = giù (il clic destro alza ancora); clic accanto alle cifre = finestra per scrivere la frequenza in MHz (14.074 o 14,074; «14074» fuori banda in MHz vale come kHz) (a42738161);
- «Il font della frequenza, dell'orario e del tx 00/30 sono inutilmente grandi»: frequenza e orologio da 24 a 18 pt, TX 15/45 (anche nella barra compatta) da 13 a 11 pt (84d4adb7c);
- «Quando la stazione compare tra <> ... la chiamata con il doppio click non si avvia» (HC1MD/2 in 10 m): nelle prove a programma avviato il doppio clic su ogni riga con `<HC1MD/2>` abilita la TX (anche con la Multi Answer); non partiva il CQ in testo libero «CQ DX HC1MD/2» (un nominativo composto non entra nel CQ diretto standard): ora il doppio clic dell'operatore lo chiama come un CQ (una scelta automatica no). Quando il doppio clic non accende Abilita TX, registro verboso e barra di stato dicono il perché (opzione spenta, Accorda, modo della radio, limiti di banda) (e36a634d9).
Prova: test_qso_reaction (quickCallCompoundCallBrackets, freeTextCqOnlyForOperatorChoice); foto a 1024x768, 1366x768, 1920x1080 di tutte le viste in --test-mode.
Brevi, FATTE l'11/12 notte (voci 211-213, ramo `v211-stazione`), idee scelte da IC8TEM fra i progetti GitHub (IC8TEM: «si procedi»). Si e' presa solo l'idea, il codice e' scritto da zero:
- voce 211, da Shack-Doctor di KF0OZX (github.com/BlueKF0OZX/Shack-Doctor): Aiuto › Controllo della stazione… e `--check` da riga di comando (accanto a `--view-cfg`, funziona anche con l'istanza aperta e in aria). Legge soltanto: porte COM del CAT e del PTT presenti, schede audio di ingresso e uscita presenti (anche coi nomi tagliati a 31 caratteri di Windows 7), altri programmi radio aperti solo per nome (WSJT-X, JTDX, MSHV, JS8Call, fldigi, flrig, rigctld, OmniRig, HRD, DXLab Commander; in verde se sono il collegamento della radio scelta), altre istanze NBMODES aperte con la stessa COM (dai loro file .lock e .ini, senza toccarli), servizio Ora di Windows e tipo di sincronizzazione (NoSync = rosso), scarto NTP misurato da NBMODES se e' aperto, invio UDP al log (spento, porta non valida o di sistema, multicast senza interfaccia, N1MM sulla stessa porta). «Cosa è cambiato?»: alla prima chiusura regolare si salva `nbm-station-reference.ini` nella cartella dati con radio, porte, audio e UDP (elenco chiuso di chiavi, mai password, chiavi o nominativo; un'impronta per configurazione), poi la finestra mostra le differenze; pulsante «Usa le impostazioni di adesso come riferimento». Verde/giallo/rosso con un rimedio per riga, «Copia il resoconto», righe `CONTROLLO STAZIONE` nel registro verboso. Dopo la revisione avversaria: col programma aperto legge dal suo QSettings (mai un secondo QSettings sullo stesso .ini), niente raccolta durante la TX, radio di rete con la COM di prima rimasta nel .ini (Icom LAN) non piu' in rosso, PID riusato dopo un crash non conta come istanza, porta PTT «None» come vuota. L'ora dell'ultima sincronizzazione su Windows 7 non si legge senza amministratore: la finestra lo dice. Costo nullo se non si apre. Prova: test_nbm_station_check.
- voce 212, dal «transmit interlock» di WS-Hub di WA1HCO (github.com/wa1hco/WS-Hub): Strumenti › Blocco della TX fra istanze…, spento di serie (`NBM/TxLock/Enabled`, gruppo `NBM/TxLock/Group`, es. «antenna 1»). Le istanze dello stesso gruppo non trasmettono mai insieme: una parola atomica in una memoria condivisa con nome (Windows: CreateFileMapping nello spazio Local, niente semafori, niente rete); chi parte prende il gruppo, fa il battito ogni 100 ms e lo libera 500 ms dopo la fine della TX. TX impedita: avviso nella barra di stato e riga `TX BLOCCATA DA ISTANZA` nel registro verboso; si riprova ogni 100 ms (parte appena l'altra finisce, se e' ancora in tempo). Mai bloccata per sempre: istanza chiusa male = gruppo libero subito (PID sparito), istanza ferma = libero dopo 20 s (e lei, se si risveglia, ferma la sua TX). Dopo la revisione avversaria: turno alternato fra istanze sulla stessa parita' (chi ha trasmesso per ultimo cede a chi aspetta, al massimo 2 s se l'altra non si fa viva), gruppo tenuto finche' la radio dice PTT ancora su (al massimo 5 s), bloccati anche l'accordatore interno della radio e l'avvio diretto di JTTY, permessi espliciti della memoria condivisa (istanza «come amministratore» insieme a una normale). Limite: il pulsante «Prova PTT» delle Impostazioni non passa dal blocco. Prova: test_nbm_tx_lock (anche 8 thread che partono insieme: ne vince uno solo); prova a vista solo con un finto «sto trasmettendo» in --test-mode.
- voce 213, da JTSDK64 Tools (github.com/JTSDK/jtsdk64-tools): `docs/COMPILARE.md`, in italiano e in inglese, per chi vuole contribuire: MSYS2 UCRT64 e pacchetti (Qt 5.15), blocco di winpthreads per Windows 7, Boost/FFTW/Hamlib con gli script del repository, cmake, prove, installatore, prova sicura in `--test-mode`. Solo segnaposti, nessun percorso personale.
Brevi, FATTE l'11/12 (voci 220, 222-225 e MSHV 229-234; la 221 non si puo' fare, ramo `v220-impostazioni-mshv`, base rel180, niente installatore: entra nella versione intera), impostazioni prese da MSHV (studio `memoria/studio-impostazioni-mshv.md` in NBMODES-build; IC8TEM: «ti indico da 220 a 225, poi da 229 a 234»). Da MSHV solo idee e limiti dei valori, codice scritto da zero; niente automatismi del QSO senza operatore (escluse l'auto-ripartenza della TX e le altre del gruppo «escluse» dello studio):
- voce 220: «S Limit» per JTMS (-3..10), ISCAT («Sync», -30..10) e JT6M (-30..10), di serie +1 (JT6M resta +1 e non -10 di MSHV: il livello JT6M e' normalizzato dalla voce 148). Casella nella riga del modo del display MS, salvata per famiglia in `NBM/MsSLimit/<modo>`; FSK441/FSK315 restano sulla loro «Soglia» (voce 110). Nello studio la voce citava `def_thr_lev`: e' il numero di thread, non una soglia; vale solo `signdb_all`;
- voce 221 NON FATTA: l'equalizzazione Rx del MSK144 MSHV la usa solo nella decodifica in tempo reale (msk_144_40_rtd); in NBMODES il decoder di MSHV gira a fine periodo (msk_144_40_decode la tiene spenta). Trovato dalla revisione avversaria, voce tolta dal menu;
- voce 222: Decodifica › «Meteor scatter: riga per i periodi senza decodifiche», accesa di serie (`NBM/MsNoDecodeLine`): in Attivita' di banda «------ hh:mm:ss  nessuna decodifica ------» per ogni periodo di ricezione senza righe; mai per i periodi di TX o esclusi dalla ricezione (voce 97). Il periodo si giudica alla fine di quello dopo (le righe di MSHV, del motore N e dei clic arrivano dopo la fine del periodo): la riga esce dopo quelle del periodo seguente;
- voce 223: copia giornaliera del log ADIF e di wsjtx.log in `log-copies/aaaa-mm-gg` (all'avvio dopo 20 s e poi ogni ora, solo se il file e' cambiato, mai in TX e mai un file sceso sotto meta' della copia di oggi; si tengono 14 giorni; File › Log, accesa di serie, `NBM/LogDailyCopy`) e «Esporta/Importa le impostazioni di NBMODES» accanto a «Importa impostazioni»: l'esportazione lascia fuori password, chiavi e token; l'importazione lascia fuori anche finestre, file recenti, le altre configurazioni (MultiSettings), cartelle e file, porte della radio, schede audio, nominativo, locatore ed email e vale dal prossimo avvio (`nbm-import-in-attesa.ini`, voce 122);
- voce 224: Strumenti › Potenza TX e ROS: «Avvisa se l'ALC resta sopra meta' scala» e «Avvisa se la potenza scende sotto la meta'» (della TX prima sulla stessa banda), spenti di serie; dopo 3 s, un avviso per trasmissione nella barra di stato e nel registro, mai finestre;
- voce 225: FT8/FT4 › «Invia 73 dopo RR73», acceso di serie (come oggi). Spento: all'RR73 dopo il mio R+rapporto il QSO si registra, Abilita TX si spegne (anche con Auto Seq spento), la TX gia' in aria si ferma e si torna a Tx6 senza il 73. Solo FT8/FT4/FT2/Q65, mai con attivita' speciali, Multi Answer o Caccia;
- voce 229: File › Log › «Avvisa se chiami una stazione gia' collegata», acceso di serie (`NBM/DupeWarn`): dopo il doppio clic che cambia il DX la barra di stato dice se il nominativo e' gia' nel log su questa banda e modo (nei modi MS il modo vero: FSK441, JT6M, ISCAT); la chiamata va avanti;
- voce MSHV 230: rapporto di crash come MSHV-IC8TEM: al crash un minidump (dbghelp caricata al momento, Windows 7 va bene) e un testo con versione, ora UTC, eccezione, modulo e spostamento in `CrashReports` della cartella dati; al riavvio si aggiungono le ultime 48 righe del registro verboso e la barra di stato lo dice; File › Log › «Apri la cartella dei rapporti di crash». Dopo la revisione: il lavoro si fa in un thread con la sua pila (pila esaurita), prima il testo e poi il dump, dump anche con abort, si tengono 10 dump. Costo nullo senza crash;
- voce MSHV 231: le caselle «Sh» e «SWL» della scheda MSK144 valgono anche per il MSK144 del decoder di MSHV; con «Sh» il decoder riceve gli hash di mio nominativo e DX (nuovo `nbm_SetMsk40Qso`, senza toccare FT8/Q65 come `SetCalsHash`), cosi' riconosce i messaggi brevi del mio QSO; in MSHV SWL vale solo insieme a Sh;
- voce MSHV 232: «riconosci il periodo» c'era gia': il doppio clic su una riga dei modi MS sceglie 1st/2nd dall'ora della riga (planProcessMessage, SetTxFirst). Aggiunta solo la prova;
- voce MSHV 233: Decodifica › «JT65: massimo di decodifiche per periodo» Tutte (di serie)/4/8/16/32 (`NBM/Jt65MaxDecodes`, bit 16-18 di nexp_decode fino a `jt65_decode.f90`, anche nel motore `decoder_engine.f90`);
- voce MSHV 234: display MS: tavolozza Blu (di serie)/Grigi/Classica e riga verde della frequenza Rx (centro di F Tol), pulsante «Rx» (`NBM/PingDisplay/Palette`, `NBM/PingDisplay/RxTxLines`); solo il disegno. Niente riga Tx: nei modi MS veloci la TX e' fissa a 1000 Hz.
Prova: test_nbm_mshv_settings (S Limit, JT65, righe senza decodifiche, copie, chiavi, avvisi ALC/potenza, rapporto di crash), test_qso_reaction (skip73AfterRr73, msPeriodFromDoubleClick), test_nbm_ping_display.
Brevi, FATTE l'11/12 (voce 178, ramo `v178-fsk441-proposte`), proposte FSK441 ancora aperte con le risposte di IC8TEM dell'8/12 (`docs/FSK441-proposte.md`):
- «CW ID: sì, a fine QSO» (proposta 5): in FSK441/JT6M il messaggio trasmesso col «73» porta l'identificativo in CW, come MSK144 negli ultimi 5 s del periodo. Di serie acceso (`NBM/Fsk441CwId`, oppure la casella «CW ID dopo il 73» di WSJT-X); prima non partiva mai (messaggio in testo libero, tipo -1);
- «144,370 random di serie», «QSY dopo il CQ («CQ 370 …»)» (proposta 7): entrando in FSK441 da 144,360 (frequenza di MSK144) la radio va a 144,370, tornando a MSK144 da 144,370 torna a 144,360; altre frequenze non si toccano (`NBM/Fsk441Random=false` spegne). Doppio clic su «CQ 375 K1ABC»: QSY temporanea a 144,375 (come il Ctrl+doppio clic di MSK144: col CQ si torna alla frequenza base). Il proprio CQ con «CQ 375» non sposta la radio;
- «1st/2nd fissati per tutto lo sked; fine sked a tempo» (proposta 8): pulsante «Sked» e minuti (5-240, di serie 60, `NBM/MsSkedMin`) nella riga del modo del display MS (FSK441). Durante lo sked il periodo di TX non cambia (un cambio si rifiuta, riga nel verboso) e la rinuncia dei QSO random non vale; finito il tempo la TX si disabilita;
- «durata in ms e tipo di ping» (proposta 9, seconda meta'): in Attivita' di banda dopo la riga «240 ms corto» / «1300 ms lungo» (lungo = da 1 s); nell'elenco del display MS dopo i ms la lettera C/L;
- «PSK Reporter e DX cluster» (proposta 14): spot FSK441 col modo vero (prima le righe dei modi MS a caratteri andavano col modo «MSK144», ora non piu'), solo righe di un ping intero (non parziali, mediate, sommate, ricomposte) e nominativi affidabili (ripetuti o messaggio pulito), uno per nominativo ogni 2 minuti; il secondo canale SDR no. Cluster: tasto destro sulla riga, nominativo e locatore dal testo FSK441, commento «FSK441 ping», stessa finestra di conferma;
- «tolleranza DF massima di serie» (proposta 15): il waterfall in FSK441 mostra la finestra vera del decoder, 482-2605 Hz (toni 882-2205 ± 400), non quella F Tol di MSK144;
- «sked da KST in un clic», «QRV FSK441 144.370 1st all'avvio del CQ e QSO completato dopo il log, con la conferma» (proposta 17): se l'ultimo messaggio della stazione scelta e' uno sked («sked 144.370 FSK441 1st», «pse sked 375 fsk u 2nd») compare un pulsante che mette DX call, modo, frequenza (solo nella stessa banda), periodo e avvia lo sked; al primo CQ FSK441 «QRV FSK441 144.370 1st» e dopo il log «TNX QSO FSK441 73» restano pronti nella riga di invio della chat, partono solo con Invia;
- difetto della voce 110 «Non verificato» (cambio banda coi tasti di banda): verificato nel codice, la casella T/R cambiava prima della frequenza e restava il periodo FSK441 della banda di prima (es. 2 m 15 s -> 6 m 30 s restava 15); ora al cambio di banda vero si mette il periodo FSK441 della banda nuova.
Prova: test_nbm_fsk441_seq (classe TestNbmFsk441Voce178: cwIdOnlyAfter73, cqQsy, spotOnlyReliableCalls, kstSkedParse, periodAfterBandButton, skedLocksPeriodAndEnds, pingKindAndWindow).
Brevi, FATTE l'11/12 (voce 11 di COMMIT-MANCANTI, ramo `v11-reti`, installatore di prova 1.7.3-v11), risposte di IC8TEM del 5/12 notte sulle reti neurali («Addestramento con REGISTRAZIONI VERE», «Le reti imparano anche IN LOCALE … il file appreso sta nella cartella dati e si puo' azzerare», «Decodifica giudicata falsa (N2/N5): SEGNARLA, NON TOGLIERLA», «tutte le reti insieme al massimo il 5% sui PC vecchi; oltre il limite si spengono da sole»):
- tetto comune del 5% della CPU del PC per N1, N2, N5 e C15 (la N6 si misura ma non si spegne): oltre, la rete piu' pesante si spegne per 10 minuti (alla terza volta fino al riavvio), riga «RETI CPU» nel verboso; spenta non segna e non salta nulla;
- quello che le reti imparano sta in Reti-apprese.txt nella cartella dati (N1, N2, N6); Aiuto › «Azzera l'apprendimento delle reti neurali» lo cancella insieme a C15-rete-locatori.txt e MS-priori-appreso.txt;
- N2 non nasconde piu' (segna grigia con ⚠), impara in locale entro limiti stretti ed e' riaddestrata sulle decodifiche dei WAV veri e del registro (tools/n2/LEGGIMI.md); N5 ritoccata sulle righe JT6M vere del 10/12; N6 salta un canale solo se lo dicono sia i pesi di serie sia gli imparati.
Prova: test_nbm_net_learn, test_nbm_colors::n5MsSuspectRule, test_displaytext; in --test-mode la riga «RETI: apprendimento locale» nel verboso.
Brevi, FATTE il 11/12 (voce 13, ramo `v13-tci-banda`), richiesta di IC8TEM del 5/12 sera («la rete OSSERVA (campioni in arrivo, stato del TCI, errori) e CORREGGE DA SOLA; … solo azioni di ricezione (riavvio del flusso SDR, riconnessione TCI, cambio sorgente), mai trasmissione ne' impostazioni TX della radio, ogni correzione scritta nel registro verboso»):
- con l'audio TCI e la sola banda larga accesa (senza secondo canale) il flusso I/Q non partiva mai: ora parte anche cosi' (`tciiq::startIqBeside`), anche dopo OK nelle Impostazioni e si chiude quando si chiude la finestra della banda larga;
- il flusso I/Q usa lo stesso server e lo stesso ricevitore del controllo TCI (TCI-client2 o `#N` nell'indirizzo), manda `iq_start:N;` dopo `ready;` e a ogni riconnessione (prima sempre `iq_start:0;` e mai di nuovo dopo una caduta), adotta la frequenza di campionamento che il server dichiara; alla chiusura manda `iq_stop:N;` e chiude dopo 0,5 s (chiudendo subito, con I/Q in arrivo, Windows chiudeva con un reset e il server perdeva l'`iq_stop`: 2 prove su 10);
- osservatore a regole (non addestrato): flusso fermo 5 s → riavvio del flusso; poi riconnessione con attesa crescente 2-4-8-16-30 s (al massimo 8); poi cambio sorgente sul server del controllo TCI; poi si arrende (se il server risponde ma non manda I/Q, un `iq_start` al minuto senza riconnettere); flusso muto (tutti zeri) 10 s → un riavvio; durante la TX non fa niente; manda solo `iq_samplerate`/`iq_start`/`iq_stop`, mai PTT, TX o impostazioni della radio;
- ogni correzione e' una riga «TCI I/Q: correzione n. K: <azione> (causa: …)» nel registro verboso; campioni I/Q contati nel verboso (riga al minuto se zero, se no ogni 10 minuti); avviso giallo (non collegato, senza I/Q, altro ricevitore, muto) o rosso (abbandonato) nella finestra della banda larga.
Prova: test_nbm_tci_iq (finto server TCI locale che manda I/Q sintetico, cade, si ferma, ritorna, manda zeri o l'altro ricevitore; osservatore puro), test_nbm_tci_wide (banda larga dentro `SdrAudioInput` col finto server, caduta e ripresa); a vista NBM_TEST_GUI=1 in --test-mode; revisione avversaria (riconnessioni, thread, CPU). Da provare con una SunSDR/ExpertSDR vera.

Brevi, FATTE l'11/12 mattina (voce 156, ramo `v156-ik0nht`), IK0NHT: «la card decodifica che poi ha un bottone che si chiama decodifiche è un qualcosa che non funziona»; IC8TEM: «propongo opzioni ascolto»:
- la scheda a destra della vista normale (prima «Decodifica», poi «Filtri») si chiama **Opzioni ascolto** (EN Receive options) e il suo bottone «Decodifica ▾» diventa **Decoder** (EN Decoders): non si confondono più con il pulsante grande «Decodifica» e con il menu «Decodifica». Cambiati anche «Schede Stato e Opzioni ascolto in una finestra separata» (menu Vista) e il manuale it/en. L'.ini non tiene il titolo (solo NBM/Collapsed/decode), quindi chi aggiorna non perde nulla.
Il bottone mostra solo la freccia della tendina di Qt (prima «▾» nel testo più la freccia: due frecce). Prova: foto laytest a 1024x768 della vista normale (titolo e bottone stanno nella colonna di destra).
Brevi, FATTE l'11/12 (voce 160, ramo `v160-ottimizza`), richiesta di IC8TEM («una nuova ottimizzazione delle risorse cpu e ram»; proposte 1-6 del piano `studi/OTTIMIZZAZIONE-CPU-RAM-10dic.md`):
- display MS: le colonne della ricerca dei ping si calcolano una volta sola (da 37 a 0,3 ms a chiamata, segmenti identici byte per byte: test_nbm_ping_columns) e il pannello si ridisegna solo nella striscia nuova (pixel identici al ridisegno completo a scale 1-2,25: test_nbm_ping_display);
- pulsanti delle bande nascoste non piu' mostrati e rinascosti ogni 100 ms; buffer di ZAP/NB2 da 43 a 1,4 MB; cascata in «Auto» disegnata dalla CPU sotto i 6 GB di RAM; Fast Graph disegnata solo se aperta (test_nbm_fastplot);
- IC8TEM: «in JT6M mi serve solo JT6M. in FSK441 mi metti opzionale con tickbox sulla GUI il decoder MSK144», «anche per JTMS ISCAT mi metti sulla GUI un tickbox per attivare pure il decoder MSK144»: in JT6M il decoder MSK144 di sottofondo (mskrtd) non gira piu'; in FSK441/FSK315, JTMS e ISCAT casella «Anche MSK144» nella riga di stato del display MS, salvata per modo, di serie spenta;
- misura (docs/V89-RISORSE.md): MSK144 a riposo col display MS da 20,8 a 7,9% di un core, JT6M con audio vero da 111 a 9,7%, privata circa -63 MB in MSK144 e JT6M; decodifiche dei WAV MSK144 con ZAP e NB2 identiche.
Brevi, FATTE il 11/12 (voce 210, ramo `v210-fsk441-n`), richieste di IC8TEM («studia e compila in una nuova sessione. magari questo motore lo chiami in altro modo mettendo una lettera nelle parentesi, scegli tu»; per lo scarto dei clic: «idea interessante, manda a compilare»):
- secondo decoder FSK441 «N» sullo stesso audio di MSHV (`widgets/NbmFsk441N.*`, `NbmFsk441NRunner.*`): FFT a 256 punti, rumore dal secondo piu' quieto, filtri adattati sui 4 toni, scorciatoie R26/R27/RRR/73, scarto di portanti/Tune/CW. Le righe trovate solo da N escono con «(N)» nella colonna delle annotazioni (come «(L)»), i doppioni di MSHV non si ripetono; registro verboso `FSK441-N`; pulsante «N» nella riga FSK441 del display MS, spento di serie (NBM/Fsk441MotoreN). Le righe (N) non fanno auto-sequenza, rapporto dai ping ne' PSK Reporter. Fonti lette sul web e riscritte: wstools di G4KLX (GPL-2.0+), fsk441.rs della PR #555 di sdroxide (FSK441-PLUS di Nythbran23, MIT), guida FSK441 di M1GEO;
- scarto degli impulsi corti nei due motori (`lib/nbm_impulse_reject.hpp`): via solo se corto (<= 25 ms), isolato, piatto, senza i 4 toni e senza simboli FSK441 nel clic e attorno; in MSHV prima di spec441. Riga `IMPULSO SCARTATO <utc> <t> s, <ms> ms, <dB> dB`; pulsante «No impulsi», acceso di serie (NBM/Fsk441ScartoImpulsi);
- misure: 300 periodi sintetici con un ping: MSHV 93 trovati, N 148, insieme 174; righe nuove (N) 123, di cui 6 false (MSHV 20 false su 160). WAV collaudo-v10-fsk441: 23 righe MSHV, 11 di N tutte doppioni, 0 nuove, 0 impulsi, 0 ping persi. Impulsi sintetici (40 periodi): MSHV false 12 -> 7, vere 6 -> 6; N vere 15 -> 15. CPU di N 21 ms per periodo da 30 s sull'i7, giudizio di un impulso 0,06 ms;
- prova a vista: per FSK441 il segnale di MSHV porta f0 e non il DF, e i doppioni uscivano come «(N)»; con MSHV in ritardo N perdeva il periodo: corretti (doppione da tempo e testo, un periodo in attesa come MSHV, fine dei clic sul display ignorata).
- aperto per IC8TEM: le righe (N) non contano come «DX sentito» e un RRR/73 visto solo da N non fa avanzare la sequenza.
Prova: test_nbm_fsk441n (anche NBM_FSK441N_BANCO=1 e NBM_FSK441N_WAV=<cartella>), test_nbm_impulse_reject, test_decoded_message_fields; a vista NBM_TEST_GUI=1 NBM_FSK441_DEMO=OH5K NBM_FSK441_WAV=<wav;wav>.
Brevi, FATTE il 11/12 (voce 210, ramo `v210-fsk441-n`), IC8TEM: «mettimi un tickbox per secondo decoder opzionale per FSK441»: casella **Secondo decoder FSK441 (N), opzionale** in Impostazioni › Generale (riquadro del comportamento) e casella **2° decoder (N)** al posto del pulsante «N» nella riga FSK441 del display MS. Stessa chiave NBM/Fsk441MotoreN, spenta di serie, allineate nei due sensi (le Impostazioni la rileggono a ogni apertura, all'OK il display la riprende). Il fumetto dice cosa fa, la CPU (circa 20 ms per periodo) e che le righe (N) non fanno avanzare la sequenza. Manuale it/en aggiornato. Nella stessa voce, dalla revisione: N parte solo quando MSHV ha finito il suo periodo (mai prima delle righe di MSHV). Prova: test_configuration_preferences (fsk441SecondDecoderFollowsKey), foto laytest.
Brevi, FATTE l'11/12 (voce 171 = voci 136 + 137 del piano del 10/12, ramo `v171-info-hamqth`), resto della voce 66 (8/12: vista compatta «Fumetto sul nominativo»; fonte «Tutti e due» (QRZ.com XML con abbonamento, altrimenti HamQTH)):
- vista compatta: passando col mouse sul Nominativo DX compare un fumetto con i dati della finestra Info nominativo (DXCC, continente, zone, distanza/azimut, QSO nel log, nuovo in grassetto), senza aprirla; nelle viste normale, MSHV e JTDX il campo non cambia;
- calcolo solo quando Qt chiede il fumetto, ultimo testo riusato se nulla e' cambiato, log letto al primo fumetto e liberato 60 s dopo l'ultimo; QRZ.com/HamQTH nel fumetto solo se la finestra li ha gia' in memoria (nessuna richiesta di rete in piu');
- HamQTH: maschera «Accesso HamQTH…» uguale a quella di QRZ.com (utente in NBM/HamQth/User, password nel portachiavi NBMODES-IC8TEM/hamqth, «Togli accesso»); si usa solo se QRZ.com non e' configurato; nessuna richiesta senza accesso; sessione rinnovata dopo 55 min o quando HamQTH la dice scaduta (un solo nuovo accesso); errori nel riquadro, mai popup;
- password con «+», «&» o «=» ora arrivano giuste anche a QRZ.com (prima il «+» diventava uno spazio).
Prova: test_nbm_callinfo (hamqthFakeXml, onlineChoiceAndUrls, hamqthClientGood, hamqthClientExpired, hamqthClientErrors, qrzWinsAndNoAccessNoRequest, oneRequestAtATime, compactTipText; rete FINTA, credenziali inventate), test_nbm_wae_ih9 (compactTip, cty.dat vero e log finto). La prova con un accesso HamQTH vero la fa IC8TEM.
Brevi, FATTE l'11/12 (voce 172 = ex 134 + parte MSHV della 138, ramo `v172-mshv-viste`), dal piano del 10/12 («nella vista MSHV con lingua tedesca a 960 px la frequenza è tagliata»):
- vista MSHV: se la fascia in alto non ci sta cedono, come nella compatta (voce 104), spazi, scritta «DXCC…», «nessuna radio», «● NN dB», pulsante Locatori e DXCC, cifre da 18 a 14 punti, W&P; prima nella MSHV cedevano solo spazi e scritta e in tedesco a 960 px la frequenza restava «144,174»;
- nella MSHV il livello e' la scritta «● NN dB» e non la barretta: il Fitter conta solo i pezzi della vista di adesso, e al cambio di vista il segno di «ceduto» dell'altra vista si toglie senza rimostrare niente;
- la riga LAYOUTDBG fascia dice anche se nella MSHV «● NN dB» si vede;
- nella MSHV la scritta della radio («nessuna radio», CAT, riconnessione) ha lo stato anche nel suggerimento, perche' puo' cedere il posto;
- revisione avversaria: il livello della vista conta sempre come visibile nel conto (lo rimostra l'aggiornamento della fascia), prima al cambio di vista o allo scalino 3/4 la scelta scendeva e risaliva; nuova prova switchNarrow. Restano da decidere con IC8TEM: se uno stato rosso (CAT o scheda audio in riconnessione) debba non cedere mai; nella MSHV in MSK144/FSK441 la tendina del periodo RX allunga la fascia (vedere nelle foto).
Prova: test_nbm_compact_bar_fit (mshvOldCutsFrequency, mshvFits it/de/en/fr/ru a 960 e 1366, switchViews, switchNarrow); foto in --test-mode NBM_GRAB_VIEW=mshv a 960x700 e 1366x768/728 (`v172-shots`).

Brevi, FATTE il 11/12 mattina (voci 250-256 e 260, ramo `v250-jtdx-rc9`), richiesta di IC8TEM dopo lo studio di JTDX 2.2.160 rc9 (`NBMODES-build/memoria/studio-jtdx-rc9.md`): «da 250 a 255, poi anche 256 260 261»:
- 250: Impostazioni › Generale (riga sotto il watchdog) «Ferma la TX se il DX non è decodificato per N periodi» (0 = mai, di serie): conta i periodi di TX FT8/FT4/FT2 in sequenza automatica in cui il DX non è stato decodificato per niente (anche verso altri, anche righe tardive); a N (minimo 2: con 1 una riga decodificata tardi fermerebbe la TX) spegne Abilita TX e lo scrive nel registro verboso; il mittente dei messaggi composti del Fox («K1ABC RR73; W9XYZ <KH7Z> -10») è il Fox.
- 251: «Pausa mentre il DX lavora un'altra stazione» (accesa di serie; spenta di serie dalla revisione 1.9.0, vedi in testa): in Tx1/Tx2, se il DX manda a un altro, NBMODES non trasmette e riprende a RR73/73/CQ o dopo 4 periodi; «CQ direzionali solo se per me» (accesa): le risposte automatiche saltano CQ NA/EU/... di un altro continente, CQ DX del mio continente, CQ 145.
- 252: tre filtri nuovi (menu dei filtri e pillole nella finestra Filtri): nominativi <...>, DXCC sconosciuti, solo CQ/RR73/73; i messaggi con il mio nominativo e il DX in corso restano visibili.
- 253: Decodifica › «FT8/FT4: decodifica solo dentro il filtro RX della radio» (spenta di serie): bordi del filtro dal TCI (filter_band); con Hamlib no, perché dà solo la larghezza e con IF shift/PBT il filtro sarebbe nel posto sbagliato (revisione).
- 254: Impostazioni › Radio (solo TCI): «Buffer audio TX» (tx_stream_audio_buffering, 0 = non si manda). L'audio TCI a 12000 Hz NON c'è: il generatore TX del TCI è scritto per 48000 Hz e la TX uscirebbe 4 volte più lenta o muta (trovato dalla revisione); resta da fare.
- 255: l'avviso/colore «nuovo stato» c'era già (Notifiche); nuovo: campo ADIF STATE per K/KL/KH6 dal locatore, solo se lo stato è sicuro.
- 256: con «Consenti a NBMODES di regolare l'AGC» (TCI) il guadagno RX lasciato su una banda torna quando ci si ritorna (memoria della sessione).
- 260: Strumenti › «Messaggio QSY...»: frequenza e modo -> testo libero «QSY 14080 FT4» (13 caratteri) in Tx5, senza trasmettere.
- 261 (due nominativi non standard come MSHV): NON fatta, rimandata (formato MSHV da verificare).
- Import da JTDX: HideMsgsWith2ndCallAsHash, HideMsgsWithUnknownDXCC, ShowCQRRR73MsgsOnly, SeqHaltTxReplyOther, StrictDirectionalCQ, TCI_Audio_buffering, UseRigRXbwInfo.
- Prove: `test_nbm_jtdx_rc9` (nuova), `test_decode_output_plan` (slot `jtdxRc9FiltersVoce252`).

Brevi, FATTE l'11/12 sera (voce 291, ramo `v291-nascondi-filtri`, da rel190), IC8TEM con la foto della vista JTDX: «mi metti un tickbox che faccia scomparire le righe del wanted»:
- vista JTDX: casella «Nascondi» accanto a «Ricercati» che toglie le tre righe nominativi/locatori/paesi sopra Frequenza RX; i filtri restano attivi, la scelta resta fra un avvio e l'altro (`NBM/Jtdx/HideFilterRows`, spenta di serie).
- Prova: foto in --test-mode (`NBMODES-build/foto-v291.sh`, `v291-shots/`) a 1440x900, 1366x768 e 1024x768, righe visibili e nascoste; confronto con la 1.9.0 a 1024x768: colonna destra invariata.
Brevi, FATTE il 11/12 sera (ramo `v300-udp-easylog`), segnalazione del tester IW1DQS («flusso di dati su porta 2237 con messa a log automatica non giunge a easylog») e richiesta di IC8TEM («aggiungi l'opzione per presentarsi come WSJT-X sulla UDP»):
- Analisi: col log automatico (e a mano, Multi Answer, voce 5) `acceptQSO` manda sempre i messaggi 5 (QSOLogged) e 12 (LoggedADIF) al server UDP, come WSJT-X 3.3; la voce 236 non tocca la destinazione principale; il server secondario N1MM c'e' ancora. Differenza rimasta: il nome del client e' «NBMODES-IC8TEM», e un programma di log che accetta solo «WSJT-X» scarta tutto. Seconda causa possibile, da far controllare al tester: «Solo contest» acceso di serie col log automatico (fuori dai contest compare la finestra e, senza OK, non parte niente).
- Nuova casella **Presentati come WSJT-X sulla UDP** in Impostazioni › Segnalazioni (chiave NBM/UdpIdWsjtx, spenta di serie): il nome del client diventa «WSJT-X» con lo stesso suffisso di --rig-name/--test-mode («WSJT-X - IC7300»). Vale subito: Close col vecchio nome, heartbeat e Status col nuovo (i doppi clic sulle righe gia' mandate continuano a funzionare). Il fumetto avverte di non usarla se anche WSJT-X manda allo stesso server.
- Nel registro verboso, all'avvio, riga «UDP: client … verso indirizzo:porta» (e ADIF N1MM se acceso), per i log dei tester.
- Prova: `test_message_client_adif` (slot `udp_client_id_as_wsjtx`, `set_id_switches_logged_qso_to_wsjtx`).
Brevi, FATTE l'11/12 (voce 310, ramo `v310-parametri-avvio`), IC8TEM: «comandi testuali», poi l'elenco dei parametri di YA-ROT («--help / -h: elenco dei parametri», «--version / -v: solo la versione, per esempio YA-ROT 0.7.3», «--view-cfg: dove stanno le cose (cartella del programma e dei dati, file delle impostazioni, log giornalieri, errori, CALL3.TXT). Mostra anche il rotore configurato, i dati della stazione, se la prima configurazione è fatta e le porte seriali trovate», «--force-setup: all'avvio riapre la finestra di benvenuto, con le impostazioni attuali già compilate», «oltre a rig name che già mi sembra tu abbia»):
- --help, --force-setup e --rig-name c'erano gia' (voce 147); --force-setup apre il benvenuto e da li' le Impostazioni con i valori attuali.
- --version mostra nome e versione («NBMODES-IC8TEM 1.9.0»), non piu' solo il numero.
- --view-cfg in piu': copie giornaliere (verbose-archive) e vecchie (verbose-logs) del registro verboso, rapporti di errore (CrashReports), CALL3.TXT, radio CAT configurata con porta seriale / indirizzo di rete / indirizzo TCI (al posto del rotore di YA-ROT), nominativo e locatore, prima configurazione fatta si'/no, porte seriali trovate (solo elencate, nessuna aperta). Testo nella lingua dell'operatore (contesto NbmViewCfg, italiano in wsjtx_it.ts). Resta in sola lettura e funziona con l'istanza aperta e in aria. Testo in `widgets/NbmViewCfg.cpp` (funzione pura). Prova: test_nbm_view_cfg.

Brevi, FATTE il 11/12 sera (ramo `v330-crediti-superldpc`), richiesta di IU8LMC tramite IC8TEM: la dicitura «con assistenza di Claude (Anthropic)» accanto a superldpc lo faceva sembrare opera di Anthropic, il credito spetta a IU8LMC. Tolta da Informazioni (`widgets/about.cpp`, `translations/wsjtx_it.ts`), `README.md`, `docs/PROVENIENZA.md` e `lib/superldpc/ORIGINE.txt` (anche «commit di Claude»); resta solo Martino Merola IU8LMC (versioni AVX2 e SSE2). Poi IC8TEM: «però occhio che anche il LDPC non è di salvatore raccampo», «fai bene le ricerche prima»: ricontrollata la storia git di Decodium (Detector/fastldpc e Detector/superldpc): tutti i commit di sviluppo sono nel repository di IU8LMC, quelli di elisir80 (9H1SR) sono commit di rilascio; tolto anche «rilasci di Salvatore Raccampo 9H1SR» e «e collaboratori» dalle righe di provenienza dei file di lib/superldpc. Va nella prossima release pubblica. Le frasi «scritto con l'aiuto di Claude» sul codice di IC8TEM restano. Prova: lrelease it 5859 finite, 0 non finite; lupdate su about.cpp 0 stringhe nuove.
Brevi, FATTE il 11/12 (voce 280a, ramo `v280-flex-dax`, per la 1.10.0; **scritte, ancora da compilare e provare**). IC8TEM: «da MSHV ci sono le schede audio per flexradio. studia se inserirle come elenco delle schede audio o no», poi sullo studio (`memoria/studio-flex-audio.md`) «Sì, procedi»:
- niente voci in piu' nell'elenco (come le «Flex Native» di MSHV): le DAX di SmartSDR sono normali schede di Windows;
- Impostazioni › Audio, sotto le schede: con una radio «FlexRadio 6xxx» o «FlexRadio SmartSDR Slice A…H» il pulsante «Usa le DAX» (RX del canale della slice, A = 1 …, e DAX TX; una DAX RX gia' scelta resta; niente cambia da solo, si salva con OK, Annulla scarta); con le DAX scelte, una riga di aiuto; se non ci sono, lo dice;
- l'elenco delle schede si legge solo con una radio Flex e le DAX non ancora scelte: costo zero per gli altri;
- 280b (audio Flex in rete senza SmartSDR, voce V13) in sospeso finche' non c'e' un tester con un Flex.
Prova: test_nbm_flex_dax. Mai provato con un Flex vero.

Brevi, FATTE l'11/12 (voce 180, ramo `v180-t1-secondo-giro` da lavoro-locale 28040c859, non unito), T1 secondo giro, punti ancora aperti di `docs/note-lavoro/T1-piano-secondo-giro.md` (#1-#7 gia' in 3ff27d41c; #8 e #18 non si fanno), un commit per punto con le misure prima/dopo (programmi di prova sulle copie dei file veri: 55.960 QSO, 238.810 utenti LoTW, CALL3.TXT):
- #9 sotto-decoder MSHV liberati con il decoder (distruttore che aspetta il thread al massimo 5 s; release() che cancella a thread fermo): prima +25,8 MB prenotati e +6,6 MB veri a ogni ciclo FT8+FT4, dopo 0;
- #10 solo la parte sicura: banda e modo condivisi fra i QSO, 6,41 -> 0,86 MB; i 15 indici restano (troppe ricerche da riscrivere, rischio medio);
- #11 CALL3 letto riga per riga senza la lista di tutte le righe: picco dell'aggiornamento 703 -> 596 MB (-107 MB), stesso file risultante; il resto del picco e' nelle mappe della fusione (giro successivo);
- #12 utenti LoTW in vettori ordinati e una sola copia, 7,29 -> 2,73 MB;
- #13 stati JTDX per locatore in vettori ordinati, 13,06 -> 0,71 MB, picco all'avvio +21 -> +0,7 MB, risultato identico su 92.754 voci;
- #14 produttore audio senza dec_data_t intero, -4,84 MB prenotati per sorgente;
- #15 linee del mouse della cascata senza pixmap, 0,213 -> 0,018 ms a ridisegno, -2,4 MB;
- #16 la cascata sposta solo la parte visibile, 0,133 -> 0,038 ms a riga (1000 px); larghezza 2048 lasciata (serve a plotsave);
- #19 stili rifatti solo se cambiano (0,421 -> 0,004 ms/s), orologio NTP da 250 ms a 1 s; tick di 200 ms, pillole delle bande e bozzetto non toccati;
- #20 niente copia di ss/savg/sred nei modi che non li leggono (-0,95 ms e 4,8 MB di pagine a richiesta);
- #21 «lavorato oggi/ieri» con un indice invece di due regex, 19,38 -> 0,106 ms a periodo, stessi risultati.
Lasciati, con il motivo: #17 (limitare la fase tardiva perde decodifiche: serve la decisione di IC8TEM e una misura sul PC lento); #22 (casi rari, solo se usati); rilascio del motore della fase tardiva al cambio FT8<->FT4 (si perderebbero i nominativi hash); `lib/jt65_host_support.f90` resta a 10.000 righe come WSJT-X (con 296.000 nominativi salirebbero CPU e decodifiche false).
Prova: test_nbm_txlog_index (nuova) verde; tutti i file toccati passano il controllo di sintassi con i flag della build (-Werror); revisione avversaria (nessun difetto grave, tre minori corretti). Build completa e ctest: partiti l'11/12 alle 9.20 a -j 1 con 17 build di altre sessioni, sospesi alle 12.28 per la 1.9.0, da finire dopo (`bash build-v180.sh ctest`): la T1 entra nella versione dopo la 1.9.0.
