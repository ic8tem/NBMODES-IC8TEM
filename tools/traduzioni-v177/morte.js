// Voce 177: elenca le voci attive con testo nella copia che dopo lupdate sono vanished/obsolete. Uso: node morte.js <copia.ts> <nuovo.ts>
const fs = require('fs'); const T = require('../traduzioni-v108/tslib');
const snap = f => { const d = new Map(); for (const c of T.parse(fs.readFileSync(f, 'utf8'))) for (const m of c.msgs) d.set(T.key(c.ctx, m), { m, ctx: c.ctx }); return d; };
const a = snap(process.argv[2]), b = snap(process.argv[3]);
for (const [k, o] of a) { const n = b.get(k); if (T.active(o.m) && T.hasText(o.m) && n && !T.active(n.m)) console.log(o.ctx + ' | ' + JSON.stringify(o.m.source).slice(0, 100) + ' | ' + (o.m.files[0] || '(senza posizione)')); }
