# Prova di cinque minuti con un KiwiSDR vero (voce 832)

**Solo con la versione che contiene la voce 832, non con la 1.17.0** (che si ricollega da sola e può far bloccare l'indirizzo).
Solo ricezione: Abilita TX spento per tutta la prova. Un solo ricevitore, un collegamento alla volta.

1. **Preparazione.** FT8, 20 m (14,074 MHz). Senza radio: File › Impostazioni › Radio, «None». Con la radio va bene com'è.
2. **Scelta.** File › Sorgente SDR in ricezione… › sorgente «KiwiSDR I/Q» › «Elenco pubblico…». Nel browser scegliere un ricevitore con posti
   liberi e col GPS, meglio se in Europa. Copiare l'indirizzo della pagina e **chiudere la pagina**.
3. **Collegamento.** Incollare l'indirizzo così com'è: accanto a ✓ devono comparire nome e porta giusti. Spuntare «Ricevi dall'SDR al posto della
   scheda audio», Offset del transverter 0, OK. Con la radio: «Una fonte sola».
4. **Due minuti di ascolto**, Monitor acceso. Guardare:
   - la cascata si muove e arrivano decodifiche in ogni periodo;
   - il **DT** delle stazioni sta quasi sempre fra −0,5 e +0,5. Se è spostato per tutte, annotare di quanto.
5. **Cambio di banda.** Passare a 40 m (7,074 MHz): entro due periodi devono arrivare stazioni dei 40 m, e nessun nuovo collegamento.
6. **Fine.** Riaprire la finestra: il ricevitore è in «Ricevitori usati e preferiti». Premere ★, togliere la spunta «Ricevi dall'SDR…», OK. La
   ricezione torna alla scheda audio.

**Se in rosso compare «NBMODES non riprova da solo»**: è giusto così, il gestore ha chiuso. Leggere il motivo e cambiare ricevitore. **Non premere OK
più volte sullo stesso.**

**Da mandare a IC8TEM-Claude**: indirizzo del ricevitore, ora UTC, quante decodifiche, DT medio, il testo di eventuali avvisi. Le righe
«KiwiSDR:» del registro dicono il resto.

Da non provare apposta: il limite giornaliero e la lista nera. Li provano i finti server (`test_nbm_kiwi_iq`, `test_nbm_tci_wide`).
