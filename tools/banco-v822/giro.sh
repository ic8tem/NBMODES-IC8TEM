#!/bin/bash
# giro.sh <exe> <uscita> < lista   (un punto per riga, un processo alla volta)
cd /c/Users/IC8TEM/Documents/NBMODES-build/bench-v822/run; export PATH=$PWD:/c/msys64/ucrt64/bin:$PATH
E=$1; O=$2
while read -r a; do [ -z "$a" ] && continue; echo "# $(date +%H:%M:%S) $a" >> $O; ./$E $a >> $O 2>&1; done
echo FINE >> $O
