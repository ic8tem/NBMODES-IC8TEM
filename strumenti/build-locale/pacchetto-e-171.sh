#!/bin/bash
# 1.7.0 beta: pacchetto (prove OFF) -> installer/beta-10dic; poi 1.7.1 compila + ctest
set -e
B=/c/Users/IC8TEM/Documents/NBMODES-build
cd $B
export NBM_SRC=$B/src-170b NBM_BUILD=$B/wsjtx-build-170b
./build-local.sh configure 1.7.0
rm -rf $NBM_BUILD/*_autogen
cmake --build $NBM_BUILD -j 2
./build-local.sh package 1.7.0
mkdir -p installer/beta-10dic
F=NBMODES-IC8TEM-1.7.0-windows-x64-setup.exe
test ! -e installer/beta-10dic/$F
cp $NBM_BUILD/$F installer/beta-10dic/$F
(cd installer && sha256sum beta-10dic/$F | sed 's/$/  (1.7.0 beta 10\/12, rel170-beta)/' >> SHA256.txt)
echo FINE-170
# 1.7.1
export NBM_SRC=$B/src-171b NBM_BUILD=$B/wsjtx-build-171b
./build-local.sh configure 1.7.1
rm -rf $NBM_BUILD/*_autogen
cd $NBM_BUILD
cmake -DWSJT_ENABLE_TESTS=ON . >/dev/null
cmake --build . -j 2 -- -k
export QT_QPA_PLATFORM=offscreen PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH"
ctest -j 2 --timeout 300 > $B/ctest-171b.log 2>&1 || ctest --rerun-failed -j 1 --timeout 300 > $B/ctest-171b-rerun.log 2>&1 || true
echo FINE-171-PROVE
