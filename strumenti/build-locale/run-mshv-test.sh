#!/usr/bin/env bash
# prova a vista della sessione mshv-67: run-mshv-test.sh <png> <viste> ; sempre --test-mode --rig-name=laytest
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_GRAB="$1" NBM_GRAB_SIZE=${GRAB_SIZE:-1500x1000} NBM_GRAB_VIEW="$2"
export NBM_PING_DEMO=C:/Users/IC8TEM/Documents/NBMODES-build/src-mshv/samples/MSK144/181211_120500.wav
cd $B/wsjtx-build-mshv && timeout ${WAIT:-40} ./nbmodes.exe --test-mode --rig-name=laytest
