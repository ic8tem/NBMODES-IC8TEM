#!/usr/bin/env bash
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v55 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v55
export NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
export MAKEFLAGS=-j2
cd /c/Users/IC8TEM/Documents/NBMODES-build

[ -f "$NBM_BUILD/CMakeCache.txt" ] || nice -n 15 bash build-local.sh configure 1.5.1-v55; nice -n 15 cmake --build "$NBM_BUILD" -j2 --target ${NBM_TARGETS:-test_short_period_decode_policy test_receive_audio_handoff wsjtx}
