#!/usr/bin/env bash
# sessione v60-istanze: configure/build nel worktree src-v60
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v60
export NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v60b
cd /c/Users/IC8TEM/Documents/NBMODES-build
if [ ! -f "$NBM_BUILD/CMakeCache.txt" ]; then bash build-local.sh configure 1.5.1-v60b || exit 1; fi
nice -n 15 cmake --build "$NBM_BUILD" -j3
