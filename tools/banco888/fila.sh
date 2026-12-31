#!/bin/bash
# Decoder appena compilato, passaggio nuovo acceso e spento: fila.sh   (si chiama dentro il turno comune, dopo la build)
# Prima si usa dec-res.exe/dec101.exe per le righe di partenza (tardi, princ) con giro.ps1; qui il confronto finale.
cd "$(dirname "$0")/../.." || exit 1; N=C:/Users/IC8TEM/Documents/NBMODES-build; D=$N/banco-888
cp "$N/wsjtx-build-v888/nbmodes-decoder.exe" "$D/dec-nuovo.exe" || exit 1
rm -rf "$D/righe/nuovo" "$D/righe/nuovo0"
g(){ /c/PROGRA~1/PowerShell/7/pwsh.exe -NoProfile -File tools/banco888/giro.ps1 -Exe "$D/dec-nuovo.exe" -Insieme 3 -Prio Normal "$@"; }
g -Nome nuovo0 -Max 30 -Gruppi 20m-4
g -Nome nuovo -Env NBM_FT8_PHASE=1 -Max 100 -Gruppi 20m-4,20m-2,ft8-vere,ft8-banda,ft8-contrario
