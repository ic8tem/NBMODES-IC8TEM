#!/bin/bash
# compila il simulatore della voce 763: fa-sim.sh <uscita.exe>   (librerie in NBMODES-build/banco-888/lib, nessuna build)
export PATH=/c/msys64/ucrt64/bin:$PATH
B=C:/Users/IC8TEM/Documents/NBMODES-build; L=$B/banco-888/lib; W=$(cygpath -m "$(cd "$(dirname "$0")/../.." && pwd)")
U=$(cygpath -am "${1:?uso: fa-sim.sh <uscita.exe>}"); O=$(mktemp -d); cd "$O" || exit 1
gfortran -O2 -fopenmp -J. -I$L/mod "$W/tools/banco763/sim.f90" -o "$U" -static-libgfortran $L/libwsjt_fort_omp.a $L/libwsjt_cxx.a \
  $L/libwsjt_fort_omp.a $B/fftw-prefix/lib/libfftw3f.dll.a $B/fftw-prefix/lib/libfftw3f_threads.dll.a -lstdc++ 2>&1 | grep -vE '^$' | head -30
rc=${PIPESTATUS[0]}; cd /; rm -rf "$O"; exit $rc
