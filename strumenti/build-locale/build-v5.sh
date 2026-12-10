#!/usr/bin/env bash
# sessione v5-log-rr73: configure/build nel worktree src-v5 (voce 5 + V11), con la prova test_nbm_log_guard
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v5
export NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v5
export NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
cd /c/Users/IC8TEM/Documents/NBMODES-build
if [ ! -f "$NBM_BUILD/CMakeCache.txt" ]; then bash build-local.sh configure 1.5.1-v5 || exit 1; fi
nice -n 15 cmake --build "$NBM_BUILD" -j2 --target ${TARGETS:-test_nbm_log_guard wsjtx}
