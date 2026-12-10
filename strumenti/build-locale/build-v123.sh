#!/usr/bin/env bash
# IC8TEM-Claude (10/12, voce 123): import completo delle impostazioni MSHV; -j2, PC carico
# lanciare col bash di Git (non quello di MSYS2: li' le variabili si perdono); make di MSYS2 indicato a cmake
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64 TMP="$LOCALAPPDATA\Temp" TEMP="$LOCALAPPDATA\Temp"
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v123 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v123
export MAKEFLAGS=-j2 PATH=/c/msys64/ucrt64/bin:$PATH NBM_EXTRA_CMAKE="-DCMAKE_MAKE_PROGRAM=C:/msys64/usr/bin/make.exe -DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
[ -n "$NBM_BUILD" ] && [ "$NBM_BUILD" != /c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build ] || { echo NBM_BUILD sbagliato; exit 3; }
cd /c/Users/IC8TEM/Documents/NBMODES-build

[ -f "$NBM_BUILD/CMakeCache.txt" ] || nice -n 15 bash build-local.sh configure 1.7.1-v123; nice -n 15 cmake --build "$NBM_BUILD" -j2 --target ${NBM_TARGETS:-jt9 ft4sim wsjtx}
