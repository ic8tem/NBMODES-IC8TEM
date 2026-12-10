# Studio: importare TUTTE le impostazioni JTDX in NBMODES (10/12)

## Sorgenti
- JTDX 2.2.160 rc9: i sorgenti NON sono pubblici (GitHub jtdx-project/jtdx: ultimo tag `159`, master del 1/3/2022; SourceForge: solo binari).
- Pacchetto rc9 estratto (bsdtar + zstd di MSYS2) in scratchpad `rpm-rc9/usr/local/bin/jtdx`; stringhe ASCII + UTF-16 in `rc9-su.txt`.
  Le chiavi brevi (MyCall, bh_*, QRG*) non compaiono come stringhe separate: l'analisi del binario conferma solo le chiavi lunghe.
- Master 159 clonato in scratchpad `jtdx-master` (base di codice per i tipi e i valori).

## Due file, due famiglie
- `W:\IC8TEM\nlj2\JTDX.ini` = JTDX 2.2.160 normale: 403 chiavi (Configuration 241, Common 115, MainWindow 16, WideGraph 21, QSYMessageCreator 6, Band Hopping 8).
- `%LOCALAPPDATA%\JTDX\JTDX.ini` = scritto anche da **JTDX contest 3.0 rc** (FT2*, *Bg*, ContestUi*, `JTDX_contest\…`, SpecialOpSaved*, AlertOn*): 631 chiavi, 228 in più.

## Cosa importa oggi NBMODES (widgets/NbmSettingsImport.cpp, NbmJtdxNotifyImport.hpp)
- 27 chiavi di [Configuration] (nominativo, locatore, regione, audio, CAT, PTT, split, polling, UDP, PSK, log).
- ~60 chiavi della scheda Notifiche (colori, new*, BeepOnNew*, worked*, marker).
- Legge solo [Configuration]; [Common], [MainWindow], [WideGraph] non vengono letti.

## Confronto nomi (2.2.160 vs chiavi usate in src-fix)
- 158 nomi uguali in NBMODES (attenzione: stesso nome ≠ stesso formato, es. Macros, FrequenciesForModes vs FrequenciesForRegionModes_v2, TxDelayInt vs TxDelay).
- 245 senza gemello: filtri (Hide*, Show*Only, Content, Country/Callsign filter, hide<continente>), sequenziatore (Seq*), Wanted*, Sched_* (bande programmate), TCP/UDP2/ADIF, TCI audio, Fox/Hound, QSYMessageCreator, Band hopping WSPR, colori/notifiche (già coperti dall'import Notifiche), parametri del decodificatore JTDX (nPreampass, NFT8Passes, Aggressive…).
- Elenchi completi: scratchpad `chiavi-nlj2-nomi.txt`, `chiavi-locale-nomi.txt`, `nbm-chiavi.txt`, `master-chiavi.txt`.
