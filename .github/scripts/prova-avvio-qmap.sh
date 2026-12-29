#!/usr/bin/env bash
# IC8TEM-Claude (22/12, voce 706, seguito della 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): il QMAP
# del pacchetto parte davvero? Su Linux, sul Mac e su Windows a 32 bit non l'aveva mai aperto nessuno. Qui si apre come fa
# NBMODES dalla finestra «MAP65 / QMAP dall'SDR» (--nbmodes-iq=PORTA): deve restare vivo e mettersi in ascolto sulla sua porta
# UDP, altrimenti NBMODES non gli manda niente. Sempre --test-mode (impostazioni e dati di prova); QMAP non usa la radio.
#
# Uso: prova-avvio-qmap.sh <programma...>     per esempio  .../bin/qmap   oppure   wine .../bin/qmap.exe
# Esce con 1 se qualcosa non va. Bash 3.2 (quella di macOS).
set -uo pipefail

PORTA=50004      # quella con cui NBMODES apre QMAP (widgets/NbmMap65Window.cpp, NBM/Sdr/IqOutPort)
LIMITE=90        # secondi per mettersi in ascolto (con Wine il primo avvio e' lento)

[ $# -gt 0 ] || { echo "uso: prova-avvio-qmap.sh <programma...>" >&2; exit 2; }

in_ascolto () {
  if [ -r /proc/net/udp ]; then
    grep -qi ":$(printf '%04x' "$PORTA") " /proc/net/udp
  else
    lsof -nP -iUDP:"$PORTA" >/dev/null 2>&1
  fi
}
vivo () { kill -0 "$1" 2>/dev/null; }

if in_ascolto; then echo "::error::la porta UDP $PORTA e' gia' occupata: la prova non direbbe niente"; exit 1; fi

registro=$(mktemp)
echo "apro: $* --test-mode --no-popup --nbmodes-iq=$PORTA"
"$@" --test-mode --no-popup --nbmodes-iq="$PORTA" > "$registro" 2>&1 &
pid=$!
guaio="dopo $LIMITE secondi non ascolta ancora sulla porta UDP $PORTA"
i=0
while [ "$i" -lt "$LIMITE" ]; do
  sleep 1
  i=$((i + 1))
  if ! vivo "$pid"; then guaio="si e' chiuso da solo dopo $i secondi"; break; fi
  if in_ascolto; then
    sleep 5                        # in ascolto, ma deve anche restare aperto
    if vivo "$pid"; then guaio=""; else guaio="si e' chiuso da solo appena in ascolto"; fi
    break
  fi
done

kill "$pid" 2>/dev/null
for _ in 1 2 3 4 5 6 7 8 9 10; do vivo "$pid" || break; sleep 1; done
kill -9 "$pid" 2>/dev/null
wait "$pid" 2>/dev/null
uscita=$?

if [ -n "$guaio" ]; then
  echo "::error::QMAP: $guaio (uscita $uscita)"
  tail -n 40 "$registro"
  rm -f "$registro"
  exit 1
fi
rm -f "$registro"
echo "QMAP parte e ascolta sulla porta UDP $PORTA (dopo $i secondi)"
