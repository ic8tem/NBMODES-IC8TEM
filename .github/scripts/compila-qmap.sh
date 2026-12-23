#!/usr/bin/env bash
# IC8TEM-Claude (23/12, voce 706, seguito): compila NBMODES con QMAP; se cosi' non riesce, riprova senza QMAP. Su Windows a
# 32 bit, Linux, Arch e Mac QMAP si compila per la prima volta il giorno della pubblicazione: se e' lui a non andare,
# NBMODES deve uscire lo stesso. La seconda volta si rifa' solo quello che manca, e un avviso resta in cima alla run.
# Se WSJT_SKIP_QMAP e' gia' ON (l'interruttore in ogni workflow e PKGBUILD) si compila una volta sola.
# IC8TEM-Claude (23/12, pubblicazione della 1.13.0): gli errori del compilatore finiscono anche in un avviso della run. Il
# registro completo si legge solo con l'accesso a GitHub, gli avvisi no: cosi' si vede subito quale file non va.
#
# Uso: compila-qmap.sh <cartella gia' configurata> <cmake per configurare> [altre opzioni di «cmake --build»...]
# Bash 3.2 (quella di macOS).
set -uo pipefail

[ $# -ge 2 ] || { echo "uso: compila-qmap.sh <cartella> <cmake> [opzioni...]" >&2; exit 2; }
cartella=$1; configura=$2; shift 2
registro=$(mktemp "${TMPDIR:-/tmp}/compila-qmap.XXXXXX") || exit 2
trap 'rm -f "$registro"' EXIT

compila() {
  cmake --build "$cartella" "$@" 2>&1 | tee "$registro"
  return "${PIPESTATUS[0]}"
}

# le righe d'errore, senza doppioni, in un solo avviso (GitHub ne mostra pochi per passo e li taglia a 4 KB)
mostra_errori() {
  local righe
  righe=$(grep -E '(error|Error):|undefined (reference|symbol)|Undefined symbols|multiple definition|cannot find -l' "$registro" \
          | awk '!v[$0]++' | cut -c1-300 | head -n "$2" | sed 's/%/%25/g' | awk '{printf "%s%%0A", $0}')
  [ -z "$righe" ] || echo "::error title=$1::$righe"
}

compila "$@" && exit 0
uscita=$?
mostra_errori "Errori di compilazione" 12
if grep -q '^WSJT_SKIP_QMAP:[A-Z]*=ON' "$cartella/CMakeCache.txt"; then exit "$uscita"; fi

echo "=== compilazione non riuscita: si riprova senza QMAP ==="
"$configura" -DWSJT_SKIP_QMAP=ON "$cartella" || exit 1
if ! compila "$@"; then
  mostra_errori "Errori di compilazione senza QMAP" 12
  echo "::error::NBMODES non si compila nemmeno senza QMAP: il guasto non e' (solo) di QMAP"
  exit 1
fi
echo "::warning title=Pacchetto SENZA QMAP::NBMODES si compila solo senza QMAP: errori nel registro della compilazione. Correggere tabella e manuale (docs/MAP65-QMAP-DA-SDR.md, voce 706)."
