// Voce 914: prove sulle registrazioni vere. node prove.js fai <cartella> ; node prove.js conta <cartella>
// VERI: coppia A B sentita 30 o 60 s prima, cercata sul residuo del decoder di oggi se B non e' stato letto. Giusta se un altro
// programma legge «A B x» nello stesso periodo. FALSI: stesse stazioni e frequenze, ma cercate come se scrivessero a IC8TEM.
'use strict';
const fs = require('fs'), B = 'C:/Users/IC8TEM/Documents/NBMODES-build/', G7 = `${B}banco-795/gruppi/`, R8 = `${B}banco-888/righe/`;
const [, , cosa, D, LAV = 3] = process.argv;
const norm = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '').trim();
const leggi = f => fs.existsSync(f) ? fs.readFileSync(f, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}')).map(l => { try { return JSON.parse(l); } catch { return null; } }).filter(Boolean) : [];
const altri = g => { const M = new Map(); for (const n of ['D3G-1', 'WSM-1', 'WSD-1', 'ARIA']) for (const j of leggi(`${G7}righe/${n}/${g}.jsonl`)) { const k = j.f.split('/')[1].replace('.wav', ''); if (!M.has(k)) M.set(k, new Map()); for (const x of j.righe || []) { const t = norm(x.msg); if (!M.get(k).has(t)) M.get(k).set(t, x.hz); } } return M; };
const RE = /^\s*(\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*\S)\s*$/;
const oggi = g => { const M = new Map(); for (const n of ['princ', 'tardi']) for (const j of leggi(`${R8}${n}/${g}.jsonl`)) { const k = j.f.split('/')[1].replace('.wav', ''); if (!M.has(k)) M.set(k, new Set()); for (const o of [].concat(j.out || [])) { const m = RE.exec(o); if (m) M.get(k).add(norm(m[5])); } } return M; };
const secs = k => { const h = k.slice(-6); return +h.slice(0, 2) * 3600 + +h.slice(2, 4) * 60 + +h.slice(4); }, call = c => /^[A-Z0-9/]{3,11}$/.test(c) && /\d/.test(c) && /[A-Z]/.test(c) && !/^[A-R]{2}\d\d$/.test(c);
const coppia = t => { const w = t.split(' '); return w.length >= 2 && call(w[0]) && call(w[1]) && !t.includes(';') ? [w[0], w[1]] : w[0] === 'CQ' ? [null, w.slice(1).find(call)] : null; };
if (cosa === 'fai') {
  const out = [];
  for (const g of ['20m-2', '20m-4']) { const al = altri(g), og = oggi(g), K = [...al.keys()].sort();
    for (const k of K) { const res = `${B}banco-888/res/${g}/${k}.res`; if (!fs.existsSync(res)) continue; const visti = new Set([...(og.get(k) || [])].map(t => coppia(t)?.[1]).filter(Boolean)), gia = new Set();
      for (const p of K) { const d = secs(k) - secs(p); if (d !== 30 && d !== 60) continue; for (const [t, hz] of al.get(p)) { const c = coppia(t); if (!c || !c[1] || visti.has(c[1])) continue;
        const ver = [...al.get(k).keys()].filter(x => coppia(x)?.[1] === c[1]);
        if (c[0] && !gia.has(c + '')) { gia.add(c + ''); out.push(`${res}|${hz}|${c[0]}|${c[1]}|V ${g}/${k} ${c[0]} ${c[1]} = ${ver.join(';')}`); }
        if (!gia.has(c[1])) { gia.add(c[1]); out.push(`${res}|${hz}|IC8TEM|${c[1]}|F ${g}/${k} IC8TEM ${c[1]} = ${ver.join(';')}`); } } } } }
  for (let g = 1; g <= 7; g++) { const n = `20m-${g}`, al = altri(n); let q = 0; for (const [k, M] of [...al].sort()) { const w = `${G7}V1/${n}/${k}.wav`; if (!fs.existsSync(w)) continue; for (const [t, hz] of M) { const c = coppia(t); if (!c || !c[1] || c[1] === 'IC8TEM' || q++ % 8) continue; out.push(`${w}|${hz}|IC8TEM|${c[1]}|G ${n}/${k} IC8TEM ${c[1]} = ${t}`); } } }
  fs.mkdirSync(D, { recursive: true });
  // parti: per tipo e per file, cosi' ognuna rilegge poco
  const per = new Map(); for (const l of out) { const t = l.split('|')[4][0], f = l.split('|')[0], x = t + f; if (!per.has(x)) per.set(x, []); per.get(x).push(l); }
  const parti = {}; let i = 0; for (const [x, L] of per) { const n = x[0] + (i++ % LAV); (parti[n] = parti[n] || []).push(...L); }
  for (const n in parti) fs.writeFileSync(`${D}/${n}.lis`, parti[n].join('\n') + '\n');
  console.log(Object.fromEntries(Object.entries(parti).map(([k, v]) => [k, v.length])));
} else {
  const T = { V: [], F: [], G: [] };
  for (const f of fs.readdirSync(D).filter(f => f.endsWith('.out'))) for (const l of fs.readFileSync(`${D}/${f}`, 'utf8').split(/\r?\n/)) { const p = l.split('|'); if (p.length < 3) continue; const n = p[0].match(/-?\d+\.\d+/g).map(Number); const et = p[2]; const ver = et.slice(et.indexOf('=') + 1).trim().split(';').filter(Boolean);
    T[et[0]].push({ voto: Math.min(n[0], n[1]), forza: n[0], stacco: n[1], snr: n[2], hz: n[3], dt: n[4], s: n[5], pot: n[6], msg: norm(p[1]), et, ver }); }
  for (const t in T) { const L = T[t]; if (!L.length) continue; console.log(`\n${t}: ${L.length} prove, ${(L.reduce((a, x) => a + x.s, 0) / L.length * 1000).toFixed(0)} ms l'una`);
    for (const S of [5, 8, 10, 12, 15, 20, 25, 30, 40]) { const M = L.filter(x => x.voto >= S); if (t === 'V') console.log(S, 'righe', M.length, 'giuste', M.filter(x => x.ver.includes(x.msg)).length, 'contraddette', M.filter(x => x.ver.length && !x.ver.includes(x.msg)).length, 'senza riscontro', M.filter(x => !x.ver.length).length); else console.log(S, 'false', M.length); }
    if (t !== 'V') for (const x of L.sort((a, b) => b.voto - a.voto).slice(0, 12)) console.log(x.voto, x.forza, x.stacco, x.snr, x.hz, x.dt, x.pot, x.msg, '|', x.et); else for (const x of L.filter(x => x.voto >= 15 && x.ver.length && !x.ver.includes(x.msg)).slice(0, 15)) console.log(x.voto, x.forza, x.stacco, x.snr, x.hz, x.dt, x.msg, '|', x.et);
    if (t === 'V') { const at = L.filter(x => x.ver.some(v => v.startsWith(x.et.split(' ').slice(2, 4).join(' ')))); console.log('attese (un altro programma legge A B):', at.length, 'trovate giuste >=15:', at.filter(x => x.voto >= 15 && x.ver.includes(x.msg)).length); } }
}
