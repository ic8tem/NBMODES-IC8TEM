# Studio JTDX 2.2.160-rc9 (voce 760, 23/12/2026)

Richiesta di IC8TEM: «reverse engineering jtdx 2.2.160 rc9». È solo uno studio, con una misura fatta il 24/12: il programma non è cambiato.

## In breve

- La rc9 **non decodifica meglio di NBMODES**. Nelle prove già fatte ritrova circa il 90% delle nostre righe su 5 WAV.
- Il cuore del decoder FT8 (sincronismo, correzione d'errore, AP, messaggi attesi) ha le stesse costanti del sorgente pubblico.
- Le novità vere sono poche: sottrazione con filtro scelto dall'SNR, riequilibrio degli otto toni, tolta delle portanti
  (già ricostruita nella voce 439) e un filtro dei falsi più severo.
- Il filtro dei falsi **non va copiato**: sul nostro ALL.TXT avrebbe tolto quasi solo stazioni vere.
- Nel decoder FT4 non si vede niente di nuovo.
- **Misura del 24/12**: le due idee della rc9 da provare, copiate così come sono, non convengono. Conviene invece un'idea nostra
  nata da lì: il riequilibrio dei toni come tentativo in più. Vedi «Misura delle prime due idee».

## Che cosa è stato guardato

- `jtdxjt9` della rc9 per Linux, già in Download, letto da una copia. Niente scaricato o installato, niente build.
- Sorgente pubblico FT4 di JTDX, già sul PC. Quello pubblico FT8 non c'è: il confronto FT8 è con `lib/ft8var`, che ne deriva.
- Sul PC ci sono anche `C:\JTDX64\160-rc9` (rc9 per Windows, 7c1f92) e la rc10 (9a4f3c). I loro decoder non sono stati letti.
- Il lavoro precedente (zip «passaggio») e lo studio dell'11/12 su finestre e impostazioni.

## Tabella

Il costo è una stima per un PC con 2 core e 4 GB, non una misura, salvo dove è scritto.

| Funzione | Che cosa fa la rc9 | NBMODES ce l'ha già | Guadagno atteso | Costo CPU e RAM | Rischio | Consiglio |
|---|---|---|---|---|---|---|
| Sottrazione FT8 secondo l'SNR | Sceglie fra sei filtri secondo la forza del segnale (soglie −8 e +2 dB, oppure 13 e 23 dB) | No: un filtro solo (`NFILT1`=4000) | Forse qualche debole accanto ai forti; da misurare | CPU quasi uguale se si tiene la nostra somma scorrevole; RAM minima | Medio: cambia tutte le passate dopo la prima | **1. Provata il 24/12: circa pari, no** |
| Riequilibrio degli otto toni | Corregge già da un rapporto di 1,1 su una copia, e riprova con quella il messaggio atteso (FT8SD) | In parte: solo sopra 1,5 e senza secondo tentativo | Forse qualche risposta attesa in più con filtri radio storti | CPU bassa, solo sui candidati provati; RAM minima | Medio: ogni tentativo in più può dare un falso | **2. Provato il 24/12: com'è nella rc9 no; come tentativo in più sì** |
| Controllo dei nominativi non standard | `chknstdcall` guarda forma e caratteri mentre apre il messaggio | Non trovata una funzione uguale; i CQ di tipo 4 hanno già un controllo | Qualche falso strano in meno | Quasi zero | Nominativi speciali veri scartati | **3. Usarlo solo per segnare la riga, dopo averlo letto tutto** |
| CQ deboli fuori elenco | Toglie il CQ se il nominativo non è in ALLCALL7 e l'SNR è sotto −22, o sotto −20 con DT fuori da −0,8/+1,0 | No; il controllo sul locatore (`lchkcall`) è calcolato ma nei CQ non è usato | Molto piccolo (misura sotto) | Quasi zero | **Alto: toglie stazioni vere** | **4. Mai togliere; al più un «?» se mai sentito prima** |
| Tolta delle portanti | Cerca una portante dentro il segnale e la toglie | Sì, voce 439, spenta | Solo con portanti vere | Già misurato: vedi `DECODIFICA-MODI.md` | Accesa sempre perde: −78/+78 righe e un falso | **5. Lasciarla spenta; riprovarla su WAV con portanti vere** |
| Frequenza fine a 0,5 Hz | Ricerca più fitta | Sì, voce 439, spenta | Negativo: −13/+2 | Più CPU | Perde righe | No |
| Coda delle decodifiche anticipate | Attenua la fine del periodo non ancora ricevuta | Sì, voce 439, spenta | Non dimostrato | Basso | Basso | No |
| Decoder FT4 | Come il pubblico; passa SNR e DT al filtro dei falsi | Provato e scartato (voce 53): 931 vere contro 971 | Nessuno | 129 s contro 47 s | Perde righe | No |
| Livello di rumore e SNR (`getsnr`) | Li calcola e li manda alla finestra | Non confrontato | Nessuna decodifica in più | Basso | Basso | Solo se serve come indicazione |
| SuperFox | Usa il codice di WSJT-X | Sì | Nessuno | – | – | No |
| Fino a 200 messaggi per periodo | Limite più alto | Non confrontato | Solo a banda pienissima | Poca RAM | Basso | No, senza un caso vero |
| Sequenza automatica e caccia al DX | Quasi niente di nuovo rispetto alla 2.2.159 | Le idee utili sono già le voci 250-256, 260 e 261 | Nessuno | – | – | No |

## La misura sul filtro dei falsi

Regola della rc9 applicata alle righe FT8 «CQ nominativo locatore» del nostro ALL.TXT (2-15 dicembre):

| | Con AP (a1) | Senza AP | Totale |
|---|---|---|---|
| CQ deboli che la regola controlla | 1158 | 5473 | 6631 |
| Fuori elenco, quindi tolti | 360 | 1672 | **2032** |
| … già sentiti in un periodo precedente | 325 | 1669 | 1994 |
| … sentiti solo dopo | 26 | 1 | 27 |
| … mai più sentiti (possibili falsi) | 9 | 2 | **11** |

Toglierebbe 2032 righe per eliminare al massimo 11 possibili falsi. Anche salvando chi è già stato sentito, perderebbe 27 righe
probabilmente vere. Un nominativo sentito più volte non è una prova assoluta, ma è un buon indizio.
Limiti: l'ALL.TXT contiene solo le righe già passate dai filtri di NBMODES, e la parte della regola legata al
locatore non si può ricostruire da lì.

## Fatti letti nel binario

- Sottrazione (`0x4bbfd0`): riceve l'SNR e sceglie la finestra del filtro così (L = campioni per lato, FFT 153600):
  - AGCc spento (come di serie da noi): messaggio già decodificato entro 45 Hz → Welch 1350, L=58; sotto 13 dB → cos² 4000, L=78;
    da 13 a 23 dB → HFT70 a cima piatta 5500, L=113; sopra 23 dB → Welch 1350, L=121.
  - AGCc acceso: sopra +2 dB → cos² 3890, L=119; sopra −8 → cos² 3920, L=119; altrimenti cos² 3700, L=105.
  - La correzione ai bordi è una sola per tutti, quella del filtro 4000.
- Toni (`0x433dc1`): somma per tono, confronto col più basso, soglie 1,1 e 1,5. Sopra 1,5 corregge i simboli complessi (con la
  radice del rapporto); i valori s8 restano com'erano. Sopra 1,1 corregge una copia di s8, usata per i messaggi attesi. FT8SD è chiamato due volte
  (`0x457a40`, poi `0x4582d1` se il primo non riesce).
- Falsi (`chkfalse8`, `0x4ebe10`): riceve anche SNR, DT e modo; fa tre volte il controllo descritto in tabella.
- `chknstdcall` (`0x5109a0`): è chiamata da `packjt77`.
- FT4: le differenze nelle costanti sembrano calcoli già fatti dal compilatore; non sono state verificate una per una.

## Ipotesi, da non dare per certe

- Da quale audio la rc9 calcola il livello di rumore per l'SNR della sottrazione. Nella prova è usato il periodo intero.
- La sottrazione secondo l'SNR è nuova rispetto a NBMODES; che manchi anche nella 2.2.159 pubblica non è verificato.

## Prove già fatte, non ripetute oggi

- 5 WAV: rc9 originale 276 righe, NBMODES 293. In comune 264; 11 solo rc9 (da −15 a −21 dB), 28 solo NBMODES.
- Voce 439, parti della rc9 accese in NBMODES: tutte −81/+81 righe; solo portanti −78/+78; solo frequenza fine −13/+2; una falsa,
  «CQ RP7LJR NP02».

## Non guardato

Tabelle dei locatori di `chkgrid` una per una, soglie intere, `chknstdcall` nel dettaglio, decoder della rc10 e di JTDX_contest.

## Misura delle prime due idee (24/12)

Decoder di prova a parte, in `NBMODES-build/bench-rc9-ft8`. Con le prove spente dà le stesse righe del decoder di oggi. «Oggi» è il
decoder principale. «Nuove» e «perse» sono righe rispetto a oggi; «oltre» sono le nuove che non trovano né la fase tardiva
né la tardiva con Bessel. File: 169 di GitHub (`gh`, 4246 righe), `ft8-vere` (1022) e `ft8-banda` (977).

| Modo | ft8-vere | ft8-banda | gh | Oltre (somma) | CPU |
|---|---|---|---|---|---|
| Idea 1, sottrazione rc9 | 0 / −2 | +3 / 0 | +13 / −12 | 10 | +4 % |
| Idea 2, toni come nella rc9 | 0 / 0 | 0 / 0 | 0 / 0 | 0 | 0-3 % |
| 1 e 2 insieme | 0 / −2 | +3 / 0 | +13 / −12 | 10 | – |
| Bessel al posto della metrica di oggi | +10 / −21 | +7 / 0 | +46 / −102 | 0 | – |
| Nostra: toni da 1,1 e Bessel, al posto | +18 / −36 | +10 / −7 | +142 / −118 | 107 | +9-18 % |
| Nostra: toni da 1,1 senza Bessel, al posto | +25 / −21 | +6 / −8 | +159 / −67 | 131 | – |
| **Nostra: toni da 1,1 come tentativo in più (1, 2 e 3 simboli)** | **+21 / 0** | **+6 / 0** | **+110 / −2** | **96** | +27-34 % |
| Come sopra, solo 2 e 3 simboli | +19 / 0 | +6 / 0 | +99 / −3 | 86 | +14-24 % |

Le quattro righe «nostre» sono **un'idea nostra e non della rc9**: la rc9 usa i toni corretti da 1,1 solo per i messaggi attesi.
Guadagno e merito sono del riequilibrio, non di Bessel. Righe nuove con entrambi i nominativi in ALLCALL7, tentativo in più: 16 su 21
in `ft8-vere` e 55 su 110 in `gh`.

**False.** Il tentativo in più non ne aggiunge nessuna dove la verità è nota: rumore (100 file), registrazioni al contrario (40),
`ft8-banda`, 500 file sintetici (qui +8 righe, tutte vere) e 100 giri di prova con nominativo impostato. La fusione con Bessel ne dà una (`fade-20`).
Sulle registrazioni vere la verità non è nota: delle 92 righe «oltre» di `ft8-vere` e `gh`, 59 sono di stazioni sentite alla stessa
frequenza in un altro periodo, 25 di stazioni sentite altrove, 8 senza conferma ma con nominativi e locatori coerenti.

**Con il nominativo impostato (AP).** Nessuna falsa nuova in nessun modo; nei messaggi attesi ce n'è una che esce già oggi.

| Modo | Righe vere nuove, 30 giri «me» | Righe vere nuove, 41 giri «qso» | Messaggi attesi (a9), 40 giri |
|---|---|---|---|
| Idea 1 | 2 a1, 1 normale | 3 a1 | 0 |
| Idea 2 | 0 | 0 | una persa |
| Bessel al posto | 4 a1, 3 normali | 5 a1, 1 a3, 5 normali | 0 |
| Tentativo in più | 6 normali | 1 a3, 8 normali | 0 |

Lo stesso segnale può contare in più giri. Bessel quindi aiuta un poco le righe AP, quasi tutte CQ (a1), ma non i messaggi attesi.
La seconda prova sui messaggi attesi, cioè l'idea 2 com'è nella rc9, non porta niente.

**CPU.** 20 file (10 `ft8-vere`, 10 `ft8-banda`), due giri a modi alternati, un processo per volta, nessuna compilazione in corso all'inizio e alla fine, tempo
migliore dei due. Oggi: 3,36 s e 2,69 s per file. Nella tabella ci sono i due aumenti, `ft8-banda` e `ft8-vere`. Su un PC vecchio non è
stato misurato.

## Raccomandazione

- Idea 1 e idea 2 come nella rc9: **no**.
- Riequilibrio dei toni da 1,1 come tentativo in più: **sì, da proporre**, all'inizio spento di serie. Meglio la forma con
  2 e 3 simboli: 124 righe in più invece di 137, ma con un aumento di CPU più basso, che conta sui PC vecchi. Prima di accenderlo va
  misurato il tempo su un PC con 2 core.
- Le metriche di oggi, la fase tardiva e MSHV restano come sono.
