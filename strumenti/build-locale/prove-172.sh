#!/bin/bash
# Prove (ctest) della 1.7.2 in wsjtx-build-172 (gia' compilata con WSJT_ENABLE_TESTS=ON il 10/12).
B=/c/Users/IC8TEM/Documents/NBMODES-build
cd $B/wsjtx-build-172
export QT_QPA_PLATFORM=offscreen QT_QPA_FONTDIR=C:/Windows/Fonts PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH"
cmake --build . -j 3
ctest -j 2 --timeout 300 > $B/ctest-172.log 2>&1 || ctest --rerun-failed -j 1 --timeout 300 > $B/ctest-172-rerun.log 2>&1 || true
echo FINE-172-PROVE
