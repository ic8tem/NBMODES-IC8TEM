#!/bin/bash
# Build COLLAUDO MA-MAP (opzione NBM_COLLAUDO) da un worktree pulito al commit indicato.
# Parte dopo la build normale, cosi' ccache riusa quasi tutti gli oggetti.
OUT=/c/Users/IC8TEM/Documents/NBMODES-build
COMMIT="${1:?commit}"
VER="${2:-1.3.1-collaudo}"
GIT="/c/Program Files/Git/cmd/git.exe"
while ps -ef | grep -av grep | grep -aq "build-head.sh"; do sleep 30; done
echo "=== build normale finita, parte il collaudo $(date) ==="
WT=$OUT/src-collaudo
if [ -d "$WT" ]; then "$GIT" -C "$WT" checkout -q --detach "$COMMIT"
else "$GIT" -C /c/Users/IC8TEM/Documents/NBMODES-IC8TEM -c core.longpaths=true worktree add --detach "$WT" "$COMMIT"; fi
"$GIT" -C "$WT" log --oneline -1
export NBM_SRC=$WT NBM_BUILD=$OUT/wsjtx-build-collaudo NBM_EXTRA_CMAKE=-DNBM_COLLAUDO=ON NBM_PKG_PREFIX=NBMODES-COLLAUDO-MA-MAP
bash $OUT/build-local.sh configure "$VER" && \
bash $OUT/build-local.sh build "$VER" && \
bash $OUT/build-local.sh package "$VER"
echo "EXIT=$? $(date)"
