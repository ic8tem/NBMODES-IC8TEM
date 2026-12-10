#!/bin/bash
# 1.7.0 beta: configura, prove accese, compila -j 2, ctest
set -e
B=/c/Users/IC8TEM/Documents/NBMODES-build
cd $B
export NBM_SRC=$B/src-170b NBM_BUILD=$B/wsjtx-build-170b
./build-local.sh configure 1.7.0
cd $NBM_BUILD
cmake -DWSJT_ENABLE_TESTS=ON . >/dev/null
cmake --build . -j 2 -- -k
export QT_QPA_PLATFORM=offscreen PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH"
ctest -j 2 --timeout 300 > $B/ctest-170b.log 2>&1 || ctest --rerun-failed -j 1 --timeout 300 > $B/ctest-170b-rerun.log 2>&1 || true
echo FINE-COMPILA
