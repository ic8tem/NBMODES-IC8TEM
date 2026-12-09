// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 48): banco WAV di fine progetto. Messaggi di prova solo con nominativi e locatori
// inventati, sul modello degli esempi di WSJT-X (K1ABC, W9XYZ, EN37). Genera WAV SIMULATI (mai registrazioni
// dell'operatore) a livelli scelti, li fa decodificare ai decodificatori di NBMODES e scrive per ogni modo
// decodifiche vere, false e tempo. I WAV restano nella cartella di lavoro, FUORI dal repository.
//
// Uso (node, niente Python):
//   node tools/mshv_ms/banco_fine_progetto.js [--n 10] [--work <cartella>] [--bin <cartella>] [--msbin <cartella>]
//          [--modi ft8,ft4,msk144,fsk441] [--seme 48]
//   --bin   : programmi compilati di WSJT-X/NBMODES (ft8sim, ft4sim, msk144sim, nbmodes-decoder,
//             nbm_msk144_bench), per esempio NBMODES-build/wsjtx-tests-fix
//   --msbin : nbm_ms_gen e nbm_ms_ndecode (CMake/Mshv.cmake, bersagli fuori da «all»)
//   --work  : cartella di lavoro per WAV e uscite (predefinita: %TEMP%/nbm-banco-v48)
// Le DLL (FFTW, runtime MinGW) devono essere nel PATH: vedi docs/BENCHMARK-FINE-PROGETTO.md.
// Uscita: tabella Markdown su stdout e in <work>/risultati.md, righe grezze in <work>/<modo>/*.txt.
'use strict';
const fs = require('fs');
const path = require('path');
const os = require('os');
const { spawnSync } = require('child_process');

const arg = (name, def) => {
  const i = process.argv.indexOf('--' + name);
  return i > 0 && i + 1 < process.argv.length ? process.argv[i + 1] : def;
};
const exe = (dir, name) => path.join(dir, process.platform === 'win32' ? name + '.exe' : name);
const N = parseInt(arg('n', '10'), 10);
const BIN = arg('bin', path.resolve(__dirname, '../../../wsjtx-tests-fix'));
const MSBIN = arg('msbin', path.resolve(__dirname, '../../../bench-v24/bin'));
const WORK = arg('work', path.join(os.tmpdir(), 'nbm-banco-v48'));
const MODI = arg('modi', 'ft8,ft4,msk144,fsk441').split(',');
const SEME = parseInt(arg('seme', '48'), 10);

function run(cmd, args, cwd) {
  const t0 = process.hrtime.bigint();
  const r = spawnSync(cmd, args, { cwd, encoding: 'latin1', maxBuffer: 64 << 20, timeout: 120000 });
  const ms = Number(process.hrtime.bigint() - t0) / 1e6;
  if (r.error) throw new Error(cmd + ': ' + r.error.message);
  return { out: (r.stdout || '').replace(/\0/g, ''), rc: r.status, ms };
}
function cleanDir(d) {
  fs.rmSync(d, { recursive: true, force: true });
  fs.mkdirSync(d, { recursive: true });
}
const wavs = (d) => fs.readdirSync(d).filter((f) => /\.wav$/i.test(f)).sort();

// righe di decodifica in formato WSJT-X: «hhmmss snr dt freq marca messaggio»
const WSJT_RE = /^\s*\d{4,6}\s+-?\d+\s+-?[\d.]+\s+\d+\s+\S\s+(.*\S)\s*$/;
function wsjtMessages(out) {
  const m = [];
  for (const l of out.split(/\r?\n/)) {
    const x = WSJT_RE.exec(l);
    // via i segni in coda (a1..a7 di AP, «?» di bassa fiducia): il messaggio resta quello decodificato
    if (x) m.push(x[1].replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|\?))+$/, ''));
  }
  return m;
}
// righe di nbm_ms_ndecode: «file<TAB>hhmmss | ... | testo | ...»; il testo e' il 7o campo in MSK144,
// il 7o anche in FSK441 (campi: ora, t, durata, dB, rpt, df, testo, freq)
function mshvMessages(out) {
  const m = [];
  for (const l of out.split(/\r?\n/)) {
    const t = l.split('\t');
    if (t.length < 2 || t[1] === '#') continue;
    const f = t[1].split(' | ');
    if (f.length >= 7) m.push(f[6].replace(/\s+/g, ' ').trim());
  }
  return m;
}
// FSK441 non ha controllo d'errore: riga vera se contiene un nominativo del messaggio mandato
const isCall = (w) => w.length >= 4 && /\d/.test(w) && /[A-Z]/.test(w);
function fskTrue(text, sent) {
  return sent.split(' ').filter(isCall).some((c) => text.includes(c));
}

// conteggio per un livello: file presi (almeno una riga vera), righe false distinte, tempo medio
function score(perFile, sent, judge) {
  let presi = 0, false_ = 0, ms = 0;
  for (const p of perFile) {
    const msgs = [...new Set(p.msgs)];
    if (sent && msgs.some((m) => judge(m, sent))) presi++;
    false_ += msgs.filter((m) => !sent || !judge(m, sent)).length;
    ms += p.ms;
  }
  return { presi, false: false_, ms: perFile.length ? ms / perFile.length : 0, n: perFile.length };
}
const exact = (m, s) => m === s;

const results = [];   // { modo, livello, decoder, presi, n, false, ms }

// ---- FT8 / FT4: ftXsim -> nbmodes-decoder (-8 / -5, profondita' 3) ----
function ftx(modo, sim, flag, period, livelli, messaggi) {
  const base = path.join(WORK, modo);
  livelli.forEach((snr, k) => {
    const d = path.join(base, 'snr' + snr);
    cleanDir(d);
    const sent = snr <= -40 ? null : messaggi[k % messaggi.length];
    run(exe(BIN, sim), [sent || messaggi[0], '1500', '0', '0', '0', String(N), String(snr)], d);
    const tmp = path.join(d, 'tmp');
    fs.mkdirSync(tmp);
    const perFile = [];
    let raw = '';
    for (const f of wavs(d)) {
      const r = run(exe(BIN, 'nbmodes-decoder'), [flag, '-p', period, '-d', '3', '-q', '-t', tmp, '-a', tmp, f], d);
      perFile.push({ msgs: wsjtMessages(r.out), ms: r.ms });
      raw += f + '\n' + r.out;
    }
    fs.writeFileSync(path.join(base, 'snr' + snr + '.txt'), raw);
    results.push({ modo, livello: snr <= -40 ? 'solo rumore' : snr + ' dB', decoder: 'nbmodes-decoder ' + flag + ' -d 3',
      ...score(perFile, sent, exact) });
    process.stderr.write(modo + ' ' + snr + ' fatto\n');
  });
}

// ---- MSK144: msk144sim (ping da 0,12 s) -> tre decodificatori sugli stessi WAV ----
function msk144(livelli) {
  const base = path.join(WORK, 'msk144');
  const sent = 'K1ABC W9XYZ EN37';
  for (const snr of livelli) {
    const d = path.join(base, 'snr' + snr);
    cleanDir(d);
    const noise = snr <= -40;
    run(exe(BIN, 'msk144sim'), [sent, '15', '1500', '0.12', String(snr), String(N)], d);
    const tmp = path.join(d, 'tmp');
    fs.mkdirSync(tmp);
    const files = wavs(d);
    const rows = { std: [], cl: [], mshv: [] };
    let raw = '';
    for (const f of files) {
      let r = run(exe(BIN, 'nbmodes-decoder'), ['-k', '-p', '15', '-d', '3', '-q', '-t', tmp, '-a', tmp, f], d);
      rows.std.push({ msgs: wsjtMessages(r.out), ms: r.ms }); raw += '== std ' + f + '\n' + r.out;
      r = run(exe(BIN, 'nbm_msk144_bench'), [f, '1', '1'], d);
      rows.cl.push({ msgs: wsjtMessages(r.out), ms: r.ms }); raw += '== pulizia ' + f + '\n' + r.out;
      r = run(exe(MSBIN, 'nbm_ms_ndecode'), ['0', f], d);
      rows.mshv.push({ msgs: mshvMessages(r.out), ms: r.ms }); raw += '== mshv ' + f + '\n' + r.out;
    }
    fs.writeFileSync(path.join(base, 'snr' + snr + '.txt'), raw);
    const liv = noise ? 'solo rumore' : snr + ' dB, ping 0,12 s';
    const s = noise ? null : sent;
    results.push({ modo: 'MSK144', livello: liv, decoder: 'nbmodes-decoder -k (mskrtd WSJT-X)', ...score(rows.std, s, exact) });
    results.push({ modo: 'MSK144', livello: liv, decoder: 'nbm_msk144_bench ZAP+NB2 (pulizia NBMODES)', ...score(rows.cl, s, exact) });
    results.push({ modo: 'MSK144', livello: liv, decoder: 'nbm_ms_ndecode 0 (DecoderMs MSHV)', ...score(rows.mshv, s, exact) });
    process.stderr.write('msk144 ' + snr + ' fatto\n');
  }
}

// ---- FSK441: nbm_ms_gen (generatore TX di MSHV, 1-3 meteore) -> nbm_ms_ndecode 2 ----
function fsk441(ampiezze) {
  const base = path.join(WORK, 'fsk441');
  const MSG = ['K1ABC W9XYZ 26', 'CQ K2DEF FN42', 'W9XYZ K1ABC R27', 'KA1ABC WA9XYZ 37'];
  for (const a of ampiezze) {
    const d = path.join(base, 'amp' + a);
    cleanDir(d);
    const sent = {};
    for (let s = 1; s <= N; s++) {
      const f = 'a' + a + '_s' + String(s).padStart(3, '0') + '.wav';
      const msg = MSG[s % MSG.length];
      run(exe(MSBIN, 'nbm_ms_gen'), ['2', msg, String(a), String(SEME * 1000 + s * 31 + a), f, '0'], d);
      sent[f] = a > 0 ? msg : null;
    }
    const perFile = [];
    let raw = '';
    for (const f of wavs(d)) {
      const r = run(exe(MSBIN, 'nbm_ms_ndecode'), ['2', f], d);
      perFile.push({ f, msgs: mshvMessages(r.out), ms: r.ms });
      raw += r.out;
    }
    fs.writeFileSync(path.join(base, 'amp' + a + '.txt'), raw);
    // ogni file ha il suo messaggio: punteggio file per file
    let presi = 0, fals = 0, ms = 0;
    for (const p of perFile) {
      const m = [...new Set(p.msgs)], s = sent[p.f];
      if (s && m.some((x) => fskTrue(x, s))) presi++;
      fals += m.filter((x) => !s || !fskTrue(x, s)).length;
      ms += p.ms;
    }
    results.push({ modo: 'FSK441', livello: a > 0 ? 'ampiezza ' + a + ' (rumore 300)' : 'solo rumore',
      decoder: 'nbm_ms_ndecode 2 (DecoderMs MSHV)', presi, n: perFile.length, false: fals, ms: ms / perFile.length });
    process.stderr.write('fsk441 ' + a + ' fatto\n');
  }
}

fs.mkdirSync(WORK, { recursive: true });
const t0 = Date.now();
if (MODI.includes('ft8')) ftx('ft8', 'ft8sim', '-8', '15', [-12, -16, -19, -21, -23, -60],
  ['K1ABC W9XYZ EN37', 'CQ K2DEF FN42', 'K1ABC W9XYZ -15', 'W9XYZ K1ABC R-21', 'KA1ABC WA9XYZ RR73']);
if (MODI.includes('ft4')) ftx('ft4', 'ft4sim', '-5', '7.5', [-10, -13, -15, -17, -19, -60],
  ['CQ W9XYZ EN37', 'K1ABC W9XYZ -12', 'W9XYZ K1ABC R-15', 'KA1ABC WA9XYZ RR73', 'CQ K2DEF FN42']);
if (MODI.includes('msk144')) msk144([-6, -4, -2, 0, 2, -60]);
if (MODI.includes('fsk441')) fsk441([300, 600, 1000, 3000, 0]);

const fmt = (x) => x.toFixed(0);
let md = '| Modo | Livello | Decodificatore | Vere (file presi) | False | ms per file |\n|---|---|---|---|---|---|\n';
for (const r of results) {
  const vere = r.livello === 'solo rumore' ? '—' : r.presi + '/' + r.n;
  md += `| ${r.modo.toUpperCase()} | ${r.livello} | ${r.decoder} | ${vere} | ${r.false} | ${fmt(r.ms)} |\n`;
}
md += `\nN = ${N} WAV per livello, seme ${SEME}, durata totale ${((Date.now() - t0) / 1000).toFixed(0)} s.\n`;
fs.writeFileSync(path.join(WORK, 'risultati.md'), md);
fs.writeFileSync(path.join(WORK, 'risultati.json'), JSON.stringify(results, null, 1));
process.stdout.write(md);
