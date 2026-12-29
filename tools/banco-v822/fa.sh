#!/bin/bash
# fa.sh <uscita> [file.f90 modificati...]
D=/c/Users/IC8TEM/Documents/NBMODES-build; B=$D/bench-v822; S="$1"; OUT="$2"; shift 2
cd $B && gfortran -fallow-argument-mismatch -std=legacy -O3 -funroll-loops -fno-second-underscore -ffree-line-length-none -I"$S/lib" -Imod \
  -o run/$OUT "$@" "$S/tools/banco-v822/banco-qmap.f90" -Llib -lqmap_impl -lwsjt_fort_omp -lwsjt_cxx -lqcp -lwsjt_fort_omp -lwsjt_cxx \
  -L$D/fftw-prefix/lib -lfftw3f_threads -lfftw3f -lfftw3 -lgomp -lstdc++ -lQt5Core -Wl,--stack,33554432
