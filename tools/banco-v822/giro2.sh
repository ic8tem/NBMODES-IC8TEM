#!/bin/bash
# giro2.sh <exe> <uscita> < lista: "VARIABILI | argomenti", un processo alla volta
cd /c/Users/IC8TEM/Documents/NBMODES-build/bench-v822/run; export PATH=$PWD:/c/msys64/ucrt64/bin:$PATH
E=$1; O=$2
while IFS='|' read -r v a; do [ -z "$a" ] && continue; echo "# $(date +%H:%M:%S) $v| $a" >> $O; env $v ./$E $a >> $O 2>&1; done
echo FINE >> $O
