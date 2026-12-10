#!/usr/bin/env bash
# voce 104: foto della vista compatta G19 a 750, 960 e 1366 px, in italiano e in tedesco.
# Uso: bash foto-v104.sh <prima|dopo> [LxA ...]. Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v104,
# chiuso da timeout dopo la foto. Le righe LAYOUTDBG (fascia) si copiano dal log verbose di prova accanto alla foto.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v104-shots/$1; shift
LOG="/c/Users/IC8TEM/AppData/Local/qttest/NBMODES-IC8TEM - prova-v104 - test/NBMODES-verbose.log"
mkdir -p "$OUT"
for size in ${@:-750x768 960x768 1366x768}; do
  for lang in it de; do
    n=$(wc -l < "$LOG" 2>/dev/null || echo 0)
    NBM_TEST_GUI=1 NBM_GRAB="$OUT/compatta-$lang-$size.png" NBM_GRAB_SIZE="$size" NBM_GRAB_VIEW=compact NBM_LAYOUT_DEBUG=15000 NBM_GRAB_AUDIO_OK=1 \
      timeout 30 bash $B/avvia-prova.sh wsjtx-build-v104 --test-mode --rig-name=prova-v104 --language $lang > "$OUT/avvio-$lang-$size.txt" 2>&1
    tail -n +$((n+1)) "$LOG" 2>/dev/null | grep -a "LAYOUTDBG fascia\|LAYOUTDBG finestra" > "$OUT/layoutdbg-$lang-$size.txt"
    ls -la "$OUT/compatta-$lang-$size.png" 2>&1
  done
done
