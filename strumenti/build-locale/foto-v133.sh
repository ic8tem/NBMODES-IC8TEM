#!/usr/bin/env bash
# voce 133: foto della finestra ⚙ di Caccia W&P+ con la spunta «Quando chiamo CQ, rispondi a tutti», del menu ☰ e
# prova a vista (NBM_WP133). Uso: bash foto-v133.sh [cartella]
# Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v133 e SEMPRE con NBM_TEST_NO_TX (la TX non parte mai),
# chiuso da timeout.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v133-shots/${1:-dopo}
mkdir -p "$OUT"
unset QT_QPA_PLATFORM
export NBM_TEST_NO_TX=1
# nominativo e locatore di prova (finti) nella configurazione di prova: servono per la risposta finta al mio CQ
INI="/c/Users/IC8TEM/AppData/Local/qttest/NBMODES-IC8TEM - prova-v133 - test/NBMODES-IC8TEM - prova-v133 - test.ini"
for v in normal normal compact; do   # la prima volta crea la configurazione di prova
  if [ -f "$INI" ] && ! grep -q "^MyCall=IZ0TST" "$INI"; then sed -i "s/^\[Configuration\]$/[Configuration]\nMyCall=IZ0TST\nMyGrid=JN61/" "$INI"; fi
  NBM_TEST_GUI=1 NBM_GRAB_SIZE=1366x768 NBM_GRAB_VIEW=$v NBM_GRAB="$OUT/vista-$v.png" \
    NBM_WP133="$OUT/prova-v133-$v.txt" NBM_WP133_PNG="$OUT/finestra-wp-$v.png" \
    timeout 45 bash $B/avvia-prova.sh wsjtx-build-v133 --test-mode --rig-name=prova-v133 > "$OUT/avvio-$v.txt" 2>&1
  echo "== vista $v"; cat "$OUT/prova-v133-$v.txt" 2>&1
done
