# Voce 5 + V11 — log all'RR73, niente doppio log (ramo `v5-log-rr73`, worktree `src-v5`)

- `widgets/NbmLogGuard.hpp` (nuovo, solo logica): `endLog()` decide in `guiUpdate` cosa fare quando parte il
  messaggio di fine QSO; `allowLog/noteLogged` = guardia V11 (nominativo base + banda + modo, 10 minuti).
- `guiUpdate`: se parte il MIO RR73 (DX Call pieno, non MA a slot, non Fox/Hound/NCCC Sprint, non accordo/CQ)
  → `scheduleLogQso(true, true)`: log subito, senza finestra, anche con le opzioni di log spente.
  73/RRR: identico a prima.
- `scheduleLogQso`: le registrazioni automatiche bloccate se lo stesso QSO e' nel log da < 10 min; il pulsante
  Log QSO (automatic=false) registra sempre.
- `acceptQSO`: segna ogni QSO registrato nella guardia (`m_nbmLogGuard`).
- `QsoLogData::nbmNoDialog` → `LogQSO::initLogQSO` fa `accept()` subito.
- Prova: `tests/unit/common/test_nbm_log_guard.cpp`.
- Manuali it/en aggiornati (paragrafo Auto-sequenza). Gli html del manuale NON rigenerati.
- Non tocca `NbmMaLogic.hpp` (la guardia della MA resta sua, solo sul nominativo).
