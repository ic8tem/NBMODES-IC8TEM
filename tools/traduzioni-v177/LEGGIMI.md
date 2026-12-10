# Traduzioni voce 177 (11/12): passata dopo lupdate, 34 lingue straniere + italiano

Script node (sulla macchina non c'e' Python). Si lanciano dalla radice del repo; usano `../traduzioni-v108/tslib.js`.

1. `separa.js translations/*.ts` — separa le `<message>` fuse da un'unione sbagliata della 1.7.0 (due voci in una:
   lupdate e lrelease ne vedevano una sola). `fuse.js` le conta.
2. `aggiorna.js <copia>` — porto in node di `tools/update-translations.py`: lupdate-qt5 con gli stessi sorgenti di CMake,
   euristiche spente, mai -no-obsolete; rimette attive le voci che lupdate segna vanished ma il cui testo e' ancora nel
   codice; controlli per file (finite non perse, testi non cambiati, nuove vuote, xmllint) e, se uno fallisce, rimette
   tutti i .ts dalla copia. `morte.js` elenca le voci rimaste vanished (testi tolti davvero dal codice).
3. `contesti.js translations --scrivi` — «voci senza contesto»: lo stesso testo e' in due contesti (lupdate perde
   `nbm::`, o il testo e' passato da Configuration a configuration_dialog); in ogni lingua la voce vuota prende la
   traduzione finita dell'altro contesto, solo se i nomi di classe coincidono a meno di `nbm::`/`::impl` o l'italiano e'
   uguale nei due. `senzapos.js` elenca le voci italiane senza posizione.
4. `lavoro.js translations <copia> <uscita>` — voci da tradurre per lingua (`<uscita>/<lingua>.json`, con l'italiano accanto).
5. Traduzione: un agente per lingua scrive `<trad>/<lingua>.json`; un secondo agente (verifica avversaria) scrive le
   correzioni in `<trad>/<lingua>.rev.json`. `verifica.js` controlla segnaposto, a capo, tag HTML, & e &&, spazi, plurali.
6. `applica.js translations <lavoro> <trad> <lingua>` — scrive le traduzioni (correzioni sopra) solo nelle voci vuote.
7. `conta.js translations` — attive/finite/non finite per lingua. Poi `xmllint --noout` e `lrelease-qt5`.

Traduzioni automatiche: nessun madrelingua le ha rilette.
