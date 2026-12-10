// Voce 177: voci attive senza <location> (lupdate non le trova nel loro contesto). Uso: node senzapos.js <ts>
const fs = require('fs'); const T = require('../traduzioni-v108/tslib');
const ctxs = T.parse(fs.readFileSync(process.argv[2], 'utf8'));
const where = new Map();
for (const c of ctxs) for (const m of c.msgs) if (T.active(m) && m.files.length) { if (!where.has(m.source)) where.set(m.source, []); where.get(m.source).push(c.ctx); }
let n = 0;
for (const c of ctxs) for (const m of c.msgs) if (T.active(m) && !m.files.length) { n++; console.log(c.ctx + ' | ' + JSON.stringify(m.source).slice(0, 80) + ' | ' + m.type + ' | altrove: ' + (where.get(m.source) || []).join(',')); }
console.error('totale', n);
