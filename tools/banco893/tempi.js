// Voce 893: dopo quanto esce la riga del DX, e se le righe del periodo restano le stesse.
//   node tempi.js <nbmodes-decoder.exe> <gruppo> <n> [-N fili] [-hz scarto] [-prima file.json] [-scrivi file.json]
// Periodi veri: per ogni periodo si prende un QSO sentito («X Y rapporto»), si finge di essere X con Y come DX e la frequenza RX su Y
// (piu' o meno lo scarto). Decoder principale a piu' fili. Prima il periodo precedente, nello stesso processo: il tempo parte dalla fine di quello, come nel
// programma, dove il decoder e' gia' acceso. Un processo alla volta.
'use strict';
const fs = require('fs'), os = require('os'), path = require('path'), { spawn } = require('child_process'), B = 'C:/Users/IC8TEM/Documents/NBMODES-build/';
const a = process.argv.slice(2), opt = (k, d) => { const i = a.indexOf(k); return i < 0 ? d : a.splice(i, 2)[1]; };
const fili = opt('-N', '2'), scarto = +opt('-hz', 0), prima = opt('-prima', ''), scrivi = opt('-scrivi', ''), [exe, g, N = 30] = a;
const RE = /^\s*(\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*\S)\s*$/, norm = s => s.replace(/\s+/g, ' ').trim();
const nudo = s => norm(s).replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '');
const med = v => { const s = [...v].sort((x, y) => x - y); return s.length ? s[s.length >> 1] : NaN; }, p90 = v => { const s = [...v].sort((x, y) => x - y); return s[Math.floor(s.length * 0.9)]; };
const gira = (f0, f, me, dx, hz) => new Promise(r => {
  const d = fs.mkdtempSync(path.join(os.tmpdir(), 'b893-')), env = { ...process.env, PATH: [B + 'bench-v750/dll', 'C:/msys64/ucrt64/bin', 'C:/Windows/System32'].join(';') };
  let t0 = 0n, fine = 0; const u = f.slice(-10, -4), c = spawn(exe, ['-8', '-p', '15', '-d', '3', '-M', '-N', fili, '-C', '3', '-E', '3', '-Q', '3', '-c', me, '-G', 'JN70', '-x', dx, '-f', String(hz), '-r', 'C:/NBMODES-IC8TEM/share/wsjtx', '-a', d, '-t', d, `${B}banco-795/gruppi/V1/${f0}`, `${B}banco-795/gruppi/V1/${f}`], { cwd: d, env, windowsHide: true });
  const righe = []; let b = ''; c.stdout.on('data', x => { const t = Number(process.hrtime.bigint() - t0) / 1e6; b += x; const L = b.split(/\r?\n/); b = L.pop(); for (const l of L) { if (/DecodeFinished/.test(l)) { if (t0) fine = t; else t0 = process.hrtime.bigint(); continue; } const m = RE.exec(l); if (m && m[1] === u) righe.push({ t, s: norm(l), m: nudo(m[5]), hz: +m[4] }); } });
  c.on('close', rc => { fs.rmSync(d, { recursive: true, force: true }); r({ rc, fine, righe }); });
});
(async () => {
  const L = fs.readFileSync(`${B}banco-888/righe/princ/${g}.jsonl`, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}')).map(l => JSON.parse(l))  .slice(0, +N + 1), P = prima ? JSON.parse(fs.readFileSync(prima, 'utf8')) : {}, S = {}; let k = 0, perse = 0, nuove = 0, cambiate = 0, tot = 0, senza = 0;
  const td = [], tf = [], dd = [];
  for (let i = 1; i < L.length; i++) { const j = L[i];
    const q = [].concat(j.out || []).map(o => RE.exec(o)).filter(Boolean).map(m => ({ m: nudo(m[5]), hz: +m[4], db: +m[2] })).filter(x => /^[A-Z0-9]{3,6} [A-Z0-9]{3,6} (R?[+-]\d\d|RR73|RRR|73)$/.test(x.m)).sort((x, y) => x.hz - y.hz);
    if (!q.length) continue; const x = q[(k * 7) % q.length], [me, dx] = x.m.split(' '); k++;
    const r = await gira(L[i - 1].f, j.f, me, dx, x.hz + (k % 2 ? scarto : -scarto)), y = r.righe.find(z => z.m === x.m); tot += r.righe.length;
    if (r.rc) console.log('ERRORE', j.f, r.rc); if (!y) { senza++; console.log('DX non letto', j.f, x.m, x.db, x.hz); } else { td.push(y.t); dd.push(r.fine - y.t); } tf.push(r.fine);
    const ora = r.righe.map(z => z.s).sort(); S[j.f] = { q: `${x.m} ${x.db} ${x.hz} -> ${y && y.hz}`, r: ora, t: y && Math.round(y.t), fine: Math.round(r.fine) };
    if (P[j.f]) { const pm = new Map(P[j.f].r.map(s => [nudo(RE.exec(s)[5]), s])), om = new Map(ora.map(s => [nudo(RE.exec(s)[5]), s])); for (const [m, s] of pm) if (!om.has(m)) { perse++; console.log('PERSA', j.f, s); } else if (om.get(m) !== s) { cambiate++; console.log('CAMBIATA', j.f, s, '=>', om.get(m)); } for (const [m, s] of om) if (!pm.has(m)) { nuove++; console.log('NUOVA', j.f, s); } }
  }
  if (scrivi) fs.writeFileSync(scrivi, JSON.stringify(S));
  console.log(`${g} fili ${fili} scarto ${scarto}: ${k} periodi, ${tot} righe, DX non letto ${senza}; riga del DX dopo ms mediana ${Math.round(med(td))} 90% ${Math.round(p90(td))}; fine mediana ${Math.round(med(tf))}; anticipo mediano ${Math.round(med(dd))}` + (prima ? `; perse ${perse} nuove ${nuove} cambiate ${cambiate}` : ''));
})();
