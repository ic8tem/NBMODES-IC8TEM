#!/bin/bash
# IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
# pacchetti linux»): perche' esiste. La build Windows 32 bit si fa in incrocio con MXE su Linux, dove la
# BundleUtilities di CMake (fixup_bundle) non puo' girare: le DLL che servono a nbmodes.exe vanno copiate a mano.
#
# Uso: copia-dll.sh <cartella installata> <sysroot MXE, es. mxe/usr/i686-w64-mingw32.shared> [<prefisso Hamlib>]
# Copia in <cartella>/bin le DLL importate (ricorsivamente) dagli .exe e .dll trovati, prese dal sysroot MXE,
# da Qt (qt5/bin), dal runtime di gcc e da Hamlib; copia i plugin Qt in <cartella>/bin/<tipo>: senza fixup non
# si scrive qt.conf (bundle_fixup/CMakeLists.txt), e Qt cerca comunque i plugin nella cartella di nbmodes.exe.
# Le DLL di sistema di Windows (kernel32, user32, msvcrt, ...) non si trovano nel sysroot e restano fuori.
# IC8TEM-Claude (11/12, revisione della voce 290): esce con errore se manca una DLL lib*, Qt5* o icu* (sono
# sempre di MXE, mai di Windows): prima lo script lo stampava soltanto e l'installatore usciva senza la DLL.
set -euo pipefail
D="${1:?cartella installata}"; S="${2:?sysroot MXE}"; H="${3:-}"
OD="${OBJDUMP:-objdump}"
BIN="$D/bin"; mkdir -p "$BIN"
dirs=("$S/bin" "$S/qt5/bin" "$S/lib")
# runtime di gcc (libgcc_s, libstdc++, libgfortran, libgomp, libquadmath): MXE li sposta in $S/bin
# (src/gcc.mk), ma qualche versione li lascia in <MXE>/usr/lib/gcc/<target>[/<versione>]
T="$(basename "$S")"; P="$(dirname "$S")"
for g in "$P/lib/gcc/$T" "$P/lib/gcc/$T/lib" "$P/lib/gcc/$T"/*/; do
  [ -d "$g" ] && dirs+=("${g%/}")
done
[ -n "$H" ] && dirs+=("$H/bin" "$H/lib")

# plugin Qt usati da NBMODES (finestre, stili, immagini, audio, SQL per il registro)
for p in platforms styles imageformats audio mediaservice sqldrivers iconengines printsupport; do
  if [ -d "$S/qt5/plugins/$p" ]; then
    mkdir -p "$BIN/$p"
    find "$S/qt5/plugins/$p" -maxdepth 1 -iname '*.dll' ! -iname '*d.dll' -exec cp -f {} "$BIN/$p/" \;
  fi
done
# Hamlib: tutte le DLL del prefisso (se separato dal sysroot), anche quelle caricate senza import diretto
if [ -n "$H" ] && [ -d "$H/bin" ]; then
  find "$H/bin" -maxdepth 1 -iname '*.dll' -exec cp -f {} "$BIN/" \;
fi

trova() {  # nome DLL -> percorso nel sysroot (senza badare alle maiuscole)
  local n="$1" d f
  for d in "${dirs[@]}"; do
    [ -d "$d" ] || continue
    f=$(find "$d" -maxdepth 1 -iname "$n" -print -quit 2>/dev/null)
    [ -n "$f" ] && { echo "$f"; return 0; }
  done
  return 1
}

declare -A visto
coda=()
while IFS= read -r -d '' f; do coda+=("$f"); done < <(find "$D" -type f \( -iname '*.exe' -o -iname '*.dll' \) -print0)
mancanti=()
while [ ${#coda[@]} -gt 0 ]; do
  f="${coda[0]}"; coda=("${coda[@]:1}")
  while IFS= read -r n; do
    k="${n,,}"
    [ -n "${visto[$k]:-}" ] && continue
    visto[$k]=1
    if [ -e "$BIN/$n" ] || [ -n "$(find "$BIN" -maxdepth 1 -iname "$n" -print -quit)" ]; then continue; fi
    if src=$(trova "$n"); then
      cp -f "$src" "$BIN/"; coda+=("$BIN/$(basename "$src")")
    else
      mancanti+=("$n")
    fi
  done < <("$OD" -p "$f" 2>/dev/null | sed -n 's/^[[:space:]]*DLL Name: //p' | tr -d '\r')
done
rc=0
if [ ${#mancanti[@]} -gt 0 ]; then
  echo "DLL non trovate nel sysroot (dovrebbero essere di Windows):"
  printf '  %s\n' "${mancanti[@]}" | sort -u
  for n in "${mancanti[@]}"; do
    case "${n,,}" in
      lib*|qt5*|icu*) echo "ERRORE: manca $n (cercata in: ${dirs[*]})" >&2; rc=1 ;;
    esac
  done
fi
exit $rc
