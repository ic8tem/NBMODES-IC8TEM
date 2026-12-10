#!/usr/bin/env bash
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v10 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v10
export NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
export MAKEFLAGS=-j3
cd /c/Users/IC8TEM/Documents/NBMODES-build

nice -n 15 bash build-local.sh configure && nice -n 15 cmake --build "$NBM_BUILD" -j3 ${2:+--target $2}
