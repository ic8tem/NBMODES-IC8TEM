#!/bin/bash
# compila e lancia da solo il test della voce 914, coi controlli degli indici: prova.sh [modulo dxlist da provare]
export PATH=/c/msys64/ucrt64/bin:/c/Users/IC8TEM/Documents/NBMODES-build/bench-v750/dll:$PATH
B=C:/Users/IC8TEM/Documents/NBMODES-build; L=$B/banco-888/lib; W=$(cygpath -m "$(cd "$(dirname "$0")/../.." && pwd)"); X=${1:-$W/lib/ft8/nbm_ft8_dxlist.f90}; O=$(mktemp -d); cd "$O" || exit 1
gfortran -O2 -fcheck=bounds -fopenmp -J. -I$L/mod -I$W/lib/ft8 $W/lib/ft8/nbm_ft8_phase.f90 $W/lib/ft8/nbm_ft8_phase_pass.f90 "$X" $W/tests/unit/ft8/test_nbm_ft8_dxlist.f90 -o t.exe \
  -static-libgfortran $L/libwsjt_fort_omp.a $L/libwsjt_cxx.a $L/libwsjt_fort_omp.a $B/fftw-prefix/lib/libfftw3f.dll.a $B/fftw-prefix/lib/libfftw3f_threads.dll.a -lstdc++ 2>&1 | grep -A3 Error
./t.exe; echo "esito $?"; cd /; rm -rf "$O"
