// IC8TEM-Claude (10/12, voce 177): separa le <message> fuse da un'unione sbagliata (1.7.0, 475102f1d/255adccae):
// dopo </translation> della prima voce ricomincia una seconda voce (<location> o <source>) senza
// </message><message>. lupdate e lrelease ne vedevano una sola: l'altra restava in inglese.
// Uso: node separa.js <ts...>   (scrive sul posto, preserva il resto del file byte per byte)
const fs = require('fs');
for (const f of process.argv.slice(2)) {
  const t = fs.readFileSync(f, 'utf8'); let n = 0;
  const out = t.replace(/<message([^>]*)>([\s\S]*?)<\/message>/g, (whole, attr, body) => {
    if ((body.match(/<source>/g) || []).length < 2) return whole;
    const nb = body.replace(/(<\/translation>|<translation[^>]*\/>)(\n[ \t]*)(?=<location|<source>)/g, (m, a, ws) => { n++; return a + '\n    </message>\n    <message>' + ws; });
    return '<message' + attr + '>' + nb + '</message>';
  });
  if (out !== t) fs.writeFileSync(f, out);
  console.log(f, 'separate', n);
}
