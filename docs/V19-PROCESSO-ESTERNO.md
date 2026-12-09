# Voce 19 – Airscatter e KST in un processo esterno: valutazione

Ramo `v19-esterno` (9/12). Richiesta: «valutare lo split (meno risorse impegnate) oltre al gating ≥50 MHz».
Prima misurare, poi decidere (COMMIT-MANCANTI, voce 19).

## In breve

- **Un processo esterno non conviene.** A riposo Airscatter e KST non costano niente di misurabile dentro
  il programma. Un processo in più costa almeno 35 MB impegnati e 13 MB di RAM in uso, e sposta solo il problema.
- **Il costo vero è un altro: il calcolo delle finestre degli aerei, fatto nella finestra principale.**
  `nbm::aircraft::windows()` fa 901 passi da un secondo per ogni aereo e per ogni percorso. La tabella stazioni
  della chat KST lo ripete per **ogni utente**, ogni 2 minuti (e a ogni utente che entra). Con
  Airscatter acceso e la finestra KST aperta, la finestra principale resta bloccata per secondi o decine di secondi.
- **Rimedio piccolo, prototipo in questo ramo:** un prefiltro prudente salta subito gli aerei che in 15 minuti non
  possono arrivare né sul percorso né sopra l'orizzonte delle due stazioni. Le finestre restano identiche
  (verificato), il calcolo va da 27 a 63 volte più svelto. Il prefiltro è **acceso** (9/12, su richiesta di IC8TEM) in `nbmSetupAircraft`; `NBM/AS/Prefilter=false` lo spegne.

## Cosa c'è oggi nel processo

| Parte | Creata all'avvio | Lavora quando |
|---|---|---|
| Airscatter (`nbmSetupAircraft`) | `AsState` con `QNetworkAccessManager` (nessun thread finché non parte una richiesta), `QTimer` fermo, 3 voci di menu | timer ogni 30 s, solo se acceso, da 50 MHz in su, con i locatori: una GET (airplanes.live o OpenSky), parse JSON, `windows()` verso il DX |
| KST (`nbmSetupKst`) | `nbm::KstChat` con `QTcpSocket` **non collegato**, 2 timer fermi, 2 voci di menu | solo se l'utente apre la chat; tabella utenti ogni 120 s (`KstDialog::usersTimer_`) e a ogni utente che entra (`userSeen`) |
| Righe KST (`nbmKstRows`) | – | per ogni utente: bande dal log + **`windows()` sugli aerei di Airscatter** (se acceso e con aerei) |

## Misure

PC di IC8TEM, 8 nuclei, 32 GB. Durante le misure c'erano altre compilazioni a `-j2` in corso: i tempi assoluti
sono **pessimisti**, i rapporti valgono. Solo dati finti: nessun accesso a KST, nessuna richiesta ad
airplanes.live/OpenSky.

### 1. RAM e CPU a riposo (laytest, `nbmodes --test-mode --rig-name=laytest-v19`, eseguibile 1.5.1, 45 s)

| | impegnata (privata) | in uso (working set) | CPU in 45 s | thread |
|---|---|---|---|---|
| Airscatter spento | 606,7 MB | 101,0 MB | 5,09 s | 18 |
| Airscatter acceso (`NBM/AS/On=true`) | 606,1 MB | 98,5 MB | 4,73 s | 18 |

Riga RISORSE della stessa prova: «nbmodes.exe RAM 101 MB … impegnata 607 MB … thread 15». La differenza fra acceso
e spento è sotto il rumore. Con `NBM_TEST_GUI` il timer non parte e in test-mode la frequenza è HF, quindi qui si
misurano solo gli oggetti creati all'avvio: in pratica non costano niente. La creazione pigra suggerita nella voce
risparmierebbe meno di 1 MB: non vale il rischio di toccare `mainwindow_nbmlayout.cpp`.

### 2. Quanto costa un processo in più

| Processo | impegnata | in uso | thread |
|---|---|---|---|
| `udp_daemon.exe` (Qt Core + Network a riposo, il minimo per un aiutante Airscatter/KST) | 34,7 MB | 13,0 MB | 7 |
| `nbmodes-decoder.exe` (dalla riga RISORSE) | 46 MB | 14 MB | 1 |

Un aiutante fatto come `nbmodes.exe --nbm-aiutante` (sul modello di `--nbm-gpu-probe`) caricherebbe tutte le DLL
dell'eseguibile (Qt Widgets, Hamlib, FFTW, gfortran…): costerebbe più di `udp_daemon`. Su Win7 a 32 bit, o con
poca RAM, sarebbe peggio. Lo split **aggiunge** almeno 35 MB impegnati per togliere una quantità che a riposo non
si vede.

### 3. Il calcolo delle finestre (banco `bench.cpp` con 1 percorso JN70CN→JN54 + N utenti KST finti)

| aerei | utenti KST | parse JSON | `windows()` verso il DX | righe KST (`windows()` per ogni utente) |
|---|---|---|---|---|
| 50 | 30 | 0,6 ms | 64 ms | 1,8 s |
| 150 | 100 | 1,5 ms | 192 ms | **19,4 s** |
| 300 | 200 | 2,9 ms | 378 ms | **72,8 s** |

Circa 1,2 ms per aereo e per percorso. Rete e parse non contano. Conta il ciclo di 901 passi
(`destination` + 2 distanze + cross-track + along-track) per ogni aereo, anche per quelli a 1000 km dal percorso.
Nella stanza 144 MHz della KST ci sono spesso centinaia di utenti. airplanes.live restituisce tutti gli aerei entro
250 NM dal punto medio. Il blocco è reale, e capita proprio quando si sta lavorando in VHF.

### 4. Prefiltro (`bench2.cpp` e `test_nbm_aircraft_prefilter`)

Ragionamento: in `horizonS` secondi l'aereo si sposta al massimo di R = velocità × horizonS lungo il grande
cerchio. La distanza da una stazione e la distanza (cross-track) dal percorso cambiano al massimo quanto lo
spostamento. Se già alla partenza superano orizzonte o corridoio di più di R (+1 km per gli arrotondamenti),
nessun passo può dare una finestra e l'aereo si salta. Il controllo del terreno (LIVETROPOVHF) restringe soltanto,
quindi resta valido.

| aerei | percorsi (terra liscia + terreno finto) | finestre | differenze | senza prefiltro | con prefiltro |
|---|---|---|---|---|---|
| 60 | 41 × 2 | 29 | **0** | 4865 ms | 181 ms (27×) |
| 200 | 61 × 2 | 41 | **0** | 26042 ms | 413 ms (63×) |

Il QtTest `tests/unit/common/test_nbm_aircraft_prefilter` confronta 8 percorsi × 2 (terra liscia e terreno finto)
con 140 aerei finti, sparsi e fitti attorno al percorso (fino a 12 finestre per percorso). Confronta inizio, durata,
Doppler, azimut ed elevazione: 20 su 20 passati, 0 differenze.

## Proposta

1. **Fatto in questo ramo:** `aircraft::mayGiveWindow` + `setPrefilter`/`prefilter` in
   `widgets/NbmAircraft.{hpp,cpp}` (nella libreria spento finché non si chiama `setPrefilter`, o con
   `NBM_AS_PREFILTER=1`).
2. **Acceso nel programma (9/12, richiesta di IC8TEM):** una riga in `nbmSetupAircraft`,
   `nbm::aircraft::setPrefilter (m_settings->value ("NBM/AS/Prefilter", true).toBool ())`. Nessuna voce di menu
   e nessuna stringa nuova; `NBM/AS/Prefilter=false` nel file ini lo spegne. Le finestre sono le stesse, quindi
   avvisi, messaggio KST e pallini della tabella KST non cambiano. Laytest 9/12 (collegamento completo, 144,174 MHz
   FT8, `--test-mode --rig-name=laytest-v19`, `NBM_AS_DEMO=1`, senza radio, 75 s): nel log «prefiltro delle finestre
   acceso» e l avviso demo AZA784 (tra 25 s, 216 s, Doppler 21,6 Hz), nessun crash. Da provare in aria con la KST aperta.
3. **Cache per locatore (9/12, richiesta di IC8TEM):** `aircraft::GridWindowsCache` in `NbmAircraft.{hpp,cpp}`,
   tenuta in `AsState` (`kstCache`, `planesGen` cresce a ogni giro riuscito di Airscatter). `nbmKstRows` chiede
   le finestre alla cache: un calcolo per locatore e per giro (ogni 30 s), non più per ogni elenco utenti (ogni
   120 s) e per ogni utente che entra; utenti con lo stesso locatore lo condividono. Si svuota se cambiano aerei,
   il mio locatore o il corridoio. Lo stato Ora/Fra poco si valuta ancora con l'ora attuale, come prima. Test:
   `gridCache` in `test_nbm_aircraft_prefilter`. Se un giorno servisse ancora, il primo calcolo di un giro può
   andare in un thread (`QtConcurrent::run` sulla funzione pura `windows()`): niente processo e niente RAM in più.
4. **Processo esterno: non farlo.** Costa RAM invece di risparmiarla, e Airscatter è legato al programma:
   `dxGridEntry`, frequenza, terreno e rifrazione di LIVETROPOVHF (`m_nbmLt`, in RAM e consultato a ogni passo
   del terreno), avvisi e finestre di dialogo. La tabella KST usa il log (`m_logBook`), PSKReporter e il voto dei
   locatori. Separarlo vorrebbe dire duplicare i dati del terreno o fare una chiamata fra processi per ogni
   campione. Da riconsiderare solo se un giorno un crash di rete/TLS dovesse far cadere il programma intero: in
   quel caso il modello è già pronto (`--nbm-gpu-probe` in `main.cpp`, `DecoderProcessSupervisor.cpp`).

## Come rifare le misure

- Banchi `bench.cpp`/`bench2.cpp` (fuori dal repository, nella cartella delle note delle sessioni, sottocartella
  `v19`), compilati a parte, senza la build completa:
  `g++ -O2 -std=gnu++17 -D_USE_MATH_DEFINES -Iwidgets -I/c/msys64/ucrt64/include -I/c/msys64/ucrt64/include/QtCore bench2.cpp widgets/NbmAircraft.cpp -lQt5Core`
- Test: `ctest -R test_nbm_aircraft_prefilter` nella build. Collegato solo a `NbmAircraft.cpp` e `Qt5::Test`:
  si compila in pochi secondi.
- RAM a riposo: Aiuto › Risorse (righe RISORSE ogni 5 minuti nel log verboso), con `NBM/AS/On` acceso e spento.
