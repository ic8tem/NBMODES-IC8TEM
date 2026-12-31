// Banco veloce del passaggio a fase seguita: node passo.js <exe> <wav|res> <gruppi> <n> [salta] [-v]   (variabili FP_* passate al programma)
// wav: segnali simulati singoli, audio grezzo; confronto con le righe della beta8 se ci sono (righe/tardi). res: residui salvati.
'use strict';
const fs = require('fs'), os = require('os'), path = require('path'), { spawn } = require('child_process'), B = 'C:/Users/IC8TEM/Documents/NBMODES-build/', sh = 'C:/NBMODES-IC8TEM/share/wsjtx/';
const vb = process.argv.includes('-v'), [, , exe, tipo, GG, N = 1000, S = 0] = process.argv.filter(x => x !== '-v'), V = JSON.parse(fs.readFileSync(B + 'bench-v750/verita.json', 'utf8')), LAV = 3;
const env = { ...process.env, OMP_NUM_THREADS: '1', PATH: [B + 'bench-v750/dll', 'C:/msys64/ucrt64/bin', process.env.PATH].join(';') };
const norm = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '').trim();
const noti = new Set(fs.readFileSync(sh + 'ALLCALL7.TXT', 'latin1').split(/\r?\n/).map(l => l.replace(/[,\s]/g, ''))); for (const l of fs.readFileSync(sh + 'CALL3.TXT', 'latin1').split(/\r?\n/)) noti.add(l.split(',')[0].trim()); noti.delete('');
const isC = w => /^[A-Z0-9]{1,3}\/?[A-Z0-9]*\d[A-Z0-9/]*$/.test(w) && /[A-Z]/.test(w) && !/^[A-R]{2}\d\d$/.test(w) && !/^R?[+-]\d+$/.test(w), calls = m => m.replace(/;/g, '').split(' ').filter(isC), base = c => c.split('/').sort((a, b) => b.length - a.length)[0];
const RE = /^\s*(?:\d{6}\s+)?(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*\S)\s*$/;
const pre = (n, g) => { const f = `${B}banco-888/righe/${n}/${g}.jsonl`, M = new Map(); if (fs.existsSync(f)) for (const l of fs.readFileSync(f, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { let j; try { j = JSON.parse(l); } catch { continue; } M.set(path.basename(j.f, '.wav'), new Set([].concat(j.out || []).map(o => RE.exec(o)).filter(Boolean).map(m => norm(m[4])))); } return M; };
const altri = g => { const M = new Map(), u = new Map(); for (const n of ['D3G-1', 'WSM-1', 'WSD-1', 'ARIA']) { const f = `${B}banco-795/gruppi/righe/${n}/${g}.jsonl`; if (!fs.existsSync(f)) continue; for (const l of fs.readFileSync(f, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { const j = JSON.parse(l), k = path.basename(j.f, '.wav'); if (!M.has(k)) M.set(k, new Set()); for (const x of j.righe) { const m = norm(x.msg); M.get(k).add(m); if (n === 'D3G-1') continue; const c = calls(m).pop(); if (c) { if (!u.has(c)) u.set(c, []); u.get(c).push([T(k), x.hz]); } } } } return [M, u]; };
const T = k => { const h = k.slice(-6); return +h.slice(0, 2) * 3600 + +h.slice(2, 4) * 60 + +h.slice(4); };
(async () => {
  const tot = {}; console.log('gruppo     | n | base | nuove vere | vicine | dubbie/false | scartate (vere) | s a periodo | provati');
  for (const g of GG.split(',')) {
    const d = tipo === 'wav' ? `${B}bench-v750/wav/${g}` : `${B}banco-888/res/${g}`, F = fs.readdirSync(d).filter(f => /\.(wav|res)$/.test(f)).sort().slice(+S, +S + +N), P = [];
    for (let k = 0; k < LAV; k++) { const l = path.join(os.tmpdir(), `p888-${process.pid}-${k}.txt`); fs.writeFileSync(l, F.filter((_, i) => i % LAV === k).map(f => `${d}/${f}`).join('\n') + '\n');
      P.push(new Promise(r => { const c = spawn(exe, [l], { env, windowsHide: true }); let o = ''; c.stdout.on('data', x => o += x); c.stderr.on('data', x => o += x); c.on('close', s => { fs.unlinkSync(l); if (s) console.log('ERRORE', s, o.slice(-400)); r(o); }); })); }
    const o = (await Promise.all(P)).join('\n').split(/\r?\n/), pr = pre('princ', g), ta = pre('tardi', g), [al, ud] = /^20m/.test(g) ? altri(g) : [new Map(), new Map()];
    const r = { n: 0, base: 0, v: 0, vic: 0, f: 0, sc: 0, scv: 0, s: 0, p: 0 }; let k = '', gia = new Set(), ver = null;
    for (const l of o) { let m = /^#(\S+)\.(?:wav|res)\s+([\d.]+)\s+(\d+)\s+(\d+)/.exec(l); if (m) { k = m[1]; r.n++; r.s += +m[2]; r.p += +m[4]; gia = new Set([...(pr.get(k) || []), ...(ta.get(k) || [])]); const sg = V[`${g}/${k}.wav`]?.sig; ver = sg ? new Set(sg.map(x => x.m)) : null; r.base += ver ? [...gia].filter(x => ver.has(x)).length : gia.size; continue; }
      m = /^\s*(-?\d+)\s*(-?[\d.]+)\s+(\d+) (.{37})(.*)$/.exec(l); if (!m) continue; const t = norm(m[4]); if (gia.has(t)) continue; const se = new Set([...gia].flatMap(calls)), c = calls(t), ok = ver ? ver.has(t) : al.get(k)?.has(t);
      const passa = !t.includes('...') && c.length && c.every(x => noti.has(x) || noti.has(base(x)) || se.has(x) || se.has(base(x))); const vic = !ver && (ud.get(c[c.length - 1]) || []).some(z => Math.abs(z[1] - +m[3]) <= 10 && Math.abs(z[0] - T(k)) <= 600);
      const cl = ok ? 'VERA' : vic ? 'vicina' : 'FALSA?'; if (!passa) { r.sc++; if (ok) r.scv++; } else if (ok) r.v++; else if (vic) r.vic++; else r.f++; gia.add(t); if (vb) console.log(k, m[1], m[3], t.padEnd(24), m[5], cl, passa ? '' : 'scartata'); }
    console.log(`${g.padEnd(12)} | ${r.n} | ${r.base} | ${r.v} | ${r.vic} | ${r.f} | ${r.sc} (${r.scv}) | ${(r.s / r.n).toFixed(2)} | ${(r.p / r.n).toFixed(0)}`); for (const x in r) tot[x] = (tot[x] || 0) + r[x]; }
  console.log(`TUTTI        | ${tot.n} | ${tot.base} | ${tot.v} | ${tot.vic} | ${tot.f} | ${tot.sc} (${tot.scv}) | ${(tot.s / tot.n).toFixed(2)} | ${(tot.p / tot.n).toFixed(0)}`);
})();
