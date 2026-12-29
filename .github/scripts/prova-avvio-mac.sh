#!/usr/bin/env bash
# IC8TEM-Claude (22/12, voce 604, IC8TEM: «i riscontri avuti da ik0lyl sono preoccupanti perché nbmodes non parte: ...
# non lo uso il mac quindi non posso capire bene»): prova di avvio vera di NBMODES su un Mac di GitHub.
#
# Prima nessun passo del workflow avviava il programma: il blocco con un registro verboso enorme (1.11.0, finestra mai
# comparsa) si e' visto solo sul Mac di IK0LYL. Qui l'app si copia dal .dmg in Applicazioni, come fa chi la installa, e
# parte tre volte:
#   1. primo avvio: nessuna impostazione e nessun registro, aperta come dal Finder (comando open); poi chiusa di colpo;
#   2. senza registro: con nominativo e locatore, aperta come dal Finder, dopo altre due chiusure di colpo a meta' avvio;
#   3. registro da 300 MB: come la 2, con un registro verboso di tre giorni vecchi. La 1.11.0 qui restava senza finestra.
# Ogni volta: finestra principale disegnata entro il limite, decoder pronto, finestra che risponde fino alla fine (vedi
# «battiti»), nessun jt9 rimasto e nessun rapporto di crash; nella 2 e nella 3 l'uscita chiesta come con Cmd+Q. In fondo la
# foto del messaggio con cui macOS ferma un'app scaricata e la prova del comando scritto nel LEGGIMI del .dmg.
#
# Sempre --test-mode: impostazioni e dati in ~/.qttest, niente radio (CAT «None»), niente TX, niente invii in rete.
# NBM_TEST_GUI=1 perche' senza, in --test-mode, la finestra e' quella ridotta delle prove e non quella degli operatori.
#
# Uso: prova-avvio-mac.sh <file .dmg> <cartella dei risultati>
# Esce con 1 se una prova e' andata male; nei risultati: riepilogo, foto, fine del registro, pile dei thread, crash.
# Bash 3.2 (quella di macOS): niente array associativi e simili.
set -uo pipefail

# sostituisce l'app installata e cancella ~/.qttest: solo sulle macchine usa e getta di GitHub
[ "${GITHUB_ACTIONS:-}" = true ] || { echo "prova-avvio-mac.sh: solo su GitHub Actions" >&2; exit 2; }

DMG="${1:?uso: prova-avvio-mac.sh <file .dmg> <cartella dei risultati>}"
RISULTATI="${2:?uso: prova-avvio-mac.sh <file .dmg> <cartella dei risultati>}"
QUI="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NOME="NBMODES-IC8TEM"
APPLICAZIONI="${NBM_PROVA_APPLICAZIONI:-/Applications}"
APP="$APPLICAZIONI/$NOME.app"
EXE="$APP/Contents/MacOS/wsjtx"
JT9="$APP/Contents/MacOS/jt9"
ISTANZA="avvio"
# QStandardPaths in modo prova: la cartella di casa diventa ~/.qttest (qstandardpaths_mac.mm di Qt 5.15)
PROVA="$HOME/.qttest"
INI="$PROVA/Library/Preferences/$NOME - $ISTANZA - test.ini"
DATI="$PROVA/Library/Application Support/$NOME - $ISTANZA - test"
REGISTRO="$DATI/NBMODES-verbose.log"
CRASH="$HOME/Library/Logs/DiagnosticReports"
MB_REGISTRO="${NBM_PROVA_MB:-300}"
# secondi: per la finestra (il triplo al primo avvio in assoluto), da viva, per chiudersi, senza battiti
LIMITE="${NBM_PROVA_LIMITE:-30}"
ATTESA_VIVA="${NBM_PROVA_VIVA:-60}"
ATTESA_CHIUSURA="${NBM_PROVA_CHIUSURA:-60}"
SILENZIO="${NBM_PROVA_SILENZIO:-25}"
PORTA="${NBM_PROVA_PORTA:-2237}"

mkdir -p "$RISULTATI" "$CRASH"
RISULTATI="$(cd "$RISULTATI" && pwd)"
LAVORO="$(mktemp -d "${TMPDIR:-/tmp}/prova-avvio.XXXXXX")"
AIUTO="$LAVORO/aiuto"
RIEPILOGO="$RISULTATI/riepilogo.md"
SEGNO="$LAVORO/inizio"
: > "$SEGNO"
: > "$RIEPILOGO"
guai=0

errore () { echo "::error::avvio sul Mac: $*"; echo "- **ERRORE** $*" >> "$RIEPILOGO"; guai=$((guai + 1)); }
avviso () { echo "::warning::avvio sul Mac: $*"; echo "- Avviso: $*" >> "$RIEPILOGO"; }
nota () { echo "$*"; echo "- $*" >> "$RIEPILOGO"; }

fine () {
  if [ -n "${GITHUB_STEP_SUMMARY:-}" ]; then
    { echo "### Prova di avvio di $NOME ($(uname -m), macOS $(sw_vers -productVersion 2>/dev/null))"; echo; cat "$RIEPILOGO"; } >> "$GITHUB_STEP_SUMMARY"
  fi
  if [ "$guai" -gt 0 ]; then echo "Prova di avvio: $guai errori"; exit 1; fi
  echo "Prova di avvio: tutto a posto"
  exit 0
}

vivo () { kill -0 "$1" 2>/dev/null; }

# al massimo 10 s: da macOS 15 la foto dello schermo puo' fermarsi ad aspettare un permesso, e qui non risponde nessuno
foto () {
  local f i=0
  screencapture -x "$RISULTATI/$1.png" >/dev/null 2>&1 &
  f=$!
  while vivo "$f" && [ "$i" -lt 20 ]; do sleep 0.5; i=$((i + 1)); done
  kill "$f" 2>/dev/null
  wait "$f" 2>/dev/null
  return 0
}

# pile di tutti i thread: se la finestra non arriva dicono dove si e' fermato, come il rapporto «hang» di macOS. Prima con
# sudo: un'app firmata con «hardened runtime» puo' non lasciarsi guardare dall'utente
pile () {
  sudo -n /usr/bin/sample "$1" 3 10 -mayDie -file "$RISULTATI/$2" >/dev/null 2>&1 \
    || /usr/bin/sample "$1" 3 10 -mayDie -file "$RISULTATI/$2" >/dev/null 2>&1
  [ -s "$RISULTATI/$2" ] || avviso "$2: macOS non ha dato le pile dei thread"
}

# una finestra normale (livello 0) abbastanza grande: la schermata iniziale e i messaggi stanno a livelli piu' alti
finestra_aperta () { "$AIUTO" finestre "$1" 2>/dev/null | awk '$1 == 0 && $2 >= 400 && $3 >= 300 {n = 1} END {exit !n}'; }

# e quella principale si e' disegnata: lo Spettro e' una finestra a parte che compare prima
disegnata () { grep -q "event=run_end phase=ui.first_paint" "$REGISTRO" 2>/dev/null; }

# diagnosi (23/12): le stesse cose nelle note pubbliche della run, che si leggono senza accesso a GitHub
in_nota () { awk '{gsub (/%/, "%25"); printf "%s%%0A", substr ($0, 1, 150)}' | cut -c1-3900 | sed "s/^/::error title=$1::/"; echo; }
diagnosi () {
  awk '/^ +[0-9]+ Thread_/ {m = ($0 ~ /main-thread|DispatchQueue_1:/)} m' "$RISULTATI/$2" | sed -E 's/^[ +!:|]*//; s/ \(in ([^)]*)\).*/ [\1]/' | head -n 90 | tail -n 60 | in_nota "$1 thread principale"
  grep -E '^ +[0-9]+ Thread_' "$RISULTATI/$2" | head -n 40 | in_nota "$1 elenco dei thread"
  "$AIUTO" finestre "$3" 2>&1 | in_nota "$1 finestre"
  tail -n 30 "$REGISTRO" | in_nota "$1 fine del registro"
}

uccidi () { kill -KILL "$1" 2>/dev/null; pkill -KILL -f "^$JT9" 2>/dev/null; sleep 1; }

# aperta come dal Finder e chiusa di colpo dopo $1 secondi, prima della finestra: come chi la vede ferma e usa «Uscita
# forzata». Alla riapertura macOS puo' chiedere se riaprire le finestre e il programma aspetta la risposta: NBMODES quella
# domanda la toglie (nbm::noReopenQuestion). Se torna, nella prova dopo la finestra non arriva e la domanda e' nella foto
interrompi () {
  local pid="" i=0
  open -n --env NBM_TEST_GUI=1 "$APP" --args --test-mode "--rig-name=$ISTANZA" \
    || { avviso "avvio da interrompere: macOS non apre l'applicazione"; return; }
  while [ -z "$pid" ] && [ "$i" -lt 120 ]; do
    pid="$(pgrep -f "^$EXE" | head -n 1)"
    [ -n "$pid" ] || sleep 0.25
    i=$((i + 1))
  done
  [ -n "$pid" ] || { avviso "avvio da interrompere: il programma non e' partito"; return; }
  sleep "$1"
  if disegnata; then avviso "avvio da interrompere: la finestra c'era gia' dopo $1 s"; fi
  uccidi "$pid"
}

# millisecondi dall'inizio del programma scritti nel registro per una fase, l'ultima volta
fase () { grep "phase=$1 " "$REGISTRO" 2>/dev/null | tail -n 1 | sed -n 's/.*elapsed_ms=\([0-9]*\).*/\1/p'; }

# Battiti: NBMODES manda un messaggio UDP (Heartbeat, Network/NetworkMessage.hpp) a 127.0.0.1:2237 all'avvio e poi ogni
# 15 s, da un timer del thread della finestra, anche con un messaggio aperto. Se la finestra si ferma i battiti mancano: che
# il processo sia vivo non basta a dirlo
cat > "$LAVORO/battiti.py" <<'EOF'
import socket, struct, sys, time
s = socket.socket (socket.AF_INET, socket.SOCK_DGRAM)
s.bind (("127.0.0.1", int (sys.argv[1])))
while True:
    d = s.recv (65535)
    if len (d) >= 12 and struct.unpack (">III", d[:12])[::2] == (0xadbccbda, 0):
        print (int (time.time ()), flush=True)
EOF

# il tempo piu' lungo senza battiti, in secondi, dall'ora $1 (finestra a video) a adesso
silenzio () {
  awk -v u="$1" -v a="$(date +%s)" '$1 >= u {if ($1 - u > m) m = $1 - u; u = $1} END {if (a - u > m) m = a - u; printf "%d", m}' "$LAVORO/battiti"
}

# prova <numero> <titolo> <secondi per la finestra> <secondi da viva> <finder|diretto> <uscita|colpo> [foto fatta da NBMODES]
prova () {
  local ascolto
  echo
  echo "== Prova $1: $2"
  echo >> "$RIEPILOGO"
  echo "**$1. $2**" >> "$RIEPILOGO"
  : > "$RISULTATI/$1-uscita.txt"
  : > "$RISULTATI/$1-errori.txt"
  pkill -KILL -f "^$EXE" 2>/dev/null   # niente NBMODES rimasti da prima: terrebbero il lucchetto dell'istanza
  python3 "$LAVORO/battiti.py" "$PORTA" > "$LAVORO/battiti" 2> "$LAVORO/ascolto.txt" &
  ascolto=$!
  giro "$ascolto" "$@"
  kill "$ascolto" 2>/dev/null
  wait "$ascolto" 2>/dev/null
  esame "$1"
}

giro () {
  local ascolto="$1" n="$2" limite="$4" viva="$5" modo="$6" chiusura="$7" autofoto="${8:-}"
  local pid="" attesa=0 inizio visibile rc parte muta

  inizio=$SECONDS
  if [ "$modo" = finder ]; then
    set -- open -n --env NBM_TEST_GUI=1 --stdout "$RISULTATI/$n-uscita.txt" --stderr "$RISULTATI/$n-errori.txt"
    if [ -n "$autofoto" ]; then set -- "$@" --env "NBM_GRAB=$autofoto" --env NBM_GRAB_SIZE=1366x768; fi
    if ! "$@" "$APP" --args --test-mode "--rig-name=$ISTANZA"; then
      errore "prova $n: macOS non apre l'applicazione (comando open)"
      foto "$n-non-aperta"
      return
    fi
    while [ -z "$pid" ] && [ $((SECONDS - inizio)) -lt "$limite" ]; do
      pid="$(pgrep -f "^$EXE" | head -n 1)"
      [ -n "$pid" ] || sleep 0.5
    done
    if [ -z "$pid" ]; then
      errore "prova $n: il programma non e' partito, o si e' chiuso subito"
      foto "$n-non-partita"
      return
    fi
  else
    ( cd / && export NBM_TEST_GUI=1 && exec "$EXE" --test-mode "--rig-name=$ISTANZA" ) \
      > "$RISULTATI/$n-uscita.txt" 2> "$RISULTATI/$n-errori.txt" &
    pid=$!
  fi

  while ! { finestra_aperta "$pid" && disegnata; }; do
    attesa=$((SECONDS - inizio))
    if ! vivo "$pid"; then
      errore "prova $n: il programma si e' chiuso da solo dopo $attesa s, prima della finestra"
      foto "$n-chiusa"
      return
    fi
    if [ "$attesa" -ge "$limite" ]; then
      errore "prova $n: nessuna finestra dopo $attesa s (pile dei thread in $n-pile.txt)"
      pile "$pid" "$n-pile.txt"
      foto "$n-senza-finestra"
      "$AIUTO" finestre "$pid" > "$RISULTATI/$n-finestre.txt" 2>&1
      uccidi "$pid"
      return
    fi
    sleep 0.5
  done
  visibile="$(date +%s)"
  nota "finestra a video dopo $((SECONDS - inizio)) s (limite $limite)"

  # viva fino in fondo, con la finestra ancora aperta e che risponde. La schermata iniziale si chiude da sola dopo 20 s
  parte=$SECONDS
  while [ $((SECONDS - parte)) -lt "$viva" ]; do
    if ! vivo "$pid"; then
      errore "prova $n: il programma si e' chiuso da solo dopo $((SECONDS - parte)) s"
      return
    fi
    sleep 1
  done
  muta="$(silenzio "$visibile")"
  "$AIUTO" finestre "$pid" > "$RISULTATI/$n-finestre.txt" 2>&1
  foto "$n-finestra"
  if finestra_aperta "$pid"; then
    nota "viva dopo $viva s, memoria $(ps -o rss= -p "$pid" | awk '{printf "%d", $1 / 1024}') MB, finestre: $(awk '{printf "%s%sx%s (livello %s)", sep, $2, $3, $1; sep = ", "}' "$RISULTATI/$n-finestre.txt")"
  else
    errore "prova $n: dopo $viva s la finestra non c'e' piu'"
  fi
  if ! vivo "$ascolto"; then
    avviso "prova $n: battiti non ascoltati ($(tail -n 1 "$LAVORO/ascolto.txt"))"
  elif [ "$muta" -gt "$SILENZIO" ]; then
    errore "prova $n: la finestra e' rimasta ferma, $muta s senza battiti (pile dei thread in $n-pile.txt)"
    pile "$pid" "$n-pile.txt"
  else
    nota "la finestra risponde: $(wc -l < "$LAVORO/battiti" | tr -d ' ') battiti, al massimo $muta s fra l'uno e l'altro"
  fi

  parte=$SECONDS
  if [ "$chiusura" = colpo ]; then
    # come «Uscita forzata» di macOS: il decoder deve finire da solo (voce 549) e la prova dopo ripartire (lucchetto rimasto)
    kill -KILL "$pid"
    nota "chiusa di colpo, come con «Uscita forzata»"
  else
    # uscita come da Cmd+Q: se la finestra fosse ferma la richiesta non avrebbe risposta
    "$AIUTO" chiudi "$pid" || errore "prova $n: richiesta di uscita non consegnata"
    while vivo "$pid" && [ $((SECONDS - parte)) -lt "$ATTESA_CHIUSURA" ]; do sleep 0.5; done
    if vivo "$pid"; then
      errore "prova $n: non si chiude entro $ATTESA_CHIUSURA s (pile dei thread in $n-pile-chiusura.txt)"
      pile "$pid" "$n-pile-chiusura.txt"
      foto "$n-non-si-chiude"
      diagnosi "prova $n" "$n-pile-chiusura.txt" "$pid"
      # che cosa c'e' scritto a video: la finestrella che ferma l'uscita si riconosce dal suo testo
      in_nota "prova $n finestre prima della chiusura" < "$RISULTATI/$n-finestre.txt"
      "$AIUTO" testo "$RISULTATI/$n-finestra.png" 2>&1 | head -n 90 | in_nota "prova $n testo a video prima"
      "$AIUTO" testo "$RISULTATI/$n-non-si-chiude.png" 2>&1 | head -n 90 | in_nota "prova $n testo a video dopo"
      uccidi "$pid"
      return
    fi
    if [ "$modo" = diretto ]; then
      wait "$pid"
      rc=$?
      if [ "$rc" -eq 0 ]; then nota "chiusa in $((SECONDS - parte)) s, codice di uscita 0"
      else errore "prova $n: codice di uscita $rc"; fi
    else
      # aperta con open il codice di uscita non si vede: la fine normale lascia questa riga nel registro
      if grep -q "phase=event_loop.exit" "$REGISTRO" 2>/dev/null; then nota "chiusa in $((SECONDS - parte)) s, fine normale nel registro"
      else errore "prova $n: nel registro manca la fine normale del programma"; fi
    fi
  fi
  attesa=0
  while pgrep -f "^$JT9" >/dev/null && [ "$attesa" -lt 10 ]; do sleep 1; attesa=$((attesa + 1)); done
  if pgrep -f "^$JT9" >/dev/null; then
    errore "prova $n: il decoder jt9 e' rimasto vivo"
    pkill -KILL -f "^$JT9"
  fi
}

# che cosa dice il registro; nei risultati solo l'inizio e la fine: bastano per capire e un registro enorme non ci finisce
esame () {
  [ -f "$REGISTRO" ] || { errore "prova $1: nessun registro in $REGISTRO"; return; }
  { head -n 400 "$REGISTRO"; echo "[...]"; tail -n 1500 "$REGISTRO"; } > "$RISULTATI/$1-registro.txt"
  if disegnata; then nota "dal registro: finestra disegnata $(fase ui.first_paint) ms dopo l'inizio del programma"; fi
  # «decoder.ready»: jt9 ha risposto a NBMODES; «process_started» direbbe solo che il processo e' partito
  grep -E "DECODER:|Decoder startup failed" "$REGISTRO" > "$LAVORO/decoder"
  if ! grep -q "phase=decoder.ready" "$REGISTRO"; then
    errore "prova $1: il decoder jt9 non e' mai stato pronto ($(head -n 1 "$LAVORO/decoder" | cut -c1-200))"
  elif grep -qE "uscito da solo|esce di continuo|non riparte|Decoder startup failed" "$LAVORO/decoder"; then
    errore "prova $1: il decoder jt9 si e' chiuso da solo ($(grep -m 1 -E "uscito da solo|esce di continuo|non riparte|Decoder startup failed" "$LAVORO/decoder" | cut -c1-200))"
  else
    nota "decoder jt9 pronto $(fase decoder.ready) ms dopo l'inizio del programma"
    if [ -s "$LAVORO/decoder" ]; then avviso "prova $1: il decoder ha avuto bisogno di altri tentativi ($(head -n 1 "$LAVORO/decoder" | cut -c1-200))"; fi
  fi
  grep -E "\]\[(error|fatal)\]" "$REGISTRO" > "$LAVORO/gravi"
  if [ -s "$LAVORO/gravi" ]; then avviso "prova $1: $(wc -l < "$LAVORO/gravi" | tr -d ' ') righe di errore nel registro, la prima: $(head -n 1 "$LAVORO/gravi" | cut -c1-200)"; fi
}

# ---- installazione, come chi scarica il .dmg ----
echo "macOS $(sw_vers -productVersion 2>/dev/null) $(uname -m), $DMG"
[ -f "$DMG" ] || { errore "manca il pacchetto $DMG"; fine; }
if ! xcrun swiftc -O -module-name aiuto -o "$AIUTO" "$QUI/prova-avvio-mac.swift"; then
  errore "l'aiuto della prova (prova-avvio-mac.swift) non si compila"
  fine
fi
DISCO="$LAVORO/dmg"
mkdir -p "$DISCO"
montato=""
# hdiutil sui runner a volte risponde «Resource busy»: si riprova, come quando si crea il .dmg
for _ in 1 2 3 4 5; do
  if hdiutil attach -nobrowse -readonly -mountpoint "$DISCO" "$DMG" >/dev/null; then montato=si; break; fi
  sleep 5
done
[ -n "$montato" ] || { errore "il .dmg non si apre"; fine; }
ls -la "$DISCO"
rm -rf "$APP"
ditto "$DISCO/$NOME.app" "$APP" || errore "copia in Applicazioni non riuscita"
hdiutil detach "$DISCO" >/dev/null 2>&1 || hdiutil detach -force "$DISCO" >/dev/null 2>&1 || true
[ -x "$EXE" ] || { errore "nel .dmg manca $NOME.app/Contents/MacOS/wsjtx"; fine; }
# una firma rotta e' quello che fa dire a macOS «e' danneggiato»
if codesign --verify --deep --strict "$APP"; then nota "copiata dal .dmg in Applicazioni, firma intera"
else errore "la firma dell'applicazione copiata dal .dmg non e' valida: macOS direbbe che e' danneggiata"; fi
rm -rf "$PROVA"

# ---- 1. primo avvio: niente impostazioni, niente registro ----
# il primo avvio in assoluto comprende il controllo di macOS sull'app nuova, di durata non nota: limite tre volte piu' largo
# (il tempo del solo programma e' nel riepilogo). Dopo 2,5 s si apre il
# benvenuto, che cerca WSJT-X, JTDX e MSHV: se quella ricerca leggesse Scrivania o Download la finestra resterebbe ferma
# sulla domanda di macOS e i battiti si fermerebbero. Qui «colpo»; l'uscita col benvenuto aperto e' la prova 1b
prova 1 "primo avvio, senza impostazioni e senza registro, come dal Finder" $((LIMITE * 3)) $((ATTESA_VIVA * 2 / 3)) finder colpo

# ---- 1b. uscita col benvenuto aperto (IC8TEM, 25/12: «Cmd+Q chiude tutto») ----
# il benvenuto si apre dopo 2,5 s: Cmd+Q deve chiudere anche lui, e al prossimo avvio deve ricomparire
rm -rf "$PROVA"
prova 1b "primo avvio, uscita con Cmd+Q a benvenuto aperto" "$LIMITE" 15 finder uscita
if ! grep -q "Primo avvio: popup di benvenuto" "$REGISTRO" 2>/dev/null; then avviso "prova 1b: il benvenuto non si e' aperto, la prova non dice niente"; fi
if grep -q "FirstRunDone=true" "$INI" 2>/dev/null; then errore "prova 1b: il benvenuto risulta gia' visto, non ricomparirebbe"; fi

# ---- 2. senza registro ----
rm -rf "$PROVA"
interrompi 1
interrompi 2
ls -la "$HOME/Library/Saved Application State/it.ic8tem.nbmodes.savedState" > "$RISULTATI/2-finestre-salvate-da-macos.txt" 2>&1
rm -rf "$PROVA"
mkdir -p "$(dirname "$INI")" "$DATI"
# voce 733: test di collaudo della versione dati per gia' fatti (avviso in piu' nella finestra). A fermare la chiusura era invece
# l'avviso «Standard settings», modale fino alla 1.13.0 (voce 736): qui resta, cosi' se torna modale la prova 2 lo dice
VERSIONE="$(basename "$DMG" | sed -n 's/.*-\([0-9][0-9.]*\)-macos-.*/\1/p')"
[ -n "$VERSIONE" ] || avviso "versione non trovata nel nome del pacchetto: i test di collaudo partono anche qui"
cat > "$INI" <<EOF
[Configuration]
MyCall=K1ABC
MyGrid=FN42
Rig=None
PSKReporter=false

[NBM]
FirstRunDone=true
SelfTestVersion=$VERSIONE
EOF
prova 2 "senza registro, come dal Finder, dopo due chiusure di colpo a meta' avvio" "$LIMITE" "$ATTESA_VIVA" finder uscita "$RISULTATI/2-foto-di-nbmodes.png"
if [ ! -s "$RISULTATI/2-foto-di-nbmodes.png" ]; then avviso "prova 2: NBMODES non ha salvato la foto della sua finestra"; fi
grep -o "COLLAUDO dispositivi di ingresso.*" "$REGISTRO" 2>/dev/null | head -n 1 > "$LAVORO/audio"
nota "non coperti da questa prova: scheda audio e permesso del microfono ($(cut -c1-90 "$LAVORO/audio")), adattamento al computer, scaricamenti e invii in rete (spenti in --test-mode)"

# ---- 3. registro da 300 MB ----
# righe normali di tre giorni passati (circa 65 byte l'una): di quelle conta il numero, non solo il peso. Fino alla
# 1.12.0 ognuna costava decine di microsecondi prima della finestra
righe=$((MB_REGISTRO * 1048576 / 65 / 3))
: > "$REGISTRO"
for indietro in 4 3 2; do
  giorno="$(date -u -v-${indietro}d +%Y-%m-%d 2>/dev/null || date -u -d "$indietro days ago" +%Y-%m-%d)"
  awk -v g="$giorno" -v n="$righe" 'BEGIN {
    for (i = 0; i < n; ++i) {
      s = int (i * 86400 / n)
      printf "[SYSLOG][%s %02d:%02d:%02d.%06d][info] riga di prova %07d\n", g, s / 3600, (s % 3600) / 60, s % 60, i % 1000000, i
    }
  }' >> "$REGISTRO"
done
prima=$(($(wc -c < "$REGISTRO") / 1048576))
prova 3 "con un registro verboso da $prima MB, tre giorni vecchi" "$LIMITE" "$ATTESA_VIVA" diretto uscita
dopo=$(($(wc -c < "$REGISTRO") / 1048576))
archivio="$(du -sm "$DATI/verbose-archive" 2>/dev/null | awk '{print $1}')"
nota "registro: $prima MB prima, $dopo MB dopo; archivio ${archivio:-0} MB (NBMODES tiene al massimo 200 MB in tutto)"
if [ "$dopo" -ge "$prima" ]; then errore "prova 3: il registro grande non e' stato archiviato"; fi
if [ "${archivio:-0}" -eq 0 ]; then errore "prova 3: archivio vuoto, le righe vecchie sono andate perse"; fi
# il registro grande si mette da parte prima della finestra: il tempo suo, senza i controlli di macOS sull'app nuova
pronto="$(fase logging.ready)"
if [ -z "$pronto" ] || [ "$pronto" -gt 10000 ]; then errore "prova 3: registro grande messo da parte in ${pronto:-?} ms (limite 10000)"
else nota "registro grande messo da parte in $pronto ms, prima della finestra"; fi

# ---- crash ----
sleep 5   # macOS scrive il rapporto qualche secondo dopo
find "$CRASH" -type f -newer "$SEGNO" \( -name 'wsjtx*' -o -name 'jt9*' -o -name 'NBMODES*' \) > "$LAVORO/crash" 2>/dev/null
if [ -s "$LAVORO/crash" ]; then
  echo >> "$RIEPILOGO"
  errore "$(wc -l < "$LAVORO/crash" | tr -d ' ') rapporti di crash di macOS (nei risultati)"
  while IFS= read -r f; do cp "$f" "$RISULTATI/"; done < "$LAVORO/crash"
fi
if [ -d "$DATI/CrashReports" ] && [ -n "$(ls -A "$DATI/CrashReports")" ]; then cp -R "$DATI/CrashReports" "$RISULTATI/"; fi

# ---- il blocco di macOS, da vedere ----
# IC8TEM non ha un Mac: la foto del messaggio che ferma un'app scaricata da Internet, e la prova del comando che il
# LEGGIMI consiglia per «danneggiata». Non decide l'esito: riguarda macOS e le istruzioni, non il programma
echo >> "$RIEPILOGO"
echo "**4. Blocco di macOS**" >> "$RIEPILOGO"
xattr -r -w com.apple.quarantine "0083;$(printf '%x' "$(date +%s)");Safari;" "$APP" 2>/dev/null
if [ -n "$(xattr -p com.apple.quarantine "$APP" 2>/dev/null)" ]; then
  # in sottofondo: open puo' restare in attesa finche' qualcuno non risponde al messaggio di macOS
  open -n "$APP" --args --test-mode "--rig-name=$ISTANZA" >/dev/null 2>&1 &
  apre=$!
  sleep 12
  foto "4-blocco-di-macos"
  # senza «^»: un'app in quarantena puo' partire da una copia in una cartella a caso (App Translocation)
  pid="$(pgrep -f "/$NOME.app/Contents/MacOS/wsjtx" | head -n 1)"
  if [ -n "$pid" ]; then
    nota "scaricata da Internet: il processo c'e' ($(spctl --status 2>&1 | head -n 1)); se macOS la ferma si vede nella foto 4-blocco-di-macos.png"
    uccidi "$pid"
  else
    nota "scaricata da Internet: macOS la ferma, il messaggio e' nella foto 4-blocco-di-macos.png"
  fi
  kill "$apre" 2>/dev/null
  wait "$apre" 2>/dev/null
  xattr -dr com.apple.quarantine "$APP" 2> "$RISULTATI/4-xattr.txt"
  if [ "$(xattr -r -l "$APP" 2>/dev/null | grep -c com.apple.quarantine)" -gt 0 ]; then
    avviso "il comando xattr scritto nel LEGGIMI e nel manuale non toglie il blocco (vedi 4-xattr.txt): da correggere li'"
  else
    nota "il comando xattr scritto nel LEGGIMI toglie il blocco"
  fi
else
  avviso "blocco di macOS non provato: attributo della quarantena non scritto"
fi

fine
