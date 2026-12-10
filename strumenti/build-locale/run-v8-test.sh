#!/usr/bin/env bash
# prova a vista della voce 8: run-v8-test.sh <png> <LxA finestra> <vista>; una sola istanza laytest
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_CALLSME_DEMO=1 NBM_GRAB_SIZE="$2" NBM_GRAB_VIEW="$3" NBM_GRAB="$1"
cd $B/wsjtx-build-v8
timeout ${WAIT:-45} ./nbmodes.exe --test-mode --rig-name=laytest
