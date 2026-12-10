#!/usr/bin/env bash
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export PATH=/c/msys64/ucrt64/bin:$PATH:/c/msys64/usr/bin
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v7 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v7
export NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
export MAKEFLAGS=-j3
cd /c/Users/IC8TEM/Documents/NBMODES-build

[ -f "$NBM_BUILD/CMakeCache.txt" ] || nice -n 15 bash build-local.sh configure 1.5.1-v7; nice -n 15 cmake --build "$NBM_BUILD" -j3 --target ${NBM_TARGETS:-test_hound_transmission_policy wsjtx}
