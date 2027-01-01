// Voce 914: chi smentisce le righe del confronto. node smentite.js <cartella> <voto minimo>
'use strict';
const fs = require('fs'), G = 'C:/Users/IC8TEM/Documents/NBMODES-build/banco-795/gruppi/righe/', [, , D, S = 30] = process.argv;
const norm = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '').trim(), M = {};
for (const n of ['D3G-1', 'WSM-1', 'WSD-1', 'ARIA']) for (const g of ['20m-2', '20m-4']) for (const l of fs.readFileSync(`${G}${n}/${g}.jsonl`, 'utf8').split(/\r?\n/)) if (l.endsWith('}')) { const j = JSON.parse(l); (M[j.f.replace('.wav', '')] = M[j.f.replace('.wav', '')] || []).push(...(j.righe || []).map(x => [n.slice(0, 3), norm(x.msg), x.hz, x.snr])); }
const K = Object.keys(M).sort();
for (const f of fs.readdirSync(D).filter(f => /^V\d\.out$/.test(f))) for (const l of fs.readFileSync(`${D}/${f}`, 'utf8').split(/\r?\n/)) { const p = l.split('|'); if (p.length < 3) continue; const n = p[0].match(/-?\d+\.\d+/g).map(Number), v = Math.min(n[0], n[1]), m = norm(p[1]), [, k, a, b] = p[2].split(' '); if (v < S) continue;
  const q = M[k] || [], suo = q.filter(x => x[1].split(' ').includes(b) && x[1].split(' ')[0] !== b); if (suo.some(x => x[1] === m)) continue;
  const i = K.indexOf(k), vic = [-4, -3, -2, -1, 1, 2, 3, 4].flatMap(d => (M[K[i + d]] || []).filter(x => x[1].includes(b) && x[1].includes(a)).map(x => `${d}:${x[0]} ${x[1].replace(a, 'A').replace(b, 'B')}`));
  console.log(`${suo.length ? 'SMENTITA' : 'sola'} ${v} ${k} ${m} ${n[2]} dB ${n[3]} Hz | ${suo.map(x => x.join(' ')).join('; ')} | vicini: ${[...new Set(vic)].join('; ')}`); }
