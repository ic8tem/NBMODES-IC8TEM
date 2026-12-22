#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 2 ]; then
  echo "Usage: build-hamlib-windows.sh BRANCH PREFIX" >&2
  exit 2
fi

branch="$1"
prefix="$2"
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

git clone --depth 1 --branch "$branch" \
  https://github.com/Hamlib/Hamlib.git hamlib-src
# NBMODES-IC8TEM: sulla 4.7.x le patch si applicano esatte; su Hamlib 5 (master) il codice si e'
# spostato di qualche riga, quindi si riprova con patch e un po' di tolleranza (fuzz 3).
apply_patch () {
  local p="$script_dir/../patches/$1"
  if git -C hamlib-src apply --check "$p" 2>/dev/null; then
    git -C hamlib-src apply "$p"
  else
    echo "::warning::$1: git apply fails on $branch, retrying with patch -F3"
    (cd hamlib-src && patch -p1 -F3 --no-backup-if-mismatch < "$p")
  fi
}
apply_patch hamlib-funcube-windows-hid.patch
apply_patch hamlib-windows-precise-time.patch
# Voce 566: nell'attesa della radio sulla porta COM si dorme invece di girare a vuoto (meta' della CPU in RX)
apply_patch hamlib-windows-serial-wait.patch
python3 "$script_dir/tests/test_hamlib_funcube_patch.py" hamlib-src
cd hamlib-src
./bootstrap
./configure \
  --prefix="$prefix" \
  --enable-shared --disable-static \
  --without-cxx-binding \
  --without-readline \
  CFLAGS="-DNDEBUG -g -O2 -fdata-sections -ffunction-sections" \
  LDFLAGS="-Wl,--gc-sections"
gcc -DNDEBUG -Iinclude lib/precise_time.c \
  "$script_dir/tests/test_hamlib_precise_time.c" \
  -lwinpthread -o test-hamlib-precise-time.exe
./test-hamlib-precise-time.exe
gcc -DNDEBUG -O2 -I. -Iinclude -Ilib -Isrc -DTERMIOS_C='"lib/termios.c"' \
  "$script_dir/tests/test_hamlib_serial_wait.c" src/sleep.c \
  -lwinmm -lwinpthread -o test-hamlib-serial-wait.exe
./test-hamlib-serial-wait.exe
make -j"$(nproc)"
make install-strip
