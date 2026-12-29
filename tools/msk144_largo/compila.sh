#!/bin/bash
# Voce 820: compila il banco con le librerie di una build gia' fatta, copiate (la build d'origine non si tocca).
# Uso (UCRT64): compila.sh <cartella-build-origine> <cartella-uscita>
set -e; fftw="${FFTW_PREFIX:-/c/Users/IC8TEM/Documents/NBMODES-build/fftw-prefix}"
here="$(cd "$(dirname "$0")" && pwd)"; src="${1:?build}"; out="${2:?uscita}"; mkdir -p "$out"; cd "$out"
for l in libwsjt_fort_omp.a libwsjt_cxx.a; do [ -f $l ] || cp -p "$src/$l" .; done
g++ -O3 -msse2 -I"$fftw/include" -std=c++17 -D_USE_MATH_DEFINES -c "$here/banco.cpp" -o banco.o
g++ -O3 -msse2 -I"$fftw/include" -std=c++17 -D_USE_MATH_DEFINES -c "$here/../../lib/nbm_iqchan.cpp" -o iqchan.o
g++ -O3 -msse2 -Wall -Wextra -I"$fftw/include" -std=c++17 -D_USE_MATH_DEFINES -c "$here/../../mskmap/engine.cpp" -o engine.o
g++ -O3 -msse2 -Wall -Wextra -std=c++17 -c "$here/../../mskmap/screen.cpp" -o screen.o
g++ -o banco.exe banco.o iqchan.o engine.o screen.o -Wl,--start-group libwsjt_fort_omp.a libwsjt_cxx.a -Wl,--end-group -lgfortran -lquadmath -lgomp "$fftw/lib/libfftw3f_threads.dll.a" "$fftw/lib/libfftw3f.dll.a" -lpsapi -Wl,--stack,33554432 2>&1 | grep -E "undefined|error|multiple" | sort | uniq | head -30
ls -la banco.exe
cp -n "$fftw"/bin/*fftw3f*.dll . 2>/dev/null || true
