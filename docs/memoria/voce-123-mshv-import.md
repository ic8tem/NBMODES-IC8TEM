# Voce 123 — import completo delle impostazioni MSHV (10/12)

Ramo `v123-import-mshv-completo` (da `lavoro-locale` e80d3c52a), worktree `src-v123`, compilazione `wsjtx-build-v123`
(-j 2, script `build-v123.sh`). Niente push.

- **Sorgenti di MSHV**: sul PC c'è solo `src-*/mshv` (decoder e generatori MS). Il significato delle chiavi è in
  `main_ms.cpp` (`Save_Settings`/`Read_Settings`), leggibile nella copia pubblica GPL github.com/pengowray/MSHV
  (raw.githubusercontent.com). Ordine dei modi in `config_str_all.h`, delle bande in `config_band_all.h`.
- **Formato**: righe `chiave=valore`; liste per modo per nome (`MSK144=0#JTMS=1#…`) oppure per posizione
  (`def_thr_lev`, 19 valori nell'ordine dei modi; `default_out_lev_cor` per banda). `ms_pwrswr` ha nomi generici
  (`host`, `port`, `com`): si leggono col prefisso `ms_pwrswr/` (`mshvFull::readAll`).
- **Tabella**: `widgets/NbmMshvFullImport.hpp` (pura, `test_nbm_mshv_full_import`). 7 file letti dalla copia;
  sui file di IC8TEM 196 chiavi: 28 con equivalente, 118 senza (elenco nella nota della 123 per le voci 124-131),
  31 mai importate (finestre, valori del momento, password e chiavi dei log, server PSK Reporter).
- **Trappole di conversione**: Skip Tx1 = `Common/tx1State` rovesciato (non esiste `Common/SkipTx1`); NDepth: si
  cambiano solo i 3 bit bassi + 16 (medie, solo se il modo in uso è JT65/Q65) + 128 (pulizia medie); F Tol MSK144
  mai importato (NBMODES parte sempre da 500 Hz), quelli FT8/JT65/Q65 solo se 10-1000; periodo MSK144 unico in MSHV
  → scritto nelle tre chiavi TRPeriod_MSK144, _2m e _6m; modi MS di MSHV (FSK441, JTMS, ISCAT, JT6M, MSKMS) → MSK144
  (la pillola non è ricordata all'avvio); PI4, FSK315, FT2 non importati.
- `default_in_channel`: 0 = sinistro, 1 = destro (ora importato). `net_rig_srv_port` NON è il server rigctld di
  NBMODES: sono gli indirizzi dei programmi della radio (riga 0 HRD, 1 FLRig, 2 DX Commander, 3-4 TCI, 5 rigctl,
  6 Flex): la riga giusta va nella porta CAT di rete/TCI.
- Gruppo «significato non verificato» (def_msk_nb_zap, multi_answer_mod, def_1_dec_sig_q65, def_dist_unit,
  udp2_broad_all) mai spuntato di serie.
- I gruppi si applicano al prossimo avvio con il meccanismo della voce 122 (`NbmImportPending.hpp`).
- Prova veloce di una intestazione pura senza aspettare cmake: `g++ -std=gnu++17 -I. -I/c/msys64/ucrt64/include
  -I…/QtCore -I…/QtTest` + `moc` per il test, `-lQt5Core -lQt5Test`; l'eseguibile scrive con `-o file,txt`.

## Commit

Ramo `v123-import-mshv-completo`, commit `a2cd5438f` (10/12/2026). nbmodes.exe compilato in wsjtx-build-v123; test_nbm_mshv_full_import, test_nbm_jtdx_full_import e test_nbm_settings_keep_keys verdi. Per ctest servono le variabili di build-v123.sh (USERPROFILE per ccache): usare `NBM_TARGETS=... bash build-v123.sh`.
