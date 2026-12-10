#!/usr/bin/env bash
# voce 106: foto di Impostazioni › Frequenze con l'aiuto sul segno dell'offset del transverter e l'anteprima
# «la radio andrà a X MHz», per una riga 3cm (radio a 144 MHz, offset -10224 MHz), 2m (radio a 28 MHz, -116 MHz)
# e un segno sbagliato (2m a -1000 MHz: la radio andrebbe sotto zero). In italiano (--language it).
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v106 e NBM_TEST_NO_TX, chiuso da timeout;
# le Impostazioni si chiudono con Annulla (niente salvato).
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v106-shots/${1:-dopo}; shift
mkdir -p "$OUT"
unset QT_QPA_PLATFORM
export NBM_TEST_NO_TX=1
for st in "3cm:-10224000000:3cm" "2m:-116000000:2m-da-28" "2m:-1000000000:2m-segno-sbagliato"; do
  band=${st%%:*}; rest=${st#*:}; off=${rest%%:*}; tag=${rest#*:}
  NBM_TEST_GUI=1 NBM_GRAB="$OUT/principale-$tag.png" NBM_GRAB_SIZE=1366x768 NBM_GRAB_VIEW=freqsettings NBM_GRAB_EXTRA=4000 \
    NBM_GRAB_STATION="$band:$off" NBM_GRAB_SETTINGS="$OUT/impostazioni-$tag.png" NBM_GRAB_AUDIO_OK=1 \
    timeout 45 bash $B/avvia-prova.sh wsjtx-build-v106 --test-mode --rig-name=prova-v106 --language it > "$OUT/avvio-$tag.txt" 2>&1
  ls -la "$OUT/impostazioni-$tag.png" 2>&1; cat "$OUT/impostazioni-$tag.png.txt" 2>&1
done
