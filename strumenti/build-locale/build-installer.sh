#!/bin/bash
# Installatore locale dal commit dato, compreso makensis a mano (CPack non riesce a lanciarlo) e riga in SHA256.txt.
# Uso (una build alla volta, in background):
#   /c/msys64/usr/bin/bash.exe -l -c "bash /c/Users/IC8TEM/Documents/NBMODES-build/build-installer.sh <commit> <1.3.NN>"
# Terzo argomento «copia»: niente build ne' makensis, solo copia dell'exe gia' fatto e riga in SHA256.txt.
COMMIT="${1:?commit}"; VER="${2:?versione, es. 1.3.33}"; ONLYCOPY="${3:-}"
export USERPROFILE='C:\Users\IC8TEM' PATH=/ucrt64/bin:$PATH
OUT=/c/Users/IC8TEM/Documents/NBMODES-build
cd $OUT
[ "$ONLYCOPY" = copia ] || bash build-job.sh src-head wsjtx-build "$COMMIT" "$VER-local"   # «CPack Error» su makensis: normale
N=$OUT/wsjtx-build/_CPack_Packages/win64/NSIS
EXE=NBMODES-IC8TEM-$VER-local-windows-x64-setup.exe
if [ "$ONLYCOPY" != copia ] && [ ! -f "$N/$EXE" ] && [ -f "$N/project.nsi" ] && grep -q "$VER-local" "$N/project.nsi"; then
  echo "=== makensis a mano"
  (cd $N && PATH=/c/msys64/ucrt64/bin:$PATH /c/msys64/ucrt64/bin/makensis.exe project.nsi > makensis.log 2>&1)
fi
if [ -f "$N/$EXE" ]; then
  cp "$N/$EXE" $OUT/installer/ && cd $OUT/installer && H=$(sha256sum "$EXE" | cut -d' ' -f1 | tr a-f A-F) \
    && echo "$H  $EXE  ($COMMIT)" >> SHA256.txt && echo "SHA $H" && echo "INSTALLATORE $OUT/installer/$EXE"
else
  # dentro bash -l makensis a volte esce con 127: allora va lanciato dalla Git Bash normale, poi si rilancia questo
  # script con gli stessi argomenti piu' «copia» (solo copia e SHA, senza rifare la build che cancellerebbe l'exe)
  echo "INSTALLATORE NON CREATO. Dalla Git Bash: cd $N && PATH=/c/msys64/ucrt64/bin:\$PATH /c/msys64/ucrt64/bin/makensis.exe project.nsi > makensis.log 2>&1"
  exit 1
fi
