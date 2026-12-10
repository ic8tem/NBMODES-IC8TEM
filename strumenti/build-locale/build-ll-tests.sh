#!/usr/bin/env bash
# IC8TEM-Claude (9/12, sessione v80): compila lavoro-locale (src-head) in wsjtx-tests-fix con le prove e lancia ctest
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64 CCACHE_DISABLE=1
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=/c/msys64/ucrt64/bin:$PATH
cd $B/wsjtx-tests-fix || exit 3
cmake . > $B/cmake-ll.log 2>&1 || exit 4
nice -n 15 cmake --build . -j2 > $B/build-ll-tests.log 2>&1; echo "BUILD $?" >> $B/build-ll-tests.log
export PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:$PATH" QT_QPA_PLATFORM=offscreen
ctest -j2 --timeout 300 --output-on-failure > $B/ctest-ll.log 2>&1
ctest -j1 --timeout 600 --rerun-failed --output-on-failure > $B/ctest-ll-rerun.log 2>&1
echo FINE
