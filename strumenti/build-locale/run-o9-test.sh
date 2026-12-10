#!/usr/bin/env bash
# prova O9: run-o9-test.sh <png> <viste e modi> ; sempre --test-mode --rig-name=laytest (mai la radio vera)
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_GRAB="$1" NBM_GRAB_SIZE=${GRAB_SIZE:-1500x1000} NBM_GRAB_VIEW="$2"
cd $B/wsjtx-tests-fix && timeout ${WAIT:-40} ./nbmodes.exe --test-mode --rig-name=${RIG:-laytest}
