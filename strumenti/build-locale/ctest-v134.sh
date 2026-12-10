#!/usr/bin/env bash
B=/c/Users/IC8TEM/Documents/NBMODES-build
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH" QT_QPA_PLATFORM=offscreen
cd $B/wsjtx-build-v134 || exit 3
nice -n 15 cmake --build . -j2 || { echo COMPILAZIONE-FALLITA; exit 4; }
ctest -j2 --timeout 600 > $B/ctest-v134.log 2>&1
ctest -j1 --rerun-failed --timeout 900 > $B/ctest-v134-rerun.log 2>&1
tail -25 $B/ctest-v134-rerun.log
