# Voce 56 - azzeramento fittizio anche per il gia' lavorato (9/12 notte)
Ramo `v56-azzera`, commit fbc169afb (da lavoro-locale b6d619f25). Build: wsjtx-build-v56 (build-v56.sh).
- Verificato: tutti i punti del gia' lavorato (colori, Nascondi/Ignora lavorati prima, gruppi di bande,
  Filtri solo nuovi, cluster) passano da LogBook::match -> WorkedBefore, filtrato al caricamento.
- Corretto: data letta in un solo modo (nbm::parseLogResetUtc, solo cifre), nbm::logResetFrom,
  cache stati rifatta a ogni ricarica, campo data in rosso se non valido (1 stringa it).
- Prove: test_nbm_log_reset_sim (nuova), test_nbm_worked_group_sim, test_worked_before_adif: 3/3 passate.
- A vista: laytest-v56, log finto; "Filtro del log: da 2026-12-05T12:00:00Z", caricati 2 QSO su 5.
- Fumetto nuovo tradotto in 20 lingue (seconda commit sul ramo).
