# Voce 122 — import completo delle impostazioni JTDX (10/12)

Ramo `v122-import-jtdx-completo`, worktree `src-v122`, compilazione `wsjtx-build-v122` (-j 2, script `build-v122.sh`).

- **Sorgenti JTDX 2.2.160 non pubblici**: GitHub jtdx-project/jtdx arriva al tag `159` (2022), SourceForge ha solo binari. L'rpm rc9 (`Downloads\jtdx-2.2.160-rc9.x86_64.rpm`) si apre con `bsdtar` di MSYS2 + `zstd` nel PATH (il tar di Windows non ha zstd): contiene solo i programmi. Dal binario si leggono i nomi lunghi delle chiavi (`strings` ASCII + `-e l`); i nomi corti no. Il significato delle chiavi si prende dal codice 159.
- **Stesso nome ≠ stessa cosa**: `Aggressive` (JTDX 1..5) e `nTrials` (1..8) vanno al JT65 di JTDX, in NBMODES sono 0..10 e 0..12 → non importati. `FT8Sensitivity` JTDX 0..2 = NBMODES 1..3 (stesse voci del menu, +1). `NDepth`: solo i 3 bit bassi, gli altri (AP, medie) restano di NBMODES. `TxDelayInt` ms → `TxDelay` s.
- **JTDX contest 3.0 rc** scrive nello stesso `%LOCALAPPDATA%\JTDX\JTDX.ini` (FT2*, *Bg*, ContestUi*, `JTDX_contest\…`): stessa tabella, con controllo dell'intervallo (es. `NFT8Cycles=5` scartato).
- **Valori applicati al riavvio** (`widgets/NbmImportPending.hpp`): Common/MainWindow/WideGraph e buona parte di Configuration sono in memoria e riscritti alla chiusura; vanno in `<dati>\nbm-import-in-attesa.ini` e `main.cpp` li applica dopo il blocco d'istanza, poi rinomina il file `.applicato-<data>`.
- **Lettura grezza dell'ini di JTDX**: si copiano solo le righe della tabella prima di aprirle con QSettings (i tipi @Variant di JTDX, es. FrequencyList_v2::FrequencyItems, non vengono mai decodificati). Forma delle chiavi: `RRR\RR73` → `Common/RRR/RR73`, `[WSPR%20Band%20Hopping]` → `WSPR Band Hopping/…`.
- **Mai importati**: posizioni finestre, SaveDir/MRUdir (cartelle di JTDX), EQSLPasswd, FrequenciesForModes, Macros (segnaposto `@@ ^ & #` diversi: candidata per le voci 124-131), Language, UseDarkStyle.
- Le chiavi senza equivalente sono elencate nel dialogo (fumetto) e nel registro: sono la base delle voci 124-131.
