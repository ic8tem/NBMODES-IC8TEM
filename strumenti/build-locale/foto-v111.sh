#!/usr/bin/env bash
# voce 111: foto della vista normale (1920x1080, 1816x1000, 1440x900) e delle altre tre viste.
# Uso: bash foto-v111.sh <cartella-foto> [build]. Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v111.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v111-shots/$1; BUILD=${2:-wsjtx-build-v111}
LOG="/c/Users/IC8TEM/AppData/Local/qttest/NBMODES-IC8TEM - prova-v111 - test/NBMODES-verbose.log"
mkdir -p "$OUT"
shot () {  # vista misura
  n=$(wc -l < "$LOG" 2>/dev/null || echo 0)
  NBM_TEST_GUI=1 NBM_GRAB="$OUT/$1-$2.png" NBM_GRAB_SIZE="$2" NBM_GRAB_VIEW=$1 NBM_LAYOUT_DEBUG=15000 NBM_GRAB_AUDIO_OK=1 \
    timeout 30 bash $B/avvia-prova.sh $BUILD --test-mode --rig-name=prova-v111 > "$OUT/avvio-$1-$2.txt" 2>&1
  tail -n +$((n+1)) "$LOG" 2>/dev/null | grep -a "LAYOUTDBG\|voce 111\|sotto i volumi\|posto di prima" > "$OUT/layoutdbg-$1-$2.txt"
  ls -la "$OUT/$1-$2.png" 2>&1
}
for s in ${SIZES:-1920x1080 1816x1000 1440x900}; do shot normal $s; done
for v in ${VIEWS:-compact mshv jtdx}; do shot $v 1816x1000; done
