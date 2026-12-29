#!/bin/bash
# Voce 828: compila il banco col codice del programma. Uso (UCRT64): compila.sh <cartella con le librerie e i .mod> <uscita>
# La cartella e' quella di tools/ms_bessel/compila.sh (copie delle librerie); i .f90 cambiati si ricompilano qui e vincono sulla libreria.
set -e
here="$(cd "$(dirname "$0")" && pwd)"; R="$here/../.."; lib="${1:?librerie}"; out="${2:?uscita}"; mkdir -p "$out"; cd "$out"
FF=/c/Users/IC8TEM/Documents/NBMODES-build/fftw-prefix
F="gfortran -O2 -funroll-loops -fopenmp -fno-second-underscore -fallow-argument-mismatch -std=legacy -J. -I. -I$lib/mod"
for f in nbm_mskavg nbm_mskmobile msk144spd mskrtd nbm_mskpick; do $F -c "$R/lib/$f.f90"; done
$F -c "$R/tools/ms_bessel/v823_msk.f90"; $F -c "$R/tools/ms_bessel/v823_cand.f90"
Q=$(pkg-config --cflags Qt5Widgets Qt5Core)
g++ -O2 -w -std=gnu++17 -D_LINUX_ -D_USE_MATH_DEFINES -I$R/mshv -I$R -I$R/widgets -I$FF/include $Q -c "$here/banco.cpp"
g++ -o banco.exe banco.o nbm_mskavg.o nbm_mskmobile.o msk144spd.o mskrtd.o nbm_mskpick.o v823_msk.o v823_cand.o \
  -Wl,--start-group "$lib/libmshvms.a" "$lib/libwsjt_fort_omp.a" "$lib/libwsjt_cxx.a" -Wl,--end-group \
  $(pkg-config --libs Qt5Widgets Qt5Core) -lgfortran -lquadmath -lgomp -L$FF/lib -lfftw3f_threads -lfftw3f $FF/lib/libfftw3.a -lpsapi -Wl,--stack,33554432
ls -la banco.exe
# la prova automatica, con le stesse librerie
$F -c "$R/tests/unit/msk/test_msk144_mobile_phase.f90"
g++ -o prova.exe test_msk144_mobile_phase.o nbm_mskavg.o nbm_mskmobile.o msk144spd.o mskrtd.o nbm_mskpick.o \
  -Wl,--start-group "$lib/libwsjt_fort_omp.a" "$lib/libwsjt_cxx.a" -Wl,--end-group \
  $(pkg-config --libs Qt5Core) -lgfortran -lquadmath -lgomp -L$FF/lib -lfftw3f_threads -lfftw3f $FF/lib/libfftw3.a -Wl,--stack,33554432
ls -la prova.exe
