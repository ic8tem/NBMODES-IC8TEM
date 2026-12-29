# Voce 820: MSK144 su tutta la banda (studio, IN PAUSA dal 29/12)

IC8TEM, 29/12: «le sessioni di studio puoi attivarle dopo la pubblicazione della 1.17». Si riprende solo quando lo dice la
sessione generale. **Nessuna misura è ancora stata fatta**: qui sotto ci sono letture del codice e ipotesi, non risultati.

## Letto nel codice
- `mskrtd` guarda blocchi di 0,6 s ogni 0,3 s: prima i ping corti (`msk144spd`), poi, se non trova niente, le medie di 4, 5 e 7 trame.
- `msk144spd` cerca già da solo prima di decodificare: i due toni del segnale al quadrato, ogni 18 ms.
- Le medie lunghe provano tutta la F Tol a passi di 1,4-2,5 Hz: con F Tol 500 sono circa 2000 prove per blocco. Dal conto sembrano la
  parte cara, da misurare.
- Il filtro di `analytic` è piatto fino a ±900 Hz e chiude a ±1100: per coprire ±500 Hz di scarto va allargato.
- `mskrtd` e le sue routine tengono lo stato in variabili `save`: un solo thread alla volta per processo. È un punto a favore del
  programma a parte.
- La banda larga di oggi (voce 394) decodifica l'MSK144 col motore di MSHV, a periodo di 15 s finito, su frequenze scritte a mano.
- Durante la TX la banda larga riceve zeri e non decodifica (voce 392); a MAP65 e QMAP arriva silenzio (voce 635).
- Clic di QMAP verso NBMODES: memoria condivisa `mem_qmap` (`kHzRequested`, `click.action`). Nella memoria c'è anche il secondo clic
  che trasmette: il programma nuovo deve usare solo la frequenza.
- Voce 813 (letta il 29/12, non ancora tutta in un commit): `nbmodes --iq-source` tiene aperto l'SDR per più programmi senza finestra,
  comandi in `Audio/NbmIqSourceLink.hpp`, flusso Linrad a 96 kHz sulle porte 50024 (QMAP) e 50025 (MAP65); da NBMODES 50004 e 50005.
  Al programma nuovo servirebbe una porta sua. Il flusso è pulito per circa ±44-46 kHz: 144,300-144,400 non ci sta tutto.

## Programmi simili (29/12, ricerca breve)
Nessuno confermato che cerchi l'MSK144 su tutta una banda. CWSL_DIGI e SparkSDR non elencano l'MSK144. OpenWebRX+ sembra averlo come
decoder in sottofondo (pagina letta solo in parte). JTSkimmer lo fa su frequenze scelte a mano, secondo il nostro studio della voce 394
(`NBMODES-build/memoria/studio-jtskimmer-funzioni.md`). MSHV: sito non leggibile, non confermato.

## Per riprendere
1. `tools/msk144_largo/banco.cpp` è scritto ma **mai compilato né provato**. `compila.sh` copia le librerie da `wsjtx-build-1100`
   (solo lettura) in `wsjtx-build-v820`. Col turno: `NBMODES-build/turno-build.sh v820 bash NBMODES-build/build-v820.sh`.
2. Controllo del banco: la strada V (`IqChannel` + `mskrtd`, la catena di oggi) deve dare circa le stesse decodifiche della A.
3. Misure, scene `sparsi`, `coppie`, `disturbi`, `rumore`:
   - A, tutto sempre; B, solo ping corti; C, B più medie lunghe solo dove l'intero blocco mostra i due toni;
   - passo 1000 Hz con F Tol 500 contro passo 500 con F Tol 250, e larghezza del filtro;
   - soglie di energia (`isto=1`): costo risparmiato e ping persi;
   - decodifiche inventate sul solo rumore: con circa 90 canali potrebbero essere circa 90 volte quelle di un canale;
   - CPU e RAM a 48, 96 e 192 kHz, anche a PC scarico. Il tempo è in cicli di CPU del thread: a PC carico viene più alto.
4. Poi: motore di MSHV a confronto, tre strade con giornate e rischi, verifica critica, «DOVE POTREI SBAGLIARE», riga in
   `docs/COMMIT-MANCANTI.md`, rapporto con una sola decisione.
