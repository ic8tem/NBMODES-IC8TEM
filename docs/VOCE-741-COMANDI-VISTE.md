# Voce 741: comandi che mancano nelle viste (24/12)

IC8TEM: portare nelle viste JTDX, MSHV e compatta i comandi che oggi ci sono solo nella vista normale. Questo è l'elenco
da cui scegliere. **IC8TEM ha scelto: «Sì, tutti e 12» (1-11 e 13).** Fatti il 24/12 in `widgets/mainwindow_v741.cpp`; le tabelle qui
sotto dicono com'era prima.

Come è fatto: il programma aperto in modalità di prova, una vista dopo l'altra a 1900x1000 in FT8 e MSK144, e l'elenco dei
comandi che si vedono davvero (strumento `NBM_INV`, `widgets/NbmViewInventory.cpp`). FT4 non è stato guardato a parte;
Q65, JT65 e JTTY sono spenti di serie e non sono nell'elenco.

- I **menu** sono uguali in tutte e cinque le viste: 467 voci, nessuna differenza. Contano solo i comandi sulla finestra.
- Nella **Vista 1024** si intende col riquadro Comandi aperto (Altro… › Comandi del modo).
- La **MSHV** ha già tutto quello che non sta in un menu.

Segni: ✔ c'è · **manca** = non si raggiunge da nessuna parte in quella vista · menu = solo dal menu.

## 1. Mancano del tutto

| N | Comando della vista normale | Compatta | 1024 | JTDX | MSHV | Proposta |
|---|---|---|---|---|---|---|
| 1 | Ignora (mette il DX nell'elenco esclusi) | ✔ | ✔ | **manca** | ✔ | JTDX: accanto a Stop, dove c'è un posto vuoto |
| 2 | Vol RX | ✔ | **manca** | **manca** | ✔ | JTDX: cursore verticale accanto a Vol TX. 1024: nel riquadro Comandi |
| 3 | AGC (attenuazione RX) | ✔ | ✔ | **manca** | ✔ | JTDX: insieme a Vol RX |
| 4 | F Tol e T/R (MSK144) | ✔ | ✔ | **manca** (solo l'avviso «Attivi e non visibili qui») | ✔ | JTDX: nella riga di Rx Hz, solo nei modi che li usano |
| 5 | RX: periodi (MSK144) | ✔ | ✔ | **manca** | ✔ | JTDX: nella riga di Tx CQ e SWL, solo in MSK144 |
| 6 | Sh, messaggi corti (MSK144) | **manca** | **manca** | **manca** | ✔ | Accanto a F Tol, solo in MSK144 |
| 7 | Ricerca e Aggiungi (nominativo DX) | **manca** | **manca** | ✔ | ✔ | Nel riquadro Comandi, una riga |
| 8 | Watchdog TX, minuti | ✔ | ✔ | solo Impostazioni (in basso si legge «WD:6m») | ✔ | JTDX: clic su «WD:6m» per cambiare i minuti, nessuno spazio in più |

## 2. Ci sono, ma solo nel menu

| N | Comando della vista normale | Compatta | 1024 | JTDX | MSHV | Dove nel menu ☰ | Proposta |
|---|---|---|---|---|---|---|---|
| 9 | ◀▶ TX nel buco libero | menu | menu | menu | ✔ | Strumenti (Ctrl+Maiusc+T) | Compatta, 1024, JTDX: accanto a Tx=Rx |
| 10 | CQ: a chi rispondere | ✔ | ✔ | menu | ✔ | Automatismi | JTDX: tasto destro su AutoTX |
| 11 | Scelta del modo | ✔ | ✔ | menu | ✔ | Decodifica › Modo | JTDX: clic sul nome del modo in basso, come una tendina |
| 12 | Caccia W&P+ | ✔ | ✔ | ✔ (Ricercati) | menu | Automatismi | MSHV: accanto a W&P nella fascia, se c'è posto |
| 13 | ⚙ opzioni della Caccia | menu | menu | menu | menu | Automatismi | Tasto destro sul pulsante della Caccia |
| 14 | Wait and Pounce, Locatori e DXCC | ✔ | menu | ✔ | ✔ | Automatismi | Lasciare nel menu |
| 15 | SWL (MSK144) | menu | menu | ✔ | ✔ | Decodifica › Meteor scatter | Lasciare nel menu |
| 16 | Fox/Hound | menu | menu | ✔ | menu | Automatismi › DXpedition | Lasciare nel menu |
| 17 | Apri spettro, Apri display MS | menu | menu | ✔ | menu | Vista | Lasciare nel menu |
| 18 | EME, Satellite RS-44, Segnala problema | menu | menu | menu | menu | Decodifica › Modo, Strumenti, Aiuto | Lasciare nel menu |

Non sono comandi, quindi non sono in tabella: la scheda Stato, la legenda dei colori e l'orologio NTP in basso, che stanno
solo nella vista normale. Le file dei pulsanti dei modi e delle bande nelle altre viste sono tendine.

## Consiglio

Portare i numeri **da 1 a 8** e, fra quelli del menu, **9, 10, 11 e 13**: quasi tutti finiscono in posti vuoti, in un tasto
destro o nel riquadro Comandi, quindi non tolgono righe alle decodifiche (voce 740). Gli altri si lasciano nel menu.

Ogni comando portato è quello vero o una sua copia che lo segue nei due versi, come deciso per la voce 445.

## Da decidere (IC8TEM)

1. Vanno bene i numeri da 1 a 8, tutti o quali?
2. Vanno bene anche 9, 10, 11 e 13?
