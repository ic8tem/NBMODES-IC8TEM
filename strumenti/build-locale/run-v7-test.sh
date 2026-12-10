#!/usr/bin/env bash
# prova a vista della voce 7 (Hound automatico): Fox finto, periodo finto, niente radio e niente TX
B=/c/Users/IC8TEM/Documents/NBMODES-build
export NBM_TEST_GUI=1 NBM_HOUND_DEMO=1 NBM_HOUND_DEMO_GRAB="$1"
timeout ${WAIT:-60} bash $B/avvia-prova.sh wsjtx-build-v7 --test-mode --rig-name=laytest-v7
