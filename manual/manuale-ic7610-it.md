---
title: "NBMODES con l'IC-7610 come SDR, passo per passo"
subtitle: "NBMODES-IC8TEM"
lang: it
toc-title: "Indice"
---

<!-- File ricavato da manuale-it.md con scheda-ic7610.js: non modificarlo a mano -->

Suggerita da Francesco, IK0XBX.


Con questo collegamento **NBMODES riceve direttamente dall'IC-7610 un pezzo intero di banda**, circa 830 kHz sotto e sopra la
frequenza della banda **Main**, invece del solo canale audio. Lo fa dalla porta **[USB 2]**, da solo, senza altri programmi SDR.
La trasmissione resta sulla radio, come sempre.

# Che cosa puoi fare in NBMODES

| Vuoi… | In NBMODES apri | Che cosa ottieni |
|---|---|---|
| sentire molte frequenze insieme | *Strumenti › Ascolto a banda larga HF (SDR)…* | decodifiche FT8, FT4 e FT2 di più canali, mentre lavori sul tuo |
| un secondo canale | *File › Sorgente SDR in ricezione…*, poi il blocco «Altro…» | un'altra frequenza decodificata accanto a quella della radio |
| lavorare coi programmi EME | *Strumenti › MAP65 / QMAP / MSKMAP dall'SDR…* | NBMODES passa loro l'I/Q (sopra i 50 MHz serve un transverter) |

Per il normale FT8 su **una** frequenza non serve: basta l'audio della [USB 1]. La stessa antenna sente le stesse stazioni: nel
registro di un tester, in 40 e 80 metri, le righe lette solo dall'I/Q erano al massimo l'1&nbsp;%. Sui **PC vecchi** (2 core, 4 GB) usa
pochi canali: il doppio ascolto raddoppia circa il lavoro della CPU.

# I due cavi

| Porta della radio | Che cosa passa | Che cosa serve sul PC |
|---|---|---|
| **[USB 1]** | comandi (CAT), PTT e audio | driver CP210x di Icom |
| **[USB 2]** | solo l'I/Q | pacchetto USB I/Q di Icom, porta USB 3, cavo USB 3 corto, senza hub |

Servono tutti e due: la [USB 2] non trasmette e non sostituisce il CAT. Al posto della [USB 1] va bene anche la rete
(**Icom LAN**).

# 32 o 64 bit: che cosa scegliere

Le cose da guardare sono due, e non vanno confuse:

- il **driver** segue **Windows**: `setup64.exe` con Windows a 64 bit, `setup32.exe` con Windows a 32 bit;
- la **DLL** di Icom, `ExtIO_IC7610.dll`, è **a 32 bit** anche su Windows a 64 bit. **Va bene così**: NBMODES a 64 bit la apre
  da solo con il suo programma `nbm-extio32.exe`. Non devi cercare una DLL a 64 bit.

| Il tuo Windows | NBMODES da installare | Pacchetto USB I/Q di Icom |
|---|---|---|
| **64 bit** (di solito) | `…-windows-x64-setup.exe` | `setup64.exe` |
| 64 bit, ma vuoi NBMODES a 32 bit | `…-windows-x86-setup.exe` | `setup64.exe` |
| **32 bit** | `…-windows-x86-setup.exe` | `setup32.exe` |

In tutti e tre i casi in **Sorgente** scegli **IC-7610 (automatico)** e lascia vuoto **File o DLL**: NBMODES trova la DLL da solo.

Per sapere se Windows è a 64 bit: *Impostazioni di Windows › Sistema › Informazioni sul sistema*, riga **Tipo sistema**; in
Windows 7 tasto destro su *Computer › Proprietà*.

> **Che cosa è stato provato.** La prima riga lavora con una IC-7610 vera (Windows 11, NBMODES a 64 bit, DLL a 32 bit): I/Q
> completo per ore. Le altre due sono provate solo con una DLL finta, e su Windows 7 il pacchetto di Icom non è stato provato:
> scrivi a IC8TEM com'è andata.

# Prima di cominciare

1. Usa **NBMODES 1.18.0 o successivo**, che ha la voce **IC-7610 (automatico)**. Le versioni prima della 1.13.0 non aprono la DLL a 32 bit; dalla 1.13.0 alla 1.16.0, cambiando
   banda, NBMODES poteva spostare la radio di 30 kHz.
2. La radio deve avere il **firmware 1.20 o successivo**.
3. Il CAT e l'audio dalla [USB 1] devono già funzionare: in *Impostazioni › Radio* scegli l'IC-7610 e la sua porta COM. Se la
   porta COM non compare, il driver è nella cartella `drivers\icom-cp210x` di NBMODES: `Win10` per Windows 10 e 11, `Win7_81_10` per Windows 7 e 8.1;
   il file finisce in `x64` per Windows a 64 bit, in `x86` per Windows a 32 bit. Con l'audio della [USB 1], sulla radio
   *SET › Connectors › MOD Input › DATA1 MOD* deve stare su **USB**.

# Installare il pacchetto di Icom (una volta sola)

1. Spegni la radio e **stacca il cavo della [USB 2]**: si collega solo dopo.
2. Apri la cartella `drivers\icom-ic7610-usb-iq` dentro la cartella di NBMODES e avvia `setup64.exe` o `setup32.exe`,
   secondo **Windows** (con NBMODES a 64 bit trovi solo `setup64.exe`: è quello giusto).
3. Collega la [USB 2] a una porta USB 3 del PC e accendi la radio.
4. In *Gestione dispositivi*, sotto i controller USB, deve comparire **IC-7610 I/Q OUT Port**.
5. Il pacchetto mette la DLL di Icom, `ExtIO_IC7610.dll`, di solito nella cartella `C:\Program Files (x86)\HDSDR`
   (`C:\Program Files\HDSDR` con Windows a 32 bit). È solo il nome della cartella: **NBMODES non usa HDSDR**, né prima né dopo.
   Lascia la DLL dov'è: ha bisogno dei file che le stanno accanto.

# I passi in NBMODES

Sulla radio scegli la banda **Main** e chiudi gli altri programmi che usano l'I/Q: la [USB 2] ne serve uno per volta. Poi apri
*File › Sorgente SDR in ricezione…* e compila la finestra così:

| Nella finestra di NBMODES | Metti |
|---|---|
| **Sorgente** | **IC-7610 (automatico)** |
| **File o DLL** | lascialo vuoto. Se la DLL è in una cartella insolita, premi **Sfoglia…** e scegli `ExtIO_IC7610.dll` |
| **Offset del transverter (RF − FI)** | 0 in HF e in 50 MHz |
| **Ricevi dall'SDR al posto della scheda audio** | **senza spunta** per la banda larga; **con la spunta** per ricevere dall'I/Q |

Frequenza centrale, campionamento e guadagno non compaiono: li decide la radio. Premi **OK**, tieni acceso **Monitor**, e poi:

- **banda larga** (senza spunta): apri *Strumenti › Ascolto a banda larga HF (SDR)…* e tieni aperta quella finestra. I canali devono
  stare entro circa 830 kHz dalla frequenza della radio: oltre, i segnali possono mancare senza avviso;
- **ricezione dall'I/Q** (con la spunta): NBMODES chiede «Doppio ascolto disponibile». Scegli **Una fonte sola** (consigliato sui PC
  vecchi) oppure **Attiva doppio ascolto** per sentire insieme radio e I/Q in FT8, FT4 e MSK144.

# Che cosa fa «IC-7610 (automatico)»

Le strade per l'I/Q sono due: la DLL di Icom (`ExtIO_IC7610.dll`) e la `FTD3XX.dll` di FTDI. NBMODES prova prima il file che hai
indicato, poi la DLL di Icom nelle cartelle dove si trova di solito, poi la `FTD3XX.dll` con i bit giusti. Se una strada non si apre
passa da solo all'altra, **una per volta**; se non va nessuna delle due si ferma e ti dice la prima cosa da fare. La riga **SDR** del
riquadro **Stato** dice quale usa: «IC-7610 (ExtIO)» o «IC-7610 (FTD3XX)».

- NBMODES **non sposta la radio**: la DLL di Icom si apre dov'è già sintonizzata la banda Main. Per questo serve il CAT: se la radio
  non risponde, quella DLL non viene aperta.
- In trasmissione non si apre niente; se accendi la radio dopo NBMODES, la ricezione parte da sola.
- Se avevi già salvato **DLL ExtIO** o **IC-7610 diretto** e funziona, non devi cambiare niente.

# Controllare che funzioni

- In ricezione, dopo qualche secondo, la riga **SDR** del riquadro **Stato** ha il pallino **verde** e dice «arrivano 1920 kS/s».
- Gira la manopola: il centro deve seguire la radio.
- Se i kS/s sono molti meno di 1920, controlla cavo e porta USB 3.
- Per chi vuole il dettaglio: con la banda larga o il doppio ascolto il registro `NBMODES-verbose.log` scrive ogni 10 minuti i
  campioni ricevuti; devono essere circa 115 milioni in 60 secondi.

# Se qualcosa non va

| Che cosa vedi | Che cosa fare |
|---|---|
| «questa DLL ExtIO è a 32 bit e NBMODES è a 64 bit» | NBMODES è più vecchio della 1.13.0: aggiornalo |
| «manca il ponte a 32 bit…» o «il ponte a 32 bit… non è partito» | guarda se l'antivirus ha bloccato `nbm-extio32.exe`; reinstalla NBMODES |
| «la DLL ExtIO non risponde» | controlla che la radio sia accesa, il cavo collegato e che nessun altro programma stia usando l'I/Q |
| «Trovata FTD3XX.dll a 32 bit…» con **IC-7610 diretto** e il file `ExtIO_IC7610.dll` | sono due strade mescolate. Dalla 1.18.0 NBMODES usa da solo quella giusta; con una versione più vecchia aggiorna, o scegli **DLL ExtIO** |
| «manca il driver dell'IC-7610» | spegni la radio, stacca il cavo [USB 2], avvia il `setup` che il messaggio indica nella cartella `drivers\icom-ic7610-usb-iq`, ricollega |
| «l'IC-7610 è collegato ma non dà il suo I/Q» | un altro programma lo sta usando: chiudilo, poi spegni e riaccendi la radio |
| «la radio non risponde (CAT)…» | controlla *Impostazioni › Radio* e il cavo della [USB 1], poi riapri la sorgente SDR |
| «InitHW: dispositivo non trovato» o «OpenHW: apertura non riuscita» | radio accesa? cavo nella [USB 2] e in una porta USB 3? un altro programma sta usando l'I/Q? |
| «DLL ExtIO non caricata» | la DLL è stata spostata, o le manca un file accanto: ripeti il pacchetto di Icom |
| non trovi `ExtIO_IC7610.dll` | ripeti il pacchetto di Icom |
| **IC-7610 I/Q OUT Port** non compare | stacca il cavo, ripeti il pacchetto giusto per Windows, ricollega |
| riceve ma la frequenza è sbagliata | banda **Main** scelta sulla radio, offset del transverter a 0, CAT collegato |
| la radio si sposta da sola | aggiorna alla 1.17.0 o successiva: ferma la trasmissione, ti avvisa e, se la sposta l'SDR, riporta la radio dov'era |

# L'altra strada: la FTD3XX.dll

La seconda strada non usa la DLL di Icom ma la `FTD3XX.dll` di FTDI, che deve avere **gli stessi bit di NBMODES**: con NBMODES a
64 bit quella a 32 bit messa da Icom non basta. Su **Linux** e **macOS** è l'unica, e in **Sorgente** si chiama **IC-7610 diretto,
porta I/Q [USB 2]**. Finora questa strada, e il passaggio automatico dall'una all'altra, sono stati provati solo con una radio finta. I dettagli sono nel manuale di
NBMODES, capitolo **SDR e ascolto a banda larga**, paragrafo **Sorgenti SDR**; per **MAP65 e QMAP** vedi
**MAP65 / QMAP / MSKMAP dall'SDR**.
