#!/usr/bin/env bash
# voce 110: foto della vista MSHV con FSK441 (riga del modo: Soglia e Parziali) e verboso del periodo T/R.
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v110, chiuso da timeout dopo la foto.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v110-shots
mkdir -p "$OUT"
for size in ${@:-1440x900}; do
  NBM_TEST_GUI=1 NBM_MSPILL_DEMO=FSK441 NBM_GRAB="$OUT/fsk441-mshv-$size.png" NBM_GRAB_SIZE="$size" NBM_GRAB_VIEW=mshv NBM_GRAB_AUDIO_OK=1 \
    timeout 45 bash $B/avvia-prova.sh wsjtx-build-v110 --test-mode --rig-name=prova-v110 > "$OUT/avvio-$size.txt" 2>&1
  ls -la "$OUT/fsk441-mshv-$size.png" 2>&1
done
