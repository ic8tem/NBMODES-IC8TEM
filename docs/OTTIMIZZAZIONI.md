# Ottimizzazioni di CPU, GPU e RAM

**Italiano** · [English](OPTIMIZATIONS.md)

NBMODES-IC8TEM è pensato anche per PC vecchi: Windows 7, 4 GB di RAM, 2 core. Queste sono le ottimizzazioni misurate dalla 1.9.0 alla 1.19.0.

## CPU

| Versione | Cosa | Prima → dopo |
|---|---|---|
| 1.9.0 | MSK144 a riposo col display MS | 20,8 → 7,9% di un core |
| 1.9.0 | JT6M con audio vero | 111 → 9,7% di un core |
| 1.10.0 | Finestra a riposo | 1,9 → 1,65% di un core |
| 1.10.0 | Finestra in FT8 con audio | 8,3 → 8,0% di un core |
| 1.11.0 | Avvio con un CALL3.TXT da 1,3 milioni di righe | 18,4 → 5,2 s di CPU |
| 1.12.0 | File per il decoder, riscritti solo se cambiano | −88% del tempo |
| 1.12.0 | Timer del decoder | −93% a chiamata |
| 1.13.0 | Motore MSHV in FT8, stesse righe trovate | 55,0 → 38,2 s (−31%) |
| 1.13.0 | Decodium spento da solo se non contribuisce (tolto nella 1.14.0) | −95% del suo tempo, 0,2% di righe perse |
| 1.13.0 | Riga nuova con Attività di banda piena | 8,8 → 0,9 ms |
| 1.13.0 | Avvio del programma | 20,4 → 15,6 s di CPU |
| 1.14.0 | Decoder FT8 con 2 thread, stesse righe trovate | 4,78 → 1,88 s (−61%) |
| 1.17.0 | Preparazione del motore MSHV, con la finestra ferma | 405 → 9 ms |
| 1.17.0 | Motore MSHV in FT8, stesse righe trovate | −3,7% di CPU |
| 1.17.0 | Decoder FT8 a un thread, stesse righe trovate | −1,4% di CPU |
| 1.18.0 | Salvataggio di CALL3.TXT ogni ora (1,3 milioni di righe) | 3,5-3,9 → 0,28 s |
| 1.18.0 | Misure della scheda comandi, prima rifatte a ogni inizio e fine TX | circa 93 ms → fatte una volta e ricordate |
| 1.19.0 | Decoder FT4, stesse righe trovate | circa −45% di CPU |
| 1.19.0 | MSHV nella fase tardiva dell'FT8, righe identiche su 80 periodi | −20% di tempo |
| 1.19.0 | Registro dettagliato, scritture su disco in circa 15 s | 125 → 9 |

## GPU e cascata

| Versione | Cosa | Prima → dopo |
|---|---|---|
| 1.9.0 | Sotto i 6 GB di RAM la cascata passa al processore | la scheda video non serve più |
| 1.11.0 | Scheda video riconosciuta all'avvio | 0,7-0,9 s → 12-14 ms |
| 1.11.0 | Driver della scheda video che perde memoria (caso studio) | la cascata passa da sola al processore |
| 1.12.0 | Mouse sulla cascata disegnata dal processore | circa 1,5 → 0,04 ms (−97%) |
| 1.13.0 | Ridisegno intero della cascata | 440-960 → 63 ms |
| 1.17.0 | Riga nuova della cascata disegnata dal processore | 1,00 → 0,48 ms (−52%) |

## RAM

| Versione | Cosa | Prima → dopo |
|---|---|---|
| 1.9.0 | MSK144 e JT6M | circa −63 MB |
| 1.10.0 | Nominativi della fase tardiva | circa −120 MB |
| 1.10.0 | Informazioni sul nominativo con 50.000 QSO | 26 → meno di 1 MB |
| 1.11.0 | Finestra in FT8 (impegnata) | 336 → 257 MB |
| 1.11.0 | Righe nei pannelli sui PC da 4 GB | 5000 → 2000 righe |
| 1.13.0 | Decoder in attesa (impegnata) | 139 → 47 MB |
| 1.13.0 | Decoder mentre lavora in FT8 (impegnata) | 257 → 163 MB |
| 1.13.0 | Finestra dopo la prima TX (impegnata) | 221,7 → 170,4 MB |
| 1.13.0 | Aggiornamento di CALL3.TXT, picco | 611 → 187 MB |
| 1.17.0 | Decoder della fase tardiva in FT8 (impegnata) | 101 → 60 MB |
| 1.17.0 | Motore MSHV in FT8 (impegnata) | 166 → 158 MB |
| 1.18.0 | Fase tardiva, 5 minuti dopo aver lasciato FT8 e FT4 (impegnata) | 243 → 190 MB |
| 1.19.0 | Motori MSHV, su tutto il programma (impegnata) | 71-78 MB in meno |

**Caso studio.** PC Windows con processore a 4 core, 8 GB di RAM e grafica integrata Intel UHD Graphics, in FT8. Con la cascata disegnata dalla scheda video il driver perdeva circa 35 MB di memoria a periodo, fino a 5,8 GB impegnati. Lo stesso disegno, su un PC con Intel HD 630, resta stabile. Dalla 1.11.0 NBMODES misura quanto in fretta cresce la memoria: se cresce troppo passa la cascata al processore e, in Automatico, se lo ricorda per 7 giorni.

**Come leggere la tabella**

- **Le righe non si sommano.** Ognuna è una prova a sé, in condizioni diverse.
- **Nella 1.17.0 conta il pezzo, non il totale.** Il programma intero, su 20 periodi FT8 da file, va come prima: 33 s di decodifica e 139 MB impegnati dalla finestra, con le stesse 479 righe. I guadagni della tabella riguardano la cascata e la fase tardiva, misurate da sole.
- **Nella 1.18.0 la finestra a riposo va come nella 1.17.0**: 3,8 s di CPU per l'avvio e circa 123 MB impegnati, su due processori. Il decoder FT8, su 70 periodi, usa la stessa CPU (86 s) e trova 2013 righe invece di 2003, senza perderne nessuna.
- **Nella 1.19.0 la fase tardiva dell'FT8 cerca di più sui PC veloci** (da 4 thread in su): costa circa il 18% di CPU in più in quella fase, per le righe deboli che aggiunge. Sui PC a 2 core i passaggi più pesanti non partono.
- **Memoria impegnata** è quella che il sistema riserva al programma. Dove è scritto «impegnata», la RAM davvero in uso è rimasta quasi uguale.
- **PC di prova.** Le misure sono fatte su un Intel i7-7700, spesso limitato a 2 core e carico di altri lavori: conta il rapporto fra prima e dopo, non il numero in sé. Su un vero PC con Windows 7 e 4 GB non sono ancora state fatte.
- **Un costo in più.** Dalla 1.11.0 si decodifica fino a 4000 Hz, con circa l'11% di CPU in più in FT8. Se il PC non ce la fa, NBMODES torna da solo a 3000 Hz.
- **Decodium**: dalla 1.14.0 non è più usato in FT8 e FT4.
