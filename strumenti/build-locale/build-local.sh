#!/usr/bin/env bash
# NBMODES-IC8TEM - build locale Windows (MSYS2 UCRT64), ricalca .github/workflows/build-windows.yml
# Uso (da shell MSYS2 UCRT64):  bash build-local.sh [deps|configure|build|package|all] [VERSIONE]
# Differenze dalla CI: niente test/pFUnit, niente ccache su cache GitHub, niente Decodium (D10, opzionale).
set -euo pipefail

STEP="${1:-all}"
VERSION="${2:-1.3.0-local}"
SRC="${NBM_SRC:-/c/Users/IC8TEM/Documents/NBMODES-IC8TEM}"
OUT=/c/Users/IC8TEM/Documents/NBMODES-build
WINAPI=0x0601
HAMLIB_BRANCH=4.7.2
BOOST_PREFIX=$OUT/boost-static-prefix
FFTW_PREFIX=$OUT/fftw-prefix
HAMLIB_PREFIX=$OUT/hamlib-prefix
BUILD="${NBM_BUILD:-$OUT/wsjtx-build}"
OMNIRIG="/c/Program Files (x86)/Afreet/OmniRig/OmniRig.exe"
SCRIPTS=$SRC/.github/scripts

deps () {
  mkdir -p "$OUT/work"; cd "$OUT/work"
  if [ ! -f "$FFTW_PREFIX/lib/libfftw3.a" ]; then
    echo "=== FFTW"; bash "$SCRIPTS/install-fftw-windows.sh" "$FFTW_PREFIX"
  fi
  if ! ls "$BOOST_PREFIX"/lib/libboost_log*.a >/dev/null 2>&1; then
    echo "=== Boost"; rm -rf boost_* boost.tar.bz2
    bash "$SCRIPTS/build-boost-windows.sh" "$WINAPI" "$BOOST_PREFIX"
  fi
  if [ ! -f "$HAMLIB_PREFIX/lib/libhamlib.dll.a" ]; then
    echo "=== Hamlib $HAMLIB_BRANCH"; rm -rf hamlib-src
    bash "$SCRIPTS/build-hamlib-windows.sh" "$HAMLIB_BRANCH" "$HAMLIB_PREFIX"
  fi
  # stesso controllo della CI: winpthreads deve restare compatibile con Windows 7
  if objdump -p /ucrt64/bin/libwinpthread-1.dll | grep -q "api-ms-win-core-synch-l1-2-0"; then
    echo "ATTENZIONE: libwinpthread-1.dll importa API di Windows 8+ (vedi passo 'Pin winpthreads' in build-windows.yml)"
  fi
  gem list -i asciidoctor >/dev/null || gem install asciidoctor --no-document
}

configure () {
  . "$SCRIPTS/fftw-version.sh"
  cmake -G "MSYS Makefiles" -S "$SRC" -B "$BUILD" \
    -DNBM_VERSION="$VERSION" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$BOOST_PREFIX;$HAMLIB_PREFIX" \
    -DFFTW3_ROOT_DIR="$FFTW_PREFIX" \
    -DFFTW3_INCLUDE_DIR="$FFTW_PREFIX/include" \
    -DFFTW3F_LIBRARY="$FFTW_PREFIX/lib/libfftw3f.dll.a" \
    -DFFTW3F_THREADS_LIBRARY="$FFTW_PREFIX/lib/libfftw3f_threads.dll.a" \
    -DNBM_FFTW3_DOUBLE_LIBRARY="$FFTW_PREFIX/lib/libfftw3.a" \
    -DWSJT_FFTW_VERSION="$FFTW_VERSION" \
    -DBOOST_ROOT="$BOOST_PREFIX" \
    -DBoost_USE_STATIC_LIBS=ON \
    -DBOOST_INCLUDEDIR="$BOOST_PREFIX/include" \
    -DBOOST_LIBRARYDIR="$BOOST_PREFIX/lib" \
    -DBoost_NO_SYSTEM_PATHS=ON \
    -DHamlib_INCLUDE_DIR="$HAMLIB_PREFIX/include" \
    -DHamlib_LIBRARY="$HAMLIB_PREFIX/lib/libhamlib.dll.a" \
    -DRIGCTL_EXE="$HAMLIB_PREFIX/bin/rigctl.exe" \
    -DRIGCTLD_EXE="$HAMLIB_PREFIX/bin/rigctld.exe" \
    -DRIGCTLCOM_EXE="$HAMLIB_PREFIX/bin/rigctlcom.exe" \
    -DCMAKE_C_FLAGS="-D_WIN32_WINNT=$WINAPI -DWINVER=$WINAPI" \
    -DCMAKE_CXX_FLAGS="-D_WIN32_WINNT=$WINAPI -DWINVER=$WINAPI -DBOOST_USE_WINAPI_VERSION=$WINAPI" \
    -DCMAKE_C_COMPILER_LAUNCHER=ccache \
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
    -DOMNIRIG_TYPE_LIB="$OMNIRIG" \
    -DCMAKE_Fortran_FLAGS="-fallow-argument-mismatch -std=legacy" \
    -DWSJT_SKIP_MANPAGES=ON \
    -DWSJT_ENABLE_TESTS=OFF \
    -DWSJT_FORTRAN_LIBRARY_VARIANTS=OPENMP_ONLY \
    -DCMAKE_REQUIRE_FIND_PACKAGE_OpenMP=ON \
    ${NBM_EXTRA_CMAKE:-} \
    -Wno-dev
}

build () { cmake --build "$BUILD" -j"$(nproc)"; }

package () {
  cd "$BUILD"
  # IC8TEM-Claude (8/12): nella shell MSYS2 COMSPEC manca e makensis si blocca al primo !system
  export COMSPEC="${COMSPEC:-C:\WINDOWS\system32\cmd.exe}"
  cpack -G NSIS \
    -D CPACK_PACKAGE_VERSION="$VERSION" \
    -D CPACK_PACKAGE_FILE_NAME="${NBM_PKG_PREFIX:-NBMODES-IC8TEM}-$VERSION-windows-x64-setup" \
    -D 'CPACK_NSIS_EXTRA_DEFINES=Target amd64-unicode'
  ls -la "$BUILD"/*.exe
  sha256sum "$BUILD"/"${NBM_PKG_PREFIX:-NBMODES-IC8TEM}"-"$VERSION"-windows-x64-setup.exe
}

export CCACHE_DIR=$OUT/.ccache
case "$STEP" in
  deps) deps ;;
  configure) configure ;;
  build) build ;;
  package) package ;;
  all) deps; configure; build; package ;;
  *) echo "passo sconosciuto: $STEP"; exit 2 ;;
esac
