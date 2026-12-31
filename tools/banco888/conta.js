// Voce 888 e seguenti: righe in piu', perse, vere e false fra una prova e un'altra, dopo il decoder principale.
//   node conta.js <principale|-> <prima> <dopo> [gruppi] [-v]
// Segnali simulati: la verita' e' nota. Registrazioni vere: riga «confermata» se la legge un altro programma sullo stesso periodo
// (banco 795: WS, Decodium, NBMODES in aria), «vicina» se lo stesso mittente si sente entro 10 Hz e 10 minuti, altrimenti «dubbia».
'use strict';
const fs = require('fs'), B = 'C:/Users/IC8TEM/Documents/NBMODES-build/', R = B + 'banco-888/righe/', sh = 'C:/NBMODES-IC8TEM/share/wsjtx/';
const arg = process.argv.slice(2), vb = arg.includes('-v'), [P, A, C, GG] = arg.filter(x => x !== '-v');
const V = JSON.parse(fs.readFileSync(B + 'bench-v750/verita.json', 'utf8'));
const noti = new Set(fs.readFileSync(sh + 'ALLCALL7.TXT', 'latin1').split(/\r?\n/).filter(l => !/^\/\//.test(l)).map(l => l.replace(/[,\s]/g, '')));
for (const l of fs.readFileSync(sh + 'CALL3.TXT', 'latin1').split(/\r?\n/)) { const c = l.split(',')[0].trim(); if (c) noti.add(c); } noti.delete('');
const norm = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '').trim();
const RE = /^\s*(\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*\S)\s*$/;
const base = c => c.split('/').sort((a, b) => b.length - a.length)[0], nota = c => noti.has(c) || noti.has(base(c));
const isC = w => /^[A-Z0-9]{1,3}\/?[A-Z0-9]*\d[A-Z0-9/]*$/.test(w) && /[A-Z]/.test(w) && !/^[A-R]{2}\d\d$/.test(w) && !/^R?[+-]\d+$/.test(w);
const calls = m => m.replace(/;/g, '').split(' ').filter(w => isC(w)), tx = m => { const c = calls(m); return c.length ? c[c.length - 1] : ''; };
const leggi = n => { const M = new Map(); if (n === '-') return M; for (const g of fs.readdirSync(R + n)) for (const l of fs.readFileSync(R + n + '/' + g, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) {
  const j = JSON.parse(l), s = new Map(); for (const o of [].concat(j.out || [])) { const m = RE.exec(o); if (m) { const k = norm(m[5]); if (!s.has(k)) s.set(k, { db: +m[2], hz: +m[4], lim: /\?$/.test(m[5]) }); } } s.cpu = j.cpu; s.rc = j.rc; M.set(j.f, s); } return M; };
const altri = {}, T0 = f => { const h = f.slice(-10, -4); return +h.slice(0, 2) * 3600 + +h.slice(2, 4) * 60 + +h.slice(4); }, uditi = new Map();
const caricaAltri = g => { if (altri[g]) return; altri[g] = new Map(); for (const u of ['D3G-1', 'WSM-1', 'WSD-1', 'ARIA']) { const n = `${B}banco-795/gruppi/righe/${u}/${g}.jsonl`; if (!fs.existsSync(n)) continue;
  for (const l of fs.readFileSync(n, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { const j = JSON.parse(l); if (!altri[g].has(j.f)) altri[g].set(j.f, new Set()); for (const x of j.righe) { const k = norm(x.msg); altri[g].get(j.f).add(k); if (u === 'D3G-1') continue; const c = tx(k); if (c) { if (!uditi.has(c)) uditi.set(c, []); uditi.get(c).push([T0(j.f), x.hz]); } } } } };
// forma delle righe al limite: nbm::late::atLimitShape
const forma = k => /^(?:CQ|[A-Z0-9]*\d[A-Z0-9]*) [A-Z0-9]*\d[A-Z0-9]*[A-Z] (?:[A-R]{2}\d\d|R?[+-]\d\d|RR73|RRR|73)$/.test(k), LIM = {};
const p = leggi(P), a = leggi(A), b = leggi(C), out = {};
// filtro della fase tardiva (nbmLatePlausible)
const passa = (m, se) => { if (m.includes('...')) return false; const c = calls(m); return c.length > 0 && c.every(x => nota(x) || se.has(x) || se.has(base(x))); };
for (const [f, B1] of b) { const g = f.split('/')[0]; if (GG && !GG.split(',').includes(g)) continue; const A1 = a.get(f); if (!A1 || (P !== '-' && !p.has(f))) continue;
  const o = out[g] = out[g] || { n: 0, prima: 0, dopo: 0, persi: 0, piu: 0, vere: 0, vicine: 0, false: 0, scartate: 0, scartVere: 0, ca: 0, cb: 0, err: 0 }, pr = p.get(f) || new Map(), sig = V[f]?.sig, ver = sig && new Set(sig.map(s => s.m));
  if (/^20m/.test(g)) caricaAltri(g);
  o.n++; o.ca += A1.cpu; o.cb += B1.cpu; if (B1.rc || A1.rc) o.err++;
  const se = new Set([...pr.keys(), ...A1.keys()].flatMap(calls)), giusta = k => ver ? ver.has(k) : (altri[g] || altri['x'] || new Map()).get(f)?.has(k);
  for (const k of A1.keys()) { if (pr.has(k)) continue; o.prima++; if (!B1.has(k)) { o.persi++; if (vb) console.log('-', f, k); } }
  for (const [k, x] of B1) { if (pr.has(k)) continue; o.dopo++; if (A1.has(k)) continue; const ok = giusta(k); if (x.lim) { const L = LIM[g] = LIM[g] || { vere: 0, vicine: 0, dubbie: 0, scartate: 0 }, v = !ver && (uditi.get(tx(k)) || []).some(z => Math.abs(z[1] - x.hz) <= 10 && Math.abs(z[0] - T0(f)) <= 600), c = !passa(k, se) || !forma(k) ? 'scartate' : ok ? 'vere' : v ? 'vicine' : 'dubbie'; L[c]++; o.dopo--; if (vb) console.log('?', f, k, x.db, x.hz, c); continue; } if (!passa(k, se)) { o.scartate++; if (ok) o.scartVere++; if (vb) console.log('x', f, k, x.db, x.hz, ok ? 'vera' : ''); continue; } o.piu++;
    const vic = !ver && (uditi.get(tx(k)) || []).some(z => Math.abs(z[1] - x.hz) <= 10 && Math.abs(z[0] - T0(f)) <= 600); const cl = ok ? 'vere' : vic ? 'vicine' : 'false'; o[cl]++; if (vb) console.log('+', f, k, x.db, x.hz, cl === 'false' && !ver ? 'dubbia' : cl); } }
const c = ['gruppo', 'n', 'prima', 'dopo', 'perse', 'in piu', 'vere', 'vicine', 'false/dubbie', 'scartate (vere)', 'cpu prima', 'cpu dopo', 'err'], tot = {};
console.log('| ' + c.join(' | ') + ' |\n|' + c.map(() => '---').join('|') + '|');
const riga = (g, o) => console.log(`| ${g} | ${o.n} | ${o.prima} | ${o.dopo} | ${o.persi} | ${o.piu} | ${o.vere} | ${o.vicine} | ${o.false} | ${o.scartate} (${o.scartVere}) | ${(o.ca / o.n).toFixed(2)} | ${(o.cb / o.n).toFixed(2)} | ${o.err} |`);
for (const g of Object.keys(out).sort()) { riga(g, out[g]); for (const k in out[g]) tot[k] = (tot[k] || 0) + out[g][k]; } if (Object.keys(out).length > 1) riga('**tutti**', tot);
if (Object.keys(LIM).length) console.log('al limite («?», voce 910):', JSON.stringify(LIM));
