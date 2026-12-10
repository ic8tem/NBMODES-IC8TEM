# NBMODES-IC8TEM – criticità incontrate e lezioni (1.3 → 1.4.1, dicembre 2026)

Promemoria per il futuro (IC8TEM, 7/12: «se hai memoria delle criticità intervenute in questi giorni, inserisci un
file md di commento»). Per ogni voce: che cosa è successo, la causa, come si è risolto, cosa fare la prossima volta.

## 1. Compilazione e CI (GitHub Actions)

**Il collaudo non partiva più, senza errori visibili (7/12).**
- Causa: le note di rilascio stanno dentro lo script `run:` della bozza. Uno script che contiene espressioni `${{ … }}`
  è valutato come espressione, e GitHub ha un limite di circa 21 000 caratteri. Superato il limite, GitHub scarta
  tutto il file: ogni push dava una «run» fallita con 0 job, attribuita al ramo sbagliato.
- Soluzione (f553ecf): nello script niente `${{ }}`; si usano le variabili d'ambiente `$GITHUB_REPOSITORY` e
  `$GITHUB_SHA`.
- Per il futuro: una run con 0 job e «failure» vuol dire file del workflow non valido. Controllare la lunghezza
  degli script e la presenza di `${{` prima di allungare le note.

**Test «Failed» senza spiegazione nella CI Windows.**
- Causa: su Windows ctest non mostra l'uscita standard di QtTest.
- Soluzione: `main` propria nei test (test_hamlib_transceiver, test_displaytext). Il rapporto va in un file e poi
  su stderr, poi nel log si cerca «Rapporto QtTest» / «FAIL!».
- Per il futuro: si possono aggiungere altri test con la stessa `main` quando falliscono senza motivo leggibile.

**Niente compilazione in locale.**
- La macchina di lavoro non ha gfortran né le intestazioni di Qt, e la rete per installare pacchetti è chiusa. Ogni
  verifica passa dalla CI: build da 26 a 47 min, poi «Run tests» da circa 62 min.
- Per questo i commit «Non compilato» vanno sempre ricontrollati dopo la run.

**Compilare senza pubblicare.**
- Il push su `collaudo` crea la bozza, e l'aggiornamento silenzioso la offre a chi ha il token.
- `build-selected-artifacts.yml` non parte più: le immagini Linux dell'organizzazione WSJTX su GHCR danno 404.
- Soluzione: il workflow `nbmodes-collaudo` ha l'ingresso `bozza` (false = compila e prova, nessuna bozza). Si lancia
  da `cloud-claude` con `gh workflow run nbmodes-collaudo.yml --ref cloud-claude -f suffix=-prova -f bozza=false`.
- Il dispatch manuale funziona solo per workflow che esistono anche sul ramo principale. Per i workflow nuovi:
  trigger `push` sul ramo di lavoro filtrato per `paths`.

**Altri limiti dell'ambiente.**
- Gli artefatti delle run non si scaricano da qui: il blob storage di Azure è bloccato dal proxy. Si leggono solo i
  log dei job (`gh api repos/…/actions/jobs/<id>/logs`).
- Annullare le run dalla sessione è stato negato due volte. Le run superate vanno lasciate finire.
- GraphQL non è disponibile (`gh release list` fallisce): si usa `gh api repos/…/releases`.
- Il repository dice «This repository moved»: è solo un avviso, i push vanno.

## 2. Errori di codice trovati dopo la compilazione

- **Compilazione 1.4.0** (item 30): QSplashScreen e MessageClient incompleti in mainwindow_nbmlayout. Mancava un
  include.
- **QRadioButton dichiarato dentro il namespace sbagliato** (Notifiche): errore di compilazione. Le dichiarazioni
  anticipate dei tipi Qt vanno fuori da `nbm::`.
- **Uso dopo la liberazione** (`menu->clear()` cancellava azioni ancora collegate, menu ☰): le azioni vanno create
  con il pulsante come padre.
- **`nbmApplyDefaults` girava anche nei test** e cambiava le impostazioni. Va chiusa dentro il ramo non-test e
  saltata col tema «WSJT-X classico».
- **QVariant con QList<HighlightInfo>** non si confronta per valore: confrontare le liste estratte.
- **Righe stile JTDX**: indice di colonna sbagliato (21+p, non 20+p). Col DT negativo si fondevano «-3-0.1»: resta
  uno spazio. La sigla a priori a volte arriva già dopo il separatore nbsp e restava attaccata al carattere di
  controllo (hideHintChar, 8b0565e).
- **Hamlib, prova del wattmetro**: dopo una lettura fallita di RFPOWER_METER_WATTS la potenza restava 12500 invece
  di 0 (`update_power (0)` in HamlibTransceiver).
- **Colore «altro messaggio standard»**: con le serie chiara/scura la chiave in uso si salva sempre. La prova della
  revisione C13 si aspettava il contrario e andava aggiornata, non il codice.

## 3. Radio e Hamlib

**Elecraft K3/K3S: «Protocol error» su `OM;` all'apertura (7/12).**
- Hamlib chiede le opzioni montate e il K3 risponde con circa 15 caratteri. Nel registro c'erano 3 caratteri
  storpiati (`1 ;`): comunicazione disturbata, non un guasto del K3.
- Da provare prima: Handshake «Nessuno» (era «Hardware»), velocità uguale a CONFIG:RS232, nessun altro programma
  sulla COM.
- Hamlib aggiornata al ramo 4.7 (4.7.3 in prova): le correzioni K3/K3S/K4 di novembre e dicembre sono lì e non
  nella 4.7.2 del 21/6. Le patch NBMODES (FUNcube, orologio Windows) si applicano senza ritocchi.
- K3 con transverter (K144XV o esterno): via CAT dà già la frequenza vera, per esempio 144 MHz. Lo spostamento
  transverter di NBMODES va lasciato a zero.

## 4. MSK144 e display MS

- **Ping visti in ritardo**: con la doppia passata (WSJT-X+MSHV) le righe (W) aspettavano la fine del periodo per
  fondersi con MSHV. Ora (W) esce subito e MSHV cambia solo il segno in (WM).
- **Decoder in tempo reale di WSJT-X**: non trova tutti i ping (registro del 7/12, PA0V RR73 a 6,1 s: solo il clic
  destro). Da qui la decodifica automatica dei ping appena finiti, col metodo del clic.
- **Registro dettagliato**: è la fonte migliore per i tempi («Display MS: clic …», «Decodifica sostituita …»,
  «TX: messaggio …»). Va chiesto subito quando c'è un dubbio sui tempi.

## 5. Linux (Arch, Manjaro, EndeavourOS, Arch Linux ARM)

- **Arch non ha più nessun pacchetto Qt5** (qt5-base, qt5-serialport, qt5-multimedia, qt5-websockets, qt5-tools).
  NBMODES è Qt5, quindi il pacchetto porta la sua Qt 5.15 (rami KDE kde/5.15, `packaging/archlinux/qt5-build.sh`)
  in `/opt/nbmodes-ic8tem/qt5`. La CI la tiene in cache per architettura finché lo script non cambia.
- **OpenSSL 4 di Arch** (ASN1_TIME opaco): la parte TLS di Qt 5.15 non compila. Si compila OpenSSL 3.5 accanto a Qt,
  con i certificati da /etc/ssl.
- **pacman 7 dentro Docker**: il sandbox (Landlock, utente alpm) non è permesso. Serve `pacman --disable-sandbox`,
  anche per makepkg (`PACMAN=` con un piccolo script). L'immagine gomasy/archlinuxarm non ha /etc/pacman.conf da
  modificare.
- **Portatile**: `bin/qt.conf` (Prefix ../qt5) per i plugin; `nbmodes.sh` mette ./lib e ./qt5/lib in
  LD_LIBRARY_PATH.
- ~~A lungo termine: portare NBMODES a Qt6~~ — voce 61 ANNULLATA 11/12 da IC8TEM: «la voce che chiede qt6 la cancelli» (Qt6 non gira su Windows 7): si resta su Qt5 (Linux porta la sua Qt 5.15).

## 6. JTDX come fonte

- Il pacchetto rpm della rc9 è compresso in zstd: si estrae con Node 22 (`zlib.zstdDecompressSync`), come nella skill
  di IC8TEM.
- Contiene solo i binari: i nomi dei file del decoder si leggono con `strings jtdxjt9`.
- Il sorgente pubblico (github.com/jtdx-project/jtdx) è del 2022 (2.2.159). Le aggiunte della rc9 (superfox, getsnr,
  chknstdcall…) non sono pubblicate.
- NBMODES ha già quasi tutto il decoder FT8 di JTDX (lib/ft8var). La compensazione AGC era presente ma mai chiamata.

## 7. Modo di lavorare con IC8TEM

- Mai su `collaudo` senza «pubblica» o «compila e pubblica»; un nuovo «aspetta che ti dico» blocca di nuovo.
  «Compila senza pubblicare» = `bozza=false`.
- Quello che IC8TEM rimanda («prossima versione») resta solo su `cloud-claude`. Per la versione in uscita si fa
  cherry-pick sul ramo `collaudo` di tutto tranne quello: così è stato fatto per la 1.4.1 senza l'AGC.
- Tenere aggiornati `docs/COMMIT-MANCANTI.md` e `docs/REQUISITI-IC8TEM.md` a ogni giro di richieste.
