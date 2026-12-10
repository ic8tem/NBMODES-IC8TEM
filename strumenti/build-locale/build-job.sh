#!/bin/bash
# Una build sola, senza attese: build-job.sh <worktree> <cartella build> <commit> <versione> [collaudo]
# Lanciare una build alla volta (le catene in parallelo si pestano i piedi: 4/12 notte).
OUT=/c/Users/IC8TEM/Documents/NBMODES-build
WT="$OUT/${1:?worktree}"; BD="$OUT/${2:?build dir}"; COMMIT="${3:?commit}"; VER="${4:?versione}"; KIND="${5:-normale}"
GIT="/c/Program Files/Git/cmd/git.exe"
echo "=== build $VER ($KIND) da $COMMIT in $BD - $(date) ==="
bash $OUT/pin-winpthreads.sh || exit 1
if [ -d "$WT" ]; then "$GIT" -C "$WT" checkout -q --detach "$COMMIT" || exit 1
else "$GIT" -C /c/Users/IC8TEM/Documents/NBMODES-IC8TEM -c core.longpaths=true worktree add --detach "$WT" "$COMMIT" || exit 1; fi
"$GIT" -C "$WT" log --oneline -1
export NBM_SRC="$WT" NBM_BUILD="$BD"
if [ "$KIND" = collaudo ]; then export NBM_EXTRA_CMAKE=-DNBM_COLLAUDO=ON NBM_PKG_PREFIX=NBMODES-COLLAUDO-MA-MAP; fi
bash $OUT/build-local.sh configure "$VER" && \
bash $OUT/build-local.sh build "$VER" && \
bash $OUT/build-local.sh package "$VER"
rc=$?
echo "EXIT=$rc $(date)"
exit $rc
