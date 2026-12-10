# Voce 18 — mostra/nascondi bande (sessione v18)
- Commit 898559298 sul ramo `v18-bande` (worktree src-v18, base lavoro-locale 8290fe103). Non unito, non spinto.
- Casella «Bande mostrate» in Impostazioni › Frequenze = stessa chiave NBM/HiddenBands delle pillole.
  Spariscono da fascia Banda, tendina compatta, disposizione MSHV. Il modello FrequencyList NON è filtrato (scelta voluta:
  tendina frequenze WSJT-X, cambio banda e salti restano come prima).
- Compilato in wsjtx-build-v18 (script ../build-v18.sh: attenzione, msys64/usr/bin va in FONDO al PATH, altrimenti
  NBM_SRC/NBM_BUILD si perdono e cmake punta alla cartella di default).
- Prove: test_nbm_band_visibility 4/4; laytest normale e MSHV con 60 m e 6 m nascosti -> pillole assenti
  (../v18-prove/normale.png, mshv.png). La casella nelle Impostazioni NON è stata vista a schermo. Ini di laytest rimesso com'era.
- lrelease su wsjtx_it.ts: 4720 tradotte, 0 non finite.
