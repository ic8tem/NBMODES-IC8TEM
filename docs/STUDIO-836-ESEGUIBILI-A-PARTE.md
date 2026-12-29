# Voce 836: altre parti di NBMODES in programmi a parte (studio, 29/12/2026)

IC8TEM: «studia se altre porzioni di codice possano essere esternabili in eseguibili ulteriori, per scendere il peso su cpu gpu ram di
nbmodes quando lavora solo ft8 ft4 in hf».

## In breve
- Il codice degli altri modi (MS, Q65, EME, SDR, MAP65) in FT8 e FT4 pesa pochissimo: sta nel file, ma Windows carica in RAM solo
  le pagine usate. Portarlo fuori non dà un guadagno che si noti.
- Una parte sola conviene: il **motore MSHV della fase tardiva**, che oggi gira dentro la finestra.
- La CPU in FT8 la usa quasi tutta il decoder, che è già un programma a parte: per scendere va reso più leggero (voce 834).

## Misura di oggi
Programma del 29/12 (commit b965ed20f, prima delle voci 821 e 829), senza finestre a video, configurazione vuota, nessun audio, nessun CALL3, 60 s.
È il minimo, non una serata vera. Il PC stava compilando: conta la RAM, la CPU è solo indicativa.

| Parte | Nel file o riservata | In RAM |
|---|---|---|
| Dati propri della finestra (blocchi piccoli e grandi) | 56 MB | 54 MB |
| `nbmodes.exe`, tutto il codice di tutti i modi e le risorse | 113 MB | **13 MB** |
| Librerie Qt (Core, Gui, Widgets, Network) | 20 MB | 10 MB |
| Hamlib | 12 MB | 2,4 MB |
| Totale della finestra | 122 MB impegnati | **112 MB**, di cui 58 solo suoi |
| `nbmodes-decoder.exe` in attesa | 48 MB impegnati | 13 MB |

CPU della finestra a riposo: 0,05 s in 25 s, circa lo 0,2% di un core. 15 thread.

Misure già fatte, con segnali veri (studio 481, i7 limitato a 2 core):
- fase tardiva accesa: **+122 MB impegnati e +40 MB in uso** nella finestra, CPU 7,9% di media con picchi al 94% di un core;
- cascata sulla scheda video: +53 MB in uso (driver); sotto i 6 GB di RAM passa già da sola al processore;
- CALL3 grande: +41 MB in uso.

## Parte per parte
| Parte | In solo FT8/FT4 HF | Portarla fuori? |
|---|---|---|
| Decoder FT8, FT4, Q65, JT65, MSK144 di periodo | già a parte (`nbmodes-decoder.exe`) | fatto |
| Seconda passata della fase tardiva (beta8) | già a parte, parte e finisce a ogni periodo | fatto |
| WSPR, MAP65, QMAP, MSKMAP, ponte ExtIO | già a parte | fatto |
| **Motore MSHV della fase tardiva** | dentro la finestra; una volta creato resta fino alla chiusura | **sì** |
| Decoder MS e display dei ping | si creano solo nei modi MS | no, guadagno quasi zero |
| SDR, KiwiSDR, TCI, HPSDR | le DLL si aprono solo se si sceglie un SDR | no |
| Manuali e altre risorse | circa 62 MB del file, in RAM solo se si aprono | solo per avere un file più piccolo |
| CALL3 | serve anche alla fase tardiva | no: due copie peserebbero di più |
| Cascata, spettro, mappe, tabelle | sono la finestra stessa | no: passare le immagini fra due programmi costa di più |

## La proposta: `nbmodes-mshv.exe`
Il motore MSHV resta acceso come oggi, con le stesse righe, ma in un programma suo che vive finché serve la fase tardiva.
- **Guadagno per la finestra:** fino a circa 120 MB impegnati e 40 in uso, e i picchi di CPU non sono più nel suo processo.
- **Guadagno per il PC:** la memoria torna libera quando si lascia FT8/FT4 o si spegne la fase tardiva; oggi resta occupata. **Mentre
  decodifica il totale non scende**: si sposta, con circa 10 MB in più per il secondo programma [stima].
- **Sicurezza:** se il motore si pianta, la finestra e il QSO vanno avanti. Con NBMODES a 32 bit lo spazio di memoria conta ancora di più.
- **Priorità bassa** per quel programma: su 2 core la finestra e la TX vengono prima.

**Punti deboli.** L'audio del periodo va passato al programma (circa 360 KB, poca cosa); le impostazioni comuni del motore (limite in
Hz, filtro a priori) vanno mandate anche a lui; va gestito il riavvio, i Mac e Linux vanno impacchettati con un file in più, e un
antivirus può rallentarne il primo avvio. Va provato che le righe trovate siano le stesse, una per una.

**Subito, senza programmi nuovi:** liberare il motore quando si lascia FT8/FT4 o si spegne la fase tardiva
(`widgets/mainwindow_late.cpp`, `m_nbmLateMshv`: `release ()` esiste già e qui non è chiamata). Poche righe, da fare nella voce 834.

## Dove potrei sbagliare
- La misura di oggi è a vuoto: con banda piena, log grande e cascata a video i dati propri della finestra crescono (198-251 MB in uso
  nello studio 481). La parte dovuta al codice degli altri modi però non cambia.
- I numeri della fase tardiva sono del 18/12, prima degli alleggerimenti della 1.17.0: vanno rimisurati prima di decidere quanto vale.
- Su un vero PC con Windows 7 e 4 GB non ho misurato niente.
