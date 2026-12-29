#!/bin/bash
# Voce 820: compila il banco con le librerie di una build gia' fatta, copiate (la build d'origine non si tocca).
# Uso (UCRT64): compila.sh <cartella-build-origine> <cartella-uscita>
set -e
here="$(cd "$(dirname "$0")" && pwd)"; src="${1:?build}"; out="${2:?uscita}"; mkdir -p "$out"; cd "$out"
for l in libwsjt_fort_omp.a libwsjt_cxx.a; do [ -f $l ] || cp -p "$src/$l" .; done
g++ -O2 -msse2 -std=c++17 -D_USE_MATH_DEFINES -c "$here/banco.cpp" -o banco.o
g++ -O2 -msse2 -std=c++17 -D_USE_MATH_DEFINES -c "$here/../../lib/nbm_iqchan.cpp" -o iqchan.o
g++ -o banco.exe banco.o iqchan.o -Wl,--start-group libwsjt_fort_omp.a libwsjt_cxx.a -Wl,--end-group -lgfortran -lquadmath -lgomp -lfftw3f_threads -lfftw3f -lpsapi -Wl,--stack,33554432 2>&1 | grep -E "undefined|error|multiple" | sort | uniq | head -30
ls -la banco.exe
