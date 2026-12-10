# Voce 101 — collaudo di Wait & Pounce e del tasto destro su Abilita TX (10/12)

Richiesta di IC8TEM (9/12 notte): «mi raccomando al commit per cui io clicco sul tasto destro "abilita tx" e il programma resta
in attesa di quel dx che è scritto nella casella del nominativo; poi con un commit fai un collaudo delle impostazioni del wait
and pounce».

## Come si è provato
- **Logica pura** (QtTest `test_nbm_wp_collaudo`, 32 prove): clic W&P (`nbm::wp::clickOutcome`), tendina «CQ:»
  (`nbm::wp::selfShown`), ripetizioni senza risposta e «poi CQ» (`widgets/NbmAutoSeqRepeat.hpp`), watchdog e giro
  dell'aggancio (`nbm::CallArm`), Caccia W&P+ (`nbm::huntScore`). Con loro restano verdi `test_nbm_call_arm` (9),
  `test_nbm_wait_pounce` (7), `test_wait_feature_policy` (49) e le prove grafiche `test_wsjtx_wait_features` e
  `test_wsjtx_best_sp`. Quest'ultima falliva dalla voce 99 («Right-click did not activate Wait and Pounce»: armava W&P col
  tasto destro su Abilita TX, che ora è l'aggancio): adesso arma col pulsante W&P (`nbmWaitPounceClick`) e passa tutta.
- **A vista**, `NBMODES-build/foto-v101.sh`: programma avviato con `avvia-prova.sh --test-mode --rig-name=prova-v101` e
  `NBM_TEST_NO_TX` (Abilita TX si accende dalla strada vera, la trasmissione non parte mai). Nominativo di prova IZ0TST JN61.
  - `NBM_WP_CHECK`: passa le viste normale, compatta, MSHV, JTDX, a 1920x1080 e 1366x768. In ognuna: tasto destro vero su
    Abilita TX (pressione, rilascio, menu contestuale al widget sotto il cursore), decodifiche finte di un altro e del DX
    (passate all'aggancio prima dei filtri, come in readFromStdout), cicli del watchdog simulati spostando l'orologio
    dell'aggancio, Halt TX, QSO nel log. Poi i casi del pulsante W&P. Esito `v101-shots/dopo/prova-wp-*.txt`: **TUTTO OK**
    in entrambe le misure; foto `aggancio-<vista>-<misura>-1-attesa/2-chiama/3-watchdog/4-spento.png`.
  - `NBM_WP_WAV` con `NBM_TEST_WAVSTART`: WAV FT8 di esempio (`samples/FT8/210703_133430.wav`, CQ di F5RXL ed EA2BFM),
    W&P acceso dal pulsante con «CQ: il primo», in ognuna delle quattro viste. Esito `prova-wp-wav-<vista>.txt`, foto
    `wp-wav-<vista>-armato/scelto.png`.

## Tasto destro su Abilita TX (aggancio, voce 90)

| Impostazione / gesto | Atteso | Visto | Esito |
|---|---|---|---|
| Tasto destro con «IK0PRV» nella casella DX | armato, «In attesa di IK0PRV», cornice arancione | così nelle 4 viste, 2 misure; W&P non cambia | OK |
| Tasto destro con la casella vuota | resta spento, fumetto «scrivi prima un nominativo» | prova pura `rightClickWaitsForTheDxCall` | OK |
| CQ di un altro nominativo | resta in attesa, Abilita TX spento | così nelle 4 viste | OK |
| CQ del DX (anche se i filtri lo nascondono) | chiamata come col doppio clic: DX nella casella, Tx1 «IK0PRV IZ0TST JN61», Abilita TX acceso | così nelle 4 viste; scritta «Chiamo IK0PRV (n/12)» | OK |
| Watchdog 6 min, FT8, nessuna risposta | 12 TX poi Abilita TX spento e di nuovo in attesa (resta armato) | 12 cicli in tutte le viste | OK |
| Ripetizioni senza risposta (4 di serie) durante la chiamata | non contano: vale il watchdog | **prima**: TX fermata alla 5ª (con «poi CQ»: DX cancellato e CQ). Corretto | OK dopo la correzione |
| Il DX ricompare dopo il watchdog | chiama di nuovo | così | OK |
| Halt TX | aggancio spento | così | OK |
| QSO nel log con il DX | aggancio spento | così (con un altro nominativo resta) | OK |
| Secondo tasto destro | aggancio spento | così | OK |
| Caccia W&P+ accesa / Multi Answer / Fox-Hound / QSO con un altro | il DX decodificato non fa scattare (la TX è loro), resta in attesa | Caccia: così a vista; gli altri nella prova pura | OK |

## Wait & Pounce (pulsante W&P, voce 99)

| Impostazione | Atteso | Visto | Esito |
|---|---|---|---|
| Pulsante W&P e voce di menu | stessa spunta ovunque (pulsanti, ☰, Accessori › FT8/FT4) | così in tutte le viste | OK |
| W&P acceso, «CQ: il primo», WAV FT8 | sceglie il primo CQ (F5RXL), Tx1, Abilita TX acceso | vista normale OK; **compatta, MSHV, JTDX: nessuna scelta** (la vista nasconde la scheda della tendina e 13 controlli la davano per spenta). Corretto: ora F5RXL in tutte e quattro | OK dopo la correzione |
| «CQ:» nelle viste compatta, MSHV, JTDX | si deve poter scegliere | **mancava** (solo nella scheda della vista normale). Ora ☰ › Risposta ai CQ (CQ:) e Accessori › FT8/FT4 | OK dopo la correzione |
| «CQ: Nessuna» | W&P resta spento, avviso | così; con la tendina nascosta dalla vista l'avviso va sul pulsante W&P e nella barra (prima su un controllo invisibile) | OK |
| Abilita TX acceso | W&P resta spento | così; **prima senza alcun avviso**, ora «Wait & Pounce: prima spegni Abilita TX» | OK dopo la correzione |
| Funzioni Wait spente (Impostazioni › Generale) | pulsante grigio, non si accende | prova pura e `test_nbm_wait_pounce` | OK |
| Fox | non si accende | prova pura | OK |
| Modi | c'è in FT8, FT4, FST4, Q65, MSK144 (e MS di MSHV), JT65, JT9; non in WSPR, FST4W, Echo, JT4 | prova pura | OK |
| Halt TX con W&P acceso | W&P spento | così | OK |
| Modo SWL (solo ascolto) | W&P resta dormiente: non blocca Best S+P | `test_wsjtx_best_sp` («leaving SWL view reactivates dormant Pounce»); la prima versione della correzione delle viste lo risvegliava, corretto | OK |
| Secondo clic | W&P spento | così | OK |
| Fumetto di Abilita TX | dice come accendere/spegnere W&P | **diceva ancora «Right-click…»**, ora «W&P button…» | OK dopo la correzione |
| Caccia W&P+ accesa | non tocca W&P (sono due cose diverse) | così | OK |

## Auto Seq: ripetizioni senza risposta e «poi CQ» (Impostazioni › Generale)

| Impostazione | Atteso | Visto (prova pura) | Esito |
|---|---|---|---|
| 4 ripetizioni (di serie), «poi CQ» spento | la 5ª TX parte, poi TX ferma (come il watchdog) | così | OK |
| «poi CQ» acceso | dopo la 5ª torna al CQ | così | OK |
| 0 | mai | così | OK |
| Pausa fra due TX (più di 2,5 periodi) o messaggio diverso | si riparte da 1 | così | OK |
| Abilita TX spento, Auto Seq spento, Accorda, Multi Answer, attività speciali, Q65, Tx4/Tx5/Tx6, messaggi «CQ …» | la regola non vale | così (11 casi) | OK |
| FT4 e FT2 | vale come in FT8 | così | OK |

## Caccia W&P+ (opzioni ⚙, prova pura di `huntScore`)

| Impostazione | Atteso | Visto | Esito |
|---|---|---|---|
| Coda di priorità | prima di tutto; mai un doppio sulla banda | così | OK |
| SNR minimo, solo LoTW, continenti scelti, «fuori dal mio continente» | scartati | così | OK |
| Ordine | chi mi chiama > DXCC nuovo > locatore nuovo > nominativo nuovo | così | OK |
| «Rispondi a chi mi chiama» spento | chi mi chiama scartato | così | OK |
| PSK Reporter prima | chi mi ha sentito passa avanti | così | OK |
| Il più lontano | il più lontano vince, motivo con i km | così | OK |

## Non verificato
- Nessuna trasmissione vera (regola fissa): Abilita TX acceso e messaggio pronto sono visti, PTT e audio no.
- Le decodifiche dell'aggancio sono finte (date direttamente all'aggancio, nel punto in cui readFromStdout le passa prima dei
  filtri); W&P invece è provato con un WAV vero.
- Viste MSHV e JTDX a «1366x768»: la finestra resta alta 907 px e in JTDX Tx1-Tx6 sono schiacciati (voci 98/104, non di questa voce).
