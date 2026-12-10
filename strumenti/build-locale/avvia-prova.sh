#!/bin/bash
# IC8TEM-Claude (9/12): avvio di prova di un nbmodes.exe (o decoder/test) di una cartella di compilazione,
# con il PATH completo (Qt5, fftw, hamlib). Senza, Windows apre i popup «Qt5Sql.dll non trovato».
# Uso: ./avvia-prova.sh <cartella-build> [argomenti...]   es. ./avvia-prova.sh wsjtx-build-v8 --test-mode --rig-name=laytest-v8
B=/c/Users/IC8TEM/Documents/NBMODES-build
export PATH="$B/hamlib-prefix/bin:$B/fftw-prefix/bin:/c/msys64/ucrt64/bin:$PATH"
D="$1"; shift
case "$D" in /*) ;; *) D="$B/$D";; esac
EXE="${NBM_EXE:-nbmodes.exe}"
# nbmodes.exe solo in modalità di prova: mai con la configurazione vera dell operatore
if [ "$EXE" = nbmodes.exe ]; then
  case " $* " in *" --test-mode "*) ;; *) echo "avvia-prova.sh: manca --test-mode, nbmodes.exe NON avviato" >&2; exit 2;; esac
  case " $* " in *" --rig-name="*|*" -r "*|*" --rig-name "*) ;; *) echo "avvia-prova.sh: manca --rig-name=<prova>, nbmodes.exe NON avviato" >&2; exit 2;; esac
fi
cd "$D" && exec "./$EXE" "$@"
