#!/usr/bin/env bash
# IC8TEM-Claude (23/12, voce 706, seguito): compila NBMODES con QMAP; se cosi' non riesce, riprova senza QMAP. Su Windows a
# 32 bit, Linux, Arch e Mac QMAP si compila per la prima volta il giorno della pubblicazione: se e' lui a non andare,
# NBMODES deve uscire lo stesso. La seconda volta si rifa' solo quello che manca, e un avviso resta in cima alla run.
# Se WSJT_SKIP_QMAP e' gia' ON (l'interruttore in ogni workflow e PKGBUILD) si compila una volta sola.
#
# Uso: compila-qmap.sh <cartella gia' configurata> <cmake per configurare> [altre opzioni di «cmake --build»...]
# Bash 3.2 (quella di macOS).
set -uo pipefail

[ $# -ge 2 ] || { echo "uso: compila-qmap.sh <cartella> <cmake> [opzioni...]" >&2; exit 2; }
cartella=$1; configura=$2; shift 2

cmake --build "$cartella" "$@" && exit 0
uscita=$?
if grep -q '^WSJT_SKIP_QMAP:[A-Z]*=ON' "$cartella/CMakeCache.txt"; then exit "$uscita"; fi

echo "=== compilazione non riuscita: si riprova senza QMAP ==="
"$configura" -DWSJT_SKIP_QMAP=ON "$cartella" || exit 1
if ! cmake --build "$cartella" "$@"; then
  echo "::error::NBMODES non si compila nemmeno senza QMAP: il guasto non e' (solo) di QMAP"
  exit 1
fi
echo "::warning title=Pacchetto SENZA QMAP::NBMODES si compila solo senza QMAP: errori nel registro della compilazione. Correggere tabella e manuale (docs/MAP65-QMAP-DA-SDR.md, voce 706)."
