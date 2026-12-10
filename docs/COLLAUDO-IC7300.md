# Collaudo guidato IC-7300 (HF) — voce 102, solo dalla 1.7.1

Menu **Strumenti › Collaudo guidato IC-7300 (HF)…**. Una finestra a passi per provare NBMODES-IC8TEM con un
Icom IC-7300 collegato col solo cavo USB (CAT e audio), in HF.

## Regola di sicurezza

Il collaudo **non comanda la radio e non trasmette mai**. Non manda comandi CAT, non preme PTT, Accorda o
Abilita TX. Ogni passo che richiede la trasmissione lo dice in un riquadro giallo e nomina il pulsante della
finestra principale che preme l'operatore (Prova PTT, Accorda, Abilita TX). Per i passi in TX: carico fittizio o
antenna accordata, potenza bassa (10 %).

## Come si usa

- A sinistra l'elenco dei passi: ○ da fare, ✔ riuscito, ✘ non riuscito, ↷ saltato; «(TX)» = il passo trasmette.
- A destra: «Cosa fare», «Esito atteso», l'eventuale riquadro TX, una nota facoltativa.
- **Riuscito / Non riuscito / Salta** registrano l'esito con la nota e portano al primo passo ancora da fare.
  Un clic sull'elenco torna a un passo qualsiasi; l'esito si può cambiare.
- Se un passo dipende da uno non riuscito o saltato (per esempio Accorda dal PTT) compare un avviso rosso:
  si può fare lo stesso o saltare.
- Quando tutti i passi hanno un esito il rapporto si salva da solo; «Salva rapporto» lo salva in ogni momento
  (anche a metà). File: `collaudo-IC7300-AAAAMMGG-hhmmss.txt` (ora UTC) nella cartella dei log
  (File › Apri la cartella del log). Contiene versione, data UTC, riepilogo, esito e nota di ogni passo.

## I 16 passi

| N. | Passo | TX |
|---|---|---|
| 1 | CAT via USB: IC-7300 (Hamlib 3073), porta COM, 115200 baud; sulla radio CI-V USB Baud Rate 115200, Echo Back OFF; «Test CAT» verde | — |
| 2 | Lettura della frequenza (20 m): la manopola della radio su 14,074 MHz, la finestra segue | — |
| 3 | Scrittura della frequenza: 40 m e poi 20 m dall'elenco delle bande | — |
| 4 | Modo USB-D (DATA): Impostazioni › Radio › Modo «Data/Pkt» | — |
| 5 | PTT via CAT: «Prova PTT» premuto dall'operatore | Prova PTT |
| 6 | Potenza letta e impostata (voce 47): cursore Potenza accanto a Vol TX, portato a 10 % | — |
| 7 | Livello audio RX: ingresso «USB Audio CODEC», livello 30-60 dB | — |
| 8 | Accorda a bassa potenza su carico fittizio | Accorda |
| 9 | ALC a zero durante Accorda (Vol TX o USB MOD Level) | Accorda |
| 10 | Decodifiche FT8 su 14,074 (F Tol al massimo) | — |
| 11 | DT delle decodifiche fra -0,5 e +0,5 s | — |
| 12 | QSO FT8 completo con Auto Seq | Abilita TX |
| 13 | Watchdog di TX (tempo breve per la prova) | Abilita TX |
| 14 | Tasto destro su Abilita TX: aggancio del nominativo (voce 90) | Abilita TX |
| 15 | Split «Rig» e «Simula» (Fake It), TX sopra 2000 Hz | Accorda |
| 16 | Frequenza dopo il cambio banda: 40 › 20 › 40 m torna su 7.074.00 in USB-D | — |

## Codice

- `widgets/NbmIc7300Checkup.hpp`: logica pura (passi, esiti, dipendenze, rapporto), senza interfaccia.
- `widgets/NbmIc7300CheckupDialog.cpp/.hpp`: la finestra e la voce di menu (una riga in `mainwindow_nbmlayout.cpp`).
- `tests/unit/common/test_nbm_ic7300_checkup.cpp`: QtTest (passi della proposta, TX solo dall'operatore e dopo
  il PTT, esiti e navigazione, dipendenze, rapporto).
- Testi in inglese nel codice, italiano in `translations/wsjtx_it.ts` (contesto `NbmIc7300Checkup`).
- Foto per la documentazione: `NBM_TEST_GUI=1 NBM_IC7300_DEMO=<cartella>` col programma in `--test-mode`:
  apre la finestra, mette esiti finti, salva 4 immagini; nessun comando verso la radio.

## Non verificato

Provato solo in `--test-mode`, senza radio. I testi dei passi (menu dell'IC-7300, livelli attesi) vanno
confermati da IC8TEM con l'IC-7300 vero.
