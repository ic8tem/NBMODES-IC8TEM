#!/usr/bin/env bash
# IC8TEM-Claude (29/12, voce 816, IC8TEM: «per la 1.18 voglio queste distribuzioni»): prova minima uguale per ogni
# pacchetto, con i soli file del pacchetto:
#   1. NBMODES parte senza schermo (offscreen), arriva alla finestra pronta e si chiude da solo;
#   2. il decoder legge il campione pubblico samples/FT8/210703_133430.wav e da' le righe attese.
# Righe attese: test/fixtures/ft8_210703_133430.expected.txt (14, uguali col decoder della 1.17.0 su Windows). Conta il
# messaggio, non dB, DT e Hz, che cambiano di un'unita' da un processore all'altro. Niente radio, niente TX.
#
# Uso: prova-pacchetto.sh <cartella bin del programma> [righe minime, di serie 14]
#   NBM_PIATTAFORMA=<nome>  piattaforma di Qt (di serie offscreen; vuota = quella del sistema)
#   NBM_SOLO_DECODER=1      solo la decodifica (sistemi senza X11)
#   NBM_LANCIA=<comando>    da mettere davanti ai programmi (per esempio il lanciatore del portatile)
# Bash 3.2 (quella di macOS) e Git Bash su Windows.
set -uo pipefail

BIN=$(cd "${1:?cartella bin del programma}" && pwd) || exit 1   # assoluta: la decodifica gira in un'altra cartella
MINIME=${2:-14}
QUI=$(cd "$(dirname "$0")/../.." && pwd)
CAMPIONE="$QUI/samples/FT8/210703_133430.wav"
ATTESE="$QUI/test/fixtures/ft8_210703_133430.expected.txt"
ko=0

errore () { echo "::error::prova del pacchetto: $*"; ko=1; }
# le ultime righe anche negli avvisi della run: i registri interi GitHub li mostra solo a chi e' collegato
coda () { tail -n 30 "$1"; echo "::error::$(tail -n 8 "$1" | tr -d '\r' | cut -c1-300 | sed 's/%/%25/g' | awk '{printf "%s%%0A", $0}')"; }

programma () {   # primo nome che esiste
  local n
  for n in "$@"; do [ -f "$BIN/$n" ] && { echo "$BIN/$n"; return 0; }; done
  return 1
}

# con un limite di tempo dove «timeout» c'e' (su macOS no: li' lo mette il passo della run)
limite () {
  local s=$1; shift
  if command -v timeout >/dev/null 2>&1; then timeout "$s" "$@"; else "$@"; fi
}

[ -s "$CAMPIONE" ] && [ -s "$ATTESE" ] || { errore "mancano il campione o le righe attese in $QUI"; exit 1; }
NBMODES=$(programma nbmodes nbmodes.exe wsjtx) || { errore "manca nbmodes in $BIN"; exit 1; }
JT9=$(programma nbmodes-decoder nbmodes-decoder.exe jt9) || { errore "manca il decoder in $BIN"; exit 1; }
T=$(mktemp -d) || exit 1
trap 'rm -rf "$T"' EXIT

echo "== decodifica: $JT9"
# percorsi di Windows per i programmi di Windows
SAMPLE_DIR="$T"; WAV="$T/210703_133430.wav"
cp "$CAMPIONE" "$WAV"
if command -v cygpath >/dev/null 2>&1; then SAMPLE_DIR=$(cygpath -m "$T"); WAV="$SAMPLE_DIR/210703_133430.wav"; fi
# shellcheck disable=SC2086
( cd "$T" && OMP_STACKSIZE=16M limite 180 ${NBM_LANCIA:-} "$JT9" -8 -d 1 -a "$SAMPLE_DIR" -t "$SAMPLE_DIR" "$WAV" ) > "$T/uscita.txt" 2>&1
rc=$?
messaggi () { tr -d '\r' | sed -n 's/^[0-9]\{6\} .* ~  *//p' | sed 's/ *$//' | sort -u; }
messaggi < "$ATTESE" > "$T/attese"
messaggi < "$T/uscita.txt" > "$T/lette"
trovate=$(comm -12 "$T/attese" "$T/lette" | wc -l | tr -d ' ')
totale=$(wc -l < "$T/attese" | tr -d ' ')
echo "righe attese trovate: $trovate di $totale (minimo $MINIME)"
if [ "$trovate" -lt "$totale" ]; then echo "mancano:"; comm -23 "$T/attese" "$T/lette"; fi
if [ "$rc" -ne 0 ]; then errore "il decoder e' uscito con $rc"; coda "$T/uscita.txt"; fi
if [ "$trovate" -lt "$MINIME" ]; then errore "decodificate $trovate righe attese, minimo $MINIME"; tail -n 30 "$T/uscita.txt"; fi

[ "${NBM_SOLO_DECODER:-0}" = 1 ] && { echo "avvio di NBMODES non provato qui (NBM_SOLO_DECODER)"; exit $ko; }
echo "== avvio: $NBMODES"
PIATTAFORMA=${NBM_PIATTAFORMA-offscreen}
if [ -n "$PIATTAFORMA" ]; then export QT_QPA_PLATFORM="$PIATTAFORMA"; fi
# shellcheck disable=SC2086
limite 180 ${NBM_LANCIA:-} "$NBMODES" --startup-smoke-test --rig-name CI-PACCHETTO > "$T/avvio.txt" 2>&1
rc=$?
if [ "$rc" -eq 0 ] && grep -q "close accepted" "$T/avvio.txt"; then
  echo "NBMODES parte e si chiude da solo"
elif [ "$rc" -eq 0 ] && command -v cygpath >/dev/null 2>&1; then
  # programma con finestre su Windows: quello che scrive non arriva sempre alla console, l'uscita 0 si'
  echo "NBMODES parte e si chiude da solo (uscita 0)"
else
  errore "NBMODES non arriva alla finestra pronta (uscita $rc)"
  coda "$T/avvio.txt"
fi
exit $ko
