#!/usr/bin/env bash
# prova voce 84 (MSHV in parallelo): sempre --test-mode --rig-name=laytest-v84 (mai la radio vera)
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH=$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH
export NBM_TEST_GUI=1 USERPROFILE="C:\Users\IC8TEM" LOCALAPPDATA="C:\Users\IC8TEM\AppData\Local"
cd $B/wsjtx-build-v84 && exec ./nbmodes.exe --test-mode --rig-name=laytest-v84
