// Voce 914: il decoder tardivo intero, prima e dopo, col DX scritto e senza locatore.
//   node decoder.js <prima.exe> <dopo.exe> <cartella V/F> <parte> <parti> [secondi del passaggio] [affinita]
// Righe di prima perse o cambiate, righe a0 nuove, CPU. Casi: i V col voto >= 15 (uno su 4), V qualsiasi e F.
'use strict';
const fs = require('fs'), os = require('os'), path = require('path'), { spawnSync } = require('child_process');
const [, , E0, E1, D, P, N, SEC = '5'] = process.argv, G7 = 'C:/Users/IC8TEM/Documents/NBMODES-build/banco-795/gruppi/V1/';
const casi = { alti: [], v: [], f: [] };
for (const f of fs.readdirSync(D).filter(f => /^[VF]\d\.out$/.test(f)).sort()) for (const l of fs.readFileSync(`${D}/${f}`, 'utf8').split(/\r?\n/)) { const p = l.split('|'); if (p.length < 3) continue; const n = p[0].match(/-?\d+\.\d+/g).map(Number), [t, k, a, b] = p[2].split(' '); const c = { t, k, a, b, voto: Math.min(n[0], n[1]), hz: Math.round(n[3]), msg: p[1].replace(/[<>]/g, '').trim() }; casi[t === 'F' ? 'f' : c.voto >= 15 ? 'alti' : 'v'].push(c); }
const uno = (L, n) => L.filter((_, i) => i % Math.floor(L.length / n) === 0).slice(0, n), S = [...uno(casi.alti, 45), ...uno(casi.v, 15), ...uno(casi.f, 30)].filter((_, i) => i % +N === +P);
const RE = /^\s*\d{6}\s+-?\d+\s+-?[\d.]+\s+\d+\s+[~+]\s/, env = { ...process.env, NBM_FT8_PHASE: SEC, PATH: 'C:/Users/IC8TEM/Documents/NBMODES-build/bench-v750/dll;C:/msys64/ucrt64/bin;C:/Windows/System32;C:/Windows' };
const gira = (e, c) => { const T = fs.mkdtempSync(path.join(os.tmpdir(), 'b914-')), r = spawnSync(e, ['-8', '-p', '15', '-d', '3', '-c', c.a, '-G', '', '-x', c.b, '-f', '' + c.hz, '-r', 'C:/NBMODES-IC8TEM/share/wsjtx', '-a', T, '-t', T, `${G7}${c.k}.wav`], { cwd: T, env, encoding: 'latin1', windowsHide: true }); fs.rmSync(T, { recursive: true, force: true }); if (r.status !== 0) console.log('ERRORE', r.status, c.k, (r.stderr || '').slice(0, 200)); return (r.stdout || '').split(/\r?\n/).filter(l => RE.test(l)).map(l => l.trimEnd()); };
const o = { casi: 0, righe: 0, perse: 0, a0sicure: 0, a0limite: 0, altre: 0 };
for (const c of S) { const A = gira(E0, c), B = gira(E1, c); o.casi++; o.righe += A.length; const sB = new Set(B), sA = new Set(A), per = A.filter(l => !sB.has(l)), nu = B.filter(l => !sA.has(l)); o.perse += per.length;
  for (const l of nu) if (/\sa0\s*$/.test(l)) /\?\s*a0/.test(l) ? o.a0limite++ : o.a0sicure++; else o.altre++;
  if (per.length || nu.length || c.voto >= 15) console.log(c.t, c.k, c.voto, c.msg, '|', per.map(l => '- ' + l).join(' ') || '', nu.map(l => '+ ' + l).join(' ') || 'niente'); }
console.log(JSON.stringify(o));
