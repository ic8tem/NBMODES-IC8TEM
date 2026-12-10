#!/bin/bash
# aspetta la fine del pacchetto 1.7.1, poi compila e prova la 1.7.2
B=/c/Users/IC8TEM/Documents/NBMODES-build
cd $B
until grep -q "FINE-171-PACCHETTO" pacchetto-171.log 2>/dev/null; do sleep 60; done
set -e
export NBM_SRC=$B/src-172 NBM_BUILD=$B/wsjtx-build-172
./build-local.sh configure 1.7.2
rm -rf $NBM_BUILD/*_autogen
cd $NBM_BUILD
cmake -DWSJT_ENABLE_TESTS=ON . >/dev/null
cmake --build . -j 2 -- -k
export QT_QPA_PLATFORM=offscreen PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH"
ctest -j 2 --timeout 300 > $B/ctest-172.log 2>&1 || ctest --rerun-failed -j 1 --timeout 300 > $B/ctest-172-rerun.log 2>&1 || true
echo FINE-172-PROVE
