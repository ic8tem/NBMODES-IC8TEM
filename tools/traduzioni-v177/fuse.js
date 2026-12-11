// Voce 177: trova le <message> con piu' di un <source> (voci fuse da un'unione sbagliata). Uso: node fuse.js <ts...>
const fs = require('fs');
for (const f of process.argv.slice(2)) {
  const t = fs.readFileSync(f, 'utf8'); let n = 0; const ex = [];
  const re = /<message[^>]*>([\s\S]*?)<\/message>/g; let m;
  while ((m = re.exec(t))) { const k = (m[1].match(/<source>/g) || []).length; if (k > 1) { n++; if (ex.length < 8) ex.push(t.slice(0, m.index).split('\n').length + ':' + k); } }
  console.log(f, n, ex.join(' '));
}
