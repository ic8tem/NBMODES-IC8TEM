#!/usr/bin/env bash
# prova a vista della voce 88: run-v88-test.sh <cartella png> <lingua it|de> <a-capo 1|0> [azione da aprire]
# fotografa i fumetti piu' lunghi (NBM_TIP_SHOTS) della finestra principale o di quella aperta dall'azione
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_TIP_SHOTS="$(cygpath -w "$1")" NBM_TIP_COUNT=${COUNT:-3} NBM_TIP_QUIT=1 NBM_GRAB_SIZE=${SIZE:-1600x900}
[ "$3" = 0 ] && export NBM_TIP_WRAP=0
[ -n "$4" ] && export NBM_TIP_ACTION="$4"
mkdir -p "$1"

timeout ${WAIT:-60} bash $B/avvia-prova.sh wsjtx-build-v88 --test-mode --rig-name=laytest-v88 --language "$2"
echo "uscita $?"
