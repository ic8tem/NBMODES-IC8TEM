#!/usr/bin/env bash
# NBMODES-IC8TEM - repository pacman per Arch, Manjaro, EndeavourOS (voce 552, IC8TEM: «si può usare update manager
# su linux per le distro?»). Scelto al posto di un pacchetto AUR: sta sullo stesso GitHub Pages del repository APT,
# usa la stessa chiave GPG e lo fa la CI da sola a ogni release, senza account AUR ne' chiavi SSH da curare.
# Gira DENTRO un contenitore Arch (serve repo-add, vercmp, bsdtar), dopo che fuori il pacchetto e' stato copiato in
# <cartella> e firmato (<pacchetto>.sig accanto: repo-add mette la firma anche nel database):
#   crea-repo-pacman.sh <cartella> [<database pubblicato prima>]
# Lascia nbmodes-ic8tem.db(.tar.gz) e nbmodes-ic8tem.files(.tar.gz); i collegamenti .db e .files li rifa' copie e
# le firme dei database le mette fuori il workflow (la chiave segreta non entra nel contenitore).
# Controlli: nome «nbmodes-ic8tem», architettura x86_64, versione mai piu' bassa di quella gia' pubblicata.
set -euo pipefail

DIR=${1:?cartella}
PRIMA=${2:-}
errore () { echo "::error::$*" >&2; exit 1; }

cd "$DIR"
shopt -s nullglob
pkgs=(nbmodes-ic8tem-*-x86_64.pkg.tar.zst)
[ "${#pkgs[@]}" = 1 ] || errore "atteso un solo pacchetto nbmodes-ic8tem-*-x86_64.pkg.tar.zst in $DIR, trovati ${#pkgs[@]}"
p=${pkgs[0]}
[ -s "$p.sig" ] || errore "$p.sig mancante: il pacchetto va firmato prima"
info=$(bsdtar -xOf "$p" .PKGINFO)
nome=$(sed -n 's/^pkgname = //p' <<< "$info")
ver=$(sed -n 's/^pkgver = //p' <<< "$info")
arch=$(sed -n 's/^arch = //p' <<< "$info")
[ "$nome" = nbmodes-ic8tem ] || errore "$p: pacchetto «$nome», atteso «nbmodes-ic8tem»"
[ "$arch" = x86_64 ] || errore "$p: architettura «$arch», attesa x86_64"
if [ -n "$PRIMA" ] && [ -s "$PRIMA" ]; then
  vecchia=$(bsdtar -xOf "$PRIMA" 2>/dev/null | awk '/^%NAME%$/ {getline; n = $0} /^%VERSION%$/ {getline; if (n == "nbmodes-ic8tem") {print; exit}}')
  if [ -n "$vecchia" ] && [ "$(vercmp "$ver" "$vecchia")" -lt 0 ]; then
    errore "versione $ver piu' bassa di quella gia' nel repository ($vecchia): pacman non la proporrebbe"
  fi
  echo "versione nel repository: ${vecchia:-nessuna} -> $ver"
fi
repo-add --new nbmodes-ic8tem.db.tar.gz "$p"
for l in nbmodes-ic8tem.db nbmodes-ic8tem.files; do
  cp --remove-destination "$(readlink -f "$l")" "$l"
done
ls -l
echo "repository pacman pronto: nbmodes-ic8tem $ver"
