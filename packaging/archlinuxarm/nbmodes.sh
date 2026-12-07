#!/bin/sh
# NBMODES-IC8TEM portatile: si avvia dalla cartella estratta, senza installazione.
# Qt 5.15 e Hamlib 4.7 sono dentro (./qt5/lib e ./lib); i plugin Qt li trova bin/qt.conf.
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
LD_LIBRARY_PATH="$here/lib:$here/qt5/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$here/bin/nbmodes" "$@"
