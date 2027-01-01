#!/bin/bash
# compila il banco veloce della deriva: fa.sh <uscita.exe>   (librerie in NBMODES-build/banco-888/lib)
export PATH=/c/msys64/ucrt64/bin:$PATH
L=C:/Users/IC8TEM/Documents/NBMODES-build/banco-888/lib; W=$(cygpath -m "$(cd "$(dirname "$0")/../.." && pwd)"); O=$(mktemp -d); cd $O || exit 1
gfortran -O2 -funroll-loops -fopenmp -J. -I$L/mod -I$W/lib/ft8 $W/lib/ft8/nbm_ft8_phase.f90 $W/lib/ft8/nbm_ft8_phase_pass.f90 $W/lib/ft8/nbm_ft8_drift_pass.f90 $W/tools/banco763/deriva.f90 \
  -o "$1" -static-libgfortran $L/libwsjt_fort_omp.a $L/libwsjt_cxx.a $L/libwsjt_fort_omp.a C:/Users/IC8TEM/Documents/NBMODES-build/fftw-prefix/lib/libfftw3f.dll.a C:/Users/IC8TEM/Documents/NBMODES-build/fftw-prefix/lib/libfftw3f_threads.dll.a -lstdc++ 2>&1 | grep -vE 'Warning|^ *\||^$' | head -${2:-15}
rm -rf $O
