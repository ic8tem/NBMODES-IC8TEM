// IC8TEM-Claude (6/12, in node dal 9/12): QTextBrowser segue i link interni solo verso <a name="...">:
// per ogni titolo con id (titoli dell'indice) aggiunge un'ancora con lo stesso nome.
// Uso: node qt-anchors.js file.html
const fs = require('fs');
const p = process.argv[2];
if (!p) { console.error('Uso: node qt-anchors.js file.html'); process.exit(1); }
const s = fs.readFileSync(p, 'utf8')
  .replace(/(<h[1-6][^>]*\sid="([^"]+)"[^>]*>)/g, (m, tag, id) => `${tag}<a name="${id}"></a>`);
fs.writeFileSync(p, s, 'utf8');
