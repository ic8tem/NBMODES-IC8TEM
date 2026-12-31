# Voci 889-896, 918 e 920: seguito di FT8 e FT4

31 dicembre 2026, per la 1.19. Misure sul PC di sviluppo (8 thread), decoder principale con 2 thread salvo dove è scritto.
Registrazioni: 20 m veri (gruppi `20m-2` e `20m-4`), non pubblicate; FT4 simulato con risposta nota. Niente è stato provato in aria né
guardato a video.

«Credibile»: la stessa stazione si sente entro 10 Hz e 10 minuti in un altro periodo. Le altre sono «dubbie»: né vere né false.

## Voce 893: in QSO prima la zona RX

Con un DX nella casella il decoder multithread mette in testa alla lista i segnali entro 10 Hz dalla frequenza RX, preceduti dai vicini
più forti entro 60 Hz (se restano nell'audio la riga del DX può uscire peggiore). Poi il giro è quello di sempre. La riga letta in
anticipo esce subito. Banco: `tools/banco893/tempi.js`, periodi veri, RX a 6 Hz dal DX.

| Gruppo | Riga del DX, mediana prima | dopo | 90% prima | dopo |
|---|---|---|---|---|
| 20m-4 | 34 ms | 31 ms | 354 ms | 324 ms |
| 20m-2 | 93 ms | 34 ms | 282 ms | 315 ms |

«Prima» è su 14 periodi per gruppo, «dopo» su 30. Sui 28 in comune: 0 righe perse, 0 nuove. Il guadagno è di decine di millisecondi: la
riga del DX era già fra le prime. Test: `test_ft8_rx_zone_first`.

## Voce 892: file WAV, risultato sempre uguale

Il decoder è sempre acceso e ricorda periodi e nominativi: lo stesso file, aperto due volte o dopo un ascolto diverso, dava righe diverse.
Ora un file parte da memoria vuota, a meno che segua quello di prima (entro 60 s, stesso modo, stessa data o passaggio della
mezzanotte). I nominativi dell'ascolto si mettono da parte e tornano alla prima decodifica in aria. Test: `test_nbm_wav_repeat`.

Limiti:

- un file da solo e lo stesso file dentro una serie possono dare righe diverse: la serie ha la memoria;
- un nominativo composto noto solo dall'ascolto in aria resta `<...>`;
- il risultato è uguale a parità di impostazioni e di numero di thread;
- dopo aver aperto un file, in aria storia dei periodi e DT medio ripartono da zero.

## Voce 894: MSHV più leggero

**Saltare i segnali già letti: provato e scartato.** Togliendo prima i segnali letti dal decoder principale, su 80 periodi MSHV costa il
12-17% di CPU in meno e trova più righe oltre al principale (da 60 a 85), ma ne perde 16 di oggi. La regola è «senza perdere righe».
Resta una possibilità, se IC8TEM accetta lo scambio.

**Quello che è entrato.** Per togliere un segnale letto MSHV lo filtrava con due trasformate da 180000 punti. La finestra è un cos²: la stessa
somma si fa scorrere un campione alla volta (`nbm_sliding_lowpass.h`). Il conto è lo stesso, le righe pure.

| | Periodi | Righe prima e dopo | Tempo prima | dopo |
|---|---|---|---|---|
| FT8, 20m-4 | 40 | 1482, identiche | 54,8 s | 42,9 s (−22%) |
| FT8, 20m-2 | 40 | 1435, identiche | 53,6 s | 43,1 s (−20%) |
| FT4 | 90 | 237, identiche | 14,7 s | 14,5 s (−1%) |

Il tempo è quello di parete. La CPU totale del banco cala meno (−2,5% in FT8), perché comprende anche i thread che girano a vuoto in attesa.
Non misurato su un PC a 2 core. Test: `test_nbm_sliding_lowpass` (confronto col conto diretto), `test_nbm_mshv_threads`.

## Voce 895: dB uguali a WSJT-X

Il multithread (da JTDX) aveva un suo conto. Ora il numero mostrato è `10·log10(segnale/rumore/3e6 − 1) − 27`, minimo −25, col rumore stimato
come in WSJT-X. Dentro il decoder il vecchio valore resta dov'era usato: le scelte non cambiano. Differenza media rispetto a WSJT-X, 80 periodi:

| dB di WSJT-X | −25 | −20 | −15 | −10 | −5 | 0 | +5 | +10 | +15 | +20 | +25 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| prima | +6,2 | +3,7 | +1,5 | −0,7 | −3,1 | −6,4 | −9,1 | −13,5 | −17,8 | −19,8 | −22,7 |
| dopo | 0,0 | −0,4 | −0,5 | −0,6 | −0,5 | −0,8 | −0,9 | −0,9 | −1,1 | −1,7 | −2,0 |

Righe: 2056 e 1941, le stesse di prima. CPU +1% e −5%, dentro il rumore della misura. **Effetto da sapere:** i rapporti mandati ai corrispondenti
forti saranno più alti di prima. Test: `test_nbm_ft8_snr`.

**Seguito (31/12, tre difetti trovati da una revisione):**

1. Il calcolo del rumore prendeva memoria nuova a ogni passata: `four2a` tiene un piano per indirizzo e a 2100 ferma il decoder. Ora l'indirizzo è fisso;
   200 chiamate di fila, nessun piano in più.
2. Fuori dalla banda misurata tornavano i dB di prima, senza il minimo. Ora si usa il rumore del punto valido più vicino, minimo −25.
3. Il filtro a priori (soglia di serie −22) tratteneva più righe, perché i dB dei segnali deboli sono scesi. Su 160 periodi, 303 righe a priori del
   multithread sotto la soglia: **31 prima, 99 dopo la 895, 0 ora**. Fra i dB vecchi e nuovi non c'è una corrispondenza fissa: con una soglia di −24 sarebbero
   67. L'unica che garantisce «mai più di prima» è −25, il minimo mostrato. Vale solo per le righe FT8 del multithread e solo con la soglia di serie.
   **Effetto da sapere:** di serie quelle righe non aspettano più conferma, quindi anche le 31 di prima si vedono subito: 29 credibili e 2
   dubbie (`CQ R1BGR KO59`, `EA8DLW G7LFC IO92`). Per trattenere proprio quelle 31 servirebbero al filtro i dB di prima: il decoder li ha, ma al
   programma arriva solo la riga di testo e andrebbe cambiato il suo formato. **Deciso l'1/1/2027, IC8TEM: «No, resta così».** Test: `test_nbm_ap_filter`.

## Voce 920: sicurezza della riga nel fumetto

| Fumetto | Quando |
|---|---|
| sicura | nessun segno: letta per intero dal decoder principale |
| buona | «(L)», oppure una sigla a priori «a1», «a2»… |
| al limite | «?» o «⚠» |

Solo FT8 e FT4. Regola in `widgets/NbmRowConfidence.hpp`, test `test_nbm_row_confidence`.

## Voce 918: FT4, motore sensibile leggero e sempre acceso

Il registro delle prove dice che i segnali recuperati sono sempre il primo o il secondo per sincronismo fra quelli non letti, su 8-25 candidati.
Il motore quindi non cerca più su tutta la banda: riprova i 4 migliori. Inoltre passa per ultimo: prima arrivava avanti ai giri
della voce 814, che quasi tutte quelle righe le leggono da soli, e gliele faceva uscire col «?». Con NB2 acceso il motore passa solo
sull'audio ripulito dagli impulsi, e i nominativi delle sue righe non entrano nella memoria del decoder.

| Prova FT4 | Periodi | Spento: vere (con «?») | Di prima, acceso | Nuovo |
|---|---|---|---|---|
| Banda affollata | 30 | 592 (3) | 593 (12) | 594 (5) |
| Evanescenza, −16 dB | 100 | 42 (2) | 44 (4) | 44 (4) |
| Rumore bianco, −17 dB | 100 | 85 (1) | 85 (1) | 85 (1) |
| Solo rumore | 100 | 0 | non rifatta | 0 |

Righe false: nessuna in tutte le prove. CPU: nessuna differenza misurabile dallo spento. Sono tutte registrazioni simulate. La profondità «Veloce» e «Media» non lo usano. `NBM_SENS=0` lo spegne solo per
le misure. Test: `test_nbm_ft4_sens`.

### Col passaggio dei segnali deboli (voci 861 e 911)

La tabella sopra è senza quel passaggio. Rimisurato il 31/12 col passaggio acceso, stesso programma, motore sensibile spento e acceso:

| Prova FT4 | Periodi | Motore spento: vere | Motore acceso: vere |
|---|---|---|---|
| Banda affollata | 30 | 624 | 626 |
| Rumore bianco, −17 / −18 / −19 / −20 dB | 400 | 99 / 87 / 55 / 16 | uguali |
| Evanescenza, −15 / −16 / −17 / −18 / −19 dB | 500 | 95 / 86 / 58 / 29 / 9 | uguali |
| Solo rumore | 200 | 0 | 0 |

Il motore sensibile aggiunge ormai 2 righe in tutto (1160 contro 1158), solo in banda affollata, tutte e due vere e col «?». Sui segnali
singoli non aggiunge niente: li legge già il passaggio nuovo. Righe false: nessuna. Righe perse: nessuna. CPU: differenza sotto l'1%.
Non provato su registrazioni FT4 vere. Deciso da IC8TEM il 31/12: «Sì, tienilo». Resta sempre acceso.

Il passaggio nuovo gira prima del motore sensibile. Al contrario le sue righe sicure sarebbero uscite col «?», e una riga dubbia avrebbe
coperto la stessa letta bene.

## Voce 890: segnali sovrapposti

Mentre si legge, ogni segnale si toglie dall'audio con quello che si sa in quel momento: inizio arrotondato a 5 ms, e ampiezza stimata mentre i
vicini ci sono ancora. In coda alla fase tardiva ora si riparte dall'audio originale (`lib/ft8/nbm_ft8_clean.f90`):

1. inizio al campione e frequenza corretta con la fase;
2. ampiezza e fase di ogni segnale stimate di nuovo dopo aver tolto gli altri, due giri;
3. sull'audio rimasto un giro normale e la fase seguita (voce 888). Escono solo righe nuove.

Usa il tempo che resta dal secondo concesso alla 888 (PC con almeno 4 thread) e non parte oltre 120 segnali (0,6 MB l'uno). Se il tempo
finisce durante la pulizia si lascia perdere. Una riga prima «al limite» che qui si legge bene esce sicura.

| 20 m, 24 periodi per gruppo | 20m-4: credibili, dubbie, CPU | 20m-2: credibili, dubbie, CPU |
|---|---|---|
| 1 s in tutto (come è adesso) | 0, 0, −4% | 0, 1, −9% |
| 2 s in tutto | 20, 3, +14% | 16, 10, +9% |
| Senza limite (prova) | 31, 5, +23% | 19, 15, +29% |

Percentuali rispetto alla fase tardiva con la 888. Rispetto a quella senza la 888, sul gruppo 20m-4: +16% con 1 s, +37% con 2 s. Righe perse: nessuna.
Le differenze di CPU sotto il 10% sono rumore della misura: il limite è a tempo. Circa metà delle righe nuove le aveva già lette il decoder principale.

Falsi, con 2 s: 40 periodi all'incontrario e 60 di solo rumore, nessuna riga falsa in più.

**Deciso: resta 1 s.** Con 1 s, in banda affollata, il tempo se lo prende tutto la 888. Per avere le righe in più serve portare a 2 il numero in `phaseSeconds`
(`widgets/NbmLateBatch.hpp`), oltre il limite del 25%. La voce 889 rende di più e costa meno: conviene decidere prima quella.

## Voce 896: confronto di notte fra due versioni

    node tools/confronto-notturno/confronto.js -prima vecchio/nbmodes-decoder.exe -dopo nuovo/nbmodes-decoder.exe -uscita cartella

Lavora dalle 0 alle 8 (`-ore`), a priorità bassa, un blocco di 20 periodi alla volta; fuori orario aspetta. Scrive `confronto.md` dopo ogni blocco.
Esce con 1 se si è persa una riga credibile. Le registrazioni si leggono soltanto. Va lanciato a mano.

Giro breve del 31/12, 20 periodi per riga, prima di queste voci e dopo:

| Gruppo | Righe prima | dopo | Perse | CPU |
|---|---|---|---|---|
| 20m-4, principale | 1047 | 1047 | 0 | −3% |
| 20m-4, tardiva | 950 | 950 | 0 | −1% |
| ft4-banda, principale | 401 | 403 | 0 | 0 |
| ft4-banda, tardiva | 401 | 403 | 0 | 0 |

Test: `test_nbm_confronto_notturno` (serve node; dove manca non si registra).

## Voce 889: fase tardiva anche sull'audio ripulito

Oggi la beta8 della fase tardiva legge l'audio originale. Qui si misura che cosa darebbe leggere anche quello che resta dopo il decoder principale
(`NBM_B8ADD=2`, `NBM_B8ADD_SRC=1`). Righe in più rispetto al solo decoder principale, credibili e dubbie, senza MSHV:

| | 20m-4, 40 periodi | 20m-2, 40 periodi | All'incontrario, 40 |
|---|---|---|---|
| Fase tardiva di oggi (con la 888) | 205 e 31 | 150 e 25 | 0 e 3 |
| Solo audio ripulito | 83 e 6 | 74 e 4 | 0 e 0 |
| Tutte e due | 253 e 32 | 190 e 26 | 0 e 3 |
| **In più oltre a oggi** | **47 e 2** | **39 e 2** | **0 e 0** |

CPU: da 2,34 a 3,18 s a periodo (20m-4) e da 2,11 a 2,86 s (20m-2), cioè circa 0,8 s in più. La fase tardiva di oggi ne costa 5,2-5,5: sarebbe circa
il 15% in più di quella.

**Consiglio:** farla, sui PC veloci. Rende più della 890 e costa meno. Da risolvere prima: con `NBM_B8ADD` la lettura gira dentro il decoder principale e
ritarda la decodifica finale (voce 439). Va spostata nel processo tardivo, passandogli l'audio ripulito.

**Dove può essere sbagliato:** una sola banda, una sola mattina; nel totale di oggi manca MSHV, che forse ne legge già qualcuna; «credibile» non vuol dire vera.

### Come è entrata (31/12, IC8TEM: «Sì, mettila», «Sì, solo PC veloci»)

Il multithread, finita la decodifica finale, lascia in `nbm_ft8_clean.raw` (cartella temporanea) quello che resta dell'audio e l'elenco delle righe di questo
periodo e di 30 s prima. Il processo tardivo, finito il lavoro di sempre, ci cerca **solo il seguito dei QSO sentiti 30 s prima** (a7) e dà solo righe nuove.
Solo dal vivo, FT8 multithread, da 4 thread in su, col margine di tempo della 888, con **AP storico** acceso e se 30 s prima la radio era sulla stessa
frequenza. Non in Fox, Hound e SuperFox. Di solito dura 0,2 s, al massimo 1.

**Perché non rilegge tutto.** La prima versione lo faceva: insieme alle voci 888 e 890 portava la CPU della fase tardiva a +33%, oltre il limite del 25%.
Confronto fianco a fianco, 40 periodi:

| | CPU, rispetto a senza 888 | Credibili in più | Dubbie in più |
|---|---|---|---|
| Solo 888 e 890 | +14,4% | | |
| Con la 889, tutto riletto | +33,0% | 21 | 5 |
| **Con la 889, solo il seguito dei QSO** | **+18,8%** | **16** | **1** |

**La a7 è più severa.** Quella di WSJT-X accetta il messaggio migliore anche se spiega male l'audio: con la storia di un'altra ora ne inventava 17 su 120
periodi. Qui passa solo con al massimo 48 bit sbagliati su 174 e almeno 5 toni di sincronismo su 21, oppure 58 e 8.

**Misura finale**, 160 periodi veri di 20 m, un processo per periodo come in aria:

| | |
|---|---|
| CPU in tutto (888 + 890 + 889) | **+18,2%** (solo 888 e 890: +14,3%) |
| Righe credibili in più | **50**, quasi tutte «a7» della 889; 11 le legge già MSHV, ne restano **39** |
| Righe dubbie in più | 1, dell'oscillazione della 888 |
| Righe false in più | 0 su 40 periodi all'incontrario, 0 su altri 40 col mio nominativo, 0 su 60 di rumore |
| Storia di un'altra ora (220 periodi) | 1 riga falsa (`BD4XGP IK4LZH R-35`) e una vera |
| Righe perse | 0 |

Sulle righe perse: la 888 si ferma dopo 1 s di orologio, ogni volta in un punto diverso, e fra due giri uguali qualche riga cambia (qui 7 da una parte e 5
dall'altra, nessuna della lettura di base). Tolto quel limite, su 40 periodi le righe sono identiche, più le a7.

MSHV è stato fatto girare due volte, con le ore spostate, perché le ore finte del suo banco ogni tanto gli fanno saltare la a7.

**Dove può essere sbagliato:** sempre 20 m e una sola mattina; altre build giravano sullo stesso PC, ma le varianti erano affiancate; «credibile» non vuol dire
vera; non provata in aria.

Rifare le misure: `tools/banco888/giro.ps1 -Modo princ -Insieme 1 -Pulito <cartella>`, poi `-Modo tardiva -Pulito <cartella> -Env "NBM_FT8_PHASE=1"`.
