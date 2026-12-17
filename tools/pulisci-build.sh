#!/bin/bash
# pulisci-build.sh [--si] [--proteggi nome1,nome2,...]
# IC8TEM-Claude (17/12, voce 472, IC8TEM: «procedi» sulla proposta 6 di docs/CRITICITA-E-LEZIONI.md): elenca le
# cartelle NBMODES-build/wsjtx-build-* con dimensione, data dell'ultima modifica, IN-USO e sorgente, e cancella solo
# quelle libere. Nato dal 17/12: alle 06:27 una pulizia a mano ha svuotato wsjtx-build-v406 mentre la 452 ci
# compilava, perche' dal nome sembrava della 406, gia' chiusa.
#
# Una cartella NON si cancella mai se:
#  - contiene un file IN-USO* (turno-build.sh scrive IN-USO.<sessione>.<PID> mentre il comando gira), anche se il PID
#    non c'e' piu': allora la si segnala e il file va tolto a mano da chi sa che e' vecchio;
#  - e' nominata in sessioni-aperte.txt (accanto a questo script, lo aggiorna la sessione generale) o in --proteggi.
#    Ogni riga del file (o voce di --proteggi) e' il nome della cartella, la sua parte dopo «wsjtx-build-», o un nome
#    di sessione che comincia cosi' (v407-fumetti-menu protegge wsjtx-build-v407); cio' che segue # e' un commento.
#    Con --si ogni voce deve trovare la sua cartella, se no non si cancella niente (una voce scritta male lascerebbe
#    scoperta la cartella vera);
#  - il suo sorgente (CMAKE_HOME_DIRECTORY) esiste ancora: un worktree di sessione (.claude/worktrees/...) o una
#    cartella NBMODES-build/src-*. Prima si toglie il sorgente, poi la build. (Prima prova del 17/12: wsjtx-build-v42,
#    con il sorgente src-v42 e compilata alle 09:24, risultava «libera»);
#  - qualcosa al suo interno (fino a due livelli) e' stato modificato nelle ultime NBM_PULISCI_ORE ore (di serie 6);
#  - e' wsjtx-build-1100 (la build della versione, della sessione generale).
# Senza --si elenca soltanto. Con --si serve anche sessioni-aperte.txt o --proteggi: chi lancia deve aver detto quali
# sessioni sono aperte. Una cartella si cancella rinominandola prima (se un file dentro e' aperto il nome non cambia
# e la cartella si salta). Copia nel repository: tools/pulisci-build.sh; si usa quella in NBMODES-build.
B="${NBM_TURNO_DIR:-/c/Users/IC8TEM/Documents/NBMODES-build}"
ORE="${NBM_PULISCI_ORE:-6}"
case "$ORE" in ''|*[!0-9]*) ORE=6 ;; esac
SI=""; PROT=""
while [ $# -gt 0 ]; do
  case "$1" in
    --si) SI=1 ;;
    --proteggi)
      shift
      case "${1:-}" in ""|--*) echo "pulisci-build: --proteggi vuole un elenco (a,b,...)" >&2; exit 2 ;; esac
      PROT="$1" ;;
    *) echo "argomento sconosciuto: $1 (uso: pulisci-build.sh [--si] [--proteggi a,b])" >&2; exit 2 ;;
  esac
  shift
done
APERTE="$B/sessioni-aperte.txt"
if [ -n "$SI" ] && [ ! -f "$APERTE" ] && [ -z "$PROT" ]; then
  echo "pulisci-build: con --si serve $APERTE o --proteggi (quali sessioni sono aperte?). Niente cancellato." >&2
  exit 2
fi
# revisione del 17/12: un file scritto da Windows PowerShell 5 con «>» e' UTF-16 (byte NUL) e non proteggerebbe
# niente; un BOM UTF-8 renderebbe illeggibile la prima voce (si toglie)
if [ -f "$APERTE" ] && [ "$(tr -d '\000' < "$APERTE" | wc -c)" != "$(wc -c < "$APERTE")" ]; then
  echo "pulisci-build: $APERTE non e' testo semplice (UTF-16?): va riscritto in UTF-8." >&2
  [ -n "$SI" ] && { echo "Niente cancellato." >&2; exit 2; }
fi
lista=$( { [ -f "$APERTE" ] && sed -e '1s/^\xEF\xBB\xBF//' -e 's/#.*//' "$APERTE"; printf '%s\n' "$PROT" | tr ',' '\n'; } \
         | tr -s ' \t\r' '\n' | grep -v '^$' )
# $1 = voce dell'elenco, $2 = nome della cartella
voce_per () { [ "$1" = "$2" ] || [ "wsjtx-build-$1" = "$2" ] || [ "wsjtx-build-${1%%-*}" = "$2" ]; }

protetta () {   # $1 = nome della cartella; stampa il motivo e riesce se e' protetta
  local n="$1" d="$B/$1" w
  [ "$n" = wsjtx-build-1100 ] && { echo "build della versione"; return 0; }
  for w in "$d"/IN-USO*; do
    [ -f "$w" ] && { echo "$(basename "$w"): $(head -n 1 "$w")"; return 0; }
  done
  while IFS= read -r w; do
    [ -n "$w" ] && voce_per "$w" "$n" && { echo "sessione aperta ($w)"; return 0; }
  done <<< "$lista"
  if [ -f "$d/CMakeCache.txt" ]; then
    w=$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' "$d/CMakeCache.txt" | tr -d '\r')
    if [ -n "$w" ] && [ -d "$w" ]; then
      case "$w" in
        */.claude/worktrees/*) echo "worktree ancora presente: ${w##*/}" ;;
        *) echo "sorgente ancora presente: ${w##*/}" ;;
      esac
      return 0
    fi
  fi
  if [ -n "$(find "$d" -maxdepth 2 -mmin -"$((ORE * 60))" -print -quit 2>/dev/null)" ]; then
    echo "modificata nelle ultime $ORE ore"; return 0
  fi
  return 1
}

if [ -n "$SI" ]; then
  orfane=""
  while IFS= read -r w; do
    [ -n "$w" ] || continue
    ok=""
    for d in "$B"/wsjtx-build-*/; do
      [ -d "$d" ] && voce_per "$w" "$(basename "$d")" && { ok=1; break; }
    done
    [ -n "$ok" ] || orfane="$orfane $w"
  done <<< "$lista"
  if [ -n "$orfane" ]; then
    echo "pulisci-build: queste voci non corrispondono a nessuna cartella wsjtx-build-*:$orfane." >&2
    echo "  Correggerle o toglierle da $APERTE (o da --proteggi). Niente cancellato." >&2
    exit 2
  fi
fi

free=$(df -BG --output=avail "$B" | tail -n 1 | tr -dc '0-9')
echo "Spazio libero: ${free} GB. Cartelle di build in $B:"
printf '%-30s %8s  %-16s  %s\n' CARTELLA DIMENS. MODIFICATA STATO
tot=0; canc=()
for d in "$B"/wsjtx-build-*/; do
  [ -d "$d" ] || continue
  n=$(basename "$d")
  mb=$(du -sm "$d" 2>/dev/null | cut -f1)
  data=$(date -r "$d" '+%d/%m/%Y %H:%M' 2>/dev/null)
  [ -f "$d/CMakeCache.txt" ] && data=$(date -r "$d/CMakeCache.txt" '+%d/%m/%Y %H:%M')
  if motivo=$(protetta "$n"); then stato="TENUTA: $motivo"
  else stato="libera"; canc+=("$n"); tot=$((tot + ${mb:-0})); fi
  printf '%-30s %6s MB  %-16s  %s\n' "$n" "${mb:-?}" "$data" "$stato"
done
echo "Libere: ${#canc[@]} cartelle, circa $((tot / 1024)) GB."
[ -n "$SI" ] || { echo "Solo elenco: per cancellare le libere rilanciare con --si."; exit 0; }
for n in "${canc[@]}"; do
  # ricontrollo subito prima: nel frattempo una build puo' essere partita
  if motivo=$(protetta "$n"); then echo "salto $n: $motivo"; continue; fi
  # prima si rinomina (atomico; su Windows fallisce se un file dentro e' aperto, per esempio nbmodes.exe avviato da
  # avvia-prova.sh): un turno che parte adesso crea una cartella nuova invece di scrivere in una che si svuota
  t="${B:?}/.cancella-$n-$$"
  if ! mv "${B:?}/$n" "$t" 2>/dev/null; then echo "salto $n: non si puo' rinominare (file aperti?)"; continue; fi
  echo "cancello $n"
  rm -rf "$t" || echo "  $t non cancellata del tutto: toglierla a mano"
done
echo "Spazio libero ora: $(df -BG --output=avail "$B" | tail -n 1 | tr -dc '0-9') GB."
