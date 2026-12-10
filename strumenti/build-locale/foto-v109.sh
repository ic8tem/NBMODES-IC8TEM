#!/usr/bin/env bash
# voce 109: foto di Attivita' di banda con righe lunghe (NBM_BAND_DEMO), vista normale e JTDX, a 1366x768 e 1920x1080,
# col carattere delle decodifiche di serie e con Courier New 14 grassetto (come i tester).
# Uso: bash foto-v109.sh <prima|dopo> [LxA ...]
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v109, SEMPRE con NBM_TEST_NO_TX, chiuso da timeout.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v109-shots/$1; shift
mkdir -p "$OUT"
unset QT_QPA_PLATFORM
export NBM_TEST_NO_TX=1
INI="/c/Users/IC8TEM/AppData/Local/qttest/NBMODES-IC8TEM - prova-v109 - test/NBMODES-IC8TEM - prova-v109 - test.ini"
# primo avvio: crea la configurazione di prova
[ -f "$INI" ] || NBM_TEST_GUI=1 timeout 20 bash $B/avvia-prova.sh wsjtx-build-v109 --test-mode --rig-name=prova-v109 > "$OUT/avvio-primo.txt" 2>&1
# nominativo e locatore di prova (finti)
if [ -f "$INI" ] && ! grep -q "^MyCall=IZ0TST" "$INI"; then sed -i "s/^\[Configuration\]$/[Configuration]\nMyCall=IZ0TST\nMyGrid=JN61/" "$INI"; fi
for font in serie courier14; do
  sed -i '/^DecodedTextFont=/d' "$INI"
  [ $font = courier14 ] && sed -i 's/^\[Configuration\]$/[Configuration]\nDecodedTextFont="Courier New,14,-1,5,75,0,0,0,0,0"/' "$INI"
  for size in ${@:-1366x768 1920x1080}; do
    for v in normal jtdx; do
      NBM_TEST_GUI=1 NBM_BAND_DEMO=1 NBM_GRAB="$OUT/$v-$font-$size.png" NBM_GRAB_SIZE="$size" NBM_GRAB_VIEW="$v" NBM_GRAB_AUDIO_OK=1 \
        NBM_LAYOUT_DEBUG=15000 timeout 30 bash $B/avvia-prova.sh wsjtx-build-v109 --test-mode --rig-name=prova-v109 > "$OUT/avvio-$v-$font-$size.txt" 2>&1
      ls -la "$OUT/$v-$font-$size.png" 2>&1
    done
  done
done
sed -i '/^DecodedTextFont=/d' "$INI"
