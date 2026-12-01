# Note delle versioni di collaudo precedenti (rc2 - rc4q)

1.0.0-rc4q (30/11 notte). Barra di stato tolta definitivamente: il numero di decodifiche di WSJT-X
si sommava tra periodi (azzerato solo al passaggio 50, il decoder NBM chiude al 49); vale quello in alto.
Riquadro Stato: potenza TX e ROS (non piu' accanto a Vol TX), ricezione/trasmissione, periodo n/15 s,
watchdog WD e ultimo messaggio trasmesso. Fascia bande: «Bande: File › Impostazioni › Frequenze»
cliccabile, apre la scheda giusta. Log verboso: testo di ogni TX con contatore del watchdog e riga WATCHDOG.

1.0.0-rc4p (30/11 sera). N2: le righe grigie delle decodifiche dubbie erano troppe e, controllate in aria,
buone: la regola e' tolta dallo schermo. La rete scrive solo nel registro dettagliato («N2 DUBBIA»), per
riaddestrarla sui dati veri.

1.0.0-rc4o (30/11 sera). Caccia W&P+ (bozzetto approvato, funzioni studiate da WSJT-Z di SQ9FVE e
collaboratori): pulsante con spia e ⚙ nella scheda QSO, riga di stato, opzioni come il bozzetto. Coda di
priorita' con Ctrl+doppio clic (▶ n a fine riga), 📶 per chi ti riceve su PSKReporter; Pounce; a fine periodo
sceglie chi chiamare (nuovo DXCC, quadrato o banda, SNR minimo, LoTW, continenti), mai doppi sulla banda;
Auto CQ, Auto Answer, alternanza; limite di QSO, ascolto senza TX, RR73 rapido (doppio clic su Tx2), stop
se non tocchi nulla. Ogni scelta nel registro dettagliato (righe CACCIA).

1.0.0-rc4n (30/11 sera). Stati USA come JTDX: il file state_data.bin del team JTDX e' incluso; con il
locatore a 6 caratteri lo stato esatto, con quello a 4 anche i quadrati a cavallo («KS-MO»). Messaggi
della DXpedition su due righe: anche la seconda riga ha ora, dB, DT e DF. Testata dell'Attivita' di banda:
contate tutte le decodifiche, anche quelle filtrate («36 decodifiche (28 mostrate)»). Casella «Nascondi
gia' lavorati» sulla schermata principale, accanto a «Solo stazioni LoTW». Tolto l'elenco delle colonne a destra nella testata.
Bordo fra i due pannelli delle decodifiche stretto e visibile, blu al passaggio del mouse.
Cornice di 5 pixel attorno alla finestra principale; su Windows la presa per ridimensionare le finestre
si allarga di 6 pixel verso l'interno, sopra la cornice.

1.0.0-rc4m (30/11 sera). N1 con una seconda rete che stima se una zona MSK144 si decodifica: il periodo
si taglia a 1,5 dB, le zone si ordinano per probabilita' e si provano le prime 4; su 60 periodi simulati
48/60 decodificati come la decodifica Deep del periodo intero, con il 4% della CPU. Ascolto a banda larga
HF: «Segmento intero» mette un canale ogni 2,8 kHz su tutto il segmento digitale della banda; la riga di
stato dice quanti periodi il PC non riesce a decodificare in tempo.

1.0.0-rc4l (30/11 sera). N2: una rete piccola stima le decodifiche FT8/FT4 false e le mostra in grigio
con ⚠ (Colori › Decodifiche dubbie: mostra / grigie / nascondi); mai giudicati i messaggi per me, quelli
della DXpedition, i portatili e il testo libero normale; ogni riga dubbia nel registro («N2 DUBBIA»).
Su dati simulati: 50 false su 51 riconosciute, 1 vera su 4467 persa. N1 nel display MS: la rete taglia
il periodo a 2 dB invece di 4 e sceglie fino a 12 zone: 43 periodi su 60 decodificati invece di 39,
con il 2% della CPU della decodifica Deep del periodo intero.

1.0.0-rc4k (30/11 pomeriggio). T1, meno memoria: il buffer audio di ricezione non diventa piu'
tutto residente all'avvio (43 MB per 30 minuti di audio, di cui in FT8 servono 15 secondi): circa
40 MB in meno per NBMODES, stesse decodifiche e stessa CPU. Prova facoltativa con Hamlib 5
(compilazione separata «-h5»).

1.0.0-rc4j (30/11 ore 9). Aiuto › JTDX in parallelo (confronto): NBMODES apre JTDX con una copia della sua
configurazione senza CAT ne' PTT (VOX), senza UDP e PSKReporter; nel registro le decodifiche di JTDX e,
per ogni periodo, il confronto (in comune, solo NBMODES, solo JTDX). Alla chiusura JTDX viene chiuso e la
copia cancellata: JTDX.ini originale non viene mai toccato. Se la voce resta attiva, JTDX riparte
all'avvio. Nel registro anche ogni decodifica di NBMODES per intero (righe «RX»).

1.0.0-rc4i (30/11 ore 8). Doppio clic su una riga con il pallino LoTW: di nuovo ricopia nominativo e
locatore (il pallino veniva letto come parte del messaggio). Entita' DXCC scritta su ogni riga, anche
sui rapporti. Registro dettagliato: caratteristiche del PC all'avvio e, a ogni decodifica, righe per
sistema (normali, AP, bassa fiducia, drift) con RAM e CPU di programma e decoder. Locatori e DXCC:
i confermati si leggono dai campi LoTW del log (aggiungere lotwreport.adi alle fonti dello storico).
Nel registro: ogni messaggio per me con l'esito dell'auto-sequenza (SEGUITA / NON SEGUITA) e ogni
doppio clic con nominativo e locatore letti.

1.0.0-rc4h (30/11 mattina). Carattere Inter di YA-NEC (13 px) in tutta l'interfaccia, anche se nella
configurazione era salvato un carattere di sistema. Installatore: la finestra si chiude subito dopo
«Chiudi» mentre NBMODES parte. Finestra Filtri con tutte le voci del vecchio menu Decodifica › Filtri
(menu tolto). Locatori e DXCC con lo stato del log come JTDX. Messaggi della DXpedition su due righe con
tratteggio. Segno «mi ha ricevuto» a scelta: linea gialla, linea spessa, rombo. Dallo stesso mittente
nello stesso periodo resta solo l'ultima decodifica. ROS: stop con due letture alte di fila. CAT IC-7300:
l'errore Hamlib «no_xchg» all'avvio non ferma piu' il collegamento. PSKReporter interrogato ogni 10 minuti.
DXpedition fuori dal modo Hound: «A RR73; B <FOX> -10» chiude il QSO in automatico (73 senza intervento).

1.0.0-rc4g (consegna lunedi' 30/11 ore 7:00). Tutto della rc4f piu': finestra «Locatori e DXCC» come
quella di JTDX (bozzetto approvato: FT8, FT4, Altri, Totale per banda; righe verdi = quadrato nuovo,
viola = DXCC nuovo; solo confermati LoTW); watchdog TX sulla finestra principale; Monitor sempre verde.

1.0.0-rc4f (consegna lunedi' 30/11 ore 7:00). Bozzetto Main-comandi approvato: i comandi della finestra
«Altri comandi» nella scheda del QSO (Tx pari/1°, Blocca Freq Tx, Tx/Rx, Rapporto, Auto Seq, CQ:, Genera
messaggi standard, Log QSO, Cancella, Ignorare, CQ/73, BP, Menu'; Az/km con Ricerca e Aggiungi; Stop tra i
pulsanti grandi). Rapporto delle decodifiche nella testata (numero, consegna dopo la fine del periodo, DT
medio). Orologio UTC in basso a destra con lo scarto dal server NTP. Casella «Solo stazioni LoTW». Stile e
carattere di YA-NEC anche nella finestra principale. Barra del periodo rossa in trasmissione. Icona NBM nel
popup di chiusura e nelle finestre. Fox e Hound non tradotti. DX cluster: «Invia spot» si collega da solo se serve.

1.0.0-rc4e (29/11 notte). IC-7300: l'audio parte insieme al PTT (nella rc4d arrivava 1,7 s dopo).
Stile YA-NEC per tutte le finestre di dialogo (Filtri a schede, Impostazioni, tendine, caselle, pulsanti).
Pillole delle bande e barra del periodo non piu' tagliate.

1.0.0-rc4d (29/11 notte). Pulsante Tune nella fila grande con menu a tendina (10/30/60 s o fino a stop).
Orario UTC e periodo come JTDX (1o pari / 2o dispari, secondi; verde quando e' il mio periodo TX).
Spettro mai appiattito; Guadagno e Zero della colorazione nella testata. Configurazione unica: menu
Configurazione tolto, istanze multiple con avvio -r <radio> (se un'istanza e' gia' aperta chiede il nome).
Finestre strette: modi e bande vanno a capo, pillole larghe quanto il testo, pulsanti non sovrapposti.
Utente LoTW: nessun colore della riga, pallino a destra. Installer: cartella C:\NBMODES-IC8TEM.
FT2 nell'ascolto a banda larga. IC-7300: la TX non si ferma piu' dopo 1,5 s senza audio (lettura del modo durante la trasmissione); registro dettagliato del motivo di ogni arresto della TX, del modo della radio e dell'avvio audio.

1.0.0-rc4c (29/11 sera). Doppio ascolto SDR + radio sulla stessa frequenza (popup 7 del bozzetto):
decodifiche unite, "S" = solo dall'SDR; riga nel menu Decodifica. Ascolto FT8/FT4 a banda larga in HF
dall'SDR (Strumenti): elenco di frequenze FT8 e F/H delle spedizioni, DXCC nuovo evidenziato, doppio clic
= QSY. IC-7610 diretto: I/Q della porta [USB 2] con il driver FTDI D3XX del pacchetto Icom (le ExtIO per
HDSDR sono a 32 bit e non si possono usare da NBMODES a 64 bit: ora lo dice). I/Q da scheda audio stereo
(FUNcube, Softrock, FiFi-SDR). MSKMS di MSHV in ricezione e trasmissione. Decoder di MSHV piu' leggero
(FSK441 e modi MS: 14 MB invece di 104). SDR: quelli comandabili li serve NBMODES, gli altri SDRangel
(programma separato, in arrivo); scritto in README, Informazioni su e Sorgente SDR.

1.0.0-rc4b (consegna anticipata del 29/11 sera: contiene anche parte di mer 2/12, gio 3/12, ven 4/12).
Display MS: ZAP delle portanti e NB2 che risparmia i ping (MSK144); rete neurale N1 per trovare i ping
(casella Auto); finestra Aiuto > Risorse (CPU e RAM di programma e decoder).
Modi MS di MSHV (LZ2HV) in ricezione e trasmissione: JTMS, FSK441, FSK315, ISCAT-A/B, JT6M, dalle pillole
della fascia dei modi o dal display MS; righe in Attivita' di banda e in ALL.TXT col nome del modo.
Ricezione da SDR al posto della scheda audio (File > Sorgente SDR, la TX resta sulla radio): SDRplay RSP
(API SDRplay non inclusa, da sdrplay.com), ExtIO (Windows, anche l'I/Q dell'IC-7610 con la DLL Icom
non inclusa), TCI I/Q (ExpertSDR/SunSDR), file WAV I/Q; offset del transverter (es. centro 28,350 MHz,
offset 116 MHz). Doppio ascolto: secondo canale dallo stesso I/Q (es. FSK441 a 144,370 con MSK144 a 144,360) col
decoder di MSHV e secondo display MS, senza comandare la TX; anche con la radio come ricevitore principale e l'SDR
solo per il secondo canale (popup 7). Da provare con l'RSP1 e l'IC-7610 reali.

1.0.0-rc4a (anteprima della rc4 per i collaboratori fidati).
Novita': finestra principale come il bozzetto Main (Tx1-Tx6 senza pallini, prossimo messaggio evidenziato,
barretta di livello verde/rossa, Vol RX e Vol TX, finestra Altri comandi da Vista o Ctrl+Shift+A); nei modi
MS barra di livello come MSHV con 0 dB di riferimento e AGC spento (popup e comando CAT Hamlib).
Bozzetto WSPR alla lettera: spot con nuovo quadrato, nuovo DXCC, record di distanza, gia' ricevuto barrato;
"Chi ti ha ricevuto" da WSPRnet (sola lettura); ciclo di 2 minuti; scheda Trasmissione; griglia dei salti
di banda; Mappa spot. Finestra Spettro come il bozzetto (tavolozza Blu notte, etichette RX/TX, finestra FTOL).
Colori come JTDX su tutte le righe: gia' lavorato verde e barrato (modificabile), nuovo prefisso, nuovo nel
gruppo di bande, colori propri per HF/VHF/UHF/Up, Ricercato (W&P) e DXpedition con elenchi, decodifica
incerta in grigio, righe del DX con altri in grigio, sottolineato giallo PSKReporter, segno LoTW, CQ diretti.
Recupero del drift FT8 come MadModem (IZ6NNH), da 144 MHz, righe con "d". Q65: correzioni 1-7.
FT8 Activity del mercoledi' (Strumenti). Primo avvio: importazione QSO da QLog/Log4OM/ADIF.
Offset del transverter separati RX/TX; ROS massimo e ALC coordinato con Vol TX; server rigctld (127.0.0.1:4532).
Italiano e inglese completi. JT9 e QRA64 tolti. Test di collaudo automatici al primo avvio (righe COLLAUDO
nel log verboso, Aiuto > Test di collaudo). Sonda GPU in un processo separato.
Nuovo: Q65 Pile-up (menu Decodifica), noise blanker NB2 "con e senza" e AP storico (FT8),
server TCI per gli altri programmi (Strumenti, ws://127.0.0.1:41001), menu Decodifica con carico CPU,
avviso di trasmissione fuori dai limiti di banda, filtri DXCC/quadrati/continenti (casella Filtri),
DX cluster in finestra separata con impostazioni e spot dal tasto destro, importazione da MSHV-IC8TEM
voce per voce (menu File), aircraft scatter (Strumenti: finestre ADS-B verso il DX, avviso, messaggio KST),
credenziali nel portachiavi del sistema, display meteor scatter del bozzetto PingMS (MSK144, clic sui ping),
ALL.TXT mensile, WAV salvati conservati N giorni, finestre per famiglia di modi.
Non ancora presenti: popup 3 (dati LIVETROPOVHF per l'AS), 7 (doppio ascolto RSP1 + radio),
9 (SDRangel), decoder SD di MSHV.

1.0.0-rc3: finestra principale fedele al bozzetto Main. Menu File, Configurazione, Vista, Decodifica,
Strumenti, Aiuto (Salva dentro File; Modo e Filtri dentro Decodifica). Pulsanti a pillola, bande con l'unita'
(160 m ... 2 m, 70 cm). Pannelli "Attivita' di banda" e "Frequenza RX" con le colonne nella testata.
Scheda QSO: frequenza grande, profilo radio, radio, TRV, DX Call e Locatore, Tx1-Tx6 in griglia 2x3,
pulsanti grandi Abilita TX, Ferma TX, Monitor, Decodifica; sotto, in riga, gli altri comandi di WSJT-X
(Tx even, Hold, Tx/Rx Hz, Report, Auto Seq, CQ, Tune, Log QSO, banda...). Ora UTC nella scheda Stato.
Colori delle decodifiche del bozzetto Colori (stile JTDX): testo nero per i CQ, rosso per chi chiama me,
grigio per gli altri; sfondo per cio' che e' nuovo (DXCC magenta, zona CQ ocra, zona ITU oliva, quadrato
turchese, nominativo giallo oliva; piu' chiaro "sulla banda"); la mia TX gialla. Palette chiara o scura
secondo il tema; restano modificabili in Impostazioni > Colori (anche i preset "NBMODES colors").
Nuovo cursore "Vol RX" (-20..+20 dB) accanto a Pwr: guadagno di ricezione prima della decodifica,
per scheda audio e per TCI, salvato.
Riquadro rosso degli errori sopra i pannelli: errori della scheda audio, della radio (CAT/COM) e
"Nessun audio in ricezione" dopo 10 s di silenzio, con la sorgente (scheda o TCI). Tutto anche nel log verboso,
insieme al nome e al formato della scheda audio aperta in ricezione.

1.0.0-rc2: TCI con ExpertSDR. Lo split acceso da ExpertSDR al cambio banda viene rispento
(niente piu' "Emulated split mode requires rig to be in simplex mode", la radio resta collegata
e segue la banda, il TX non esce sul VFO B). PTT durante la riconnessione: attesa fino a 3 s.

1.0.0-rc2 (versione per i collaboratori): finestra principale come il bozzetto approvato.
Barra unica con titolo, menu, Apri spettro e Apri display MS; fasce Modo e Banda; pannelli
Attivita' di banda e Frequenza RX; scheda con frequenza, profilo radio, transverter, DX, Tx1-Tx6
e pulsanti; colonna Decodifica, Q65 Pile-up, Stato; legenda. Modi e funzioni del bozzetto
non ancora disponibili sono grigi ("in arrivo").
Log dettagliato sempre attivo: NBMODES-verbose.log (File > Apri cartella dei log), da inviare a IC8TEM.

Collaudo5b: audio TCI misto come MSHV. Due caselle separate, "TCI audio RX" e "TCI audio TX", senza riavvio:
RX dal TCI e TX dalla scheda audio (o cavo audio virtuale), o viceversa, o entrambi TCI, o entrambi scheda audio.
Con ExpertSDR il PTT chiede la sorgente TCI solo se il TX passa dal TCI. L'instradamento scelto e' scritto nel log verboso.

Collaudo5: correzione TCI. TCI-client1/2 di nuovo riconosciute come radio TCI: casella "Use TCI Audio" visibile,
audio e PTT via TCI. Se il PTT non puo' partire (programma SDR non avviato o non pronto) ora compare un messaggio.
Log verboso di collaudo: tutto quello che succede (comandi TCI/CAT, audio, decoder) va in NBMODES-verbose.log,
nella cartella aperta da File > Apri cartella dei log, la stessa di ALL.TXT (sottocartella verbose-logs per i file precedenti, max 10 x 10 MB).

Collaudo4: nuova interfaccia dai bozzetti (barra NBMODES-IC8TEM, fascia dei modi, temi Chiaro/Notte/Nero/Pastello azzurro/Scia meteorica
in Vista > Tema, carattere Inter incorporato al 90%, pulsanti di banda e di modo con i colori del tema).
TCI: radio "TCI-client1" e "TCI-client2", ognuna con il proprio indirizzo (40001 ExpertSDR3/SunSDR, 50001 Thetis); "#2" in fondo
all'indirizzo sceglie il secondo ricevitore. JT4 tolto dai menu.

Collaudo3: tutto con il nome NBMODES (installatore NBMODES-IC8TEM 1.0.0 in C:\\NBMODES-IC8TEM, nbmodes.exe,
nbmodes-decoder.exe, schermata d'avvio e Informazioni con i crediti). Non tocca WSJT-X ne' il PATH.
Se e' installata la versione con i nomi di WSJT-X ("wsjtx 3.3.0" in C:\\wsjtx), disinstallarla prima: le impostazioni restano.

Novita' rispetto a collaudo1:
- FT8: decoder multithread (JTDX ft8var) di default + passaggio in piu' superldpc (Decodium, GPLv3)
- Q65: forma dello spread (Gauss/Lorentz/entrambe) e unione dei bin x2/x4 per spread larghi
- Adattamento automatico al computer (CPU, Windows, monitor) e popup di chiusura
- Icona NBMODES
- Elenco esclusi senza limiti, con call barrati; "Nascondi chi non usa LoTW"
- CSV LoTW e CALL3.TXT aggiornati ogni giorno (regole LIVETROPOVHF), locatori mancanti da G7VRD
- Decoder adattato alla potenza del PC (menu Decodifica)
- RAM: aree audio occupate solo quando servono (finestra a riposo ~180 MB invece di ~280), elenco LoTW compatto
- FST4, FST4W e JTTY tolti dai menu; thread FT8 "Auto" secondo la RAM (2 con 4 GB, 4 con 8 GB)
- GPU: rilevata all'avvio; waterfall e spettro in OpenGL quando conviene (menu Visualizza)
- Con RAM libera sotto 500 MB: riduzioni automatiche a gradini

Da collaudare: FT8 e FT4 in HF.
