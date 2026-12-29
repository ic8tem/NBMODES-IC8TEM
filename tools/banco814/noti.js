// Voce 814: serie con la verità nota della voce 750, rumore e trappola della memoria.  node noti.js <righe> <verita.json> <ris mshv 750>
'use strict';
const fs = require('fs'), [, , R, VF, MS] = process.argv, V = JSON.parse(fs.readFileSync(VF, 'utf8'));
const norm = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+([aq]\d+|[?^*.#]+))+$/, '').replace(/[<>]/g, '').trim();
const leggi = (us, g) => { const f = `${R}/${us}/${g}/righe.jsonl`; return fs.existsSync(f) ? new Map(fs.readFileSync(f, 'utf8').split('\n').filter(Boolean).map(JSON.parse).map(j => [j.f, new Set(j.righe.map(x => norm(x.msg)))])) : null; };
const mshv = g => { const o = new Map(); for (const n of fs.readdirSync(MS)) if (n.startsWith(g + '.')) for (const l of fs.readFileSync(`${MS}/${n}`, 'utf8').split('\n').filter(Boolean)) { const j = JSON.parse(l); o.set(j.f, new Set([].concat(j.out || []).map(x => (x.match(/^\s*\d{6}\s+-?\d+\s+-?[\d.]+\s+\d+\s+\S\s+(.*\S)\s*$/) || [])[1]).filter(Boolean).map(norm))); } return o.size ? o : leggi('mshv-1', g); };
const un = (...m) => m.some(x => !x) ? null : new Map([...m[0]].map(([f, s]) => [f, new Set(m.flatMap(x => [...(x.get(f) || [])]))]));
const C = (us, g) => ({ 'WS Normal': () => leggi('ws-normal-1', g), 'WS Deep': () => leggi('ws-deep-1', g), 'WS multithread': () => leggi('ws-mtd-1', g), 'WS completo': () => /^ft4/.test(g) ? null : un(leggi('ws-mtd-1', g), leggi('ws-deep-1', g)),
  'NBMODES principale': () => leggi(/^ft4/.test(g) ? 'nbm-beta8-1' : 'nbm-princ-1', g), 'NBMODES completo': () => /^ft4/.test(g) ? un(leggi('nbm-beta8-1', g), mshv(g)) : un(leggi('nbm-princ-1', g), leggi('nbm-beta8-1', g), mshv(g)) })[us]();
const nomi = ['WS Normal', 'WS Deep', 'WS multithread', 'WS completo', 'NBMODES principale', 'NBMODES completo'], gg = [...new Set(Object.values(V).map(x => x.g))].filter(g => fs.existsSync(`${R}/ws-deep-1/${g}`));
let sem = 814; const U = () => { sem = (Math.imul(sem, 1664525) + 1013904223) >>> 0; return sem / 4294967296; };
console.log('| gruppo | segnali | ' + nomi.join(' | ') + ' |\n|---' + '|---'.repeat(nomi.length + 1) + '|');
const hit = {};
for (const g of gg) { const F = Object.keys(V).filter(f => V[f].g === g), r = nomi.map(n => { const M = C(n, g); if (!M) return '-'; let ok = 0, fa = 0; const p = []; for (const f of F) { const s = M.get(f) || new Set(), t = new Set((V[f].sig || []).map(x => norm(x.m))); let c = 0; for (const m of s) t.has(m) ? c++ : fa++; ok += c; p.push(c); } ((hit[n] ||= {})[g]) = p; return `${ok} (false ${fa})`; });
  console.log(`| ${g} | ${F.reduce((a, f) => a + (V[f].sig || []).length, 0)} | ${r.join(' | ')} |`); }
const cop = [['WS completo', 'NBMODES completo'], ['WS multithread', 'NBMODES principale'], ['WS Deep', 'NBMODES principale'], ['WS Deep', 'NBMODES completo']], fam = { 'FT8 rumore bianco': /^ft8-awgn/, 'FT8 evanescenza': /^ft8-fade/, 'FT8 banda affollata': /^ft8-banda/, 'FT4 rumore bianco': /^ft4-awgn/, 'FT4 evanescenza': /^ft4-fade/, 'FT4 banda affollata': /^ft4-banda/ };
console.log('\n| insieme | confronto | trovati | solo il primo / solo il secondo (per periodo) | differenza (95%) |\n|---|---|---|---|---|');
for (const [n, re] of Object.entries(fam)) for (const [a, b] of cop) { const G = gg.filter(g => re.test(g) && hit[a]?.[g] && hit[b]?.[g]); if (!G.length) continue; const A = G.flatMap(g => hit[a][g]), B = G.flatMap(g => hit[b][g]), s = x => x.reduce((p, q) => p + q, 0), bs = [];
  for (let k = 0; k < 4000; k++) { let u = 0, w = 0; for (let i = 0; i < A.length; i++) { const j = Math.floor(U() * A.length); u += A[j]; w += B[j]; } bs.push(100 * (u / w - 1)); } bs.sort((x, y) => x - y);
  console.log(`| ${n} | ${a} / ${b} | ${s(A)} / ${s(B)} | ${A.filter((x, i) => x > B[i]).length} / ${A.filter((x, i) => x < B[i]).length} | ${(100 * (s(A) / s(B) - 1)).toFixed(1)}% (${bs[100].toFixed(1)}…${bs[3899].toFixed(1)}) |`); }
// trappola: i file dispari in ordine di tempo sono al contrario
for (const n of ['ws-deep', 'ws-mtd', 'nbm-princ', 'nbm-beta8']) { const M = leggi(n + '-trap', 'trappola'); if (!M) continue; const k = [...M.keys()].sort(), v = new Set(); let inv = 0, gia = 0; k.forEach((f, i) => { if (i % 2) for (const m of M.get(f)) { inv++; if (v.has(m)) gia++; } else M.get(f).forEach(m => v.add(m)); }); console.log(`trappola ${n}: inventate ${inv} in ${k.length / 2} periodi al contrario, gia' sentite ${gia}`); }
