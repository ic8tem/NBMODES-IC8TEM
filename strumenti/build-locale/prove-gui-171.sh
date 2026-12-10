#!/bin/bash
# sessione principale: prove grafiche della versione unita con WSJT_ENABLE_TESTS=ON
B=/c/Users/IC8TEM/Documents/NBMODES-build
cd $B/wsjtx-tests-fix
cmake -DWSJT_ENABLE_TESTS=ON . > $B/prove-gui-171.log 2>&1
cmake --build . -j 3 -- -k >> $B/prove-gui-171.log 2>&1 || { echo COMPILAZIONE FALLITA >> $B/prove-gui-171.log; exit 1; }
export QT_QPA_PLATFORM=offscreen PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH"
ctest -j 1 -R 'test_wsjtx_' --timeout 600 > $B/prove-gui-171-ctest.log 2>&1
echo FINE >> $B/prove-gui-171-ctest.log
