#!/usr/bin/env bash
# voce 101: collaudo a vista di W&P e del tasto destro su Abilita TX (aggancio) nelle quattro viste, a 1920x1080 e 1366x768,
# e W&P con il WAV FT8 di esempio. Uso: bash foto-v101.sh [cartella] [LxA ...]
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v101 e SEMPRE con NBM_TEST_NO_TX (la TX non parte mai),
# chiuso da timeout.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v101-shots/${1:-dopo}; shift
mkdir -p "$OUT"
unset QT_QPA_PLATFORM
export NBM_TEST_NO_TX=1
# nominativo e locatore di prova (finti) nella configurazione di prova: senza, Tx1 resta «<DX>» e la chiamata non si vede
INI="/c/Users/IC8TEM/AppData/Local/qttest/NBMODES-IC8TEM - prova-v101 - test/NBMODES-IC8TEM - prova-v101 - test.ini"
if [ -f "$INI" ] && ! grep -q "^MyCall=IZ0TST" "$INI"; then sed -i "s/^\[Configuration\]$/[Configuration]\nMyCall=IZ0TST\nMyGrid=JN61/" "$INI"; fi
for size in ${@:-1920x1080 1366x768}; do
  for v in normal compact mshv jtdx; do
    NBM_TEST_GUI=1 NBM_GRAB="$OUT/$v-$size.png" NBM_GRAB_SIZE="$size" NBM_GRAB_VIEW="$v" \
      timeout 45 bash $B/avvia-prova.sh wsjtx-build-v101 --test-mode --rig-name=prova-v101 > "$OUT/avvio-$v-$size.txt" 2>&1
  done
  NBM_TEST_GUI=1 NBM_GRAB_SIZE="$size" NBM_GRAB="$OUT/fine-prova-$size.png" NBM_WP_CHECK="$OUT/prova-wp-$size.txt" \
    NBM_WP_SHOTS="$OUT" timeout 120 bash $B/avvia-prova.sh wsjtx-build-v101 --test-mode --rig-name=prova-v101 > "$OUT/avvio-prova-$size.txt" 2>&1
  echo "== $size"; cat "$OUT/prova-wp-$size.txt" 2>&1
done
# W&P con il WAV FT8 di esempio (si decodifica il file dopo 000000_000000.wav), in ognuna delle quattro viste
for v in normal compact mshv jtdx; do
  NBM_TEST_GUI=1 NBM_GRAB_SIZE=1366x768 NBM_GRAB_VIEW=$v NBM_GRAB="$OUT/wav-$v-vista.png"     NBM_TEST_WAVSTART="$B/v101-prove/wav/000000_000000.wav" NBM_TEST_WAVDELAY_S=14     NBM_WP_WAV="$OUT/prova-wp-wav-$v.txt" NBM_WP_WAV_PNG="$OUT/wp-wav-$v"     timeout 150 bash $B/avvia-prova.sh wsjtx-build-v101 --test-mode --rig-name=prova-v101 > "$OUT/avvio-wav-$v.txt" 2>&1
  echo "== WAV $v"; cat "$OUT/prova-wp-wav-$v.txt" 2>&1
done
