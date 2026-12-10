#!/usr/bin/env bash
# prova a vista della voce 40: run-v40-test.sh <png> <LxA finestra> [vista]; una sola istanza laytest-v40
B=/c/Users/IC8TEM/Documents/NBMODES-build
export NBM_TEST_GUI=1 NBM_TXCALLSME_DEMO=1 NBM_GRAB_SIZE="$2" NBM_GRAB="$1"
[ -n "$3" ] && export NBM_GRAB_VIEW="$3"
timeout ${WAIT:-45} bash $B/avvia-prova.sh wsjtx-build-v40 --test-mode --rig-name=laytest-v40
