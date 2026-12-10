#!/usr/bin/env bash
# prova a vista della voce 12: run-v12-test.sh <png finestra principale> <png Benchmark a priori>; solo --test-mode, mai la radio
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_GRAB="$1" NBM_TEST_APBENCH="$2"
cd $B/wsjtx-build-v12
timeout ${WAIT:-45} ./nbmodes.exe --test-mode --rig-name=laytest-v12
