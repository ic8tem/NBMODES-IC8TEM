# Collaudo in aria RX/TX guidato — IC-7300 + microHAM (voce 135)

Una versione a parte di NBMODES, **NBMODES-COLLAUDO-ARIA**, che si installa accanto a quella normale e ha
impostazioni, registro verboso, ALL.TXT, log ADIF e WAV suoi. Al primo avvio copia le impostazioni e il log
della versione normale (radio, audio, nominativo sono già quelli tuoi), spegne Multi Answer, gli invii a
QRZ/Club Log, gli aggiornamenti automatici e le altre funzioni che confondono la prova, e accende la lettura
di potenza e ROS. Non si aggiorna da sola.

Compilazione: opzione CMake `-DNBM_COLLAUDO_ARIA=ON` (installatore `NBMODES-COLLAUDO-ARIA-<versione>-…`).

## Regole di sicurezza

- Il collaudo **non comanda la radio e non trasmette mai**: legge soltanto (stato CAT, potenza/ROS/ALC che
  Hamlib legge già durante la TX, ALL.TXT, ADIF, WAV salvati). Ogni passo in TX lo dice in un riquadro giallo
  e nomina il pulsante che premi tu: «Prova PTT», «Accorda», «Abilita TX».
- Per ogni banda prima **bassa potenza (10 %)**, poi l'**alta (50-60 %, 100 W solo per 5 secondi)** solo se la
  bassa è riuscita. Senza accordatore il ROS è quello dell'antenna: con ROS alto su una banda, lì niente alta potenza.
- Resta sempre davanti alla radio; frequenza libera prima di ogni «Accorda».
- Chiudi la versione normale prima di aprire quella di collaudo (la porta CAT del router è una sola). Meglio
  chiudere anche YA-GT.

## Come si usa

Menu **Collaudo › Collaudo in aria RX/TX (IC-7300 + microHAM)…** (si apre da solo 3 secondi dopo l'avvio).

- A sinistra i passi (○ da fare, ✔ riuscito, ✘ non riuscito, ↷ saltato; «(TX)» = il passo trasmette;
  «facolt.» = si può saltare senza rovinare il collaudo).
- A destra: cosa fare, esito atteso, il riquadro **«Cosa vede il programma»** (aggiornato ogni 3 secondi:
  frequenza e modo letti, decodifiche, DT, livello RX dai WAV, potenza/ROS/ALC della TX) con la sua proposta.
- **Riuscito / Non riuscito / Salta** decidono il passo (con la nota) e portano al passo successivo.
  **«Come dice il programma»** usa la proposta del programma.
- Mentre la finestra è aperta il salvataggio dei WAV è su **«Salva tutto»**; alla chiusura torna com'era.
- Ogni passo scrive nel registro verboso le righe `COLLAUDO-ARIA: passo N id INIZIO` e `… FINE esito | programma: …`,
  e a ogni TX finita il riassunto di potenza, ROS e ALC.
- Gli esiti restano anche chiudendo il programma: il collaudo si può fare in più volte. «Nuovo collaudo» azzera.

## I passi (circa 30-40 minuti)

| Passo | Cosa | TX |
|---|---|---|
| CAT dal router microHAM | IC-7300 sulla porta CAT virtuale del router (non la COM USB della radio), stessa velocità del CI-V, 94h, «CI-V USB Port» = Unlink from [REMOTE], «Leggere e visualizzare PWR e SWR» spuntato | — |
| PTT via RTS | Metodo PTT «RTS» sulla porta PTT del router; 10 % | Prova PTT |
| Scheda audio microHAM e USB-D | «USB Audio CODEC» della microHAM (non quello dell'IC-7300: stesso nome), Modo «Data/Pkt», sulla radio DATA MOD = ACC | — |
| Per 40, 30, 20, 15, 10 m | ricezione FT8 (2 minuti), Accorda a bassa potenza, Accorda ad alta potenza, QSO FT8 facoltativo | Accorda, Abilita TX |
| 40 e 20 m | FT4 (1 minuto, CQ facoltativo) | Abilita TX (facolt.) |

Facoltativi: tutti i passi dei 30 m, la ricezione dei 10 m (spesso senza attività), i QSO. Senza decodifiche su
un passo facoltativo il programma propone «Salta».

## Cosa controlla il programma

| Passo | Riuscito se |
|---|---|
| CAT | radio collegata, frequenza letta, nessun errore della radio durante il passo |
| PTT | TX accesa e spenta, potenza letta > 0 W (se il programma è in TX ma la radio dà 0 W: RTS non arriva) |
| Audio | radio in USB-D (in USB semplice l'audio arriverebbe dal microfono) |
| Ricezione | radio sulla banda giusta in USB-D; almeno 3 decodifiche FT8 (1 in FT4); DT in mezzo entro ±0,5 s; livello RX dai WAV fra 15 e 80 dB (consigliato 30-60), senza saturazione |
| Accorda bassa | TX sulla banda giusta, al massimo 25 W, ROS sotto 2, ALC sotto il 30 % |
| Accorda alta | almeno 40 W, ROS sotto 2 e non oltre +0,3 rispetto alla bassa, ALC non salito di oltre il 20 % (altrimenti RF che rientra) |
| QSO | un QSO della banda e del modo entrato nel log |

Il verdetto: **COLLAUDO RIUSCITO** se nessun passo obbligatorio è non riuscito o mancante; **NON RIUSCITO** se
uno obbligatorio è non riuscito; **NON COMPLETO** se ne manca qualcuno. «Da verificare» elenca i passi in cui
il tuo esito e quello del programma non sono d'accordo.

## Lo zip per Claude

**«Prepara zip per Claude»** scrive in `Documenti\NBMODES-COLLAUDO-ARIA\collaudo-aria-AAAAMMGG-hhmmss-UTC.zip`
(niente viene inviato):

- `collaudo-rapporto.txt`: verdetto, ogni passo con ora, tuo esito, proposta del programma, nota;
- `NBMODES-verbose-collaudo.log`: il registro verboso dall'inizio del collaudo (al massimo gli ultimi 60 MB);
- `ALL-collaudo.txt`: le righe di ALL.TXT dall'inizio del collaudo;
- `wav/`: i WAV salvati durante il collaudo (fino a 200 MB);
- `impostazioni-senza-credenziali.ini`: l'ini con password, chiavi, utenti e token tolti;
- `qso-collaudo.adi`: i QSO del collaudo (anche fuori dallo zip, `qso-collaudo-….adi`, da importare a mano nel
  log normale);
- `pc.txt`: Windows, processori, RAM, schede audio.

Le chiavi di QRZ e Club Log stanno nel portachiavi di Windows, non nell'ini: nello zip non ci sono.

## Codice

- `widgets/NbmAirCheckup.hpp`: logica pura (passi, misure, valutazione, verdetto, rapporto, ini senza
  credenziali, ADIF e ALL.TXT della sessione, livello dei WAV). Prova `test_nbm_air_checkup`.
- `widgets/NbmAirCheckupWindow.cpp/.hpp`: la finestra; zip con `nbm::ZipWriter` (NbmCollaudo.cpp, va anche su
  Windows 7).
- `widgets/mainwindow_collaudo.cpp`: menu Collaudo e collegamento allo stato della radio (solo lettura).
- `main.cpp`: primo avvio della build di collaudo (Multi Answer spento, PWR e SWR acceso).
- Foto: `NBM_TEST_GUI=1 NBM_AIR_DEMO=<cartella>` col programma in `--test-mode`: misure finte, 6 immagini e
  uno zip di prova; nessun comando verso la radio.

## Non verificato

Provato solo in `--test-mode`, senza radio. I testi dei menu dell'IC-7300 e della microHAM vanno confermati
da IC8TEM col collaudo vero.
