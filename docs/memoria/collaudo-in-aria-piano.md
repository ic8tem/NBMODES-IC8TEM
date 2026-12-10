# Collaudo in aria RX/TX con IC-7300 + microHAM (piano, 10/12)

- Via di IC8TEM il 10/12: «Sì, dopo la 1.7.2». Si comincia SOLO quando la 1.7.2 ha pacchetto e SHA-256 in `installer\`.
- Base: build `-DNBM_COLLAUDO=ON` (NBMODES-COLLAUDO, ini/AppData/verbose/WAV/ADIF separati), etichetta nuova
  «COLLAUDO IC-7300»; passi della voce 102 (`widgets/NbmIc7300Checkup.hpp`) rifatti per microHAM;
  zip con `nbm::ZipWriter` di `widgets/NbmCollaudo.cpp`.
- Da fare: righe INIZIO/FINE di ogni passo nel verbose (UTC); riassunto per periodo TX di potenza/ROS/ALC
  (già letti in `HamlibTransceiver.cpp` ~1355); «Salva tutto» acceso con tetto in MB; zip con rapporto, verbose e
  ALL.TXT della sola sessione, WAV, ini senza credenziali (Password, EQSLPasswd, CloudLogApiKey, nbmQrzPassword,
  nbmOpenSkySecret, nbmStatusKey, Key), ADIF dei soli QSO del collaudo, elenco schede audio/Windows/RAM.
- microHAM: CAT da porta virtuale del router sulla presa REMOTE (CI-V 94h, stessa velocità router/radio,
  «CI-V USB Port» Unlink); PTT via CAT o RTS/DTR; audio microHAM → DATA MOD = ACC, USB CODEC 7300 → DATA MOD = USB.
  Trappola: le due schede si chiamano entrambe «USB Audio CODEC».
- Regola: il collaudo non manda comandi né trasmette; TX solo premuta da IC8TEM, dopo «Prova PTT», carico fittizio
  o potenza bassa.
- Risposte di IC8TEM (10/12): **microHAM USB Interface III, PTT via RTS, audio della microHAM**.
  Quindi nei passi: CAT dalla porta virtuale del router; PTT = RTS (porta CAT o porta PTT del router, «Prova PTT»);
  audio = codec della microHAM, verso la presa ACC → sull'IC-7300 modo USB-D e DATA MOD = ACC (in USB senza D la radio
  prenderebbe l'audio dal microfono); livello TX dal mixer di Windows/router, ALC a zero.
- Bande scelte da IC8TEM (10/12): **40, 30, 20, 15, 10 m**. I 30 m sono facoltativi («se in 30 non riesco a consegnare
  il collaudo non ti preoccupare»): passi dei 30 m saltati = esito «saltato», non fanno fallire il collaudo.
- TX (IC8TEM 10/12): **a bassa e ad alta potenza**. Regola dei passi: per ogni banda prima bassa potenza (~10 %),
  l'alta solo se la bassa è riuscita (ROS basso, ALC a zero, potenza letta giusta); periodi brevi, ROS e temperatura
  sorvegliati; il rapporto confronta potenza/ALC/ROS bassa contro alta (ALC che sale o ROS che cambia ad alta = RF
  che rientra o antenna/carico che scalda).
- Modi (IC8TEM 10/12): **solo FT8 e FT4**. FT8 su tutte le bande; FT4 obbligatorio solo su 40 e 20 m, su 30/15/10 m
  facoltativo (poco usato: si salta senza far fallire il collaudo). In FT4 controllare anche DT e TX nel periodo di 7,5 s.
- Alta potenza = **100 W dell'IC-7300, niente amplificatore**. Nei passi: consiglio 50-60 W per FT8/FT4 (ciclo 50 %),
  100 W solo per periodi brevi; nessun passo per amplificatore.
- Zip: se IC8TEM non dice altro, resta in una cartella sul PC e Claude lo legge da lì (copia, sola lettura).
- Altre risposte (10/12): **nessun accordatore** (il ROS è quello dell'antenna: ROS alto su una banda = alta potenza
  saltata lì; «Accorda» di NBMODES = portante di prova Tune, non l'ATU). **ADIF dei QSO del collaudo** a fine sessione,
  lo importa lui a mano. Usa YA-GT ogni tanto (consigliato chiuso durante il collaudo). Possibile **niente attività in
  10 m**: decodifica/QSO saltati, restano frequenza e TX.
- **Collaudo compatto** (richiesta di IC8TEM): una sola finestra, pochi minuti per banda. Schema: parte comune una volta
  (CAT, PTT RTS, scheda audio microHAM, USB-D/DATA MOD ACC, orologio) ~5 min; poi per banda ~5 min: cambio banda
  (frequenza e modo controllati dal registro, l'operatore conferma), 1-2 min di RX FT8 valutati dal programma
  (decodifiche, DT, livello), Accorda 5 s a ~10 % e 5 s a 50-60 W (potenza/ALC/ROS letti da soli), un CQ o QSO FT8
  facoltativo; FT4 1 min + un CQ solo su 40 e 20 m. Totale ~30-40 min. Il programma valuta da solo dove può: meno
  pulsanti per l'operatore.
- Domande: tutte risposte (10/12). Si parte quando la 1.7.2 ha pacchetto e SHA-256.
