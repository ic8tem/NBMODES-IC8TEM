#!/bin/bash
set -e
B=/c/Users/IC8TEM/Documents/NBMODES-build
cd $B
export NBM_SRC=$B/src-172 NBM_BUILD=$B/wsjtx-build-172
./build-local.sh configure 1.7.2
rm -rf $NBM_BUILD/*_autogen
(cd $NBM_BUILD && cmake --build . -j 3)
./build-local.sh package 1.7.2
F=NBMODES-IC8TEM-1.7.2-windows-x64-setup.exe
test ! -e installer/$F
cp $NBM_BUILD/$F installer/$F
(cd installer && sha256sum $F | sed 's/$/  (1.7.2 10\/12, rel172)/' >> SHA256.txt)
echo FINE-172-PACCHETTO
