#!/usr/bin/env bash
# voce 108: foto della finestra principale (vista normale) nelle lingue nuove, dopo le traduzioni.
# Uso: bash foto-v108.sh <prima|dopo> [lingua ...] (di serie cs e ar). Avvio SOLO con avvia-prova.sh
# --test-mode --rig-name=prova-v108, chiuso da timeout dopo la foto.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v108-shots/$1; shift
mkdir -p "$OUT"
for lang in ${@:-cs ar}; do
  NBM_TEST_GUI=1 NBM_GRAB="$OUT/principale-$lang-1366x768.png" NBM_GRAB_SIZE=1366x768 NBM_GRAB_VIEW=normal NBM_GRAB_AUDIO_OK=1 \
    timeout 30 bash $B/avvia-prova.sh wsjtx-build-v108 --test-mode --rig-name=prova-v108 --language $lang > "$OUT/avvio-$lang.txt" 2>&1
  ls -la "$OUT/principale-$lang-1366x768.png" 2>&1
done
