// Voce 914: tabella dei segnali simulati. node sim.js <file sim...>
const fs = require('fs'), T = {}, LIM = 15, SIC = +(process.env.SICURA || 30);
for (const f of process.argv.slice(2)) for (const l of fs.readFileSync(f, 'utf8').split(/\r?\n/)) { const p = l.split('|'); if (!/^sim/.test(p[2] || '')) continue;
  const n = p[0].match(/-?\d+\.\d+/g).map(Number), v = Math.min(n[0], n[1]), q = p[2].trim().split(/\s+/).map(Number), k = `${q[1] === 1 ? 'rumore' : 'evanescenza'} ${q[2]}`;
  const t = T[k] = T[k] || { n: 0, sicure: 0, limite: 0, sbagliate: 0, a8: 0, a8sbagliate: 0, passaggio: 0 }; t.n++; if (v >= LIM) { if (!q[3]) t.sbagliate++; else if (v >= SIC) t.sicure++; else t.limite++; } if (q[4] > 0) t.a8++; if (q[4] < 0) t.a8sbagliate++; if (q[5]) t.passaggio++; }
console.table(T);
