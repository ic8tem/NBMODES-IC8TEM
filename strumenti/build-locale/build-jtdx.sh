#!/usr/bin/env bash
# sessione jtdx-fase1: configure/build nel worktree src-jtdx
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-jtdx
export NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-jtdx
cd /c/Users/IC8TEM/Documents/NBMODES-build
if [ ! -f "$NBM_BUILD/CMakeCache.txt" ]; then bash build-local.sh configure 1.5.0-jtdx || exit 1; fi
bash build-local.sh build 1.5.0-jtdx
