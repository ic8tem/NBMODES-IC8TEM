# NBMODES-IC8TEM — benchmark WAV di fine progetto (voce 48)

Domanda dell'operatore: «verificare che le decodifiche riportate siano corrette e quante ne prendono in più altri
decoder». Il banco usa **solo WAV simulati**, generati dai simulatori di WSJT-X e dal generatore TX di MSHV a livelli
scelti: nessuna registrazione dell'operatore, nessun file personale. I WAV restano fuori dal repository e si rigenerano
con lo script (stesso seme = stessi WAV).

## Cosa misura

Per ogni modo e livello si generano N WAV con un messaggio noto e si contano:

- **Vere (file presi)**: WAV in cui il decodificatore restituisce il messaggio mandato (FT8, FT4, MSK144: testo identico;
  FSK441, che non ha controllo d'errore: riga che contiene un nominativo del messaggio mandato).
- **False**: righe distinte diverse dal messaggio mandato (sui WAV di solo rumore: tutte le righe).
- **ms per file**: tempo medio di una chiamata del decodificatore su un WAV (processo intero, avvio compreso).

| Modo | Simulatore | Livelli | Decodificatori |
|---|---|---|---|
| FT8 | `ft8sim` (15 s, 1500 Hz, DT 0) | -12, -16, -19, -21, -23 dB in 2500 Hz; solo rumore | `nbmodes-decoder -8 -p 15 -d 3` |
| FT4 | `ft4sim` (7,5 s) | -10, -13, -15, -17, -19 dB; solo rumore | `nbmodes-decoder -5 -p 7.5 -d 3` |
| MSK144 | `msk144sim` (15 s, un ping da 0,12 s) | -6, -4, -2, 0, +2 dB; solo rumore | `nbmodes-decoder -k` (mskrtd di WSJT-X), `nbm_msk144_bench` con ZAP+NB2 (pulizia NBMODES del clic sul ping), `nbm_ms_ndecode 0` (DecoderMs di MSHV) |
| FSK441 | `nbm_ms_gen 2` (generatore TX di MSHV, 1-3 meteore, rumore σ 300) | ampiezza 300, 600, 1000, 3000; solo rumore | `nbm_ms_ndecode 2` (DecoderMs di MSHV, quello di NBMODES) |

Su MSK144 gli stessi WAV passano da tre decodificatori: è la risposta a «quante ne prendono in più altri decoder».

## Risultati del 9/12/2026

| Modo | Livello | Decodificatore | Vere (file presi) | False | ms per file |
|---|---|---|---|---|---|
| FT8 | -12 dB | nbmodes-decoder -8 -d 3 | 20/20 | 0 | 1370 |
| FT8 | -16 dB | nbmodes-decoder -8 -d 3 | 20/20 | 0 | 1433 |
| FT8 | -19 dB | nbmodes-decoder -8 -d 3 | 20/20 | 0 | 1411 |
| FT8 | -21 dB | nbmodes-decoder -8 -d 3 | 12/20 | 0 | 1255 |
| FT8 | -23 dB | nbmodes-decoder -8 -d 3 | 0/20 | 0 | 1040 |
| FT8 | solo rumore | nbmodes-decoder -8 -d 3 | — | 0 | 1072 |
| FT4 | -10 dB | nbmodes-decoder -5 -d 3 | 20/20 | 0 | 329 |
| FT4 | -13 dB | nbmodes-decoder -5 -d 3 | 20/20 | 0 | 279 |
| FT4 | -15 dB | nbmodes-decoder -5 -d 3 | 20/20 | 0 | 283 |
| FT4 | -17 dB | nbmodes-decoder -5 -d 3 | 14/20 | 0 | 335 |
| FT4 | -19 dB | nbmodes-decoder -5 -d 3 | 6/20 | 0 | 269 |
| FT4 | solo rumore | nbmodes-decoder -5 -d 3 | — | 0 | 173 |
| MSK144 | -6 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 8/20 | 0 | 926 |
| MSK144 | -6 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 7/20 | 0 | 5074 |
| MSK144 | -6 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 0/20 | 0 | 2647 |
| MSK144 | -4 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 20/20 | 0 | 1263 |
| MSK144 | -4 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 20/20 | 0 | 5404 |
| MSK144 | -4 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 1/20 | 0 | 3199 |
| MSK144 | -2 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 20/20 | 0 | 927 |
| MSK144 | -2 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 20/20 | 0 | 4090 |
| MSK144 | -2 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 19/20 | 0 | 3382 |
| MSK144 | 0 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 20/20 | 0 | 674 |
| MSK144 | 0 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 20/20 | 0 | 2648 |
| MSK144 | 0 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 20/20 | 0 | 2738 |
| MSK144 | 2 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 20/20 | 0 | 534 |
| MSK144 | 2 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 20/20 | 0 | 2042 |
| MSK144 | 2 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 20/20 | 0 | 2363 |
| MSK144 | solo rumore | nbmodes-decoder -k (mskrtd WSJT-X) | — | 0 | 695 |
| MSK144 | solo rumore | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | — | 0 | 4299 |
| MSK144 | solo rumore | nbm_ms_ndecode 0 (DecoderMs MSHV) | — | 0 | 2752 |
| FSK441 | ampiezza 300 (rumore 300) | nbm_ms_ndecode 2 (DecoderMs MSHV) | 0/20 | 0 | 1454 |
| FSK441 | ampiezza 600 (rumore 300) | nbm_ms_ndecode 2 (DecoderMs MSHV) | 17/20 | 0 | 1627 |
| FSK441 | ampiezza 1000 (rumore 300) | nbm_ms_ndecode 2 (DecoderMs MSHV) | 19/20 | 1 | 1750 |
| FSK441 | ampiezza 3000 (rumore 300) | nbm_ms_ndecode 2 (DecoderMs MSHV) | 20/20 | 1 | 1914 |
| FSK441 | solo rumore | nbm_ms_ndecode 2 (DecoderMs MSHV) | — | 0 | 1460 |

N = 20 WAV per livello, seme 48, durata totale 1313 s.

Messaggi di prova solo con nominativi e locatori inventati (K1ABC, W9XYZ, K2DEF, KA1ABC, WA9XYZ, EN37, FN42).

Osservazioni:

- **Nessuna decodifica falsa in FT8, FT4 e MSK144** e nessuna sul solo rumore, in 460 WAV (80 di solo rumore; 700
  decodifiche contando i tre decodificatori MSK144). In FSK441, che non ha controllo d'errore, 2 righe su 100 WAV con
  segnale: un frammento senza senso («X!GLVRV 8H E55») e un nominativo corrotto di un carattere ai bordi del ping
  («BC WA9XYQ 37»). Anche le righe «vere» FSK441 possono avere caratteri sbagliati ai bordi del ping.
- **FT8**: decodifica piena fino a -19 dB, 12/20 a -21, nulla a -23 (soglia attesa di WSJT-X con `-d 3`).
- **FT4**: piena fino a -15 dB, 14/20 a -17, 6/20 a -19 (con 20 WAV per livello la soglia oscilla di qualche file:
  un primo giro con altri messaggi aveva dato 17/20 e 2/20).
- **MSK144, chi ne prende di più**: sugli stessi WAV il decodificatore WSJT-X (`mskrtd`) e la pulizia NBMODES prendono
  tutto da -4 dB in su e 8 e 7 su 20 a -6 dB; DecoderMs di MSHV si ferma circa 2 dB prima (1/20 a -4 dB, 19/20 a -2,
  0/20 a -6). Su segnale pulito ZAP+NB2 non toglie nulla (una decodifica in meno a -6 dB, al limite) e non aggiunge false.
  La doppia passata WSJT-X + MSHV di NBMODES quindi non perde nulla rispetto a WSJT-X da solo su questi WAV.
- **FSK441**: con rumore σ 300, nulla ad ampiezza 300, 17/20 a 600, 19/20 a 1000, 20/20 a 3000.
- Tempi (PC carico da altre compilazioni, processo intero): FT8 1,0-1,4 s per WAV, FT4 0,2-0,3 s, MSK144 `mskrtd`
  0,5-1,3 s, pulizia NBMODES 2,0-5,4 s (passa ZAP+NB2 su tutto il periodo), MSHV 2,4-3,4 s, FSK441 1,5-1,9 s.
- Limiti: un solo segnale per WAV, DT 0 e nessuno spostamento Doppler; MSK144 con un solo ping da 0,12 s. Il banco
  non sostituisce la prova sui WAV veri dell'operatore (che restano fuori dal repository).

## Risultati sui WAV veri dell'operatore (9/12/2026, mattina)

Su richiesta dell'operatore lo stesso confronto è stato rifatto sui suoi WAV veri: `save` di NBMODES (7.564 WAV), i suoi
11 zip (832 WAV FT8 diversi del 27/11 e dell'1/12, estratti in una cartella di lavoro) e i 21 WAV di JTDX. I WAV, gli
ALL.TXT e il dettaglio riga per riga (con i nominativi) restano **fuori dal repository**; qui solo i numeri.

Sui WAV veri non si sa che cosa è stato trasmesso: per ogni WAV la decodifica di oggi si confronta con quanto il
programma aveva registrato **in aria** nell'ALL.TXT per lo stesso periodo. «Forma non standard» = messaggio in cui una
parola non è nominativo, locatore, rapporto o parola chiave: il candidato più probabile a decodifica falsa.

| WAV | Modo | Decodificatore | Decodifiche | Anche in aria | Solo banco | Solo in aria | Non standard (solo banco) | ms per WAV |
|---|---|---|---|---|---|---|---|---|
| save NBMODES, 300 su 7.366 a passo regolare | FT8 | nbmodes-decoder -8 -d 3 | 7.113 | 6.902 | 211 | 1.118 | 5 (2) | 3.380 |
| save NBMODES, 148 su 148 | FT4 | nbmodes-decoder -5 -d 3 | 895 | 883 | 12 | 15 | 0 | 545 |
| save NBMODES, 50 ritagli di ping | MSK144 | nbmodes-decoder -k (mskrtd WSJT-X) | 48 | 46 | 2 | 0 | 0 | 520 |
| idem | MSK144 | nbm_msk144_bench ZAP+NB2 | 44 | 42 | 2 | 4 | 0 | 602 |
| idem | MSK144 | nbm_ms_ndecode 0 (DecoderMs MSHV) | 37 | 35 | 2 | 11 | 0 | 2.339 |
| 11 zip NBMODES, 832 su 832 | FT8 | nbmodes-decoder -8 -d 3 | 43.906 | 42.299 | 1.607 | 8.856 | 29 (16) | 4.210 |
| JTDX, 21 su 21 (agosto 2024) | FT8 | nbmodes-decoder -8 -d 3 | 213 | 203 | 10 | 33 | 1 (0) | 1.995 |

(Esclusi dalla colonna «non standard» i messaggi Fox «RR73; …», che sono veri: 10 nel save, 42 negli zip.)

Osservazioni:

- **Le decodifiche riportate in aria sono corrette**: il 96-99% di quello che il banco decodifica oggi coincide con
  l'ALL.TXT. Le righe con aspetto falso sono rarissime: 2 su 7.113 nel save e 16 su 43.906 negli zip trovate solo dal
  banco (nominativi impossibili, contest con hash), circa 1 su 3.000; quelle presenti anche in aria sono testi liberi o
  un nominativo non standard ripetuto in molti periodi (stazione vera).
- **In aria NBMODES prende di più del decodificatore da riga di comando**: FT8 1.118 righe in più su 300 WAV del save
  (circa 3,7 per periodo) e 8.856 negli zip. In aria lavorano anche il multithread, l'AP con i propri nominativi, la
  tabella degli hash e le passate in più; `nbmodes-decoder -d 3` da solo è più povero. Le righe «solo banco» FT8 sono
  quasi tutte messaggi normali che in aria non erano usciti (o erano usciti in un periodo vicino).
- **FT4**: quasi identico all'aria (883 su 898).
- **MSK144** sui 50 ritagli: WSJT-X (mskrtd) 46 su 46 righe dell'aria e 2 in più; pulizia NBMODES 42 (4 perse); MSHV
  35 (11 perse). Stesso ordine del banco simulato: MSHV è il più debole, la doppia passata non perde nulla.
- **JTDX** (2.2.160-rc7) sugli stessi 21 WAV ha preso 33 righe in più del decodificatore di NBMODES da riga di
  comando; il banco ne ha 10 che JTDX non aveva. Nessuna falsa nuova.
- Le 832 decodifiche degli zip sono durate un'ora (PC carico): i tempi valgono solo per confronto.

## Come rifare il banco

Serve node (niente Python). Programmi già compilati, niente da ricompilare:

- `NBMODES-build/wsjtx-tests-fix`: `ft8sim`, `ft4sim`, `msk144sim`, `nbmodes-decoder`, `nbm_msk144_bench`
  (albero con `WSJT_ENABLE_TESTS=ON`);
- `nbm_ms_gen` e `nbm_ms_ndecode`: bersagli fuori da «all» in `CMake/Mshv.cmake`
  (`cmake --build <build> --target nbm_ms_gen nbm_ms_ndecode`). Questa notte quelli di `NBMODES-build/bench-v24/bin`;
  la cartella è stata poi cancellata e `nbm_ms_ndecode` è stato ricompilato da solo, con la libreria MSHV già pronta di
  un albero di build (vedi sotto).

Da Git Bash, nella copia del sorgente:

```sh
B=<cartella NBMODES-build>
export PATH=$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH   # FFTW e runtime MinGW (libgfortran giusta)
nice node tools/mshv_ms/banco_fine_progetto.js --n 20 --work "$TEMP/nbm-banco-v48" \
     --bin $B/wsjtx-tests-fix --msbin <cartella con nbm_ms_gen e nbm_ms_ndecode>
```

Opzioni: `--modi ft8,ft4,msk144,fsk441` (sottoinsieme), `--n` WAV per livello, `--seme` per FSK441. La tabella esce su
stdout e in `<work>/risultati.md` (anche `risultati.json`); le righe grezze dei decodificatori in
`<work>/<modo>/*.txt`, i WAV in `<work>/<modo>/<livello>/`. Attenzione: senza `C:/msys64/ucrt64/bin` davanti nel PATH
`nbmodes-decoder` prende una `libgfortran-5.dll` di un'altra installazione ed esce subito (codice 127) senza stampare
nulla.

Il PC era molto carico da altre compilazioni: i tempi valgono per confronto fra decodificatori nella stessa prova, non
come tempo assoluto di decodifica.

### WAV veri

`tools/mshv_ms/banco_wav_veri.js` legge soltanto i WAV e gli ALL.TXT e scrive solo nella cartella `--work`:

```sh
A="$LOCALAPPDATA/NBMODES-IC8TEM"
nice node tools/mshv_ms/banco_wav_veri.js --dir "$A/save" --all "$A/ALL.TXT,$A/2026-12-ALL.TXT" --max 300      --msbin <cartella con nbm_ms_ndecode> --work "$TEMP/nbm-banco-v48-veri"
# WAV senza blocco INFO (JTDX, ritagli): --modo FT8; ALL.TXT di JTDX: --all ".../JTDX - SDR/202408_ALL.TXT"
```

- Il modo di ogni WAV viene dal blocco INFO scritto da NBMODES («Mode=FT8; Freq=…»); `--max` limita i WAV per modo,
  presi a passo regolare. Gli zip si estraggono prima in una cartella di lavoro (`unzip -n -j`), mai dentro `save`.
- `--all` accetta più file separati da virgola, nel formato WSJT-X/NBMODES o JTDX. Il nome dei WAV FT4 arrotonda in
  su l'inizio del periodo (081523 per 08:15:22,5) mentre l'ALL.TXT tronca: lo script ne tiene conto. I nominativi in hash
  (`<...>` contro `<K1ABC/MM>`) contano come uguali.
- Uscita: `<work>/risultati-veri.md` (riscritto dopo ogni decodificatore) e `<work>/dettaglio-veri.tsv` (riga per riga:
  SOLO BANCO, SOLO IN ARIA, SOSPETTA). Contengono nominativi di altri: **non vanno nel repository**.
- `nbm_ms_ndecode` senza albero di build intero (un file, pochi secondi):

```sh
c++ -DQT_CORE_LIB -DQT_NO_DEBUG -DWIN32 -O2 -std=gnu++17 -fopenmp -pthread -I<sorgente>/mshv -I$B/fftw-prefix/include     -isystem /c/msys64/ucrt64/include/QtCore -isystem /c/msys64/ucrt64/include/QtWidgets     -isystem /c/msys64/ucrt64/include/QtGui -isystem /c/msys64/ucrt64/share/qt5/mkspecs/win32-g++     tools/mshv_ms/ms_ndecode.cpp -o nbm_ms_ndecode.exe <build>/libmshvms.a -lQt5Widgets -lQt5Gui -lQt5Core     $B/fftw-prefix/lib/libfftw3.a
```

  (`<sorgente>` = la copia da cui è stata compilata `libmshvms.a`; stanotte `src-head` con `wsjtx-build-151`.)
