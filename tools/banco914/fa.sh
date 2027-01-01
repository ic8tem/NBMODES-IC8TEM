#!/bin/bash
# compila il banco della voce 914: fa.sh <uscita.exe>   (librerie della 888, vedi tools/banco888/fa.sh)
export PATH=/c/msys64/ucrt64/bin:$PATH
B=C:/Users/IC8TEM/Documents/NBMODES-build; L=$B/banco-888/lib; W=$(cygpath -m "$(cd "$(dirname "$0")/../.." && pwd)"); O=$(mktemp -d); cd "$O" || exit 1
gfortran -O2 -funroll-loops -fopenmp -J. -I$L/mod -I$W/lib/ft8 $W/lib/ft8/nbm_ft8_phase.f90 $W/lib/ft8/nbm_ft8_phase_pass.f90 $W/lib/ft8/nbm_ft8_dxlist.f90 \
  $W/tools/banco914/risposte.f90 -o "$1" -static-libgfortran $L/libwsjt_fort_omp.a $L/libwsjt_cxx.a $L/libwsjt_fort_omp.a \
  $B/fftw-prefix/lib/libfftw3f.dll.a $B/fftw-prefix/lib/libfftw3f_threads.dll.a -lstdc++ 2>&1 | grep -vE 'Warning|^ *\||^$' | head -40
rm -rf "$O"
