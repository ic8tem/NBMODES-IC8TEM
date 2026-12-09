# NBMODES-IC8TEM — benchmark WAV di fine progetto (voce 48)

Domanda di IC8TEM: «verificare che le decodifiche riportate siano corrette e quante ne prendono in più altri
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

## Risultati del 9/12/2026 (notte)

| Modo | Livello | Decodificatore | Vere (file presi) | False | ms per file |
|---|---|---|---|---|---|
| FT8 | -12 dB | nbmodes-decoder -8 -d 3 | 20/20 | 0 | 1447 |
| FT8 | -16 dB | nbmodes-decoder -8 -d 3 | 20/20 | 0 | 1328 |
| FT8 | -19 dB | nbmodes-decoder -8 -d 3 | 20/20 | 0 | 1379 |
| FT8 | -21 dB | nbmodes-decoder -8 -d 3 | 13/20 | 0 | 1320 |
| FT8 | -23 dB | nbmodes-decoder -8 -d 3 | 0/20 | 0 | 1100 |
| FT8 | solo rumore | nbmodes-decoder -8 -d 3 | — | 0 | 1020 |
| FT4 | -10 dB | nbmodes-decoder -5 -d 3 | 20/20 | 0 | 295 |
| FT4 | -13 dB | nbmodes-decoder -5 -d 3 | 20/20 | 0 | 278 |
| FT4 | -15 dB | nbmodes-decoder -5 -d 3 | 20/20 | 0 | 285 |
| FT4 | -17 dB | nbmodes-decoder -5 -d 3 | 17/20 | 0 | 267 |
| FT4 | -19 dB | nbmodes-decoder -5 -d 3 | 2/20 | 0 | 248 |
| FT4 | solo rumore | nbmodes-decoder -5 -d 3 | — | 0 | 145 |
| MSK144 | -6 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 8/20 | 0 | 896 |
| MSK144 | -6 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 7/20 | 0 | 4945 |
| MSK144 | -6 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 0/20 | 0 | 2740 |
| MSK144 | -4 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 20/20 | 0 | 1098 |
| MSK144 | -4 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 20/20 | 0 | 4804 |
| MSK144 | -4 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 1/20 | 0 | 2988 |
| MSK144 | -2 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 20/20 | 0 | 741 |
| MSK144 | -2 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 20/20 | 0 | 3338 |
| MSK144 | -2 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 19/20 | 0 | 3175 |
| MSK144 | 0 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 20/20 | 0 | 559 |
| MSK144 | 0 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 20/20 | 0 | 2394 |
| MSK144 | 0 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 20/20 | 0 | 2506 |
| MSK144 | 2 dB, ping 0,12 s | nbmodes-decoder -k (mskrtd WSJT-X) | 20/20 | 0 | 480 |
| MSK144 | 2 dB, ping 0,12 s | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | 20/20 | 0 | 1815 |
| MSK144 | 2 dB, ping 0,12 s | nbm_ms_ndecode 0 (DecoderMs MSHV) | 20/20 | 0 | 2199 |
| MSK144 | solo rumore | nbmodes-decoder -k (mskrtd WSJT-X) | — | 0 | 524 |
| MSK144 | solo rumore | nbm_msk144_bench ZAP+NB2 (pulizia NBMODES) | — | 0 | 3819 |
| MSK144 | solo rumore | nbm_ms_ndecode 0 (DecoderMs MSHV) | — | 0 | 2667 |
| FSK441 | ampiezza 300 (rumore 300) | nbm_ms_ndecode 2 (DecoderMs MSHV) | 0/20 | 0 | 1382 |
| FSK441 | ampiezza 600 (rumore 300) | nbm_ms_ndecode 2 (DecoderMs MSHV) | 17/20 | 0 | 1547 |
| FSK441 | ampiezza 1000 (rumore 300) | nbm_ms_ndecode 2 (DecoderMs MSHV) | 20/20 | 0 | 1636 |
| FSK441 | ampiezza 3000 (rumore 300) | nbm_ms_ndecode 2 (DecoderMs MSHV) | 20/20 | 0 | 1813 |
| FSK441 | solo rumore | nbm_ms_ndecode 2 (DecoderMs MSHV) | — | 0 | 1342 |

N = 20 WAV per livello, seme 48, durata totale 1188 s.

Osservazioni:

- **Nessuna decodifica falsa** in 460 WAV (80 di solo rumore; 700 decodifiche contando i tre decodificatori MSK144): tutte le righe riportate sono il messaggio mandato. Per
  FSK441 la riga «vera» contiene il nominativo giusto ma può avere caratteri sbagliati ai bordi del ping
  (es. «TM5KM IC8TEM R27 DM5KM…»): è normale per un modo senza controllo d'errore.
- **FT8**: decodifica piena fino a -19 dB, 13/20 a -21, nulla a -23 (soglia attesa di WSJT-X con `-d 3`).
- **FT4**: piena fino a -15 dB, 17/20 a -17, 2/20 a -19.
- **MSK144, chi ne prende di più**: sugli stessi WAV il decodificatore WSJT-X (`mskrtd`) e la pulizia NBMODES prendono
  tutto da -4 dB in su e 8 e 7 su 20 a -6 dB; DecoderMs di MSHV si ferma circa 2 dB prima (1/20 a -4 dB, 19/20 a -2,
  0/20 a -6). Su segnale pulito ZAP+NB2 non toglie nulla (una decodifica in meno a -6 dB, al limite) e non aggiunge false.
  La doppia passata WSJT-X + MSHV di NBMODES quindi non perde nulla rispetto a WSJT-X da solo su questi WAV.
- **FSK441**: con rumore σ 300, nulla ad ampiezza 300, 17/20 a 600, tutto da 1000 in su.
- Tempi (PC carico da altre compilazioni, processo intero): FT8 1,0-1,4 s per WAV, FT4 0,15-0,3 s, MSK144 `mskrtd`
  0,5-1,1 s, pulizia NBMODES 1,8-4,9 s (passa ZAP+NB2 su tutto il periodo), MSHV 2,2-3,2 s, FSK441 1,3-1,8 s.
- Limiti: un solo segnale per WAV, DT 0 e nessuno spostamento Doppler; MSK144 con un solo ping da 0,12 s. Il banco
  non sostituisce la prova sui WAV veri dell'operatore (che restano fuori dal repository).

## Come rifare il banco

Serve node (niente Python). Programmi già compilati, niente da ricompilare:

- `NBMODES-build/wsjtx-tests-fix`: `ft8sim`, `ft4sim`, `msk144sim`, `nbmodes-decoder`, `nbm_msk144_bench`
  (albero con `WSJT_ENABLE_TESTS=ON`);
- `nbm_ms_gen` e `nbm_ms_ndecode`: bersagli fuori da «all» in `CMake/Mshv.cmake`
  (`cmake --build <build> --target nbm_ms_gen nbm_ms_ndecode`); questa notte quelli di `NBMODES-build/bench-v24/bin`.

Da Git Bash, nella copia del sorgente:

```sh
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH   # FFTW e runtime MinGW (libgfortran giusta)
nice node tools/mshv_ms/banco_fine_progetto.js --n 20 --work "$TEMP/nbm-banco-v48" \
     --bin $B/wsjtx-tests-fix --msbin $B/bench-v24/bin
```

Opzioni: `--modi ft8,ft4,msk144,fsk441` (sottoinsieme), `--n` WAV per livello, `--seme` per FSK441. La tabella esce su
stdout e in `<work>/risultati.md` (anche `risultati.json`); le righe grezze dei decodificatori in
`<work>/<modo>/*.txt`, i WAV in `<work>/<modo>/<livello>/`. Attenzione: senza `C:/msys64/ucrt64/bin` davanti nel PATH
`nbmodes-decoder` prende una `libgfortran-5.dll` di un'altra installazione ed esce subito (codice 127) senza stampare
nulla.

Il PC era molto carico da altre compilazioni: i tempi valgono per confronto fra decodificatori nella stessa prova, non
come tempo assoluto di decodifica.
