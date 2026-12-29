# Distribuzioni della 1.18 (voce 816)

IC8TEM, 29/12/2026, con la tabella di YAEC 1.9.23: «apri nuova sessione: per la 1.18 voglio queste distribuzioni».

Stato al 29/12: tutto scritto, **niente ancora provato su GitHub**. Serve il ramo di prova `prova-distribuzioni`.

## Riga per riga

| Sistema | Prima della 1.18 | Per la 1.18 | Stato |
|---|---|---|---|
| Windows 10/11 64 e 32 bit | installatore | anche zip senza installare | scritto |
| Windows 7 SP1, 8, 8.1 | lo stesso installatore | nessun file a parte: lo dice la tabella | già così; 64 bit con KB2999226 |
| Windows 11 su ARM | non detto | il 64 bit, emulato da Windows | da provare sul runner `windows-11-arm` |
| Windows ARM64 nativo | no | no | **non fattibile ora**: MSYS2 per ARM64 non ha gfortran, solo flang |
| macOS Apple Silicon e Intel | dmg | anche zip dell'app | scritto |
| Debian, Ubuntu, Mint x86_64 | deb, AppImage | anche tar.gz | scritto |
| Fedora, openSUSE x86_64 | solo AppImage | rpm | scritto |
| Slackware x86_64 | no | txz per la -current | scritto; la 15.0 ha glibc 2.33 e serve 2.35 |
| Arch x86_64 | pacchetto e tar.gz | come prima | invariato, con una prova in più |
| ARM64: Raspberry Pi OS 64 bit, Debian, Fedora, Slackware | no | deb, rpm, txz, tar.gz, AppImage | scritto, codice mai compilato lì |
| Arch Linux ARM | flusso fermo alla 1.6.0 | pacchetto e tar.gz | riacceso |
| Raspberry Pi 32 bit (ARMv7) | no | secondo gruppo | possibile ma difficile, e lento sui Pi vecchi: non promesso |
| Linux 32 bit (i686) | no | secondo gruppo | plausibile con Debian 12 a 32 bit: non promesso |
| Alpine (musl) | no | secondo gruppo | difficile: linuxdeploy non va su musl e le pile dei thread sono piccole |
| FreeBSD, OpenBSD | no | no | **non fattibile per la 1.18**: GitHub non ha macchine BSD e il codice non è mai stato compilato lì |
| Codice sorgente | zip di GitHub | come prima | già presente in ogni release |

## Come è fatto

- **Una compilazione per architettura.** `nbmodes-linux.yml` ha una matrice x86_64 e ARM64. Dall'albero dell'AppImage, che ha già dentro Qt, Hamlib e le altre librerie, `packaging/linux/crea-pacchetti.sh` ricava tar.gz, rpm, txz e il deb ARM64. Il deb amd64 resta quello di sempre: lo usa il repository APT.
- **Prima i pacchetti di sempre.** Si caricano per primi; gli altri vanno in artefatti a parte e le prove vengono dopo.
- **Prova minima** (`.github/scripts/prova-pacchetto.sh`): il pacchetto si installa in una distribuzione pulita, il decoder legge `samples/FT8/210703_133430.wav` (14 righe attese; almeno 12 dove i conti in virgola mobile cambiano) e NBMODES si avvia e si chiude. Su Slackware solo il decoder, perché l'immagine non ha X11.
- **`char` col segno anche su ARM** (`CMakeLists.txt`): su Linux ARM è senza segno, sui PC no, e i decoder potrebbero cambiare.
- **Release:** `nbmodes-carica-release.yml` prende i pacchetti nuovi da solo. Obbligatori restano solo quelli di Windows; chi manca è scritto negli avvisi, nel riepilogo e nella tabella delle note. Si aggiunge dopo rilanciando con la sua run.
- **Tabella:** elenco unico in `.github/scripts/tabella-scarica.sh`. Nelle note vanno le righe `@TABELLA_IT@` e `@TABELLA_EN@`.
- I nomi vecchi non cambiano: aggiornamenti automatici e repository APT e pacman cercano quelli.

## Tempi su GitHub Actions

Il repository è pubblico: i minuti sono gratis. Il limite è di 20 lavori insieme, 5 sui Mac.

| Flusso | Durata vista (23-29/12) | In più con la 816 (stima) |
|---|---|---|
| Windows 64 bit | 171-212 min | 5-15 min |
| Windows 32 bit | 22-45 min | 5-15 min |
| macOS | 21-68 min | 2-5 min |
| Linux | 12-21 min | ARM64 in parallelo; pacchetti e prove 10-25 min |
| Arch | 12-20 min | Arch ARM in parallelo, durata non nota |

La release aspetta comunque Windows 64 bit, quindi l'attesa totale dovrebbe cambiare di poco. Le stime vanno sostituite con i numeri della run di prova.

## Da sapere

- Il deb amd64 chiede la Boost della distribuzione su cui è compilato: su Debian 13 potrebbe non installarsi. La prova lo dirà; il rimedio è farlo come quello ARM64.
- Il deb ARM64 non ha il repository APT: si aggiorna a mano.
- L'IC-7610 via USB 3 (libreria FTDI) non c'è su ARM.
- Le prove su GitHub non toccano radio, schede audio né schermi veri.
