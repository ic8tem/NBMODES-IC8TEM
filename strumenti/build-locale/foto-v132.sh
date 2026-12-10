#!/usr/bin/env bash
# voce 132: foto della vista normale (1920x1080, 1440x900) con la barra orizzontale di Attivita' di banda spostata a
# destra e righe nuove (NBM_HSCROLL_DEMO + NBM_CALLSME_DEMO). Uso: bash foto-v132.sh <cartella-foto> [build].
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v132.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v132-shots/$1; BUILD=${2:-wsjtx-build-v132}
LOG="/c/Users/IC8TEM/AppData/Local/qttest/NBMODES-IC8TEM - prova-v132 - test/NBMODES-verbose.log"
mkdir -p "$OUT"
for s in ${SIZES:-1920x1080 1440x900}; do
  n=$(wc -l < "$LOG" 2>/dev/null || echo 0)
  NBM_TEST_GUI=1 NBM_GRAB="$OUT/normal-$s.png" NBM_GRAB_SIZE="$s" NBM_GRAB_VIEW=normal NBM_GRAB_AUDIO_OK=1 \
    NBM_CALLSME_DEMO=1 NBM_HSCROLL_DEMO=1 \
    timeout 30 bash $B/avvia-prova.sh $BUILD --test-mode --rig-name=prova-v132 > "$OUT/avvio-$s.txt" 2>&1
  tail -n +$((n+1)) "$LOG" 2>/dev/null | grep -a "voce 132" > "$OUT/log-$s.txt"
  ls -la "$OUT/normal-$s.png" 2>&1; cat "$OUT/log-$s.txt"
done
