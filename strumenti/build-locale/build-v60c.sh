#!/usr/bin/env bash
# sessione v60c-1366: configure/build nel worktree src-v60c
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v60c
export NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v60c
cd /c/Users/IC8TEM/Documents/NBMODES-build
if [ ! -f "$NBM_BUILD/CMakeCache.txt" ]; then bash build-local.sh configure 1.6.0-v60c || exit 1; fi
export CCACHE_DIR=/c/Users/IC8TEM/Documents/NBMODES-build/.ccache CCACHE_BASEDIR=/c/Users/IC8TEM/Documents/NBMODES-build
nice -n 15 cmake --build "$NBM_BUILD" -j3 --target ${NBM_TARGETS:-wsjtx}
