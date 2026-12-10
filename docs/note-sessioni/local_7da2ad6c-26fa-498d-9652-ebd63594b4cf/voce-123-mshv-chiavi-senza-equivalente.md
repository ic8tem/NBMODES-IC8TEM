# Voce 123 — chiavi MSHV senza equivalente in NBMODES (base per le voci 124-131)

Fonte del significato: `Save_Settings`/`Read_Settings` di `main_ms.cpp` di MSHV (copia pubblica GPL su GitHub,
pengowray/MSHV, = lz2hv.org), `config_str_all.h` (ordine dei modi), `config_band_all.h` (ordine delle bande).
Contate sui file veri di IC8TEM (copia): 196 chiavi in 7 file; 28 con equivalente (importate a gruppi),
118 senza equivalente, 31 mai importate (finestre, valori del momento, password/chiavi dei log), le altre interattive.
Tabella completa nel codice: `src-v123/widgets/NbmMshvFullImport.hpp`.

Ordine dei modi (mod_identifaer, liste per posizione): 0 MSK144, 1 JTMS, 2 FSK441, 3 FSK315, 4 ISCAT-A, 5 ISCAT-B,
6 JT6M, 7-9 JT65A-C, 10 PI4, 11 FT8, 12 MSKMS, 13 FT4, 14-17 Q65A-D, 18 FT2.
Ordine delle bande (default_band, default_out_lev_cor): 135k, 472k, 501k, 1.8, 3.5, 5, 7, 10, 14, 18, 21, 24, 27, 28,
40, 50, 60, 70, 144, 222, 432, 902, 1296, 2320 MHz, 3.4 … 248 GHz (33).

## Funzioni mancanti, a gruppi

**A. Macro di trasmissione di MSHV** (ms_macros): `macr_tx1..7` (normali) e `mac_ctx1..7` (contest), segnaposto
`%T` (suo nominativo) `%M` (mio) `%R` (rapporto) `%G4` (locatore) `%QRG`; `macr_rep_grd`, `macr_rep_contest`
(scambio contest), `def_cont_v1_txsn`/`def_cont_v2_txsn` (numeri seriali), `def_cabrillo_log_set`.
NBMODES genera i Tx1-Tx6 alla WSJT-X: serve un sistema di macro (vale anche per le Macros di JTDX, voce 122).

**B. Decodifica MS e per modo**: `auto_decode_all` (decodifica automatica per modo), `signdb_all` (soglia «S Limit»
in dB per modo), `default_rtd` (RT Dec MSK144), `def_msk144rxequal` (equalizzazione Rx MSK144: Off/Static/Dynamic/S+D),
`def_recognize_tp1`/`tp2` (riconoscimento del periodo), `def_two_dec_list` (due liste di decodifica),
`def_var_dec_parr`, `def_dec_3int_Ft` (decodifica FT8 in tre passaggi), `def_nodec_lines`, `def_2d1d`,
`def_msk_width_col`. Per JT65: `def_vhf_uhf_decode_fac`, `def_deep_search_decode`, `def_max65_cand`
(Single/Max 4/8/16/32), `def_aggressive_lev` (decoder 0-10 # deep search 0-100: scale diverse da Aggressive di
NBMODES), `def_max_drift` (casella Q65, NBMODES ha uno spinbox), `def_q65_pileup_w`.

**C. Display MS / cascata di MSHV**: `default_palette` (0-8, palette diverse), `def_cust_pall` (palette personale,
41 numeri), `tune_display`/`tune_display_cont` (luminosità 0-100 / contrasto 0-24), `default_scan_refresh`,
`default_lm_refresh`, `def_vdisp_speed` (per modo 1-9), `def_vdisp_band_width`, `def_flat_vdsp`, `def_adle_vdsp`,
`def_zero_df_scale`, `def_vd_mouse_lines_draw`, `vd_bw_lines_draw` (marcatori mouse/Rx/Tx),
`def_show_hide_wf_tx`.

**D. Liste e colori delle decodifiche**: `default_txt_mark` + `default_txt_mark_color` (evidenziazioni),
`def_show_lcols` (colonne tempo/distanza/frequenza/paese per modo), `new_dec_clr_msg_list`,
`click_on_call_show_cty`, `def_filter_list`, `def_filter_list0..6` (filtri: parole, nominativi, locatori, paesi,
prefissi; il primo campo è l'acceso/spento — da confrontare con NBM/Filter/*).

**E. Sequenza e QSO**: `lock_txrx_all` (LTR per modo), `def_areset_qso` (reset del QSO alla fine),
`def_auto_restart_tx`, `use_aseq_max_dist` (ASeq: rispondi al più lontano), `def_confirm73`,
`def_use_queue_cont` (coda per i contest), `def_multi_answer` e `mam_shf` (parametri della risposta multipla),
`tx_watchdog_parms` quando è «a numero di trasmissioni» (NBMODES ha solo il watchdog a minuti).

**F. Radio e audio**: `com_port_name2`/`com_port_baud2`/`com_port_ptt_rts_dtr2` (seconda porta per il PTT),
`default_read_data_rts_on`, `default_ptt_cat_type`, `off_set_frq_to_rig`/`mod_set_frq_to_rig` (quando e come
sintonizzare la radio), `offset_trsv_rig_parms` (offset del transverter per banda: NBMODES li ha nella tabella
Stazione, va solo importato — formato `banda=0|0`, 1 somma, 2 sottrai), `default_card_latency`,
`default_card_buffer_polls`, `default_bitpersample`, `default_out_buf`, `default_in_lev_cor`,
`default_out_lev_cor` (livello Tx per banda), `def_doppler_track` (formato da studiare), misuratore
potenza/ROS `ms_pwrswr/*` (maxw, interval, only_tx, apply_band, per_mode, prot, swr_sec, alc_warn, po_warn, pct,
conn/host/port/com/baud/civ: solo swr_lim è importato).

**G. Rete e log**: `udp_broad_log_all`, `tcp_broad_log_all`, `psk_udp_tcp`, `tcp_otp_all` + `otp_servers_list`
(OTP: NBMODES ha OTPEnabled/OTPUrl, formato da verificare), `info_dupe_qso` (avviso QSO già fatto),
`log_qso_startdt_eq_enddt`, `off_auto_comments`, `def_use_adif_save`.

**H. Interfaccia**: `def_lang` (0 inglese … 14 italiano), `def_style` (1 = scuro), `def_mod_bt_sw`/`def_band_bt_sw`
(pulsanti dei modi e delle bande).

## Importate ma col significato non verificato (gruppo a parte, mai spuntato di serie)
`def_msk_nb_zap` (MSHV-IC8TEM, letto come nb#zap) / `defaut_zap` → NBM/MsNb, NBM/MsZap; `multi_answer_mod` →
NBM/MultiAnswer/On; `def_1_dec_sig_q65` → SingleDecode; `def_dist_unit` → Miles; `udp2_broad_all` → N1MM.

## Per la voce 122 (JTDX)
La tabella JTDX mappa `Common/SkipTx1` → `Common/SkipTx1`, ma NBMODES non legge quella chiave: Skip Tx1 è
`Common/tx1State` (= Tx1 acceso, cioè il contrario). La 123 usa `Common/tx1State`.
