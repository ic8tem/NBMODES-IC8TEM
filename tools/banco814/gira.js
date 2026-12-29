// Voce 814: lancia un decoder su un elenco di cartelle di WAV e scrive righe.jsonl (formato di cieco.js della 795).
//   node gira.js <config.json> <chi> <gruppo[,gruppo]> <uscita> [solo]
// config: {ws, nbm, mshv, wav, allcall, share, uscite}. «solo» = un processo per WAV (senza memoria fra i periodi).
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), { spawnSync } = require('child_process');
const [, , cf, chi, gruppi, us, solo] = process.argv, C = JSON.parse(fs.readFileSync(cf, 'utf8'));
const MT = n => ['-M', '-N', String(n), '-C', '3', '-E', '3'];
const CHI = { 'ws-normal': ['ws', '2', []], 'ws-deep': ['ws', '3', []], 'ws-mtd': ['ws', '3', MT(6)], 'ws-mtd1': ['ws', '3', MT(1)],
  'nbm-princ': ['nbm', '3', MT(6)], 'nbm-beta8': ['nbm', '3', []], mshv: ['mshv'] };
const [prog, prof, piu] = CHI[chi];
for (const g of gruppi.split(',')) {
  const modo = /^ft4/.test(g) ? 4 : 8, D = `${C.wav}/${g}`, u = `${C.uscite}/${us}/${g}`;
  if (fs.existsSync(u + '/righe.jsonl')) { console.log(us, g, "gia' fatto"); continue; }
  const F = fs.readdirSync(D).filter(f => /\.wav$/i.test(f)).sort(), t = fs.mkdtempSync(os.tmpdir() + '/b814-'); fs.mkdirSync(u, { recursive: true });
  fs.copyFileSync(C.allcall, t + '/ALLCALL7.TXT');
  const dir = path.dirname(C[prog]), env = { SystemRoot: process.env.SystemRoot, TEMP: t, TMP: t, MSHV_MODO: 'FT' + modo, PATH: [dir, path.dirname(C.nbm), 'C:/Windows/System32', 'C:/Windows'].join(';').replace(/\//g, '\\') };
  const base = prog === 'mshv' ? [] : [modo === 4 ? '-5' : '-8', '-p', modo === 4 ? '7' : '15', '-d', prof, ...(modo === 8 ? piu : []), '-c', prog === 'ws' ? "''" : '', ...(prog === 'nbm' ? ['-G', '', '-r', C.share] : []), '-a', t, '-t', t];
  const uno = solo || prog === 'mshv', lotti = uno ? F.map(f => [f]) : [F], per = new Map(F.map(f => [f, { f: `${g}/${f}`, rc: 0, righe: [] }])), t0 = Date.now(); let grezzo = '', fuori = 0;
  for (const L of lotti) {
    // percorsi relativi: la riga di comando di Windows ha un limite
    const r = spawnSync(C[prog], [...base, ...L], { cwd: D, env, encoding: 'latin1', maxBuffer: 1 << 28, windowsHide: true, timeout: 3600e3 }); grezzo += (r.stdout || '') + (r.stderr || '');
    if (r.status !== 0) L.forEach(f => { per.get(f).rc = r.status ?? 1; });
    const ora = new Map(L.map(f => [f.slice(7, 13), f])), visti = new Set();
    for (const l of (r.stdout || '').split(/\r?\n/)) {
      const m = l.match(/^\s*(?:(\d{6})\s+)?(-?\d+)\s+(-?\d+\.\d+)\s+(\d+)\s+(?:[~+`:]\s+)?(\S.*?)\s*$/); if (!m) continue;
      const f = m[1] ? ora.get(m[1]) : L.length === 1 ? L[0] : null; if (!f) { fuori++; continue; }
      const msg = m[5].replace(/\s+(\?|a\d|\?\s+a\d)\s*$/, '').replace(/\s{2,}.*$/, '').trim(); if (visti.has(f + msg)) continue; visti.add(f + msg);
      per.get(f).righe.push({ msg, hz: +m[4], dt: +m[3], snr: +m[2], ms: 0 });
    }
  }
  fs.rmSync(t, { recursive: true, force: true }); fs.writeFileSync(u + '/grezzo.txt', grezzo, 'latin1');
  const v = [...per.values()]; fs.writeFileSync(u + '/righe.jsonl', v.map(x => JSON.stringify(x)).join('\n') + '\n');
  console.log(us, g, 'periodi', v.length, 'errori', v.filter(x => x.rc).length, 'fuori', fuori, 's', Math.round((Date.now() - t0) / 1000));
}
