#!/usr/bin/env bash
# IC8TEM-Claude (29/12, voce 816): installa un pacchetto in una distribuzione pulita (contenitore) con il suo gestore, come
# farebbe un utente, e poi fa la prova minima (.github/scripts/prova-pacchetto.sh). Da root, dalla cartella dei sorgenti.
#
# Uso: prova-installa.sh <pacchetto> [righe minime della decodifica]
set -euo pipefail
PACCHETTO=$(readlink -f "${1:?pacchetto}"); MINIME=${2:-14}
RADICE=$(cd "$(dirname "$0")/../.." && pwd)
B=/opt/nbmodes-ic8tem/bin
export NBM_LANCIA=
# shellcheck disable=SC1091
( . /etc/os-release; echo "=== $(basename "$PACCHETTO") su ${PRETTY_NAME:-$NAME}, $(uname -m)" )

case "$PACCHETTO" in
  *.deb)
    export DEBIAN_FRONTEND=noninteractive
    apt-get update -qq
    apt-get install -y --no-install-recommends "$PACCHETTO" ;;
  *.rpm)
    if command -v dnf >/dev/null 2>&1; then dnf install -y --setopt=install_weak_deps=False "$PACCHETTO"
    else zypper --non-interactive refresh; zypper --non-interactive install --no-recommends --allow-unsigned-rpm "$PACCHETTO"; fi ;;
  *.pkg.tar.*)
    # il contenitore non permette il sandbox di pacman 7
    pacman-key --init >/dev/null 2>&1 || true
    pacman-key --populate >/dev/null 2>&1 || true
    pacman --disable-sandbox -Syu --noconfirm
    pacman --disable-sandbox -U --noconfirm "$PACCHETTO" ;;
  *.txz)
    installpkg --terse "$PACCHETTO"
    # l'immagine di Slackware e' ridotta all'osso, senza X11: qui si prova solo il decoder
    export NBM_SOLO_DECODER=1 ;;
  *.tar.gz)
    # le poche librerie che un PC con un desktop ha gia'
    export DEBIAN_FRONTEND=noninteractive
    apt-get update -qq
    apt-get install -y --no-install-recommends libgl1 libegl1 libx11-6 libx11-xcb1 libxcb1 libfontconfig1 libfreetype6 \
      libharfbuzz0b libfribidi0 libusb-1.0-0 libsm6 libice6 libuuid1 libexpat1 libdrm2 libgbm1 libgmp10 libasound2-data
    apt-get install -y --no-install-recommends libasound2t64 || apt-get install -y --no-install-recommends libasound2
    # percorso qualsiasi: niente deve dipendere da /opt
    mkdir -p /tmp/portatile
    tar -C /tmp/portatile -xzf "$PACCHETTO"
    B=/tmp/portatile/nbmodes-ic8tem/bin ;;
  *) echo "::error::formato non previsto: $PACCHETTO"; exit 1 ;;
esac

[ -x "$B/nbmodes" ] || { echo "::error::manca $B/nbmodes dopo l'installazione"; exit 1; }
if [ "$B" = /opt/nbmodes-ic8tem/bin ]; then
  c=$(readlink -f "$(command -v nbmodes)")
  case "$c" in /opt/nbmodes-ic8tem/*) ;; *) echo "::error::il comando nbmodes porta a «$c»"; exit 1 ;; esac
fi
# i pacchetti con le librerie dentro si lanciano come li lancia l'utente
if [ -x "$(dirname "$B")/nbmodes.sh" ] && grep -q -- --solo-ambiente "$(dirname "$B")/nbmodes.sh"; then
  NBM_LANCIA="$(dirname "$B")/nbmodes.sh --solo-ambiente"
fi
echo "librerie mancanti per nbmodes (nessuna riga = a posto):"
# shellcheck disable=SC2086
$NBM_LANCIA ldd "$B/nbmodes" | grep 'not found' || true
bash "$RADICE/.github/scripts/prova-pacchetto.sh" "$B" "$MINIME"
