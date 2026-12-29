#!/usr/bin/env bash
# IC8TEM-Claude (29/12, voce 816, IC8TEM, con la tabella di YAEC 1.9.23: «per la 1.18 voglio queste distribuzioni»): tabella
# «Scarica la versione per il tuo sistema». Un solo elenco per tutto: note della release, README e controllo di che cosa manca.
#
#   tabella-scarica.sh note <v> <file con i nomi degli allegati> [it|en]   tabella coi collegamenti; se un pacchetto non e'
#                                                                          uscito lo dice nella sua riga
#   tabella-scarica.sh mancano <v> <file con i nomi>                       i pacchetti previsti che non ci sono
#   tabella-scarica.sh readme [it|en]                                      tabella coi nomi, senza versione (x.y.z)
set -euo pipefail

# sistema (it) | sistema (en) | installatore | archivio senza installare. V = versione
righe () { cat <<'EOF'
Windows 10 e 11, 64 bit|Windows 10 and 11, 64-bit|NBMODES-IC8TEM-V-windows-x64-setup.exe|NBMODES-IC8TEM-V-windows-x64-portatile.zip
Windows 10, 32 bit|Windows 10, 32-bit|NBMODES-IC8TEM-V-windows-x86-setup.exe|NBMODES-IC8TEM-V-windows-x86-portatile.zip
Windows 11 su ARM (Snapdragon): il 64 bit, emulato|Windows 11 on ARM (Snapdragon): the 64-bit one, emulated|NBMODES-IC8TEM-V-windows-x64-setup.exe|NBMODES-IC8TEM-V-windows-x64-portatile.zip
Windows 7 SP1, 8, 8.1, 64 bit: lo stesso file|Windows 7 SP1, 8, 8.1, 64-bit: the same file|NBMODES-IC8TEM-V-windows-x64-setup.exe|NBMODES-IC8TEM-V-windows-x64-portatile.zip
Windows 7 SP1, 8, 8.1, 32 bit: lo stesso file|Windows 7 SP1, 8, 8.1, 32-bit: the same file|NBMODES-IC8TEM-V-windows-x86-setup.exe|NBMODES-IC8TEM-V-windows-x86-portatile.zip
macOS Apple Silicon (M1 e successivi)|macOS Apple Silicon (M1 and later)|NBMODES-IC8TEM-V-macos-arm64.dmg|NBMODES-IC8TEM-V-macos-arm64-app.zip
macOS Intel|macOS Intel|NBMODES-IC8TEM-V-macos-x86_64.dmg|NBMODES-IC8TEM-V-macos-x86_64-app.zip
Debian, Ubuntu, Mint (x86_64)|Debian, Ubuntu, Mint (x86_64)|nbmodes-ic8tem_V_amd64.deb|NBMODES-IC8TEM-V-linux-x64.tar.gz
Fedora, openSUSE (x86_64)|Fedora, openSUSE (x86_64)|nbmodes-ic8tem-V-1.x86_64.rpm|NBMODES-IC8TEM-V-linux-x64.tar.gz
Arch, Manjaro, EndeavourOS (x86_64)|Arch, Manjaro, EndeavourOS (x86_64)|nbmodes-ic8tem-V-1-x86_64.pkg.tar.zst|nbmodes-ic8tem-V-x86_64-portatile.tar.gz
Slackware-current (x86_64)|Slackware-current (x86_64)|nbmodes-ic8tem-V-x86_64-1_ic8tem.txz|NBMODES-IC8TEM-V-linux-x64.tar.gz
Qualsiasi Linux x86_64 (AppImage)|Any x86_64 Linux (AppImage)|NBMODES-IC8TEM-V-x86_64.AppImage|NBMODES-IC8TEM-V-linux-x64.tar.gz
Raspberry Pi OS 64 bit e altri Debian ARM64|Raspberry Pi OS 64-bit and other ARM64 Debian|nbmodes-ic8tem_V_arm64.deb|NBMODES-IC8TEM-V-linux-arm64.tar.gz
Fedora e openSUSE ARM64|Fedora and openSUSE ARM64|nbmodes-ic8tem-V-1.aarch64.rpm|NBMODES-IC8TEM-V-linux-arm64.tar.gz
Arch Linux ARM (aarch64)|Arch Linux ARM (aarch64)|nbmodes-ic8tem-V-1-aarch64.pkg.tar.zst|nbmodes-ic8tem-V-aarch64-portatile.tar.gz
Slackware ARM64 (current)|Slackware ARM64 (current)|nbmodes-ic8tem-V-aarch64-1_ic8tem.txz|NBMODES-IC8TEM-V-linux-arm64.tar.gz
Qualsiasi Linux ARM64 (AppImage)|Any ARM64 Linux (AppImage)|NBMODES-IC8TEM-V-aarch64.AppImage|NBMODES-IC8TEM-V-linux-arm64.tar.gz
EOF
}

intestazione () {
  if [ "$1" = en ]; then printf '| System | Installer | Archive (no installation) |\n|---|---|---|\n'
  else printf '| Sistema | Installatore | Archivio (senza installare) |\n|---|---|---|\n'; fi
}

come=${1:?note, mancano o readme}
case "$come" in
  note)
    V=${2:?versione}; NOMI=${3:?elenco degli allegati}; L=${4:-it}
    BASE="https://github.com/ic8tem/NBMODES-IC8TEM/releases/download/v$V"
    [ "$L" = en ] && no='not in this release yet' || no='non ancora in questa versione'
    cella () { if grep -qxF "$1" "$NOMI"; then printf '[%s](%s/%s)' "$1" "$BASE" "$1"; else printf '%s' "$no"; fi; }
    intestazione "$L"
    righe | sed -e "s/-V-/-$V-/g" -e "s/_V_/_${V}_/g" | while IFS='|' read -r it en ins arc; do
      [ "$L" = en ] && it=$en
      printf '| %s | %s | %s |\n' "$it" "$(cella "$ins")" "$(cella "$arc")"
    done ;;
  mancano)
    V=${2:?versione}; NOMI=${3:?elenco degli allegati}
    righe | cut -d'|' -f3,4 | tr '|' '\n' | sed -e "s/-V-/-$V-/" -e "s/_V_/_${V}_/" | awk '!v[$0]++' | grep -vxF -f "$NOMI" || true ;;
  readme)
    L=${2:-it}
    intestazione "$L"
    righe | sed -e 's/-V-/-x.y.z-/g' -e 's/_V_/_x.y.z_/g' | while IFS='|' read -r it en ins arc; do
      [ "$L" = en ] && it=$en
      # shellcheck disable=SC2016
      printf '| %s | `%s` | `%s` |\n' "$it" "$ins" "$arc"
    done ;;
  *) echo "uso: tabella-scarica.sh note|mancano|readme ..." >&2; exit 2 ;;
esac
