// Voce 108: percentuale di stringhe NBMODES tradotte per lingua.
// Stringhe NBMODES = voci attive di wsjtx_it.ts il cui testo inglese non c'era in WSJT-X (catalogo della base ab7d2ff90).
// Uso: node misura.js <cartella translations> <upstream_it.ts> [out.json]
const fs = require('fs'), path = require('path');
const T = require('./tslib');
const [dir, upf, outj] = process.argv.slice(2);
const up = new Set();
for (const c of T.parse(fs.readFileSync(upf, 'utf8'))) for (const m of c.msgs) up.add(m.source);
const it = T.parse(fs.readFileSync(path.join(dir, 'wsjtx_it.ts'), 'utf8'));
const ref = new Map();
for (const c of it) for (const m of c.msgs) if (T.active(m) && !up.has(m.source)) ref.set(T.key(c.ctx, m), { ctx: c.ctx, m });
const langs = (process.env.LANGS || 'cs el ko lt nb nl ro sk ar he hi id is th ur').split(' ');
const res = {};
console.log('stringhe NBMODES di riferimento:', ref.size);
for (const lg of langs) {
  const p = T.parse(fs.readFileSync(path.join(dir, `wsjtx_${lg}.ts`), 'utf8'));
  const have = new Map();
  let tot = 0, tr = 0;
  for (const c of p) for (const m of c.msgs) { if (!T.active(m)) continue; tot++; if (T.done(m)) tr++; have.set(T.key(c.ctx, m), m); }
  let nbmOk = 0, missing = 0;
  for (const k of ref.keys()) { const m = have.get(k); if (!m) missing++; else if (T.done(m)) nbmOk++; }
  res[lg] = { tot, tr, totPct: +(100 * tr / tot).toFixed(1), nbm: ref.size, nbmOk, missing, nbmPct: +(100 * nbmOk / ref.size).toFixed(1) };
  console.log(lg, JSON.stringify(res[lg]));
}
if (outj) fs.writeFileSync(outj, JSON.stringify(res, null, 1));
