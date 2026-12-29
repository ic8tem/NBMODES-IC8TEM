// Voce 814: simboli giusti dopo i nominativi nelle righe FT8 lette coi modelli (traccia S815 di un decoder di prova).
//   node resto.js <righe> <unione> <gruppo,gruppo> [elenca]     controllo: la riga e' confermata se WS o beta8 leggono lo stesso testo
'use strict';
const fs = require('fs'), [, , R, U, GG, EL] = process.argv, n = s => s.replace(/[<>]/g, '').replace(/\s+/g, ' ').trim();
const isto = {}, casi = [];
for (const g of GG.split(',')) {
  const gr = `${R}/${U}/${g}`; if (!fs.existsSync(gr + '/grezzo.txt')) { console.log(g, 'manca'); continue; }
  const F = fs.readFileSync(gr + '/righe.jsonl', 'utf8').split('\n').filter(Boolean).map(l => JSON.parse(l)); let i = 0;
  const altri = {}; for (const u of fs.readdirSync(R).filter(u => /^(ws|nbm-beta8)/.test(u))) for (const gg of [g, 'ft8-pezzo', 'ft8-oggi']) { const f = `${R}/${u}/${gg}/righe.jsonl`; if (fs.existsSync(f)) for (const l of fs.readFileSync(f, 'utf8').split('\n').filter(Boolean)) { const j = JSON.parse(l), k = j.f.replace(/^.*\//, ''); (altri[k] = altri[k] || new Set()); j.righe.forEach(r => altri[k].add(n(r.msg))); } }
  const visti = new Map();
  for (const l of fs.readFileSync(gr + '/grezzo.txt', 'latin1').split(/\r?\n/)) {
    if (/<DecodeFinished>/.test(l)) { i++; continue; }
    const m = l.match(/^\s*S815\s*(\d+)\s*(\d+)\s*(\d+)\s*(-?[\d.]+)\s*([\d.]+)\s+([TF])\s(.{37})\s(.*?)\s*$/); if (!m || !F[i]) continue;
    const f = F[i].f.replace(/^.*\//, ''), t = n(m[8]), p = n(m[7]), c = { f, nomi: +m[1], resto: +m[2], snr: +m[4], hz: +m[5], cq: m[6] === 'T' && /^CQ /.test(t), prima: p, t, uguale: p === t, uscita: F[i].righe.some(r => n(r.msg) === t), conf: altri[f] ? (altri[f].has(t) ? 'si' : 'no') : '?' };
    const k = f + t, v = visti.get(k); if (!v || c.resto > v.resto) visti.set(k, c); }
  casi.push(...visti.values()); }
for (const c of casi.filter(c => !c.cq && c.uscita)) { const k = (c.uguale ? 'uguale' : 'cambia') + '|' + c.resto; (isto[k] = isto[k] || { si: 0, no: 0, '?': 0 })[c.conf]++; }
for (const q of ['cambia', 'uguale']) { console.log('##', q === 'cambia' ? "testo diverso dal periodo prima" : 'stesso testo del periodo prima', '(confermate / non confermate / senza confronto)'); console.log(Array.from({ length: 40 }, (_, r) => { const x = isto[q + '|' + r]; return x ? `${r}: ${x.si}/${x.no}/${x['?']}` : ''; }).filter(Boolean).join('  ')); }
if (EL) for (const c of casi.filter(c => !c.cq && c.uscita && !c.uguale && c.resto <= +EL).sort((a, b) => a.resto - b.resto)) console.log(c.f.slice(0, 13), c.t, '| prima', c.prima.split(' ').slice(2).join(' '), '|', c.snr, '| nomi', c.nomi, 'resto', c.resto, '| conf', c.conf);
