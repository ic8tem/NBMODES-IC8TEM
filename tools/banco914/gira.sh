#!/bin/bash
# voce 914: gira.sh <exe> <cartella> <parti...>   una dopo l'altra; tre gira.sh insieme al massimo
export PATH=/c/Users/IC8TEM/Documents/NBMODES-build/bench-v750/dll:/c/msys64/ucrt64/bin:$PATH OMP_NUM_THREADS=1
E=$1; D=$2; shift 2
for p in "$@"; do nice -n 10 "$E" "$D/$p.lis" > "$D/$p.out" 2>/dev/null || echo "errore $p"; done
