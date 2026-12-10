#!/usr/bin/env bash
# voce 95: foto della vista MSHV in MSK144. Uso: bash foto-v95.sh <prima|dopo> [LxA ...]
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v95, chiuso da timeout dopo la foto.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v95-shots/$1; shift
mkdir -p "$OUT"
for s in "${@:-1920x1080 1600x1000 1366x768}"; do
  for size in $s; do
    NBM_TEST_GUI=1 NBM_GRAB="$OUT/mshv-msk144-$size.png" NBM_GRAB_SIZE="$size" NBM_GRAB_VIEW="mshv,msk144" \
      timeout 40 bash $B/avvia-prova.sh wsjtx-build-v95 --test-mode --rig-name=prova-v95 > "$OUT/avvio-$size.txt" 2>&1
    ls -la "$OUT/mshv-msk144-$size.png" 2>&1
  done
done
