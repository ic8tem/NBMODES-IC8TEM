# Voce 93 – QO-100 (bozzetto applicato) – stato al 9/12 sera

Ramo `v93-qo100-banda`, worktree `NBMODES-build/src-v93`, build `wsjtx-build-v93` (script `build-v93.sh`, -j3).
Commit «(in corso)», niente push.

## Fatto
- Banda «QO-100» (10489,500-10490,000) prima di 3cm in `models/Bands.cpp`; nell'ADIF diventa 3cm (AdifQso band/band_rx);
  offset Stazioni: senza riga QO-100 vale la riga 3cm. Pillola `pbQO100` fra 13cm e 3cm (.ui, slot, liste pillole,
  NbmBandVisibility; visibile anche fra le HF con la QO-100 accesa).
- `NbmQo100.hpp`: catena frequenze, FFT, findBeacon, DriftFilter. Prova `test_nbm_qo100` verde.
- SDR (`Audio/NbmSdrInput.*`): anello I/Q, misura beacon ogni 250 ms, deriva sommata al LO (`lo()`), segnale
  `qo100Update`, `resetQo100Drift`, centro fra dial e beacon se il campionamento basta.
- Linguetta Impostazioni «QO-100» dopo Frequenze (`widgets/NbmQo100Page.*`, collegata in Configuration.cpp; segnali
  qo100_changed / qo100_wide_view_requested / qo100_reset_drift_requested).
- Finestra «Vista larga QO-100» (`widgets/NbmQo100View.*`): spettro, cascata 60 s, marcatori, clic = dial, zoom, scorri.
- `widgets/mainwindow_qo100.cpp`: profilo crossband qo100-ft8/ft4, radio sulla salita con SDR (correzione −8089,5 MHz
  in memoria), due liste FT8 (sinistra) / FT4 con MSHV per il modo compagno, «TX qui», doppio clic = cambio modo
  (a TX finita) + risposta, barra Decodifica/Motore TX, riga «TX · radio · beacon» sotto la frequenza.
  Aggancio di prova NBM_TEST_GUI + NBM_QO100_GRAB=<cartella> (salva main/view/page.png).
- Traduzioni italiane (104 messaggi) in wsjtx_it.ts.
- Compilazione wsjtx EXIT 0; ctest verdi: test_nbm_qo100, band_visibility, crossband, operating_band,
  configuration_radio, worked_before_adif. Primo avvio di prova a schermo: OK (liste, catena, vista).

## Stato finale (10/12)
- Programmazione conclusa: commit finale 98c17c062 (ramo v93-qo100-banda), prova a vista fatta, bozzetto approvato.
- Unito in lavoro-locale (c290bdf2b) per la 1.7.1, con v92 (31a03069f) e v94. Niente push.
- Resta solo la prova con SDR vero sul beacon (solo ascolto), con IC8TEM all'impianto.
