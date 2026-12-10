#!/usr/bin/env bash
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v1 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v1
export NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=OFF"
export MAKEFLAGS=-j3
cd /c/Users/IC8TEM/Documents/NBMODES-build

[ -f "$NBM_BUILD/CMakeCache.txt" ] || nice -n 15 bash build-local.sh configure 1.5.1-v1; nice -n 15 cmake --build "$NBM_BUILD" -j3 --target ${NBM_TARGETS:-nbmodes-decoder ft8sim}
