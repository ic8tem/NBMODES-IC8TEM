#!/bin/bash
# build della voce 23 (sessione v23-ms-priori): configure|build|<target>
export USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local" PROCESSOR_ARCHITECTURE=AMD64
export NBM_SRC=/c/Users/IC8TEM/Documents/NBMODES-build/src-v23 NBM_BUILD=/c/Users/IC8TEM/Documents/NBMODES-build/wsjtx-build-v23
export NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF"
cd /c/Users/IC8TEM/Documents/NBMODES-build
case "$1" in
  configure) nice -n 15 bash build-local.sh configure ;;
  build) nice -n 15 cmake --build "$NBM_BUILD" -j2 ;;
  *) nice -n 15 cmake --build "$NBM_BUILD" -j2 --target "$@" ;;
esac
