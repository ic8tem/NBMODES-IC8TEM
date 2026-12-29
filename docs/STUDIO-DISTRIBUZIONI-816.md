# Distribuzioni della 1.18 (voce 816)

IC8TEM, 29/12/2026, con la tabella di YAEC 1.9.23: «apri nuova sessione: per la 1.18 voglio queste distribuzioni».

Stato al 29/12: **provato su GitHub** col ramo `prova-distribuzioni`, versione `1.18.0-prova` (run Linux 52520526273, Windows 64 bit 52490501237, Windows 32 bit 52515812113, Arch 52490501158, Mac 52490501225). Tutto verde tranne il Mac Apple Silicon, **non provato**: GitHub non aveva macchine libere, come per la 1.17.0 lo stesso giorno. Nessuno ha ancora provato i pacchetti su un PC, un Mac o un Raspberry Pi veri, con radio e audio.

## Riga per riga

| Sistema | Prima della 1.18 | Per la 1.18 | Stato |
|---|---|---|---|
| Windows 10/11 64 e 32 bit | installatore | anche zip senza installare | provato |
| Windows 7 SP1, 8, 8.1 | lo stesso installatore | nessun file a parte: lo dice la tabella | già così; 64 bit con KB2999226 |
| Windows 11 su ARM | non detto | il 64 bit, emulato da Windows | provato sul runner `windows-11-arm`, 64 e 32 bit |
| Windows ARM64 nativo | no | no | **non fattibile ora**: MSYS2 per ARM64 non ha gfortran, solo flang |
| macOS Apple Silicon e Intel | dmg | anche zip dell'app | Intel provato, Apple Silicon no |
| Debian, Ubuntu, Mint x86_64 | deb, AppImage | anche tar.gz | provato su Ubuntu 24.04, Debian 12 e 13 |
| Fedora, openSUSE x86_64 | solo AppImage | rpm | provato su Fedora, Leap 16 e Tumbleweed |
| Slackware x86_64 | no | txz per la -current | provato, solo il decoder; la 15.0 ha glibc 2.33 e serve 2.35 |
| Arch x86_64 | pacchetto e tar.gz | come prima | invariato, provato |
| ARM64: Raspberry Pi OS 64 bit, Debian, Fedora, Slackware | no | deb, rpm, txz, tar.gz, AppImage | provato su Debian 12 e 13, Fedora e Slackware ARM64 |
| Arch Linux ARM | flusso fermo alla 1.6.0 | pacchetto e tar.gz | riacceso e provato |
| Raspberry Pi 32 bit (ARMv7) | no | secondo gruppo | possibile ma difficile, e lento sui Pi vecchi: non promesso |
| Linux 32 bit (i686) | no | secondo gruppo | plausibile con Debian 12 a 32 bit: non promesso |
| Alpine (musl) | no | secondo gruppo | difficile: linuxdeploy non va su musl e le pile dei thread sono piccole |
| FreeBSD, OpenBSD | no | no | **non fattibile per la 1.18**: GitHub non ha macchine BSD e il codice non è mai stato compilato lì |
| Codice sorgente | zip di GitHub | come prima | già presente in ogni release |

## Come è fatto

- **Una compilazione per architettura.** `nbmodes-linux.yml` ha una matrice x86_64 e ARM64. Dall'albero dell'AppImage, che ha già dentro Qt, Hamlib e le altre librerie, `packaging/linux/crea-pacchetti.sh` ricava tar.gz, rpm, txz e il deb ARM64. Il deb amd64 lo usa il repository APT: resta com'era, ma dal 29/12 ha dentro anche Boost, perché Debian 13 non ha più la 1.74 e il pacchetto non si installava.
- **Prima i pacchetti di sempre.** Si caricano per primi; gli altri vanno in artefatti a parte e le prove vengono dopo.
- **Prova minima** (`.github/scripts/prova-pacchetto.sh`): il pacchetto si installa in una distribuzione pulita, il decoder legge `samples/FT8/210703_133430.wav` (14 righe attese; almeno 12 dove i conti in virgola mobile cambiano) e NBMODES si avvia e si chiude. Su Slackware solo il decoder, perché l'immagine non ha X11.
- **`char` col segno anche su ARM** (`CMakeLists.txt`): su Linux ARM è senza segno, sui PC no, e i decoder potrebbero cambiare.
- **Release:** `nbmodes-carica-release.yml` prende i pacchetti nuovi da solo. Obbligatori restano solo quelli di Windows; chi manca è scritto negli avvisi, nel riepilogo e nella tabella delle note. Si aggiunge dopo rilanciando con la sua run.
- **Tabella:** elenco unico in `.github/scripts/tabella-scarica.sh`. Nelle note vanno le righe `@TABELLA_IT@` e `@TABELLA_EN@`.
- I nomi vecchi non cambiano: aggiornamenti automatici e repository APT e pacman cercano quelli.

## Tempi su GitHub Actions

Il repository è pubblico: i minuti sono gratis. Il limite è di 20 lavori insieme, 5 sui Mac.

| Flusso | Prima (23-29/12) | Con la 816 (29/12) |
|---|---|---|
| Windows 64 bit | 171-212 min | 200 min, più 1 min di prova |
| Windows 32 bit | 22-45 min | 25 min, più 1 min di prova; 145 min la prima volta su un ramo nuovo (MXE da rifare) |
| macOS | 21-68 min | Intel 150 min in questa run; Apple Silicon non partito |
| Linux | 12-21 min | 18-19 min le due architetture insieme, più 1 min di prove |
| Arch | 12-20 min | x86_64 14 min, ARM64 29 min, insieme |

In tutto circa 7 ore di macchina per versione, contro circa 6 (somma dei lavori, col Mac ai tempi del 25/12). La release aspetta comunque Windows 64 bit, quindi l'attesa non cambia. I pacchetti Linux nuovi pesano circa 590 MB in tutto.

## Da sapere

- Sul ramo di prova, `[salta macos]`, `[salta win64]`, `[salta win32]` e `[salta arch]` nel messaggio del commit non rifanno i flussi già buoni.
- Il deb ARM64 non ha il repository APT: si aggiorna a mano.
- L'IC-7610 via USB 3 (libreria FTDI) non c'è su ARM.
- Le prove su GitHub non toccano radio, schede audio né schermi veri.
