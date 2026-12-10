#!/usr/bin/env bash
# IC8TEM-Claude (4/12, prove simulate): albero di build separato per i test (wsjtx-tests).
# Riusa la configure di build-local.sh (stessi compilatori, Qt, Boost, FFTW, Hamlib, Release)
# con WSJT_ENABLE_TESTS=ON. Non tocca wsjtx-build. Una build alla volta, al massimo -j4.
# Uso: bash build-tests.sh configure | build <target...> | ctest <regex>
set -euo pipefail
export PATH=/ucrt64/bin:/usr/bin:$PATH
# ccache vuole USERPROFILE: alcune shell (agent, -l pulite) non lo passano
export USERPROFILE="${USERPROFILE:-C:\Users\IC8TEM}"
# IC8TEM-Claude (4/12, prove simulate): bash -l pulita non passa PROCESSOR_ARCHITECTURE: senza, CMake lascia
# CMAKE_SYSTEM_PROCESSOR vuoto, salta NBM_SUPERLDPC_X86 e nbm_sldpc.cpp fallisce con -Werror (unused-parameter)
export PROCESSOR_ARCHITECTURE="${PROCESSOR_ARCHITECTURE:-AMD64}"
OUT=/c/Users/IC8TEM/Documents/NBMODES-build
TB=$OUT/wsjtx-tests
STEP="${1:-configure}"; shift || true
case "$STEP" in
  configure)
    NBM_BUILD="$TB" NBM_EXTRA_CMAKE="-DWSJT_ENABLE_TESTS=ON -DWSJT_ENABLE_GUI_SMOKE_TESTS=OFF -DWSJT_ENABLE_STREAM_TIMING_TESTS=OFF" \
      bash "$OUT/build-local.sh" configure "${NBM_TEST_VERSION:-1.3.9-tests}" ;;
  build)
    export CCACHE_DIR=$OUT/.ccache
    cmake --build "$TB" -j4 --target "$@" ;;
  ctest)
    # IC8TEM-Claude (4/12, prove simulate): le DLL di FFTW e Hamlib stanno nei prefix locali, non in /ucrt64/bin
    # (senza, gli eseguibili di test escono con 0xc0000135). Piattaforma Qt offscreen: nessuna finestra.
    export PATH=$OUT/fftw-prefix/bin:$OUT/hamlib-prefix/bin:$PATH
    export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"
    cd "$TB"; ctest -R "$1" --output-on-failure ;;
  *) echo "passo sconosciuto: $STEP"; exit 2 ;;
esac
