# Voce 914: confronto diretto con le risposte possibili del DX (FT8)

IC8TEM: «Sì, se molto sicura». Fatta il 31/12/2026 per la 1.19. Non provata in aria.

## Cosa fa

Con un DX scritto nella casella, in coda alla fase tardiva, NBMODES non decodifica: chiede quale fra circa 125 messaggi
del DX verso di me spiega meglio il segnale vicino alla frequenza RX (rapporti da −30 a +30 con e senza R, RRR, RR73, 73).
Il locatore del DX non serve; la a8 di WSJT-X lo vuole. Sigla **a0**.

- voto da 30 in su: riga normale con `a0`, può mandare avanti il QSO;
- voto fra 15 e 30: riga grigia con `? a0`, la strada della voce 910: solo da guardare, mai risposte automatiche;
- sotto 15: niente. Nessuna delle due va a PSK Reporter.

Il DX già letto entro 10 Hz, o la sua risposta già letta, spengono il confronto. Se il DX è letto altrove (più segnali
insieme) la riga è al massimo al limite.

## Come

Codice: `lib/ft8/nbm_ft8_dxlist.f90`, chiamato da `lib/ft8_decode.f90` dopo il passaggio della voce 888 e con le sue stesse
condizioni: FT8, almeno 4 thread, PC con margine. **Con 2 thread non parte.** Un PC con 2 core e 4 thread invece lo fa, come
già fa la 888: circa 50 ms in più a periodo.

1. Potenza sui toni di ogni messaggio, ritardo da −1,0 a +1,5 s, ±5 Hz attorno alla frequenza RX.
2. Gli 8 migliori si riprovano a fase seguita. *Forza* = quanto il messaggio batte dei toni a caso; *stacco* = quanto
   batte il secondo messaggio. **Voto = il minore dei due**: due messaggi si somigliano per metà, la forza da sola inganna.
3. Nessun simbolo conta più di 3 volte quello mediano: una scarica raccoglieva tutta la potenza e si perdevano segnali
   a −10 dB. Da 89 a 111 risposte giuste su 483 casi.
4. RR73 si prova in due forme: alcuni programmi lo mandano scritto come locatore, stesso testo e altri bit. Da 111 a 145.

## Misure

### Segnali fatti al PC

50 per riga, evanescenza a −26 e −28 dB 42 e 25. Sicure / al limite, contro la a8 **col locatore** e il passaggio 888.
Nessuna risposta sbagliata sopra 15.

| S/N | sicure | al limite | a8 col locatore | passaggio 888 |
|---|---|---|---|---|
| −22 | 50 | 0 | 50 | 28 |
| −23 | 46 | 4 | 49 | 9 |
| −24 | 41 | 5 | 44 | 3 |
| −25 | 31 | 12 | 15 | 1 |
| −26 | 15 | 24 | 1 | 0 |
| −27 | 7 | 17 | 0 | 0 |
| −22 con evanescenza | 35 | 8 | 40 (1 sbagliata) | 9 |
| −24 con evanescenza | 19 | 18 | 22 | 0 |

### Registrazioni vere: risposte in più

20 m, gruppi 20m-2 e 20m-4. 4.598 coppie sentite 30 o 60 s prima, col secondo nominativo non letto da NBMODES. Si cerca
sull'audio ripulito; «confermata» = un altro programma legge lo stesso testo nello stesso periodo.

| voto | righe | confermate | smentite | senza riscontro |
|---|---|---|---|---|
| ≥ 15 | 296 | 209 | 24 | 63 |
| ≥ 30 | 234 | 180 | 12 | 42 |

Le 12 smentite sopra 30, guardate una per una (`smentite.js`): 11 vengono dal solo Decodium, spesso con una riga ripetuta
da prima; una è lo stesso messaggio col nominativo non risolto. Le 42 senza riscontro seguono i passi del QSO.
**Nessun errore accertato**, ma non è una prova: di queste righe non si conosce la verità.

### Registrazioni vere: righe false

Stesse stazioni, cercate come se scrivessero a IC8TEM. La verità è nota: non lo facevano.

| caso | prove | voto più alto | ≥ 15 | ≥ 30 |
|---|---|---|---|---|
| DX non letto, forse assente (audio ripulito) | 5.953 | 14,1 | 0 | 0 |
| DX che chiama CQ o risponde a un altro (audio intero) | 8.932 | 10,5 | 0 | 0 |
| solo rumore | 1.200 circa | 14,9 | 0 | 0 |

La soglia sicura è il doppio del massimo visto. Quella al limite è appena sopra: ogni tanto una riga grigia sbagliata può
uscire.

### Decoder intero

`nbmodes-decoder` prima e dopo, col DX scritto e senza locatore, 90 casi veri e 4.500 righe (`decoder.js`):
**35 risposte nuove** (30 sicure, 5 al limite) nei 45 casi col voto da 15 in su; in 9 degli altri 10 la risposta la leggeva
già il decoder. **0 righe di prima perse o cambiate**, nessuna riga nuova nei 30 casi falsi.

### CPU

Un confronto costa circa 50 ms su un thread. Decoder tardivo su due soli core (affinità), stessi periodi alternati:
5,00 s di CPU a periodo prima, 4,98 dopo: la differenza sta sotto l'errore di misura (il PC era carico). Senza il passaggio,
come sui PC con 2 thread, stesse righe (346 e 346) e stesso lavoro.

Il passaggio della 888 dura già circa 0,8-1,0 s su 1 al massimo: col PC carico può tagliarsi e dare qualche riga in meno,
con e senza la 914 (12 periodi, tre giri per decoder: righe uguali).

## Difetto trovato e corretto

Con un DX dal nominativo speciale RRR, RR73 e 73 non uscivano mai: portano il mio nominativo come codice corto, e il decoder
non lo mette nella sua tabella. Trovato col decoder intero, non col banco. Ora c'è il test.

## Limiti

- Registrazioni di una sola giornata e una sola banda, 20 m.
- Il DX deve stare entro 5 Hz circa dalla frequenza RX.
- Solo le risposte dell'elenco: se il DX richiama col locatore o manda testo libero non esce niente.
- Hound, contest e FT4 esclusi o non provati.
- Da provare in aria: un QSO debole portato avanti da una riga `a0`, e come si vede la riga grigia.

## Rifare le misure

`tools/banco914/`: `fa.sh` compila il banco, `prove.js fai|conta` e `gira.sh` per le registrazioni, `sim.js` per i simulati,
`smentite.js`, `decoder.js`, `cpu.ps1`; `prova.sh` lancia da solo il test `test_nbm_ft8_dxlist`.
