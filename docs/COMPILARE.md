# Come compilare NBMODES-IC8TEM su Windows / How to build NBMODES-IC8TEM on Windows

Idea della pagina presa da **JTSDK64 Tools** (github.com/JTSDK/jtsdk64-tools), l'ambiente documentato per compilare
WSJT-X su Windows. Qui i passi sono scritti da zero per NBMODES-IC8TEM e seguono la compilazione automatica del
repository (`.github/workflows/build-windows.yml`), che resta il riferimento: se questa pagina e quel file non sono
d'accordo, ha ragione il file.

*The idea of this page comes from **JTSDK64 Tools** (github.com/JTSDK/jtsdk64-tools). The steps are written from
scratch for NBMODES-IC8TEM and follow the repository CI (`.github/workflows/build-windows.yml`), which stays the
reference. The English version is in the second half of the page.*

Segnaposti usati in tutta la pagina (sostituiscili con le tue cartelle, senza spazi):

| Segnaposto | Cosa è |
|---|---|
| `<SORGENTI>` | la copia del repository (`git clone`) |
| `<DIPENDENZE>` | una cartella per Boost, FFTW e Hamlib compilati |
| `<BUILD>` | la cartella di compilazione (fuori da `<SORGENTI>`) |
| `<VERSIONE>` | il numero da dare al programma, per esempio `1.7.2-prova` |

---

## Italiano

### 1. MSYS2 e i pacchetti

1. Installa MSYS2 (msys2.org) e apri la shell **UCRT64** (non MSYS, non MINGW64).
2. Aggiorna: `pacman -Syu` (anche due volte, finché non dice che è tutto aggiornato).
3. Installa gli stessi pacchetti della compilazione automatica (Qt **5.15**, non Qt 6):

```bash
pacman -S --needed git make \
  mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gcc-fortran mingw-w64-ucrt-x86_64-libgomp \
  mingw-w64-ucrt-x86_64-ccache mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-pkg-config \
  mingw-w64-ucrt-x86_64-qt5-base mingw-w64-ucrt-x86_64-qt5-multimedia mingw-w64-ucrt-x86_64-qt5-serialport \
  mingw-w64-ucrt-x86_64-qt5-svg mingw-w64-ucrt-x86_64-qt5-tools mingw-w64-ucrt-x86_64-qt5-websockets \
  mingw-w64-ucrt-x86_64-qt5-activeqt mingw-w64-ucrt-x86_64-libusb mingw-w64-ucrt-x86_64-portaudio \
  mingw-w64-ucrt-x86_64-nsis mingw-w64-ucrt-x86_64-ruby
gem install asciidoctor --no-document
```

### 2. Il blocco di winpthreads (Windows 7)

NBMODES deve partire anche su **Windows 7**. Le versioni recenti di `libwinpthread-1.dll` di MSYS2 usano funzioni di
Windows 8: il programma compilato con quelle non parte su Windows 7. Controlla così:

```bash
objdump -p /ucrt64/bin/libwinpthread-1.dll | grep api-ms-win-core-synch-l1-2-0 && echo "NON va bene per Windows 7"
```

Se compare l'avviso, installa una versione più vecchia dei due pacchetti `mingw-w64-ucrt-x86_64-libwinpthread` e
`mingw-w64-ucrt-x86_64-winpthreads` presa da `https://repo.msys2.org/mingw/ucrt64/` (`pacman -Udd <file>`), finché il
controllo sopra non tace. Il passo «Pin winpthreads compatible with Windows 7» di `build-windows.yml` lo fa da solo:
copialo in uno script tuo (il manutentore lo chiama `pin-winpthreads.sh`). **Attenzione:** ogni `pacman -Syu` può
rimettere la versione nuova; dopo ogni aggiornamento rifai il controllo.

### 3. Boost, FFTW e Hamlib

Si compilano una volta sola con gli script del repository (dalla shell UCRT64, in una cartella di lavoro qualsiasi):

```bash
cd <SORGENTI>
bash .github/scripts/install-fftw-windows.sh <DIPENDENZE>/fftw-prefix
bash .github/scripts/build-boost-windows.sh 0x0601 <DIPENDENZE>/boost-static-prefix
bash .github/scripts/build-hamlib-windows.sh 4.7.2 <DIPENDENZE>/hamlib-prefix
```

`0x0601` è Windows 7: tutto quello che si compila non deve chiedere funzioni più nuove.

Per le radio con **OmniRig** serve la sua libreria dei tipi: installa OmniRig (dxatlas.com) e passa a cmake il percorso
di `OmniRig.exe` (vedi sotto). Senza, togli la riga `-DOMNIRIG_TYPE_LIB`.

### 4. Configurare e compilare

```bash
. <SORGENTI>/.github/scripts/fftw-version.sh
D=<DIPENDENZE>; W=0x0601
cmake -G "MSYS Makefiles" -S <SORGENTI> -B <BUILD> \
  -DNBM_VERSION=<VERSIONE> -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$D/boost-static-prefix;$D/hamlib-prefix" \
  -DFFTW3_ROOT_DIR=$D/fftw-prefix -DFFTW3_INCLUDE_DIR=$D/fftw-prefix/include \
  -DFFTW3F_LIBRARY=$D/fftw-prefix/lib/libfftw3f.dll.a \
  -DFFTW3F_THREADS_LIBRARY=$D/fftw-prefix/lib/libfftw3f_threads.dll.a \
  -DNBM_FFTW3_DOUBLE_LIBRARY=$D/fftw-prefix/lib/libfftw3.a -DWSJT_FFTW_VERSION="$FFTW_VERSION" \
  -DBOOST_ROOT=$D/boost-static-prefix -DBoost_USE_STATIC_LIBS=ON -DBoost_NO_SYSTEM_PATHS=ON \
  -DBOOST_INCLUDEDIR=$D/boost-static-prefix/include -DBOOST_LIBRARYDIR=$D/boost-static-prefix/lib \
  -DHamlib_INCLUDE_DIR=$D/hamlib-prefix/include -DHamlib_LIBRARY=$D/hamlib-prefix/lib/libhamlib.dll.a \
  -DRIGCTL_EXE=$D/hamlib-prefix/bin/rigctl.exe -DRIGCTLD_EXE=$D/hamlib-prefix/bin/rigctld.exe \
  -DRIGCTLCOM_EXE=$D/hamlib-prefix/bin/rigctlcom.exe \
  -DCMAKE_C_FLAGS="-D_WIN32_WINNT=$W -DWINVER=$W" \
  -DCMAKE_CXX_FLAGS="-D_WIN32_WINNT=$W -DWINVER=$W -DBOOST_USE_WINAPI_VERSION=$W" \
  -DOMNIRIG_TYPE_LIB="<percorso di OmniRig.exe>" \
  -DCMAKE_Fortran_FLAGS="-fallow-argument-mismatch -std=legacy" \
  -DWSJT_SKIP_MANPAGES=ON -DWSJT_ENABLE_TESTS=OFF \
  -DWSJT_FORTRAN_LIBRARY_VARIANTS=OPENMP_ONLY -DCMAKE_REQUIRE_FIND_PACKAGE_OpenMP=ON -Wno-dev
cmake --build <BUILD> -j2
```

- `-j2`: due compilazioni insieme. Con poca RAM (4 GB) non salire: il compilatore Fortran e `mainwindow.cpp` chiedono
  molta memoria. Da zero servono 40-60 minuti; dopo una modifica pochi minuti.
- Con `ccache` installato aggiungi `-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache`.
- Solo il programma: `cmake --build <BUILD> -j2 --target wsjtx jt9`.
- Se dopo aver cambiato le opzioni di cmake la compilazione si ferma con «has no member named …» in
  `moc_mainwindow.cpp`, cancella le cartelle `<BUILD>/*_autogen` e ricompila.

### 5. Provare il programma senza rischi

Per avviare `nbmodes.exe` dalla cartella di compilazione metti nel `PATH` le librerie:

```bash
export PATH="<DIPENDENZE>/hamlib-prefix/bin:<DIPENDENZE>/fftw-prefix/bin:/ucrt64/bin:$PATH"
cd <BUILD> && ./nbmodes.exe --test-mode --rig-name=prova
```

- `--test-mode` usa impostazioni e cartelle separate: non tocca la tua configurazione vera.
- `--rig-name=<nome>` apre un'istanza col suo nome (impostazioni, registro e colore propri).
- `--view-cfg` mostra dove l'istanza tiene impostazioni, registro e WAV; `--check` apre il Controllo della stazione.
  Entrambi leggono soltanto ed escono.
- Nelle prove **non trasmettere**: niente «Abilita TX», «Accorda» o PTT con una radio vera collegata.

### 6. Le prove automatiche (test)

```bash
cmake -DWSJT_ENABLE_TESTS=ON <BUILD>
cmake --build <BUILD> -j2 --target test_nbm_instance test_nbm_station_check test_nbm_tx_lock
cd <BUILD>
export PATH="<DIPENDENZE>/hamlib-prefix/bin:<DIPENDENZE>/fftw-prefix/bin:/ucrt64/bin:$PATH"
export QT_QPA_PLATFORM=offscreen
ctest -R 'nbm_instance|station_check|tx_lock' --output-on-failure
```

- Le prove nuove di NBMODES sono in `tests/unit/common/test_nbm_*.cpp`; la logica da provare va in funzioni pure
  (file `widgets/Nbm*.hpp`) così si prova senza finestre.
- Una prova che va in tempo scaduto una volta sola, di solito, è l'antivirus che controlla l'eseguibile nuovo:
  rilanciala (`ctest --rerun-failed`).
- Con Windows in italiano alcune prove grafiche falliscono per la virgola decimale (`test_frequency_editors`,
  `test_wsjtx_operating_band`): è noto, non dipende dalle tue modifiche.
- Prima di compilare l'installatore rimetti `-DWSJT_ENABLE_TESTS=OFF` e cancella `<BUILD>/*_autogen`.

### 7. L'installatore

```bash
cd <BUILD>
export COMSPEC='C:\WINDOWS\system32\cmd.exe'   # nella shell MSYS2 manca, e makensis si blocca
cpack -G NSIS -D CPACK_PACKAGE_VERSION=<VERSIONE> \
  -D CPACK_PACKAGE_FILE_NAME=NBMODES-IC8TEM-<VERSIONE>-windows-x64-setup \
  -D 'CPACK_NSIS_EXTRA_DEFINES=Target amd64-unicode'
sha256sum NBMODES-IC8TEM-<VERSIONE>-windows-x64-setup.exe
```

Se cpack scrive «CPack Error» a metà ma l'installatore c'è, controlla la sua impronta SHA-256 e provalo su una
macchina di prova. Se dentro la shell MSYS2 `makensis` esce con codice 127, lancia lo stesso comando `makensis` che
cpack stampa da una Git Bash o da un prompt normale.

Il manutentore usa quattro script suoi, fuori dal repository, che fanno questi stessi passi: uno per dipendenze,
configurazione, compilazione e pacchetto (`build-local.sh`), uno per una compilazione in sottofondo, uno per
l'installatore con il suo SHA-256 (`build-installer.sh`) e uno per le prove (`build-tests.sh`).

### 8. Prima di mandare una modifica

- Niente funzioni di Windows 8 o successive (cercale con `GetProcAddress` se servono davvero, come fa `main.cpp` per
  la barra delle applicazioni).
- Pensa ai PC vecchi (Windows 7, 4 GB di RAM, 2 core): quello che costa memoria o CPU si crea al primo uso o è spento
  di serie.
- Stringhe nuove dell'interfaccia in `tr("English text")`, con la traduzione in `translations/wsjtx_it.ts`.
- Mai dati personali (nominativi di altri, indirizzi email, percorsi `C:\Users\...`) nei commit e nei file.

---

## English

### 1. MSYS2 and packages

1. Install MSYS2 (msys2.org) and open the **UCRT64** shell (not MSYS, not MINGW64).
2. Update with `pacman -Syu` (repeat until nothing is left to update).
3. Install the same packages as the CI (Qt **5.15**, not Qt 6): see the `pacman -S` command in the Italian section 1
   above, it is the same.

### 2. Pinning winpthreads (Windows 7)

NBMODES must run on **Windows 7**. Recent MSYS2 builds of `libwinpthread-1.dll` import Windows 8 functions, and a
program linked with them does not start on Windows 7. Check with:

```bash
objdump -p /ucrt64/bin/libwinpthread-1.dll | grep api-ms-win-core-synch-l1-2-0 && echo "NOT OK for Windows 7"
```

If it prints the warning, install an older version of both `mingw-w64-ucrt-x86_64-libwinpthread` and
`mingw-w64-ucrt-x86_64-winpthreads` from `https://repo.msys2.org/mingw/ucrt64/` (`pacman -Udd <file>`) until the
check is silent. The CI step «Pin winpthreads compatible with Windows 7» in `build-windows.yml` does it
automatically; copy it into a script of your own (the maintainer calls it `pin-winpthreads.sh`). Every `pacman -Syu`
may bring the new version back: check again after each update.

### 3. Boost, FFTW and Hamlib

Built once, with the repository scripts (commands in the Italian section 3). `0x0601` means Windows 7. For **OmniRig**
radios install OmniRig and pass the path of `OmniRig.exe` to cmake; without it, drop `-DOMNIRIG_TYPE_LIB`.

### 4. Configure and build

Use the `cmake` command of the Italian section 4, then `cmake --build <BUILD> -j2`. Keep `-j` low on a 4 GB PC.
A clean build takes 40-60 minutes. If the build stops with «has no member named …» in `moc_mainwindow.cpp` after
changing cmake options, delete `<BUILD>/*_autogen` and build again.

### 5. Trying the program safely

Put `<DIPENDENZE>/hamlib-prefix/bin`, `<DIPENDENZE>/fftw-prefix/bin` and `/ucrt64/bin` in `PATH`, then run
`./nbmodes.exe --test-mode --rig-name=test` from `<BUILD>`. `--test-mode` keeps separate settings; `--rig-name`
opens a named instance; `--view-cfg` and `--check` only read and exit. **Never transmit** while testing (no Enable
Tx, Tune or PTT with a real radio connected).

### 6. Unit tests

Reconfigure with `-DWSJT_ENABLE_TESTS=ON`, build the test targets you need, set `QT_QPA_PLATFORM=offscreen` and the
`PATH` above, then `ctest -R <pattern> --output-on-failure` in `<BUILD>` (commands in the Italian section 6). New
NBMODES tests live in `tests/unit/common/test_nbm_*.cpp`; put the logic in pure functions (`widgets/Nbm*.hpp`).
A test that times out only once is usually the antivirus scanning the new executable: run it again. On an Italian
Windows a few GUI tests fail because of the decimal comma; this is known. Before building the installer switch the
tests off again and delete `<BUILD>/*_autogen`.

### 7. Installer

Run the `cpack -G NSIS` command of the Italian section 7 inside `<BUILD>` (set `COMSPEC` first, MSYS2 lacks it), then
check the SHA-256. If `makensis` exits with code 127 inside the MSYS2 shell, run the `makensis` command printed by
cpack from Git Bash or a normal prompt. The maintainer wraps these steps in four private scripts (`build-local.sh`, a
background build script, `build-installer.sh`, `build-tests.sh`).

### 8. Before sending a change

No Windows 8+ API (look it up with `GetProcAddress` if really needed); think of old PCs (Windows 7, 4 GB, 2 cores):
anything that costs memory or CPU is created on first use or off by default; new UI strings in `tr("English text")`
with the Italian translation in `translations/wsjtx_it.ts`; never personal data (other people's callsigns, email
addresses, `C:\Users\...` paths) in commits or files.
