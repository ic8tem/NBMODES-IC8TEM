# NBMODES-IC8TEM: novità dalla 1.11.0 alla 1.12.0

Elenco per voce di lavoro. Fra parentesi chi l'ha segnalato o chiesto. Le decisioni di IC8TEM sono in `docs/REQUISITI-IC8TEM.md`.

## Viste e finestra
- **Voce 523 (IW2DNI):** tolti i vuoti della vista normale, anche i 140 px a finestra massimizzata.
- **Voce 524:** la scheda Multi Answer si nasconde e riappare da una casella e dal menu.
- **Voce 527 (IT9SVJ):** barra dei secondi con il conto alla rovescia del periodo in tutte le viste.
- **Voce 528 (IK5AEQ):** nuova Vista 1024 (essenziale FT8), costruita sulla compatta: a 1024x768 41 righe di Attività di banda e 26 di Frequenza RX; l'avviso dei comandi nascosti non copre più il pulsante DX.
- **Voce 530 (IT9SVJ):** pulsanti più bassi in tutte le viste (da 33 a 20-23 px), senza testi tagliati.
- **Voci 534, 535 e 536 (IK0NHT):** riquadri non più bianchi col tema scuro; vista JTDX più fedele (tolta la JTDX a due colonne); separatori mossi solo dall'utente; Opzioni ascolto, Volumi e TX con Watchdog vanno a capo nella colonna Stato.
- **Voce 539:** la riga con il numero di decodifiche, il tempo di consegna e la media del DT è di nuovo visibile in tutte le viste (era nascosta già nella 1.11.0).

## Impostazioni
- **Voce 525 (IK2JUG):** server TCI per gli altri programmi, con porta, audio e CAT cambiabili dal menu e dalle Impostazioni; l'errore della destinazione UDP non resta più schiacciato.
- **Voce 531 (IT9SVJ):** linguetta CPU LOAD, con il costo in CPU e RAM di ogni funzione accesa e la vista scelta.

## Modi e decodifica
- **Voce 529 (IZ8EDJ):** CQ selettivi FT8/FT4 in tutte le viste; niente più falsi SuperFox.
- **Voce 541:** codice delle decodifiche a priori corretto: la a2 ora si accende dopo le proprie TX FT8; niente più «a9» senza aiuto AP; la fase tardiva cerca alla frequenza RX vera; le righe ricavate col drift e con aiuto AP escono «aN d» e il filtro a priori le trattiene. «Abilita AP» comanda anche il multithread (scelta A) e alla 1.12.0 si accende una volta per tutti («Sì, accendila»).
- **Voce 544 (IZ5MMT, I2SVA):** JTTY torna come modo sperimentale, con le correzioni della beta11 e della beta13 di WSJT-X (Run/S&P/Chat, nominativi sopra lo spettro, «Tx sul nominativo», CAT).
- **Voce 513 (IW2DNI):** il Tx5 in attesa non torna al Tx1 se il DX manda RR73 a un altro.

## Radio
- **Voce 537 (IK0NHT):** FTD3XX.dll dell'IC-7610 cercata in più cartelle, controllo 32/64 bit, driver negli installatori.
- **Voce 538 (DK5EW):** la Multi Answer torna al CQ subito dopo il 73; il ridimensionamento ridisegna a bordo fermo; con l'IC-9700 che legge il PTT in ritardo si ripete il PTT spento invece di chiudere la radio.

## Stabilità e prestazioni
- **Voce 533 (IK0NHT):** Attività di banda si rimette in fondo se resta ferma; nel registro le righe di vista ferma e ripresa.
- **Voce 542:** file per il decoder riscritti solo quando cambiano (-88%), timer del decoder (-93% a chiamata), cascata senza GPU al movimento del mouse (-97%). Le righe decodificate non cambiano.
- **Voce 543 (IK0LYL):** la «Segnala problema» conteneva 0 righe di registro su tutti i sistemi (ora UTC contro ora locale); sul Mac i file dell'app si trovano col nome nuovo; rapporto di crash su macOS e Linux; App Nap spento; righe di registro per le chiusure via UDP e del decoder.

## Manuale
- **Voce 540:** che cosa vuol dire ogni sigla a priori (a1…a9, «d», «(L)»), in italiano, inglese e 19 lingue; capitolo JTTY (voce 544).

## Da provare in aria
JTTY, Vista 1024, server TCI con altri programmi, IC-7610 via USB, Mac Catalina, linee bianche della cascata col mouse.
