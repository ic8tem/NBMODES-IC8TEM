# Voce 58 – pacchetti Arch Linux (ramo `v58-arch`, worktree `src-v58`)

Commit **018f2086a** su `v58-arch` (da `lavoro-locale` cdd80da1d). Niente push, niente unione.

- `packaging/archlinux/PKGBUILD` (x86_64) e `packaging/archlinuxarm/PKGBUILD` (aarch64), pkgver 1.6.0.
  File comuni (qt5-build.sh, nbmodes.sh, LEGGIMI-portatile.txt) spostati in `packaging/archlinux/`.
- Dipendenze: **niente qt5-base/qt5-multimedia/qt5-serialport** perché Arch non ha più pacchetti Qt5
  (già scoperto il 7/12, `docs/CRITICITA-E-LEZIONI.md` §5): Qt 5.15 (rami KDE) + OpenSSL 3.5 e Hamlib 4.7 dentro il
  pacchetto, in /opt/nbmodes-ic8tem.
- `.github/workflows/nbmodes-archlinux.yml` (rinominato da nbmodes-archlinuxarm.yml): solo workflow_dispatch
  (entrambe/x86_64/aarch64; aarch64 su `ubuntu-24.04-arm`, oppure QEMU se si spunta aarch64_qemu) e workflow_call dal
  collaudo (di serie solo x86_64, IC8TEM 8/12: «arch64 linux non mi serve più»). Tolta la partenza sul push di cloud-claude.
- `nbmodes-collaudo.yml`: chiama il file nuovo (job `archlinux`).
- Manuale it/en (sezione Installare) e COMMIT-MANCANTI voce 58.
- CMakeLists.txt non toccato (il decoder AVX2 è già acceso solo su x86_64).

Verificato qui: `bash -n` dei due PKGBUILD e di tutti i blocchi `run:`, sourcing dei PKGBUILD, YAML letto con node
(pacchetto `yaml`), matrice corretta in 6 combinazioni. **Non verificato**: la compilazione vera, serve push +
esecuzione su GitHub (decide IC8TEM). Con QEMU la prima Qt 5.15 aarch64 rischia il limite di 6 ore.

Da fare fuori dal mio perimetro: `docs/CRITICITA-E-LEZIONI.md` §5 cita ancora `packaging/archlinuxarm/qt5-build.sh`
(ora `packaging/archlinux/qt5-build.sh`).
