#!/bin/bash
# turno-build.sh <nome-sessione> <comando...>
# Compilazioni a turno fra tutte le sessioni. IC8TEM 16/12 notte: «una build alla volta»; 16/12 mattina: «Sì, due insieme».
# IC8TEM 17/12 23:10: «Sì, aggiungilo» (terzo posto, turno-build.lock3: 3 x 3 = 9 thread su 8, la coda parte prima).
# Due posti (cartelle-lucchetto atomiche): turno-build.lock e turno-build.lock2. Esegue il comando e libera il suo posto
# anche se il comando fallisce. Ogni build resta a -j 3 (2 x 3 = 6 thread su 8).
#
# Copia nel repository: tools/turno-build.sh (voce 472). Quello che gira e' NBMODES-build/turno-build.sh: si cambia
# SOLO scrivendo un file nuovo nella stessa cartella e sostituendolo con «mv -f» (bash legge lo script mentre gira:
# modificarlo sul posto rompe le sessioni in coda).
#
# IC8TEM-Claude (17/12, voce 472, IC8TEM: «procedi» sulla proposta 6 di docs/CRITICITA-E-LEZIONI.md):
#  - spazio: alle 06:10 del 17/12 il disco era al 99 % e la 461 non partiva. Prima di prendere un posto si guarda lo
#    spazio libero del disco: sotto NBM_MIN_FREE_GB (di serie 8 GB) non si parte, si avvisa e si riprova ogni 60 s;
#  - cartella in uso: alle 06:27 del 17/12 una pulizia ha svuotato wsjtx-build-v406 mentre la 452 ci compilava (dal
#    nome sembrava della 406). Mentre il comando gira, nella cartella di build c'e' il file IN-USO (sessione, ora,
#    PID, comando); si toglie alla fine. La cartella si prende da NBM_BUILD_DIR, poi da NBM_BUILD, poi dagli argomenti
#    (una cartella wsjtx-* oppure uno script .sh che ne nomina una). pulisci-build.sh non cancella mai una cartella
#    con IN-USO.
#  - revisione del 17/12: la cartella deve essere una cartella di primo livello NBMODES-build/wsjtx-(build|tests|prova)-*
#    con un nome pulito (niente punto finale, niente $, niente nome a meta'): se no niente IN-USO e niente mkdir. Ogni
#    turno ha il suo file IN-USO.<sessione>.<PID>, cosi' due turni sulla stessa cartella non si cancellano a vicenda;
#    il posto si libera solo se e' ancora nostro (PID in «chi»).
B="${NBM_TURNO_DIR:-/c/Users/IC8TEM/Documents/NBMODES-build}"
MIN_GB="${NBM_MIN_FREE_GB:-8}"
case "$MIN_GB" in ''|*[!0-9]*) MIN_GB=8 ;; esac
who="${1:?nome sessione}"; shift
who="${who//[^A-Za-z0-9_-]/_}"

L=""; U=""; T=""
fine () {
  # il posto si libera solo se e' ancora nostro: dopo 3 ore un'altra sessione puo' averlo preso
  if [ -n "$L" ] && { [ ! -f "$L/chi" ] || grep -q "PID $$\$" "$L/chi" 2>/dev/null; }; then rm -rf "$L"; fi
  [ -n "$U" ] && rm -f "$U"
  [ -n "$T" ] && rm -f "$T"
}
trap fine EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
trap 'exit 129' HUP

# nome di cartella accettato: wsjtx-build-<x>, wsjtx-tests[-<x>], wsjtx-prova[-<x>]
nome_ok () { [[ "$1" =~ ^wsjtx-(build-[A-Za-z0-9_]+|tests(-[A-Za-z0-9_]+)?|prova(-[A-Za-z0-9_]+)?)$ ]]; }
# da un percorso (assoluto, relativo a NBMODES-build, o una sua sottocartella) alla cartella di primo livello
cartella () {
  local p="$1" b
  p="${p%/}"; p="${p%.}"
  case "$p" in *'$'*) return 1 ;; esac
  case "$p" in /*|?:/*|?:\\*) command -v cygpath >/dev/null && p=$(cygpath -u "$p") ;; *) p="$B/$p" ;; esac
  b=$(command -v cygpath >/dev/null && cygpath -u "$B" || echo "$B")
  case "$p" in "$b"/*) ;; *) return 1 ;; esac
  p="${p#"$b"/}"; p="${p%%/*}"
  nome_ok "$p" || return 1
  echo "$b/$p"
}

# cartella di build del comando (vuota se non si riconosce: allora niente IN-USO)
BD=""
for v in "${NBM_BUILD_DIR:-}" "${NBM_BUILD:-}"; do
  [ -n "$v" ] && BD=$(cartella "$v") && break
done
if [ -z "$BD" ]; then   # prima gli argomenti che sono cartelle
  for a in "$@"; do
    case "$a" in */wsjtx-*|wsjtx-*) { [ -d "$a" ] || [ -d "$B/$a" ]; } && BD=$(cartella "$a") && break ;; esac
  done
fi
if [ -z "$BD" ]; then   # poi gli script: prima la riga NBM_BUILD=..., poi il primo nome wsjtx-* fuori dai commenti
  for a in "$@"; do
    [ -f "$a" ] && [ "${a%.sh}" != "$a" ] || continue
    for n in $(grep -oE 'NBM_BUILD(_DIR)?=[^ ;"'"'"']*wsjtx-[A-Za-z0-9_.${}-]*' "$a" 2>/dev/null | sed 's/.*\(wsjtx-\)/\1/' | head -n 1) \
             $(sed -e 's/^[[:space:]]*#.*//' "$a" 2>/dev/null | grep -oE 'wsjtx-(build|tests|prova)[A-Za-z0-9_.${}-]*' | head -n 1); do
      BD=$(cartella "$n") && break 2
      BD=""
    done
  done
fi

# IC8TEM-Claude (29/12): la 815 ha aspettato quasi tre ore perche' passava chi guardava per caso al momento giusto, e la 821
# teneva due posti. Ora in ordine di arrivo: ogni attesa ha un biglietto in coda-build/ (ora d'arrivo, sessione), rinnovato
# a ogni giro; dopo 5 minuti senza rinnovo non conta piu'. Chi ha gia' un posto lascia passare le altre sessioni.
Q="$B/coda-build"; mkdir -p "$Q"; T="$Q/$(date +%s%N).$who.$$"; : > "$T"
tocca_a_me () {
  local now t n w m primo="" primo_libero="" occ=" "
  now=$(date +%s)
  for t in "$B"/turno-build.lock*/chi; do read -r w _ < "$t" 2>/dev/null && occ="$occ$w "; done
  for t in "$Q"/*; do
    [ -f "$t" ] || continue
    m=$(stat -c %Y "$t" 2>/dev/null); [ -n "$m" ] || continue
    if [ $(( now - m )) -gt 300 ]; then [ $(( now - m )) -gt 3600 ] && rm -f "$t"; continue; fi
    [ -n "$primo" ] || primo="$t"
    n="${t##*/}"; w="${n#*.}"; w="${w%.*}"
    case "$occ" in *" $w "*) ;; *) [ -n "$primo_libero" ] || primo_libero="$t" ;; esac
  done
  [ "${primo_libero:-$primo}" = "$T" ]
}
avvisato=""
while :; do
  : > "$T"
  # IC8TEM-Claude (29/12): PAUSA-BUILD ferma le partenze nuove mentre di notte si misura (voce 795); oltre 9 ore non conta piu'
  M=$(stat -c %Y "$B/PAUSA-BUILD" 2>/dev/null)
  if [ -n "$M" ] && [ $(( $(date +%s) - M )) -lt 32400 ]; then sleep 60; continue; fi
  # spazio libero sul disco della cartella comune, in MB (df -BG arrotonda per eccesso: 7,1 GB diventano 8)
  free=$(df -BM --output=avail "$B" 2>/dev/null | tail -n 1 | tr -dc '0-9')
  if [ -n "$free" ] && [ "$free" -lt $(( MIN_GB * 1024 )) ]; then
    if [ "$avvisato" != "$(( free / 1024 ))" ]; then
      echo "turno ($who): SPAZIO SU DISCO INSUFFICIENTE, $(( free / 1024 )) GB liberi (servono almeno ${MIN_GB} GB). Non parto:" \
           "liberare spazio (bash $B/pulisci-build.sh) e la build partira' da sola. Ricontrollo ogni 60 s." >&2
      avvisato="$(( free / 1024 ))"
    fi
    sleep 60; continue
  fi
  if tocca_a_me; then
  for P in "$B/turno-build.lock" "$B/turno-build.lock2" "$B/turno-build.lock3"; do
    # posto lasciato da una sessione morta da piu' di 3 ore: lo libero
    # 17/12 (segnalato dalla 407): il file "chi" puo' sparire fra il controllo e stat (posto appena liberato o non
    # ancora scritto); senza data valida non si fa il conto, cosi' niente «arithmetic syntax error».
    M=$(stat -c %Y "$P/chi" 2>/dev/null)
    if [ -n "$M" ] && [ $(( $(date +%s) - M )) -gt 10800 ]; then
      echo "turno: posto vecchio di $(cat "$P/chi" 2>/dev/null), lo libero"; rm -rf "$P"; fi
    if mkdir "$P" 2>/dev/null; then L="$P"; break 2; fi
  done
  fi
  sleep "${NBM_TURNO_ATTESA:-30}"
done
echo "$who $(date '+%d/%m %H:%M') PID $$" > "$L/chi"
rm -f "$T"; T=""

if [ -n "$BD" ]; then
  mkdir -p "$BD" 2>/dev/null
  for o in "$BD"/IN-USO*; do
    [ -f "$o" ] && echo "turno ($who): ATTENZIONE, $(basename "$BD") e' gia' in uso: $(head -n 1 "$o")" >&2
  done
  U="$BD/IN-USO.$who.$$"
  printf '%s %s PID %s\n%s\n' "$who" "$(date '+%d/%m/%Y %H:%M')" "$$" "$*" > "$U" || U=""
fi
echo "turno a $who ($(basename "$L")): $(date '+%H:%M')${BD:+, cartella $(basename "$BD")}, $(( ${free:-0} / 1024 )) GB liberi"
"$@"
