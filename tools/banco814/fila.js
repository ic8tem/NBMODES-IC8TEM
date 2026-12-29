// Voce 814: fila dei lavori. Se ne possono lanciare più copie insieme: ogni lavoro lo prende una sola.
//   node fila.js <config.json> [vere|note|tutto]
'use strict';
const fs = require('fs'), { spawnSync } = require('child_process'), [, , cf, quali = 'tutto'] = process.argv, C = JSON.parse(fs.readFileSync(cf, 'utf8'));
const vere = [], note = [], G = 'ft8-vere';
for (const g of [1, 2, 3]) vere.push(['ws-mtd', G, 'ws-mtd-' + g], ['nbm-princ', G, 'nbm-princ-' + g], ['ws-deep', G, 'ws-deep-' + g], ['nbm-beta8', G, 'nbm-beta8-solo-' + g, 'solo']);
vere.push(['mshv', G, 'mshv-1'], ['ws-mtd', G, 'ws-mtd-solo', 'solo'], ['nbm-princ', G, 'nbm-princ-solo', 'solo'], ['ws-deep', G, 'ws-deep-solo', 'solo'], ['ws-normal', G, 'ws-normal-1'], ['ws-normal', G, 'ws-normal-solo', 'solo'], ['ws-mtd1', G, 'ws-mtd1-1']);
for (const c of ['ws-deep', 'ws-mtd', 'nbm-princ', 'nbm-beta8']) vere.push([c, 'trappola', c + '-trap']);
const gg = fs.readdirSync(C.wav).filter(g => /^ft[48]-/.test(g) && g !== G).sort((a, b) => /rumore|banda/.test(b) - /rumore|banda/.test(a));
const giaMshv = g => { const f = fs.readdirSync(C.mshv750).filter(n => n.startsWith(g + '.')); return f.reduce((a, n) => a + fs.readFileSync(`${C.mshv750}/${n}`, 'utf8').split('\n').filter(Boolean).length, 0) >= fs.readdirSync(`${C.wav}/${g}`).length; };
for (const g of gg) { const c = /^ft4/.test(g) ? ['ws-deep', 'nbm-beta8', 'ws-normal'] : ['ws-mtd', 'nbm-princ', 'ws-deep', 'nbm-beta8', 'ws-normal']; for (const x of c) note.push([x, g, x + '-1']); if (!giaMshv(g)) note.push(['mshv', g, 'mshv-1']); }
fs.mkdirSync(C.uscite + '/prese', { recursive: true });
for (const [chi, g, us, solo] of [...(quali === 'note' ? [] : vere), ...(quali === 'vere' ? [] : note)]) {
  try { fs.mkdirSync(`${C.uscite}/prese/${us}+${g}`); } catch { continue; }
  const r = spawnSync(process.execPath, [__dirname + '/gira.js', cf, chi, g, us, ...(solo ? ['solo'] : [])], { encoding: 'utf8', windowsHide: true });
  fs.appendFileSync(C.uscite + '/fila.log', `${new Date().toISOString()} ${r.stdout.trim()} ${r.stderr.trim()}\n`);
}
