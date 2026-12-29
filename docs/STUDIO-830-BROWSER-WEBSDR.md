# Un browser dentro NBMODES per KiwiSDR e WebSDR (voce 830, 29/12/2026)

Richiesta di IC8TEM: «un browser interno al programma (edge webview o chromium) che si usi per aprire le pagine web kiwisdr o websdr
per prelevare l'audio e tenere attivo il watchdog di disconnessione: che peso può avere sulla CPU GPU RAM».

È uno studio: **il programma non è cambiato**. Nessuna funzione nuova finché IC8TEM non decide.

## Quanto pesa

Pagina con audio e cascata accesi. [M] = misurato qui, [S] = stimato. «8% di un core» è l'1% di questo PC, che ha 8 processori logici. RAM
**in uso** = occupata adesso; **impegnata** = quella che Windows deve garantire, anche su disco.

| Strada | CPU qui (i7-7700), % di un core | CPU su un PC vecchio a 2 core, % di tutto il PC | GPU (Intel HD 630) | RAM in uso / impegnata | Disco | Installatore | Windows 7 |
|---|---|---|---|---|---|---|---|
| a) WebView2 dentro NBMODES | 8% [M]; 12% senza GPU [M] | 8-19% [S] | 2% [M] | 82 / 133 MB [M] | 0 se c'è già; il motore qui occupa 1,15 GB [M] | +0,2 MB [M] | motore fermo al 2023, senza correzioni |
| a) lo stesso, sul WebSDR vero di Twente | 10% [M] | 10-15% con la GPU [S]; senza, non misurato | 0,2% [M] | 117 / 165 MB [M] | come sopra | come sopra | come sopra |
| b1) Qt WebEngine 5.15 | come Chrome [S] | 10-19% [S] | come Chrome [S] | come Chrome [S] | +240 MB e librerie [M sul pacchetto] | +94 MB, raddoppia (la 1.10.0 era di 87 MB) [M sul pacchetto] | probabilmente no [S] |
| b2) CEF | come Chrome [S] | 10-19% [S] | come Chrome [S] | come Chrome [S] | oltre 250 MB [S] | circa +130 MB, o +170 con la 109 [M sul pacchetto] | solo la 109 |
| c) browser dell'operatore (Chrome) | 10% [M] | 10-19% [S] | 2% [M] | 130 MB [M] / 210 MB [S] | 0 | 0 | col browser che c'è |
| **d) KiwiSDR diretto in audio, già in NBMODES** (solo il collegamento) | **0,1% [M]** | **sotto l'1% [S]** | **0** | **3 MB in uso in più [M]** | **0** | **0** | **sì** |

**In parole semplici**: una pagina con la cascata accesa costa circa cento volte più CPU del collegamento diretto (misurato in audio, senza la cascata
di NBMODES; il modo I/Q non è misurato) e impegna **quasi tanta RAM quanta la finestra di NBMODES** (139 MB nella 1.17.0, `docs/OTTIMIZZAZIONI.md:59`).
Su un PC a 2 core toglie fra un decimo e un quinto del processore proprio mentre NBMODES decodifica. **Spegnendo la cascata della pagina la CPU
scende da 8 a 1,5%, la RAM no.**

**Da sapere subito**: il KiwiSDR diretto ha un difetto da correggere **prima** di usarlo su ricevitori con limite giornaliero: può far bloccare
l'indirizzo dell'operatore (sezione 4).

## 1. Che cosa c'è già in NBMODES

- **Il KiwiSDR senza browser c'è dalla 1.11.0** (voce 44b), in File › Sorgente SDR, sia in I/Q sia in audio:
  `Audio/NbmIqSources.hpp:51-54`, client in `Audio/NbmKiwiIq.cpp`, decodificatore dell'audio in `Audio/NbmKiwiAudio.cpp`.
- Il **watchdog** c'è già lì: apertura non riuscita in 10 s e nessun dato da 15 s (`Audio/NbmKiwiIq.cpp:702-730`), server pieno, password rifiutata,
  server spento (`216-223` e `598-620`). Riprova al massimo ogni 30 s. Nella barra di stato avvisa solo per i rifiuti: **rete caduta e dati fermi
  finiscono solo nel registro**.
- In I/Q il **ritardo di rete** si misura con l'ora GPS del ricevitore e si toglie dal DT (`Audio/NbmKiwiIq.cpp:660-690`). In audio si
  scrive a mano con `ritardo=`.
- Il manuale dice che **non è ancora stato provato con un server vero** (`manual/manual_it.html:12735-12745`).
- C'è l'avviso «Audio di ricezione muto» per qualunque ingresso (voce 574, `manual/manual_it.html:2234-2239`).
- **Non c'è**: niente per i WebSDR classici, niente browser (Qt WebEngine è escluso anche dalla nostra Qt per Mac,
  `.github/scripts/build-qt-macos.sh:148-150`), niente cattura dell'audio del sistema (loopback).

## 2. Le strade a confronto

| | a) WebView2 | b1) Qt WebEngine 5.15 | b2) CEF | c) browser dell'operatore | d) collegamento diretto |
|---|---|---|---|---|---|
| Col nostro compilatore (MSYS2) | sì: MSYS2 ha `webview2-loader` per ucrt64 [1] | sì, **da poche settimane**: MSYS2 ha `qt5-webengine` 5.15.19 (7-22/12/2026) [1]; Qt ufficialmente chiede Visual Studio [15] | no: chiede Visual Studio [2]; non provato | niente da compilare | **già fatto** |
| Windows 7 e 8.1 | fermo alla **109**, senza correzioni [3][4] | molto dubbio: il pacchetto toglie la definizione che puntava a Windows 7 [5]; se parta lì non è provato | ferma alla 109 [2] | sì, col browser che c'è | **sì** |
| Correzioni di sicurezza | da sole, su Windows 10 e 11 | base Chromium 87 del 2020, correzioni portate indietro da Qt; tocca a noi ripubblicare | tocca a noi, a ogni versione | le fa il browser | niente pagine, niente motore |
| Linux e macOS | no | Linux sì; Mac da ricompilare | sì, altri pacchetti | sì | **sì** |
| WebSDR classici | sì | sì | sì | sì | no |

- **WebView2 su Windows 7**: Microsoft dice che la 109 è l'ultima; i file per programmarlo (SDK) dalla 1.0.1519.0 in su vogliono Windows 10 [3]. Una versione
  più nuova fissata nel pacchetto su Windows 7 non parte.
- **Versione fissata (Fixed Version)**: Microsoft scrive «over 250 MB» [6]. Va bene solo la versione condivisa, che si aggiorna da sola ed è già
  presente su quasi tutti i Windows 10 e 11.
- **32 bit**: il pacchetto MSYS2 di Qt WebEngine c'è solo per i 64 bit (ucrt64, clang64, clangarm64) [5]. La nostra versione a 32 bit
  resterebbe fuori.

## 3. Come si preleva l'audio

| Modo | Da quale Windows | Difetti |
|---|---|---|
| Solo il processo del browser | documentato da **Windows 10 build 20348**, cioè in pratica Windows 11 [7]; OBS lo usa da Windows 10 2004 [8] | **Windows 7, 8 e i primi 10 fuori** |
| Tutto il sistema (quello che va all'uscita audio) | Vista e Windows 7; prima di Windows 10 1703 serve un trucco per gli eventi [9] | prende anche gli altri suoni: avvisi, musica, un altro programma. Se si toglie il volume all'uscita può sparire |
| Cavo virtuale | tutti | programma in più da installare; l'operatore deve mandare lì il browser. È quello che consiglia websdr.org [10]. Con NBMODES funziona **già oggi** |
| Flusso diretto | tutti | solo KiwiSDR |

Dentro una pagina nostra si potrebbe anche leggere l'audio con JavaScript, ma vuol dire agganciarsi al codice di siti altrui: si rompe a
ogni loro modifica e per WebSDR il codice non è libero.

**Le decodifiche ne soffrono?** Provato col nostro decoder (`nbmodes-decoder` di `wsjtx-build-1100`, FT8, `-d 3`) sulle 40 registrazioni
FT8 affollate del banco:

| Prova | Decodifiche | Differenza | Segnali sotto −15 dB persi |
|---|---|---|---|
| Registrazione originale | 994 | — | — |
| Stesso audio, al livello usato per la prova di compressione | 996 | — | — |
| **Compressione come quella del KiwiSDR** (ADPCM a 4 bit, 48 kbit/s), simulata | 935 | **−6%** | **62 su 296 (21%)** |
| Ritardo di 0,5 s | 970 | −2% | 22 su 295 |
| Ritardo di 1 s | 962 | −3% | 32 su 295 |
| Ritardo di 1,5 s | 918 | −8% | 48 su 295 |
| Ritardo di 2 s | 786 | **−21%** | 98 su 295 |
| Ritardo di 2,5 s | 48 | **−95%** | 291 su 295 |
| Un buco di 0,1 s ogni 2 s | 912 | −8% | 60 su 295 |

- **Compressione**: si sente sui deboli. Nel nostro KiwiSDR audio è accesa di serie; con `comp=0` si toglie, ma il gestore
  manda quattro volte i dati (192 kbit/s invece di 48). Il
  modo I/Q non comprime mai. La compressione dei WebSDR classici non l'ho misurata.
- **Ritardo**: dal browser arriva così com'è e si somma al DT delle stazioni. NBMODES sa toglierlo dalle sorgenti KiwiSDR (`ritardo=` e
  ora GPS), non dall'ingresso della scheda audio. Il ritardo di una pagina vera non l'ho misurato.
- **Stabilità**: ogni volta che la pagina resta senza dati e riempie di nuovo la sua riserva d'audio, il DT salta e resta un buco.
- **Banda**: è quella del filtro scelto nella pagina. Se resta quello della voce (circa 2,7 kHz), le stazioni più in alto nella cascata
  spariscono. Il nostro KiwiSDR audio chiede 100-4900 Hz.

Le prove di ritardo spostano l'audio dentro un periodo di 15 s, quindi la coda esce dal periodo, come succede dal vero.

## 4. Watchdog e regole dei gestori

**Come accorgersi che si è staccato**

| Segno | KiwiSDR diretto | Pagina nel browser |
|---|---|---|
| Flusso fermo | nessun dato da 15 s (c'è già) | audio a zero assoluto per qualche secondo: si vede solo dal suono |
| Server pieno | messaggio `too_busy` (c'è già) | testo nella pagina, diverso per ogni sito |
| Tempo scaduto | `inactivity_timeout`, `ip_limit` | testo nella pagina, diverso per ogni sito |
| Pagina chiusa o caduta | non si applica | WebView2 lo segnala; col browser esterno no |

Con un browser la causa si vedrebbe male: un WebSDR muto può voler dire tempo scaduto, rete caduta o solo silenziatore chiuso.

**Le regole**

- **KiwiSDR**: il gestore può mettere un limite d'inattività, che riparte quando si tocca la sintonia, e un limite di minuti al giorno per
  indirizzo IP [11]. Un minuto prima la pagina ufficiale chiede di chiudere un riquadro per restare collegati, e quel clic manda
  `SET inactivity_ack` [12]. Il gestore può anche limitare, fino a zero, i posti per i programmi che non sono la pagina Kiwi [12].
- **WebSDR**: non ho trovato regole d'uso scritte sui limiti di tempo né un'interfaccia per programmi. Le domande frequenti consigliano il
  microfono o un cavo virtuale per decodificare i modi digitali [10]. Il programma del server non è pubblico [10]: scrivere un client diretto vorrebbe
  dire ricostruire il protocollo dal sito, senza permesso. **Prima si chiede all'autore, PA3FWM.**
- L'elenco pubblico rx.kiwisdr.com si apre solo premendo un pulsante, a quanto pare per fermare i programmi automatici: NBMODES non deve
  scaricarlo da solo.

**Che cosa può fare il watchdog**: ricollegarsi dopo una caduta di rete, al massimo ogni 30 s. **Che cosa non deve fare**: mandare da solo
`inactivity_ack`, toccare la sintonia per finta, ricaricare la pagina a tempo scaduto, cambiare indirizzo. A tempo scaduto si ferma e lo dice;
riparte solo con un clic dell'operatore.

**I punti 1 e 2 qui sotto hanno la correzione scritta il 29/12, da finire con la voce 832**: se chiude il gestore NBMODES si ferma e aspetta l'operatore; se cade la
rete fa al massimo quattro collegamenti. I numeri di riga sono quelli di prima della correzione. Il testo resta com'era nello studio.

**Da correggere in quello che c'è già** (visto leggendo il codice, non provato con un server vero):

1. **`ip_limit` (minuti del giorno finiti) non è riconosciuto come rifiuto** (`Audio/NbmKiwiIq.cpp:216-223` e `589-596`): si resta senza dati e si riprova
   ogni 30 s, senza dire il motivo all'operatore. Il server conta questi tentativi e **al quinto mette l'indirizzo IP nella lista nera** [12]: bastano
   circa due minuti. È dedotto dai due sorgenti;
2. dopo `inactivity_timeout` NBMODES avvisa ma **si ricollega da solo dopo 30 s** (`Audio/NbmKiwiIq.cpp:513-529`): in pratica salta il limite del
   gestore. Dovrebbe fermarsi e aspettare un clic;
3. rete caduta e dati fermi vanno detti anche nella barra di stato.

## 5. Le misure

**Come.** PC: i7-7700, 32 GB, Intel HD 630, Windows 10 22H2. WebView2 158 e Chrome 159, già installati. Finestra 1060×740 fuori dallo schermo, audio
muto, profili temporanei. Pagina di prova locale: finto KiwiSDR con audio FT8 vero compresso a 12 kHz e cascata da 1024 punti a 23 righe al
secondo. Tre ripetizioni da 60 s per ogni stato. Si sommano **tutti** i processi del browser (6-10); GPU dai contatori di Windows. RAM in uso =
memoria privata in uso; impegnata = memoria privata. Le pagine del motore condivise fra i processi non sono contate.

| Stato | CPU, % di un core (3 prove) | GPU 3D | RAM in uso, MB | RAM impegnata, MB |
|---|---|---|---|---|
| **WebView2 con la GPU** | | | | |
| pagina vuota | 0,3 / 0,0 / 0,1 | 0 | 58 / 75 / 80 | 101 / 124 / 130 |
| pagina ferma | 0,4 / 0,2 / 0,2 | 0 | 63 / 74 / 75 | 106 / 124 / 125 |
| audio, cascata spenta | 1,5 / 1,6 / 1,5 | 0 | 71 / 80 / 80 | 120 / 130 / 129 |
| audio e cascata | 7,8 / 9,2 / 7,8 | 2,1-2,4% | 80 / 85 / 82 | 130 / 135 / 133 |
| audio e cascata, finestra ridotta a icona | 3,8 / 1,1 / 2,7 | 0,2-1,0% | 82 / 83 / 86 | 132 / 133 / 136 |
| **WebView2 senza GPU, 2 core** | | | | |
| pagina vuota | 1,4 / 0,1 / 0,2 | 0 | 49 / 58 / 61 | 83 / 97 / 100 |
| pagina ferma | 0,4 / 0,4 / 0,2 | 0 | 51 / 58 / 58 | 85 / 97 / 97 |
| audio, cascata spenta | 1,5 / 1,5 / 1,3 | 0 | 59 / 63 / 62 | 98 / 103 / 102 |
| audio e cascata | 13,7 / 11,9 / 11,9 | 1,2-1,3% | 65 / 67 / 66 | 104 / 107 / 105 |
| audio e cascata, finestra ridotta a icona | 2,0 / 1,8 / 1,2 | 0 | 65 / 69 / 67 | 104 / 108 / 107 |
| **Chrome senza finestra** | | | | |
| pagina ferma | 4,9 / 1,7 / 0,5 | 0-0,7% | 111 / 201 (*) / 128 | — |
| audio, cascata spenta | 1,5 / 1,5 / 1,3 | 0 | 118 / 125 / 130 | — |
| audio e cascata | 14,6 (*) / 9,7 / 10,1 | 2,1-2,5% | 297 (*) / 129 / 130 | — |
| **WebSDR di Twente, WebView2 con la GPU** | | | | |
| audio e cascata | 9,5 / 10,1 / 10,1 | 0,2% | 113 / 118 / 119 | 161 / 166 / 166 |
| **KiwiSDR diretto** (il nostro client in un programmino a parte, stesso finto server) | 0,0 / 0,1 / 0,1 | 0 | 11, programma intero | 34, programma intero |

(*) In alcune prove Chrome aveva acceso un processo suo in più, che non c'entra con la pagina.

- Il WebSDR vero è stato aperto **una volta sola**, per circa cinque minuti, e poi chiuso.
- «Senza GPU, 2 core» vuol dire opzione `--disable-gpu` e affinità 5 (due core fisici). Resta un 1,2% di GPU 3D: motivo non accertato.
- Con la pagina di prova visibile l'audio non ha avuto buchi (su Twente non l'ho contato). Quando la finestra è stata ridotta a icona ne sono comparsi uno o due.
- Non ho fatto prove lunghe: se la RAM cresca dopo ore non lo so.

**Come passo al PC vecchio** (Windows 7, 4 GB, 2 core):

- **CPU**: un core di quei PC va da 2 volte (Core 2 Duo E8400 [14]) a 3 volte più piano. Quindi 8% di un core qui diventa 16-24% di un core, cioè
  8-12% di un PC a 2 core; senza GPU 12,5% diventa 25-38%, cioè 12-19%.
- **Durante la decodifica**: l'FT8 affollato chiede circa 2,7 s di CPU a periodo sull'i7 (voce 490), cioè 5-8 s su un PC vecchio. Con un quinto del
  processore occupato dal browser la fine della decodifica slitta di circa 0,2-1 s [S].
- **RAM**: 130-165 MB impegnati in più. Su 4 GB ci stanno se il resto è poco; se Windows è già al limite comincia a usare il disco.
- **GPU**: le grafiche di quei PC spesso non sono accettate da Chromium, e allora il disegno passa alla CPU: per questo c'è la serie «senza GPU».

**Limiti.** Durante tutte le prove il PC era fra l'86 e il 100% per le compilazioni di altre sessioni, e le due serie WebView2 giravano insieme. La finestra era
fuori dallo schermo, quindi manca il lavoro di Windows per mostrarla: il peso vero sulla GPU è un po' più alto. Chrome è stato misurato senza finestra.
Banco e dati grezzi: `NBMODES-build\banco-830`.

## 6. Sicurezza e licenza

- **Pagine di altri dentro il programma**: un browser esegue codice scritto da sconosciuti, e molti WebSDR sono in `http://` senza cifratura.
  Su Windows 10 e 11 WebView2 si aggiorna da solo. Su Windows 7 resterebbe un motore fermo al 2023, dentro un programma che comanda la radio.
- Con Qt WebEngine o CEF il motore è nel nostro pacchetto: **ogni falla di Chromium diventerebbe una nostra versione urgente**.
- Se mai si facesse: processo separato, solo gli indirizzi scritti dall'operatore, niente scaricamenti, niente accesso ai file, nessun
  collegamento fra la pagina e i comandi di NBMODES.
- **GPLv3**: Qt WebEngine è LGPLv3/GPL e Chromium ha licenze compatibili; CEF è BSD. L'SDK di WebView2 è in stile BSD [13], ma il motore di
  Edge è chiuso: usarlo come componente già installato da Windows è la strada più sostenibile, metterlo nel nostro pacchetto è da evitare.
  Non è un parere legale. Il collegamento diretto non ha questi problemi.

## 7. Raccomandazione

**Niente browser dentro NBMODES. Si rifinisce il KiwiSDR diretto, che c'è già.** Per i WebSDR classici resta il browser dell'operatore con
il cavo virtuale: si può fare già oggi, anche su Windows 7, e basta una pagina nel manuale. Per i WebSDR però **il peso resta quello di un
browser**: il risparmio vale solo per i KiwiSDR. Il manuale deve dire di spegnere la cascata della pagina.

Che cosa rifinire, se IC8TEM dice sì, in quest'ordine:

1. **non riprovare più da soli** dopo `ip_limit` e dopo il limite d'inattività: avviso nella barra di stato e un clic per ripartire
   (**scritto il 29/12, da finire con la voce 832**);
2. dire nella barra di stato anche rete caduta e dati fermi;
3. provare il KiwiSDR diretto con un ricevitore vero (non è mai stato fatto), **solo dopo il punto 1**;
4. scrivere nel manuale quanto costa la compressione e lasciare la scelta all'operatore (`comp=0` pesa sulla rete del gestore);
5. un elenco dei preferiti con gli indirizzi scritti dall'operatore, e un pulsante che apre la pagina nel suo browser.

**Tempo**: i due modi del KiwiSDR sono stati scritti e provati in un giorno (16/12). I punti 1, 2, 4 e 5 sono più piccoli: **al massimo un
giorno**, prove comprese. Il punto 3 dipende da un ricevitore vero. Per un browser interno non ho una base per stimare i giorni.

## DOVE POTREI SBAGLIARE

1. **Il passaggio al PC vecchio è un calcolo, non una prova.** Un PC vero da 4 GB con Windows 7 può andare meglio o peggio. In più il PC qui
   era al 100% per le compilazioni di altre sessioni: il tempo di CPU può essere gonfiato.
2. **La pagina e la compressione di prova sono mie**, più semplici di un KiwiSDR vero. Il KiwiSDR vero non l'ho misurato: l'elenco pubblico si
   apre solo con un pulsante, a quanto pare contro i programmi automatici, e mi sono fermato.

**L'obiezione più forte**: IC8TEM ha chiesto KiwiSDR *o WebSDR*. La strada consigliata non porta i WebSDR dentro NBMODES, e molti operatori
un cavo virtuale non lo sanno configurare: su Windows 11 un browser interno sarebbe più comodo. Risposta: il programma deve girare su
Windows 7, e lì proprio quella strada non c'è. Se un giorno contassero solo Windows 10 e 11, WebView2 con la cattura del solo processo
tornerebbe la scelta giusta.

## Fonti (lette il 29/12/2026)

1. Pacchetti MSYS2 ucrt64 (`qt5-webengine` 5.15.19-3: 94 MB compresso, 239 MB installato; `webview2-loader` 1.0.3912.50):
   https://repo.msys2.org/mingw/ucrt64/
2. CEF, versioni e strumenti: https://chromiumembedded.github.io/cef/branches_and_building (dal riassunto della ricerca);
   dimensioni: https://cef-builds.spotifycdn.com/index.json
3. Microsoft, fine del supporto di Edge e WebView2 su Windows 7 e 8 (dal riassunto della ricerca: la pagina rifiuta la lettura automatica):
   https://blogs.windows.com/msedgedev/2022/12/09/microsoft-edge-and-webview2-ending-support-for-windows-7-and-windows-8-8-1/
4. Microsoft, ciclo di vita di Edge: https://learn.microsoft.com/en-us/lifecycle/products/microsoft-edge
5. MSYS2, ricetta di `qt5-webengine` (la modifica 0001 toglie `_WIN32_WINNT=0x0601`, cioè Windows 7):
   https://github.com/msys2/MINGW-packages/tree/master/mingw-w64-qt5-webengine
6. Microsoft, distribuzione di WebView2: https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/distribution
7. Microsoft, cattura per processo:
   https://learn.microsoft.com/en-us/samples/microsoft/windows-classic-samples/applicationloopbackaudio-sample/
8. OBS, cattura per programma: https://obsproject.com/kb/application-audio-capture-guide
9. Microsoft, loopback WASAPI: https://learn.microsoft.com/en-us/windows/win32/coreaudio/loopback-recording
10. WebSDR.org, domande frequenti: http://websdr.org/faq.html
11. KiwiSDR, guida: http://kiwisdr.com/info/
12. KiwiSDR, sorgenti del server (`rx/rx_cmd.cpp`, `rx/rx_server.cpp`, `web/kiwi/kiwi.js`, `web/kiwi/admin.js`):
    https://github.com/jks-prv/KiwiSDR
13. Licenza dell'SDK WebView2: https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.1518.46/License
14. PassMark su un core (dal riassunto della ricerca), Core 2 Duo E8400 circa 1236, i7-7700 circa 2445:
    https://www.cpubenchmark.net/cpu.php?id=955
15. Qt, che cosa serve per compilare Qt WebEngine 5.15 (Visual Studio o clang-cl):
    https://doc.qt.io/qt-5/qtwebengine-platform-notes.html
