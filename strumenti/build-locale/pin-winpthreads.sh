#!/bin/bash
# Copia del passo CI «Pin winpthreads compatible with Windows 7» (build-windows.yml:244-268).
set -euo pipefail
cd /c/Users/IC8TEM/Documents/NBMODES-build/work
dll=/ucrt64/bin/libwinpthread-1.dll
if ! objdump -p "$dll" | grep -q "api-ms-win-core-synch-l1-2-0"; then
  echo "libwinpthread-1.dll gia' compatibile con Windows 7"; exit 0
fi
cur=$(pacman -Q mingw-w64-ucrt-x86_64-libwinpthread | awk '{print $2}')
repo=https://repo.msys2.org/mingw/ucrt64
listing=$(curl -fsSL "$repo/")
for v in $(printf '%s\n' "$listing" | grep -o 'mingw-w64-ucrt-x86_64-libwinpthread-[^"<>]*-any\.pkg\.tar\.zst' \
           | sed -E 's/^mingw-w64-ucrt-x86_64-libwinpthread-(.*)-any\.pkg\.tar\.zst$/\1/' | sort -uV -r); do
  [ "$v" = "$cur" ] && continue
  [ "$(printf '%s\n%s\n' "$v" "$cur" | sort -V | head -1)" = "$v" ] || continue
  echo "provo winpthreads $v (installata $cur)"
  curl -fsSLO "$repo/mingw-w64-ucrt-x86_64-libwinpthread-$v-any.pkg.tar.zst" || continue
  curl -fsSLO "$repo/mingw-w64-ucrt-x86_64-winpthreads-$v-any.pkg.tar.zst" || continue
  pacman -Udd --noconfirm "mingw-w64-ucrt-x86_64-libwinpthread-$v-any.pkg.tar.zst" "mingw-w64-ucrt-x86_64-winpthreads-$v-any.pkg.tar.zst"
  rm -f mingw-w64-ucrt-x86_64-*winpthread*-any.pkg.tar.zst
  if ! objdump -p "$dll" | grep -q "api-ms-win-core-synch-l1-2-0"; then
    echo "winpthreads bloccata a $v (compatibile con Windows 7)"; exit 0
  fi
done
echo "ERRORE: nessuna winpthreads compatibile con Windows 7 trovata"; exit 1
