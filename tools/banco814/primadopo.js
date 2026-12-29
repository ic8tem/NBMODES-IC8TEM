// Voce 814: righe prima e dopo una modifica, per gruppo; le nuove si elencano con chi altro le ha.
//   node primadopo.js <righe> <prima> <dopo> <gruppi> [verita.json]
'use strict';
const fs = require('fs'), [, , R, A, B, GG, VF] = process.argv, V = VF ? JSON.parse(fs.readFileSync(VF, 'utf8')) : {}, n = s => s.replace(/[<>]/g, '').replace(/\s+/g, ' ').trim();
const L = (u, g) => { const f = `${R}/${u}/${g}/righe.jsonl`; return fs.existsSync(f) ? new Map(fs.readFileSync(f, 'utf8').split('\n').filter(Boolean).map(l => { const j = JSON.parse(l); return [j.f, new Map(j.righe.map(r => [n(r.msg), r]))]; })) : null; };
for (const g of GG.split(',')) { const a = L(A, g), b = L(B, g); if (!a || !b) { console.log(g, 'manca'); continue; }
  const altri = fs.readdirSync(R).filter(u => u !== A && u !== B && !/^(prova|p-|sc|prima|dopo|fine|largo|deb)/.test(u)).map(u => [u, L(u, g)]).filter(x => x[1]), sentiti = new Map(); // nominativi letti prima della modifica
  for (const m of a.values()) for (const k of m.keys()) { const w = k.split(' '); if (w[1]) sentiti.set(w[1], (sentiti.get(w[1]) || 0) + 1); }
  let na = 0, nb = 0; const piu = [], meno = []; for (const [f, m] of a) { const q = b.get(f); na += m.size; nb += q.size; for (const [k, r] of q) if (!m.has(k)) piu.push([f, k, r]); for (const [k, r] of m) if (!q.has(k)) meno.push([f, k, r]); }
  const vera = (f, k) => V[f] && V[f].sig ? (V[f].sig.some(x => n(x.m) === k) ? 'VERA' : 'FALSA') : ''; console.log(`## ${g}: ${a.size} periodi, righe ${na} -> ${nb}, in piu' ${piu.length}, perse ${meno.length}`);
  for (const [s, x] of [['+', piu], ['-', meno]]) for (const [f, k, r] of x) console.log(s, f.replace(/^.*\//, '').slice(0, 13), k, '|', r.hz, r.dt, r.snr, '|', vera(f, k), 'mittente letto altrove', sentiti.get(k.split(' ')[1]) || 0, '|', altri.filter(o => o[1].get(f)?.has(k)).map(o => o[0]).join(' ')); }
