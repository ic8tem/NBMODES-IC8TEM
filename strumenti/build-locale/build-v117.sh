#!/usr/bin/env bash
# lanciare col bash di Git (non quello di MSYS2: li' le variabili si perdono); make di MSYS2 indicato a cmake
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64 TMP="$LOCALAPPDATA\Temp" TEMP="$LOCALAPPDATA\Temp"
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v117 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v117
export MAKEFLAGS=-j1 PATH=/c/msys64/ucrt64/bin:$PATH NBM_EXTRA_CMAKE="-DCMAKE_MAKE_PROGRAM=C:/msys64/usr/bin/make.exe -DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
[ -n "$NBM_BUILD" ] && [ "$NBM_BUILD" != /c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build ] || { echo NBM_BUILD sbagliato; exit 3; }
cd /c/Users/IC8TEM/Documents/NBMODES-build

[ -f "$NBM_BUILD/CMakeCache.txt" ] || nice -n 15 bash build-local.sh configure 1.7.2-v117; nice -n 15 cmake --build "$NBM_BUILD" -j1 --target ${NBM_TARGETS:-jt9 wsjtx test_hound_auto_tracker test_nbm_sfprobe}
