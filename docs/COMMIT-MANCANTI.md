# NBMODES-IC8TEM – commit mancanti

Qui solo il lavoro che manca. Le voci completate sono state tolte il 31/12/2026 (IC8TEM: «cancella da questo MD i commit completi»): stanno in `docs/REQUISITI-IC8TEM.md` e nella storia di git (`git show b36582cc6:docs/COMMIT-MANCANTI.md`).

## Domande e risposte del 30/12 sera (IC8TEM: «fammi 4 domande…», «fammi 16 domande su zone oscure del programma»)

Decise da IC8TEM: le domande non si rifanno. Senza altra indicazione sono per la 1.19.0; per la 1.18.0 ci sono 841, 857, 858 e 870.

- **860-861**, FT4. Risposto no: ripetizioni separate dall'FT8, avviso «DX attivo anche in FT8».
- **876**. Il Monitor che si riaccende al ritorno della radio resta «come oggi»: quel punto della 591 è chiuso.
- **865-866**, Q65 EME. Risposto no: riga fissa coi dati della Luna. Priorità del Q65: EME.
- **867**. Risposto no: log in comune fra due PC.

**Decoder FT8** (IC8TEM: «fammi 16 domande per ottimizzazione e miglioramento decoder ft8»). Priorità: «Più segnali deboli», fino al 25% di CPU in più sui PC veloci, niente in più sui PC vecchi. Ogni voce entra solo con righe vere in più e nessuna falsa in più, misurate.

- **[1.19, FATTA il 30/12, non provata in aria] 888**, metrica di Bessel in aggiunta alla fase tardiva, automatica sui PC veloci (dalla 762).
- **[DA FARE, 1.19, decisa il 31/12] 925**, motori MSHV: ognuno impegna circa 390 MB e ne usa circa 70. Ridurre la memoria impegnata, conta sui PC da 4 GB («Sì, nella 1.19»). MSHV non si spegne mai e le decodifiche restano identiche.
- **[1.19, FATTA il 31/12, non provata in aria] 889**, fase tardiva anche sull'audio ripulito (dalla 762); IC8TEM: «Sì, mettila», «Sì, solo PC veloci».
- **[1.19, FATTA il 31/12 col tempo di oggi; il tempo in più non si fa: IC8TEM ha scelto la 889] 890**, segnali sovrapposti: sottrazione più precisa, studio e misure.
- **[DA FARE] 763**, passaggio coerente: si comincia dal QO-100.
- **[DA FARE] 897**, registrazioni da raccogliere: 6 metri in sporadico e QO-100.
- Risposto no: media FT8 su più periodi, recupero del drift più esteso, righe (L) spostate nel loro periodo.

**Meteor scatter** (IC8TEM: «fammi 16 domande per migliore decodifica msk144 e fsk441»). Priorità: «Più ping deboli». Le prove entrano solo con righe vere in più e nessuna falsa in più.

- **[DA FARE] 901**, MSK144: fase mobile anche nel decoder MSHV, dopo i riscontri in aria della 828.
- **907**, FSK441. La somma delle ripetizioni dentro lo stesso ping è stata misurata e **non entra**: banco `tools/ms_bessel/banco_fsk_filtro.cpp`, ping finti da 200, 300 e 500 ms fra -1 e 2 dB, 15 scene da 40 periodi: 0 messaggi giusti in più oltre ai 457 letti oggi, e una sola riga proposta, sbagliata.
- Risposto no: somma fra ping diversi (resta il divieto), messaggi Sh accesi da soli.

**Correzione d'errore (LDPC)** (IC8TEM: «fammi 4 domande su ldpc per migliorare decode»). Si comincia dall'FT8; entro il 25% di CPU in più, solo PC veloci; le righe di oggi restano tutte. Niente codice di Decodium (757).

- Conti più veloci nella correzione: solo se le righe restano identiche.

## Dopo la 1.17.0

- **[STUDIO FATTO il 29/12, decide IC8TEM] 830**, browser interno per KiwiSDR e WebSDR (IC8TEM: «un browser interno al programma (edge webview o chromium) che si usi per aprire le pagine web kiwisdr o websdr per prelevare l'audio e tenere attivo il watchdog di disconnessione: che peso può avere sulla CPU GPU RAM»). Consiglio: niente browser, rifinire il KiwiSDR diretto che c'è già dalla 1.11.0. Il punto 1, difetto del KiwiSDR diretto, è corretto con la voce 832 (riga sopra). Da decidere: 2) rete caduta detta nella barra di stato anche mentre si riprova (oggi solo quando NBMODES si ferma); 3) prova con un ricevitore vero, dopo il punto 1; 4) costo della compressione nel manuale (−6% di decodifiche FT8, prova simulata). L'elenco dei preferiti è fatto (voce 832). Dettagli in `docs/STUDIO-830-BROWSER-WEBSDR.md`.
- **815**. Trovato misurando, c'era già nella 1.17.0 e non è toccato: MSHV in MSK144 a 1024x768, la disposizione automatica è al limite d'altezza e a parità di tutto esce a volte con 23 righe di Attività di banda e 4 di Frequenza RX, a volte con 13 e 13.

## Per la 1.18.0

- **846**, importazione QSO da CQRLOG. Resta: CQRLOG con un server MySQL vero
- **843**, Multi Answer a uno slot (IZ0BTV). Resta: registro verboso di IZ0BTV per sapere quale dei tre era il suo.
- **[STUDIO FATTO il 29/12, decide IC8TEM] 836**, altre parti in programmi a parte per alleggerire FT8/FT4 in HF (IC8TEM: «studia se altre porzioni di codice possano essere esternabili in eseguibili ulteriori»). Conviene solo il motore MSHV della fase tardiva; intanto liberarlo quando non serve (nella 834). Dettagli in `docs/STUDIO-836-ESEGUIBILI-A-PARTE.md`.
- **829**, ascolto a banda larga a linguette. Resta: la pagina MSK144, quando il motore della voce 820 sarà unito (`WideTabs::setMsk144Page`).
- **831**, Multi Answer a più slot. **Da decidere (IC8TEM)**: con più slot l'onda ha il picco di uno slot solo, ma la potenza media cala (−3 dB con 2 slot, −4,8 con 3) e batte 60 volte al secondo fra zero e il massimo; IW0QOX vede ballare il ROS e il suo lineare va in protezione. Vol TX non viene toccato dalla Multi Answer.
- **833**, «IC-7610 (automatico)». Resta: 1) la prova di IK0XBX; 2) sapere se la DLL vera di Icom trova da sola la FTD3XX.dll nella sottocartella (NBMODES comunque gliela carica prima); 3) la finestra da guardare a video.

- **826**, capitolo «IC-7610 usata come SDR» (IK0XBX). Resta: tradurre il capitolo nelle altre 19 lingue e rifare HTML e PDF; prova con la radio di NBMODES a 32 bit e di Windows 7.
- **825**, creazione dei profili per IC-9700 e FTDX-10. Il testo dell'errore non si conosce: corretti tre difetti trovati nella creazione, ma nessuno è accertato come il suo. Prove: test_nbm_profiles (ic9700AndFtdx10, plusLeadsToTheRadioProfile), test_nbm_multi_settings (radioNames), test_nbm_instance_lock. Resta: la foto o il testo dell'errore di DK5EW, le lingue oltre l'italiano, HTML e PDF dei manuali, la finestra «Nuovo profilo» da guardare a video.

- **820**, programma MSKMAP. Resta: titolo e menu della finestra senza il nome MSKMAP

- **816**, distribuzioni come la tabella di YAEC. Resta: 1) rifare quella prova quando ci sono macchine libere; 2) nelle note della 1.18 le sezioni di `docs/bozze/note-1180-pacchetti.md`; 3) secondo gruppo (ARMv7, i686, Alpine) e repository APT per ARM64, da decidere. Studio: `docs/STUDIO-DISTRIBUZIONI-816.md`.

## Per la 1.17.0

- **809**. la FFTW con NEON (`docs/STUDIO-MAC-809.md`) è fuori dalla 1.17.0 finché manca il confronto sul Mac.
- **[DA FARE, senza fretta] 1600x900 con le misure di Linux**: nella disposizione 0 «Frequenza RX» ha 11 righe invece di 12 (`test_wsjtx_space_linux_1600x900`). C'era già il 24/12.

- **[CHIUSA il 29/12, non conviene, programma non cambiato] 823**, metrica di Bessel in MSK144 e FSK441 (IC8TEM: «valuta se la metrica di bessel sia applicabile anche a msk144 o fsk441»). MSK144: **no** (2 messaggi in più su 2757); un'altra strada, la fase che si muove, ne dà 155 (+5,6%) senza false, solo su segnali simulati. FSK441: **no** per leggere le lettere; nelle somme di ripetizioni e di ping (★) qualcosa in più, ma con circa una o due righe sbagliate per ogni giusta. Seguito: un controllo per scartare le righe sbagliate dà 3 messaggi in più su 919 e 1 riga falsa, quindi non entra. Studio: `docs/STUDIO-823-BESSEL-MS.md`, banco: `tools/ms_bessel`.

## Dopo la 1.14

- **[DA FARE] 759**, rifinire JTTY (IC8TEM, 23/12: «dopo la 1.14 serve rifinire JTTY penso, ma non l'ho provato. cerca le qrg e mettile in lista»). Prima una prova in aria di IC8TEM, poi le correzioni su quello che trova. **QRG già in lista** (dial USB, `models/FrequencyList.cpp`, voce 544), uguali a WSJT-X 3.3.0-beta14, riletta il 23/12: 1,839 · 3,572 · 7,078 · 10,140 · **14,090 (ritrovo principale)** · 18,104 · 21,090 · 24,920 · 28,090 · 50,160 · 144,160 MHz. In rete girano ancora quelle della prima uscita (3.2.0-rc1), diverse su quattro bande: 1,838 · 3,575 · 7,090 · 18,100. Da ascoltare anche 7,090 in 40 m, che molti siti danno ancora.

## Per la 1.14 (domande e risposte del 23/12, IC8TEM: «fammi serie di domande per migliorie: prima sulla GUI, poi su FT8, poi su FT4»)

Priorità di IC8TEM. GUI: schermi piccoli e viste JTDX, MSHV e compatta. FT8 e FT4: più decodifiche deboli, decodifica più veloce, caccia al DX (W&P). Si comincia dopo l'uscita della 1.13.0.

- **764**, 15 lingue. Testi e dubbi per lingua in `NBMODES-build/traduzioni-764/fatti`. Traduzioni automatiche, da far rileggere.
- **[MISURATA il 23/12, fuori dalla 1.14] 762**, prova: il decoder di WSJT-X beta8 della fase tardiva sull'audio già ripulito dal decoder principale, invece che sull'audio originale (IC8TEM, 23/12: «Sì, mettila in prova»). Solo righe in più, quelle di oggi restano tutte. Prima misura con `NBM_B8ADD=2` e `NBM_B8ADD_SRC=1/0`, che esistono già, dopo la misura della Bessel: righe vere in più rispetto alla fase tardiva di oggi, false, CPU. Misura (righe in piu' sul decoder principale; 40 registrazioni vere / 30 periodi di banda simulata): fase tardiva di oggi +43 / +10 (2 false); beta8 sul residuo +29 / +9 (2 false); Bessel +10 / +7 (0 false); tardiva e residuo +48 / +13 (3 false); tardiva e Bessel +47 / +15 (2 false); tutto +54 / +18 (3 false). Bessel al posto delle metriche di oggi: -21 righe vere, no. Candidata per dopo: tardiva e Bessel, spenta di serie, solo PC veloci, dopo la misura della CPU.
- **[DA FARE, dopo la 1.14] 771**, doppio ascolto SDR + radio, segni di fonte (IK0NHT, 24/12: «Manca il flag [S]? Come si interpreta l'assenza di indicazioni sulla fonte?»). Oggi le righe del solo SDR finiscono con una «S» nuda, mentre le altre hanno [S+R] o [R]: si nota poco. Da fare: «[S]» come le altre, senza cambiare doppio clic, risposta e log; segno anche quando la radio trova tardi una riga già data come «solo S» (`Ledger::noteRadio`: oggi conta S+R ma non segna niente); fumetto che spiega perché una riga può restare senza segno (periodo non ancora chiuso, SDR che non ha ricevuto almeno l'80% del periodo, periodo saltato per la TX).
- **[DA FARE, senza fretta] «FTOL multiplo» nel Pile-up**: 4 periodi su 76 finiscono ancora tardi su un PC lento, per il secondo giro delle finestre (`docs/MISURA-Q65-FTOL-EME.md`, punto 8). La scelta è spenta di serie.
- **778-781**, idee dallo studio su Q65Live (docs/STUDIO-Q65LIVE-OZ9AAR.md, approvate da IC8TEM il 24/12 nella sessione dello studio):
  - **781** CHIUSA senza consiglio: «FTOL multiplo» in EME dà il 6,7% di righe in più (scene simulate, 2 core, PC tre volte più lento), ma in alcuni periodi la decodifica finisce tardi. Resta spento di serie. Causa del ritardo: `second_follows` in `lib/q65_decode.f90`; se si corregge, rimisurare con la stessa regola (`docs/MISURA-Q65-FTOL-EME.md`, `tools/banco-q65-scene-eme.mjs`).
  - L'idea 2 è chiusa: 120F fatto con la 777, i messaggi doppi non sono un difetto.
- **773**, aerei col terreno. Limite: la tabella KST calcola ancora con terra liscia.
- **[DA FARE, per la 1.15] 772**, DX fuori dai 3 kHz della finestra generale (IC8TEM, 24/12): (1) avviso sopra le decodifiche, anche a finestra della banda larga chiusa, quando l'SDR sente un DX che serve (DXCC, banda o modo nuovo, spedizione, Ricercato) fuori dalla banda audio della radio, con la frequenza precisa: per esempio «K1ABC 14.090,3 FT8, DXCC nuovo»; si allarga la riga della voce 748, che oggi avvisa solo per l'FT4 mentre si è in FT8; (2) doppio clic: domanda «Come lo chiamo?» con «Isofrequenza», «Spostato di 1000 Hz» e «Annulla». La dial si sceglie in modo che DX e TX stiano tutti e due nella banda audio (esempio: dial 14.088,8, DX a 1500 Hz, TX a 1500 oppure 2500 Hz); lo spostamento va dal lato più libero, mai sotto 1000 Hz dal DX. La TX parte solo dopo la scelta e dopo che la radio ha confermato la frequenza (strada delle voci 765 e 766); Annulla non muove niente; a metà QSO e in Fox/Hound non si muove niente e lo dice. Stessa domanda col doppio clic nelle schede della finestra a banda larga HF. Serve un SDR che copra quel pezzo di banda. Da provare con radio finta: 14.090,3 con tutte e due le scelte, Annulla, radio che non conferma.
- **[DA FARE] 763**, prova: un nostro passaggio coerente in coda alla decodifica FT8 (IC8TEM, 23/12: «la metto in lista, ma ti discuto alcune cose: banda satellite qo-100 stabile (ma non in frequenza), banda 6 metri stabile solo sul primo salto esporadico»). Dopo la 762, sull'audio già ripulito, scritto da noi (niente Decodium). **Solo in aggiunta**: le righe di oggi restano tutte; si ferma se il periodo è in ritardo. Dalle osservazioni di IC8TEM: (a) QO-100, prima si stima e si toglie la deriva di frequenza, poi si segue la fase; (b) 6 metri, vale sul primo salto Es, non dare per stabili salti multipli, F2 e TEP: niente scelta per banda, si decide segnale per segnale da quanto è regolare la fase sui tre blocchi di sincronismo; (c) se la fase regge solo per un tratto, coerente a pezzi. Prove: deriva 0; 0,1; 0,5; 1 e 2 Hz/s, allargamento 0,1; 0,2 e 0,5 Hz, solo rumore per i falsi, CPU su 2 core. Misura di partenza: benchmark 750, passaggio coerente di Decodium 24 -> 96 su 100 a -22 dB in rumore bianco, 61 -> 61 con evanescenza, +6 righe sulle 40 vere. IC8TEM non ha registrazioni di QO-100 né di 6 metri (23/12): si parte dai simulati, e resta spenta di serie finché non è provata su segnali veri.
- **[PROVA CHIUSA il 24/12, raccomandazione sospesa, non entra nella 1.14] 761**. Righe in più: 175 (+1,0%) con soli CRC sbagliati, 540 (+3,0%) con anche i già letti, su 602 periodi veri; zero false certe con il controllo sul finale. CPU e RAM non misurate. Vedi `docs/STUDIO-761-SOMMA-PERIODI.md`. Prova: somma di due o tre periodi in FT8 con le probabilità della Bessel (IC8TEM, 23/12: «si», e «il tutto chiaramente in termini di somme, non di perdita di segnali»). Dopo le misure della Bessel e della 760, con un decoder di prova a parte. I candidati con buon sincronismo ma CRC sbagliato si tengono da parte e si sommano a quelli dello stesso turno (30 s dopo) con la stessa frequenza e lo stesso DT; serve lo stesso identico messaggio. **Solo in aggiunta**: le righe di oggi restano tutte. Righe AP dal filtro a priori come le altre. Da misurare: righe vere in più, false, RAM e CPU su 2 core.
- **744**. **D7 (processo della beta8 tardiva sempre acceso) misurata il 24/12 e NON fatta**: per periodo toglierebbe solo circa 0,1 s di CPU su 1,8 in FT8 e 0,07 su 0,37 in FT4 (0,15-0,2 s di attesa), ma terrebbe occupati fra un periodo e l'altro 24-32 MB di RAM (94-101 MB riservati). MSHV è già dentro NBMODES. Restando acceso il decoder ricorda anche il periodo prima (righe a7): 23 righe in più oltre al principale su 40 periodi veri, ma 4 false in 20 prove in cui il periodo dopo era al contrario: per non aggiungere false la memoria andrebbe azzerata a ogni periodo (non provato). Le righe a7 nella fase tardiva sono un'idea a parte, da decidere con IC8TEM.
- **[STUDIO FATTO, sceglie IC8TEM] 749**, caccia al DX (W&P) in FT8 e in FT4, con le scelte adattate ai periodi corti. Prima uno studio corto col registro, e le proposte a IC8TEM. Studio in `docs/STUDIO-749.md`: sei proposte, il programma non cambia.
- **751**, lingua slovena. Traduzione automatica: termini da far rileggere nel commit.
- **[IN ATTESA DI IK0NHT] 756**, IK0NHT (23/12): «si è persa l'indicazione della potenza». Pacchetto del 23/12 (1.12.0, Hamlib NET rigctl): fino al 21/12 porta 4533 e 97,5 W; il 23/12 porta 4535, con ROS e ALC regolari e 0 W in tutte le 3548 righe in TX. Probabile: il programma CAT esterno sulla 4535 non dà i watt (Hamlib prende da lui l'elenco delle misure, `netrigctl.c`). Da confermare: quale programma risponde sulla 4535, e se tornando alla 4533 i watt ricompaiono.

## Per la 1.13 (deciso da IC8TEM il 22/12)

- **650**, profili completi. Da fare a parte, se IC8TEM lo vuole: importare da WSJT-X tutte le configurazioni e non solo quella in uso (oggi si ripete l'importazione dentro ogni profilo nuovo).
- **649**. Non fatto: due QSO in sospeso con la stessa stazione su bande o modi diversi entro 35 secondi (non basta mettere banda e modo nella chiave).
  - **647** ANNULLATA il 22/12: spegnere da solo MSHV nella fase tardiva quando non porta righe nuove. Misurato su quattro operatori: si spegnerebbe in 48 sessioni su 48 e si perderebbe fino al 12-21% delle righe «(L)». IC8TEM: «io vorrei spegnere eventualmente solo decodium se non contribuisce. mshv non lo devi spegnere mai». Resta la 601 per Decodium.
- Dal controllo voce per voce delle 526-641 (22/12):
  - **680** (bassa, sessione generale): prove di guardia mancanti.
- **698**, avvisi con la TX accesa. restano quelli rari, elencati lì.
- **709** (bassa, trovato con la 705): `tools/update-translations.py`, se lo si rilancia, fa sparire 281 testi italiani ancora in uso, scritti in 16 intestazioni che `CMake/Sources.cmake` non elenca (la più grossa è `widgets/NbmStationCheckLogic.hpp`, 99). Oggi non manca niente. Rimedio: elencarle, come fatto per `Audio/NbmIqSources.hpp`; attenzione a `NbmHighlightDialog.hpp`, che ha Q_OBJECT. Fino ad allora non lanciare lo strumento. DA FARE.
- **711** (bassa, trovata con la 660): TS-2000 in full duplex sui satelliti, con la sua modalità SAT (comando `SA`). Con la 660 usa lo split fra i due VFO e quindi non riceve mentre trasmette. I parametri del comando vanno letti sul manuale della radio e provati da chi ce l'ha: dopo la 1.13. DA FARE.

## Per la 1.12.0 (deciso da IC8TEM il 18/12)

- **543**, Mac. Proposte aperte: pila di jt9 su Mac, pila dei thread audio/radio, nuovo tentativo invece della chiusura per StateUnavailable, controllo del target minimo prima del caricamento, QAudioOutput ricreato a ogni fine TX su Catalina.

- **553**. **Resta aperto: RIG failure solo allo stop della Multi.** Nessun registro della 1.12.0 (pacchetto del 19/12 = 1.11.0, già spiegato dalla 538). Pista da verificare, non provata: lo stesso PTT letto in ritardo dall'IC-9700, ma su un percorso di stop (Halt TX a metà trasmissione o MA spenta col ritorno dal «Fake It») dove le attese della 538 non scattano, per esempio perché la richiesta RX non è più «attuale» (superata da un set arrivato allo stop) o le 2 attese finiscono. Niente correzioni a tentativi né messaggio nascosto: aggiunte righe di sola diagnosi (dettagli del rifiuto in `TransceiverBase::frequency_poll_complete`: PTT voluto/letto, richiesta attuale o superata, attese e rinvii rimasti, frequenza letta, split; stato di TX, PTT e split quando si spegne la MA). Chiesto a DK5EW il pacchetto di assistenza subito dopo il prossimo RIG failure allo stop. Da provare in aria: le tre opzioni con «Chiedi di registrare» acceso.

- **542**, `docs/STUDIO-OTTIMIZZAZIONI-542.md`. **Da decidere con IC8TEM** (non fatte, cambiano le decodifiche o sono grandi): D1 multithread di serie più leggero sui PC a 2 core da 4 GB (5,4 → 1,3 s di CPU a periodo, −4,6% di righe in banda affollata); D2 bilanciare i 2 thread del multithread (oggi 71/29); G1 memoria della GUI che cresce di 11-49 MB l'ora; D7 fase tardiva in un processo che resta acceso; G5 piccole spese nei timer della GUI.

- **604**, Mac. **Resta aperto**: (4) **Portachiavi**: chi ha salvato delle password (radio Icom in rete, Wavelog, cluster, Telegram) aspetta ancora fino a 10 s per ognuna se il portachiavi del Mac è bloccato. Un limite unico è possibile, ma quelle password non si caricherebbero: da decidere. (5) **Certificato Apple Developer ID**: è l'unico modo per togliere il blocco della prima apertura e le domande sul microfono a ogni versione. A pagamento, decide IC8TEM.

- **652**, NBMODES chiuso che resta acceso senza finestre. **Resta aperto**: (1) mai provata a programma acceso né su un Mac vero: staccare la scheda USB, chiudere, guardare nel registro la riga «Chiusura: il filo dell'audio non si e' fermato». (2) Sul Mac il doppio clic su una copia che si sta chiudendo non mostra niente (macOS riattiva quella viva): si può solo accorciare l'attesa, e il manuale dice Opzione-Comando-Esc. (3) Cambio di configurazione con l'audio bloccato: la finestra nuova prova a riaprire la stessa scheda, che può restare occupata fino al riavvio di NBMODES. (4) Icom in rete dopo un cambio di configurazione (trovato leggendo, non provato): la sessione è una sola e si ferma a ogni fine del ciclo degli eventi (`Audio/NbmIcomLan.cpp`), quindi nella finestra nuova potrebbe non collegarsi. (5) Un'importazione di QSO in corso si aspetta ancora senza limite, prima del minuto e prima di scrivere le impostazioni: fermarla a metà rovinerebbe il log. Dopo 80 s un altro doppio clic lo dice e propone di chiudere quella copia, con «Annulla» già scelto. (6) Su Windows un filo fermo in un driver può tenere vivo il processo anche dopo il minuto (voce 479): i blocchi sono lasciati e NBMODES riparte, ma la porta di quella radio si libera solo staccando il cavo USB.

- **551**, stabilità sul Mac con altri programmi aperti (20-22/12, ramo `claude/v551-mac-processi-15b246`). FATTA, un commit per causa: elenco in REQUISITI. Da provare su un Mac vero. **Per IK0LYL la caduta del 22/12 è spiegata** («545 seguito»): è la pila dei thread di MSHV, la cui correzione (voce 545) non è nella 1.12.0 pubblicata. Tre difetti che fanno cadere il programma sono invece dimostrati su Windows (il codice è lo stesso su ogni sistema) e corretti: (1) due decoder di MSHV attivi insieme (fase tardiva, secondo canale SDR, WideWatch, QO-100) condividevano piani e buffer FFT, e un cambio di modo in uno faceva cadere l'altro, 3 volte su 3; nei modi MS bastava anche un decoder solo, cambiando modo durante la sua decodifica; (2) la tabella dei nominativi abbreviati di MSHV, comune a tutti i decoder, non aveva lucchetto: due thread insieme, 5 cadute su 5; (3) i piani FFTW del Fortran senza lucchetti, come nel programma per Mac: 3 cadute su 3. Con un solo decoder in FT8, come usa IK0LYL, i primi due non si presentano; il terzo riguarda la decodifica MSK144, la decodifica veloce JT9 e i WAV a 11025 Hz. Restano aperti:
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
  - **398** log per profilo: «già lavorato» e QSO doppio solo sul log del profilo attivo.
  - **507** RNNoise entra (casella spenta di serie) solo se: ogni stazione decodificata senza esce anche con, qualcuna in più, nessuna falsa in più, meno del 10% di CPU in più su un PC a 2 core.

- **541**, difetti AP. Restano:
  - **`m_mslastTX` / `ltxing`, NON corretto (20/12)**: `m_mslastTX` non si aggiorna mai, quindi `ltxing` del multithread non si è mai acceso. `ltxing` è la regola di JTDX che, con l'auto-sequenza attiva e una TX negli ultimi 26 s, alza la soglia di sync (1,8 → 1,9) per le decodifiche normali dei segnali lontani più di 3 Hz dalla frequenza QSO. Aggiornare `m_mslastTX` è una riga, ma non è una correzione sicura: toglierebbe decodifiche deboli mentre si fa un QSO, e IC8TEM non vuole erodere le decodifiche. Da decidere con una prova sul banco (contare le righe con e senza).
  - **Caso da studiare (riga falsa «EN35UARL <...> 73»)**: le decodifiche normali della sottopassata 2 del multithread (quelle che prima uscivano «a9» false) non passano dal controllo di coerenza (`ft8bvar.f90`, `iaptype.gt.0 .or. iaptype2.eq.99`). Sul banco una era falsa («EN35UARL <...> 73»): prima la tratteneva il filtro a priori per la «a9» sbagliata, ora esce come riga normale.
  - **Minori lasciati**: nello streaming di jt9 una riga «aN d» esce come «aN» (la «d» si perde, `DecodeEventLine.cpp`); le regex delle righe incerte dell'ascolto largo (`\sa[0-9]+$`) non riconoscono «a3 d».

## Voce 558 (22/12, DK5EW): verifica di Q65 e JT65 — corretti gli errori certi, restano questi punti

Le correzioni fatte sono in `docs/REQUISITI-IC8TEM.md` (voce 558). Restano, dal più utile a DK5EW (stime di lavoro, prove escluse):

- **«F1TTN TM3OA JN23 OOO»** (20/12 17:44 UTC): decodificato da MSHV a -24 dB, da NBMODES solo «##». Il decoder JT65 è quello di WSJT-X: serve il WAV `261220_174400.wav` di DK5EW.

## Hamlib (14/12): niente DLL della 5 in NBMODES; proposta 4.7.3 compilata da noi, dopo il 16/12

Analisi delle due `libhamlib-5.dll` indicate da IC8TEM (32 bit da SourceForge e 64 bit di JTDX rc10): più vecchie della nostra 4.7.2 e non compatibili. Non rinominarle `libhamlib-4.dll`. La 5 richiede di ricompilare e rivedere lo split. Dettagli in `hamlib5-analisi.md`, note condivise delle sessioni. Da confermare con IC8TEM.
- IC8TEM (14/12) indica anche https://github.com/jtdx-project/jtdxhamlib, la Hamlib usata da JTDX: da studiare con la sessione Hamlib (differenze dalla 4.7.2 ufficiale, licenza, se conviene partire da lì).

- **Documento tecnico sulla decodifica** (14/12): «apri nuova sessione per discussione di un documento tecnico che spieghi come sia effettuata la decodifica nei vari modi (ft8 ft4 q65 msk144 fsk441 etc)»: sessione `doc-decodifica-modi` aperta, nessun commit ancora. Decisione: «JTTY COME FST4 E QRA64 NON MI INTERESSANO DA AGGIUNGERE AL PROGRAMMA, COSì COME JS8CALL».

## Voce 486 (18/12): indice binario di CALL3 accanto al .txt — DA FARE solo se un tester ha poca RAM

IC8TEM, 18/12, sulla domanda dello studio `docs/studio-486-sqlite.md`: «Solo se un tester ha poca RAM».
- Cosa: l'indice di CALL3 (16 byte a voce, 19 MB) salvato in `CALL3.idx` accanto a CALL3.TXT e letto mappato in memoria
  (`QFile::map`); si rifà da solo quando il .txt cambia (timbro di dimensione e ora, come `Call3Index::stampSize`).
- Guadagno misurato (banco `tools/bench486`, modo `mmap`): circa 19 MB in meno di memoria impegnata; in uso 10-19 MB in
  meno all'avvio, che risalgono un po' con le ricerche (pagine del file che Windows riprende se servono). CPU: quasi
  niente dopo la lettura veloce della 486 (0,4 s una volta all'avvio).
- Costo: 4-6 ore; a ogni salvataggio dei locatori (ora ogni ora) va riscritto anche il .idx (19 MB).
- Quando: solo se un tester con poca RAM lo chiede o se il registro mostra la RAM al limite con il CALL3 grande.

## Voce 461 (secondo giro, 17-18/12): tre cose da fare dopo, non urgenti — DA FARE
Dal controllo degli errori della 461 (report `docs/verifica-461-compilazione.md` § 6); la sessione generale il 18/12:
«vanno in COMMIT-MANCANTI, non stanotte».
1. **Aggiornamenti, una data per istanza e per configurazione.** `NBM/Update/LastCheckUtc` (voce 454 seguito) sta nel
   .ini della configurazione corrente: con due radio (`--rig-name`, un .ini ciascuna) o con più configurazioni di
   MultiSettings (al cambio le chiavi si spostano) i controlli all'avvio possono essere due o più al giorno. Come
   `Rejected`, `Failed` e `Pending`. Se si vuole un solo controllo per PC: data in un valore comune
   (`MultiSettings::set_common_value`, oggi l'Updater riceve solo un `QSettings*`) o in un file accanto alla cartella
   di stage degli aggiornamenti.

## Voce 467 (17/12): autori dei filtri ZAP e NB2 nei ringraziamenti — FATTA il 17/12 (solo testi)
- Incerto, da chiedere a IC8TEM se vuole una prova in più: l'origine del «con e senza» (nessuna prova scritta che venga da WDSP; il commento dice solo «idea di MSHV-IC8TEM»).

## Voce 465 (17/12): import da JTDX, colori e notifiche — FATTA il 17/12
  - le altre funzioni mancanti (solo CQ, filtro di parole, bande a orario…): IC8TEM «le altre no».

## Voce 460 (17/12): punti bassi della verifica 451 — FATTA in parte il 17/12
- **Lasciati di proposito:**
  - R1-7: avviso rosso falso del KiwiSDR per qualche secondo all'avvio, solo con il centro salvato sopra 32 MHz. La correzione sicura (avvisare solo se resta fuori gamma dopo la prima sintonia) chiede un timer in più: NIT.
  - R5-13: la tabella dei Dati aerei si rilegge anche a finestra nascosta; pochi ms ogni 30 s.
  - R2-6: la fase di rc9 in singola precisione non si vede.
  - R2-9: la rilettura dei .cfg è lo schema di sempre.
  - Plausibili, da decidere se mai serviranno: R4-3, R5-5, R5-10.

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

### Voce 436: decodifica sbagliata dopo vari cambi di vista, difetto
IC8TEM: «ho cambiato diverse volte la GUI, il programma ha sbagliato una decodifica». Foto: alle 19:56:00 UTC del 15/12 compare «IC8TEM JA4TKY RR73» in rosso con «? a3» (decodifica AP) prima che JA4TKY abbia mandato il rapporto; il programma risponde «73» alle 19:56:15, poi riparte; il QSO vero si chiude alle 19:57:00. Da leggere il registro verboso (copia) attorno alle 19:55-19:58 UTC: stato AP dopo i cambi di vista, perché la riga «?» è stata presa per buona da Auto Seq.

### Voce 438: Icom in rete che torna alla USB (ip-trx-ctrl)
Messaggio inoltrato da IC8TEM: «sto studiando un sistema per tornare indietro da lan a usb se si sconnette il mio software [...] per ic7300mk2 ic9700 ic705 ic7760 e tutto quello che viene pubblicato dentro ip-trx-ctrl, da poche ore online». Solo da tenere d'occhio: studio, nessun codice senza decisione di IC8TEM.

## Voce 430 (15/12): dati di chat ON4KST, DX cluster e aerei nella scheda Segnalazioni delle Impostazioni

IC8TEM: «NELLE IMPOSTAZIONI DI SEGNALAZIONE PUOI SPOSTARE ANCHE I DATI PER CHAT ON4KST CLUSTER AEREI».
- Oggi sono tre finestre a parte in `widgets/mainwindow_nbmlayout.cpp`: `nbmKstSettings` (~18864), `nbmClusterSettings` (~14439), «Aircraft scatter options…» (~15072). Vanno nella scheda Segnalazioni (`reporting_tab` di `Configuration.ui`).
- La fa la sessione della voce 427 (stesse Impostazioni), sul suo ramo, con bozzetto da approvare. Coordinarsi con la 409 (Telnet e dati aerei), la 422 (dati di cluster e chat per sottoprofilo) e la 400/408 (menu).
- Le password restano nel portachiavi, mai nel .ini. I comandi di menu che oggi aprono le tre finestre aprono la scheda nel punto giusto.

## Voce 428 (15/12): richieste di IZ0JNY (rotori, amplificatore, wattmetro e antenne in una finestra; TCI come in JTDX)
  - **Antenna della radio via CAT rimandata alla fase 2**: il trasporto CAT di NBMODES oggi non ha un comando per cambiare antenna. Restano per la fase 2 anche amplificatore e commutatore esterno.

## Voci 418-425 (13-14/12): richieste date nella sessione «Recupero log ADIF dal verboso», RINUMERATE

Quella sessione le aveva chiamate 406-420, numeri già usati qui. I numeri li assegna solo la sessione generale. Testo completo, cause e file sul ramo `claude/recupero-adif-verboso-50d5b8` (docs/COMMIT-MANCANTI.md e REQUISITI, mai uniti), insieme a `tools/recupera-qso.mjs` e al bozzetto `docs/bozzetti/voce-424-425-comandi-vitali.html`. Corrispondenze:
- **418** (loro 413): display MS, «Decodifica tutto», «Tempo reale» e «TX: messaggio» nella riga sopra; via il riquadro verde del modo (`widgets/NbmPingDisplay.cpp`).
- **421** (loro 416): locatore nella lista utenti della chat KST.
- **423** (loro 418): nei modi MS i QSO persi vanno a log da soli (casella accesa di serie, ALL.TXT degli ultimi 30 giorni).

## Voce 417 (14/12): elenco dei nominativi che partecipano allo sviluppo

- **Da fare dopo**: (1) alla prossima versione, in Informazioni la stessa riga «Idee per singole voci», DXCAL fra i servizi e i due avvisi Copernicus e Open-Meteo, con le traduzioni in `wsjtx_it.ts`; prima riscontrare l'avviso Copernicus col PDF della licenza COPDEM-30, perché gli anni cambiano da una fonte all'altra. (2) I 19 manuali tradotti hanno ancora i ringraziamenti del 6/12 (solo IK0NHT, IZ7NLJ, IU2SLB): mancano IK7FPV, IW2DNI e gli altri tester. Va fatto col giro delle traduzioni del manuale. (3) ~~Da far decidere a IC8TEM: DK5EW è fra i tester per una richiesta a LZ2HV (MSHV #5530), mentre SM7FWZ e F2CT, con richieste simili su Moon-Net, sono esclusi.~~ DECISA il 15/12, IC8TEM: «No, lasciali fuori»: SM7FWZ e F2CT restano fuori dai tester, DK5EW resta.

## Voce 414 (14/12): JTMS e ISCAT, nominativi riconosciuti dalle reti neurali invece che dal paese

IC8TEM: «jtms iscat serve togliere il riconoscimento del paese, ed affidare alle reti neurali il riconoscimento dei call. magari ci aiutiamo pure se abbiamo inserito un call nel quadrato di chiamata».
- In JTMS e ISCAT oggi un nominativo si accetta anche guardando il prefisso del paese (cty.dat): da togliere in questi due modi.
- Al suo posto la rete neurale (voci N1/N2, ancora da fare) e un aiuto forte dal nominativo scritto nel campo DX Call: se il testo ricevuto gli somiglia, vale di più.
- Prima uno studio: cosa fa oggi il codice, quante righe false o perse con e senza il paese su registrazioni vere, quanto costa la rete su PC a 2 core. Nessun cambiamento di serie senza misure.

## Voce 411 (14/12): ottimizzazione di RAM, CPU e GPU prima della compilazione finale

IC8TEM: «prima della compilazione finale, quando tutti i commit hanno completato e consegnato pezzi di codice, serve una nuova ottimizzazione di ram, cpu e gpu».
- Si parte solo quando tutte le voci della versione sono unite in stage1100. Niente funzioni nuove durante questo lavoro.
- Primo passo: misure della 1.10.0 e del codice nuovo nelle stesse condizioni (FT8, FT4, MSK144, FSK441, Q65; tutte le viste; corsa lunga; PC a 2 core e 4 GB simulato), per vedere cosa costano in più le voci nuove.
- RAM e CPU: riprendere i punti rimasti della voce 397 (C5-C10, D2, D4, D5, D6) e `memoria/studio-cpu-ram-12dic.md`; timer e ridisegni aggiunti dalle voci 405-410; il giro ogni 500 ms della vista JTDX.
- GPU: misurare prima quanto è usata davvero (cascata, spettri, mappe, ridisegni) e ridurre quello che si ridisegna senza motivo. Oggi la usa solo il waterfall, quando la sonda `widgets/NbmGpu.cpp` la trova adatta. Non spostare calcoli sulla scheda grafica: i PC vecchi con Windows 7 spesso non ne hanno una adatta. Eventuali proposte diverse solo con misure e il sì di IC8TEM.
- Le decodifiche devono restare identiche, confrontate riga per riga. Un commit per intervento, con la misura prima e dopo. Revisione avversaria.
- Sessione adatta: `studio-cpu-ram`, che ha già fatto lo studio del 12/12.

## Voce 409 (14/12): finestre testuali per DX cluster, airplanes.live e OpenSky, da mercoledì 16/12
  - Da decidere a parte, non ancora approvati: scartare le posizioni vecchie (oggi l'età non si legge) e tornare da OpenSky ad airplanes.live senza riavviare.

## Voce 408 (14/12): albero dei menu e delle Impostazioni su Excel, sola lettura

IC8TEM: «albero su excel con le voci del menu attuali. se ci sono voci presenti solo in una gui lo segnali nel excel. permetterai all'utente di ricostruire l'albero più corretto delle impostazioni».
- File in `NBMODES-build/albero-menu/`: menu e Impostazioni di oggi, voci presenti in una sola vista segnalate, foglio «Albero nuovo» da compilare, anteprima e controlli.
- **Pronto il 14/12**: `Albero-menu-NBMODES-1.10.0.xlsx` (29 comandi in una sola vista; 66 righe legate alla 410; fumetti della 412). Da compilare da IC8TEM.
- L'albero approvato va in `memoria/voce-408-albero-nuovo.md` e guida la voce 400: prima di far partire la 400 controllare se IC8TEM l'ha compilato.

## Voce 406 (14/12): vista MSHV a griglia con percentuali e righe fittizie, da mercoledì 16/12
- RESTANO, dopo che la 407 ha avuto il file: carattere fino a 8 punti e griglia delle Impostazioni.

## Voce 406b (16/12): due difetti della vista già presenti prima della 406, DA FARE

- In FT8 a 1024x768 e 1280x720, vista MSHV, la tendina «CQ: nessuno» resta alta 2 pixel sotto «Auto Seq» (scheda stretta: i due comandi vanno in colonna, `mk.seqLayout`, ma la riga tiene l'altezza di uno). Già tentati senza esito: `invalidate ()` sulla riga dei comandi e altezza minima sulla tendina.

## Voce 401 (13/12): ascolto a banda larga, pulsante «Porta RX2 su questi canali» (TCI), per mercoledì 16/12 (dopo la 1.10.0)

IC8TEM, con la SunSDR: «con sunsdr non ho ascolto su due bande diverse?», poi «questi comandi sono possibili da protocollo tci?» e «Sì, segna la 401».
- Oggi si fa a mano: RX2 acceso in ExpertSDR col DDS sull'altra banda, e in File › Sorgente SDR in ricezione l'indirizzo con `#2` (es. `localhost:30002#2`), doppio ascolto spento («Una fonte sola»). Da provare in aria.
- Da fare: pulsante nella finestra «Ascolto a banda larga HF», solo con la sorgente TCI: `rx_enable:1,true;`, poi `dds:1,<centro calcolato dai canali>;` e I/Q dal ricevitore 2. Se i canali non stanno tutti nella banda utile, dirlo.
- Solo al clic, solo sull'RX2, mai sull'RX1, mai in TX, mai se l'RX2 è il ricevitore del controllo (TCI-client2 o `#2` nel CAT). Alla chiusura RX2 torna com'era (acceso/spento e DDS).
- `TciIqClient` oggi accetta solo comandi I/Q (`isReceiveOnlyCommand`, `Audio/NbmTciIq.cpp`): allargare il filtro solo a questi due comandi e solo per il ricevitore 1, con test sul server finto (`nbm_fake_tci.hpp`).
- Verificare sulla documentazione TCI e su una SunSDR vera che `dds` si possa scrivere e che RX2 riceva su una banda diversa (filtri d'ingresso e antenna). Prova con IW2DNI prima di accenderlo a tutti.

## Voce 398 (12/12 sera): sottoprofili con file di log e Club Log/LoTW propri, per dopo la 1.10.0

IC8TEM: «Solo nominativo e locatore, Anche il file di log, Anche Club Log/LoTW». Nella 1.10.0 il profilo cambia solo nominativo e locatore. Dopo: ogni profilo può avere il suo file ADIF (per esempio il /P separato da casa) e il suo invio a Club Log (account o nominativo) e LoTW (stazione di TQSL). La configurazione di WSJT-X resta unica (decisione «poi la configurazione profilo di wsjtx io vorrei fosse unica sempre»): i campi nuovi vanno nel gruppo NBM/SubProfiles, vuoti = come oggi. Attenzione: QSO in coda per Club Log e caricamenti LoTW vanno legati al profilo del QSO, non a quello attivo.

## Voce 390 (12/12): studio CPU e RAM sulla 1.10.0 (per la versione dopo la 1.10.0)

IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e RAM, senza distruggere le prestazioni dell'intero programma».

Studio con misure sull'eseguibile 1.10.0 (FT8, FT4, MSK144, FSK441, Q65; vista normale e compatta; corsa di 45 minuti) e sul registro dell'operatore (copia), con revisione avversaria. Nessun codice cambiato. Tabella completa: `NBMODES-build/memoria/studio-cpu-ram-12dic.md`. Da scegliere con IC8TEM; in ordine:
- **Decodifiche identiche:**
  - A3/A4/A6: picchi di CALL3 (`nbmVerifyCall3`, via completa di G7, reserve di `Call3Index`), da 35 a 165 MB.
  - A5: TLS di 2,5 MB per thread nella sottrazione ft8var.
  - A7: ricampionamento 11025 di MSHV fuori dalla GUI.
  - A8: `.rodata` di ICU in sola lettura (−31,6 MB di impegnata).
  - A9-A13: impegnata (d2, DecoderMs, .bss Fortran, motori MSHV non liberati).
  - A14: storico dei pannelli più corto sui PC fino a 4 GB (`widgets/displaytext.cpp:161`, oggi 5000 righe). Nella corsa di 45 minuti la GUI cresce in modo lineare (+21 MB di RAM vera, +16 MB di impegnata); da misurare per 2-3 ore prima di decidere.
- **Cambiano una funzione (decide IC8TEM):**
  - B3: fase tardiva saltata nei periodi trasmessi.
  - B4: `mskrtd` fermo in TX.
  - B6: ping automatici MSK144 più leggeri.
- **Restano aperti come prima:** #17, #22, indici del logbook, motore della fase tardiva al cambio FT8↔FT4.
- **Secondo giro (12/12 sera, IC8TEM: «cerca altri miglioramenti possibili»):** tabella in fondo allo stesso file di studio. È uno studio sul codice con revisione avversaria, senza misure nuove.
  - E1: registro verboso svuotato a ogni riga (decide IC8TEM).
  - E2: Hamlib a 500 ms anche in ricezione (decide IC8TEM).

## Voce 381 (12/12 sera): sorgente SDR TCI visibile a chi la usa (IW2DNI, SunSDR), per la versione dopo la 1.10.0

IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: se attiva la sorgente sdr in ricezione, come fa ad accorgersi che sta realmente ricevendo la seconda fonte? c'è uno spettro che può vedere?». Studio sul codice con 2 verifiche avversarie. Nella 1.10.0 corretti solo l'avviso «Nessun audio» (sorgente giusta, «dalla l'SDR») e l'avviso quando «Ricevi dall'SDR» non ha effetto con l'audio TCI. Resta da fare:
  - Rimasti per dopo (c'erano gia'): col doppio ascolto un cambio diretto FT8↔FT4/MSK144 manda il pezzo di periodo del modo vecchio al decoder col modo nuovo; la posizione del display MS principale (NBM/PingDisplayGeometry) e' letta ma mai salvata
  - **Punto 4 NON fatto, resta per dopo**: una cascata del secondo canale o della banda larga e' un widget nuovo (FFT del canale a 12 kHz e disegno di una QImage che scorre) da misurare sui PC vecchi prima di accenderlo, non da fare di notte senza misure; la vista larga QO-100 vuota senza avviso con l'audio TCI o il doppio ascolto (`nbmQo100SdrRx` non guarda `m_tci_audio`) va con lo stesso lavoro. Intanto la riga SDR dice se l'I/Q arriva davvero.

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

## Voce 156 (10/12 sera): richieste di IK0NHT (ramo `v156-ik0nht`, cartella `src-v156`)
- **Lunga, altezza delle decodifiche** (IK0NHT, vocali del 10/12: «la parte bassa ... non è riducibile in altezza», «si vedono pochissime stazioni»): foto della voce 156 a 1366x768, vista normale classica: Attività di banda e Frequenza RX alte ~80 px, la scheda dei comandi ~420 px. Proposta: un divisore verticale fra i pannelli delle decodifiche e la scheda dei comandi (la scheda ha già la barra di scorrimento), memorizzato per vista. Tocca tutte le viste e il calcolo «non entra»: da decidere con IC8TEM. Vista JTDX: «Attività di banda a tutta altezza» nelle foto attuali entra già a 1024x768 (i 51/79 px di IK0NHT erano con la 1.6.0); il W&P della vista JTDX lo fa la voce 162 (`v162-jtdx-plancia`): non toccare il blocco basso senza avvisarla.

## Voce 175 (11/12): misure di sync8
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

## Come leggere i riferimenti delle schede
- i numeri di riga sono **indicativi** («~riga»). Un'altra sessione sta modificando adesso
  `widgets/mainwindow_multianswer.cpp`, `widgets/NbmMaLogic.hpp`, `widgets/mainwindow_nbmlayout.cpp`,
  `widgets/mainwindow.h` e le prove MA, quindi le righe si spostano: fa fede il **nome della funzione**;
- «laytest» = avvio senza radio con `nbmodes --test-mode --rig-name=laytest` (configurazione di prova separata);
- «banco QtTest» = `tests/unit/common/test_*.cpp`, compilati ed eseguiti con `NBMODES-build/build-tests.sh`;
- dimensione: **breve** (mezza giornata), **media** (1-2 giorni), **lunga** (più giorni o dipende da materiale esterno);
- «PC vecchio» = Windows 7, 4 GB, 2 core: ogni voce va misurata lì (righe RISORSE e `NBM decode load level` nel
  registro verboso).

### Tabella delle voci (dal 7/12)
| N. | Titolo | Stato | File principali |
|---|---|---|---|
| 70 | Revisione dei menu a tendina: 28 proposte (rinomine, spostamenti, voci nuove, traduzioni) in `docs/Menu-proposte-2026-12-08.xlsx`, colonna «Decisione» da compilare da IC8TEM; si scrivono solo le voci con «Sì» | in attesa delle decisioni | `widgets/mainwindow_nbmmenus.cpp`, `widgets/mainwindow.ui`, `translations/wsjtx_*.ts` |
| 76 | Valutazione LDPC(128,90) (MSK144, 77 bit + CRC13) contro LDPC(174,91) (FT8/FT4, 77 bit + CRC14) — IC8TEM 8/12: «inserisci un commit per valutare la differenza tra LDPC(128,90) contro LDPC(174,91)». Banco con i due simulatori gia' presenti (`lib/ldpcsim128_90.f90`, `lib/ft8/ldpcsim174_91.f90`): stessa griglia di Eb/N0, BP e BP+OSD (profondita' 0-3), probabilita' di decodifica, falsi decodificati e tempo di CPU per parola; conversione in SNR su 2500 Hz per un frame MSK144 (128 bit a 2000 baud = 64 ms + sync) e per un ipotetico frame MSK144 con 174 bit (87 ms + sync): guadagno di codifica contro durata del ping necessaria. Risultato in un rapporto (tabella + grafico) in `docs/`, nessun cambio al protocollo in aria. Codici LDPC intermedi (144,90), (160,90), a strati per un modo NBMODES nuovo: discussi 8/12 15:32-15:35, CHIUSI da IC8TEM («allora niente»): non compatibili in TX con WSJT-X/MSHV/JTDX | FATTA 8/12 (ramo locale `banco-25-27-76`): rapporto `docs/LDPC-128-90-vs-174-91.md`. Il (174,91) guadagna 0,3-0,5 dB a parita' di Eb/N0 e circa 1,7 dB a parita' di SNR in 2500 Hz (frame 95 ms contro 72); sui ping che si spengono il vantaggio va da 0,5 dB (τ 10 ms) a 1,5 dB (τ 200 ms), sui ping «a scalino» fra 72 e 95 ms decodifica solo il (128,90). Falsi dal rumore con OSD: (128,90) 24, (174,91) 8 su 50000x4; con BP nessuno. Nessun cambio in aria, nessun file di `lib/` toccato | `tools/ldpc_compare/` (nuovo), `lib/ldpcsim128_90.f90`, `lib/ft8/ldpcsim174_91.f90`, `lib/osd128_90.f90`, `lib/ft8/osd174_91.f90` |
| 78 | FSK441: 19 proposte con le risposte di IC8TEM in `docs/FSK441-proposte.md`. Ordine scelto da IC8TEM (8/12): blocco 1→2→3→4 (auto-sequenza IARU come MSHV, messaggi FSK441 propri, rapporto automatico dai ping, log a RRR+73), poi 6, 5, 15, 8, 7, 16, 17, 18, 9, 10, 14, 19, 12, 11 → 13 | blocco 1-4 in scrittura nella sessione della voce 10 (ramo `v10-fsk441`), non ancora compilato | vedi il file e la voce 10 |
| 160 | Ottimizzazione CPU e RAM, piano `studi/OTTIMIZZAZIONE-CPU-RAM-10dic.md` | Restano le proposte 7-21 e le misure della sezione 4 del piano | `lib/nbm_pingfeatures.*`, `lib/nbm_pingcolumn.hpp`, `widgets/NbmPingDisplay.*`, `widgets/mainwindow.cpp`, `widgets/NbmGpu.*`, `widgets/fastplot.*`, `widgets/fastgraph.*`, `translations/*.ts`, `tests/unit/common/` |
| 155 | Provenienza | Da decidere con IC8TEM (sezione 8 e 9 di PROVENIENZA.md): guida di WSJT-X modificata (CC BY-ND), `dsound.h` di Microsoft in `mshv/`, MAP con «Sblocca» e Caccia rispetto alle condizioni QEX sui nomi FT8/FT4. | `docs/PROVENIENZA.md` |
| 221 | Equalizzazione Rx del MSK144 di MSHV: NON FATTA, MSHV la usa solo in tempo reale (revisione avversaria) (studio MSHV, IC8TEM 11/12: «ti indico da 220 a 225, poi da 229 a 234») | NON FATTA 11/12: il decoder di MSHV qui gira a fine periodo e msk_144_40_decode tiene spenta l'equalizzazione | nessuno |
| 177c | Dopo la 177b: nelle 15 lingue nuove alcune stringhe già tradotte prima (fuori dal lotto) citano ancora in inglese nomi dell'interfaccia ora tradotti (es. «Enable Wait features», «My Call», in islandese «Bandavirkni»), e in alcune lingue l'uso di TX/Tx maiuscolo non è uniforme. Da allineare lingua per lingua | DA FARE | `translations/wsjtx_*.ts` |
| 177d | Su `rel1100` it.ts ha 5936 voci, le altre lingue 5031 (nuove 5044): circa 905 voci recenti non sono ancora state portate con lupdate nelle altre lingue, quindi appaiono in inglese. Giro di lupdate (`tools/traduzioni-v177/`) e traduzione come la 177 | DA FARE | `translations/wsjtx_*.ts` |
| 148 | JT6M, WAV e macro dei modi MS | Resta da fare: i clic automatici da 0,2 s del display MS sono inutili in JT6M; macro per Q65 e MSK144 a 77 bit se servono; Tx7 di MSHV (CQ con la QRG e QSY automatico) | `widgets/NbmJt6mLevel.hpp`, `widgets/NbmMshvEngine.cpp`, `widgets/NbmFsk441Seq.*`, `widgets/mainwindow_nbmlayout.cpp`, `tools/mshv_ms/ms_ndecode.cpp`, `CMake/Mshv.cmake`, `tests/unit/common/test_nbm_fsk441_seq.cpp`, `widgets/NbmPingWav.hpp`, `tests/unit/common/test_nbm_ping_wav.cpp`, `widgets/mainwindow_qso.cpp`, `tools/mshv_ms/prova_txgen.cpp`, `widgets/NbmMsMacrosDialog.*`, `widgets/mainwindow.cpp`, `widgets/mainwindow.h`, `widgets/mainwindow_modes.cpp`, `widgets/mainwindow_nbmmenus.cpp`, `CMake/Sources.cmake`, `translations/wsjtx_it.ts` |

## Capitolo 3 – commit da scrivere che richiedono collaudo in aria

Toccano trasmissione, decodifica dal vivo, radio o SDR: dopo la compilazione servono prove in aria (con la radio
e, dove serve, sul PC vecchio).

| N. | Titolo | Dimensione | File principali |
|---|---|---|---|
| 3 | ~~Frequenza TX automatica (cerca un buco a ogni CQ)~~ CHIUSA 8/12 da IC8TEM: «No, la scelgo io» | — | — |
| 51 | IC-7300 IF: uscita IF 12 kHz dell'IC-7300 come sorgente I/Q, versione dedicata (dal tracker Excel 5/12) | media | `Audio/NbmSdrInput.*` (prova con la radio) |

---

## Parte A – i 13 commit lunghi in testa (ordine di IC8TEM)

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

### 11. Reti neurali: registrazioni vere, apprendimento locale, segnare e non togliere, max 5% CPU
  - Prove: test_nbm_net_learn (orologio finto per il tetto, N6 mai spenta, file rovinato, limiti dell'apprendimento,
- Restano: misura sul PC vecchio vero; periodi MS
    interi per la N1; WAV e registri dei tester (col loro permesso) per allargare le false della N2.

### 12. PSK Reporter come conferma delle decodifiche, allargato
- Resta: prova in aria (banda larga accesa sulla stessa banda della radio) e, se serve, richieste PSK anche per le
  bande della sola banda larga (oggi solo la banda della radio, per non superare il limite).

---

## Parte B – le altre voci ancora in coda

### 19. Airscatter + KST in un processo esterno (valutazione)
- **VALUTATA 9/12** (ramo locale `v19-esterno`, niente push): documento `docs/V19-PROCESSO-ESTERNO.md`.
  - A riposo Airscatter/KST non costano niente di misurabile (laytest: 606,7 MB impegnati / 101 MB in uso da spento,
    606,1 / 98,5 da acceso); un processo Qt minimo in piu' costa 35 MB impegnati / 13 MB in uso: **processo esterno
    sconsigliato**, e anche la creazione pigra (meno di 1 MB).

### 22. T3, seguiti: righe doppie fra canali vicini e «Applica» 4 su 5
- **«Applica» 4 su 5: resta** — serve il log verboso di quella prova: la riga «SDR: N canali a banda larga, fuori banda M»
  dice se il quinto canale era fuori dalla banda dell'SDR (oggi lo salta in silenzio).
- **Prova**: `tests/unit/common/test_nbm_wide_modes.cpp` (aggiungere il caso dei due canali vicini e quello dei 5 dial);
  SDR finto «file» come nella misura T3.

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

### 30. V4 errori di rete nel riquadro Stato, mai un popup a ogni invio
- Resta: controllo degli indirizzi con editingFinished.

### 34. V8 Club Log: stato DXCC, avvisi ATNO/nuova banda, desktop e Telegram
- **Resta**: (2) «nuova banda+modo»; verificare la
  risposta di Club Log con un account vero (formato non pubblico); colori di `classifyDecode` ancora dal solo log locale.

### 35. V10 prova WAE con IH9 e cty.dat vero
- **Fonte**: «PROBABILMENTE GIA' COSI' … aggiungere un test con IT9, IG9 e IH9».
- **Situazione**: logica fatta in `logbook/AD1CCty.cpp` (`wae_parents_`). Prove in
  `tests/unit/logbook/test_ad1c_cty.cpp` con dati sintetici per IG9 e IT9. **Manca IH9** e manca una prova sul cty.dat
  vero (VER20250613).
- **Dimensione**: breve.

### 37. JTDX-2: filtro «nascondi il mio continente»
- **Fonte**: voce JTDX-2 («nascondi il proprio continente»). «Solo CQ» esiste già (`cbCQonly` di WSJT-X, anche
  sull'UDP con e3fb9584b).
- **Dove intervenire**: `widgets/mainwindow_nbmlayout.cpp` `nbmLoadFilter`/`nbmFilterAccepts` (`NBM/Filter/Continents`),
  `logbook/NbmFilters.hpp` `nbm::DecodeFilter`. Riusare `"!MY"` della Caccia (`widgets/NbmHunt.hpp`).
- **Rischi**: i messaggi per me non vanno mai nascosti (come per gli altri filtri).
- **Prova**: banco QtTest sui filtri.
- **Dimensione**: breve.

### 41. R6 elenco radio unificato e driver nativi
  - **Mancano**: FlexRadio/PowerSDR/Thetis, Ten-Tec, Alinco, Xiegu, Lab599 e le altre famiglie native di MSHV; potenza e
    ROS con il CAT nativo; split sulla radio. **Nessuna famiglia nativa è stata provata con una radio vera**: prima di
    consigliarle, prova di ricezione e di PTT (carico fittizio) su IC-7300, TS-590 e FT-991.

### 42. R8 QMAP/MAP65 con I/Q TCI — FATTA il 22/12 (voce 565)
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
Restano:
- scala dello Spettro 500-3000 Hz: non forzata (cambierebbe Inizio/Bin scelti dall'operatore): da decidere;
- striscia colorata di 3 px sulla finestra Spettro (c'e' solo icona e titolo);
- **1366x768 (IC8TEM 9/12: «per ora va così»)**: la compatta non scende sotto circa 750x726 px (la tengono larga
  la riga in alto e la colonna destra di 316 px); a mezzo schermo servirebbero 683x768 con lo Spettro sotto. Da fare
  a parte (idee: riga in alto su due righe e colonna ~280 px sotto 760 px di larghezza, caratteri piu' piccoli).

## S8 IC-7610 D3XX (voce 557)
- Restano: leggere il centro dell'I/Q dalla radio invece che dal CAT, più letture USB in coda se l'I/Q perde campioni, AGC via CAT con «CAT nativo» e «Icom LAN», avviso a video del secondo canale fuori banda (oggi solo nel registro)

## Voci chiuse o escluse per decisione di IC8TEM
- T4 VKVSkimmer: chiusa da IC8TEM il 5/12, niente codice.
Voce 61 (Portare NBMODES a Qt6): ANNULLATA 11/12 da IC8TEM: «la voce che chiede qt6 la cancelli» (Qt6 non gira su Windows 7); i commit Qt6 restano sul ramo `origin/cloud-dev`.

Escluse per decisione di IC8TEM: X8 collaboratori l-papadopol e IZ0JNY (7/12: «non risponderanno», voce 63 chiusa); V13 FlexRadio («ESCLUSO finche' IC8TEM non lo chiede»), gruppo C di VU2CPL («non
riproporlo»).
