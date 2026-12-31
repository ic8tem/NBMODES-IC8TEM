// Voce 915: righe «a7» del giro finale.js non confermate nello stesso periodo. Smentita = un programma legge la stessa stazione con un altro messaggio
// nello stesso periodo; dopo = la stazione si rilegge alla stessa frequenza entro 5 minuti dopo; opposta = letta nello stesso periodo dell'altra parita' (+-15 s)
'use strict';
const fs = require('fs'), B = 'C:/Users/IC8TEM/Documents/NBMODES-build/';
const norm = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '').trim();
const T = f => { const h = f.slice(-10, -4); return +h.slice(0, 2) * 3600 + +h.slice(2, 4) * 60 + +h.slice(4); };
const tx = m => { const w = m.split(' '); return w[0] === 'CQ' && /^[A-Z]{1,4}$/.test(w[1]) && w[2] ? w[2] : w[1]; };
const R = {}, letti = new Map(), carica = g => {
  for (const u of ['WSM-1', 'WSD-1', 'ARIA']) for (const l of fs.readFileSync(`${B}banco-795/gruppi/righe/${u}/${g}.jsonl`, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { const j = JSON.parse(l); for (const x of j.righe) add(g, T(j.f), norm(x.msg), x.hz ?? x.f ?? x.freq); }
  for (const u of ['princ', 'tardi']) for (const l of fs.readFileSync(`${B}banco-888/righe/${u}/${g}.jsonl`, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { const j = JSON.parse(l); for (const o of [].concat(j.out || [])) { const m = /^\s*\d{6}\s+-?\d+\s+-?[\d.]+\s+(\d+)\s+[~+]\s+(.*\S)/.exec(o); if (m) add(g, T(j.f), norm(m[2]), +m[1]); } } };
const add = (g, t, m, hz) => { const k = g + tx(m); if (!letti.has(k)) letti.set(k, []); letti.get(k).push({ t, m, hz: +hz }); };
for (const g of ['20m-2', '20m-4']) carica(g);
for (const l of fs.readFileSync(process.argv[2], 'utf8').split(/\r?\n/)) {
  const m = /^([+?]) (20m-\d)\/(\S+) (CQ .*?) (-?\d+) (\d+) (-?[\d.]+) ?(vera)?$/.exec(l); if (!m) continue;
  const [, s, g, f, msg, , hz, , v] = m, t = T(f), L = letti.get(g + tx(msg)) || [], r = R[s] ??= { righe: 0, vere: 0, smentite: 0, opposta: 0, dopo: 0, soloPrima: 0 }; r.righe++;
  const sm = L.filter(x => x.t === t && x.m !== msg), op = L.filter(x => Math.abs(x.t - t) === 15);
  if (v) { r.vere++; continue; }
  if (sm.length) { r.smentite++; console.log('SMENTITA', l, '|', sm.map(x => x.m + ' ' + x.hz).join('; ')); }
  if (op.length) { r.opposta++; console.log('OPPOSTA', l, '|', op.map(x => x.m).join('; ')); }
  if (L.some(x => x.t > t && x.t - t <= 300 && (x.t - t) % 30 === 0 && Math.abs(x.hz - +hz) <= 5)) r.dopo++; else { r.soloPrima++; }
}
console.log(JSON.stringify(R));
