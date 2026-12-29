// Voce 814: serie FT4 col segnale in ritardo (ft4sim).  node ft4dt.js <ft4sim.exe> <dll> <cartella wav> <cartella righe> [conta]
'use strict';
const fs = require('fs'), { spawnSync } = require('child_process'), [, , SIM, DLL, W, R, conta] = process.argv, M = 'CQ OZ9AAR JO46', N = 20;
const DT = [0, 0.9, 1.1, 1.2, 1.3, 1.4, 1.5], SNR = [-8, -12, -14];
if (!conta) for (const d of DT) for (const s of SNR) { const g = `${W}/ft4-dt${d}${s}`; if (fs.existsSync(g)) continue; fs.mkdirSync(g); const r = spawnSync(SIM, [M, '1500', String(d), '0', '0', String(N), String(s)], { cwd: g, env: { ...process.env, PATH: DLL + ';' + process.env.PATH }, windowsHide: true }); if (r.status) throw Error(g + ' ' + r.stderr); }
else { const us = conta.split(','); console.log('| DT | SNR | ' + us.join(' | ') + ' |\n|---|---' + '|---'.repeat(us.length) + '|');
  for (const d of DT) for (const s of SNR) console.log(`| ${d} | ${s} | ` + us.map(u => { const f = `${R}/${u}/ft4-dt${d}${s}/righe.jsonl`; if (!fs.existsSync(f)) return '-'; let ok = 0, no = 0; for (const l of fs.readFileSync(f, 'utf8').split('\n').filter(Boolean)) for (const x of JSON.parse(l).righe) x.msg === M ? ok++ : no++; return `${ok}/${N}${no ? ` (false ${no})` : ''}`; }).join(' | ') + ' |'); }
