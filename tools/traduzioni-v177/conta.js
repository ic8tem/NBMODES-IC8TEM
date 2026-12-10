// Voce 177: conta per lingua voci attive, finite, non finite (vuote / con bozza), senza contesto.
// Uso: node conta.js <cartella translations>
const fs = require('fs'), path = require('path');
const T = require('../traduzioni-v108/tslib');
const dir = process.argv[2];
const rows = [];
for (const f of fs.readdirSync(dir).filter(f => /^wsjtx_.*\.ts$/.test(f)).sort()) {
  const ctxs = T.parse(fs.readFileSync(path.join(dir, f), 'utf8'));
  let act = 0, fin = 0, unfE = 0, unfT = 0, noctx = 0;
  for (const c of ctxs) for (const m of c.msgs) {
    if (!T.active(m)) continue;
    act++;
    if (!c.ctx.trim()) noctx++;
    if (m.type === 'unfinished') (T.hasText(m) ? unfT++ : unfE++); else fin++;
  }
  rows.push([f.replace(/^wsjtx_|\.ts$/g, ''), act, fin, unfE, unfT, noctx]);
}
console.log('lingua attive finite nonfinite_vuote nonfinite_bozza senza_contesto');
for (const r of rows) console.log(r.join('\t'));
