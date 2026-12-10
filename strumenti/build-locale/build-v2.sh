#!/usr/bin/env bash
# sessione voce 2 (orologio/DT): build in wsjtx-build-v2
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
# lanciare con: MSYSTEM=UCRT64 CHERE_INVOKING=1 /c/msys64/usr/bin/bash -lc "bash build-v2.sh"
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v2 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v2
export NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
cd /c/Users/IC8TEM/Documents/NBMODES-build
[ -f "$NBM_BUILD/CMakeCache.txt" ] || nice -n 15 bash build-local.sh configure 1.5.1-v2 || exit 1
nice -n 15 cmake --build "$NBM_BUILD" -j3 --target test_nbm_clockfix wsjtx
