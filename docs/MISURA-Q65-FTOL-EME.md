# Voce 781: consigliare «FTOL multiplo» quando si lavora in EME?

Stato al 25/12/2026: **piano, regola e bozza pronti; nessuna misura fatta.** Si misura col banco della voce 779. Il programma
non è cambiato: il codice si scrive solo se la regola del punto 3 dice di sì.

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

## 4. Bozza del consiglio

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
