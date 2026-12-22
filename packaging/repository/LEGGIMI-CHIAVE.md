# Repository Linux di NBMODES: cosa fare una volta sola (IC8TEM)

Voce 552. IC8TEM aveva chiesto: «si può usare update manager su linux per le distro?».
Il job `repository` di `.github/workflows/nbmodes-carica-release.yml` mette su GitHub Pages:

- un repository **APT** firmato, per Ubuntu, Mint e Debian (Update Manager, Aggiornamenti software, `apt upgrade`);
- un repository **pacman** firmato, per Arch, Manjaro ed EndeavourOS (`pacman -Syu`, Pamac).

Indirizzo: <https://ic8tem.github.io/NBMODES-IC8TEM/>.

Prima di questi passi il job viene saltato e la release esce come sempre. I passi li fa solo IC8TEM: la chiave non
la genera Claude e non va mai scritta in un file del repository.

## 1. Creare la chiave GPG (sul PC, in Git Bash)

Git per Windows contiene già `gpg`. Apri **Git Bash** e incolla una riga alla volta:

```bash
export GNUPGHOME="$HOME/nbmodes-chiave-repository"
mkdir -p "$GNUPGHOME" && chmod 700 "$GNUPGHOME"
gpg --batch --pinentry-mode loopback --passphrase '' --quick-generate-key "NBMODES-IC8TEM repository" rsa4096 sign 10y
gpg --list-secret-keys --with-colons | awk -F: '/^fpr:/ {print $10; exit}'
```

L'ultima riga stampa l'**impronta**: 40 caratteri esadecimali. Scrivila da parte, serve per i controlli.

La chiave non ha password. Nella CI non si può scrivere una password, e la chiave resta solo nel secret di GitHub e
nella copia di riserva.

## 2. Esportarla e metterla nel secret `APT_GPG_KEY`

```bash
gpg --armor --export-secret-keys > "$HOME/Desktop/chiave-segreta.asc"
```

1. Apri <https://github.com/ic8tem/NBMODES-IC8TEM/settings/secrets/actions>.
2. Premi **New repository secret**.
3. In **Name** scrivi `APT_GPG_KEY`.
4. In **Secret** incolla tutto il contenuto di `chiave-segreta.asc`, aperto col Blocco note, comprese le righe
   `-----BEGIN PGP PRIVATE KEY BLOCK-----` e `-----END ...-----`.
5. Premi **Add secret**.
6. **Copia di riserva:** copia la cartella `C:\Users\IC8TEM\nbmodes-chiave-repository` su una chiavetta tenuta da parte.
7. Cancella `chiave-segreta.asc` dal Desktop e svuota il cestino.

Se la chiave si perde se ne fa una nuova, ma tutti gli utenti Linux devono rifare il passo della chiave del manuale.

## 3. Accendere GitHub Pages

1. Apri <https://github.com/ic8tem/NBMODES-IC8TEM/settings/pages>.
2. In **Build and deployment › Source** scegli **GitHub Actions**.
3. Apri <https://github.com/ic8tem/NBMODES-IC8TEM/settings/environments> e scegli l'ambiente **github-pages**.
4. In **Deployment branches and tags** premi **Add deployment branch or tag rule** e scrivi `carica-release`.
   Senza questo passo GitHub rifiuta la pubblicazione: il workflow gira solo dal ramo `carica-release`.

## 4. Prima pubblicazione, per la 1.12.0 già uscita

Il ramo `carica-release` deve avere il workflow nuovo (lo unisce la sessione generale). Poi in
`.github/carica-release.env` lascia `TAG=v1.12.0` e aggiungi questa riga:

```
SOLO_REPOSITORY=1
```

Il push su `carica-release` lo decide IC8TEM. Con `SOLO_REPOSITORY=1` non si carica niente nella release: si fa
solo il repository. Alla release successiva togli la riga.

**Controllo:** <https://ic8tem.github.io/NBMODES-IC8TEM/> deve mostrare la versione e la stessa impronta del passo 1.

## Che cosa controlla il workflow a ogni release

- Si usa solo il TAG che è l'**ultima release pubblica**: una release vecchia non fa tornare indietro gli utenti.
- I nomi dei file devono avere la versione del TAG: `nbmodes-ic8tem_<v>_amd64.deb` e
  `nbmodes-ic8tem-<v>-<pkgrel>-x86_64.pkg.tar.zst`. Se ti dimentichi di alzare `pkgver` nel PKGBUILD, il job si ferma.
- Il nome del pacchetto resta sempre `nbmodes-ic8tem`.
- La versione non deve mai essere più bassa di quella già pubblicata, né per apt né per pacman.
- Le firme si verificano con la sola chiave pubblica prima della pubblicazione.

## AppImage

Dalla versione dopo la 1.12.0 l'AppImage contiene l'informazione di aggiornamento
`gh-releases-zsync|ic8tem|NBMODES-IC8TEM|latest|*x86_64.AppImage.zsync`, e la release ha in più il file `.zsync`.
Chi usa l'AppImage 1.12.0 deve scaricare a mano la versione successiva una volta; dopo bastano AppImageUpdate o
Gear Lever.
