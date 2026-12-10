#!/bin/bash
# Build parallela del ramo locale (worktree pulito src-head = commit 46f048a),
# mentre gli agenti T1 modificano la cartella di lavoro principale.
OUT=/c/Users/IC8TEM/Documents/NBMODES-build
# aspetta la fine di "deps" (Hamlib)
while ps -ef | grep -av grep | grep -aq "build-local.sh deps"; do sleep 30; done
[ -d "$OUT/hamlib-prefix" ] || { echo "hamlib-prefix assente: deps fallito"; exit 1; }
echo "=== deps finito $(date) ==="
bash $OUT/pin-winpthreads.sh || exit 1
export NBM_SRC=$OUT/src-head NBM_BUILD=$OUT/wsjtx-build
bash $OUT/build-local.sh configure "${1:-1.3.0-local}" && \
bash $OUT/build-local.sh build "${1:-1.3.0-local}" && \
bash $OUT/build-local.sh package "${1:-1.3.0-local}"
echo "EXIT=$? $(date)"
