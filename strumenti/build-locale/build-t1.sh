#!/bin/bash
# Build T1 (meno RAM/CPU): riusa il worktree src-head e la cartella wsjtx-build (incrementale),
# dopo che le build normale e COLLAUDO sono finite.
OUT=/c/Users/IC8TEM/Documents/NBMODES-build
COMMIT="${1:?commit}"
VER="${2:-1.3.1-t1}"
GIT="/c/Program Files/Git/cmd/git.exe"
while ps -ef | grep -av grep | grep -aqE "build-(head|collaudo)\.sh"; do sleep 30; done
echo "=== parte la build T1 $(date) ==="
"$GIT" -C $OUT/src-head checkout -q --detach "$COMMIT" && "$GIT" -C $OUT/src-head log --oneline -1 || exit 1
export NBM_SRC=$OUT/src-head NBM_BUILD=$OUT/wsjtx-build
bash $OUT/build-local.sh configure "$VER" && \
bash $OUT/build-local.sh build "$VER" && \
bash $OUT/build-local.sh package "$VER"
echo "EXIT=$? $(date)"
