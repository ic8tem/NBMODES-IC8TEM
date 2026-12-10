# Voci 124-131 — funzioni JTDX mancanti in NBMODES: stato e piano (INTERROTTO 2026-12-10)

## Stato
- Nessun codice scritto per le voci 124-131.
- Base pronta: voce 122 (ramo `v122-import-jtdx-completo`, hash 772636012) importa tutto ciò che ha equivalente.
  La 123 (MSHV, ramo `v123-import-mshv-completo`, hash a2cd5438f) contiene la 122.
- Elenco delle 149 chiavi JTDX 2.2.160 senza equivalente (solo nomi):
  `side-session-notes\local_c1c58e68-cb71-4d4d-b65f-2c22cf4bdee7\voce-122-chiavi-senza-equivalente.md`
  (46 Common, 83 Configuration, 5 MainWindow, 5 QSYMessageCreator, 7 WSPR Band Hopping, 3 WideGraph).
- Studio del codice JTDX: `studio-import-jtdx-2.2.160.md` nella stessa cartella. Sorgenti 159 in scratchpad `jtdx-master`;
  la 2.2.160 rc9 è solo binario (rpm), i nomi delle chiavi vengono dalle stringhe.

## Piano (un ramo vNNN da lavoro-locale, worktree src-vNNN, build propria -j 2, niente push)
- 124 Filtri di decodifica/testo: AutoFilter, BypassAllTextFilters, filtri per prefisso/continente/paese non ancora presenti.
- 125 Sequenza automatica JTDX: AnswerWorkedB4, AutoErase, risposte automatiche e regole di priorità chiamate.
- 126 Audio/AGC: AGCcompensation, BandAgcMemory e memorie per banda.
- 127 Band hopping JTDX (BHMIN e le 7 chiavi WSPR Band Hopping mancanti).
- 128 QSY Message Creator (5 chiavi) e messaggi QSY.
- 129 Rete/UDP: AcceptUDPReplyMessages e opzioni di inoltro.
- 130 Finestra principale e cascata (MainWindow, WideGraph mancanti).
- 131 Resto di Configuration: raccolta delle chiavi rimaste, da smistare.
Per ogni voce: aggiungere la funzione, poi la riga in `widgets/NbmJtdxFullImport.hpp` (table()), test in
`tests/unit/common/test_nbm_jtdx_full_import.cpp`, traduzione in `translations/wsjtx_it.ts`, nota `memoria/voce-NNN-*.md`.
Attenzione: stesso nome non vuol dire stesso significato (vedi voce-122-import-jtdx.md: Aggressive, nTrials, FT8Sensitivity).

## Da fare prima della 1.7.2
- Provare a mano la finestra di import (122 e 123) con nbmodes in `--test-mode` via avvia-prova.sh, su copie degli ini.
