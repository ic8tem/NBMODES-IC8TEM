#!/bin/bash
# sessione principale: compilazione + ctest di lavoro-locale dopo l'unione dei rami (verso 1.7.1)
B=/c/Users/IC8TEM/Documents/NBMODES-build
cd $B
export NBM_SRC=$B/src-head NBM_BUILD=$B/wsjtx-tests-fix
./build-local.sh build 1.7.1 > $B/build-1.7.1-unione.log 2>&1 || { echo FALLITA >> $B/build-1.7.1-unione.log; exit 1; }
cd $NBM_BUILD
export QT_QPA_PLATFORM=offscreen PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH"
cmake --build . -j 3 > $B/ctest-1.7.1-build.log 2>&1
ctest -j 3 --timeout 300 > $B/ctest-1.7.1.log 2>&1
ctest --rerun-failed -j 2 --timeout 600 > $B/ctest-1.7.1-rerun.log 2>&1
echo FINE >> $B/ctest-1.7.1-rerun.log
