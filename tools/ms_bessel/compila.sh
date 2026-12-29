#!/bin/bash
# Voce 823: compila il banco con copie delle librerie di una build gia' fatta (la build d'origine si legge soltanto).
# Uso (UCRT64): compila.sh <build-origine> <uscita>
set -e
here="$(cd "$(dirname "$0")" && pwd)"; src="${1:?build}"; out="${2:?uscita}"; mkdir -p "$out"; cd "$out"
for l in libwsjt_fort_omp.a libwsjt_cxx.a libmshvms.a; do [ -f $l ] || cp -p "$src/$l" .; done
[ -d mod ] || { mkdir mod; find "$src" -maxdepth 4 -name '*.mod' -exec cp -p {} mod/ \; ; }
FF=/c/Users/IC8TEM/Documents/NBMODES-build/fftw-prefix
Q=$(pkg-config --cflags Qt5Widgets Qt5Core)
gfortran -O2 -fopenmp -fallow-argument-mismatch -std=legacy -Imod -J. -c "$here/v823_cand.f90" "$here/v823_msk.f90"
CXX="g++ -O2 -w -std=gnu++17 -D_LINUX_ -D_USE_MATH_DEFINES -I$here/../../mshv -I$here/../.. -I$here/../../widgets -I$FF/include $Q"
for f in ${SOLO:-msk fsk fsk_filtro}; do [ -f "$here/banco_$f.cpp" ] || continue
  $CXX -c "$here/banco_$f.cpp" -o banco_$f.o
  g++ -o banco_$f.exe banco_$f.o v823_cand.o v823_msk.o -Wl,--start-group libmshvms.a libwsjt_fort_omp.a libwsjt_cxx.a -Wl,--end-group \
    $(pkg-config --libs Qt5Widgets Qt5Core) -lgfortran -lquadmath -lgomp -L$FF/lib -lfftw3f_threads -lfftw3f $FF/lib/libfftw3.a -lpsapi -Wl,--stack,33554432
done
ls -la banco_*.exe
