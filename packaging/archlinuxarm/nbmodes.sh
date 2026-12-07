#!/bin/sh
# NBMODES-IC8TEM portatile: si avvia dalla cartella estratta, senza installazione.
# La Hamlib 4.7 del programma sta in ./lib; Qt, FFTW, Boost, libusb e PortAudio vengono dal sistema.
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
LD_LIBRARY_PATH="$here/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$here/bin/nbmodes" "$@"
