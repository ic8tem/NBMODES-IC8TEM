// Voce 814: per ogni riga che cambia fra due decoder mostra le righe della stessa coppia nel registro, 75 s prima e dopo.
//   node tolte.js <righe> <prima> <dopo> <gruppi> <copia di ALL.TXT>
'use strict';
const fs = require('fs'), [, , R, A, B, GG, ALL] = process.argv, n = s => s.replace(/[<>]/g, '').replace(/\s+/g, ' ').trim();
const L = (u, g) => new Map(fs.readFileSync(`${R}/${u}/${g}/righe.jsonl`, 'utf8').split('\n').filter(Boolean).map(l => { const j = JSON.parse(l); return [j.f.replace(/^.*\//, '').slice(0, 13), new Map(j.righe.map(r => [n(r.msg), r]))]; }));
const sec = t => Date.UTC(2000 + +t.slice(0, 2), t.slice(2, 4) - 1, +t.slice(4, 6), +t.slice(7, 9), +t.slice(9, 11), +t.slice(11, 13)) / 1000, reg = new Map();
for (const l of fs.readFileSync(ALL, 'latin1').split(/\r?\n/)) { const m = l.match(/^(\d{6}_\d{6})\s+[\d.]+\s+Rx\s+FT8\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+(.*?)\s*$/); if (m) { const s = sec(m[1]); if (!reg.has(s)) reg.set(s, []); reg.get(s).push([m[1].slice(7), n(m[5]), +m[2], +m[4]]); } }
for (const g of GG.split(',')) { const a = L(A, g), b = L(B, g); console.log('##', g);
  for (const [f, m] of a) { const q = b.get(f); if (!q) continue;
    for (const [segno, x, y] of [['-', m, q], ['+', q, m]]) for (const [k, r] of x) { if (y.has(k)) continue; console.log(`\n${segno} ${f} ${k} | ${r.snr} dB, ${r.hz} Hz`); const [p1, p2] = k.split(' ');
      for (let s = sec(f) - 75; s <= sec(f) + 75; s += 15) for (const z of reg.get(s) || []) { const w = z[1].split(' '); if (w[1] === p2 || (w[0] === p2 && w[1] === p1) || (w[0] === 'CQ' && w.includes(p2))) console.log('     ', z.join(' ')); } } } }
