#!/usr/bin/env bash
# voce 102: foto della finestra «Collaudo guidato IC-7300 (HF)». Uso: bash foto-v102.sh [lingua]
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v102, chiuso da timeout dopo le foto.
# NBM_IC7300_DEMO apre la finestra dopo 5 s, mette esiti finti e salva 4 immagini; nessun comando verso la radio.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v102-shots/${1:-it}
mkdir -p "$OUT"
LANG_ARG=${1:+--language=$1}
NBM_TEST_GUI=1 NBM_IC7300_DEMO="$(cygpath -w "$OUT")" NBM_GRAB="$(cygpath -w "$OUT/finestra-principale.png")" NBM_GRAB_SIZE=1366x768 NBM_GRAB_AUDIO_OK=1 \
  timeout 40 bash $B/avvia-prova.sh wsjtx-build-v102 --test-mode --rig-name=prova-v102 $LANG_ARG > "$OUT/avvio.txt" 2>&1
ls -la "$OUT"
