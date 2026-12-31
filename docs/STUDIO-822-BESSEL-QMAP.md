# Voce 822 – La metrica di Bessel in QMAP: conviene?

Richiesta di IC8TEM del 29/12: «valuta per l'inserimento in qmap della metrica di bessel». Studio per la 1.18, fatto sul codice della 1.17.0 (aaca4d23e). Lo studio non ha cambiato programmi; **il seguito dello stesso giorno sì: il secondo giro con le larghezze strette è scritto in QMAP (parte 9).**

## In breve

- **Da sola non conviene.** In 60A e 60B aggiunge quasi niente. Nelle prove fatte come un EME vero a 1296 MHz e a 10 GHz aggiunge zero.
- **Guadagna solo in 60C, 60D, 60E (e 30C, 30D) con segnali quasi fermi**, allargati al massimo di circa 4 Hz e con poca deriva: fino a 58 righe in più ogni 200 segnali al limite.
- **Il motivo è un altro.** In quei sottomodi il decoder nel giro normale prova solo due larghezze, 131 e 227 Hz (da 76 Hz solo col clic), e mai quelle strette. La Bessel copre in parte questo buco.
- **Provare anche le larghezze strette rende di più**: arriva fino a 8-15 Hz di allargamento, costa quasi lo stesso tempo, e con quelle la Bessel aggiunge 0-2 righe ogni 200.
- Righe false: zero, con e senza. Righe perse: zero su 3583 senza limiti di tempo. Su un PC lento con la banda affollata non è escluso che se ne perda qualcuna.

**Fatto:** niente Bessel in QMAP; al suo posto un secondo giro con le larghezze strette, che aggiunge righe senza toglierne. Misure nella parte 9.

## 1. Basta accenderla?

Letto nel codice:

- QMAP usa lo stesso decoder Q65 di NBMODES (`map65_mmdec` → `q65_decoder%decode`), ma l'interruttore della voce 716 è impostato solo in `decode_pcm`, da cui QMAP non passa. **Oggi in QMAP la Bessel è spenta.**
- Si accende già con la variabile d'ambiente `NBM_Q65_BESSEL=1`. Provato sul banco: 8 → 14 righe, 9 lette dalla Bessel.
- Per averla nel menu servirebbero (stima) un interruttore in `map65_mmdec_mod`, spento di serie così MAP65 non cambia, una funzione per comandarlo e la voce nel menu Decode. Non serve toccare i tre file della voce 813.
- QMAP legge solo periodi di 60 e di 30 secondi. **I 120 secondi non ci sono**, quindi non si possono valutare.
- Nel giro normale usa la profondità 1 (3 solo col clic), senza lista di nominativi e senza media.

## 2. Quante decodifiche in più (misurato)

Banco: un minuto di I/Q a 96 kHz con 40 segnali a frequenze e tempi casuali, letto dalle routine vere di QMAP due volte sugli stessi campioni, senza e con Bessel. L'allargamento è il parametro del simulatore `q65sim`. L'intervallo è quello al 95% sulla percentuale di segnali aggiunti.

**Totale senza limiti di tempo: 11.045 segnali, 3583 letti oggi, 599 in più, 0 persi.** Il totale dipende dai casi scelti: non è il guadagno che si vedrebbe in aria.

### Dove guadagna: segnali stretti nei sottomodi larghi (200 segnali)

| Modo | Allargamento e deriva | SNR | Oggi | Con Bessel | In più (95%) |
|---|---|---|---|---|---|
| 60C | fermo | −24 | 83 | 117 | +34 (12–23%) |
| 60C | 1 Hz | −24 | 18 | 76 | +58 (23–36%) |
| 60C | 2 Hz | −24 | 35 | 75 | +40 (15–26%) |
| 60C | 4 Hz | −24 | 42 | 74 | +32 (12–22%) |
| 60C | 4 Hz, 2 Hz/min | −24 | 45 | 71 | +26 (9–18%) |
| 60C | 2 Hz, 6,6 Hz/min, Max Drift 5 | −24 | 7 | 23 | +16 (5–13%) |
| 60D | fermo | −24 | 45 | 93 | +48 (19–30%) |
| 60D | 4 Hz | −24 | 19 | 42 | +23 (8–17%) |
| 60E | fermo | −24 | 17 | 35 | +18 (6–14%) |
| 30C | fermo | −22 | 36 | 99 | +63 (26–38%) |
| 30C | 4 Hz | −22 | 18 | 48 | +30 (11–21%) |
| 30D | 10 Hz | −21 | 49 | 56 | +7 (2–7%) |

Con segnali più forti il vantaggio cala: 60C a 2 Hz e −22 dB passa da 163 a 176.

### Dove non guadagna (200 segnali)

| Modo | Simile a | Allargamento e deriva | SNR | Oggi | Con Bessel |
|---|---|---|---|---|---|
| 60A | fermo | – | −26 | 32 | 34 |
| 60A | 144 MHz | 1 Hz, 0,7 Hz/min | −25 | 74 | 74 |
| 60B | 144 MHz | 1 Hz, 0,7 Hz/min | −25 | 53 | 57 |
| 60B | 432 MHz | 4 Hz, 2,2 Hz/min | −24 | 102 | 102 |
| 60C | – | 8 Hz | −24 | 26 | 29 |
| 60C | 1296 MHz | 15 Hz, 6,6 Hz/min | −23 | 36 | 36 |
| 60D | 10 GHz | 50 Hz | −20 | 27 | 27 |
| 60D | 10 GHz | 50 Hz, 50 Hz/min | −20 | 2 | 2 |
| 60D | 10 GHz | 100 Hz | −18 | 25 | 25 |
| 60E | 10 GHz | 200 Hz | −16 | 4 | 4 |
| 30B | fermo | – | −22 | 112 | 112 |

In 60A, 60B e con i segnali larghi il limite è prima del decoder: QMAP non trova il segnale nello spettro. In 60A a −26 dB trova 43 candidati su 200 segnali, in 60E a 200 Hz 4 su 200. La Bessel non può rimediare.

**Stime, non misure:** l'abbinamento fra bande, allargamento e deriva è calcolato per la latitudine 41 con la Luna al transito. Senza correzione del Doppler dell'altra stazione la deriva raddoppia.

### Registrazioni vere

Sul PC **non ho trovato registrazioni .qm o I/Q di QMAP**. Ho usato due esempi audio di WSJT-X, copiati e rimessi nel flusso a 96 kHz, con 10 rumori diversi per ogni livello:

| Registrazione | Rumore aggiunto | Oggi | Con Bessel | Persi |
|---|---|---|---|---|
| 60A EME 6 m | nessuno (una prova sola) | 3 | 3 | 0 |
| 60A EME 6 m | −3 dB | 17 | 18 | 0 |
| 60A EME 6 m | +1 dB | 18 | 18 | 0 |
| 60D EME 10 GHz | nessuno (una prova sola) | 0 | 0 | 0 |
| 60D EME 10 GHz | 0 dB | 6 | 6 | 0 |
| 60D EME 10 GHz | +3 dB | 0 | 0 | 0 |

## 3. Righe false e righe perse (misurato)

- **False: zero, con e senza Bessel**, su 2997 tentativi: rumore con le soglie abbassate apposta (1711), I/Q rovesciato nel tempo in due modi (1281), 30 minuti di rumore normale (5). Quindi meno di circa 1 ogni 1000 tentativi, in entrambi i casi.
- **Perse, senza limiti di tempo: zero su 3583** (meno dello 0,084%).
- **PC lento simulato** (orologio tre volte più veloce, 40 segnali per minuto, 1000 segnali): 7 perse e 9 in più. Lo stesso confronto con la Bessel spenta tutte e due le volte, su 800 segnali, dà già 2 perse e 3 in più, perché QMAP smette di cercare quando il tempo finisce. Una piccola perdita dovuta alla Bessel è quindi possibile, non dimostrata né esclusa. **La regola «solo somme» lì non è garantita.**

## 4. Tempo e memoria

Misurato: secondi di CPU al minuto, tutte e quattro le passate di QMAP. i7-7700 **carico per altre sessioni**, spesso al 100%; le due versioni sono alternate sugli stessi dati, quindi vale il confronto più del numero assoluto.

| Caso | Oggi | Con Bessel |
|---|---|---|
| Banda vuota | 0,9 | 0,9 |
| 1 segnale 60B | 1,15 | 1,12 |
| 40 segnali 60B | 9,9 | 10,8 (+9%) |
| 40 segnali 60C, 15 Hz | 9,2 | 9,9 (+8%) |
| 40 segnali 60E, 100 Hz | 14,8 | 15,4 (+4%) |
| 50 candidati di solo rumore, 60A/B/C (una passata) | 13,4–13,7 | 14,8–15,2 (+10–11%) |

- **Memoria** (letto nel codice, non misurato): nessuna memoria nuova, solo 16 KB temporanei.
- **PC a 2 core con 4 GB (stima, tre volte più lento)**: con pochi segnali nessuna differenza; con 40 segnali circa 30 s di CPU al minuto diventano 32, e i limiti di tempo di QMAP tagliano già oggi una parte dei candidati.

## 5. Se la si volesse lo stesso

- **Spenta di serie**, con una voce nel menu Decode.
- **Il segno «(B)» non va scritto nella riga.** Effetto letto nel codice, non provato:
  - NBMODES e le etichette del waterfall di QMAP: nessun problema.
  - **LiveCQ si rompe**: `QMapLiveCQ::parse` riconosce i campi contando le parole. Una parola in più sposta nominativo e locatore, e lo spot si perde o esce sbagliato.
  - `all_qmap.txt` avrebbe una parola in più.
  - Il segno dovrebbe passare in un campo separato e vedersi solo sullo schermo.
- **MAP65**: usa lo stesso `map65_mmdec`, quindi servirebbe lo stesso interruttore. Ha un suo limite di 40 s e profondità da 1 a 3. **Non misurato**; mi aspetto lo stesso quadro (stima).

## 6. La strada che rende di più: le larghezze strette

In `lib/q65_decode.f90` la prima larghezza provata è `ibwa` = 1 in A, 3 in B, 8 in C, D ed E. Sul banco l'ho portata a 1 anche in C, D ed E. Stessi segnali di prima, 200 per riga:

| Modo | Allargamento e deriva | SNR | Oggi | Solo Bessel | Solo larghezze | Tutte e due |
|---|---|---|---|---|---|---|
| 60C | fermo | −24 | 83 | 117 | 126 | 126 |
| 60C | 2 Hz | −24 | 35 | 75 | 91 | 93 |
| 60C | 8 Hz | −24 | 26 | 29 | 61 | 61 |
| 60C | 15 Hz | −23 | 62 | 62 | 72 | 72 |
| 60C | 4 Hz, 6,6 Hz/min | −24 | 18 | 19 | 34 | 34 |
| 60C | 15 Hz, 6,6 Hz/min (1296 MHz) | −23 | 36 | 36 | 39 | 39 |
| 60D | fermo | −24 | 45 | 93 | 113 | 113 |
| 60D | 4 Hz | −24 | 19 | 42 | 71 | 72 |
| 60D | 10 Hz | −23 | 83 | 85 | 113 | 113 |
| 60D | 50 Hz | −20 | 27 | 27 | 27 | 27 |
| 60D | 100 Hz | −18 | 25 | 25 | 25 | 25 |
| 60E | fermo | −24 | 17 | 35 | 56 | 56 |
| 60E | 200 Hz | −16 | 4 | 4 | 4 | 4 |

Il tempo di CPU resta simile a oggi. Sulla registrazione vera a 10 GHz: 6 righe come oggi.

**Questa variante di prova non era pronta** (quella scritta davvero è nella parte 9), perché mancavano:

- il confronto riga per riga: qui ho solo i totali, qualche riga di oggi potrebbe mancare. Cambiare `ibwa` sposta anche quali larghezze si provano, quindi va scritta come aggiunta dopo le prove di oggi;
- righe false e PC lento;
- le prove in NBMODES, che usa la stessa tabella.

**Strada scartata: abbassare le soglie dei candidati** (1,4 → 1,25 e 5,0 → 4,0). Sui segnali finti sembrava ottima (60A a −26 dB: 32 → 106), ma sulle registrazioni vere perde righe: 17 → 8 in 60A e 6 → 1 in 60D. In più il tempo cresce da 3 a 5 volte.

## 7. Verifica critica

Fatta da me, senza un secondo revisore.

**Primo punto debole: quasi tutto è simulato.** Le registrazioni vere sono due periodi singoli, audio e non I/Q di QMAP, e nessuna è in 60C, l'unico modo dove il guadagno conta. Le soglie dei candidati hanno già mostrato che il simulatore può ingannare.

**Secondo punto debole: le condizioni le ho scelte io.** Il «+599» e le tabelle sono presi vicino al limite, dove le differenze si vedono di più. Non so quanti segnali veri in 60C siano larghi meno di 4 Hz.

**L'obiezione più forte al mio consiglio:** la Bessel è già scritta e provata in NBMODES, senza limiti di tempo non perde niente e non fa righe false. Si potrebbe mettere subito, spenta di serie, per chi fa 60C a 432 MHz o in tropo. Rispondo così: sarebbe una casella in più che quasi sempre non cambia niente, e le larghezze strette coprono gli stessi casi e altri. Se però quella voce non si facesse mai, l'obiezione tornerebbe valida.

**DOVE POTREI SBAGLIARE**

- L'allargamento vero a 432 e 1296 MHz può essere molto più piccolo di quello che ho usato, con antenne grandi o librazione bassa. In quel caso la Bessel in 60C servirebbe più di quanto dico.
- Le larghezze strette potevano perdere righe di oggi o dare righe false: controllato dopo, vedi la parte 9.
- Le perdite sul PC lento sono poche (7 contro 2): può essere caso o effetto vero. Il PC lento è simulato, non è una macchina da 4 GB.
- I tempi sono presi con il PC carico: differenze di pochi punti percentuali non sono sicure.

## 8. Come rifare le prove

Tutto in `tools/banco-v822/`:

- `banco-qmap.f90`: il banco. Argomenti e variabili sono spiegati in testa al file.
- `prove.txt`: i comandi usati. `risultati.txt`: i risultati.
- `variante-soglie.patch` e `variante-larghezze.patch`: modifiche **solo di prova**, da applicare a una copia dei sorgenti, mai al programma.
- `BANCO_STRETTE=1` confronta il secondo giro spento e acceso (liste 12-17); `BANCO_STRETTE=0` è il controllo, spento tutte e due le volte.
- `fa3.sh`, `fa3s.sh`: compilazione del banco per il seguito; con `BANCO_LARGHE` usano copie di prova di `q65_decode.f90` che sono solo in `NBMODES-build\bench-v822`.
- `fa.sh`, `giro.sh`, `giro2.sh`, `conti.js`: compilazione, esecuzione e conti. Usano i percorsi di questo PC e le librerie copiate in `NBMODES-build\bench-v822`.

## 9. Seguito del 29/12: il secondo giro scritto in QMAP

### Come funziona

- QMAP fa prima **tutto** il lavoro di oggi. Solo dopo riprova i segnali trovati ma non letti, con tre larghezze strette: 15, 26 e 45 Hz.
- Vale solo in 60C, 60D, 60E e 30C, 30D. In A e B le larghezze strette ci sono già.
- Ogni segnale si riprova una volta al minuto, alla sua ultima chiamata.
- Per iniziare un nuovo tentativo il limite è più severo di quello di oggi: 10 secondi invece di 16 a fine minuto, 6 invece di 10 a metà. Se le righe sono finite non parte.
- Col clic parte solo se il giro normale non ha letto niente.
- Nessuna casella e nessuna scritta nuova. Le righe hanno lo stesso formato, quindi NBMODES e LiveCQ non cambiano. MAP65 e NBMODES non lo usano.

Codice: `qmapa.f90` (il giro), `q65_decode.f90` (le larghezze), poche righe in `q65b.f90`, `qmap_params.f90`, `map65_mmdec.f90` e `q65.f90`.

### Righe in più e tempo (misurato, senza limiti di tempo)

Tutte le passate di QMAP, 200 segnali per riga (120 in 60B), segnali nuovi rispetto alle tabelle di prima. CPU in secondi al minuto, con 40 segnali al minuto.

| Modo | Allargamento e deriva | SNR | Prima | Dopo | Perse | CPU prima | CPU dopo |
|---|---|---|---|---|---|---|---|
| 60C | 1 Hz | −24 | 30 | 85 | 0 | 13,0 | 15,3 (+18%) |
| 60C | 4 Hz, 2 Hz/min | −24 | 42 | 97 | 0 | 14,2 | 15,8 (+12%) |
| 60C | 15 Hz, 6,6 Hz/min (1296 MHz) | −23 | 60 | 63 | 0 | 7,1 | 7,2 |
| 60C | 15 Hz | −22 | 170 | 171 | 0 | 11,2 | 11,4 |
| 60D | 10 Hz | −23 | 92 | 127 | 0 | 16,9 | 19,0 (+12%) |
| 60D | 50 Hz (10 GHz) | −20 | 110 | 110 | 0 | 9,9 | 10,0 |
| 60E | 100 Hz | −17 | 149 | 149 | 0 | 15,5 | 15,9 |
| 30C | fermo | −22 | 44 | 107 | 0 | 6,5 | 8,2 (+27%) |
| 60B | 4 Hz, 2,2 Hz/min | −24 | 67 | 67 | 0 | 9,8 | 9,8 |

Con un solo segnale 60C: 1,37 → 1,41 s. Banda vuota: 0,97 → 0,98 s. Col clic (60C, 2 Hz, 15 prove): 6 → 7 lette, 0 perse.

**Totale: 1725 segnali, 768 letti prima, 980 dopo, 0 persi.** Il totale dipende dai casi scelti: in EME a 1296 MHz e a 10 GHz il guadagno è quasi zero.

### Righe false (misurato)

**Zero in più** su 2385 candidati riprovati: 1919 di solo rumore con le soglie abbassate apposta (60C, 60D, 60E) e 466 di segnali rovesciati nel tempo. Quindi meno di circa 1 ogni 800. La registrazione vera a 10 GHz dà le stesse 6 righe VK7MO prima e dopo.

### Costo peggiore e PC a 2 core

- **Caso peggiore**, 50 candidati al minuto che non si leggono mai, senza limiti di tempo, una passata: 60C 13,4 → 18,7 s (+40%), 60D 19,8 → 33,5 (+69%), 60E 24,2 → 40,9 (+69%). È un caso costruito: con le soglie vere, in 10 minuti di banda vuota i candidati sono 4.
- **I limiti di tempo lo fermano**: passati 10 secondi a fine minuto non parte nessun nuovo tentativo, quindi il minuto non si allunga oltre il limite di oggi.
- **PC lento simulato** (tre volte più lento, 40 segnali al minuto, 600 segnali): 1 riga in più e 2 perse. Il controllo, spento tutte e due le volte, ne dà 2 in più e 3 perse: è la solita oscillazione dei limiti di tempo. La CPU resta uguale (8,3 e 8,3 s in 60C).
- Quindi su un PC lento con la banda piena il secondo giro **quasi non parte**: non pesa, ma non aiuta. Aiuta quando i segnali sono pochi, e questo su un PC lento non l'ho misurato.

### Prova automatica

`test_qmap_narrow_pass`: 20 segnali 60D, uno forte e gli altri deboli. Con le librerie di prima fallisce (4 → 4), con quelle nuove passa (4 → 11). Controlla che ogni riga di prima resti, nello stesso ordine, senza righe false o doppie. Passano anche le altre 21 prove di QMAP, MAP65 e Q65. Il ctest completo non è stato fatto.

### DOVE POTREI SBAGLIARE

- Il guadagno è tutto su segnali finti. Non ho registrazioni vere di QMAP, e non so quanti segnali veri in 60C-60E siano così stretti.
- Il «nessuna riga persa» vale per costruzione dentro il minuto. Se un PC è molto lento, il lavoro in più a fine minuto potrebbe ritardare l'inizio del minuto dopo: non provato su un PC vero a 2 core.
- I tempi sono presi col PC carico per altre sessioni: contano le differenze, non i numeri assoluti.
