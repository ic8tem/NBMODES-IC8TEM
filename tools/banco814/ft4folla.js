// Voce 814: bande FT4 affollate nuove (seme diverso dalla 750), con parte dei segnali in ritardo.
//   node ft4folla.js <ft4sim.exe> <PATH dll> <ALLCALL7.TXT> <cartella wav> <verita uscita> [periodi 120] [seme] [gruppo]
'use strict';
const fs = require('fs'), os = require('os'), { spawnSync } = require('child_process'), [, , SIM, DLL, AC, W, VF, NP = '120'] = process.argv, G = process.argv[9] || 'ft4-folla814', NS = 90000;
let s = +(process.argv[8] || 814814); const U = () => { s = (s + 0x6D2B79F5) >>> 0; let t = s; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const R = (a, b) => a + (b - a) * U(), P = a => a[Math.floor(U() * a.length)], N = () => Math.sqrt(-2 * Math.log(1 - U())) * Math.cos(2 * Math.PI * U());
const C = fs.readFileSync(AC, 'latin1').split(/\r?\n/).filter(l => !/^\/\//.test(l)).map(l => l.replace(/[,\s]/g, '')).filter(c => /^([A-PR-Z]{1,2}|[A-Z]\d|\d[A-Z])\d[A-Z]{1,3}$/.test(c) && !/^(3DA|3X|E5|CQ)/.test(c));
const loc = () => String.fromCharCode(65 + Math.floor(U() * 18), 65 + Math.floor(U() * 18)) + Math.floor(U() * 10) + Math.floor(U() * 10), rep = () => { const r = -20 + Math.floor(U() * 25); return (r < 0 ? '-' : '+') + String(Math.abs(r)).padStart(2, '0'); };
const msg = () => { const a = P(C), b = P(C), x = U(); return x < .35 ? `CQ ${a} ${loc()}` : x < .5 ? `${a} ${b} ${loc()}` : x < .65 ? `${a} ${b} ${rep()}` : x < .8 ? `${a} ${b} R${rep()}` : x < .9 ? `${a} ${b} RR73` : `${a} ${b} 73`; };
const T = fs.mkdtempSync(os.tmpdir() + '/b814f-'), V = {}; fs.mkdirSync(`${W}/${G}`, { recursive: true });
for (let k = 0; k < +NP; k++) { const y = new Float64Array(NS), sig = [], gia = new Set(), fade = k % 2, n = [12, 20, 28][k % 3];
  while (sig.length < n) { const m = msg(); if (gia.has(m) || /RR73$/.test(m.split(' ')[2]) && m.startsWith('CQ')) continue; gia.add(m); const f = R(210, 2900), snr = R(-20, 6), tardi = U() < .1, dt = tardi ? R(1.02, 1.4) : Math.max(-.45, Math.min(.8, .25 * N()));
    const c = spawnSync(SIM, [m, f.toFixed(1), dt.toFixed(3), fade ? '.5' : '0', fade ? '1' : '0', '1', '99'], { cwd: T, env: { ...process.env, PATH: DLL + ';' + process.env.PATH }, windowsHide: true, encoding: 'latin1' });
    if (c.status || !c.stdout.includes(m + ' ')) continue; const b = fs.readFileSync(T + '/000000_000001.wav').subarray(44); let e = 0; const x = []; for (let i = 0; i + 1 < b.length; i += 2) { const v = b.readInt16LE(i); x.push(v); e += v * v; }
    const w = 100 * Math.sqrt(2500 / 6000 * 10 ** (snr / 10) / (e / (Math.min(105 * 576, x.length - (dt + .5) * 12000 + 576)))); x.forEach((v, i) => { if (i < NS) y[i] += w * v; }); sig.push({ m, f: Math.round(f), snr: +snr.toFixed(1), dt: +dt.toFixed(2), tardi }); }
  const o = Buffer.alloc(44 + 2 * NS); o.write('RIFF', 0); o.writeUInt32LE(36 + 2 * NS, 4); o.write('WAVEfmt ', 8); o.writeUInt32LE(16, 16); o.writeUInt16LE(1, 20); o.writeUInt16LE(1, 22); o.writeUInt32LE(12000, 24); o.writeUInt32LE(24000, 28); o.writeUInt16LE(2, 32); o.writeUInt16LE(16, 34); o.write('data', 36); o.writeUInt32LE(2 * NS, 40);
  for (let i = 0; i < NS; i++) o.writeInt16LE(Math.max(-32768, Math.min(32767, Math.round(y[i] + 100 * N()))), 44 + 2 * i);
  const t = k * 8, z = v => String(Math.floor(v)).padStart(2, '0'), nome = `261229_${z(t / 3600)}${z(t / 60 % 60)}${z(t % 60)}.wav`; fs.writeFileSync(`${W}/${G}/${nome}`, o); V[`${G}/${nome}`] = { g: G, fade, sig }; }
fs.rmSync(T, { recursive: true, force: true }); fs.writeFileSync(VF, JSON.stringify(V)); console.log(Object.keys(V).length, 'periodi', Object.values(V).reduce((a, v) => a + v.sig.length, 0), 'segnali');
