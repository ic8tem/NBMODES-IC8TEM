// IC8TEM-Claude (10/12, voce 177): voci da tradurre per lingua. Insieme di lavoro = voci non finite e vuote delle 19
// lingue storiche (de come riferimento: hanno tutte la stessa forma) + quelle dell'italiano + quelle entrate con
// questo lupdate nelle 15 lingue nuove (confronto con la copia di prima). Il vecchio arretrato delle 15 lingue nuove
// (testi di WSJT-X originale e fumetti lunghi lasciati dalla voce 108) resta fuori.
// Uso: node lavoro.js <translations> <copia prima di lupdate> <cartella uscita>
// Scrive <uscita>/<lingua>.json = [{id, ctx, en, it, numerus, comment}] e <uscita>/riassunto.txt
const fs = require('fs'), path = require('path'); const T = require('../traduzioni-v108/tslib');
const [dir, prima, out] = process.argv.slice(2);
fs.mkdirSync(out, { recursive: true });
const load = f => T.parse(fs.readFileSync(f, 'utf8'));
const empty = m => T.active(m) && m.type === 'unfinished' && !T.hasText(m);
const W = new Set();
for (const l of ['de', 'it']) for (const c of load(path.join(dir, `wsjtx_${l}.ts`))) for (const m of c.msgs) if (empty(m)) W.add(T.key(c.ctx, m));
const nuove = ['ar', 'cs', 'el', 'he', 'hi', 'id', 'is', 'ko', 'lt', 'nb', 'nl', 'ro', 'sk', 'th', 'ur'];
for (const l of nuove) {
  const before = new Set(); for (const c of load(path.join(prima, `wsjtx_${l}.ts`))) for (const m of c.msgs) before.add(T.key(c.ctx, m));
  for (const c of load(path.join(dir, `wsjtx_${l}.ts`))) for (const m of c.msgs) if (empty(m) && !before.has(T.key(c.ctx, m))) W.add(T.key(c.ctx, m));
}
const itMap = new Map(); for (const c of load(path.join(dir, 'wsjtx_it.ts'))) for (const m of c.msgs) if (T.active(m) && T.hasText(m)) itMap.set(T.key(c.ctx, m), m.numerus ? m.forms : m.trans);
const ids = new Map(); [...W].sort().forEach((k, i) => ids.set(k, i + 1));
let rias = '';
for (const f of fs.readdirSync(dir).filter(f => /^wsjtx_.*\.ts$/.test(f)).sort()) {
  const l = f.replace(/^wsjtx_|\.ts$/g, ''); if (l === 'en' || l === 'en_GB') continue;
  const items = [];
  for (const c of load(path.join(dir, f))) for (const m of c.msgs) { const k = T.key(c.ctx, m); if (empty(m) && W.has(k)) items.push({ id: ids.get(k), ctx: c.ctx, en: m.source, it: itMap.get(k) || null, numerus: m.numerus, nforms: m.numerus ? (m.forms || []).length : undefined, comment: m.comment }); }
  fs.writeFileSync(path.join(out, l + '.json'), JSON.stringify(items, null, 1));
  rias += `${l}\t${items.length}\n`;
}
fs.writeFileSync(path.join(out, 'riassunto.txt'), rias); process.stdout.write(rias);
console.log('insieme di lavoro', W.size);
