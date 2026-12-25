# Q65: che cos'è la metrica di Bessel

Italiano · [English](Q65-BESSEL-en.md) · [Deutsch](Q65-BESSEL-de.md)

Documento per chi usa NBMODES-IC8TEM. La metrica di Bessel è nel programma dalla versione 1.14.0. Le misure sono del
23/12/2026, il testo è aggiornato al 25/12/2026. Versione con le figure: [PDF](Q65-BESSEL-it.pdf).

## In breve

- È un secondo modo di leggere i toni del Q65. Serve per i segnali **deboli e stretti** di stazioni **che non hai messo
  come DX**.
- Nelle prove al computer ha letto di più: in Q65-60A a −27 dB, 188 periodi su 200 invece di 126.
- Se il segnale è allargato dal Doppler, o se il DX è già impostato, non cambia quasi niente.
- Costa circa il **28% di calcolo in più** nei periodi in cui non si legge niente.
- È **accesa di serie** e si spegne con un clic.
- **Non è ancora stata provata in aria, né su un PC a 2 core.**

## 1. Il Q65 e i segnali che si allargano

Il Q65 è un modo per segnali molto deboli: EME, scatter, troposcatter, bande alte. Usa 65 toni: uno serve per il
sincronismo, gli altri 64 portano il messaggio. In ogni trasmissione ci sono 85 simboli, 22 di sincronismo e 63 di dati.
Per ogni simbolo il decoder deve capire quale tono è stato trasmesso.

Un tono parte stretto, ma non sempre arriva stretto. La Luna ha una superficie irregolare e, vista da noi, si muove: ogni
punto rimanda il segnale con un Doppler un po' diverso. Nello scatter succede qualcosa di simile, perché il segnale
arriva da tanti punti che si muovono. L'energia del tono si sparge così sulle frequenze vicine: è l'**allargamento
Doppler**. Di solito cresce con la frequenza.

Altre volte il segnale resta quasi fermo e stretto. È questo il caso in cui la metrica di Bessel aiuta.

## 2. Che cosa cambia nel decoder

Il decoder divide lo spettro in caselle strette, chiamate *bin*, e misura l'energia in ognuna. Poi, per ogni simbolo, dà a
ciascuno dei 64 toni una probabilità. La regola che trasforma le energie in probabilità si chiama **metrica**.

**Prima: solo segnali allargati.** Il decoder suppone che il tono sia sparso su più bin. Somma le energie attorno a ogni
tono, dando più peso al centro, e prova diverse larghezze una dopo l'altra:

> logaritmo della probabilità del tono = somma di (peso × energia del bin) / rumore

Va bene se il segnale è davvero largo. Se è stretto, i bin laterali contengono solo rumore, e sommarli peggiora la
lettura. Un esempio: con la decodifica «Profondo» la larghezza più piccola provata è circa 1,7 Hz in 60A, ma circa 26 Hz
in 60D. Questo può spiegare perché in 60D, con un segnale fermo, il guadagno è così grande.

**Adesso: prima si prova anche il tono stretto.** La metrica di Bessel guarda un bin solo per tono, quello centrale:

> probabilità del tono ∝ I₀(C × ampiezza del bin)

- **I₀** è la funzione di Bessel modificata di ordine zero. Dice quanto è credibile l'ampiezza misurata se in quel bin
  c'è un tono fermo più il rumore, senza conoscere la fase del tono.
- **C** dipende dal rumore stimato e da un rapporto segnale/rumore fisso, scelto per il decoder.
- **∝** vuol dire «proporzionale a»: alla fine le 64 probabilità si riportano a somma 1.

Se la Bessel non basta, il decoder continua con le larghezze di sempre. È quindi una prova **in più**, non una
sostituzione. Il segnale trasmesso non cambia, e il corrispondente non deve avere niente di speciale.

**Il segno (B).** Le righe lette così hanno **(B)** dopo la sigla, per esempio `q0 (B)`. Vuol dire «letta con la Bessel»,
non «letta solo grazie alla Bessel»: siccome si prova per prima, il segno compare anche su segnali forti che si leggevano
già.

**Dove non si usa.** Nella ricerca con i nominativi noti (righe `q3`) e nelle finestre strette di «Q65, FTOL multiplo
(finestre strette)». Lì il segno (B) non compare.

## 3. Che cosa si guadagna

Prove con **segnali simulati** (programma `q65sim`), 200 file per ogni riga, **senza nominativi noti**. I numeri dicono
quanti file su 200 sono stati letti.

| Sottomodo e segnale | dB | Prima | Con la Bessel |
|---|---:|---:|---:|
| 60A, fermo | −26 | 200 | 200 |
| 60A, fermo | −27 | 126 | **188** |
| 60A, fermo | −28 | 20 | **87** |
| 60A, fermo | −29 | 0 | 9 |
| 30A, fermo | −25 | 46 | **85** |
| 15A, fermo | −22 | 54 | **71** |
| 60B, fermo | −27 | 63 | **191** |
| 60D, fermo | −25 | 9 | **198** |
| 60B, Doppler 5 Hz | −25 | 167 | 169 |
| 60B, Doppler 5 Hz | −26 | 54 | 54 |
| 60D, Doppler 20 Hz | −23 | 174 | 174 |

- **Segnali fermi e stretti:** circa 0,6 dB in 60A, circa 0,3 dB in 30A, circa 1 dB o più in 60B e 60D.
- **Segnali allargati dal Doppler:** nessun guadagno utile.
- **Con i nominativi noti:** risultati identici, perché lì lavora già la ricerca `q3`.
- **Decodifiche perse:** nessuna, in nessun punto misurato.
- **Righe false:** nessuna in tre prove da 1000 periodi di solo rumore, né prima né con la Bessel. Zero su 1000 non vuol
  dire «mai»: vuol dire meno di circa 3 ogni 1000.

In EME, quindi, serve quando l'allargamento è piccolo e il corrispondente non è impostato come DX.

## 4. Quanto costa

Tempo di calcolo per un periodo di **solo rumore**: non c'è niente da leggere, quindi il decoder prova tutte le strade.
Media su 1000 periodi, sul PC di sviluppo, con un solo thread e decodifica «Profondo»:

| Caso | Prima | Con la Bessel | In più |
|---|---:|---:|---:|
| 60A, senza nominativi | 2599 ms | 3340 ms | circa 28% |
| 60A, con i nominativi | 2964 ms | 3790 ms | circa 28% |
| 60B, senza nominativi | 3096 ms | 3950 ms | circa 28% |

- Se la Bessel legge subito il segnale, il decoder finisce **prima**: in 60A a −27 dB da 1851 a 656 ms.
- Il periodo più lungo visto è in 60A a −28 dB: il massimo passa da 8,3 a 10,4 secondi.
- La RAM è stimata uguale.
- Su un PC lento i tempi sono più lunghi. Il programma indica circa 3 secondi in più a periodo: è una **stima**, non una
  misura.

## 5. Dove si accende e si spegne

**☰ › Decodifica › Q65, metrica di Bessel (segnali stretti)**, in fondo al menu. Con la spunta è accesa.

- Per decisione di IC8TEM è **accesa di serie**.
- La scelta vale dalla decodifica successiva, solo in Q65, e resta salvata.

| Situazione | Consiglio |
|---|---|
| PC normale | Lasciala accesa. |
| PC lento, decodifiche in tempo | Lasciala accesa. |
| PC lento, decodifiche in ritardo | Spegnila, soprattutto con i periodi da 15 secondi. |
| Lavori solo stazioni già impostate come DX | Puoi spegnerla: il guadagno è quasi nullo. |

## 6. Che cosa non è ancora stato provato

- **In aria: niente.** Tutti i numeri vengono da segnali simulati. Dalla 1.15.0 il Q65 è sempre abilitato,
  come gli altri modi: i riscontri dall'aria sono benvenuti.
- **Su un PC a 2 core:** nessuna misura. Il 28% viene solo dal PC di sviluppo.
- **Con la media di più periodi accesa:** nessuna misura.
- **Periodi da 120 e 300 secondi, sottomodi C ed E:** non ci sono misure nelle note.

Se lo provi in aria, scrivi com'è andata a ic8tem@gmail.com: servono sottomodo, banda, tipo di collegamento, PC usato e
qualche riga con e senza (B).

## 7. Fonti e riconoscimenti

- **Q65:** K1JT, G4WJS, K9AN e Nico Palermo IV3NWV, dal progetto WSJT-X. Codice e decoder QRA sono di IV3NWV (GPLv3).
- **La funzione con la Bessel** era già nel codice Q65 di IV3NWV arrivato con WSJT-X, ma il nostro decoder non la usava.
- **L'idea di provarla per prima** è stata vista nel programma Aurora di IU3WJQ (GPLv3).
- **Il collegamento al decoder, il menu e il segno (B)** sono di NBMODES. Nessun codice è stato copiato da Aurora o da
  mfsk-core.

| Informazione | Dove si trova |
|---|---|
| Metrica di Bessel | `lib/qra/q65/qracodes.c` (`qra_mfskbesselmetric`), `lib/qra/q65/q65_subs.c` (`q65_codec_intrinsics_narrow`) |
| Metrica per segnali allargati | `lib/qra/q65/q65.c` (`q65_intrinsics_fastfading`) |
| Ordine delle prove e larghezze | `lib/qra/q65/q65.f90`, `lib/qra/q65/q65_loops.f90`, `lib/q65_decode.f90` |
| Toni e simboli | `docs/DECODIFICA-MODI.md`, capitolo 5 |
| Misure principali e decisione | `docs/REQUISITI-IC8TEM.md`, voce 716 |
| Tabelle complete e tempi | nota di consegna della voce 716, 23/12/2026 (non è nel repository) |
| Stima per il PC lento | `widgets/NbmCpuLoadCatalog.cpp`, voce `q65_bessel` |
| Commit | `4d9d0c3b0`, `9323abfb8`, `0068eafdd` |
