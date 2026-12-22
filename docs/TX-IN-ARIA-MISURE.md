# Cambio della TX già in aria: quanto si decodifica ancora

**Valgono le regole e le misure del 22/12 (voce 555), qui sotto.** Quelle dell'8/12 (voce 0), più avanti, restano come storia.

# Voce 555 (22/12): l'operatore cambia sempre, a qualunque secondo

IC8TEM: «iu1dof segnala che non è reattivo il programma nel cambio di call da chiamare in ft8: in effetti accade anche a
me. mi serve cambio in corsa e togliere la regola dei 4,4sec a questo punto». E sul limite di 4,5 s della partenza a TX
ferma: «Toglierlo del tutto» (sostituisce per il clic in FT8 la decisione del 6/12).

## Dove nasceva il ritardo (registri verbosi di IC8TEM, 7-21/12)

- 162 doppi clic su un'altra stazione a TX in corso: 162 cambi in aria entro circa 1 s, a qualunque secondo. Il tetto di
  4,4 s non toccava i clic, solo i cambi automatici (4 rifiuti in due settimane, a 5,28, 5,38, 5,93 e 7,63 s). Ma a
  schermo **non c'era nessun avviso** che il messaggio era cambiato.
- 145 doppi clic su 857 hanno trovato la TX **ferma** oltre i 4,5 s: «TX non avviata», 15 secondi buoni di attesa. È
  questa, quasi certamente, la «poca reattività» segnalata.

## Cosa arriva a chi ascolta (il limite fisico)

I simboli già andati portano il messaggio vecchio e non si possono richiamare. Numeri = decodifiche del messaggio NUOVO su 4
file, WSJT-X 2.7 (`jt9`) / NBMODES; `ft8sim`, rumore bianco, DT 0.

**Cambio da `K1ABC IC8TEM JN70` a `JA1XYZ IC8TEM JN70` (nominativi diversi):**

| cambio a | JA1XYZ (la stazione scelta), -10 dB | JA1XYZ, -17 dB | un terzo, -10 dB | un terzo, -17 dB | messaggio vecchio |
|---|---|---|---|---|---|
| pulito | 4 / 4 | 4 / 4 | 4 / 4 | 4 / 4 | — |
| 3 s | 4 / 4 | 4 / 4 | 4 / 4 | 1 / 3 | mai |
| 4 s | 4 / 4 | 4 / 4 | 2 / 4 | 0 / 1 | mai |
| 5 s | 4 / 4 | 4 / 4 | 0 / 4 | 0 / 0 | mai |
| 6 s | 4 / 4 | 4 / 4 | 0 / 4 | 0 / 0 | mai |
| 7 s | 4 / 4 | 4 / 4 | 0 / 0 | 0 / 0 | mai |
| 9 s | non misurato | non misurato | 0 / 0 | 0 / 0 | mai |
| 11 s | non misurato | non misurato | 0 / 0 | 0 / 0 | 4 / 4 |

La stazione scelta fa meglio di un terzo perché il suo decoder usa il proprio nominativo come aiuto (decodifiche «a2», «AP»
acceso di serie). Con il rapporto al posto del locatore (`JA1XYZ IC8TEM -12`) a -17 dB scende prima: 4 s 4 / 4, 5 s 3 / 4,
6 s 2 / 4, 7 s 2 / 3. Dal CQ a `K1ABC IC8TEM -05`: K1ABC 4 / 4 fino a 7 s, 0 a 9 s; un terzo 4 / 4 a 3 s (-17: 3 / 4),
0 / 4 a 4 s (-17: 1 / 4), poi quasi niente.

**Stesso QSO** (`-05` → `RR73`, `JN70` → `R-12`), chi ascolta è K1ABC: a -10 dB 4 / 4 fino a 7 s; a -17 dB 4 / 4
fino a 5 s, 3 / 4 a 6 s, poi 1-2 / 4 a 7 s; 0 a 9 s.

**FT4**, nominativi diversi, un terzo, -10 dB: 3 / 3 a 2,0 e 2,5 s, 0 / 0 a 3,0 s; -13 dB 1 / 1 già a 1,5 s.

## Le alternative provate

- **Continuare con l'onda nuova dal punto in corso** (scelta): è quella della tabella.
- **Silenzio al posto dei simboli sbagliati**: quelli già andati non si possono togliere; fermarsi e basta fino al periodo dopo
  dà 0 su 4 del nuovo a qualunque istante. Mai meglio.
- **Simboli mancanti** (TX ferma che parte tardi, nessun messaggio vecchio in aria), un terzo che ascolta: 4 / 4 a 3 e 4 s; a
  5 s 4 / 4 (-17: 2 / 4); a 6 s 1 / 2 (-17: 0 / 1); a 7 s niente. Meglio dei simboli sbagliati: per questo un clic a TX ferma
  conviene farlo partire subito.

## Regole scritte (`widgets/NbmTxSwitch.hpp`)

| Caso | FT8 | FT4 |
|---|---|---|
| Scelta dell'**operatore**, TX in corso | sempre, a qualunque secondo | sempre, a qualunque secondo |
| Clic dell'**operatore**, TX ferma, nel suo periodo | sempre, finché resta un simbolo utile (circa 11 s) | entro 1,8 s, come prima |
| Cambio **automatico**, stesso QSO | fino a 5,0 s (prima 4,4) | fino a 2,5 s (prima 2,1) |
| Cambio **automatico**, nominativi diversi | fino a 4,0 s (prima 2,0) | fino a 2,0 s (prima 1,5) |
| Cambio automatico con SMSG per quella stazione | mai | mai |
| Partenza **automatica** a TX ferma | entro 4,5 s, come prima | entro 1,8 s, come prima |

- Oltre il limite un cambio automatico rovinerebbe un messaggio che stava arrivando bene: il vecchio finisce, il nuovo parte
  al periodo dopo. Dal 22/12 vale anche per l'auto-sequenza normale sui PC lenti, quando la decodifica finisce a TX partita.
- In FT4 il clic a TX in corso cambiava già a qualunque secondo e resta così. La partenza tardiva in FT4 resta a 1,8 s: un
  periodo dura 7,5 s e a 2,5 s un messaggio tagliato si decodifica già solo a metà.
- L'operatore vede subito il cambio: barra di stato, casella gialla, riga gialla in Frequenza RX.
- **Registro**: un RR73/73 entrato in aria a periodo iniziato si registra a fine TX, coi dati presi in quel momento; se è entrato
  troppo tardi vale quello intero del periodo dopo. Se si interrompe (altra stazione, Halt, watchdog) decide la conferma del
  corrispondente, come nella voce 225: ha già mandato RR73, RRR o 73 dopo il mio R+rapporto → si registra lo stesso; non ancora →
  resta fuori, e si registra se la conferma arriva entro 10 minuti. Una volta sola (guardia V11), anche per gli slot della MA.
  Un RR73 partito a inizio periodo va nel log subito (decisione del 9/12, voce 5): se poi si passa a un altro, resta nel log.
- **Split**: a metà TX il dial non si muove; se la frequenza audio nuova uscirebbe da 300-2700 Hz si resta su quella in aria.

## Attenzione al banco

I decoder ricordano i messaggi già sentiti («a7»): misurando in fila file dello stesso QSO si decodifica anche a 8 s, ma è
memoria. Fra una misura e l'altra ci vuole un file di **solo rumore** (uno tutto a zero viene saltato e non svuota niente), e
le righe «a7» si scartano. Inoltre `jt9` da riga di comando si crede **K1ABC** se non gli si passa `-c`: i file diretti a
K1ABC hanno l'aiuto «a2». Le misure dell'8/12 non ne tenevano conto e possono essere ottimistiche.

Limiti delle prove: 4 file per punto, rumore bianco senza fading né QRM. Manca la prova in aria con la radio.

# Voce 0 – misure dell'8/12

## Cosa succede in aria

Quando la fase tardiva trova la risposta del DX mentre la mia TX è già partita, NBMODES rifà l'onda con il messaggio
nuovo (`m_restart`, come WSJT-X quando si clicca un altro messaggio a TX in corso). Il Modulator **non riparte**: continua
dal campione in corso con l'onda nuova. Chi ascolta riceve quindi i simboli **vecchi** fino al punto del cambio e i
**nuovi** dopo. È diverso dalla partenza tardiva (1.3.30), dove i primi simboli **mancano**: qui i simboli già andati ci
sono, e quelli diversi dal messaggio nuovo sono **sbagliati**.

I simboli uguali nei due messaggi non fanno danno. Dai toni veri (`ft8code`/`ft4code` 3.3.0):

| Cambio | FT8: primo simbolo diverso | in aria a | FT4: primo simbolo diverso | in aria a |
|---|---|---|---|---|
| Tx1 `K1ABC IC8TEM JN70` → Tx3 `R-05`, Tx2 `-05` → Tx3 `R-05` | 26 | 4,66 s | 37 | 2,12 s |
| Tx2 `-05` → Tx4 `RR73` | 29 | 5,14 s | 42 | 2,36 s |
| Tx4 `RR73` → Tx5 `73` | 30 | 5,30 s | — | — |
| CQ `CQ IC8TEM JN70` → risposta `K1ABC IC8TEM -05` | 8 | 1,78 s | 6 | 0,64 s |

Nello stesso QSO i primi 58 bit sono i due nominativi: in FT8 i simboli dati 7-25 e in FT4 tutto il primo blocco dati
coincidono. Con il margine del filtro gaussiano (un simbolo e mezzo) il cambio è **esatto** – in aria va proprio il
messaggio nuovo, nessuna perdita – fino a **4,42 s in FT8** e **2,05 s in FT4** (4,90 s e 2,29 s da `-05` a `RR73`; i
«4,4 s / 2,1 s» confermati da IC8TEM per la Multi Answer). Dal CQ alla risposta cambiano invece i nominativi: dopo 1,5 s
in FT8 (0,6 s in FT4) i simboli già andati sono sbagliati.

## Banco

- `ft8sim` / `ft4sim` 3.3.0 (rumore bianco, niente fading, DT 0, 1500 Hz): 15 file per il messaggio vecchio e 15 per il
  nuovo a ogni rapporto segnale/rumore;
- un programmino unisce i due WAV al campione del cambio (primi *t* secondi dal vecchio, il resto dal nuovo; in FT4 *t*
  è spostato di 0,152 s perché `ft4sim` mette il segnale a 0,5 s e il Modulator a 0,3 s + rampa);
- decoder: **NBMODES** (`nbmodes-decoder` 1.5.0, `-d 3`; il motore FT8 deriva da quello di JTDX, `lib/ft8var`),
  **WSJT-X 2.7** (`jt9 -d 3`), **MSHV** (decoder FT8 di LZ2HV dentro NBMODES, `nbm_ms_ndecode 11`). Nessun a priori (non
  si passa il nominativo di chi riceve): caso peggiore. JTDX non ha un decoder da riga di comando. Il decoder FT4 di MSHV
  con lo stesso strumento non decodifica nemmeno i WAV puliti: FT4 misurato solo con NBMODES e WSJT-X.
- numeri = decodifiche del messaggio nuovo su 15. In nessun punto è stato decodificato il messaggio vecchio, e nessun
  decoder ha dato messaggi falsi (una sola riga in più in 700 decodifiche, a cambio 0 = WAV pulito).

## Risultati FT8

### Stesso QSO: `-05` → `RR73` (esatto fino a 4,90 s)

| cambio a | -17 NBMODES | -17 WSJT-X | -17 MSHV | -20 NBMODES | -20 WSJT-X | -20 MSHV | -21 NBMODES | -21 WSJT-X |
|---|---|---|---|---|---|---|---|---|
| pulito | 15 | 15 | 14 | 15 | 14 | 4 | 14 | 6 |
| 4,4 s | 15 | 15 | 14 | 15 | 14 | 4 | | |
| 5,0 s | 15 | 15 | 14 | 15 | 15 | 2 | 15 | 9 |
| 5,5 s | 15 | 15 | 14 | 15 | **7** | 2 | 15 | **4** |
| 6,0 s | 15 | 11 | 7 | 13 | 4 | 1 | | |
| 7,0 s | 15 | 8 | | 14 | 2 | | | |

### Stesso QSO: `JN70` → `R-12` (esatto fino a 4,42 s)

| cambio a | -17 NBMODES | -17 WSJT-X | -17 MSHV | -20 NBMODES | -20 WSJT-X | -20 MSHV |
|---|---|---|---|---|---|---|
| pulito | 15 | 15 | 12 | 15 | 15 | 4 |
| 4,4 s | 15 | 15 | 15 | 15 | 15 | 5 |
| 5,0 s | 15 | 15 | 15 | 15 | 15 | **1** |
| 5,5 s | 15 | 15 | 14 | 15 | 14 | 1 |
| 6,0 s | 15 | 15 | 14 | 14 | 12 | |

### CQ → risposta (`CQ IC8TEM JN70` → `K1ABC IC8TEM -05`, esatto fino a 1,54 s)

| cambio a | -17 NBMODES | -17 WSJT-X | -17 MSHV | -20 NBMODES | -20 WSJT-X | -20 MSHV | -21 NBMODES | -21 WSJT-X |
|---|---|---|---|---|---|---|---|---|
| pulito | 15 | 15 | 14 | 15 | 15 | 3 | 15 | 11 |
| 1,0 s | 15 | 15 | 15 | 15 | 15 | 3 | | |
| 1,5 s | 15 | 15 | 15 | 15 | 15 | 3 | | |
| 2,0 s | 15 | 15 | 15 | 15 | 15 | 2 | | |
| 2,5 s | 15 | 15 | 13 | 15 | 15 | 0 | | |
| 3,0 s | 15 | 15 | **6** | 15 | 15 | 0 | 15 | 13 |
| 4,0 s | | | | | | | 15 | 15 |

## Risultati FT4 (NBMODES e WSJT-X)

### Stesso QSO: `-05` → `RR73` (esatto fino a 2,29 s)

| cambio a | -13 NBMODES | -13 WSJT-X | -16 NBMODES | -16 WSJT-X |
|---|---|---|---|---|
| pulito | 15 | 15 | 15 | 15 |
| 2,1 s | 15 | 15 | 15 | 15 |
| 2,5 s | 15 | 15 | 15 | 15 |
| 3,0 s | **10** | **10** | **5** | **5** |

### CQ → risposta

| cambio a | -13 NBMODES | -13 WSJT-X | -16 NBMODES | -16 WSJT-X |
|---|---|---|---|---|
| pulito, 0,5 s, 1,0 s, 1,5 s | 15 | 15 | 15 | 15 |
| 2,0 s | | | 15 | 15 |
| 2,5 s | | | 12 | 12 |

## Cosa se ne ricava

- Il numero di simboli sbagliati da solo **non** prevede il risultato: dal CQ alla risposta a 3 s ne sono già andati 9
  diversi e NBMODES e WSJT-X decodificano tutto; da `-05` a `RR73` a 5,5 s ne bastano 4 perché WSJT-X perda metà dei
  segnali a -20 dB. Conta quali bit sono sbagliati. Per questo NBMODES usa limiti di **tempo** misurati.
- Il decoder di NBMODES regge molto più degli altri, WSJT-X sta nel mezzo, **MSHV è il più sensibile**: con segnali deboli
  perde appena il cambio non è più esatto (-20 dB: 4-5/15 esatto, 1-2/15 a 5 s), e dal CQ alla risposta cala già a 2,5 s.
  Il limite si prende sul più debole, perché è il corrispondente a dover decodificare.
- Con «finché si decodifica» per tutti e tre i decoder: nello stesso QSO si cambia **solo finché il cambio è esatto**
  (perdita zero per chiunque); dal CQ alla risposta fino a **2,0 s** in FT8.

## Regole scritte (widgets/NbmTxSwitch.hpp)

| Caso | FT8 | FT4 | Fonte |
|---|---|---|---|
| Stesso QSO (QSO singolo e Multi Answer) | solo esatto: 4,42 s (R-xx), 4,90 s (RR73), 5,06 s (73) | solo esatto: 2,05 s, 2,29 s (RR73) | misure sopra (MSHV), IC8TEM «Finché si decodifica» |
| Multi Answer, in più | mai oltre **4,4 s** | mai oltre **2,1 s** | IC8TEM 8/12 |
| Multi Answer con SMSG per quella stazione | mai | mai | IC8TEM 8/12 |
| Nominativi diversi (QSO singolo; CQ → risposta dalla coda vuota della 1.3.31) | fino a **2,0 s** (prima 3,0) | fino a **1,5 s** (prima 1,8) | misure sopra, IC8TEM «stessa regola» |

I tempi sono quelli in cui l'audio nuovo esce davvero: alla decisione si aggiunge un giro di `guiUpdate` (0,1 s) e il
buffer audio, che vive nel thread audio e non si legge da qui: si contano per prudenza 0,4 s (`latencyS`, totale 0,5 s).
In pratica la riga tardiva del DX deve arrivare entro ~3,9 s (FT8) per cambiare un rapporto in R-rapporto, ~4,4 s per un
RR73; dal CQ alla risposta entro 1,5 s.

Oltre il limite il messaggio vecchio finisce intero e il nuovo parte al prossimo periodo di TX (riga «CAMBIO TX IN ARIA»
nel registro verboso e avviso nella barra di stato). Un RR73/73 messo in aria così si registra a fine periodo di TX; un
Halt prima della fine annulla la registrazione.

Limiti delle prove: rumore bianco senza fading né QRM, un solo segnale, niente a priori (con l'a priori il corrispondente
decodifica di più, non di meno), 15 file per punto (le differenze di 1-2 file sono rumore statistico). Resta da provare in
aria con la radio.
