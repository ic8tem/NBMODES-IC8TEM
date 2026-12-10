#!/usr/bin/env bash
# voce 99: foto delle quattro viste (W&P e Locatori) e prova NBM_WP_CHECK. Uso: bash foto-v99.sh [cartella] [LxA ...]
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v99, chiuso da timeout dopo la foto.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v99-shots/${1:-dopo}; shift
mkdir -p "$OUT"
unset QT_QPA_PLATFORM
for size in ${@:-1920x1080 1366x768}; do
  for v in normal compact mshv jtdx; do
    NBM_TEST_GUI=1 NBM_GRAB="$OUT/$v-$size.png" NBM_GRAB_SIZE="$size" NBM_GRAB_VIEW="$v" \
      timeout 45 bash $B/avvia-prova.sh wsjtx-build-v99 --test-mode --rig-name=prova-v99 > "$OUT/avvio-$v-$size.txt" 2>&1
    ls -la "$OUT/$v-$size.png" 2>&1
  done
  # prova delle quattro viste + albero dei menu
  NBM_TEST_GUI=1 NBM_GRAB_SIZE="$size" NBM_GRAB="$OUT/fine-prova-$size.png" NBM_WP_CHECK="$OUT/prova-wp-$size.txt" \
    NBM_MENU_DUMP="$OUT/menu-$size.txt" \
    timeout 75 bash $B/avvia-prova.sh wsjtx-build-v99 --test-mode --rig-name=prova-v99 > "$OUT/avvio-prova-$size.txt" 2>&1
  cat "$OUT/prova-wp-$size.txt" 2>&1
done
