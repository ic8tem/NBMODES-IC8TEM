# C16 provato col log vero — commit 5d39d106d
- Test: tests/unit/common/test_nbm_worked_group_reallog.cpp (esce 77 = saltato senza NBM_C16_REAL_ADIF).
- Copie del log: C:/Users/IC8TEM/AppData/Local/Temp/claude/s/688560377487/scratchpad/c16/ (nbmodes_log.adi, cty.dat, verbose).
- 1.831.036 casi, 0 sbagliati; opzione mai accesa nel verboso vero.
- Nessuna modifica al codice di prodotto. In CMakeLists.txt staged solo il mio blocco; il blocco D11 (test_nbm_decode_load) resta non committato.
- Non coperti (spenti di default): evidenzia per modo, entità WAE, "solo campi" (guardia VHF-up diventa campo nuovo).
