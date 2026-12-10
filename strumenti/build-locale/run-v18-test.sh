#!/usr/bin/env bash
# prova a vista voce 18: run-v18-test.sh <png> <viste>
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_GRAB_SIZE=1600x900 NBM_GRAB_VIEW="$2" NBM_GRAB="$1"
cd $B/wsjtx-build-v18
timeout ${WAIT:-45} ./nbmodes.exe --test-mode --rig-name=laytest
