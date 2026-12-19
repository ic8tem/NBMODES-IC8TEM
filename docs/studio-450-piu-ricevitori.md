# Studio 450: combinare più ricevitori

Ricerca chiesta da IC8TEM il 16/12 («ricerca») dopo il messaggio di IV3DXW: «Approfondirò principalmente cosa è
possibile fare per combinare più ricevitori, questo mi sembra davvero molto innovativo. Tempo fa avevo provato i lavori
di Iztok, S52D che trovi in rete, qualcosa ha funzionato, poi non ho seguito più».

Solo studio: nessun codice finché IC8TEM non sceglie una strada. Regola che vale per tutto: **non erodere le
decodifiche di oggi** e misurare il costo sui PC vecchi (Windows 7, 2 core, 4 GB).

Segni usati: **[misura]** numero misurato da qualcuno; **[stima]** conto fatto qui, da verificare; **[racconto]**
numero riferito da un utente, senza dati.

## 1. Cosa ha già NBMODES

| Cosa | Dove | Limite di oggi |
|---|---|---|
| Una sorgente SDR per istanza (file, ExtIO, SDRplay, TCI, IC-7610, IQ da scheda audio, SDRangel, rtl_tcp, SpyServer, KiwiSDR I/Q e audio) | `Audio/NbmSdrInput.cpp` (`makeIqBackend`) | **una sola** sorgente SDR alla volta: due SDR diversi nella stessa istanza no |
| Radio (scheda audio o TCI) **più** SDR insieme | `SdrAudioInput` con la scheda audio dentro; SDR «solo I/Q» per secondo canale e banda larga | l'SDR è uno solo |
| **Doppio ascolto SDR + radio** sulla stessa frequenza (popup 7): righe unite, contatore «S+R n · solo S m» nel riquadro Stato | `nbmDualSameFreqPopup`, regole in `widgets/nbm_dual_listen.hpp`, prova `test_nbm_dual_listen` | il secondo canale si decodifica con MSHV (FT8, FT4, MSK144), non con la catena completa della radio; con S+R si tiene sempre la riga della radio e il dB dell'SDR si butta; a video nessun segno R o S+R, solo « S» sulle righe che ha solo l'SDR (il popup promette ancora «S, R o S+R»); il contatore conta dall'avvio, non si azzera e non conta le righe che ha solo la radio; serve una radio in CAT (non «None») con la frequenza nota; con la radio in TCI l'I/Q viene dallo stesso ricevitore e con l'IC-7610 dal solo Main, cioè **stessa antenna** |
| Righe «solo S» e automatismi | `nbmFastDecodeLine` in `widgets/mainwindow.cpp` | le righe del secondo canale non guidano l'auto-sequenza né vanno a PSK Reporter, ma passano da `updateRespondTarget`: **con W&P o la risposta automatica possono già scegliere un DX e accendere la TX**; fanno anche suonare gli avvisi Ricercati e DX e vanno in UDP e ALL.TXT. La Multi Answer no |
| Canali a banda larga dallo stesso I/Q (T2/T3, voci 380, 392, 394) | `IqChannel`, `NbmWideWatch`, doppioni tolti entro 50 Hz | stessa antenna |
| Più istanze con `--rig-name` | `Network/NbmUdpId.hpp` | **nessuna unione** delle decodifiche fra istanze: ognuna ha il suo ALL.TXT e la sua UDP; in comune solo il blocco della TX. Il «JTDX in parallelo» (`widgets/NbmJtdx.hpp`, `nbm::JtdxCompanion`) legge già l'ALL.TXT di un altro programma periodo per periodo, ma solo per confrontare |
| Somma di due flussi prima del decoder | — | **non esiste**: il decoder ha un solo buffer audio (`commons.h`, `d2`) |
| IC-7610 Main + Sub insieme (R9) | `Audio/NbmSdrIcomD3xx.cpp` | 0%: si legge solo il Main |
| KiwiSDR audio come secondo canale | voce 44b | solo sulla frequenza della radio, solo 0-30 MHz, niente canali larghi |

Orologio: radio e SDR tagliano i periodi sullo stesso orologio corretto (`clockfix::fromPc`), ma i campioni non sono
allineati campione per campione. L'unione S+R guarda il testo e il periodo (anche quello accanto), non la frequenza.

**In breve:** la diversità «a valle» (due ricevitori, decodifiche unite) **c'è già** con radio + SDR sulla stessa
frequenza. Se l'SDR è un ricevitore a parte collegato a un'altra antenna (non il TCI della stessa radio, non
l'IC-7610 di oggi), è già ricezione in diversità di spazio; il contatore «solo S» dà un'idea di quante righe porta la
seconda antenna. Con lo stesso ricevitore le righe S vengono solo dalla differenza fra i due decoder.

## 2. Cosa c'è in rete

- **Iztok, S52D (2019-2020)**: patch «FT8 diversity» per WSJT-X, presentata su wsjt-devel il 1/2/2019. Due idee:
  diversità di tempo (unisce due trame consecutive) e diversità di spazio (due copie di WSJT-X con ricevitori a fase
  sincrona, cita K3 e IC-7610, dati scambiati con file temporanei); le due trame vanno allineate, e la decodifica si
  ripete dopo ognuno dei 7 spostamenti. Cambia tre file Fortran; nel 2020 funzionava anche con FT4 su WSJT-X 2.1.2.
  Iztok non dà percentuali; scrive che la CPU sale di «alcune volte» (few times higher) e che ha fatto QSO che il
  decoder normale non avrebbe fatto. Non è mai entrata in WSJT-X. Nel 2026 K7MDL dice di avere ancora l'eseguibile ma
  non il sorgente, e il sito di S52D oggi non risponde: il codice non si è potuto leggere.
  Fonti: [messaggio di Iztok](https://sourceforge.net/p/wsjt/mailman/message/36533891/),
  [K7MDL, 2019](https://sourceforge.net/p/wsjt/mailman/message/36534548/),
  [FT4 e 2.1.2, 2020](https://sourceforge.net/p/wsjt/mailman/message/36905680/),
  [discussione del 1/3/2026](http://www.mail-archive.com/wsjt-devel@lists.sourceforge.net/msg28549.html).
- **Prove degli altri sulla patch di S52D** [racconto], stesso filone di messaggi: K7MDL con un'antenna principale
  debole: «solo 6 decodifiche» dalla principale, il resto dalla seconda; su due i5 a 4 core (2ª e 8ª generazione) la CPU
  stava al 30-68% per alcuni secondi e il più vecchio perdeva periodi. W9MDB: almeno 18 righe in più (elenco parziale),
  ma la decodifica occupava quasi tutti i 15 s di un i5 a 4 core.
- **wsprpool** (WSPR, non FT8, MIT, Python lento e fuori linea): somma gli LLR di più KiwiSDR **prima** del decoder,
  ciascuno normalizzato sul rumore del suo ricevitore, allineando con l'ora GPS. [misura su segnale simulato]
  2 ricevitori +2,4 dB, 4 ricevitori +4,2 dB; con fading lento molto di più (almeno +13 dB con 4 ricevitori al 90%).
  [misura in aria, campione piccolo] 3 KiwiSDR, confronto con **l'unione** delle decodifiche dei singoli ricevitori:
  8 spot confermati in più su 72 (USA, 4 periodi) e 7 su 118 (AU/NZ); ma la somma da sola **perde** alcuni spot che un
  ricevitore singolo trovava, e ci sono decodifiche non confermate. Quindi va usata come passata in più, non al posto
  dell'unione. [GitHub](https://github.com/Londopy/wsprpool)
- **wsprdaemon**: per WSPR e FST4W unisce gli spot di più ricevitori e manda solo quello col miglior SNR (unione
  **dopo** il decoder); FT8 e FT4 li manda a PSK Reporter.
  [Come funziona](https://wsprdaemon.readthedocs.io/en/master/description/how_it_works.html)
- **JTSkimmer di VE3NEA**: RTL-SDR e Airspy Mini sulla stessa antenna, 24 ore in 10 m. [misura] Airspy 129.624
  messaggi, RTL 114.670 (Airspy circa +13%), ma in alcuni periodi l'RTL ne trova di più: l'autore consiglia di tenerli
  accesi tutti e due. Non pubblica quante righe ha uno solo dei due. Dice anche una cosa utile per noi: **due
  ricevitori diversi sulla stessa antenna** danno già righe diverse.
  [Articolo](https://ve3nea.github.io/JTSkimmer/2024/01/29/rtl-sdr-vs-airspy-10m.html)
- **FlexRadio, DA1MHH**: alterna ANT1 e ANT2 a ogni periodo su un solo ricevitore e unisce le stazioni.
  [racconto] 13 → 43 stazioni in 40 m e 8 → 26 in 20 m, ma senza durata delle prove, non nello stesso momento, con un
  «+37%» scritto dallo stesso autore nei commenti e lo schema di alternanza cambiato strada facendo: numeri da non usare.
  [Discussione](https://community.flexradio.com/discussion/8033485/antenna-diversity-for-ft8-double-your-stations-with-a-single-scu)

**Cosa dice la teoria** [stima]: sommando due rami prima del decoder con i pesi giusti (MRC) si ottiene al massimo
**+3 dB** sul ramo migliore se i due sentono il segnale allo stesso SNR con rumore indipendente. Se un ramo è più debole
di Δ dB il guadagno è 10·log10(1 + 10^(−Δ/10)): Δ = 3 dB → +1,8 dB; Δ = 6 dB → +1,0 dB; Δ = 10 dB → +0,4 dB. Questi
valori valgono **solo con i pesi giusti**: sommare le energie dei toni senza pesi, con un ramo 6-10 dB più debole, può
dare meno del ramo migliore; per questo si sommano gli LLR normalizzati sul rumore di ciascun canale. Anche così si
perde qualcosa (wsprpool: 2,4 invece di 3 dB con 2 ricevitori). Un disturbo locale che arriva su tutte e due le antenne
riduce il guadagno; il rumore atmosferico diffuso invece cambia già fra antenne a mezza lunghezza d'onda.

Il fading conta: un periodo FT8 di 12,6 s media solo il fading veloce, non il QSB lento di decine di secondi. Con QSB
lento due antenne lontane possono dare molto di più dei dB qui sopra, ma quasi tutto quel guadagno lo prende già
**l'unione a valle** (basta che una delle due decodifichi). La somma prima del decoder aggiunge in più solo le righe
che nessuna delle due trova da sola, cioè quelle vicine alla soglia.

Cosa vuol dire in righe: nel banco di NBMODES del 9/12 i segnali simulati passano tutti a −19 dB, 12 su 20 a −21 dB,
nessuno a −23 dB (`docs/DECODIFICA-MODI.md`, 2.6). Un dB o due in più spostano solo le righe vicine alla soglia: per la
somma prima del decoder **aspettarsi qualche per cento in più sopra l'unione, non il doppio** (vale col rumore senza
fading; col QSB lento di più, ma va misurato). L'unione a valle guadagna di più quanto più le due antenne sono diverse
(polarizzazione, direzione, posto, rumore locale).

## 3. Quattro strade, dalla più semplice

### Strada 1 — Misurare e migliorare il doppio ascolto che c'è già (radio + SDR su un'altra antenna)

- **Passo 0, senza codice**: IV3DXW collega un SDR a parte (non il TCI della stessa radio) a una seconda antenna,
  accende il doppio ascolto SDR + radio sulla stessa frequenza (serve la radio in CAT) e annota il contatore «S+R n ·
  solo S m» del riquadro Stato e il numero delle righe della radio (da ALL.TXT). Il contatore mescola tre cose: l'antenna,
  il ricevitore e il decoder (MSHV sull'SDR, catena completa sulla radio). Per separarle:
  - prima una **prova di riferimento con la stessa antenna** su radio e SDR (con uno splitter): le righe «solo S» che
    escono lì sono il fondo del metodo, da togliere;
  - poi le antenne diverse, scambiate fra radio e SDR **a blocchi corti** (15 minuti, A-B-A-B…), più giorni alle stesse
    ore, perché propagazione e attività cambiano da un'ora all'altra;
  - il contatore conta dall'avvio e non si azzera: per ogni blocco si riavvia il programma o si leggono le righe
    «Doppio ascolto SDR + radio» del registro verboso; si confrontano le percentuali, non i numeri assoluti; le righe
    «solo R» si ricavano come righe della radio meno S+R;
  - un'occhiata a mano alle righe «solo S», per vedere se ci sono decodifiche false.
- **Prima di tutto, una correzione di sicurezza** (vale già oggi): le righe «solo S» passano dalla risposta automatica
  (`updateRespondTarget`) e con W&P possono scegliere un DX e accendere la TX. Con una seconda antenna di casa è quasi
  accettabile, con un KiwiSDR lontano no (strada 2). Va deciso se le righe S possono far partire la TX.
- **Poi, codice piccolo**: con S+R tenere il dB migliore dei due e dire da dove viene (segno R, S o S+R visibile a
  scelta, come promette già il popup); contatore azzerabile, che conta anche «solo R»; righe nel registro verboso
  «DIVERSITA' S+R n, solo S m, solo R k» ogni ora; salvataggio a scelta dei WAV appaiati (radio e secondo canale dello
  stesso periodo), che servono alla strada 4.
- **Guadagno**: quello della seconda antenna, misurato col passo 0; nessun dato pubblico affidabile per FT8.
- **Costo sul PC vecchio**: il doppio ascolto c'è già. Il decoder MSHV costa circa il 2% della CPU per canale FT8 su un
  i7-7700 (2 core logici, 8 segnali simulati, misura T3 del 5/12 sulla banda larga): sul PC vecchio e con la banda piena
  di più, da misurare. Il codice nuovo pesa quasi niente. Da misurare soprattutto che la decodifica del secondo canale
  non tolga tempo alla finale della radio sui 2 core.
- **Rischio per le decodifiche di oggi**: nessuno sulle righe della radio (le righe S si aggiungono, mai al posto); da
  controllare il carico e la risposta automatica detta sopra.
- **Si riusa**: `nbm_dual_listen.hpp`, il contatore della voce 381, la registrazione dei WAV.
- **Lavoro**: corto (una sessione). Tocca `widgets/mainwindow_nbmlayout.cpp` e `widgets/mainwindow.cpp`: va messo in
  fila con le altre voci.

### Strada 2 — KiwiSDR come «orecchie lontane»

- Si può già collegare: radio come ricezione e KiwiSDR audio come secondo canale sulla frequenza della radio (voce 44b,
  0-30 MHz), con l'unione S+R della strada 1.
- **Il primo lavoro è il freno**: oggi le righe del KiwiSDR possono far partire W&P e la risposta automatica e suonare
  gli avvisi Ricercati e DX, come una stazione sentita da casa. Vanno escluse da tutti gli automatismi di TX e dagli
  avvisi «da lavorare» (forse da casa non si sentono). Poi: nome del KiwiSDR accanto alle righe «solo S» e una nota sulle
  regole dei diplomi e dei contest, che in genere vogliono ricevitore e trasmettitore nella stessa stazione.
- **Guadagno**: sapere chi c'è in banda e la propagazione verso un'altra zona; per i QSO conta solo ciò che si sente da
  casa.
- **Costo sul PC vecchio**: rete circa 48 kbit/s (ADPCM del KiwiSDR) e il decoder del secondo canale come nella strada 1.
- **Rischi**: risposte automatiche a stazioni non udibili (finché manca il freno), ritardo del KiwiSDR (DT, si corregge
  con `ritardo=`), server pieni.
- **Si riusa**: sorgente `kiwisdr-audio`, strada 1.
- **Lavoro**: corto, insieme o subito dopo la strada 1.

### Strada 3 — Unire due istanze (`--rig-name`) con due radio o due SDR diversi

- Per chi ha due ricevitori che non stanno in una sola istanza (due radio, due SDR di marca diversa). L'istanza
  principale legge le decodifiche della seconda, toglie i doppioni come S+R e mostra solo le righe in più, segnate con
  il nome dell'altra istanza. La TX resta solo alla principale. Due modi:
  - leggere l'ALL.TXT dell'altra istanza periodo per periodo, come fa già il «JTDX in parallelo» (`nbm::JtdxCompanion`);
  - UDP: la seconda istanza manda già le righe, ma al server UDP impostato (di solito la porta del programma di log o di
    JTAlert); dentro NBMODES non c'è un ricevitore UDP, andrebbe scritto.
- **Guadagno**: come la strada 1, ma con due ricevitori qualsiasi.
- **Costo sul PC vecchio**: una seconda istanza intera: memoria privata circa 215 MB a riposo (1.7.0 corretta, PC di
  sviluppo; con FT8 non rimisurata dopo l'ultimo taglio), working set di solito 105-126 MB, più il suo decoder (circa
  80 MB di working set e 160 MB di privata mentre decodifica) (`docs/V89-RISORSE.md`). Soprattutto **due decodifiche
  complete nello stesso momento sui 2 core**: rischio di far scendere di gradino il regolatore del carico della
  principale. Sul PC vecchio solo con la seconda istanza alleggerita (senza fase tardiva) o su un secondo PC in rete.
- **Rischio per le decodifiche di oggi**: basso per le righe (si aggiungono), **reale per la CPU** sul PC vecchio.
- **Si riusa**: `nbm::JtdxCompanion`, regole di `nbm_dual_listen.hpp`, nome dell'istanza di `NbmUdpId`.
- **Lavoro**: medio con l'ALL.TXT, medio-alto con l'UDP.

### Strada 4 — Sommare i due ricevitori prima del decoder (come S52D e wsprpool)

- **Non coerente** (la più realistica): per i candidati FT8 visti da tutti e due i canali e **non** decodificati da
  nessuno dei due, sommare gli LLR dei simboli, ciascuno normalizzato sul rumore del suo canale, dopo l'allineamento di
  tempo e frequenza; poi una sola prova di BP/OSD. Non serve la stessa fase: basta lo stesso periodo. È una passata in
  più sopra l'unione della strada 1, mai al suo posto (wsprpool da sola perde righe).
- **Coerente** (I/Q sommati con fase e ritardo stimati): solo con due ricevitori sullo stesso oscillatore (S52D cita K3
  e IC-7610). Oggi NBMODES non legge due I/Q insieme (IC-7610 solo Main, R9 allo 0%) e nessun tester l'ha chiesto.
  **Non consigliata ora.**
- **Guadagno** [stima]: al massimo +3 dB con i due rami uguali, circa +1 dB se uno è 6 dB più debole; con QSB lento di
  più. wsprpool (WSPR, campione piccolo): +6-11% di spot sopra l'unione. Per FT8 nessun numero pubblico, nemmeno di
  S52D. Prima di scrivere codice si misura fuori linea sui WAV appaiati della strada 1.
- **Costo sul PC vecchio**: S52D «alcune volte» la CPU del decoder; K7MDL 30-68% per alcuni secondi su due i5 a 4 core.
  Su 2 core vecchi va fatta solo sui candidati falliti in comune, solo nell'ultima passata, spenta di serie e fermata
  dal regolatore del carico, come il motore sensibile. RAM: per FT8 basta un periodo del secondo canale (15 s a 12 kHz
  in 16 bit, circa 0,4 MB), non una copia del buffer `d2` intero (30 minuti, circa 43 MB).
- **Rischi**: decodifiche false dall'OSD sui dati sommati (servono CRC, i filtri anti-falsi della fase tardiva e un
  segno proprio); tempo della finale che si allunga. Va fatta come passata in più: le righe di oggi restano identiche.
- **Si riusa**: catena FT8 multithread (`lib/ft8var/ft8bvar.f90`), modello del motore sensibile (passata solo sui
  falliti), regolatore `NbmDecodeLoad`, WAV appaiati.
- **Lavoro**: lungo (Fortran del decoder, secondo buffer verso il decoder, banco con WAV appaiati, prova in aria).

### Nota: la diversità di tempo di S52D (un ricevitore solo)

S52D sommava anche due trame dello stesso messaggio in due periodi (un CQ ripetuto). NBMODES oggi usa la ripetizione
solo per confermare le righe deboli ([BIS] del filtro a priori), non per sommarle. Vale solo per i messaggi ripetuti
uguali (CQ, chiamate ripetute), non per il resto del QSO. È un'altra voce, da studiare a parte se interessa.

## 4. Proposta

**Consigliata: strada 1**, cominciando dal passo 0 che non chiede codice: IV3DXW prova il doppio ascolto SDR + radio,
prima con la stessa antenna (riferimento) e poi con l'SDR su una seconda antenna a blocchi alterni, e riporta «S+R /
solo S» e le righe della radio. Insieme si decide il freno sulle righe S (oggi possono far partire W&P). Se la seconda
antenna porta righe in più, si fa il codice piccolo della strada 1 (dB migliore, segno R/S, contatore azzerabile, righe
nel registro, WAV appaiati). La strada 2 viene dopo quasi gratis, ma solo col freno. La strada 3 solo se qualcuno ha
due ricevitori che non stanno in un'istanza sola. La strada 4 solo se i WAV appaiati mostrano un guadagno vero fuori
linea sopra l'unione, e comunque spenta di serie sui PC vecchi.

Verifica avversaria fatta il 16/12 con due agenti (codice e costi; fonti e guadagni): corretti la lettura dei numeri
di wsprpool (guadagno sopra l'unione, non sul ricevitore migliore), la formula MRC (vale solo con i pesi giusti), il
fading lento, la CPU di K7MDL, i numeri di RAM, il metodo di misura del passo 0, i casi in cui l'SDR è la stessa
antenna (TCI, IC-7610) e le righe S che oggi passano dalla risposta automatica.

Domanda per IC8TEM: quale strada (o solo il passo 0 con IV3DXW per ora)? Risposta nella sezione 5.

## 5. Scelta di IC8TEM (16/12) e istruzioni per IV3DXW

IC8TEM: «Strada 1 subito» e, per il rischio TX, «Solo per KiwiSDR/remoti». Fatto nel programma (voce 450):

- **Contatori** S+R, solo S e solo R per banda, contati a periodo finito, a blocchi di 15 minuti (00, 15, 30, 45). Nel
  riquadro Stato, riga SDR: il blocco in corso sulla banda della radio («S+R 120 · solo S 14 · solo R 30 (40m, dalle
  10:30 UTC)»); nel fumetto il blocco precedente e i totali dall'avvio, con la differenza di dB S-R. Nel registro
  verboso una riga per periodo («DIVERSITA' periodo 103015 40m: …») e una riga riassuntiva ogni 15 minuti
  («DIVERSITA' 15 minuti 10:30-10:45 UTC 40m: S+R …, solo S … (…%), solo R … (…%), S-R medio … dB su …»). «Solo R»
  conta solo nei periodi che l'SDR ha davvero decodificato quasi interi (non nei periodi di TX, non con l'SDR fermo o
  ricollegato a metà); un messaggio ripetuto nello stesso periodo (più ping MSK144) conta una volta, per tutte e due le
  parti.
- **A scelta, nel popup del doppio ascolto** (spenti di serie): segno «[S+R]» sulle righe della radio sentite anche
  dall'SDR, «[S+R, S +n dB]» se l'SDR le ha sentite meglio, «[R]» su quelle che ha solo la radio; audio dell'SDR di ogni
  periodo salvato accanto al WAV della radio (`aammgg_hhmmss_S.wav`, solo con File › Salva › «Salva tutto l'audio»). I segni stanno dopo lo spazio non separabile in
  fondo alla riga: doppio clic, risposta e log non cambiano.
- **Freno**: con il secondo canale da un ricevitore lontano (KiwiSDR I/Q e audio, SpyServer; rtl_tcp, TCI e SDRangel se
  l'host non è questo PC né la rete di casa) le righe «solo S» non fanno partire funzioni Wait, W&P e risposta al CQ
  (Multi Answer e auto-sequenza già non le ricevevano). Il clic dell'operatore resta libero; con un SDR di casa non
  cambia niente. Riga nel registro quando un CQ o una chiamata per me viene fermata con una funzione automatica accesa.

**Istruzioni per IV3DXW** (prova di un paio d'ore, più giorni se possibile):

1. Radio in CAT come sempre; un SDR **a parte** (non il TCI della stessa radio, non l'IC-7610) in File › Sorgente SDR,
   con «Ricevi dall'SDR» acceso; al popup «Doppio ascolto disponibile» scegli «Attiva doppio ascolto». Se vuoi, spunta
   anche «Salva l'audio dell'SDR…» e accendi File › Salva › «Salva tutto l'audio»: i due WAV di ogni periodo servono per un
   confronto fuori linea.
2. **Riferimento, 30 minuti**: la stessa antenna su radio e SDR (con uno splitter). Le righe «solo S» e «solo R» che
   escono qui sono il fondo del metodo (ricevitori e decoder diversi), da togliere dopo.
3. **Antenne diverse a blocchi di 15 minuti**: antenna A sulla radio e B sull'SDR per un blocco, poi scambiate per il
   blocco dopo, e così via (A-B-A-B…), cambiando allo scoccare dei 00, 15, 30, 45. Stessa banda e stesso modo.
4. Manda il registro verboso (righe «DIVERSITA' 15 minuti») o una foto del fumetto della riga SDR. Si confrontano le
   percentuali di «solo S» e «solo R» e la differenza di dB S-R fra i blocchi A e B, togliendo il fondo del punto 2.
