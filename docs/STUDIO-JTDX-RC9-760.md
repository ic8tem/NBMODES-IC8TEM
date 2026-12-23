# Studio JTDX 2.2.160-rc9 (voce 760, 23/12/2026)

Richiesta di IC8TEM: «reverse engineering jtdx 2.2.160 rc9». È solo uno studio: il programma non è cambiato.

## In breve

- La rc9 **non decodifica meglio di NBMODES**. Nelle prove già fatte ritrova circa il 90% delle nostre righe su 5 WAV.
- Il cuore del decoder FT8 (sincronismo, correzione d'errore, AP, messaggi attesi) ha le stesse costanti del sorgente pubblico.
- Le novità vere sono poche: sottrazione con filtro scelto dall'SNR, riequilibrio degli otto toni, tolta delle portanti
  (già ricostruita nella voce 439) e un filtro dei falsi più severo.
- Il filtro dei falsi **non va copiato**: sul nostro ALL.TXT avrebbe tolto quasi solo stazioni vere.
- Nel decoder FT4 non si vede niente di nuovo.

## Che cosa è stato guardato

- `jtdxjt9` della rc9 per Linux, già in Download, letto da una copia. Niente scaricato o installato, niente build.
- Sorgente pubblico FT4 di JTDX, già sul PC. Quello pubblico FT8 non c'è: il confronto FT8 è con `lib/ft8var`, che ne deriva.
- Sul PC ci sono anche `C:\JTDX64\160-rc9` (rc9 per Windows, 7c1f92) e la rc10 (9a4f3c). I loro decoder non sono stati letti.
- Il lavoro precedente (zip «passaggio») e lo studio dell'11/12 su finestre e impostazioni.

## Tabella

Il costo è una stima per un PC con 2 core e 4 GB, non una misura, salvo dove è scritto.

| Funzione | Che cosa fa la rc9 | NBMODES ce l'ha già | Guadagno atteso | Costo CPU e RAM | Rischio | Consiglio |
|---|---|---|---|---|---|---|
| Sottrazione FT8 secondo l'SNR | Sceglie fra sei filtri secondo la forza del segnale (soglie −8 e +2 dB, oppure 13 e 23 dB) | No: un filtro solo (`NFILT1`=4000) | Forse qualche debole accanto ai forti; da misurare | CPU quasi uguale se si tiene la nostra somma scorrevole; RAM minima | Medio: cambia tutte le passate dopo la prima | **1. Provarla, spenta di serie** |
| Riequilibrio degli otto toni | Corregge già da un rapporto di 1,1 su una copia, e riprova con quella il messaggio atteso (FT8SD) | In parte: solo sopra 1,5 e senza secondo tentativo | Forse qualche risposta attesa in più con filtri radio storti | CPU bassa, solo sui candidati provati; RAM minima | Medio: ogni tentativo in più può dare un falso | **2. Provarlo, spento di serie** |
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

- Sottrazione (`0x4bbfd0`): riceve l'SNR e usa sei tabelle di filtro diverse. Un'opzione della finestra cambia il gruppo di soglie.
- Toni (`0x433dc1`): somma per tono, confronto col più basso, soglie 1,1 e 1,5. FT8SD è chiamato due volte
  (`0x457a40`, poi `0x4582d1` se il primo non riesce).
- Falsi (`chkfalse8`, `0x4ebe10`): riceve anche SNR, DT e modo; fa tre volte il controllo descritto in tabella.
- `chknstdcall` (`0x5109a0`): è chiamata da `packjt77`.
- FT4: le differenze nelle costanti sembrano calcoli già fatti dal compilatore; non sono state verificate una per una.

## Ipotesi, da non dare per certe

- Larghezza di ogni filtro della sottrazione: nel codice che li prepara ci sono 3700, 3890, 3920, 4000 e 5500, ma l'abbinamento
  alle soglie non è dimostrato.
- L'opzione che cambia le soglie sembra l'AGC del decoder (AGCc).
- La sottrazione secondo l'SNR è nuova rispetto a NBMODES; che manchi anche nella 2.2.159 pubblica non è verificato.
- I guadagni delle righe 1 e 2 sono attese, non misure.

## Prove già fatte, non ripetute oggi

- 5 WAV: rc9 originale 276 righe, NBMODES 293. In comune 264; 11 solo rc9 (da −15 a −21 dB), 28 solo NBMODES.
- Voce 439, parti della rc9 accese in NBMODES: tutte −81/+81 righe; solo portanti −78/+78; solo frequenza fine −13/+2; una falsa,
  «CQ RP7LJR NP02».

## Non guardato

Tabelle dei locatori di `chkgrid` una per una, soglie intere, `chknstdcall` nel dettaglio, decoder della rc10 e di JTDX_contest.

## Se si va avanti

Prima 1, poi 2, ognuna da sola e spenta di serie. Banco: stessi WAV con e senza, righe perse e guadagnate, falsi, tempo con 2 thread.
Si accende solo se guadagna righe vere senza falsi in più. MSHV resta sempre acceso; Decodium non c'entra.
