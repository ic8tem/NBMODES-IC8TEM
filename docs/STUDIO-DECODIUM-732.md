# Voce 732 – Confronto fra il codice di Decodium e il nostro (Q65 e altri modi)

Richiesta di IC8TEM (23/12/2026): «apri una sessione per i confronti di listato con decodium, soprattutto per il q65».
È **solo uno studio** per la 1.14: il programma non cambia e la 1.13.0 resta com'è.

## Riassunto per IC8TEM

1. **Dal Q65 di Decodium non c'è niente da prendere.** È la traduzione in C++ del Q65 di WSJT-X di prima della beta 8: nessun metodo nuovo.
2. Misurato: sugli stessi file simulati i due motori leggono 235 periodi su 250 noi e 234 loro, con gli stessi dB. Con la lista dei messaggi attesi noi 14 su 50, loro 6. Nessuna riga falsa.
3. In alcuni punti Decodium è più indietro di noi: lista più corta, niente suggerimenti per il Pile-up, coda del periodo tagliata coi ritardi EME.
4. Per migliorare il Q65 la strada è WSJT-X beta 13 e 14 (**voce 704**), non Decodium.
5. La voce **716** (Bessel) non trova aiuto qui: Decodium usa un modello solo. La **717** (media) da noi è già fatta meglio.
6. **La cosa interessante è nell'FT8**: una ricerca nuova dei segnali deboli, uscita dopo il Decodium che distribuiamo.
7. Gli autori dichiarano 1.702 messaggi su 2.064 contro 1.352, ma solo su segnali simulati. Noi non l'abbiamo misurata.
8. Consiglio di provarla prima con poca fatica, aggiornando Decodium in una copia di prova. Si riscrive da noi solo se i WAV veri danno ragione.
9. Da scartare PrimeSync: gli stessi autori, su 63 periodi veri, trovano **zero** messaggi in più.
10. FT4, FT2, MSK144, JT65: poche cose piccole. La licenza è GPLv3 come la nostra, quindi si può anche copiare, citando gli autori.

## 1. Che cosa ho confrontato

| Deposito | Commit | Versione | Note |
|---|---|---|---|
| `elisir80/Decodium-4.0-Core-Shannon` (9H1SR) | `3a7d77e04` del 22/12 | 1.0.1051 | **il più aggiornato**, usato per lo studio |
| `iu8lmc/Decodium-4.0-Core-Shannon` (IU8LMC) | `3beaf1b1a` del 20/12 | 1.0.1046 | il principale; ramo `ft8-primesync-v19`, `5a1579e72`, versione 1.0.1049 |
| Il Decodium che distribuiamo noi | `94c6f44` del 25/11 | 1.0.1015 | cartella `decodium` e `lib/superldpc` |

- Gli altri depositi trovati (Decodium 3, versione Android, copie di altri) non hanno un Q65 più nuovo.
- **I file Q65 sono identici in tutti e tre i commit.** Perciò misurare il Decodium che abbiamo già vale per il Q65 di oggi.
- **Licenza**: GPL versione 3 in entrambi (file `COPYING`), compatibile con la nostra. Il recupero in frequenza (`FtxFrequencyRecovery.hpp`) contiene parti di MadModem, anch'esso GPLv3. Se si copia del codice si scrive la provenienza in testa al file, in `docs/PROVENIENZA.md` e in Informazioni.
- **Grazie** a Martino Merola IU8LMC e Salvatore Raccampo 9H1SR, che pubblicano il codice, e al gruppo WSJT-X (il Q65 è di K1JT, K9AN e IV3NWV).
- Ho scaricato singoli file, solo per leggerli. Non ho eseguito niente di scaricato: le misure usano il Decodium già distribuito con NBMODES.

Come leggere le prove: **misurato** = l'ho misurato io; **dichiarato** = lo scrivono gli autori; **dedotto** = si vede nel codice, da provare.

## 2. Le righe fra cui scegliere

Percorsi di Decodium: cartella `Detector/`, commit `3a7d77e04`. I nostri: ramo della 1.13.0 (`ec74b4874`).

| N. | Che cosa | Da loro | Da noi | Vantaggio atteso | Prova | CPU e RAM sui PC vecchi | Rischio | Voto |
|---|---|---|---|---|---|---|---|---|
| **1** | **Provare il Decodium nuovo nella fase tardiva**: banco sui nostri WAV, 94c6f44 contro 3a7d77e04. Dice anche se la riga 2 vale la fatica | versione 1.0.1051 | `widgets/mainwindow_late.cpp:351` (lancia già Decodium con `-d 3`, dove la ricerca nuova è accesa) | Oggi Decodium aggiunge lo 0,2% di righe (misurato, voce 601). Quanto ne aggiunge quello nuovo non si sa | dichiarato, solo simulazioni | Da misurare. Su Windows 7 non parte; dove rende meno del 3% si spegne già da solo | basso: è una prova. Serve compilarlo su GitHub | **8** |
| **2** | **FT8: ricerca coerente dei segnali deboli** riscritta nel nostro motore. Segue la fase della portante sui tre gruppi di sincronismo e decide i toni insieme alla correzione d'errore. Gira per ultima, su ciò che resta dopo aver tolto i segnali letti, senza suggerimenti | `FtxFt8Coherent.cpp:1-495`, ricerca `FtxFt8Search.cpp:946`, innesto `FtxFt8Stage4.cpp:9970` | manca; andrebbe in coda a `lib/ft8_engine_kernel.f90`, dopo il recupero della deriva (`:532`) | Più FT8 deboli e stabili. È di Decodium, non di WSJT-X | dichiarato: 1.702 su 2.064 contro 1.352, simulati | Dedotto: circa 2 MB per lo spettro e al massimo 48 tentativi per periodo. Tempo da misurare a 2 core; va spenta se il periodo è in ritardo | medio: righe false, lavoro lungo | **7**, solo se la riga 1 va bene |
| **3** | **superldpc: conti più leggeri** nella ricerca OSD (eliminazione in un ciclo solo, chiavi delle coppie già pronte) | `superldpc/osd_fast.hpp:498` e `:625` | `lib/superldpc/osd_fast.hpp:498` e `:577` | Stesse righe con meno CPU. Oggi superldpc pesa: 191,9 s contro 149,9 s senza (misurato il 22/12) | dedotto, guadagno ignoto | RAM uguale. Una parte serve solo alle CPU con AVX2, quindi non alle più vecchie | basso: si controlla che le righe siano identiche | **5** |
| **4** | **FT4: recupero dei segnali che slittano in frequenza**, come abbiamo già in FT8 | `FT4DecodeWorker.cpp:1396`, `FtxFrequencyRecovery.hpp:83` | solo FT8: `lib/ft8_decode.f90:571`; in `lib/ft4_decode.f90` manca | Utile dai 144 MHz in su, solo vicino alla frequenza RX | dedotto | Loro si fermano a 1,8 s in tutto; gira solo se vicino alla RX non si è letto niente | basso | **4** |
| **5** | **FT8: togliere un segnale forte anche quando il tempo migliore è al bordo**. Noi in quel caso non lo togliamo; loro provano i due estremi e lo tolgono se l'energia cala almeno del 10% | `FtxSubtract.cpp:820` | `lib/ft8/subtractft8.f90:57`, `lib/ft8var/subtractft8var.f90:57` | Qualche segnale in più sotto uno forte | dedotto | una sottrazione in più, solo in quei casi | medio: togliere male rovina i vicini | **4** |
| **6** | **FT8: secondo giro fra toni e correzione d'errore** (BICM-ID). C'è già nel Decodium che distribuiamo, non nel nostro motore | `FtxFt8Stage4.cpp:600-665` | manca | Qualche decodifica debole in più | dichiarato: 4.090 contro 3.842, simulati | **caro**: loro +26% di tempo sui periodi pieni di segnali deboli | medio | **3** |
| **7** | **EME: il Doppler si ferma da solo se giri la manopola** | `src/services/Q65DopplerTracker.cpp:78-90` | `widgets/mainwindow.cpp:18526`: si tiene premuto CTRL | Comodità | dedotto | nessuno | medio: tocca il CAT, da provare con le radio vere | **3** |
| **8** | **Q65: interruttore per il filtro dei disturbi fissi** (ZAP) | `FtxQ65Decoder.cpp:288` | sempre acceso, `lib/qra/q65/q65.f90:1408` | Quasi nessuno: il filtro potrebbe cancellare solo messaggi con un tono ripetuto oltre 15 volte. Su 200 messaggi provati ce n'è uno, «000000000000000000»; gli altri arrivano a 12 | misurato | nessuno | basso | **1** |
| **9** | **Q65: fermare la decodifica quando si cambia modo** | `Q65DecodeCancellation.hpp` | una decodifica partita arriva in fondo | Poco: sul PC di sviluppo un periodo costa in media al massimo 3,6 s di CPU; su un PC vecchio di più | misurato il tempo, dedotto il resto | nessuno | medio | **1** |

## 3. Q65, pezzo per pezzo

### Che cosa è uguale

Sono uguali alla beta 8, e quindi vengono **da WSJT-X e non da Decodium**: ricerca del sincronismo a 22 e a 85 simboli, soglia dei candidati (6,0), massimo 20 candidati, soglia della lista (1,10), soglia contro le righe false, larghezze provate, giri della correzione d'errore, suggerimenti AP, filtro dei disturbi e formula dei dB. I file C del codice Q65 sono identici, salvo 7 righe di controlli che **mancano a loro**.

### Che cosa è diverso

| Parte | Decodium | NBMODES | Chi sta meglio |
|---|---|---|---|
| Metrica dei simboli e Doppler | solo modello Lorentziano (`FtxQ65Core.cpp:523`, `:573`) | uguale di serie; in più prove con altri modelli e larghezze unite per i segnali molto allargati | noi. Per la **716** nessun aiuto |
| Coda del periodo | si ferma 1 o 2 s dopo il messaggio (`FtxQ65Decoder.cpp:1160`) | tutto il periodo (`q65.f90:421`, dalla beta 8) | noi, sulla carta, coi ritardi EME. Nella prova a DT 2,6 s: pari, 31 su 40 per tutti e due |
| Lista dei messaggi attesi | 206 (`FtxQ65Support.cpp:21`) | fino a 411, con /P e /R (`q65_set_list.f90:3`) | noi |
| Pile-up | nessun suggerimento apposito | c'è | noi |
| Altre stazioni nel contest | dopo la prima frequenza la lista viene azzerata mentre la si scorre (`FtxQ65Decoder.cpp:1832` e `:1657`) | copia separata | noi. **Difetto dedotto**, da provare |
| Media fra periodi (**717**) | tiene i candidati del periodo, ma non prova le stazioni che si vedono solo nella media | la 717 prova gli uni e le altre | noi, con la 717 |
| Deriva | raddrizza col divisore sbagliato (`FtxQ65Decoder.cpp:1313`) | giusto (`q65.f90:650`, dalla beta 8) | noi |
| Sottomodo F | gestito nella decodifica senza lista, ma il programma arriva solo fino a E | manca una riga: è la **riga 33 della voce 704** | pari |
| dB | formula della beta 8 | corretti con la voce 558 | noi |
| Thread | uno per volta | uno per volta | pari |
| CPU | rifà l'analisi dell'audio per ogni candidato (`FtxQ65Decoder.cpp:1687`) | la tiene pronta (`q65.f90:187`) | noi: da 1,1 a 20 volte meno CPU nelle prove |
| RAM | 45-66 MB di picco | 80-97 MB di picco | loro, nel processo di prova |

### Misure

File simulati con `q65sim`, profondità 3, gli stessi per i due motori, sul PC di sviluppo mentre lavorava anche ad altro: i tempi sono indicativi.

| Prova | Periodi | Noi | Decodium | CPU noi / loro (s) |
|---|---|---|---|---|
| Q65-30A, -24,5 dB | 50 | 49 | 48 | 24,6 / 35,0 |
| Q65-60A, -27,5 dB | 40 | 37 | 37 | 31,8 / 48,7 |
| Q65-60A tipo EME (ritardo 2,6 s), -27 dB | 40 | 31 | 31 | 59,2 / 66,7 |
| Q65-60C, segnale allargato 20 Hz, -23,5 dB | 40 | 38 | 38 | 15,4 / 29,0 |
| Q65-60D, allargato 60 Hz, -21,5 dB | 40 | 40 | 40 | 6,8 / 24,4 |
| Q65-60E, allargato 150 Hz, -19 dB | 40 | 40 | 40 | 10,3 / 48,4 |
| Q65-30B con la lista (DX scritto), -27 dB | 50 | **14** | 6 | 121,9 / 154,5 |
| Q65-60A, 5 stazioni insieme, -24 dB | 12 | 60 su 60 | 60 su 60 | 2,2 / 43,2 |
| Solo rumore (segnale a -60 dB) | 60 | 0 false | 0 false | 213,1 / 231,0 |

- Nelle cinque prove a 60 s con una stazione i due motori hanno letto **gli stessi identici periodi**.
- Le prove D ed E erano troppo facili: tutti e due al 100%, quindi lì non si vede chi è più sensibile.
- Nella prova con la lista gli 8 periodi di differenza sono tutti nostri. Non ho cercato la causa.

Limiti: 40 o 50 file per punto, quindi 2 o 3 file di differenza non vogliono dire niente. Sono segnali simulati, non aria. La media fra periodi, il Pile-up e il contest non sono stati provati. Il primo giro a 60 s è stato buttato: il simulatore dava ai file ore impossibili («0060») e il nostro decoder li rifiutava; rifatto con ore giuste.

## 4. Gli altri modi, in breve

- **FT8**: righe 1, 2, 5 e 6. **PrimeSync** (`Ft8PrimeRetry`) è da scartare: nella loro prova su 63 periodi veri ha aggiunto 0 messaggi in 126 giri (`doc/primesync/primesync-ab-reale-2026-12-22.md`). La configurazione cambiata dopo non è ancora provata su segnali veri, lo scrivono loro.
- **FT4**: riga 4. Il resto dei cambi riguarda i nominativi letti dai vecchi registri.
- **FT2**: molti esperimenti, in buona parte spenti di serie; gli autori non dichiarano un guadagno in aria. Niente da prendere adesso.
- **MSK144**: ho guardato solo le costanti. Durata, passi e numero di medie sono quelli di WSJT-X, e il file non risulta cambiato dopo il commit che abbiamo già.
- **JT65**: dopo quel commit cambia solo una copia dell'audio in meno. Nessuna decodifica nuova.
- **Fase tardiva**: riga 1. Resta la regola di IC8TEM: MSHV non si spegne mai, Decodium sì se non contribuisce.
- **SuperLDPC**: riga 3. Le altre aggiunte sono prove per l'FT2, spente di serie.

Non ho riproposto le voci 230-237 né le cose già scartate in `memoria/studio-decodium.md`.

## 5. Ordine consigliato

1. **Riga 1**, da sola: è una misura e decide la riga 2.
2. **Riga 3**, se si vuole alleggerire il decoder.
3. **Riga 2**, solo se la 1 trova righe vere in più sui WAV registrati. Le righe 4 e 5 possono aspettare.
4. Per il Q65: le righe Q65 della voce 704, già ordinate in quello studio.

## 6. Prove della voce 734 (23/12)

40 registrazioni FT8 vere del 10/12 (`banco-registrazioni/ft8`) e 40 periodi di solo rumore. Programmi limitati a 2 core. Il PC stava anche compilando: i tempi sono indicativi, le righe no. «Sospetta» = ha un nominativo mai visto prima nei registri né negli elenchi.

### Riga 1: il Decodium di oggi, in attesa di quello nuovo

| Programma | Righe | In più del motore principale (1.102) | Che non trova nessun altro | False sul rumore | CPU per periodo | RAM di picco |
|---|---|---|---|---|---|---|
| beta8, fase tardiva | 995 | 33 | 14 | non provato | 3,4 s | 32 MB |
| MSHV, fase tardiva | 754 | 4 | 4 | 0 | 0,9 s | 51 MB |
| Decodium di oggi (94c6f44) | 1.008 | 44 | **25** (1 sospetta) | 0 | **10,6 s** | 98 MB |
| Decodium nuovo (3a7d77e) | da misurare | | | | | |

- Motore, beta8 e MSHV insieme fanno 1.137 righe. Decodium di oggi ne aggiunge 25, il 2,2%: è il numero che quello nuovo deve battere. La voce 601 misurava lo 0,2% in un altro modo, quindi i due valori non si confrontano.
- In uno dei 40 periodi di rumore il Decodium di oggi è uscito con un errore di memoria (0xC0000374). In tutti e 40 aveva già scritto la riga di fine decodifica.
- Windows 7: nemmeno il Decodium nuovo ci può girare, usa Qt6. CPU senza AVX2: nei sorgenti c'è il ramo SSE2; da provare.
- La compilazione è pronta in `.github/workflows/prova-decodium-734.yml`: versione di oggi e nuova, stesso compilatore. Non è ancora stata eseguita.

### Riga 3: superldpc più leggero

| Versione | CPU del decoder, due periodi, un filo | Messaggi sui 40 WAV |
|---|---|---|
| di oggi | 19,47 e 19,36 miliardi di cicli | 1.105 |
| con i conti di Decodium | 19,47 e 19,05 (da 0 a -1,6%) | identici |
| **con i conti di Decodium e il nucleo a 8 corsie** | **18,35 e 18,01 (-6% e -7%)** | identici |
| superldpc spento | 16,52 e 15,66 | non confrontati sui 40 |

- I conti di Decodium da soli rendono poco. Il guadagno viene da una cosa trovata provando: sulle CPU con AVX2 il nucleo lavora su 16 parole alla volta, ma il nostro decoder gliene passa una sola. Quello a 8 corsie, che usiamo già sulle CPU senza AVX2, qui è più veloce.
- La parte di CPU dovuta a superldpc scende di circa il 37%. Su 1.500 parole simulate i risultati sono identici bit per bit, anche nel ramo SSE2.
- Sulle CPU senza AVX2 il nucleo è già quello giusto: lì restano solo i conti di Decodium, da 0 a -2%.
- La modifica è piccola: `osd_fast.hpp`, una condizione in `minsum_avx2.hpp` e una definizione in `CMakeLists.txt`. **Non è applicata**: la prova è in `NBMODES-build/bench-v734/riga3.patch`. I conti vengono da Decodium 1.0.1051 (GPLv3, compatibile): se si applica, va aggiunto il ringraziamento.

Strumenti e uscite per rifare il confronto: `NBMODES-build/bench-v734`.
