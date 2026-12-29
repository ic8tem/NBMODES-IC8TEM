---
title: "IC-7610 usata come SDR, passo per passo"
subtitle: "NBMODES-IC8TEM"
lang: it
toc-title: "Indice"
---

<!-- File ricavato da manuale-it.md con scheda-ic7610.js: non modificarlo a mano -->

Suggerita da Francesco, IK0XBX.


L'IC-7610 manda al PC un pezzo intero di banda, circa 830 kHz sotto e sopra la frequenza della banda **Main**: si chiama
**I/Q** ed esce dalla porta **[USB 2]**. NBMODES lo usa solo per **ricevere**. La trasmissione resta sempre sulla radio.

# A che cosa serve, e quando no

- **Serve** per l'ascolto a banda larga HF (molti canali FT8 e FT4 insieme) e per il secondo canale.
- **Non serve** per il normale FT8 su una frequenza: basta l'audio della [USB 1]. La stessa radio con la stessa antenna sente
  le stesse stazioni: nel registro di un tester, in 40 e 80 metri, le righe lette solo dall'I/Q erano al massimo l'1&nbsp;%.
- Sui **PC vecchi** (2 core, 4 GB) usa pochi canali: il doppio ascolto raddoppia circa il lavoro della CPU.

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

In tutti e tre i casi in **Sorgente** scegli **DLL ExtIO (a 32 o a 64 bit)** e in **File o DLL** metti `ExtIO_IC7610.dll`.

Per sapere se Windows è a 64 bit: *Impostazioni di Windows › Sistema › Informazioni sul sistema*, riga **Tipo sistema**; in
Windows 7 tasto destro su *Computer › Proprietà*.

> **Che cosa è stato provato.** La prima riga lavora con una IC-7610 vera (Windows 11, NBMODES a 64 bit, DLL a 32 bit): I/Q
> completo per ore. Le altre due sono provate solo con una DLL finta, e su Windows 7 il pacchetto di Icom non è stato provato:
> scrivi a IC8TEM com'è andata.

# Prima di cominciare

1. Usa **NBMODES 1.17.0 o successivo**. Le versioni prima della 1.13.0 non aprono la DLL a 32 bit; dalla 1.13.0 alla 1.16.0, cambiando
   banda, NBMODES poteva spostare la radio di 30 kHz.
2. La radio deve avere il **firmware 1.20 o successivo**.
3. Il CAT e l'audio dalla [USB 1] devono già funzionare: in *Impostazioni › Radio* scegli l'IC-7610 e la sua porta COM. Se la
   porta COM non compare, il driver è nella cartella `drivers\icom-cp210x` di NBMODES: `Win10` per Windows 10 e 11, `Win7_81_10` per Windows 7 e 8.1;
   il file finisce in `x64` per Windows a 64 bit, in `x86` per Windows a 32 bit. Con l'audio della [USB 1], sulla radio
   *SET › Connectors › MOD Input › DATA1 MOD* deve stare su **USB**.

# Installare il pacchetto di Icom (una volta sola)

1. Spegni la radio e **stacca il cavo della [USB 2]**: si collega solo dopo.
2. Apri la cartella `drivers\icom-ic7610-usb-iq` dentro la cartella di NBMODES e avvia `setup64.exe` o `setup32.exe`,
   secondo **Windows** (con NBMODES a 64 bit trovi solo `setup64.exe`: è quello giusto). Lo stesso pacchetto è sul sito di Icom: «USB I/Q Package for HDSDR».
3. Collega la [USB 2] a una porta USB 3 del PC e accendi la radio.
4. In *Gestione dispositivi*, sotto i controller USB, deve comparire **IC-7610 I/Q OUT Port**.
5. Cerca il file `ExtIO_IC7610.dll`. Di solito è in `C:\Program Files (x86)\HDSDR` (`C:\Program Files\HDSDR` con Windows a 32
   bit). Se non c'è, installa HDSDR e ripeti il pacchetto di Icom: la DLL è fatta per quel programma. **Non spostarla e non
   copiarla**: ha bisogno dei file che le stanno accanto.

# Collegarla in NBMODES

1. **Chiudi HDSDR** e ogni altro programma che usa l'I/Q: la [USB 2] la usa un programma per volta.
2. Sulla radio scegli la banda **Main**.
3. In NBMODES apri *File › Sorgente SDR in ricezione…*.
4. In **Sorgente** scegli **DLL ExtIO (a 32 o a 64 bit)**.
5. Accanto a **File o DLL** premi **Sfoglia…** e scegli `ExtIO_IC7610.dll`.
6. **Frequenza centrale (FI)** e **Campionamento (S/s)** lasciali come sono: con l'IC-7610 li decide la radio. **Offset del
   transverter (RF − FI)**: 0 in HF e in 50 MHz.
7. Scegli l'uso:
   - **ascolto a banda larga**: lascia **senza spunta** «Ricevi dall'SDR al posto della scheda audio», premi **OK** e apri
     *Strumenti › Ascolto a banda larga HF (SDR)…*. Tieni acceso **Monitor** e aperta
     la finestra. Le frequenze devono stare entro circa 830 kHz da quella della radio: oltre, i segnali possono mancare senza
     avviso;
   - **ricevere dall'I/Q**: metti la spunta e premi **OK**. Alla domanda «Doppio ascolto disponibile» scegli **Una fonte
     sola** (consigliato sui PC vecchi) oppure **Attiva doppio ascolto** per ascoltare insieme radio e I/Q
     (FT8, FT4 e MSK144).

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
| «la DLL ExtIO non risponde» | chiudi HDSDR, controlla che la radio sia accesa e il cavo collegato |
| «Trovata FTD3XX.dll a 32 bit…» | in **Sorgente** hai scelto «IC-7610 diretto»: scegli **DLL ExtIO** |
| «InitHW: dispositivo non trovato» o «OpenHW: apertura non riuscita» | radio accesa? cavo nella [USB 2] e in una porta USB 3? HDSDR chiuso? |
| «DLL ExtIO non caricata» | la DLL è stata spostata, o le manca un file accanto: ripeti il pacchetto di Icom |
| **IC-7610 I/Q OUT Port** non compare | stacca il cavo, ripeti il pacchetto giusto per Windows, ricollega |
| riceve ma la frequenza è sbagliata | banda **Main** scelta sulla radio, offset del transverter a 0, CAT collegato |
| la radio si sposta da sola | aggiorna alla 1.17.0 o successiva: ferma la trasmissione, ti avvisa e, se la sposta l'SDR, riporta la radio dov'era |

# L'altra strada: «IC-7610 diretto»

In **Sorgente** c'è anche **IC-7610 diretto, porta I/Q [USB 2]**, che non usa la DLL di Icom ma la `FTD3XX.dll` di FTDI. Questa
deve avere **gli stessi bit di NBMODES**: con NBMODES a 64 bit quella a 32 bit messa da Icom non basta e va presa dal sito di
FTDI. È l'unica strada su **Linux** e **macOS**. Finora è stata provata solo con una radio finta. I dettagli sono nel manuale di
NBMODES, capitolo **SDR e ascolto a banda larga**, paragrafo **Sorgenti SDR**; per **MAP65 e QMAP** vedi
**MAP65 e QMAP dall'SDR**.
