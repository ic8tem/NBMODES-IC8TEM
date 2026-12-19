#!/bin/sh
# IC8TEM-Claude (16/12, IC8TEM: «fai la versione HTML e PDF come il manuale»): dal sorgente
# docs/DECODIFICA-MODI.md crea, con lo stesso stile di stampa del manuale (manual/print.css):
#   docs/DECODIFICA-MODI.html -> pagina unica con lo stile dentro, da aprire nel browser
#   docs/DECODIFICA-MODI.pdf  -> A4, stampato da Chrome senza finestra
# Serve: pandoc e un Chrome/Chromium. Uso: sh docs/build-decodifica.sh
# Il titolo «#» del sorgente diventa il titolo del documento; i capitoli «##» hanno gia' il loro numero.
set -e
cd "$(dirname "$0")"
CHROME=${CHROME:-$(command -v google-chrome || command -v chromium || command -v chromium-browser || true)}
[ -z "$CHROME" ] && [ -x "/c/Program Files/Google/Chrome/Application/chrome.exe" ] \
  && CHROME="/c/Program Files/Google/Chrome/Application/chrome.exe"
pandoc DECODIFICA-MODI.md -f markdown+ascii_identifiers -t html5 -s --toc --toc-depth=2 \
  --shift-heading-level-by=-1 -M lang=it -M subtitle="NBMODES-IC8TEM 1.10.0 — documento tecnico" \
  --css=../manual/print.css --css=decodifica-print.css --embed-resources --standalone \
  -o DECODIFICA-MODI.html
if [ -n "$CHROME" ]; then
  # Chrome vuole percorsi assoluti (su Windows con la lettera del disco) sia per l'HTML sia per il PDF
  D="$(pwd -W 2>/dev/null || pwd)"
  "$CHROME" --headless --disable-gpu --no-sandbox --no-pdf-header-footer \
    --print-to-pdf="$D/DECODIFICA-MODI.pdf" "file:///$D/DECODIFICA-MODI.html" 2>/dev/null
else
  echo "Chrome non trovato: PDF non creato" >&2
fi
