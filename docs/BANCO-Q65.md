# Banco di prova del Q65

Voce 779, 25/12/2026. Serve a vedere se una modifica al Q65 legge di più o di meno, sugli stessi file. Lo strumento è
`tools/banco-q65.mjs`. L'idea viene dallo studio su Q65Live (`docs/STUDIO-Q65LIVE-OZ9AAR.md`, idea 3); il codice è scritto da zero.

## Le registrazioni vere sono poche

Sono **13 periodi**, i campioni pubblici di WSJT-X in `samples/Q65`. Nessuna è stata fatta con NBMODES.

| Cartella | Modo | Periodi | Banda o prova | Righe note |
|---|---|---:|---|---:|
| `30A_Ionoscatter_6m` | 30A | 4 | 50 MHz | 1 |
| `60A_EME_6m` | 60A | 1 | 50 MHz, Luna | 4 |
| `60B_1296_Troposcatter` | 60B | 3 | 1296 MHz | 1 |
| `60D_EME_10GHz` | 60D | 1 | 10 GHz, Luna | 1 |
| `120D_Rainscatter_10_GHz` | 120D | 1 | 10 GHz | 1 |
| `120E_Ionoscatter_6m` | 120E | 2 | 50 MHz | 1 |
| `300A_Optical_Scatter` | 300A | 1 | luce | 1 |

- Due soli periodi di Luna e uno solo con più stazioni. Mancano 60C, 60E e tutti i 15 s.
- Non c'è un elenco ufficiale di quello che contengono. Le righe note sono quelle lette dalla 1.15.0: il banco vede bene una riga
  **persa**, ma non dice se ne mancano altre.
- I 6 file Q65 del vecchio banco CPU/RAM sono **simulati**.

Per questo ci sono anche 36 periodi simulati con `q65sim`, sempre in tabelle separate: segnali vicini alla soglia, un pile-up di otto
stazioni e sei periodi di solo rumore, per contare le righe false.

## Come si usa

Serve node. Da Git Bash, nella cartella del progetto (`B` è la cartella delle build):

```bash
node tools/banco-q65.mjs --decoder $B/nbmodes-decoder.exe --dll "$B/fftw/bin;C:/msys64/ucrt64/bin" --vere samples/Q65 --simulate CARTELLA --sim $B/q65sim.exe --core 2 --insieme 2 --giri 2 --riferimento tools/banco-q65-riferimento.json
```

- **Due decoder:** `--decoder2 ALTRO.exe`. **Stesso decoder, opzioni diverse:** `--opzioni2 "..."`. Escono le righe in più e quelle perse.
- **Prova breve:** `--solo 60A,60B` sceglie i gruppi.
- **FTOL multiplo:** `--opzioni2 "-X 16842752"` (bit 24 Bessel, bit 16 FTOL multiplo, bit 17-23 tempo massimo in decimi di secondo).
- **PC lento:** `--core 2` dà a ogni decoder 2 core veri. La velocità di un core resta quella di questo PC.
- **Tempi:** `--core 1`, `2` o `4`, sempre con `--insieme 1`. In tabella mediana, 95° percentile e massimo; `--tempi FILE.tsv` scrive il
  tempo di ogni file. Il primo file di ogni gruppo comprende l'avvio del decoder.
- **Uscita:** 0 bene, 1 righe perse o giri diversi, 2 errore.
- Di serie: Profondo, media accesa, RX a 1000 Hz, F Tol 1000, Bessel accesa. `--aiuto` elenca tutto.

**Altre registrazioni.** Una cartella con una sottocartella per modo, per esempio `60C_prova`, e `--vere CARTELLA`. Se dentro la
sottocartella c'è l'`ALL.TXT` della stazione, le sue righe diventano quelle attese. Restano sul PC: mai nei commit, mai online.

**Che cosa vuol dire.** *Lette* = attese e trovate. *Da guardare* = non attesa, ma con un nominativo che compare altrove nel gruppo.
*False* = nei simulati sicuramente, nelle vere solo probabilmente.
*Doppie* = stesso messaggio uscito due volte nello stesso periodo. *Finestre* e *Saltate* compaiono solo con «FTOL multiplo».

## Numeri di riferimento, decoder della 1.15.0

PC di sviluppo (i7-7700), 2 core per decoder, due decoder insieme. Due giri: **righe identiche**. Il PC faceva anche altro, quindi i
tempi sono indicativi; vale di più la colonna CPU.

| Registrazioni vere | Periodi | Attese | Lette | False | CPU s | Periodo più lungo, s | MB |
|---|---:|---:|---:|---:|---:|---:|---:|
| 120D pioggia 10 GHz | 1 | 1 | 1 | 0 | 0,7 | 0,8 | 152 |
| 120E ionoscatter 50 MHz | 2 | 1 | 1 | 0 | 15,9 | 10,2 | 170 |
| 300A luce | 1 | 1 | 1 | 0 | 18,6 | 24,0 | 331 |
| 30A ionoscatter 50 MHz | 4 | 1 | 1 | 0 | 82,3 | **33,5** | 89 |
| 60A Luna 50 MHz | 1 | 4 | 4 | 0 | 0,9 | 1,1 | 105 |
| 60B tropo 1296 MHz | 3 | 1 | 1 | 0 | 15,2 | 8,2 | 114 |
| 60D Luna 10 GHz | 1 | 1 | 1 | 0 | 0,6 | 0,6 | 106 |
| **Totale** | **13** | **10** | **10** | **0** | **134,1** | | |

| Segnali simulati | Periodi | Attese | Lette | False | CPU s | Periodo più lungo, s | MB |
|---|---:|---:|---:|---:|---:|---:|---:|
| 120F, −21 dB, allargato 150 Hz | 4 | 4 | 4 | 0 | 6,3 | 2,0 | 153 |
| 30B, −23 dB, 5 Hz | 6 | 6 | 5 | 0 | 17,9 | 5,0 | 90 |
| 60A, −28 dB, 2 Hz | 6 | 6 | 5 | 0 | 27,5 | 9,2 | 114 |
| 60B, otto stazioni da −14 a −23 dB | 4 | 32 | 16 | 0 | 2,1 | 1,5 | 114 |
| 60B, solo rumore | 6 | 0 | 0 | 0 | 31,9 | 7,4 | 114 |
| 60C, −27 dB, 10 Hz | 6 | 6 | 3 | 0 | 31,6 | 9,1 | 114 |
| 60E, −23 dB, 80 Hz | 4 | 4 | 3 | 0 | 20,5 | 7,6 | 115 |
| **Totale** | **36** | **58** | **36** | **0** | **137,8** | | |

## Che cosa si è visto

- **30A vero, periodo lentissimo.** In una registrazione di ionoscatter un periodo da 30 s chiede circa 33 s di calcolo e non legge
  niente. Con segnali leggibili basta circa un secondo. La causa non è stata cercata.
- **FTOL multiplo.** Nel pile-up simulato le righe passano da 16 a 32 su 32, nessuna persa o falsa; la CPU da circa 1 a 12 s in
  quattro periodi. Provato solo su quel gruppo.

## Dove si può sbagliare

- Il riferimento viene dallo stesso decoder che si prova: 10 su 10 vuol dire «come la 1.15.0», non «ha letto tutto».
- Col tempo massimo di «FTOL multiplo» (bit 17-23) le righe dipendono dalla velocità del PC: due giri possono essere diversi.
- 6 periodi per gruppo sono pochi: una riga in più o in meno vicino alla soglia può essere un caso.
- Con la media accesa i periodi di un gruppo si aiutano. Per giudicare il periodo singolo: `--opzioni "-d 3"`.
- Il rumore simulato è uniforme: niente disturbi, niente filtro della radio. Zero righe false su sei periodi dice poco.
- Il decoder da riga di comando cerca ritardi da Luna solo nei 60 s: negli altri periodi un segnale a 2,5 s non si legge.
