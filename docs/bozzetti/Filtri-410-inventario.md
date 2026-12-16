# Voce 410: inventario di oggi e proposta approvata (14/12/2026)

Stato: APPROVATA da IC8TEM il 14/12 («Sì, va bene»), menu Decodifica compreso. Nessun codice, nessuna build. Bozzetto: `Filtri-410-approvato.html` e `.png`.
Letto dal codice della 1.10.0 (commit 6ae451bd8). Dove c'è «da provare» non l'ho visto girare.

## 1. Inventario

Viste: N = normale, K = classica (stessi comandi della normale, cambia solo la disposizione), C = compatta, M = MSHV, J = JTDX.
«Scheda» = scheda Opzioni ascolto: si vede in N e K. In C, M e J solo aprendola in una finestra separata.

### Decodifica (quanto lavora il decoder)

| Comando | Cosa fa | Modi | N e K | C | M | J | Menu (barra o ≡) | Impostazioni | Di serie |
|---|---|---|---|---|---|---|---|---|---|
| Profondità | più o meno passaggi | FT8, FT4, MSK144 (decoder WSJT-X), Q65, JT65, JT9, JT4, FST4 | pulsante Decoder | solo scritta in basso | no | no | Decodifica: Veloce, Normale, Profondo | no | Profondo (`NDepth`=3) |
| Motore sensibile | riprova i segnali persi, righe «?» | FT8 multithread, FT4 | pulsante Decoder | no | no | no | **manca** | no | spento (`NBM/SensitiveEngine`) |
| Fase tardiva | terza lettura dello stesso audio, righe (L) | FT8, FT4 | no | no | no | no | Decodifica | no | acceso (`NBM/Late/On`) |
| AP storico | aiuto dai nominativi già sentiti | FT8 | pulsante Decoder | no | no | no | Decodifica | no | acceso (`NBM/ApHistory`) |
| Filtro a priori | trattiene le AP deboli finché non sono confermate | righe AP; sopra 50 MHz solo a scelta | no | no | no | no | Strumenti › Prove e confronti › Benchmark a priori | no | acceso, −22 dB (`NBM/ApFilter/*`) |
| Riduci decodifiche false | regole contro le righe false | FT8 | pulsante Decoder | no | no | no | Decodifica | no | spento (`reduceFalseDecodes`) |
| Recupero drift, con massimo | insegue i segnali che scivolano | FT8, da 144 MHz | pulsante Decoder | no | no | no | Decodifica | no | spento, ±5 (`NBM/DriftRecovery`, `NBM/DriftMax`) |
| superldpc, decoder SD | sempre accesi, solo informazione | FT8, FT4 | pulsante Decoder | no | no | no | no | no | sempre |
| 2° decoder FSK441 (N) | secondo motore | FSK441 | display MS | display MS | display MS | display MS | no | Generale | spento (`NBM/Fsk441MotoreN`) |
| Decoder MSK144 | WSJT-X, MSHV o tutti e due | MSK144 | no | no | no | no | Decodifica | no | Automatico (`NBM/Msk144Decoders`) |
| SWL | MSK144: messaggi corti fra altre stazioni | MSK144 | scheda comandi | no | scheda comandi | griglia pulsanti | no | no | spento (`SWL`) |
| Adatta il decoder al PC | alleggerisce se il PC non ce la fa | dal vivo | no | no | no | no | Decodifica › Potenza del PC | no | acceso (`NBM/AdaptDecodeLoad`) |
| Riduzione dei candidati | meno candidati | FT8 | no | no | no | «CL» | Decodifica › Potenza del PC | no | Automatico (`NBM/CandThin`) |
| Doppio ascolto SDR | secondo ricevitore | con SDR | pulsante Decoder | no | no | no | no, è nella finestra SDR | no | spento (`NBM/Sdr/SameFreq`) |
| Solo dentro il filtro RX della radio | cerca solo dove la radio fa passare il segnale | FT8, FT4, con radio TCI | no | no | no | no | Decodifica | no | spento (`NBM/UseRigRxBw`) |
| Multi FTOL Q65 | segnaposto, non fa niente | nessuno | pulsante Decoder, grigio | no | no | no | no | no | non c'è |

### Pulizia del segnale (cambia l'audio prima del decoder)

| Comando | Cosa fa | Modi | N e K | C | M | J | Menu (barra o ≡) | Di serie |
|---|---|---|---|---|---|---|---|---|
| NB2 con e senza | seconda lettura senza impulsi | FT8, FT4, Q65 | pulsante Decoder | no | no | no | Decodifica | spento (`NBM/NoiseBlanker`) |
| NB2 che risparmia i ping | toglie impulsi sotto 8 ms | MSK144, solo decoder WSJT-X | display MS | display MS | riga sotto il display | display MS | no | spento (`NBM/MsNb`) |
| ZAP portanti | toglie le portanti fisse | MSK144, solo decoder WSJT-X | display MS | display MS | riga sotto il display | display MS | no | spento (`NBM/MsZap`) |
| AGCc | corregge inizio e fine periodo | FT8 | no | no | no | pulsante | Decodifica › Compensazione AGC FT8 | spento (`NBM/AgcCompensation`) |
| Cursore AGC | abbassa l'audio ricevuto, per banda | tutti | riga dei volumi | no | volumi | no | no | 0 dB |
| Noise blanker con % | percentuale di impulsi da togliere | solo FST4 | nascosto; in FST4 senza un posto suo, **da provare** | no | no | no | no | 0 (`Blanker`) |
| No impulsi | scarta gli impulsi corti | FSK441 | display MS | display MS | display MS | display MS | no | acceso (`NBM/Fsk441ScartoImpulsi`) |
| Maschera portanti | nasconde le portanti **solo nel disegno** | cascata | no | no | no | no | Vista › Aspetto › Disegno della cascata | spento (`NBM/CarrierMask`) |

Niente di questo gruppo sta nelle Impostazioni.

### Righe da mostrare (non cambia né audio né decoder)

| Comando | Cosa fa | Modi | N e K | C | M | J | Menu (barra o ≡) | Di serie |
|---|---|---|---|---|---|---|---|---|
| Filtri accesi | DXCC, quadrati, continenti, solo nuovi | tutti; in MSK144 solo DXCC; in FSK441 e JT6M niente | casella | fascia | fascia | pulsante | Strumenti | spento (`NBM/Filter/On`) |
| Finestra Filtri | tutte le regole | come sopra | pulsante Filtri… | clic destro su Filtri | come C | come C | Strumenti | regole vuote |
| BP, Bypass | scavalca parole, territori, già lavorati, LoTW, esclusi e tipi di messaggio | tutti; nei modi MS le righe passano già | casella «BP» | no | «BP» in fondo alla scheda | pulsante «Bypass» | no | spento (`BypassFilters`) |
| CQ/73 | solo CQ e 73 | FT8, FT4, JT65, JT9 | casella | no | scheda, nascosto in MS | no | no | spento (`CQonly`) |
| Solo LoTW | nasconde chi non usa LoTW | non nei modi MS | casella | clic destro su Filtri | come C | come C | no, solo finestra Filtri | spento |
| Nascondi già lavorati | sulla stessa banda | non nei modi MS | casella | clic destro su Filtri | come C | come C | no, solo finestra Filtri | spento (`HideB4`) |
| Lavorato = gruppo di bande | HF insieme, VHF e su insieme | tutti | casella | clic destro su Filtri | come C | come C | Strumenti | spento (`NBM/WorkedByGroup`) |
| Solo nuovi | solo DXCC o quadrati nuovi | non nei modi MS; serve Filtri acceso | finestra Filtri | clic destro su Filtri | come C | come C | no | spento (`NBM/Filter/OnlyNew`) |
| Righe nominativi, locatori, paesi | scorciatoie della finestra Filtri | come Filtri | no | no | no | tre righe, con «Nascondi» | no | vuote |

## 2. Cosa non va oggi

**Doppi, con nomi diversi**
- Profondità: «Fast, Normal, Deep» sul pulsante Decoder e nella scritta in basso, «Veloce, Normale, Profondo» nel menu.
- NB2: tre nomi («Noise blanker NB2 (con e senza)», «Noise blanker doppio», «NB2 (risparmia i ping)») e due impostazioni diverse.
- «Filtro false decodifiche» e «Riduci decodifiche false» sono la stessa cosa. Così anche «BP» e «Bypass», «CL» e «Riduzione dei candidati».
- AGC (cursore dell'audio) e AGCc (correzione FT8) sono cose diverse con nomi quasi uguali.

**Assenti in una vista**
- Motore sensibile: solo nel pulsante Decoder. In compatta, MSHV e JTDX non si accende, se non con la scheda in finestra separata.
- Compatta: niente Bypass, niente CQ/73. JTDX: niente CQ/73.
- Profondità e NB2: in compatta, MSHV e JTDX solo dal menu. ZAP e NB2 dei ping: mai nel menu.

**Visibili dove non fanno niente**
- ZAP e NB2 dei ping restano attivi in FSK441, JT6M, JTMS e ISCAT, ma puliscono solo l'audio MSK144 del decoder WSJT-X.
- Filtri in FSK441 e JT6M: nessuna riga si toglie. Profondità in FSK441 e JT6M: si può scegliere, ma il motore MSHV non la legge.
- AGCc in JTDX si accende anche fuori da FT8. AP storico, drift e motore sensibile lo stesso, nel pulsante Decoder.
- «Multi FTOL Q65»: segnaposto mai riempito.

**Confusioni e difetti**
- **Oggi Bypass non scavalca tutti i filtri**: DXCC, quadrati, continenti e «solo nuovi» restano, quelli li comanda Filtri. Deciso il 15/12 che deve scavalcarli tutti (punto 3).
- **CQ/73 ha lo stesso difetto della voce 405**: la logica guarda se la casella si vede (`nbm::shown (ui->cbCQonly)`,
  `mainwindow.cpp` 4540, 11089, 20750, 20761, 20767). Acceso in normale, in compatta smette di filtrare. In JTDX da provare.
- MSHV a 1024x768: «ZAP portanti» e «NB2 (risparmia i ping)» toccano i bordi e «Livello» è tagliato (foto v322-finale).
- Manuale, capitolo Filtri: dice che la vista JTDX non ha il pulsante Filtri. C'è.

## 3. Proposta

**Un blocco solo, uguale in tutte le viste.** Otto comandi, sempre in questo ordine:
`Segnale: [Profondo ▾] [NB2] [ZAP] [AGCc]   Righe: [Filtri] [Bypass] [CQ/73] [Altro…]`

- Due forme, scelte dalla larghezza: una riga (circa 630 px) o due righe (circa 310 px).
- Verde = acceso. Grigio = in questo modo non fa niente, col motivo nel fumetto. Grigio con ✓ = acceso ma senza effetto qui.
- Un solo pulsante NB2: in FT8, FT4 e Q65 comanda `NBM/NoiseBlanker`, in MSK144 `NBM/MsNb`. Le due chiavi restano separate.
- «Altro…» apre un pannello con tutto il resto in tre colonne: Decodifica, Pulizia del segnale, Righe da mostrare.
  Il numero accanto, per esempio «Altro (2)», dice quante scelte del pannello sono diverse da quelle di serie.
- Nel pannello e nei menu ogni voce resta cliccabile in ogni modo, come oggi. Accanto c'è scritto dove vale.
- Clic destro su Filtri: lo stesso menu di oggi. Soglia, S Limit, Sked, N e No impulsi restano anche sul display MS.
- Bypass resta «Bypass». Fumetto: «Solo righe: non tocca audio e decoder. Fa passare tutte le righe: nessun filtro
  le nasconde. Accendendolo si spegne Filtri».
- **Bypass e Filtri mai accesi insieme** (IC8TEM, 15/12: «bypass supera tutte le filtrazioni a prescindere»; «non posso attivarli entrambi. se attivo bypass, automaticamente disattivi il pulsante filtri. questo lo armonizzi in tutte le GUI»). Lo stato è unico in tutte le viste, nel pannello e nel menu.

**Dove sta**

| Vista | Posto del blocco | Cosa si libera |
|---|---|---|
| Normale e classica | al posto delle caselle di Opzioni ascolto; colonna chiusa: riga sopra Abilita TX | casella, pulsante Decoder, BP e CQ/73 |
| Compatta | sotto Log QSO, Decodifica, Auto; poi nel riquadro Comandi già approvato | «Filtri» nella fascia in alto |
| MSHV | riga dei pulsanti della griglia 406 | ZAP e NB2 sotto il display, «Filtri» nella fascia |
| JTDX | riga sotto Frequenza RX, sopra Abilita TX | AGCc, Filtri, Bypass: la griglia scende da 8 a 7 righe |

**Come si fa, in breve**
- Una sola azione per opzione. Blocco, pannello, menu e display MS usano la stessa, con lo stesso valore salvato di oggi.
- «Vale in questo modo?» viene da una tabella pura, con test. Mai da «il comando si vede» (`nbm::shown`).
- Niente timer: si aggiorna al clic e al cambio di modo. Il pannello si crea al primo clic, quindi non pesa sull'avvio.
- File nuovi: `widgets/NbmListenBlock.*` (disegno) e `widgets/NbmListenOptions.hpp` (tabella). In `mainwindow_nbmlayout.cpp` solo l'inserimento.

**Un cambio di effetto da sapere**: col blocco, CQ/73 filtra anche in compatta e JTDX. È la correzione del difetto, non una novità voluta.
Può farla già la voce 405, insieme ad Auto Seq.

Un secondo cambio viene dalla decisione del 15/12 e lo fa la voce 399: Bypass scavalca tutti i filtri e spegne Filtri.

## 4. Raccordo e fila

- 399: il pulsante Bypass lo fa lei; il blocco lo prende così com'è.
- 400 e 408: i menu seguono i gruppi di questa proposta, vedi il punto 6.
- 406 e 407: il blocco entra nella griglia come un pezzo unico.
- Posto confermato da IC8TEM il 14/12 («Sì, va bene», riferito dalla sessione generale): 405, 400, 402, 399, **410**, 406, 407. Bozzetto approvato lo stesso giorno.

## 5. Prove quando si farà

- Elenco di questo file confrontato voce per voce: nessuna persa, stesse chiavi, stessi valori di serie.
- Test sui parametri passati al decoder (`ndepth`, `nexp_decode`, `nhint`, `nbm_drift.cfg`, `nbm_sens.cfg`, pulitore MSK144): uguali a prima.
- Viste da 1024x768 a 1803x925, in italiano, inglese e tedesco, nei modi FT8, FT4, MSK144, FSK441, JT6M e Q65. Foto a IC8TEM prima del commit finale.

## 6. Gli stessi gruppi nei menu

Base per le voci 408 e 400. Richiesta di IC8TEM (14/12, riferita dalla sessione generale): «dalla sessione voce 410 deve quindi derivare la materia del riordino dei menu».

Resta la disposizione già confermata per la 400: un solo menu ≡ con Automatismi, File, Vista, Decodifica, Accessori, Strumenti, Profili, Aiuto.
Cambia invece l'interno di **≡ › Decodifica**, che la 400 lasciava com'è. Approvato da IC8TEM insieme al bozzetto:
- due sottomenu nuovi, **Pulizia del segnale** e **Righe da mostrare**, e un terzo, **Meteor scatter**;
- tre voci passano da Strumenti a Decodifica: Filtri accesi, finestra Filtri, Lavorato = gruppo di bande;
- tredici voci che oggi nei menu non ci sono (segnate «nuova»).

Ordine di ≡ › Decodifica, dall'alto. «D» = ≡ › Decodifica. La scorciatoia manca a tutte queste voci e non ne propongo: le combinazioni libere sono poche.

| N. | Codice 408 | Comando | Gruppo | Menu | Nome italiano | Nome inglese | Note |
|---|---|---|---|---|---|---|---|
| 1 | M136 | Modo | nessuno | D › Modo | Modo | Mode | com'è oggi |
| 2 | M158, M159, M160 | Profondità | Decodifica | D | Veloce, Normale, Profondo | Fast, Normal, Deep | com'è oggi, stesso nome anche nel blocco |
| 3 | B51 | Motore sensibile | Decodifica | D | Motore sensibile (sperimentale) | Sensitive engine (experimental) | **nuova** |
| 4 | M231 | Fase tardiva | Decodifica | D | Fase tardiva FT8/FT4 | FT8/FT4 late phase | nome più corto, il resto nel fumetto |
| 5 | M218 | Riduci decodifiche false | Decodifica | D | Riduci decodifiche false | Reduce false decodes | com'è oggi; sparisce «Filtro false decodifiche» |
| 6 | M223 | Recupero drift | Decodifica | D | Recupero drift (da 144 MHz) | Drift recovery (from 144 MHz) | com'è oggi |
| 7 | M224 | Drift massimo | Decodifica | D › Drift massimo cercato | da ±2 a ±6 Hz/s | same | com'è oggi |
| 8 | B52 | Doppio ascolto SDR | Decodifica | D | Doppio ascolto SDR + radio | Dual listening SDR + radio | **nuova**, resta anche nella finestra SDR |
| 9 | M258 | Filtro RX della radio | Decodifica | D | FT8/FT4: decodifica solo dentro il filtro RX della radio | FT8/FT4: decode only inside the radio RX filter | com'è oggi; dice al decoder dove cercare, quindi non è un filtro delle righe; solo radio TCI; spento di serie (`NBM/UseRigRxBw`) |
| 10 | M230 | AP storico | Decodifica | D › AP e media | AP storico | AP history | spostata di un livello |
| 11 | finestra Benchmark | Filtro a priori | Decodifica | D › AP e media | Trattieni le AP deboli non confermate | Hold weak unconfirmed AP decodes | **nuova**; soglia e statistiche restano nel Benchmark a priori |
| 12 | M232-M237 | Decoder MSK144 | Decodifica | D › Meteor scatter | Decoder MSK144 | MSK144 decoders | spostata di un livello |
| 13 | B56 | 2° decoder FSK441 | Decodifica | D › Meteor scatter | FSK441: 2° decoder (N) | FSK441: 2nd decoder (N) | **nuova**, resta sul display MS e in Impostazioni |
| 14 | B57 | SWL | Decodifica | D › Meteor scatter | MSK144: messaggi corti di altri (SWL) | MSK144: short messages of others (SWL) | **nuova**; nome lungo per non confonderla con Vista › Modo SWL |
| 15 | M238 | Riga dei periodi vuoti | Decodifica | D › Meteor scatter | Riga per i periodi senza decodifiche | Line for periods without decodes | spostata di un livello |
| 16 | M211 | Adatta al PC | Decodifica | D › Potenza del PC | Adatta il decoder alla potenza del PC | Adapt the decoder to the PC's power | com'è oggi |
| 17 | M212, B09 | Riduzione candidati | Decodifica | D › Potenza del PC | Riduzione dei candidati FT8 (CL) | FT8 candidate thinning (CL) | aggiunto «CL», il nome della vista JTDX |
| 18 | M222 | NB2 | Pulizia | D › Pulizia del segnale | NB2 con e senza (FT8, FT4, Q65) | NB2 with and without (FT8, FT4, Q65) | nome unico; sparisce «Noise blanker doppio» |
| 19 | B53 | NB2 dei ping | Pulizia | D › Pulizia del segnale | NB2 che risparmia i ping (MSK144) | NB2 that spares the pings (MSK144) | **nuova** |
| 20 | B54 | ZAP | Pulizia | D › Pulizia del segnale | ZAP portanti (MSK144) | ZAP carriers (MSK144) | **nuova** |
| 21 | M219, B08 | AGCc | Pulizia | D › Pulizia del segnale | AGCc, compensazione AGC (FT8) | AGCc, AGC compensation (FT8) | spostata di un livello |
| 22 | B55 | No impulsi | Pulizia | D › Pulizia del segnale | No impulsi (FSK441) | No clicks (FSK441) | **nuova**, resta sul display MS |
| 23 | M307, B21 | Filtri accesi | Righe | D › Righe da mostrare | Filtri accesi | Filters on | da Strumenti |
| 24 | M308 | Finestra Filtri | Righe | D › Righe da mostrare | Finestra Filtri… | Filters window… | da Strumenti |
| 25 | B05, B33 | Bypass | Righe | D › Righe da mostrare | Bypass | Bypass | **nuova**; scavalca tutti i filtri e spegne Filtri (15/12, voce 399) |
| 26 | B32 | CQ/73 | Righe | D › Righe da mostrare | CQ/73 o Solo CQ, come oggi | CQ/73 or CQ only | **nuova** |
| 27 | B20, B27, B26 | Solo nuovi, già lavorati, LoTW | Righe | D › Righe da mostrare | gli stessi nomi del clic destro su Filtri | same | **nuove** (tre), stesse azioni del clic destro su Filtri |
| 28 | M309 | Lavorato = gruppo | Righe | D › Righe da mostrare | Lavorato = gruppo di bande (HF / VHF-up) | Worked = whole band group (HF / VHF-up) | da Strumenti |
| 29 | M201 | Righe FT8 doppie | Righe | D › Righe da mostrare | Nascondi i messaggi duplicati di FT8 | Hide FT8 dupe messages | da Parametri; accesa di serie (`HideFT8Dupes`); il valore arriva anche al decoder, come oggi |

Restano dove sono:
- **D**: Parametri, il resto di AP e media, preset Q65, Q65 Pile-up, massimo JT65, clic sul waterfall, Full Duplex.
- **Solo vista JTDX**: Risp. B4 (B07), Nascondi (B14) e le tre righe nominativi, locatori e paesi (B15). Risp. B4 sceglie a chi rispondere, non cosa mostrare; le altre sono scorciatoie della finestra Filtri.
- **Vista › Aspetto**: Nascondi le portanti fisse. È solo disegno, quindi non entra né nella Pulizia né nel pannello.
- **Fuori dai menu**: cursore AGC (volumi) e noise blanker in % (solo FST4, nel pannello).

Aggiunte dopo l'approvazione (voce 439, 16/12): «Parte rc9 di JTDX» e «WSJT-X b8 in aggiunta» (`NBM/Rc9Engine`, `NBM/B8Extra`, spente di serie, solo FT8), in ≡ › Decodifica subito dopo il Motore sensibile e nella colonna Decodifica del pannello.

La tabella è anche in `NBMODES-build/memoria/voce-410-gruppi-e-menu.md`, per la 408 e la 400.
