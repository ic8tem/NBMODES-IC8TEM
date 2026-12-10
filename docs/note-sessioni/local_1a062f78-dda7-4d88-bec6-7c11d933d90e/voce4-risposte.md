# Voce 4 — più risposte al mio CQ, «CQ: DXCC+Dist» (ramo `v4-risposte`, worktree `src-v4`)

- Commit **ecef8e383**, NON ANCORA COMPILATO (disco C: pieno alle 4.05 del 9/12).
- Build: `wsjtx-build-v4` già configurata (MSYS2 UCRT64, test accesi); riprendere con
  `cmake --build wsjtx-build-v4 -j2 --target test_auto_respond_priority`, poi `ctest -R test_auto_respond`, poi `--target wsjtx`.
- Logica: `AutoRespondPriority.hpp` (nuovo). Ordine: DXCC nuovo > DXCC nuovo in banda > nominativo nuovo in banda > distanza.
  Con la Multi Answer accesa `effectivePolicy` la trasforma in First.
- Aggancio: `updateRespondTarget` (blocco nuovo dopo Max Dist), voce del menu dopo «CQ: Min dB», valore 5 in `RespondCQ`.
- Novità prese dai colori delle notifiche (`classifyDecode`): DXCC, DXCCBand, CallBand.
