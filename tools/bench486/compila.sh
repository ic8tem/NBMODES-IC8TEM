#!/bin/bash
# IC8TEM-Claude (17/12, voce 486): compila il banco di misura dello studio SQLite (docs/studio-486-sqlite.md).
# Uso (dentro MSYS2 UCRT64, a turno):
#   /c/msys64/usr/bin/bash.exe -l -c "bash /c/Users/IC8TEM/Documents/NBMODES-build/turno-build.sh v486 bash <questa cartella>/compila.sh <cartella di uscita>"
# Stessa Qt 5.15 e stessa libsqlite3 di MSYS2 che finiscono nell'installatore.
set -e
export PATH=/ucrt64/bin:$PATH
qui="$(cd "$(dirname "$0")" && pwd)"
out="${1:?cartella di uscita}"
mkdir -p "$out"
g++ -O2 -std=c++17 -fPIC -o "$out/bench486.exe" "$qui/bench_call3_sqlite.cpp" \
  $(pkg-config --cflags --libs Qt5Core Qt5Sql sqlite3) -lpsapi
echo "compilato: $out/bench486.exe"
