#!/usr/bin/env bash
# voce 112: FT8 Activity con un solo comando e auto-mercoledi'. Tre avvii con la data finta (NBM_FT8ACT_NOW, solo in
# --test-mode) e l'ini di prova con [NBM] Ft8Activity=true:
#   mer 16/12/2026 18:00 UTC -> comando acceso da solo, scheda FT8 Activity visibile, inizio serata 17:00 UTC
#   gio 17/12/2026 18:00 UTC -> spenta per oggi senza salvare (Ft8Activity resta true), scheda nascosta
#   mer 16/12/2026 21:30 UTC con «Stop a fine orario» e serata gia' chiusa -> acceso all'avvio, al primo minuto spento
# Uso: bash foto-v112.sh [build]. Avvio SOLO con avvia-prova.sh --test-mode --rig-name=prova-v112, dentro timeout.
B=/c/Users/IC8TEM/Documents/NBMODES-build
OUT=$B/v112-shots; BUILD=${1:-wsjtx-build-v112}
DIR="/c/Users/IC8TEM/AppData/Local/qttest/NBMODES-IC8TEM - prova-v112 - test"
INI="$DIR/NBMODES-IC8TEM - prova-v112 - test.ini"
LOG="$DIR/NBMODES-verbose.log"
BASE="/c/Users/IC8TEM/AppData/Local/qttest/NBMODES-IC8TEM - prova-v132 - test/NBMODES-IC8TEM - prova-v132 - test.ini"
mkdir -p "$OUT" "$DIR"

prova () {   # nome, data finta, secondi, chiavi [NBM] in piu'
  local nome=$1 ora=$2 sec=$3 extra=$4   # extra: chiave=valore separate da spazi
  node $B/foto-v112-ini.js "$BASE" "$INI" 'Ft8Activity=true' 'Ft8ActivityCutoff=2026-12-09T17:00:00Z' $extra
  local n; n=$(wc -l < "$LOG" 2>/dev/null || echo 0)
  NBM_TEST_GUI=1 NBM_GRAB="$OUT/$nome.png" NBM_GRAB_SIZE=${SIZE:-1600x1400} NBM_GRAB_VIEW=normal NBM_GRAB_AUDIO_OK=1 \
    NBM_FT8ACT_NOW="$ora" \
    timeout "$sec" bash $B/avvia-prova.sh $BUILD --test-mode --rig-name=prova-v112 > "$OUT/avvio-$nome.txt" 2>&1
  tail -n +$((n+1)) "$LOG" 2>/dev/null | grep -a "FT8 Activity" > "$OUT/log-$nome.txt"
  echo "== $nome ($ora)"; ls -la "$OUT/$nome.png" 2>&1; cat "$OUT/log-$nome.txt"
  grep -a "^Ft8Activity=" "$INI"
}

prova mercoledi 2026-12-16T18:00:00 30 ''
prova giovedi 2026-12-17T18:00:00 30 ''
prova fine-orario 2026-12-16T21:30:00 80 'Activity\Confine=true Activity\AskedFor=2026-12-16'
