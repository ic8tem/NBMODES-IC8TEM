# Voce 528 — vista essenziale FT8 per 1024x768 (SOLO PROPOSTA)

Richiesta di IC8TEM del 19/12 per il tester IK5AEQ (Luca, FT8 e MSK144): «voglio un bozzetto grafico preciso per
1024x768 con almeno 30 righe di decodifica e l'essenziale per ft8». Nessun codice: si scrive dopo la scelta di IC8TEM.

## Bozzetti

| File | Cosa |
|---|---|
| `NBMODES-build\foto-segnalazioni\v528-bozzetto-A.png` | A, due colonne con Tx1-Tx6 (**consigliata**) |
| `NBMODES-build\foto-segnalazioni\v528-bozzetto-B.png` | B, due colonne con «Ora» e «Poi» al posto di Tx1-Tx6 |
| `NBMODES-build\foto-segnalazioni\v528-bozzetto-C.png` | C, due pannelli alti e comandi in una striscia sotto |
| `...\v528-bozzetto-A-misure.png` (e B, C) | lo stesso, con le zone misurate e la colonna dei numeri |
| `docs/bozzetti/V528-1024-proposta.html` | sorgente: `?v=A`, `?v=B`, `?v=C`, `&misure=1` |
| `NBMODES-build\foto-segnalazioni\v528-oggi-*.png` | le viste di oggi a 1024x768 e a 1024x705 |

I bozzetti sono a scala 1:1 su uno schermo 1024x768:
- barra del titolo di Windows 22 px;
- area del programma 1024x706;
- barra delle applicazioni 40 px (area utile 1024x728).

Le decodifiche sono in Courier New 10 punti, come di serie. Il passo di riga è 15,86 px, misurato sulle foto della
compatta di oggi. Pulsanti e caselle sono del tema «schermi piccoli»: 8 punti, alti 18-20 px.

## Oggi a 1024x768 (foto `v528-oggi-*`)

Righe intere visibili. Il primo numero è a 1024x768 interi, il secondo a 1024x705, cioè l'area vera con barra delle
applicazioni e titolo.

| Vista | Attività di banda | Frequenza RX | Caratteri per riga in banda | Dove si perde lo spazio |
|---|---|---|---|---|
| Normale | 11 / 7 | 11 / 7 | 50, poi «…» | Scheda dei comandi alta 430 px, il 60% della finestra: Istanza, Vol RX/AGC, W&P, Watchdog, Tx/Rx/Rapporto, Segnale e Righe. Testata «NBMODES-IC8TEM» 36 px, legenda in basso 50 px. |
| Compatta | 38 / 34 | 5 / 3 | circa 74, intere | Colonna destra: Multi Answer e «Chi mi riceve» 100 px, Segnale/Righe/Comandi 170 px che scorrono, Vol RX e Vol TX 35 px. Frequenza RX schiacciata a 5 righe. |
| JTDX | 38 / 34 | 13 / 10 | 51, poi «…» | Banda larga solo 430 px. Blocco in alto a destra 180 px (Spot, CL Auto, DT, filtri). Comandi in basso 230 px con lo S-meter. |
| MSHV | 29 / 26 | 7 / 6 | 47, poi «…» | Spettro 210 px. Scheda dei comandi 300 px. |

La compatta ha già lo scheletro giusto: banda a tutta altezza a sinistra, a destra Frequenza RX e comandi. Il posto se
lo prendono la Multi Answer, le opzioni di ascolto e i comandi di serie, che non sono «l'essenziale per FT8».

## Le tre varianti (area del programma 1024x706)

In tutte e tre la barra in alto è uguale, alta 30 px più 6 px della barra dei secondi:

| ☰ | Banda | Modo | Frequenza | Orologio UTC | TX 00/30 | Spia audio (barra + dB) | Vol TX | stato radio |
|---|---|---|---|---|---|---|---|---|

La barra dei secondi è quella della voce 527, a tutta larghezza.

| | A (consigliata) | B | C |
|---|---|---|---|
| Disposizione | Banda a sinistra, a tutta altezza (618 px di larghezza). A destra (392 px): Frequenza RX, DX, Tx1-Tx6, pulsanti. | Come A, ma «Ora» (messaggio attuale) e «Poi» (prossimo); Tx1-Tx6 in una tendina | Banda (600 px) e Frequenza RX (410 px) alte uguali; sotto, una striscia di comandi con Tx1-Tx6 in griglia 3x2 |
| Righe in Attività di banda | **39** (74 caratteri: messaggio e paese interi) | **39** (74 caratteri) | **36** (72 caratteri) |
| Righe in Frequenza RX | 26 (46 caratteri) | 32 (46 caratteri) | 36 (48 caratteri) |
| **Totale righe** | **65** | **71** | **72** |
| Barra + secondi | 30 + 6 px | 30 + 6 px | 30 + 6 px |
| Attività di banda | 664 px | 664 px | 608 px |
| Frequenza RX | 456 px | 540 px | 608 px |
| Nominativo DX e Locatore (una riga, con azimut e km) | 26 px | 26 px | nella striscia |
| Tx1-Tx6 / Ora e Poi | 128 px | 43 px | nella striscia |
| Abilita TX, Ferma TX, Monitor / Auto Seq, Log QSO, «Altro…» | 48 px (2 righe) | 48 px (2 righe) | nella striscia |
| Striscia dei comandi | — | — | 52 px (2 righe) |

### Perché consiglio la A

- Ha più righe in Attività di banda (39): la richiesta chiede almeno 30 lì. Le righe sono intere, col paese.
- Tutti i comandi stanno accanto alla Frequenza RX: l'occhio va dal QSO ai pulsanti senza attraversare la finestra.
- Tx1-Tx6 restano in vista. Servono in MSK144, che IK5AEQ usa, dove la sequenza spesso si guida a mano. La B li nasconde
  in una tendina.
- È la compatta di oggi con meno cose dentro: costa meno ed è già provata.
- La C dà più righe in totale. Però Tx1-Tx6 in griglia 3x2 hanno caselle da 146 px, e i nominativi composti fra `< >`
  vengono tagliati. Inoltre i comandi stanno lontani dalla Frequenza RX.

Scartata anche l'idea della banda a tutta larghezza senza Frequenza RX: dà 36 righe, meno della A. Le righe sono lunghe
60-70 caratteri e il pannello ne tiene 124, quindi metà del pannello resterebbe vuota a destra. È il difetto bocciato il
13/12.

## Cosa resta e cosa va nei menu

**Resta in vista:**
- frequenza e banda;
- modo;
- orologio e barra dei secondi;
- TX 00/30;
- Nominativo DX e Locatore, con azimut e km;
- Tx1-Tx6 (A e C) oppure «Ora» e «Poi» (B);
- Abilita TX, Ferma TX, Monitor, Auto Seq, Log QSO;
- Vol TX;
- spia dell'audio;
- stato della radio;
- Attività di banda e Frequenza RX.

**Va nei menu o in finestre a parte:**

| Cosa | Dove |
|---|---|
| Spettro, display MS | «Apri spettro» e «Apri display MS», menu Vista (già esistono come finestre) |
| Schede Stato, Multi Answer, «Chi mi riceve» | pulsante/menu «Stato» (voce 407) e menu Vista |
| Profondo, NB2, ZAP, AGCc, Filtri, Bypass, CQ/73 | menu Decodifica (gruppi della voce 410) |
| Tx Hz/Rx Hz, Blocca Freq Tx, Rapporto, Genera messaggi, Macro, risposta al CQ, Watchdog | tendina «Altro…» accanto a Log QSO e menu Trasmissione |
| Accorda, Decodifica, Cancella, Ignora, Stop | tendina «Altro…» |
| W&P, Caccia W&P+, DXCC, Locatori, Ricerca, Aggiungi | menu Caccia |
| Vol RX, AGC | menu Audio (resta solo Vol TX) |
| Cluster, Istanza, legenda, NTP, «Segnala problema» | menu e barra di stato nascosti in questa vista |

## Come ci si arriva

Consiglio una **vista nuova «1024 (essenziale)»** in Vista › Disposizione finestra, e non la compatta rifatta. Motivi:
- la compatta v4 è approvata (7/12) e la usano altri tester con tutti i comandi;
- la vista nuova usa lo stesso meccanismo della compatta (`nbmApplyCompact`, `nbmApplyCompactSide` in
  `widgets/mainwindow_nbmlayout.cpp`) con un interruttore «essenziale» che nasconde il resto;
- nessun widget nuovo, salvo la riga unica DX/Locatore e la tendina «Altro…»;
- uscendo dalla vista torna tutto com'era.

Al primo avvio su uno schermo alto 768 px o meno, il programma può proporre la vista una volta, senza imporla.

Per la B c'è un pezzo nuovo da scrivere: «Ora» e «Poi» presi dalla sequenza di Auto Seq.

## Costo del lavoro

| | A | B | C |
|---|---|---|---|
| Codice | ~300-400 righe in `mainwindow_nbmlayout.cpp`. Una funzione pura per le altezze delle zone in un `.hpp` suo (come `NbmCompactBarFit.hpp`) con un test: righe ≥ 30 a 1024x706, nessun taglio. Voce di menu e traduzioni. | come A + «Ora/Poi» dalla sequenza (+150 righe, test della sequenza) | come A + striscia nuova a griglia 3x2 (+200 righe) |
| Fatica / rischio | media / basso | media-alta / medio | media / medio |
| Tempo | una sessione (circa mezza giornata con foto e revisione) | una sessione e mezza | una sessione |

Prove previste:
- foto a 1024x768, 1024x705, 1280x720 e 1366x768;
- lingue it, en, de;
- FT8 e MSK144;
- scala di Windows al 100% e al 125%;
- conteggio delle righe e dei «tagliati» nel registro verboso, come nelle voci 322 e 407.

Da fare **dopo la voce 527**: anche lei tocca `widgets/mainwindow_nbmlayout.cpp`.

## Da decidere con IC8TEM

1. Quale variante: A, B o C.
2. Vista nuova «1024» oppure compatta rifatta.
3. In MSK144, la vista deve mostrare anche il display MS (sopra la banda, circa 120 px, con 31 righe invece di 39)
   oppure lo lasciamo in finestra a parte?
