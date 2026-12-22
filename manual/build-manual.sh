#!/bin/sh
# IC8TEM-Claude (6/12, IC8TEM: «il manuale ... lo compili come un file PDF visionabile dentro il
# programma»): dal sorgente manuale-<lingua>.md crea
#   manual_<lingua>.html  -> dentro l'eseguibile (nbm_manual.qrc), mostrato nella finestra Manuale
#   NBMODES-manuale-<lingua>.pdf -> dentro l'eseguibile, aperto col lettore PDF da quella finestra
# Serve: pandoc e un Chrome/Chromium per la stampa in PDF. Uso: sh manual/build-manual.sh [it en ...]
# Manuale dedicato al Wait and Pounce (voce 340): sh manual/build-manual.sh wp-it wp-en
set -e
cd "$(dirname "$0")"
CHROME=${CHROME:-$(command -v google-chrome || command -v chromium || command -v chromium-browser || true)}
# IC8TEM-Claude (19/12, voce 540): su Windows (Git Bash) Chrome e pandoc spesso non sono nel PATH, e Chrome, che e' un
# programma Windows, non capisce i percorsi /tmp/...: i PDF non venivano creati. Si cercano nei posti soliti, si passano
# a Chrome percorsi Windows (cygpath -w) e un profilo a parte (--user-data-dir), altrimenti con un Chrome gia' aperto
# la stampa headless non scrive niente.
for C in "/c/Program Files/Google/Chrome/Application/chrome.exe" "/c/Program Files (x86)/Google/Chrome/Application/chrome.exe"; do
  if [ -z "$CHROME" ] && [ -x "$C" ]; then CHROME=$C; fi
done
if ! command -v pandoc >/dev/null 2>&1; then
  for P in "/c/Users/$USERNAME/AppData/Local/Pandoc" "/c/Program Files/Pandoc"; do
    if [ -x "$P/pandoc.exe" ]; then PATH="$P:$PATH"; break; fi
  done
fi
TMPD=$(mktemp -d 2>/dev/null || echo "${TMPDIR:-/tmp}/nbm_manual_$$")
mkdir -p "$TMPD"
trap 'rm -rf "$TMPD" 2>/dev/null || true' EXIT
winpath() { if command -v cygpath >/dev/null 2>&1; then cygpath -w "$1"; else echo "$1"; fi; }
LANGS=${*:-$(ls manuale-*.md | sed 's/manuale-\(.*\)\.md/\1/')}
for L in $LANGS; do
  SRC=manuale-$L.md
  # HTML semplice per QTextBrowser (sottoinsieme di HTML 4 e CSS che Qt sa mostrare)
  pandoc "$SRC" -f markdown+ascii_identifiers -t html4 -s --toc --toc-depth=2 --number-sections \
    --metadata pagetitle="NBMODES" --template=template-qt.html -o manual_$L.html
  node qt-anchors.js manual_$L.html
  # HTML per la stampa (CSS completo) e PDF A4
  pandoc "$SRC" -f markdown+ascii_identifiers -t html5 -s --toc --toc-depth=2 --number-sections \
    --css=print.css --embed-resources --standalone -o "$TMPD/nbm_manual_print_$L.html"
  # IC8TEM-Claude (22/12, voce 689): nel PDF il collegamento al manuale W&P (manual_wp-<lingua>.html) non porta da nessuna
  # parte e mostra la cartella del PC dove si e' fatta la stampa: resta il testo, senza collegamento
  node -e 'const fs=require("fs"),f=process.argv[1];fs.writeFileSync(f,fs.readFileSync(f,"utf8").replace(/<a\s+href="manual_wp-[^"]*"[^>]*>([\s\S]*?)<\/a>/g,(m,x)=>x))' \
    "$TMPD/nbm_manual_print_$L.html"
  if [ -n "$CHROME" ]; then
    rm -f NBMODES-manuale-$L.pdf
    "$CHROME" --headless --disable-gpu --no-sandbox --no-pdf-header-footer \
      --user-data-dir="$(winpath "$TMPD/chrome")" \
      --print-to-pdf="$(winpath "$PWD/NBMODES-manuale-$L.pdf")" "$(winpath "$TMPD/nbm_manual_print_$L.html")" 2>/dev/null || true
    if [ ! -s NBMODES-manuale-$L.pdf ]; then echo "PDF non creato per $L" >&2; fi
  else
    echo "Chrome non trovato: PDF non creato per $L" >&2
  fi
done
# elenco delle risorse dentro l'eseguibile: tutte le lingue che hanno HTML e PDF
{
  echo '<!DOCTYPE RCC><RCC version="1.0">'
  echo '<!-- IC8TEM-Claude (6/12): manuale NBMODES dentro l'"'"'eseguibile (Aiuto › Manuale NBMODES).'
  echo '     File generato da manual/build-manual.sh: non modificarlo a mano. -->'
  echo '<qresource prefix="/manual">'
  for H in manual_*.html; do
    L=${H#manual_}; L=${L%.html}
    [ -f NBMODES-manuale-$L.pdf ] || continue
    echo "  <file>$H</file>"
    echo "  <file>NBMODES-manuale-$L.pdf</file>"
  done
  # IC8TEM-Claude (11/12, voce 340, IC8TEM: «un manuale dedicato al wait and pounce»): le schermate del manuale W&P
  # (manuale-wp-<lingua>.md -> manual_wp-<lingua>.html), che il manuale generale apre con un collegamento
  for P in wp-img/*.png; do
    [ -f "$P" ] && echo "  <file>$P</file>"
  done
  echo '</qresource>'
  echo '</RCC>'
} > nbm_manual.qrc
