# Voce 781: consigliare «FTOL multiplo» quando si lavora in EME?

**Decisione del 25/12/2026: nessun consiglio.** Le finestre strette leggono di più e non perdono niente, ma su un PC lento a
volte la decodifica finisce tardi, e la regola fissata prima (punto 3) in quel caso dice di no. Tabella e motivi al punto 7. Il
programma non è cambiato: «FTOL multiplo» resta spento di serie e si accende dal menu, come prima.

I punti 1-6 sono il piano, scritto prima di misurare.

## 1. Come funziona oggi

| Domanda | Risposta | Dove |
|---|---|---|
| Come si accende | Decodifica › «Q65, FTOL multiplo (finestre strette)», chiave `NBM/Q65MultiFtol`, spento di serie | `widgets/mainwindow_nbmlayout.cpp` (`m_nbmQ65MultiAct`) |
| Quando vale | Solo in Q65 e senza «Single decode» | `MainWindow::nbmQ65MultiFtol` |
| Come arriva al decoder | `nexp_decode`: bit 16 acceso, bit 17-23 tempo massimo in decimi di secondo | `widgets/NbmQ65Windows.hpp`, `MainWindow::decode` |
| Cosa fa | Un giro con la lista prima della decodifica normale, uno senza lista dopo. Toglie i segnali letti | `decode_windows` in `lib/q65_decode.f90` |
| Quando si ferma, 60 s | 3,2 s dall'inizio della decodifica se dopo può toccare a noi trasmettere, 12 s in solo ascolto | `nbm::q65win::maxTenths` |
| Cosa salta | Le ultime finestre. Mai quelle su RX ± F Tol e dei nominativi noti, nel giro con la lista | `decode_windows` |
| Dove si vede il tempo | Registro: «Q65 finestre strette: provate N, saltate M per il tempo, T ms» | `nbmQ65WindowsSummary` |

La decodifica dei 60 s parte a 56,4 s: restano **3,6 s** prima della trasmissione. Il ritardo EME non cambia questo punto
(lo sposta solo nei 30 s). Il limite ferma le finestre, non la decodifica normale, che può durare di più anche oggi.

**Dove si sceglie l'EME.**
- Decodifica › «Preimpostazioni Q65 per uso»: `eme6` (60A), `eme70` (60B), `eme23` (60C), `eme3` (60D), `eme125` (60E).
  Le applica `MainWindow::nbmApplyQ65Preset`. Sono le sole con `emeDelay` vero: è il punto giusto per il consiglio.
- Impostazioni, «Decode after EME delay»: con le funzioni VHF è il segno che si lavora in EME (`nbm::q65eme::active`).
- Decodifica › «Q65 Pile-up (DXpedition EME)».
- La pillola EME sceglie solo quali pulsanti mostrare: non è un segno sufficiente.

**Tre cose da ricordare quando si misura.**
1. Le prove della voce 564 (righe 923 → 1666) usavano F Tol 1000 Hz. Le preimpostazioni EME mettono 100 Hz, media e Auto
   Clear Avg accesi: il guadagno può essere diverso.
2. In quelle prove anche una stazione sola guadagnava: a −30 dB da 17 a 88 periodi su 120. Nei dati veri di OZ9AAR, vicino a
   RX, solo l'1%. Le due cose non si contraddicono: lui non misurava le nostre finestre, e i suoi file sono quasi tutti di
   periodi già letti. Per questo i segnali al limite vanno contati a parte.
3. Il decoder Q65 usa un filo solo. Fra 2 e 4 core mi aspetto quasi lo stesso risultato: conta la velocità del singolo core.

## 2. Piano di misura

**Confronto.** Stesso file, stesso eseguibile, scelta spenta e accesa. Impostazioni della preimpostazione EME: `-p 60 -F 100`,
profondità 3 con media e Auto Clear Avg (`-d 147` = 3+16+128), metrica di Bessel accesa come di serie.

| Caso | `-X` in EME |
|---|---:|
| Spento | 16777216 |
| Acceso, senza limite | 16842752 |
| Acceso, 3,2 s (dopo posso trasmettere) | 21037056 |
| Acceso, 12 s (solo ascolto) | 32571392 |

Nel Pile-up si aggiunge 129 a tutti e quattro (128 = Pile-up, 1 = scambio col locatore, come fa `MainWindow::decode`).

**Scene.** Per ognuna gli stessi semi nei due casi, almeno 40 periodi; 60A, più 60C e 60D con allargamento.

| | Scena | Livelli (60A) |
|---|---|---|
| S1 | Una stazione vicino a RX, DX già scritto | −22, −27, −30 dB |
| S2 | Una stazione vicino a RX, nominativo sconosciuto | −22, −25, −27 dB |
| S3 | Una stazione lontana da RX (oltre F Tol), sconosciuta | −22, −25, −27 dB |
| S4 | Tre stazioni sparse, una forte e due deboli | −15 e −26 dB |
| S5 | Pile-up: otto chiamanti, quattro in elenco | −24, −27, −30 dB |
| S6 | Debole a 20-90 Hz da uno forte | −12 e −25 dB |
| S7 | Solo rumore, con e senza elenco | almeno 500 periodi |
| S8 | Registrazioni vere del banco 779 e dei campioni in `samples/Q65` | come sono |

S1-S4 e S8 sono l'**EME di tutti i giorni**; S5 e S6 sono il **Pile-up**. I due gruppi non si sommano mai: è l'errore da cui
mette in guardia lo studio.

**Processore.** Affinità a 1, 2 e 4 core. L'affinità non rende lento un core, e i PC degli utenti hanno core più lenti di questo.
Un PC *k* volte più lento, in 3,2 s, fa il lavoro che qui si fa in 3,2/*k* s. Quindi si ripete con il limite a 1,6 s (*k* = 2,
`-X` 18939904) e a 1,1 s (*k* = 3, `-X` 18284544 per 1,1 s), moltiplicando poi per *k* il tempo misurato. *k* = 3 è una stima
prudente per un vecchio 2 core con Windows 7, non una misura.

**Cosa si conta.** Righe giuste prese in più; righe perse (c'erano da spento e mancano da acceso); false; doppie; finestre
provate e saltate; tempo di tutta la decodifica: mediana, 95° percentile, massimo. Per i file veri senza messaggi noti le righe
nuove si guardano una per una e restano «da verificare».

**Ordine.** Le righe senza limite di tempo si possono contare con 3 decoder insieme. I tempi, e ogni prova con un limite, si
fanno con un decoder solo e il PC scarico, altrimenti il limite scatta prima.

## 3. Regola, fissata prima di misurare

Vale il caso **2 core, *k* = 3, dopo posso trasmettere**. Servono tutte e quattro le condizioni:

1. **Guadagno:** almeno **+5%** di righe giuste nel gruppo di tutti i giorni (somma di S1-S4), e nessuna perdita netta in S8.
2. **Perse:** non più dell'1% in totale, e nessuna perdita netta vicino a RX (S1 e S2).
3. **False:** zero in più nel solo rumore (S7) e nelle scene.
4. **Tempo:** i periodi pronti entro 3,4 s non diminuiscono di più dell'1% rispetto a spento, e nessuno di quelli passa
   oltre i 3,6 s nella mediana delle ripetizioni.

| Esito | Decisione |
|---|---|
| Tutte e quattro vere | Consiglio con ogni preimpostazione EME |
| Manca solo la 1, ma S5 e S6 danno almeno +20% | Consiglio solo quando si accende il Q65 Pile-up |
| Manca la 2, la 3 o la 4 | Nessun consiglio, la voce si chiude con la tabella |
| Manca la 1 e anche il Pile-up guadagna poco | Nessun consiglio, la voce si chiude con la tabella |

I file veri sono pochi: S8 può fermare il consiglio, ma da sola non basta a farlo passare.

## 4. Bozza del consiglio (non usata)

Testo in inglese per `tr()` e traduzione:

> **EME: search in many narrow windows (multiple FTOL)? It hears more weak stations.**
> **EME: cerco anche in tante finestre strette (FTOL multiplo)? Sente più stazioni deboli.**
>
> [Turn on / Accendi] [Not now / Non ora] ☐ Don't show again / Non mostrare più

La seconda frase resta solo se i numeri la confermano. Per il Pile-up: «Q65 Pile-up:» al posto di «EME:».

**Come si comporta.**
- Finestrella che non blocca niente, come il promemoria dell'AGC nei modi MS. Gli avvisi brevi della barra di stato non
  vanno bene: spariscono dopo 5 secondi e non hanno un pulsante per accettare.
- Esce dopo che l'operatore ha scelto una preimpostazione EME, mai da sola all'avvio.
- Al massimo una volta per avvio. Con «Non mostrare più» mai più (chiave `NBM/Q65MultiFtolTipOff`).
- Non esce se la scelta è già accesa, con «Single decode», in trasmissione o nelle prove automatiche.
- **Solo «Accendi» accende**, e lo fa mettendo la spunta alla voce del menu: chi cambia idea la spegne da lì. Chiudere la
  finestrella o ignorarla non cambia niente.

**Codice previsto, se si fa:** la regola come funzione pura in `widgets/NbmQ65Windows.hpp`, provata da `test_nbm_q65_windows`;
la finestrella chiamata da `nbmApplyQ65Preset`; traduzione in `translations/wsjtx_it.ts`; una riga nei manuali italiano e
inglese.

## 5. Dove potrei sbagliare

- **Il caso *k* = 3** è una stima. Un PC vero con 2 core lenti resta da provare.
- **Le soglie** del 5% e del 20% sono una scelta, non una legge: sotto il 5% un avviso in più disturba più di quanto aiuti.
- **I segnali simulati** non hanno i disturbi e i filtri delle radio vere. Il Q65 di NBMODES non è mai stato collaudato in aria.

## 6. Prova che la strada funziona

Il 25/12 ho lanciato `nbmodes-decoder.exe` del giro 46 (con la voce 564 dentro) su `samples/Q65/60D_EME_10GHz/201212_1838.wav`,
una volta sola per caso, a PC non scarico e senza limitare i core. Serve solo a sapere che i bit di `-X` funzionano: **non è una
misura**.

| Caso | Righe | Finestre provate / saltate | Finestre, ms |
|---|---:|---:|---:|
| Spento | 1 | – | – |
| Acceso, senza limite | 1 | 119 / 0 | 3850 |
| Acceso, 3,2 s | 1 | 101 / 18 | 2314 |

Il limite scatta già su questo PC, con una stazione sola e forte. Su un PC lento le finestre saltate saranno di più: è la prima
cosa da guardare.

## 7. Risultati e decisione

Misure del 25/12 col banco della voce 779 (copia del commit `c8a5b28c6`, con in più il salvataggio di tempi e finestre), scene di
`tools/banco-q65-scene-eme.mjs`, decoder del giro 46, i7-7700. Durante i tempi non giravano altri decoder né build.

**Caso che decide: 2 core, PC tre volte più lento (limite 1,1 s).** 20 periodi per scena.

| Scena | Attese | Spento | Acceso | Perse | Finestre saltate |
|---|---:|---:|---:|---:|---:|
| S1, vicino a RX, DX già scritto (60A, C, D) | 100 | 93 | 98 | 0 | 3% |
| S2, vicino a RX, sconosciuta (60A, C, D) | 100 | 94 | 94 | 0 | 23% |
| S3, lontana da RX (60A) | 60 | 50 | 50 | 0 | 100% |
| S4, tre stazioni (60A, C) | 120 | 89 | 106 | 0 | 24% |
| **EME di tutti i giorni** | **380** | **326** | **348 (+6,7%)** | **0** | **36%** |
| S5, otto chiamanti, −24 / −27 / −30 dB | 480 | 315 | 419 | 1 | 11% |
| S6, debole accanto a forte | 40 | 20 | 32 | 0 | 2% |
| **Pile-up** | **520** | **335** | **451 (+35%)** | **1** | **9%** |

Righe false: nessuna. Solo rumore, 510 periodi senza limite di tempo: 0 spento, 0 acceso. Registrazioni vere, 13 periodi: 10 righe
su 10 in tutti e due i casi; senza limite una in più, `K1JT K9AN R-16`, da verificare.

**Senza limite di tempo** (il massimo possibile): tutti i giorni 326 → 362 (2 perse), Pile-up 335 → 425 (1 persa). A −30 dB il limite dà
più righe (103) di quando non c'è (74): lì il tempo in più non aiuta, e il motivo non l'ho cercato.

**1, 2 e 4 core** (S4): 89 → 107, 106, 107. Il numero di core non conta: il Q65 usa un filo solo.

**La regola:**

| Condizione | Misura | Esito |
|---|---|---|
| 1. Almeno +5% nei giorni normali, nessuna perdita nei file veri | +6,7%, 0 perse | sì |
| 2. Perse non oltre l'1%, nessuna vicino a RX | 0 su 326; 1 su 335 nel Pile-up | sì |
| 3. Nessuna falsa in più | 0 | sì |
| 4a. Periodi pronti in tempo non in calo | 194 → 198 su 285; mediana di tre giri su S1, S2 e S4: 194 → 197 su 228 | sì |
| 4b. Nessun periodo passa da «in tempo» a «tardi» (mediana di tre giri) | **2 in S1 60C, 3 nel Pile-up a −24 dB** | **no** |

La 4b non passa: **nessun consiglio, né in EME né nel Pile-up.** Il ritardo si ripete uguale in tutti e tre i giri, con una
stazione sola vicino a RX e il DX già scritto, cioè nel QSO normale. Su un PC tre volte più lento la decodifica passerebbe da circa
0,7 s a circa 7-8 s, con 3,6 s disponibili.

**Perché succede.** In quei periodi il messaggio esce anzi prima (0,04 s invece di 0,2 s). A slittare è la fine: quando il
tempo rimasto non basta per il secondo giro delle finestre, la ricerca normale fa il suo lavoro intero invece di fermarsi dopo
la lista, come farebbe a scelta spenta (`second_follows` in `lib/q65_decode.f90`). Senza limite di tempo negli stessi periodi il
ritardo è più piccolo.

**Cosa potrebbe riaprire la voce.** Togliere quel lavoro in più nel decoder, e rifare le stesse prove con la stessa regola. Il
guadagno c'è, soprattutto con più stazioni insieme.

**Limiti di queste misure.**
- Il guadagno dei giorni normali viene quasi tutto da S4. Con una stazione sola è quasi zero, tranne che al limite: S1 a −30 dB
  passa da 13 a 18 su 20. Con altre scene il +6,7% può scendere sotto il 5%.
- I periodi sono 20 per scena, non 40 come nel piano. Il PC lento è simulato accorciando il tempo, non è un PC vero.
- Col limite vero di 3,2 s su questo PC, con 1,6 s e con 12 s non ho misurato: non cambiano la decisione, che dipende dal PC lento.
- La 4b guarda la **fine** della decodifica. Il messaggio esce prima, quindi il danno vero per chi risponde può essere minore:
  non ho provato se la risposta automatica parte tardi. Non ho cambiato la regola dopo aver visto i numeri.
- S5 non parte con quattro nominativi già in elenco: l'elenco si riempie da solo, via via che si leggono.

## 8. Dopo la correzione (voce 784, 25/12/2026)

IC8TEM: «Sì, correggilo». A tempo finito, se non è sicuro che la lista avrebbe risposto, la prova la ricerca normale, come a
scelta spenta. Stesse scene, stesso PC lento simulato, stessa regola, tre giri; il primo periodo di ogni scena è escluso come prima.

| Gruppo | Righe, spento → acceso | Perse | Pronti in tempo (mediana) | Da «in tempo» a «tardi» |
|---|---|---|---|---|
| EME di tutti i giorni | 326 → 352, 352, 347 | 0 | 194 → 198 su 285 | **0** (decoder di prima, un giro: 6) |
| Pile-up | 335 → 458, 459 | 1 | 37 → 37 su 76 | **4** (decoder di prima, un giro: 4) |

Righe false: nessuna, anche su 120 periodi di solo rumore. Registrazioni vere: 10 su 10 nei due casi.

**Esito:** nei giorni normali il ritardo non c'è più. Nel Pile-up a −24 dB restano gli stessi 4 periodi (3-6 s invece di circa
1 s): lì il tempo se lo prende il secondo giro delle finestre, che finisce comunque i tentativi lasciati dalla ricerca normale. La
condizione 4b quindi non passa ancora nel Pile-up: «FTOL multiplo» resta spento di serie e senza consiglio.
