# Voce 809: ottimizzazioni della 1.17.0 viste dal Mac

IC8TEM, 28/12: «controlla sempre il listato del MAC: hai fatto un buon lavoro nella 1.16 ma non voglio cedimenti e la 1.17 deve andare almeno bene come la 1.16, se non meglio - studia ottimizzazioni senza perdite di funzionalità».

Letto il codice, niente provato su un Mac: qui non c'è. Le prove girano da sole su GitHub alla prossima build dei pacchetti.

## I sei punti della 809 sul Mac

| Punto | Sul Mac |
|---|---|
| 1 e 2, LDPC di MSHV e classica | Solo somme, confronti e bit. Nessun prodotto seguito da una somma che clang o gfortran su ARM possano unire (FMA) in modo diverso da prima. Da confermare con `test_nbm_mshv_ldpc` e `test_osd174_91_fast` |
| 3, memoria del processo tardivo | Codice comune, vale anche sul Mac |
| 4, primo avvio di MSHV | Il lavoro passa al thread di decodifica, che sul Mac ha già la pila da 16 MB (voci 545 e 713) |
| 5, cascata | Sul Mac la cascata in «Auto» è sempre disegnata dal processore. Vale anche sui Retina: immagini identiche a prima a ingrandimento 2, provato su Windows |
| 6, copie per i thread | 7,6 MB in meno per ogni decoder MSHV creato, contati dalle dimensioni |

`nbmodes-macos.yml` ha un passo nuovo, «Prove delle ottimizzazioni sul Mac (voce 809)», per Intel e Apple Silicon. Si ferma con errore se una delle sei prove manca o fallisce; il pacchetto resta.

## Dalla 1.16.0 a oggi

Cambiano 51 file di codice e prove (elenco da `9a5c46f8a`, senza i punti 4, 5 e 6). Guardati quelli che potrebbero pesare a riposo: i QSO via UDP (789) hanno i timer fermi se la funzione è spenta, la rotella (802) lavora solo mentre si gira. Nessun rallentamento trovato leggendo. Un confronto vero fra 1.16.0 e 1.17.0 sul Mac non è stato fatto.

## Da provare, solo Mac

1. **FFT in doppia precisione con NEON (Apple Silicon).** È la candidata più promettente. La fase tardiva di MSHV passa per la libreria FFTW in doppia, che per arm64 si compila senza istruzioni vettoriali. Il workflow diceva che NEON vale solo in singola: non è vero, il `configure.ac` di FFTW lo accetta in doppia quando il processore è `aarch64`.
   - Modifica: `simd="--enable-neon"` per arm64 nel passo «Compila FFTW». Va cambiata anche la chiave della cache (`nbm-fftw-sd-macos-…`), se no si riusa la libreria vecchia.
   - Rischio: gli ultimi bit dei conti cambiano, quindi le righe vanno contate prima e dopo sullo stesso Mac. Le registrazioni non vanno online. Se manca una riga si scarta.
   - **Prova pronta, lanciata il 28/12 e mai partita** (run 52397213769: GitHub non ha trovato un Mac Apple Silicon libero e dopo 15 minuti ha annullato; nessun risultato, NEON fuori dalla 1.17.0) (IC8TEM: «Prepara la prova»): `.github/workflows/prova-mac-neon.yml`, parte col push sul ramo `prova-mac-neon`. Lo stesso decoder collegato alle due librerie, 60 periodi FT8 e 60 FT4 finti e affollati coi messaggi noti (`tools/mshv_ms/prova_fftw`), più i due campioni di `samples/`, cinque giri a turno. Rosso se manca anche un solo messaggio. Il pacchetto non cambia.
   - Su Windows, con la stessa libreria dalle due parti, i messaggi sono identici ma il tempo oscilla di circa il 10% con pochi file e il PC occupato: sotto quella soglia un guadagno non si dichiara.
   - Non verificato: che il `configure` della 3.3.11 riconosca il Mac come `aarch64`. Se no si ferma con un errore chiaro.
2. **Fortran per Apple Silicon** (`-mcpu=apple-m1`). clang per arm64 parte già da M1, gfortran no. Guadagno incerto; da provare con la stessa regola delle righe.
3. **Codice mai usato tolto dal programma** (`-Wl,-dead_strip`). Su Windows e Linux si fa già (`--gc-sections`), sul Mac no. File più piccolo; RAM e velocità quasi uguali. Priorità bassa.

## Provato e scartato

- `-fcx-limited-range` (numeri complessi senza controllo dei casi limite): su Windows stesse 737 righe sui 40 file FT8, ma nessun tempo guadagnato. Il PC era occupato al 74%, quindi la misura è solo indicativa.
- Cascata sulla scheda video in «Auto»: resta spenta sul Mac (voce 543, chiusure con i driver Intel).
