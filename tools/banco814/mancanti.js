// Voce 814: righe che una unione di uscite ha e un'altra no, con chi altro le ha (3 giri quando ci sono).
//   node mancanti.js <righe> <decodium righe.jsonl> <gruppo> <A,A,..> <B,B,..>
'use strict';
const fs = require('fs'), [, , R, D, G, A, B] = process.argv;
const leggi = f => { const o = new Map(); if (fs.existsSync(f)) for (const l of fs.readFileSync(f, 'utf8').split('\n').filter(Boolean)) { const j = JSON.parse(l); for (const r of j.righe) o.set(j.f + '|' + r.msg.replace(/[<>]/g, '').replace(/\s+/g, ' ').trim(), r); } return o; };
const us = fs.readdirSync(R).filter(u => fs.existsSync(`${R}/${u}/${G}/righe.jsonl`) && !/^prova/.test(u)), M = {}; for (const u of us) M[u] = leggi(`${R}/${u}/${G}/righe.jsonl`); M.decodium = leggi(D);
const un = n => new Map(n.split(',').flatMap(u => [...M[u]])), a = un(A), b = un(B); let n = 0;
for (const [k, r] of [...a].sort((x, y) => x[0] < y[0] ? -1 : 1)) if (!b.has(k)) { n++; console.log(k.replace(/^.*\//, ''), '|', r.hz, r.dt, r.snr, '|', Object.keys(M).filter(u => M[u].has(k)).join(' ')); }
console.log('totale', n);
