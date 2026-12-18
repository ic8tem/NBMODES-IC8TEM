# Voce 456: vista JTDX sugli schermi da 15" (studio del 16/12)

IK0NHT, 14/12: «Puoi chiedere a Claude se riesce a fare il layout stile jtdx anche per gli schemi da 15'? Non è tanto per
me ma più in generale ? Ho notato che quando lo apri prima si mette in modalità jtdx poi dice che non ci entra e si sistema
con le finestrelle piccole. Rimane il fatto che ci sono ancora spazi vuoti che si possono ottimizzare per uno schermo da 15».
IC8TEM, 16/12: «commit ik0nht pierluigi».

Base: rel1100 7784e5e3e. Foto in `--test-mode --rig-name=laytest-v456`, Rig=None, righe finte (`NBM_BAND_DEMO`), mai TX.

## Che cosa succede oggi

**Nel codice non c'è nessun passaggio automatico dalla vista JTDX a un'altra vista.** La vista si cambia solo dal menu.
La scritta «non entra: mancano N px» esiste solo dentro Vista › Disposizione finestra, per le voci «banda a tutta altezza»
e «classica», e non cambia niente da sola. Quello che IK0NHT vede è la stessa vista JTDX che si stringe:

1. **La finestra del primo avvio è 876x688, non ingrandita** (`widgets/mainwindow.ui`). La JTDX si applica su quella
   finestra: Attività di banda scende a 280 px e le decodifiche sono tagliate («CQ W1A…»), «Genera messaggi standard»
   diventa «Msg std», W&P e DXCC… scendono sotto i pulsanti, i filtri vanno su una riga. Sono le «finestrelle piccole».
   Foto: ![apertura](bozzetti/voce-456/oggi-apertura-876x688.png)
2. **Il riquadro rosso** (collaudo dopo un aggiornamento, o un avviso) occupa 95 px e alza il minimo della finestra:
   646 px col carattere piccolo, 784 col carattere grande (a 1366x768 la finestra esce dallo schermo).
   ![avviso](bozzetti/voce-456/oggi-avviso-1366x697.png)
3. La causa del «dice che non ci entra» non è provata: con quel testo il programma non ha nessuna scritta. Servirebbe una
   foto o il registro di IK0NHT.

Le soglie che la vista usa (`widgets/mainwindow_nbmlayout.cpp`):

| Cosa | Misura | Dove va |
|---|---|---|
| schermo «piccolo» (`nbm::isSmallScreen`) | schermo sotto 1600 di larghezza o 900 di altezza | carattere MS Shell Dlg 2 a 10, pulsanti sottili |
| filtri nominativi/locatori/paesi (`nbmJtdxLow`) | finestra sotto 800 px di altezza | su una riga invece di tre |
| W&P e DXCC… | la riga di «Genera messaggi» non ha posto (12 px di margine) | sotto i pulsanti |
| «Genera messaggi standard» | la riga non ha posto, o Attività di banda non arriva a 55 caratteri | «Msg std» |
| larghezza di Attività di banda (`nbmJtdxBandWidth`) | 49 caratteri, fino a 60 se la colonna destra ci sta | divisore |

## Misure di oggi (righe intere di decodifica)

| Finestra | Attività di banda | Frequenza RX | Note |
|---|---|---|---|
| 1366x697 (1366x768 ingrandita) | 34 | 10 | [foto](bozzetti/voce-456/oggi-1366x697.png) |
| 1366x768 | 39 | 14 | [foto](bozzetti/voce-456/oggi-1366x768.png) |
| 1536x864 (1920x1080 al 125%) | 44 | 15 | [foto](bozzetti/voce-456/oggi-1536x864.png) |
| 1280x720 (1920x1080 al 150%) | 36 | 11 | [foto](bozzetti/voce-456/oggi-1280x720.png) |
| 1803x925 (riferimento, carattere grande) | 46 | 11 | [foto](bozzetti/voce-456/oggi-1803x925.png) |

Comandi che non entrano: nessuno alle quattro misure; alla finestra di avvio (876x688) le decodifiche sono tagliate.

**Spazi vuoti** (1366): la colonna di destra è larga 809 px e serve 550; le tre caselle dei filtri, i pulsanti e i campi
Tx1-Tx6 (400 px per messaggi di 25 caratteri) sono stirati; Frequenza RX è larga il doppio di quello che le serve e alta
solo 10-14 righe, perché i comandi le stanno sopra e sotto; circa 17 px vuoti sopra e 20 sotto i pannelli.

## Bozzetti

Vedi [voce-456-jtdx-15.md](bozzetti/voce-456-jtdx-15.md): **A** (come JTDX vero) e **B** (tre colonne, consigliata).

## Prototipo di B

Compilato con la patch e provato in modalità di prova: tre colonne da 1280x720 in su (col carattere piccolo); a 876x688
e nelle finestre strette resta la vista di oggi; restringendo e riallargando cambia da sola nei due sensi; uscendo dalla
vista i comandi tornano al loro posto (vista normale uguale a quella senza patch) e il rientro funziona. A 1366x697:
34 righe di Attività di banda e 34 di Frequenza RX (oggi 34 e 10). Un revisore ha trovato tre difetti,
corretti: possibile andirivieni fra le due disposizioni, Frequenza RX che ricompariva in Echo/WSPR/QO-100, «Code e
liste» non contata. Provati anche Echo e ritorno in FT8, MSK144, Multi Answer, arrivo dalla compatta e dalla MSHV,
altezze da 640 a 550 px (nessun andirivieni). In MSK144 le tre colonne servono almeno 1536 px. Non provati: WSPR,
QO-100, Fox/Hound, divisore trascinato col mouse, né in aria.

Difetti già presenti nella vista JTDX di oggi, visti durante le prove e non corretti (riprodotti senza la patch):
- **in Echo sparisce tutta la colonna dei comandi** (restano solo le decodifiche);
- con **Multi Answer** accesa a 1366x697 la parte alta dei comandi e Tx6 sono schiacciati.

## Codice

- `widgets/NbmJtdxFit.hpp` (nuovo): `nbm::jtdxfit::plan`, funzione pura per le tre colonne. Restituisce le larghezze di
  Attività di banda, Frequenza RX e comandi, oppure «non ci sta» (resta la vista di oggi). Prova `test_nbm_jtdx_fit`.
- Righe per `widgets/mainwindow_nbmlayout.cpp`: **non committate**, sono in
  `v456-nbmlayout.patch` nella cartella delle note fra sessioni. Entrano dopo la scelta del bozzetto, quando il file
  è libero.
