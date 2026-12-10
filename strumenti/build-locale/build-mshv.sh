#!/usr/bin/env bash
# sessione mshv-67: configure/build nel worktree src-mshv
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-mshv
export NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-mshv
cd /c/Users/IC8TEM/Documents/NBMODES-build
if [ ! -f "$NBM_BUILD/CMakeCache.txt" ]; then bash build-local.sh configure 1.5.0-mshv || exit 1; fi
bash build-local.sh build 1.5.0-mshv
