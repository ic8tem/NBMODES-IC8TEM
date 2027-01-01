// Voce 763: quanti segnali simulati (sim.f90) legge un decoder.
//   node conta.js <decoder.exe> <cartella gruppo> [VAR=valore ...] [-righe <file>] [-prio Normal]   (di serie BelowNormal)
// La lettura la fa tools/banco888/giro.ps1 -Modo tardiva: un processo per WAV, tre insieme, cartelle -a/-t proprie.
'use strict';
const fs = require('fs'), os = require('os'), path = require('path'), { spawnSync } = require('child_process');
const arg = process.argv.slice(2), opz = n => { const i = arg.indexOf(n); if (i < 0) return ''; const v = arg.splice(i, 2)[1]; return v || uso(); };
const uso = () => { console.error('uso: node conta.js <decoder.exe> <cartella gruppo> [VAR=valore ...] [-righe <file>] [-prio Normal]'); process.exit(2); };
const salva = opz('-righe'), prio = opz('-prio') || 'BelowNormal';
const [exe, dir, ...env] = arg;
if (!exe || !dir || env.some(e => !/^\w+=[^;]*$/.test(e))) uso();
const G = path.resolve(dir), g = path.basename(G), tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'b763-'));
if (/^(20m|ft4)|,/.test(g)) { console.error('nome del gruppo non adatto a giro.ps1: ' + g); process.exit(2); }
const vere = new Map(); let nv = 0;                 // file -> messaggi veri
for (const l of fs.readFileSync(path.join(G, 'verita.txt'), 'utf8').split(/\r?\n/)) { const [f, m] = l.split('|'); if (!m) continue; if (!vere.has(f)) vere.set(f, new Set()); vere.get(f).add(m); nv++; }
const P = ['-NoProfile', '-File', path.join(__dirname, '../banco888/giro.ps1'), '-Exe', path.resolve(exe), '-Nome', 'x', '-Gruppi', g, '-Wav', path.dirname(G), '-Uscite', tmp, '-Prio', prio];
if (env.length) P.push('-Env', env.join(';'));
const r = spawnSync('pwsh', P, { encoding: 'utf8', windowsHide: true }), J = path.join(tmp, 'x', g + '.jsonl');
const J1 = fs.existsSync(J) ? fs.readFileSync(J, 'utf8').split(/\r?\n/).filter(Boolean).map(l => JSON.parse(l)).sort((a, b) => a.f < b.f ? -1 : 1) : [];
fs.rmSync(tmp, { recursive: true, force: true });
const nw = fs.readdirSync(G).filter(f => /\.wav$/i.test(f)).length;
if (r.status || J1.length !== nw) { console.error(`letti ${J1.length} WAV su ${nw}\n${r.stdout || ''}${r.stderr || ''}${r.error || ''}`); process.exit(1); }
const RE = /^\s*\d{6}\s+-?\d+\s+-?[\d.]+\s+\d+\s+[~+]\s+(.*\S)\s*$/, SIG = /\s+(a\d+ d|a\d+|d|\?)$/;
let ok = 0, d = 0, dOk = 0, cpu = 0, err = 0; const falsi = [], righe = [];
for (const j of J1) {
  const f = path.basename(j.f), V = vere.get(f) || new Set(), visti = new Set(); cpu += j.cpu; if (j.rc) { err++; console.log(`errore ${f}: rc ${j.rc} ${j.err}`); }
  for (const o of [].concat(j.out || [])) {
    const m = RE.exec(o); if (!m) continue; righe.push(f + '|' + o.trimEnd());
    let t = m[1], s = '', x; while ((x = SIG.exec(t))) { s = x[1] + ' ' + s; t = t.slice(0, x.index); } t = t.replace(/[<>]/g, '').replace(/\s+/g, ' ').trim();
    if (visti.has(t)) continue; visti.add(t);
    const giusto = V.has(t), dd = /\bd\b/.test(s); if (dd) d++; if (giusto) { ok++; if (dd) dOk++; } else falsi.push(f + '|' + o.trimEnd());
  }
}
if (salva) fs.writeFileSync(salva, righe.join('\n') + (righe.length ? '\n' : ''));
console.log(`${g}: periodi ${nw}, veri ${nv}, giusti ${ok}${nv ? ` (${(100 * ok / nv).toFixed(0)}%)` : ''}, con «d» ${d} (giusti ${dOk}), false ${falsi.length}, CPU ${(cpu / nw).toFixed(2)} s a periodo${err ? `, ERRORI ${err}: MISURA NON VALIDA, da rifare` : ''}`);
for (const x of falsi) console.log('  falsa ' + x);
if (err) process.exitCode = 1;            // rc -1 = fermato da giro.ps1 dopo 180 s: PC troppo carico
