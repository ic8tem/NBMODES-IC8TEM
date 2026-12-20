#!/usr/bin/env bash
# NBMODES-IC8TEM - repository APT firmato (voce 552, IC8TEM: «si può usare update manager su linux per le distro?»).
# Dal .deb gia' costruito da nbmodes-linux.yml fa un repository che Update Manager (Ubuntu, Mint), Aggiornamenti
# software e «apt upgrade» leggono da soli:
#   <uscita>/pool/main/n/nbmodes-ic8tem/nbmodes-ic8tem_<ver>_amd64.deb
#   <uscita>/dists/stable/main/binary-amd64/Packages(.gz)
#   <uscita>/dists/stable/Release, Release.gpg, InRelease     (firmati con la chiave GPG)
#   <uscita>/nbmodes-ic8tem.gpg (chiave pubblica binaria, per /etc/apt/keyrings) e nbmodes-ic8tem.asc
# Uso:   NBM_GPG_KEY=<impronta> crea-repo-apt.sh <uscita> <file.deb> [<Packages pubblicato prima>]
# Serve: dpkg-deb, dpkg, apt-ftparchive (apt-utils), gpg con la chiave segreta gia' importata (senza passphrase).
# Controlli: nome del pacchetto sempre «nbmodes-ic8tem», architettura amd64, versione mai piu' bassa di quella
# pubblicata prima (uguale si', per rifare il repository della stessa release).
# Lo chiama .github/workflows/nbmodes-carica-release.yml (job «repository»); si prova anche in WSL/Ubuntu.
set -euo pipefail

OUT=${1:?uscita}
DEB=${2:?file .deb}
PRIMA=${3:-}
KEY=${NBM_GPG_KEY:?impronta della chiave GPG in NBM_GPG_KEY}

errore () { echo "::error::$*" >&2; exit 1; }

pkg=$(dpkg-deb -f "$DEB" Package)
ver=$(dpkg-deb -f "$DEB" Version)
arch=$(dpkg-deb -f "$DEB" Architecture)
[ "$pkg" = nbmodes-ic8tem ] || errore "$DEB: pacchetto «$pkg», atteso «nbmodes-ic8tem» (il nome non deve cambiare mai)"
[ "$arch" = amd64 ] || errore "$DEB: architettura «$arch», attesa amd64"
if [ -n "$PRIMA" ] && [ -s "$PRIMA" ]; then
  vecchia=$(awk '/^Package: nbmodes-ic8tem$/ {p = 1} p && /^Version:/ {print $2; exit}' "$PRIMA")
  if [ -n "$vecchia" ] && ! dpkg --compare-versions "$ver" ge "$vecchia"; then
    errore "versione $ver piu' bassa di quella gia' nel repository ($vecchia): apt non la proporrebbe"
  fi
  echo "versione nel repository: ${vecchia:-nessuna} -> $ver"
fi

rm -rf "$OUT"
mkdir -p "$OUT/pool/main/n/nbmodes-ic8tem" "$OUT/dists/stable/main/binary-amd64"
cp "$DEB" "$OUT/pool/main/n/nbmodes-ic8tem/nbmodes-ic8tem_${ver}_amd64.deb"
cd "$OUT"
apt-ftparchive packages pool > dists/stable/main/binary-amd64/Packages
gzip -9nk dists/stable/main/binary-amd64/Packages
apt-ftparchive \
  -o APT::FTPArchive::Release::Origin=NBMODES-IC8TEM \
  -o APT::FTPArchive::Release::Label=NBMODES-IC8TEM \
  -o APT::FTPArchive::Release::Suite=stable \
  -o APT::FTPArchive::Release::Codename=stable \
  -o APT::FTPArchive::Release::Architectures=amd64 \
  -o APT::FTPArchive::Release::Components=main \
  -o "APT::FTPArchive::Release::Description=NBMODES-IC8TEM (https://github.com/ic8tem/NBMODES-IC8TEM)" \
  release dists/stable > Release.tmp
mv Release.tmp dists/stable/Release
gpg --batch --yes --local-user "$KEY" --clearsign -o dists/stable/InRelease dists/stable/Release
gpg --batch --yes --local-user "$KEY" --armor --detach-sign -o dists/stable/Release.gpg dists/stable/Release
gpg --batch --yes --export "$KEY" > nbmodes-ic8tem.gpg
gpg --batch --yes --armor --export "$KEY" > nbmodes-ic8tem.asc
# controllo: la firma si verifica con la sola chiave pubblica appena esportata (come fa apt)
gpgv --keyring ./nbmodes-ic8tem.gpg dists/stable/InRelease
gpgv --keyring ./nbmodes-ic8tem.gpg dists/stable/Release.gpg dists/stable/Release
echo "repository APT pronto: nbmodes-ic8tem $ver"
