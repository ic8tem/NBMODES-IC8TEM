# N2 – riaddestramento su registrazioni vere (voce 11)

Decisione di IC8TEM (5/12): «Addestramento con REGISTRAZIONI VERE (WAV e decodifiche dei QSO di IC8TEM e dei tester,
col loro permesso), raccolte in una cartella e usate per riaddestrare prima di ogni installatore; le simulazioni non
sono piu' la base». I file Python qui accanto (`gen.py`, `feat.py`, `train.py`, `mlp.py`) sono la prima rete, addestrata
su simulazioni: restano solo come storia. Sul PC di compilazione non c'e' Python: gli strumenti nuovi sono in node e C++.

**I dati non entrano mai nel repository.** WAV, ALL.TXT, CALL3.TXT e LoTW si usano solo da COPIE in una cartella di
lavoro (mai gli originali dell'operatore o dei tester).

1. Copie in una cartella di lavoro: WAV FT8 interi (15 s, `save\`), `ALL.TXT` del mese, `CALL3.TXT`,
   `lotw-user-activity.csv`.
2. Decodifica dei WAV con il decoder del programma (stessa profondita' dell'operatore, a priori col suo nominativo):
   `nbmodes-decoder --ft8 -p 15 -d 3 -c NOMINATIVO -G LOCATORE file.wav`; ogni riga con `~` va in `righe.tsv` come
   `aammgg_hhmmss<TAB>riga` (nome del WAV davanti).
3. Etichette: `node etichette.js --righe righe.tsv --all ALL.TXT[,ALTRO.TXT] --lotw lotw-user-activity.csv --call3 CALL3.TXT --mio NOMINATIVO --da-all 40 > etichette.tsv`.
   Vera = il mittente torna in almeno 2 altri periodi entro 3 ore; falsa = il mittente non c'e' mai nel registro del
   mese fuori da quel periodo e non esiste ne' in LoTW ne' in CALL3. Il resto e' incerto e resta fuori. `--da-all 40`
   aggiunge le righe ricevute del registro (le decodifiche in aria degli stessi segnali, fase tardiva e a priori
   comprese: li' stanno quasi tutte le false), tutte le false e una vera ogni 40.
4. Ingressi della rete con lo STESSO codice del programma (cty.dat vero): compilare `nbm_n2_features` (cartella di
   compilazione con `WSJT_ENABLE_TESTS=ON`, `make nbm_n2_features`), poi
   `cut -f1,2 etichette.tsv > e2.tsv; NBM_N2_IN=e2.tsv NBM_N2_OUT=ingressi.tsv NBM_N2_MYCALL=NOMINATIVO nbm_n2_features`.
5. Addestramento: `node addestra.js ingressi.tsv ../../widgets/NbmFalseDecodeWeights.hpp`. Stampa la prova incrociata
   (5 parti) della rete vecchia e della nuova e sceglie la soglia piu' alta che segna al massimo lo 0,2% delle righe
   vere; scrive i pesi solo se la rete nuova segna meno righe vere della vecchia. La soglia va copiata in
   `kN2Threshold` (`widgets/NbmFalseDecode.hpp`): una `static_assert` controlla che sia uguale a `n2::kThreshold`.
   I pesi nuovi hanno `kTrainedOnReal = true`: solo allora il programma segna le righe dubbie in Attivita' di banda
   (con i pesi delle simulazioni del 30/11 restano solo nel registro, righe «N2 DUBBIA»).

Poi, sul PC dell'operatore, la rete impara anche in locale (correzione a*z+b dentro limiti stretti, in
`Reti-apprese.txt` nella cartella dati; si azzera da Aiuto › «Azzera l'apprendimento delle reti neurali»). La N2
**segna soltanto** (riga grigia con ⚠), non toglie mai una riga.
