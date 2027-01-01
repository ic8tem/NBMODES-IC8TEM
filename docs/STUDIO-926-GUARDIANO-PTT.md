# Voce 926: guardiano del PTT (studio e scelte, 1/1/2027)

IC8TEM, 31/12: «Sì, nella 1.19». Se NBMODES cade o viene chiuso di forza mentre trasmette, un piccolo programma a parte toglie il PTT.

## In breve
- `nbm-ptt-guard.exe`: Windows 7 e successivi, senza Qt e senza finestre. Dorme finché NBMODES è vivo: nessun controllo a tempo.
- Copre il PTT **via CAT** con Hamlib (anche rigctld e FLRig), CAT nativo, TCI, Ham Radio Deluxe e DX Lab Commander.
- Non copre RTS, DTR, VOX, OmniRig e Icom LAN: motivi nella tabella.
- Provato solo con radio finte su `127.0.0.1`. **Con una radio vera è tutto da provare** (elenco in fondo).
- Non sostituisce il limite di tempo in TX della radio (TOT): se cade il PC, o manca la corrente al PC, il guardiano cade con lui.

## Prima che cosa c'era
Le voci 487, 494 e 508 tolgono il PTT quando NBMODES è ancora vivo (finestra bloccata, errore, chiusura). Nessuna copriva la
morte del processo. `NbmCrashReport` scrive il rapporto e non toccava il PTT. Mentre scrive (fino a 60 s) il processo esiste
ancora, quindi il guardiano interviene dopo. Poi Windows può mostrare «ha smesso di funzionare» e tenere vivo il processo finché
qualcuno la chiude: **col PTT acceso** ora quella finestra non compare più. In ricezione non cambia niente.

## Le vie del PTT
«Codice» = letto nei sorgenti. «Ipotesi» = da provare con una radio vera.

| Via | Se NBMODES sparisce in TX | Guardiano |
|---|---|---|
| Hamlib, PTT CAT su seriale o USB | la radio resta in TX: l'ha accesa un comando e nessuno manda quello opposto (codice) | sì: stessa DLL di Hamlib, stesse impostazioni, `rig_open`, PTT spento, `rig_close` |
| rigctld e FLRig in rete | resta in TX: il programma della radio è vivo e tiene il PTT (rigctld: provato) | sì, sempre con Hamlib |
| CAT nativo Icom, Kenwood, Yaesu | resta in TX (codice) | sì: il solo comando di PTT spento, sulla stessa porta |
| TCI (ExpertSDR, Thetis) | dipende dal server: alcuni possono togliere il PTT quando cade il collegamento (ipotesi) | sì: si ricollega, legge lo stato, e spegne solo se non è già in RX |
| Ham Radio Deluxe v4 e v5 | resta in TX: il pulsante TX è premuto in HRD (codice del nostro lato) | sì: rimette il pulsante a 0 |
| DX Lab Commander | resta in TX (codice del nostro lato) | sì: `CmdRX` |
| **RTS o DTR**, anche sulla porta CAT | la porta è di `nbmodes.exe` e Windows la chiude con lui. Hamlib la apre senza condividerla e senza farla ereditare (`termios.c:1008`), quindi nessun processo figlio la tiene aperta (codice). Che la linea cada davvero dipende dal driver del convertitore USB (ipotesi) | **no**: riaprire la porta può rialzare la linea, cioè mandare in TX |
| **VOX** | finito l'audio la radio torna in RX da sola (ipotesi) | **no**: non c'è un comando da mandare. Eccezione: con rigctld il tipo di PTT lo decide il server (`netrigctl.c:655`), quindi il PTT parte via CAT anche col VOX, e il guardiano c'è |
| **OmniRig** | è un programma separato e può restare in TX (ipotesi) | **no**: chiamarlo può riavviarlo o bloccarsi, e qui non è provabile |
| **Icom LAN** | la radio può restare in TX fino alla fine della sessione di rete (ipotesi) | **no**: servono accesso con password e una sessione nuova |
| Accordatore via Hamlib | non passa dal PTT di NBMODES | **no** |
| Linux e Mac | come sopra | **no**: compilano, ma il guardiano non c'è |

Con Simula, split o satellite il guardiano toglie solo il PTT: frequenza e split restano com'erano in TX.

## Come lavora
1. Quando si apre una radio coperta, NBMODES avvia il guardiano e annuncia «questa radio è in uso».
2. **Prima** di accendere il PTT scrive in una memoria condivisa che cosa mandare per spegnerlo. Lo toglie solo **dopo** uno
   spegnimento riuscito.
3. Il guardiano aspetta due cose: «fine normale» o la fine del processo. Se arrivano insieme vince la fine normale.
4. Se NBMODES è finito col PTT acceso, controlla che nessun'altra copia abbia la radio aperta, manda lo spegnimento e finisce.
   Al massimo 15 secondi, poi si chiude comunque.

| Regola | Come è rispettata |
|---|---|
| Mai con NBMODES vivo | agisce solo quando Windows dice che quel processo (numero e ora di nascita) è finito |
| Mai dopo una chiusura normale | evento di fine, che ha la precedenza |
| Mai se un'altra copia ha la radio | annuncio che sparisce col processo; se non si riesce a saperlo, non tocca niente |
| Una copia nuova non si scontra col guardiano | aspetta che abbia finito prima di aprire la radio |
| Riapertura dopo un errore in TX | si rimanda lo spento; aprendo un'altra radio il piano di quella vecchia si butta |
| Mai accendere il PTT | il guardiano non contiene nessun comando di accensione |

Se il guardiano manca o l'antivirus lo blocca, NBMODES lavora come prima, senza questa protezione: dopo tre volte non ci riprova
più, per non ritardare le TX. Il registro è
`NBMODES-ptt-guard.log`, nella cartella dati locale del programma: si scrive solo quando il guardiano interviene.

## Limiti da sapere
- Se NBMODES è fermo dentro il driver USB della porta, Windows può non riuscire a finirlo: finché il processo esiste il guardiano non agisce.
- Due sessioni Windows aperte insieme, o la stessa radio di rete scelta con due nomi diversi, non si vedono fra loro.
- Aprendo la COM le linee DTR e RTS possono alzarsi per un istante, come quando la apre NBMODES. Se la radio ha «USB SEND» su DTR
  o RTS sarebbe un impulso di TX.
- Un altro PC collegato allo stesso rigctld o allo stesso server TCI non si vede: il guardiano potrebbe togliere il PTT anche a lui.
- Se un'altra copia di NBMODES aveva già la stessa radio aperta, il guardiano non fa niente: lo scrive nel registro.
- Il `rig_open` di Hamlib fa domande alla radio e su alcuni modelli cambia un'impostazione (AI, tempo del CAT): sono le stesse
  cose che fa NBMODES a ogni apertura.
- L'IC-9700 legge il PTT ancora acceso per circa 1,2 s dopo lo spegnimento: il guardiano non rilegge il PTT con Hamlib.

## Prove con radio finta
`test_nbm_ptt_guard`, 27 casi su 27, due giri di fila (1/1/2027, Windows 10). Un finto NBMODES con le classi vere delle radio, il
guardiano vero, e server finti su `127.0.0.1`; per Hamlib il `rigctld` vero con la radio dummy.

| Prova | Esito |
|---|---|
| Ucciso in TX: rigctld, TCI, HRD v5, HRD v4, Commander | il PTT si spegne; nessun comando di accensione dal guardiano |
| Crash vero (accesso a memoria vietato) in TX e in RX | in TX il PTT si spegne e Windows non mostra finestre; in RX come prima |
| Ucciso in RX, con o senza una TX prima | il guardiano finisce senza toccare la radio |
| Chiusura normale, anche con lo spento mai riuscito | il guardiano finisce senza toccare la radio |
| Il server TCI ha già tolto il PTT | nessun comando |
| Due copie sulla stessa radio | se l'altra l'ha aperta il guardiano non tocca niente; una copia nuova aspetta che abbia finito |
| Porta occupata, programma della radio chiuso | riprova, scrive nel registro che non è riuscito, finisce |
| Guardiano chiuso ogni volta (come un antivirus) | dopo tre volte NBMODES non lo riavvia e trasmette lo stesso |
| NBMODES sparito mentre il guardiano si avvia | se ne accorge lo stesso |
| VOX con TCI, HRD v5 e Commander | nessun guardiano |
| In attesa | 0 ms di CPU in 2 secondi, circa 0,6 MB di memoria privata |

L'ultimo difetto l'hanno trovato le prove: se NBMODES spariva nei primi millisecondi di vita del guardiano, la memoria comune finiva con
lui e il PTT restava acceso senza una riga di registro. Ora il guardiano ne tiene un riferimento suo; col codice di prima la prova fallisce.

Con una porta occupata la prova usa una pipe al posto della COM: il dialogo sulla seriale non è provato.
Del CAT nativo è provato solo il comando preparato (`test_nbm_native_cat`). Verdi anche le altre prove toccate:
Hamlib, TCI, HRD, split, ordine di chiusura, impostazioni, gestore dei crash.

## Da provare con una radio vera
Con carico fittizio, potenza bassa e la mano sull'interruttore. Ogni volta: TX di FT8, Gestione attività, «Termina attività» su
`nbmodes.exe`; guardare in quanti secondi la radio torna in RX e il registro.
1. IC-7300 con Hamlib, PTT CAT (la prova che conta di più); poi un Kenwood e uno Yaesu.
2. La stessa radio col CAT nativo: qui il dialogo con una porta COM non è mai stato provato, solo la sua logica via rete.
3. Quanto tempo la COM resta occupata dopo la fine di NBMODES (il guardiano riprova per 6 secondi).
4. PTT RTS e DTR **senza** guardiano, su FTDI, CP210x, CH340 e USB della radio: la linea cade da sola?
5. ExpertSDR3 e Thetis (TCI): tolgono da soli il PTT quando cade il collegamento?
6. Ham Radio Deluxe, DX Lab Commander, FLRig.
7. Icom LAN e OmniRig **senza** guardiano: quanto restano in TX?
8. Riaprire subito NBMODES dopo la caduta: deve collegarsi alla radio senza errori.
