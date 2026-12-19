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
LANGS=${*:-$(ls manuale-*.md | sed 's/manuale-\(.*\)\.md/\1/')}
for L in $LANGS; do
  SRC=manuale-$L.md
  # HTML semplice per QTextBrowser (sottoinsieme di HTML 4 e CSS che Qt sa mostrare)
  pandoc "$SRC" -f markdown+ascii_identifiers -t html4 -s --toc --toc-depth=2 --number-sections \
    --metadata pagetitle="NBMODES" --template=template-qt.html -o manual_$L.html
  node qt-anchors.js manual_$L.html
  # HTML per la stampa (CSS completo) e PDF A4
  # IC8TEM-Claude (19/12, voce 537): da Git Bash Chrome (programma Windows) non trova /tmp/... e non crea il PDF:
  # file di stampa in ${TMPDIR:-/tmp} e, se c'e' cygpath, percorsi Windows a Chrome (pagina e PDF)
  PRINT=${TMPDIR:-/tmp}/nbm_manual_print_$L.html
  pandoc "$SRC" -f markdown+ascii_identifiers -t html5 -s --toc --toc-depth=2 --number-sections \
    --css=print.css --embed-resources --standalone -o "$PRINT"
  PDF=$(pwd)/NBMODES-manuale-$L.pdf
  if command -v cygpath >/dev/null 2>&1; then PRINT=$(cygpath -w "$PRINT"); PDF=$(cygpath -w "$PDF"); fi
  if [ -n "$CHROME" ]; then
    "$CHROME" --headless --disable-gpu --no-sandbox --no-pdf-header-footer \
      --print-to-pdf="$PDF" "$PRINT" 2>/dev/null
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
