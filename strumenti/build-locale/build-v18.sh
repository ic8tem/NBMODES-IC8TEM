#!/usr/bin/env bash
# sessione voce 18 (mostra/nascondi bande): build-v18.sh [configure|build|tests]
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v18 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v18
export NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
export MAKEFLAGS=-j2
export PATH=/c/msys64/ucrt64/bin:$PATH:/c/msys64/usr/bin MSYSTEM=UCRT64
cd /c/Users/IC8TEM/Documents/NBMODES-build
case "${1:-build}" in
  configure) nice -n 15 "$BASH" build-local.sh configure 1.5.1-v18 ;;
  tests) nice -n 15 cmake --build "$NBM_BUILD" -j2 --target test_nbm_band_visibility test_frequency_list ;;
  *) nice -n 15 cmake --build "$NBM_BUILD" -j2 --target test_nbm_band_visibility wsjtx ;;
esac
