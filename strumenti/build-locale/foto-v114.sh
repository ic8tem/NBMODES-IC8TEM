#!/usr/bin/env bash
# voce 114: foto della finestra Filtri con la pillola «nascondi il mio continente» spenta (di serie) e accesa
# (NBM_FILTER_HIDEMINE_DEMO, solo per la foto: la finestra si chiude senza salvare).
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v114, sempre dentro timeout.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v114-shots; BUILD=${1:-wsjtx-build-v114}
mkdir -p "$OUT"
NBM_TEST_GUI=1 NBM_FILTER_DEMO=1 NBM_FILTER_GRAB="$OUT/filtri-spenta.png" \
  timeout 40 bash $B/avvia-prova.sh $BUILD --test-mode --rig-name=prova-v114 > "$OUT/avvio-spenta.txt" 2>&1
NBM_TEST_GUI=1 NBM_FILTER_DEMO=1 NBM_FILTER_HIDEMINE_DEMO=1 NBM_FILTER_GRAB="$OUT/filtri-accesa.png" \
  timeout 40 bash $B/avvia-prova.sh $BUILD --test-mode --rig-name=prova-v114 > "$OUT/avvio-accesa.txt" 2>&1
ls -la "$OUT"/*.png
