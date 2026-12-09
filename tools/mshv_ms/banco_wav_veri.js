// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 48): banco sui WAV VERI dell'operatore. I WAV e l'ALL.TXT si leggono soltanto;
// i risultati vanno nella cartella di lavoro, FUORI dal repository (contengono nominativi di altri).
// Sui WAV veri non si sa che cosa e' stato trasmesso: si confronta la decodifica di oggi con quella registrata
// in aria nell'ALL.TXT (stesso periodo) e si segnano i messaggi che non hanno forma di messaggio standard.
//
// Uso: node tools/mshv_ms/banco_wav_veri.js --dir <cartella save> [--all <ALL.TXT>] [--max 150] [--modo MSK144]
//          [--work <cartella>] [--bin <cartella>] [--msbin <cartella>]
//   Il modo di ogni WAV viene dal blocco INFO scritto da NBMODES («Mode=FT8; Freq=...»); --modo lo impone ai
//   WAV che non lo hanno (ritagli). --max: al massimo tanti WAV per modo, presi a passo regolare in ordine di nome.
'use strict';
const fs = require('fs');
const path = require('path');
const os = require('os');
const { spawnSync } = require('child_process');

const arg = (n, d) => { const i = process.argv.indexOf('--' + n); return i > 0 ? process.argv[i + 1] : d; };
const exe = (dir, name) => path.join(dir, process.platform === 'win32' ? name + '.exe' : name);
const DIR = arg('dir');
const ALL = arg('all');
const MAX = parseInt(arg('max', '150'), 10);
const MAXM = {}; // --max-FT8 300 ecc.: limite per un modo solo
for (let i = 2; i < process.argv.length; i++) { const x = /^--max-(.+)$/.exec(process.argv[i]); if (x) MAXM[x[1]] = +process.argv[i + 1]; }
const FORCE = arg('modo');
const BIN = arg('bin', path.resolve(__dirname, '../../../wsjtx-tests-fix'));
const MSBIN = arg('msbin', path.resolve(__dirname, '../../../bench-v24/bin'));
const WORK = arg('work', path.join(os.tmpdir(), 'nbm-banco-v48-veri'));
if (!DIR) { console.error('manca --dir'); process.exit(2); }

function run(cmd, args, cwd) {
  const t0 = process.hrtime.bigint();
  const r = spawnSync(cmd, args, { cwd, encoding: 'latin1', maxBuffer: 64 << 20, timeout: 180000 });
  if (r.error) throw new Error(cmd + ': ' + r.error.message);
  return { out: (r.stdout || '').replace(/\0/g, ''), ms: Number(process.hrtime.bigint() - t0) / 1e6 };
}
// i nominativi in hash (<...> senza tabella, <K1ABC/MM> con la tabella dell'aria) contano come uguali
// (segni in coda: a1..a7 e «?» di WSJT-X, «^», «*», «.», «#» di JTDX)
const norm = (s) => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|[?^*.#]+))+$/, '').replace(/<[^>]*>/g, '<H>');
const WSJT_RE = /^\s*\d{4,6}\s+-?\d+\s+-?[\d.]+\s+\d+\s+\S\s+(.*\S)\s*$/;
const wsjt = (out) => out.split(/\r?\n/).map((l) => WSJT_RE.exec(l)).filter(Boolean).map((x) => norm(x[1]));
const mshv = (out) => out.split(/\r?\n/).map((l) => l.split('\t')).filter((t) => t.length > 1 && t[1] !== '#')
  .map((t) => t[1].split(' | ')).filter((f) => f.length >= 7).map((f) => norm(f[6]));

// forma di un messaggio standard a 77 bit: ogni parola e' nominativo, locatore, rapporto o parola chiave
const CALL = /^(<[^>]+>|[A-Z0-9]{1,4}\/)?[A-Z0-9]{0,3}[0-9][A-Z0-9]*[A-Z](\/[A-Z0-9]{1,4})?$|^<[^>]+>$/;
const TOKEN = (w) => CALL.test(w) || /^[A-R]{2}[0-9]{2}([A-X]{2})?$/.test(w) || /^R?[+-]\d{2}$/.test(w) ||
  /^(CQ|DE|QRZ|RR73;?|RRR|73|R|DX|TEST|POTA|SOTA|FD|WW|[A-Z]{2,4}|\d{3})$/.test(w);
const plausible = (m) => m.split(' ').every(TOKEN);

// ---- WAV per modo ----
function modeOf(f) {
  if (FORCE) return FORCE;
  const fd = fs.openSync(f, 'r');
  const st = fs.fstatSync(fd);
  const n = Math.min(800, st.size);
  const b = Buffer.alloc(n);
  fs.readSync(fd, b, 0, n, st.size - n);
  fs.closeSync(fd);
  const m = /Mode=([A-Za-z0-9-]+)/.exec(b.toString('latin1'));
  return m ? m[1] : null;
}
const files = fs.readdirSync(DIR).filter((f) => /\.wav$/i.test(f)).sort();
const byMode = {};
for (const f of files) {
  const m = modeOf(path.join(DIR, f));
  if (m) (byMode[m] = byMode[m] || []).push(f);
}
const pick = (a, k) => a.length <= k ? a : Array.from({ length: k }, (_, i) => a[Math.floor(i * a.length / k)]);

// ---- ALL.TXT: righe Rx per modo, indicizzate per periodo ----
const stamp = (s) => { // «yymmdd_hhmmss» (o «yyyymmdd_hhmmss» di JTDX) -> secondi
  const x = /^(\d{2})(\d{2})(\d{2})_(\d{2})(\d{2})(\d{2})/.exec(/^\d{8}_/.test(s) ? s.slice(2) : s);
  return x ? Date.UTC(2000 + +x[1], +x[2] - 1, +x[3], +x[4], +x[5], +x[6]) / 1000 : NaN;
};
// --all accetta piu' file separati da virgola; formati: WSJT-X/NBMODES («yymmdd_hhmmss freq Rx MODO snr dt f msg»)
// e JTDX («yyyymmdd_hhmmss snr dt f ~ msg», ~ = FT8, + = FT4)
const live = [];
for (const a of ALL ? ALL.split(',') : []) {
  for (const l of fs.readFileSync(a, 'latin1').split(/\r?\n/)) {
    let x = /^(\d{6}_\d{6})\s+\S+\s+Rx\s+(\S+)\s+-?\d+\s+-?[\d.]+\s+\d+\s+(.*\S)\s*$/.exec(l);
    if (x) { live.push({ t: stamp(x[1]), mode: x[2], msg: norm(x[3]) }); continue; }
    x = /^(\d{8}_\d{6})\s+-?\d+\s+-?[\d.]+\s+\d+\s+([~+])\s+(.*\S)\s*$/.exec(l);
    if (x) live.push({ t: stamp(x[1]), mode: x[2] === '~' ? 'FT8' : 'FT4', msg: norm(x[3]) });
  }
}
function liveMsgs(mode, f, len) {
  // FT4: il nome del WAV arrotonda in su l'inizio del periodo (081523 per 08:15:22,5), l'ALL.TXT tronca (081522)
  const t0 = stamp(f) - (mode === 'FT4' ? 1 : 0);
  return new Set(live.filter((r) => r.mode === mode && r.t >= t0 && r.t < t0 + len).map((r) => r.msg));
}

fs.mkdirSync(WORK, { recursive: true });
const tmp = path.join(WORK, 'tmp');
fs.mkdirSync(tmp, { recursive: true });
const DEC = {
  FT8: [['nbmodes-decoder -8 -d 3', (f) => wsjt(run(exe(BIN, 'nbmodes-decoder'), ['-8', '-p', '15', '-d', '3', '-q', '-t', tmp, '-a', tmp, path.join(DIR, f)], tmp).out)]],
  FT4: [['nbmodes-decoder -5 -d 3', (f) => wsjt(run(exe(BIN, 'nbmodes-decoder'), ['-5', '-p', '7.5', '-d', '3', '-q', '-t', tmp, '-a', tmp, path.join(DIR, f)], tmp).out)]],
  MSK144: [
    ['nbmodes-decoder -k (mskrtd WSJT-X)', (f) => wsjt(run(exe(BIN, 'nbmodes-decoder'), ['-k', '-p', '15', '-d', '3', '-q', '-t', tmp, '-a', tmp, path.join(DIR, f)], tmp).out)],
    ['nbm_msk144_bench ZAP+NB2', (f) => wsjt(run(exe(BIN, 'nbm_msk144_bench'), [path.join(DIR, f), '1', '1'], tmp).out)],
    ['nbm_ms_ndecode 0 (MSHV)', (f) => mshv(run(exe(MSBIN, 'nbm_ms_ndecode'), ['0', path.join(DIR, f)], tmp).out)]],
  FSK441: [['nbm_ms_ndecode 2 (MSHV)', (f) => mshv(run(exe(MSBIN, 'nbm_ms_ndecode'), ['2', path.join(DIR, f)], tmp).out)]],
};
const LEN = { FT8: 15, FT4: 7.5, MSK144: 15, FSK441: 30 };

const rows = [];
const detail = [];
const t00 = Date.now();
const NL = '\n', TAB = '\t';
// tabella riscritta dopo ogni decodificatore: un'interruzione non fa perdere quanto gia' fatto
function save(final) {
  let md = '| Modo | WAV (provati/tutti) | Decodificatore | Decodifiche | Anche in aria | Solo banco | Solo in aria | Forma non standard | ms per WAV |' + NL +
    '|---|---|---|---|---|---|---|---|---|' + NL;
  for (const r of rows) {
    if (r.skip) { md += `| ${r.mode} | 0/${r.n} | ${r.skip} | | | | | | |` + NL; continue; }
    md += `| ${r.mode} | ${r.sel}/${r.n} | ${r.name} | ${r.tot} | ${r.both} | ${r.onlyBench} | ${r.onlyLive} | ${r.susp} | ${r.ms.toFixed(0)} |` + NL;
  }
  md += NL + `Cartella: ${DIR}; ALL.TXT: ${ALL || '(nessuno)'}; durata ${((Date.now() - t00) / 1000).toFixed(0)} s${final ? '' : ' (in corso)'}.` + NL;
  fs.writeFileSync(path.join(WORK, 'risultati-veri.md'), md);
  fs.writeFileSync(path.join(WORK, 'dettaglio-veri.tsv'), detail.join(NL) + NL);
  return md;
}
const note = (...a) => detail.push(a.join(TAB));
for (const mode of Object.keys(byMode).sort()) {
  if (!DEC[mode]) { rows.push({ mode, n: byMode[mode].length, skip: '(nessun decodificatore nel banco)' }); continue; }
  const sel = pick(byMode[mode], MAXM[mode] || MAX);
  for (const [name, fn] of DEC[mode]) {
    let tot = 0, both = 0, onlyBench = 0, onlyLive = 0, susp = 0, ms = 0, withLive = 0;
    try {
      for (const f of sel) {
        const t0 = Date.now();
        const got = new Set(fn(f));
        ms += Date.now() - t0;
        const lv = liveMsgs(mode, f, LEN[mode]);
        if (lv.size) withLive++;
        tot += got.size;
        for (const m of got) {
          if (!plausible(m)) { susp++; note(mode, name, f, 'SOSPETTA', m); }
          if (lv.has(m)) both++; else if (ALL) { onlyBench++; note(mode, name, f, 'SOLO BANCO', m); }
        }
        for (const m of lv) if (!got.has(m)) { onlyLive++; note(mode, name, f, 'SOLO IN ARIA', m); }
      }
    } catch (e) {   // programma mancante o fallito: la riga lo dice, gli altri decodificatori vanno avanti
      rows.push({ mode, n: byMode[mode].length, skip: name + ': ' + e.message.split(NL)[0] });
      process.stderr.write(`${mode} ${name}: SALTATO (${e.message})` + NL);
      save(false);
      continue;
    }
    rows.push({ mode, name, n: byMode[mode].length, sel: sel.length, withLive, tot, both, onlyBench, onlyLive, susp,
      ms: ms / sel.length });
    process.stderr.write(`${mode} ${name}: ${sel.length} WAV fatti` + NL);
    save(false);
  }
}
process.stdout.write(save(true));
