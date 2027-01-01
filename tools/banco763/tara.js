// Voce 763: conta le righe di deriva.exe sui periodi simulati. node tara.js <cartella dei gruppi> <uscite...>
// Per gruppo: segnali, letti dalla 888, in più con la deriva alle soglie di sincronismo e margine date, righe non vere.
'use strict';
const fs = require('fs'), path = require('path'), [, , dir, ...usc] = process.argv, V = {}, G = {};
const norm = s => s.replace(/[<>]/g, '').replace(/\s+/g, ' ').trim();
for (const g of fs.readdirSync(dir)) { G[g] = { n: 0, l8: 0, d: [] }; for (const l of fs.readFileSync(`${dir}/${g}/verita.txt`, 'utf8').split(/\r?\n/)) { const c = l.split('|'); if (c.length < 6) continue; (V[c[0].trim()] ||= { g, m: new Set() }).m.add(norm(c[1])); G[g].n++; V[c[0].trim()].g2 ||= g; } }
const chiave = (g, f) => g + '/' + f, W = {};
for (const g of fs.readdirSync(dir)) for (const l of fs.readFileSync(`${dir}/${g}/verita.txt`, 'utf8').split(/\r?\n/)) { const c = l.split('|'); if (c.length < 6) continue; (W[chiave(g, c[0].trim())] ||= new Set()).add(norm(c[1])); }
const elenchi = usc.map(u => [u, u.replace(/ot(\d)/, 't$1')]);
for (const [u, e] of elenchi) { const F = fs.readFileSync(e, 'utf8').trim().split(/\r?\n/).map(f => f.trim()); let i = -1, k, g;
  for (const l of fs.readFileSync(u, 'utf8').split(/\r?\n/)) { if (l[0] === '#') { i++; const p = F[i].split('/'); g = p[p.length - 2]; k = chiave(g, p[p.length - 1]); continue; }
    const m = /^([8d])\s*(-?\d+)\s*(-?[\d.]+)\s*(\d+) (.{37})\s*(-?[\d.]+)\s*(-?[\d.]+)\s*(-?[\d.]+)?/.exec(l); if (!m) continue; const vera = !!W[k]?.has(norm(m[5]));
    if (m[1] === '8') { if (vera) G[g].l8++; else G[g].f8 = (G[g].f8 || 0) + 1; } else G[g].d.push({ vera, marg: +m[6], rate: +m[7], sync: +(m[8] || 0), t: norm(m[5]) }); } }
const S = [1.3, 1.4, 1.5, 1.6, 1.7], M = 9; console.log('gruppo | segnali | 888 | in più con soglia ' + S.join(' / ') + ' | non vere (margine)');
for (const g of Object.keys(G).sort()) { const x = G[g]; console.log(`${g} | ${x.n} | ${x.l8} | ${S.map(s => x.d.filter(d => d.vera && d.sync >= s && d.marg >= M).length).join(' / ')} | ${x.d.filter(d => !d.vera).map(d => `${d.marg} ${d.t}`).join('; ')}`); }
const tutte = Object.values(G).flatMap(x => x.d); console.log('margine minimo delle vere:', tutte.filter(d => d.vera).map(d => d.marg).sort((a, b) => a - b).slice(0, 12).join(' '));
