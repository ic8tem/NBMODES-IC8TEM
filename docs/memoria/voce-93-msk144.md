# Voce 93 — MSK144 in tempo reale

Stato: in corso. Commit `cef776440` sul ramo `v93-msk144-rt`, senza push.
Worktree `src-v93ms`, compilazione in `wsjtx-build-v93ms`, già fatta con le prove accese.

## Regola su F Tol
- F Tol parte sempre dal massimo del modo. In MSK144 il massimo è 500 Hz.
- Vale per le prove, per i valori di serie e per le correzioni.
- Se una decodifica non riesce e F Tol è stretto, si segnala per prima cosa.
- Nel programma il valore di serie è 500 (`widgets/mainwindow_modes.cpp`, `widgets/mainwindow_settings.cpp`).
  All'avvio e al cambio di modo però si riprende `Ftol_MSK144` salvato dall'operatore.
  Decisione di IC8TEM (9/12): F Tol MSK144 riparte da 500 a ogni avvio e a ogni cambio di modo, ignorando il valore salvato.
  Fatto nel commit `a920aff94` sul ramo `v93-msk144-rt`.
  La regola sta in `nbm::startFtol` (`widgets/NbmFtolStart.hpp`), usata da `readSettings` e da `setupMSK144`.
  La prova è `test_nbm_ftol_start`: fallisce col codice vecchio e passa col nuovo.
  Avvio di prova con `Ftol_MSK144=50` salvato: la build nuova lo porta a 500, la 1.7.0 lo lascia a 50.
  L'operatore può ancora stringere F Tol durante la sessione.
- Trappola: una QtTest nuova richiede di rifare `cmake` sulla cartella di compilazione, altrimenti make non trova il bersaglio.
- Trappola: le impostazioni dell'avvio di prova stanno in `AppData/Local/qttest/NBMODES-IC8TEM - <rig> - test/`.
- Trappola: mai chiudere i nbmodes.exe per nome, perché girano anche quello vero e quelli di altre sessioni. Si usa `timeout` sul proprio avvio.

## Cosa si è scoperto
- La decodifica in tempo reale non è rotta.
- Nel log del tester F Tol MSK144 era 50 Hz, salvato nelle sue impostazioni.
- Sia `mskrtd` (tempo reale, dentro `hspec`) sia il clic sul display (`nbm_msk144_pick`) cercano solo in Rx ± F Tol.
- Il display MS segna «met.» i ping su tutta la banda 200-2800 Hz.
  Quindi si vedono ping che i decoder non possono leggere.
- ZAP portanti, NB2 «risparmia i ping» e Vol RX −20 dB non tolgono decodifiche.
- Tra 1.6.0 (`cdd80da`) e lavoro-locale il percorso MSK144 non cambia: `hspec`, `mskrtd`, pulizia, clic e `fastSink` sono identici.
- Le voci 73-74 sono già nella 1.6.0. Il clic gira in un thread e dura circa 0,1 s.

## Trappole del log
- In MSK144 le righe del tempo reale passano da `nbmFastDecodeLine` (`widgets/mainwindow.cpp`).
  Quella funzione non scrive «RX MSK144:» nel registro.
  La mancanza di quella riga non prova niente.
- «RX <modo>:» la scrive solo `nbmDecodeStatsLine`, chiamata da `readFromStdout` (FT8 e altri modi).
- «Display MS: clic sinistro ...» a :00 e :30 sono le decodifiche automatiche di fine periodo, non clic veri.
- Il riepilogo delle impostazioni all'avvio del log verbose mostra `Ftol_MSK144`, `NBM/MsZap`, `NBM/MsNb`, `NBM/RxGainDb`.

## Come si prova MSK144 in tempo reale
- Il modello è `tests/unit/streaming/msk144_gui_model.f90`. Chiama `hspec` come `fastSink`, a blocchi da 3584 campioni.
- Voce 93 gli ha aggiunto due parole chiave:
  - `clean <zap> <nb>`: pulizia MS come `fastSink`;
  - `gain <fattore>`: volume RX, per esempio 0.1 = −20 dB.
- Si compila con `NBM_TARGETS="msk144_gui_model test_streaming_msk144 wsjt-codec msk144sim" bash build-v93ms.sh`.
- Script del modello, una riga per voce:
  `audio <file raw>`, `datadir <dir>`, `mycall`, `ntr 30`, `depth 3`, `rxfreq 1500`, `ntol <n>`, `clean`, `gain`, `period 120000 0 <campioni>`.
- L'audio deve essere grezzo: si toglie l'intestazione WAV con `tail -c +45 file.wav > a.raw`.
- Uscita: una riga `decode ...` per ogni decodifica. Si contano.

## WAV e strumenti
- `msk144sim "K1ABC W9XYZ EN37" 30 <freq> <durata ping> <snr> 1` crea `000000_000001.wav` nella cartella corrente.
  Mette molti ping in un periodo da 30 s.
- `nbm_msk144_bench file.wav zap nb [t0 t1]` prova il percorso del clic. F Tol è fisso a 200 nel banco.
- Già pronti in `wsjtx-tests-fix`: `msk144sim.exe`, `nbm_msk144_bench.exe`.
- WAV veri del progetto: `samples/MSK144/181211_120500.wav` e `181211_120800.wav`.
- Il PATH deve avere `/c/msys64/ucrt64/bin` davanti, più `fftw-prefix/bin` e `hamlib-prefix/bin`.
  Senza, gli eseguibili prendono la libgfortran sbagliata ed escono senza scrivere niente.
- `msk144sim` scrive anche caratteri NUL: usare `tr -d '\000'` e `grep -a`.

## Misure (Rx 1500 Hz, decodifiche nel periodo)
| Stazione | F Tol 50 | F Tol 50 + ZAP + NB | F Tol 500 | 500 + ZAP | 500 + NB | 500 + ZAP + NB, −20 dB |
|---|---|---|---|---|---|---|
| 1500 Hz, 10 dB | 50 | 50 | 50 | 50 | 50 | 57 |
| 1540 Hz, 10 dB | 52 | 52 | 52 | 52 | 52 | 50 |
| 1560 Hz, 10 dB | 24 | 24 | 50 | 50 | 50 | 57 |
| 1600 Hz, 10 dB | 0 | 0 | 44 | 44 | 44 | 49 |
- Le righe a 1600 Hz (3 e 20 dB) e a 1700 Hz non sono finite: la prova è stata fermata per lo spegnimento del PC.
- Il percorso del clic decodifica tutti i ping simulati da 0 a 30 dB, con e senza ZAP/NB2.

## Secondo materiale del tester (log 9/12 e 803 WAV dal 7/12 al 9/12)
- Copie e WAV estratti solo nello scratchpad della sessione, mai nel repository.
- Dopo F Tol 500 (14.47.46 del 9/12): 51 decodifiche dal display e un QSO MSK144 registrato.
- Con F Tol 500 escono stazioni a 1273-1303 Hz e a 1600 Hz. Con F Tol 50 (Rx 1500) erano tutte fuori.
- `nbm_msk144_bench` ora legge F Tol e Rx dall'ambiente: `NBM_BENCH_NTOL=500 NBM_BENCH_RX=1500`.
  Sullo stesso ping a 1303 Hz decodifica con F Tol 500 e non con F Tol 50.
- `mskrtd` (tempo reale) perde alcuni ping deboli che la decodifica automatica del ping legge.
  È il comportamento di WSJT-X: la decodifica sul tratto del ping è più sensibile.
- Trappola: in tratti senza TX il WAV prende il nome del periodo DOPO.
  Esempio: l'audio del periodo 161630 del log è nel file 161700. Il log ha ragione, perché la decodifica automatica gira a fine periodo.
  È un guasto a parte, da aprire come voce nuova.
- Il banco con la pulizia sull'intero periodo (0-30 s) è lento: circa 20 s a file.
- La decodifica in tempo reale di tutti i WAV è lenta: circa 3 ore per 803 WAV × 2 valori di F Tol.

## Passo successivo
- Finire le misure a 1600 e 1700 Hz.
- Poi IC8TEM sceglie tra tre strade:
  - forzare F Tol 500 a ogni avvio;
  - aggiungere un avviso quando un ping marcato cade fuori Rx ± F Tol;
  - chiudere come «nessun guasto».

## Conteggi sui WAV del secondo tester (10/12)
Decodifica in tempo reale (mskrtd, come fastSink, Rx 1500) sui primi 431 WAV su 803; il resto non è stato fatto perché va a circa 25 s a WAV.
- F Tol 50: 33 righe decodificate in 15 WAV. F Tol 500: 33 righe in 16 WAV.
- Un WAV (ore 20.11) si decodifica solo a 500: la stazione era lontana da Rx.
- Un WAV (ore 19.27) dà una riga in meno a 500. È la scelta interna di mskrtd fra righe uguali dello stesso periodo, non una perdita.
- Ping visibili e non decodificati nemmeno a 500: ci sono, ma solo ping deboli (es. 15.25), che mskrtd perde come in WSJT-X. Il clic / pick li legge.
- Conclusione: niente difetto del decodificatore. La causa era F Tol 50 salvato; dal commit a920aff94 MSK144 parte sempre da 500.
- Il ramo v93-msk144-rt è unito in lavoro-locale come «1.7.1: unione di v93-msk144-rt».
