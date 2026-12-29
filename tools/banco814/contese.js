// Voce 814: stesso segnale (stessi due nominativi, stessa frequenza e DT), testo diverso fra due decoder.
//   node contese.js <righe> <unoA/gruppo> <unoB/gruppo>
'use strict';
const fs = require('fs'), [, , R, A, B] = process.argv, n = s => s.replace(/[<>]/g, '').replace(/\s+/g, ' ').trim();
const L = p => new Map(fs.readFileSync(`${R}/${p}/righe.jsonl`, 'utf8').split('\n').filter(Boolean).map(l => { const j = JSON.parse(l); return [j.f.replace(/^.*\//, ''), j.righe.map(r => ({ ...r, m: n(r.msg) }))]; }));
const a = L(A), b = L(B); let k = 0; for (const [f, x] of a) { const y = b.get(f); if (!y) continue; for (const r of x) { if (y.some(q => q.m === r.m)) continue;
  for (const q of y) { if (x.some(z => z.m === q.m) || Math.abs(q.hz - r.hz) > 4 || Math.abs(q.dt - r.dt) > 0.25) continue; k++; console.log(f.slice(0, 13), '|', r.m, r.snr, '|', q.m, q.snr, '|', r.hz, r.dt); } } }
console.log('contese', k);
