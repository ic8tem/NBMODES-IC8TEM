#!/usr/bin/env bash
# prova a vista della sessione v60c-1366: run-v60-test.sh <cartella png> <LxA finestra> <viste> ; due istanze laytest e laytest2
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 NBM_GRAB_SIZE="$2" NBM_GRAB_VIEW="$3"
mkdir -p "$1"
cd $B/${BUILDDIR:-wsjtx-build-v60c}
R=(${RIGS:-laytest-60c-a laytest-60c-b}); for r in "${R[@]}"; do
  v="$3"; [ "$r" = "${R[1]}" ] && v="${VIEW2:-$3}"; NBM_GRAB_VIEW="$v" NBM_GRAB="$1/$r.png" NBM_GRAB_SPECTRUM="$1/$r-spettro.png" timeout ${WAIT:-45} ./nbmodes.exe --test-mode --rig-name=$r $EXTRA &
  sleep 2
done
wait
