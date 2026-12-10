#!/usr/bin/env bash
# voce 98: foto della disposizione JTDX. Uso: bash foto-v98.sh <prima|dopo> [LxA ...]
# Due modi per misura: avvio diretto in JTDX (NBM_GRAB_VIEW=jtdx) e passaggio compatta -> JTDX dal menu (compact,jtdx),
# come IZ7NLJ. Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v98, chiuso da timeout dopo la foto.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v98-shots/$1; shift
mkdir -p "$OUT"
for size in ${@:-1440x900 1366x768 1920x1080}; do
  for way in "jtdx:diretta" "compact,jtdx:da-compatta"; do
    views=${way%%:*}; tag=${way##*:}
    NBM_TEST_GUI=1 NBM_GRAB="$OUT/jtdx-$tag-$size.png" NBM_GRAB_SIZE="$size" NBM_GRAB_VIEW="$views" NBM_LAYOUT_DEBUG=11000 NBM_GRAB_AUDIO_OK=1 \
      timeout 45 bash $B/avvia-prova.sh wsjtx-build-v98 --test-mode --rig-name=prova-v98 > "$OUT/avvio-$tag-$size.txt" 2>&1
    ls -la "$OUT/jtdx-$tag-$size.png" 2>&1
  done
done
