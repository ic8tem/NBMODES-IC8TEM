#!/usr/bin/env bash
# prova a vista della voce 39: run-v39-test.sh <cartella png> [L] [A] [linguette] ; una foto per linguetta delle Impostazioni
# (aggancio NBM_SETTINGS_DEMO/NBM_SETTINGS_GRAB, apertura vera da File › Impostazioni); avvio sempre con avvia-prova.sh
B=/c/Users/IC8TEM/Documents/NBMODES-build
mkdir -p "$1"
for i in ${4:-0 1 2 3 4 5 6 7 8 9}; do
  NBM_TEST_GUI=1 NBM_SETTINGS_DEMO=$i NBM_SETTINGS_GRAB="$(cygpath -w "$1")\tab_$i.png" NBM_SETTINGS_W=${2:-1350} NBM_SETTINGS_H=${3:-720} \
    timeout ${WAIT:-40} "$B/avvia-prova.sh" wsjtx-build-v39 --test-mode --rig-name=${RIG:-laytest-v39}
  echo "linguetta $i uscita $?"
done
