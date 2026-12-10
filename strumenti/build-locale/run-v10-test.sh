#!/usr/bin/env bash
# prova voce 10 (FSK441): run-v10-test.sh <png> [viste] ; sempre --test-mode --rig-name=laytest-v10 (mai la radio vera)
# DX=<nominativo> (predefinito IK0ABC), WAVS="a.wav;b.wav" periodi FSK441 da passare al display MS
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_GRAB="$1" NBM_GRAB_SIZE=${GRAB_SIZE:-1500x1000}
[ -n "$2" ] && export NBM_GRAB_VIEW="$2"
export NBM_FSK441_DEMO=${DX:-IK0ABC}
[ -n "$WAVS" ] && export NBM_FSK441_WAV="$WAVS"
[ -n "$OPEN" ] && export NBM_FSK441_OPEN="$OPEN"
timeout ${WAIT:-40} bash $B/avvia-prova.sh wsjtx-build-v10 --test-mode --rig-name=laytest-v10
