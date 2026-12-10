#!/usr/bin/env bash
# voce 100: foto della colonna Stato/Code/Decodifica in finestra separata. Uso: bash foto-v100.sh [cartella] [LxA ...]
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v100(w), chiuso da timeout dopo la foto.
# prova-v100  = voce spenta (deve restare tutto come prima)
# prova-v100w = voce accesa dal menu (asidewin); la scelta resta nelle impostazioni di prova: il giro dopo parte gia' staccata
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v100-shots/${1:-dopo}; shift
mkdir -p "$OUT"
unset QT_QPA_PLATFORM
for size in ${@:-1920x1080 1366x768}; do
  for v in normal compact mshv jtdx; do
    NBM_TEST_GUI=1 NBM_GRAB="$OUT/spenta-$v-$size.png" NBM_GRAB_SIZE="$size" NBM_GRAB_VIEW="$v" \
      timeout 45 bash $B/avvia-prova.sh wsjtx-build-v100 --test-mode --rig-name=prova-v100 > "$OUT/avvio-spenta-$v-$size.txt" 2>&1
    NBM_TEST_GUI=1 NBM_GRAB="$OUT/finestra-$v-$size.png" NBM_GRAB_ASIDE="$OUT/finestra-$v-$size-schede.png" NBM_GRAB_SIZE="$size" \
      NBM_GRAB_VIEW="$v,asidewin" \
      timeout 45 bash $B/avvia-prova.sh wsjtx-build-v100 --test-mode --rig-name=prova-v100w > "$OUT/avvio-finestra-$v-$size.txt" 2>&1
    ls -la "$OUT"/*-$v-$size*.png 2>&1
  done
done
# di nuovo dentro (asidein): la colonna torna nella finestra principale
NBM_TEST_GUI=1 NBM_GRAB="$OUT/rientro-normal.png" NBM_GRAB_SIZE=1920x1080 NBM_GRAB_VIEW="normal,asidein" \
  timeout 45 bash $B/avvia-prova.sh wsjtx-build-v100 --test-mode --rig-name=prova-v100w > "$OUT/avvio-rientro.txt" 2>&1
ls -la "$OUT/rientro-normal.png"
