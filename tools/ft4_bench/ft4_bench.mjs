#!/usr/bin/env node
// NBMODES-IC8TEM - banco FT4 (voce 53 di docs/COMMIT-MANCANTI.md)
//
// Genera file WAV FT4 con piu' stazioni a livelli SNR_2500 noti e misura, per un
// decodificatore a riga di comando (nbmodes-decoder = jt9), le decodifiche vere,
// quelle false (messaggi non trasmessi) e il tempo.
//
// I segnali puliti vengono da ft4sim (SNR 99 => ampiezza unitaria, picco 32767);
// il rumore gaussiano e la scala sono gli stessi di lib/ft4/ft4sim.f90:
//   sig = sqrt(2*2500/6000) * 10^(snr/20), wave = 100*(sig*s + N(0,1)).
// I WAV si generano una volta sola (seme fisso) e si riusano: tutti i decodificatori
// confrontati vedono esattamente gli stessi file.
//
// Uso:
//   node ft4_bench.mjs --ft4sim <ft4sim.exe> --decoder <nbmodes-decoder.exe> --out <cartella>
//        [--files 10] [--levels -12,-14,-16,-18,-20] [--args "-5 -d 3"] [--label nome]
//        [--env NOME=valore]   (variabile d'ambiente passata al decodificatore, ripetibile)
// Stampa una tabella per livello e scrive <out>/risultati-<label>.json.

import { execFileSync, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const argv = process.argv.slice(2);
const opt = { files: 10, levels: '-12,-14,-16,-18,-20', args: '-5 -d 3', label: 'decoder', env: [] };
for (let i = 0; i < argv.length; i += 2) {
  const k = argv[i].replace(/^--/, '');
  if (k === 'env') opt.env.push(argv[i + 1]); else opt[k] = argv[i + 1];
}
if (!opt.ft4sim || !opt.decoder || !opt.out) {
  console.error('Uso: node ft4_bench.mjs --ft4sim X --decoder Y --out DIR [--files N] [--levels L] [--args A] [--label L]');
  process.exit(2);
}
const levels = opt.levels.split(',').map(Number);
const nfiles = Number(opt.files);
const out = path.resolve(opt.out);
fs.mkdirSync(path.join(out, 'clean'), { recursive: true });

// Stazioni: messaggi di tipo diverso (CQ, rapporto, R+rapporto, RR73, 73, /P, contest RU non usato)
const STATIONS = [
  { msg: 'CQ K1ABC FN42', f: 400 },
  { msg: 'IC8TEM W9XYZ EN37', f: 650 },
  { msg: 'W9XYZ IC8TEM JN70', f: 900 },
  { msg: 'K1ABC G4ABC -12', f: 1150 },
  { msg: 'G4ABC K1ABC R-09', f: 1400 },
  { msg: 'DL1XX JA1YYY RR73', f: 1650 },
  { msg: 'CQ DX VK2ZZ QF56', f: 1900 },
  { msg: 'PA3AAA EA8BB 73', f: 2150 },
  { msg: 'CQ IU8ABC/P JN70', f: 2400 },
];

function readWav(file) {
  const b = fs.readFileSync(file);
  // intestazione standard di wavhdr: 44 byte
  return new Int16Array(b.buffer.slice(b.byteOffset + 44, b.byteOffset + b.length));
}
function writeWav(file, samples) {
  const n = samples.length;
  const h = Buffer.alloc(44);
  h.write('RIFF', 0); h.writeUInt32LE(36 + 2 * n, 4); h.write('WAVE', 8);
  h.write('fmt ', 12); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(1, 22);
  h.writeUInt32LE(12000, 24); h.writeUInt32LE(24000, 28); h.writeUInt16LE(2, 32); h.writeUInt16LE(16, 34);
  h.write('data', 36); h.writeUInt32LE(2 * n, 40);
  fs.writeFileSync(file, Buffer.concat([h, Buffer.from(samples.buffer)]));
}

// Segnali puliti
const clean = [];
const sent = [];
for (const [i, st] of STATIONS.entries()) {
  const f = path.join(out, 'clean', `st${i}.wav`);
  const dir = path.join(out, 'clean', `tmp${i}`);
  if (!fs.existsSync(f)) {
    fs.mkdirSync(dir, { recursive: true });
    const o = execFileSync(opt.ft4sim, [st.msg, String(st.f), '0.0', '0', '0', '1', '99'], { cwd: dir, encoding: 'latin1' });
    fs.copyFileSync(path.join(dir, '000000_000001.wav'), f);
    fs.writeFileSync(f + '.txt', o);
  }
  const txt = fs.readFileSync(f + '.txt', 'latin1');
  const m = txt.match(/Message: (.{37})/);
  sent.push(m ? m[1].trim() : st.msg);
  clean.push(Float32Array.from(readWav(f), (v) => v / 32767));
}

// Generatore pseudo-casuale riproducibile (mulberry32) e gaussiana Box-Muller
function rng(seed) {
  let a = seed >>> 0;
  return () => { a = (a + 0x6d2b79f5) >>> 0; let t = a; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
}
function gauss(r) { let u = 0; while (u === 0) u = r(); return Math.sqrt(-2 * Math.log(u)) * Math.cos(2 * Math.PI * r()); }

const NMAX = 72576;
const bwr = 2500 / 6000;
const results = { label: opt.label, decoder: opt.decoder, args: opt.args, env: opt.env, levels: [] };
console.log(`# ${opt.label}: ${opt.decoder} ${opt.args} ${opt.env.join(' ')}`);
console.log('livello  attese  vere  (AP)  false  tempo_s');
let totT = 0, totV = 0, totF = 0, totA = 0, totP = 0;
for (const lev of levels) {
  const dir = path.join(out, `L${lev}`);
  fs.mkdirSync(dir, { recursive: true });
  let vere = 0, false_ = 0, attese = 0, tempo = 0, conAp = 0;
  const falseList = [];
  for (let k = 1; k <= nfiles; k++) {
    const name = `000000_${String(k).padStart(6, '0')}.wav`;
    const wf = path.join(dir, name);
    if (!fs.existsSync(wf)) {
      const r = rng(1000 * (lev + 100) + k);
      const w = new Float64Array(NMAX);
      const sig = Math.sqrt(2 * bwr) * Math.pow(10, 0.05 * lev);
      for (const c of clean) {
        const shift = Math.round((r() - 0.5) * 0.4 * 12000); // DT tra -0,2 e +0,2 s
        for (let i = 0; i < NMAX; i++) { const j = i - shift; if (j >= 0 && j < c.length) w[i] += sig * c[j]; }
      }
      const s = new Int16Array(NMAX);
      for (let i = 0; i < NMAX; i++) s[i] = Math.max(-32767, Math.min(32767, Math.round(100 * (w[i] + gauss(r)))));
      writeWav(wf, s);
    }
    attese += sent.length;
    const run = path.join(out, `run-${opt.label}`);
    fs.mkdirSync(run, { recursive: true });
    const env = { ...process.env };
    for (const e of opt.env) { const [a, ...b] = e.split('='); env[a] = b.join('='); }
    const t0 = process.hrtime.bigint();
    const p = spawnSync(opt.decoder, [...opt.args.split(' ').filter(Boolean), '-a', run, '-t', run, wf], { cwd: run, encoding: 'latin1', env });
    tempo += Number(process.hrtime.bigint() - t0) / 1e9;
    if (p.error || p.status === 127 || p.status === 3221225781) {
      // DLL mancanti: fermarsi subito (nel PATH servono hamlib-prefix/bin, fftw-prefix/bin, /c/msys64/ucrt64/bin)
      console.error(`decodificatore non avviato (stato ${p.status}): controllare il PATH delle DLL`);
      process.exit(3);
    }
    const got = new Set();
    const ap = new Set();
    for (const line of (p.stdout || '').split(/\r?\n/)) {
      const m = line.match(/^\s*\d{6}\s+-?\d+\s+-?[\d.]+\s+\d+\s+\+\s+(.*?)\s*$/);
      // "? a1" in fondo: decodifica a bassa fiducia / con informazione a priori (AP)
      if (m) { const t = m[1].replace(/(\s+\?)?(\s+a\d)?\s*$/, '').trim(); got.add(t); if (/\s+(\?|a\d)\s*$/.test(m[1]) || /\?\s+a\d/.test(m[1])) ap.add(t); }
    }
    for (const g of got) {
      if (sent.includes(g)) { vere++; if (ap.has(g)) conAp++; } else { false_++; falseList.push(`${name}: ${g}`); }
    }
  }
  totT += tempo; totV += vere; totP += conAp; totF += false_; totA += attese;
  results.levels.push({ livello: lev, attese, vere, conAp, false: false_, tempo_s: +tempo.toFixed(2), falseList });
  console.log(`${String(lev).padStart(7)}  ${String(attese).padStart(6)}  ${String(vere).padStart(4)}  ${String(conAp).padStart(4)}  ${String(false_).padStart(5)}  ${tempo.toFixed(2).padStart(7)}`);
  for (const f of falseList) console.log(`         falsa: ${f}`);
}
console.log(`  TOTALE  ${String(totA).padStart(6)}  ${String(totV).padStart(4)}  ${String(totP).padStart(4)}  ${String(totF).padStart(5)}  ${totT.toFixed(2).padStart(7)}`);
results.totale = { attese: totA, vere: totV, conAp: totP, false: totF, tempo_s: +totT.toFixed(2) };
fs.writeFileSync(path.join(out, `risultati-${opt.label}.json`), JSON.stringify(results, null, 2));
