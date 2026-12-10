# Vista JTDX — e00a869d2 (fase 1) + fec2ee42b (pallino 42) + 3a592b42e (fasi 2-3) + c9f8ad812 (CL, AutoTX, Tx/Rx Split) sul ramo jtdx-fase1, niente push

File toccati (per il merge in lavoro-locale):
- widgets/mainwindow_nbmlayout.cpp (nbmApplyJtdxLayout; ganci in nbmBuildCompact, nbmSyncViewActions, nbmApplyMshvLayout,
  nbmApplyCompact, nbmApplyLayout, nbmFitMainArrangement, nbmPlaceTxRows, nbmSyncLowerPanel, nbmRefreshStatusCard, nbmRefreshMockup, NBM_GRAB_VIEW=jtdx)
- widgets/mainwindow.h, widgets/displaytext.{h,cpp}, widgets/NbmJtdxLine.hpp (pallino a colonna fissa 42 in tutte le viste: decodifica lunga → pallino e paese a seguire)
- translations/wsjtx_*.ts (20 lingue, 2 messaggi MainWindow)
Build: NBMODES-build/wsjtx-build-jtdx (build-jtdx.sh, run-jtdx-test.sh fuori dal repo).
Foto: jtdx-fase1-1600.png, jtdx-fase1-1366.png (qui accanto).
docs/COMMIT-MANCANTI.md NON aggiornato (manca il numero di voce: lo decide la sessione principale).

Note aperte:
- Il carattere di Attività di banda resta quello scelto in Impostazioni (nel bozzetto è più grande: «font regolabile a parte» è fra le cose che mancano).
- La riga grigia del periodo di NBMODES è lunga 49-51 caratteri (dipende da banda e modo): in 49 caratteri può comparire la barra di scorrimento orizzontale.
- Sync e SWL compaiono solo nei modi in cui WSJT-X li mostra (in FT8 no). Lo strumento di livello non c'è nei modi MS.
- Nelle prove la compatta ha ancora il blocco di ~10 s di applyApplicationStyle (già noto dalla voce 67).

Fasi 2-3 (3a592b42e): Spot, ▲▼, DT, Ricercati (= Caccia W&P+), righe filtri nominativi/locatori/paesi, AGCc, Pulisci DX,
SkipTx1, Bypass, 1 QSO, Risp. B4: comandi nuovi della vista legati a impostazioni esistenti (Configuration: set_spot_to_psk_reporter,
set_tx_delay, set_disable_TX_on_73, spot_to_psk_reporter_setting). Tocca anche Configuration.cpp/.hpp.
Mancano: CL, Auto TX, Tx/Rx split (chiesto a IC8TEM cosa devono fare), riga (pre/suf)fisso (filtro inesistente).
Foto: jtdx-fasi23-1600.png, jtdx-fasi23-1366.png.
c9f8ad812: CL = riduzione candidati FT8 in percentuale libera (NBM/CandThin, 10-100 + Auto), AutoTX = AutoSeq,
Tx/Rx Split = Blocca la Freq Tx (spiegazione di IC8TEM 9/12). Divisore riallineato ogni 0,5 s. Foto: jtdx-completa-*.png.
Manca solo la riga (pre/suf)fisso (filtro inesistente in NBMODES).
