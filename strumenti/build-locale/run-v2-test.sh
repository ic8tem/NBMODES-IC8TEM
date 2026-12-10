#!/usr/bin/env bash
# prova a vista della voce 2 (orologio/DT): run-v2-test.sh <cartella png> <scarto NTP finto, es. 0.72>
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_GRAB_SIZE=1600x1000 NBM_TEST_CLOCK_NTP="$2"
mkdir -p "$1"
cd $B/wsjtx-build-v2
NBM_GRAB="$1/laytest.png" timeout ${WAIT:-40} ./nbmodes.exe --test-mode --rig-name=laytest
