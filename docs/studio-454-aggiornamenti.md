# Voce 454 — aggiornamenti automatici e «token» (studio, 16/12)

IC8TEM, 16/12: «commit iz7auh: dobbiamo fissare i token per aggiornamenti automatici, come procedere in autonomia
tramite github?».

## Decisioni di IC8TEM (16/12 sera) e cosa è stato fatto

- «Con conferma»: scarica e verifica da solo, poi chiede «Installo ora?», mai durante la TX; con «Più tardi» lo
  richiede al prossimo avvio (copia del pacchetto riverificata, niente riscaricamento).
- «Nome nuovo del pacchetto»: `.nbmpkg2`; chi ha la 1.9.0 o la 1.10.0 reinstalla a mano una volta (manuale e
  `.github/note-release/frammenti/voce-454-aggiornamenti.md`).
- «Strada A»: canale solo «stabile», niente token (quello salvato si cancella al primo avvio), controllo all'avvio e
  ogni 24 ore con ETag, pacchetto x86 dal workflow a 32 bit, impronte confrontate prima della pubblicazione.
- Corretti anche i punti 6 (`Uninstall.exe`), 7, 8, 9 e 10 qui sotto e lo script dell'11 (accenti, «%»). Resta il
  punto 11 per la copia a metà (nessuna copia di riserva) e la finestra di Aiuto › Aggiornamenti automatici, pronta
  come patch per dopo la 402.

## In breve

- **Nessun token serve, né a IZ7AUH né agli altri utenti.** Il programma legge le release pubbliche di GitHub senza
  autenticazione. Il campo «Token GitHub» in Aiuto › Aggiornamenti automatici è un resto dei collaudi (le bozze, che
  si vedevano solo con un token): dal 13/12 le bozze non ci sono più e il campo va tolto.
- **L'automazione dal lato di IC8TEM c'è già**: la release la pubblica GitHub Actions con il `GITHUB_TOKEN` del
  workflow, che non esce mai da GitHub. Nessuna chiave va messa nel programma, nei file distribuiti o nei documenti.
- **Trovato un difetto serio, corretto in questo commit**: la versione a 32 bit prendeva il pacchetto a 64 bit.

## 1. Com'è oggi

Codice: `widgets/NbmUpdater.cpp`, `widgets/NbmVersionCompare.hpp` (funzioni pure, prova `test_nbm_version_compare`),
finestra e riavvio in `widgets/mainwindow_nbmlayout.cpp` (`nbmSetupUpdater`, `nbmUpdaterDialog`). Fatto il 30/11
(rc4r, «aggiornamenti silenziosi con riavvio automatico»), voce 29 (V2) l'8-9/12.

| Cosa | Oggi |
|---|---|
| Da dove legge | `https://api.github.com/repos/ic8tem/NBMODES-IC8TEM/releases?per_page=30` (API pubblica) |
| Token | facoltativo, solo dal portachiavi di Windows, scritto a mano dall'utente nella finestra; serviva per le bozze |
| Quando | 90 s dopo l'avvio, poi ogni 30 minuti; dopo un errore di rete ogni 60 minuti; mai in `--test-mode` |
| Quali versioni | canale «collaudo» di serie (anche bozze e pre-release), «stabile» (solo pubbliche), «sviluppo» (solo `-dev`, build speciali) |
| Cosa scarica | l'allegato `.nbmpkg` della release (file compressi di NBMODES, non l'installatore) |
| Come verifica | SHA-256 del file scaricato confrontato col campo `digest` che GitHub calcola sull'allegato; se manca o non torna, scartato |
| Come installa | **da solo**: a stazione ferma (niente TX, Abilita TX e Accorda spenti, nessuna finestra aperta) per 2 minuti, uno script copia i file in `C:\NBMODES-IC8TEM` e riavvia con gli stessi argomenti; due tentativi falliti e quella versione non si riprova |
| Sistemi | solo Windows (x64 e x86); macOS e Linux non controllano |
| Windows 7 | TLS 1.2 fatto da OpenSSL incluso nell'installatore, non da Windows: funziona |

Pubblicazione (memoria «1.10.0 pubblicata»): push sul ramo `carica-release` con `.github/carica-release.env`; il
workflow `nbmodes-carica-release.yml` (permessi `contents: write`, `GITHUB_TOKEN`) crea la release come bozza, allega i
file, la pubblica come «latest» e controlla che gli SHA-256 calcolati da GitHub siano uguali a quelli dei file.
Release pubbliche oggi: solo v1.9.0 e v1.10.0, entrambe con un solo pacchetto, `…-windows-x64-update.nbmpkg`.

## 2. Cosa manca o non va

1. **La 32 bit prendeva il pacchetto a 64 bit (CORRETTO qui).** Il programma accettava il primo `.nbmpkg` qualsiasi.
   L'installatore x86 della 1.9.0 ha la stessa versione e lo stesso codice: avrebbe scaricato il pacchetto x64 della
   1.10.0 e l'avrebbe copiato sopra. Su Windows a 32 bit (proprio i PC per cui esiste) NBMODES non parte più e non
   può nemmeno accorgersene; serve reinstallare a mano. Ora il nome deve dire `-windows-x64-` o `-windows-x86-` come
   la build (`nbm::version::packageMatchesArch`, `buildArch`), prova `package_arch` e `pick_by_arch`.
   **Resta un rischio**: le 1.9.0 e 1.10.0 a 32 bit già installate hanno il codice vecchio e prenderanno il prossimo
   `.nbmpkg` a 64 bit che si pubblica (domanda 3).
2. **Token e bozze**: il canale di serie è «collaudo» e la finestra chiede un token con permesso di scrittura sul
   repository. A un tester non serve: GitHub mostra le bozze solo a chi può scrivere nel repository, quindi anche con
   un suo token non le vedrebbe. E un token con permesso di scrittura sul PC di un utente è un rischio in più.
   Con la regola del 13/12 (solo release ufficiali) il canale deve essere solo «stabile» e il campo token sparire.
   Oggi non fa danni solo perché non esistono bozze né pre-release; se un giorno se ne pubblicasse una, le
   installazioni col canale di serie la prenderebbero.
3. **Silenzioso**: l'installazione e il riavvio partono senza chiedere (scelta del 30/11). La regola proposta per
   questa voce è il contrario: «solo dopo la conferma dell'operatore». Da decidere (domanda 1).
4. **Frequenza**: ogni 30 minuti per ogni istanza (`--rig-name`). L'API senza token concede 60 richieste all'ora per
   indirizzo IP, condivise da tutti i programmi dietro lo stesso IP (radio club, rete mobile). Basta all'avvio e una
   volta al giorno, con `If-None-Match` (ETag) per non riscaricare l'elenco uguale.
5. **Fiducia**: lo SHA-256 viene dalla stessa fonte del file (GitHub). Protegge da file rovinati o cambiati per
   strada, **non** da chi prendesse l'account GitHub di IC8TEM o il ramo `carica-release`. Difese: autenticazione a
   due fattori sull'account, ramo `carica-release` protetto, release immutabili (impostazione di GitHub). Una firma
   vera (chiave privata fuori da GitHub) toglierebbe l'«autonomia» e oggi non serve.
6. **Cartella**: l'installatore dà a tutti gli utenti autenticati il permesso di modifica su `C:\NBMODES-IC8TEM`
   (serve per aggiornare senza amministratore). Su un PC con più utenti un altro utente potrebbe cambiare
   `nbmodes.exe`, e anche `Uninstall.exe`, che la disinstallazione dal Pannello di controllo esegue come
   amministratore. Sui PC di stazione (un utente solo) il rischio è basso; rimedio nell'installatore: togliere il
   permesso di modifica a `Uninstall.exe`.

Trovati con la verifica avversaria del 16/12 (agente in sola lettura), da correggere nella strada A:

7. **Release pubblica prima del controllo delle impronte**: in `nbmodes-carica-release.yml` la riga
   `gh release edit --draft=false --latest` viene **prima** del confronto degli SHA-256. Se il confronto fallisce la
   release è già pubblica e gli aggiornamenti la distribuiscono. Va spostata dopo (testo nel paragrafo 5).
8. **Token rubabile**: il token chiesto ha permesso di scrittura e sta nel portachiavi, leggibile da ogni programma
   dello stesso utente. Un malware sul PC di chi l'ha messo potrebbe pubblicare una release falsa con un pacchetto
   suo: GitHub ne calcola il `digest` da sé, il controllo passa e tutti si aggiornerebbero. Un token scaduto, poi,
   dà sempre errore 401 e ferma anche gli aggiornamenti pubblici. Altro motivo per toglierlo.
9. **Riscaricamento senza fine**: se lo SHA-256 non torna o il pacchetto non si apre (per esempio l'antivirus mette
   in quarantena `nbmodes.exe` nella cartella temporanea), la versione non viene segnata come fallita e i 40-100 MB
   si riscaricano ogni 30 minuti (fino a qualche GB al giorno su 4G o satellite).
10. **Sul PC vecchio**: SHA-256, decompressione e scrittura dei ~100 MB avvengono nel thread della finestra, anche
    durante la TX: su Windows 7 con 4 GB può fermare la finestra per qualche secondo. Nessun tempo massimo sulle
    richieste di rete (in Qt 5.15 c'è `setTransferTimeout`): una connessione appesa ferma l'aggiornamento fino al
    riavvio.
11. **Copia a metà**: lo script aspetta la chiusura al massimo 2 minuti, poi copia comunque; se un file è bloccato
    (decoder, antivirus) restano file vecchi e nuovi mescolati, senza copia di riserva. Lo script è scritto nella
    codifica ANSI ma `cmd` lo legge in OEM: con lettere accentate nel percorso della cartella temporanea
    (nome utente «Nicolò») il percorso è sbagliato.

Verificato che regge: TLS controllato (nessun errore SSL ignorato), redirect seguiti a mano e token mandato solo ad
`api.github.com`, pacchetto senza `digest` scartato, percorsi con `..`, assoluti o con `:` rifiutati all'apertura.
Un attaccante qualunque, da remoto, oggi non riesce a far installare un file falso; ci riesce solo chi prende
l'account GitHub, un token con scrittura, il ramo `carica-release` o il PC dove si compilano i pacchetti.

## 3. Due strade

### Strada A — tenere l'aggiornatore di oggi e chiuderne i buchi (consigliata)

Nel programma (piccolo, una volta libero `mainwindow_nbmlayout.cpp` dopo la 402):
- canale fisso «stabile» (solo release pubblicate e non pre-release; `sviluppo` resta per le build `-dev`); via il
  campo token dalla finestra e, all'avvio, via il token dal portachiavi se c'era;
- controllo all'avvio e poi ogni 24 ore, con ETag e un tempo massimo per le richieste;
- pacchetto con SHA-256 sbagliato o non apribile: segnato come fallito fino al riavvio (niente riscaricamenti);
  verifica e decompressione fuori dal thread della finestra; script scritto in modo che regga gli accenti;
- se IC8TEM lo sceglie (domanda 1): niente riavvio da solo, ma riga nella barra di stato «NBMODES 1.11.0 pronta,
  verificata (SHA-256)» e pulsante «Aggiorna e riavvia» che funziona solo a TX spenta.

Su GitHub (testo nel paragrafo 5, da mettere in un giro successivo): pacchetto `…-windows-x86-update.nbmpkg` anche
dal workflow a 32 bit, allegato alla release.

Rischi: pochi, il meccanismo è già in uso dal 30/11 e provato con le release 1.9.0 → 1.10.0 a 64 bit.

### Strada B — file `latest.json` nella release

Il workflow, prima di pubblicare la release, scrive `latest.json` (versione, nome, indirizzo e SHA-256 di
installatori e pacchetti x64/x86) e lo allega. Il programma legge
`https://github.com/ic8tem/NBMODES-IC8TEM/releases/latest/download/latest.json`: GitHub manda sempre all'ultima
release pubblicata (mai bozze né pre-release), e questo indirizzo non conta nel limite di 60 richieste dell'API.

Rischi: un formato in più da tenere uguale fra workflow e programma; il `latest.json` viene dallo stesso account,
quindi non aggiunge fiducia rispetto al `digest` di oggi; se si sbaglia il workflow, nessuno riceve aggiornamenti.
Ha senso solo se il limite dell'API diventasse un problema vero. Si può aggiungere dopo la A senza buttare niente.

## 4. Cosa fa IC8TEM una volta su GitHub, cosa resta automatico

Una volta sola (dalle impostazioni del repository, nessun token da creare né da copiare):
1. Account: autenticazione a due fattori accesa (se non lo è già).
2. Settings › Actions › General › Workflow permissions: lasciare «Read repository contents» di serie; i workflow che
   pubblicano dichiarano già da soli `permissions: contents: write`.
3. Settings › Rules: proteggere `carica-release` e `collaudo` (niente force push, niente cancellazione, push solo da
   IC8TEM).
4. Settings › General › Releases: accendere le release immutabili, se l'opzione c'è (dopo la pubblicazione file e
   tag non si cambiano più).
5. Il token personale scritto in passato nella finestra degli aggiornamenti (se c'è) va revocato su github.com ›
   Settings › Developer settings.

Automatico, a ogni versione dopo il «sì, pubblica»: il workflow compila o raccoglie i pacchetti, li allega, controlla
gli SHA-256 e pubblica la release; i programmi la vedono da soli al controllo successivo. Nessun segreto esce da GitHub.

## 5. Testo proposto per i workflow (NON applicato)

In `nbmodes-win32.yml`, dopo il pacchetto: lo stesso passo di `build-windows.yml` con il nome a 32 bit:

```yaml
      - name: Pacchetto di aggiornamento x86 (voce 454)
        run: python3 .github/scripts/make-nbm-update-pkg.py <cartella installata> \
               "out/NBMODES-IC8TEM-${NBM_VERSION}-windows-x86-update.nbmpkg"
```

In `nbmodes-carica-release.yml`, per tutte e due le strade: il blocco `gh api … impronte.txt` e il confronto con i
file vanno **prima** di `gh release edit "$TAG" --draft=false --latest` (la release resta bozza se un'impronta non
torna; il `digest` GitHub lo calcola anche sugli allegati della bozza).

Nello stesso file, solo per la strada B, sempre **prima** della pubblicazione:

```yaml
          gh api "repos/$GITHUB_REPOSITORY/releases/tags/$TAG" > rel.json
          jq --arg v "${TAG#v}" '{version: $v, tag: .tag_name, files: [.assets[]
              | select(.name | test("-windows-x(64|86)-(setup\\.exe|update\\.nbmpkg)$"))
              | {name, url: .browser_download_url, sha256: (.digest | ltrimstr("sha256:")), size}]}' rel.json > latest.json
          gh release upload "$TAG" --clobber latest.json
```

## 6. Domande per IC8TEM

1. Aggiornamento **da solo** a stazione ferma come oggi (scelta del 30/11), oppure **avviso nella barra e conferma**
   dell'operatore?
2. Strada A (consigliata) o anche la B?
3. Le 1.9.0 e 1.10.0 **a 32 bit** già installate prenderebbero il prossimo pacchetto a 64 bit. Per proteggerle si può
   dare ai pacchetti nuovi un nome che il codice vecchio non riconosce (per esempio `.nbmpkg2`): allora anche chi ha
   la 64 bit installa a mano una volta la 1.11.0. Oppure si lascia così, se gli scaricamenti dell'installatore x86 sono
   pochissimi (si contano con `ci-cd/release_download_stats.py`).
