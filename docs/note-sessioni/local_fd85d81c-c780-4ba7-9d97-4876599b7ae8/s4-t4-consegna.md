# S4 rtl_tcp e T4 idee VKVSkimmer — consegna (5/12)

## T4 — CESTINATA (commit a9027f957)
- IC8TEM: «non vedo innovazioni da VKVSkimmer, cestina». Il commit f490bc2b3 (colonna Ruolo, NbmStationRole, test) è stato annullato da a9027f957; in `docs/REQUISITI-IC8TEM.md` T4 chiusa come «nessuna innovazione da VKVSkimmer per NBMODES, niente codice».

## S4 rtl_tcp (commit 224387210)
- Motore «rtl_tcp» registrato in `iqBackendNames()`: compare da solo nella tendina di File › Sorgente SDR, ma con il nome nudo «rtl_tcp».
- Indirizzo e opzioni nel campo «File o DLL»: vuoto = 127.0.0.1:1234, guadagno automatico; es. `192.168.1.20:1234 gain=30 ppm=-2 agc=0 direct=2`.
- Frequenza di campionamento: 48-192 kHz → 240000, 384-768 kHz → 960000, 2,0/2,048 MS/s così come sono.

## S4 collaudo automatico (commit b62faf4d0)
- `tests/unit/common/test_nbm_rtltcp_collaudo.cpp`, ctest `test_nbm_rtltcp_collaudo` (etichetta «collaudo», ~85 s, serve il decodificatore jt9 del build dei test).
- Server rtl_tcp finto in tempo reale → RtlTcpClient vero → IqChannel → 12 kHz → WAV → decodificatore, confronto con le decodifiche del WAV originale (21).
- Risultati sul PC di sviluppo: 240k 20/21; 2,048 MS/s 21/21; riconnessione 21/21 (2 connessioni); PC fermo 3 s 20/21; DT 0,00 s rispetto al WAV in tutti, ritardo a fine periodo 10-21 ms, nessuna decodifica inventata.
- Osservazione: con il PC fermo lo scarto (>500 ms di arretrato) non è scattato: l'arretrato resta nel server e nel buffer TCP di Windows, e il client lo smaltisce più veloce del tempo reale. Lo scarto con coppie I/Q allineate resta provato in `test_nbm_rtltcp` (dropKeepsIqAlignment).

### Da fare in widgets/mainwindow_nbmlayout.cpp (file vietato a questa sessione)
1. `nbmSdrDialog`, mappa `labels`, aggiungere:
   `{"rtl_tcp", tr ("rtl_tcp (RTL-SDR dongle over the network; address and options in File or DLL, e.g. 127.0.0.1:1234 gain=30 ppm=0 agc=0 direct=0)")}`
   traduzione (contesto MainWindow): «rtl_tcp (chiavetta RTL-SDR via rete; indirizzo e opzioni in File o DLL, es. 127.0.0.1:1234 gain=30 ppm=0 agc=0 direct=0)».
2. `nbmDualSameFreqPopup`, mappa `names`: `{"rtl_tcp", "rtl_tcp"}` (già così per ripiego, facoltativo).
3. Facoltativo: il tasto «Browse…» offre *.dll anche per rtl_tcp/tci (non serve: è un indirizzo).
