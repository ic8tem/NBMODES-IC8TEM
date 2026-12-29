#!/bin/sh
# NBMODES-IC8TEM (29/12, voce 816): avvio dei pacchetti Linux con Qt e librerie dentro (tar.gz, rpm, Slackware, deb ARM64).
# I programmi trovano da soli le librerie in ./lib. In ./lib/riserva c'e' solo JACK, che PortAudio pretende anche se non si
# usa: si prende da li' soltanto se il sistema non ce l'ha.
qui=$(dirname -- "$(readlink -f -- "$0")")
if [ -d "$qui/lib/riserva" ] && ! PATH="$PATH:/sbin:/usr/sbin" ldconfig -p 2>/dev/null | grep -q 'libjack\.so\.0'; then
  LD_LIBRARY_PATH="${LD_LIBRARY_PATH:+$LD_LIBRARY_PATH:}$qui/lib/riserva"
  export LD_LIBRARY_PATH
fi
# «--solo-ambiente programma ...»: usato dalle prove per lanciare il decoder nello stesso modo
if [ "${1:-}" = --solo-ambiente ]; then shift; exec "$@"; fi
exec "$qui/bin/nbmodes" "$@"
