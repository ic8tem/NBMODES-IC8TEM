// Voce 915: decoder finale sui periodi veri di 20 m, uno per processo come la fase tardiva, con l'elenco dei CQ recenti scritto come
// lo scrive il programma. node finale.js <nbmodes-decoder.exe> <gruppi> <n> [salta] [-coppie]
// Conta le righe «a7» nuove rispetto al decoder principale e alla beta8 (vere = lo stesso CQ letto da un altro programma nello stesso periodo) e le
// righe perse o cambiate rispetto a -coppie (stesso programma senza elenco), coi secondi dei due. La CPU si misura con giro.ps1.
'use strict';
const fs = require('fs'), os = require('os'), path = require('path'), { spawn } = require('child_process'), B = 'C:/Users/IC8TEM/Documents/NBMODES-build/';
const a = process.argv.slice(2), coppie = a.includes('-coppie'), [exe, GG, N = 100, S = 0] = a.filter(x => x[0] !== '-'), LAV = 3, sh = 'C:/NBMODES-IC8TEM/share/wsjtx';
const norm = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '').trim();
const RE = /^\s*(\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*\S)\s*$/, T = f => { const h = f.slice(-10, -4); return +h.slice(0, 2) * 3600 + +h.slice(2, 4) * 60 + +h.slice(4); };
const riga = o => { const m = RE.exec(o); return m && { m: norm(m[5]), hz: +m[4], dt: +m[3], db: +m[2], ap: /\s(\?|a\d+)\s*$/.test(m[5]), a7: /\sa7\s*$/.test(m[5]), lim: /\?/.test(m[5]) }; };
const righe = (d, g) => { const M = new Map(); for (const l of fs.readFileSync(`${B}banco-888/righe/${d}/${g}.jsonl`, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { const j = JSON.parse(l); M.set(j.f, [].concat(j.out || []).map(riga).filter(Boolean)); } return M; };
const altri = (u, g) => { const M = new Map(); for (const l of fs.readFileSync(`${B}banco-795/gruppi/righe/${u}/${g}.jsonl`, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { const j = JSON.parse(l); M.set(j.f, new Set(j.righe.map(x => norm(x.msg)))); } return M; };
const tx = m => { const w = m.split(' '); return w[0] === 'CQ' && /^[A-Z]{1,4}$/.test(w[1]) ? w[2] : w[1]; };
const gira = (f, elenco) => new Promise(r => {
  const d = fs.mkdtempSync(path.join(os.tmpdir(), 'b915-')), env = { ...process.env, NBM_FT8_PHASE: '1', NBM_FT8_RECENT: '', PATH: [B + 'bench-v750/dll', 'C:/msys64/ucrt64/bin', 'C:/Windows/System32'].join(';') };
  if (elenco) { fs.writeFileSync(d + '/cq-recenti.txt', elenco); env.NBM_FT8_RECENT = 'cq-recenti.txt'; }
  const t0 = process.hrtime.bigint(), c = spawn(exe, ['-8', '-p', '15', '-d', '3', '-c', '', '-G', '', '-r', sh, '-a', d, '-t', d, `${B}banco-795/gruppi/V1/${f}`], { cwd: d, env, windowsHide: true }); let o = '';
  c.stdout.on('data', x => o += x); c.on('close', rc => { const s = Number(process.hrtime.bigint() - t0) / 1e9; fs.rmSync(d, { recursive: true, force: true }); r({ rc, s, out: o.split(/\r?\n/).map(riga).filter(Boolean) }); });
});
(async () => {
  for (const g of GG.split(',')) {
    const p = righe('princ', g), t = righe('tardi', g), al = ['WSM-1', 'WSD-1', 'ARIA'].map(u => altri(u, g)), tutti = [...p.keys()].sort(), F = tutti.slice(+S, +S + +N), R = { n: 0, err: 0, sicure: 0, vere: 0, limite: 0, limVere: 0, gia: 0, perse: 0, cambiate: 0, s0: 0, s1: 0 }; let i = 0;
    const lavora = async () => { while (i < F.length) { const f = F[i++], ora = T(f), M = new Map();
      for (const h of tutti) { const d = ora - T(h); if (d < 0 || d > 300) continue; for (const x of d ? [...p.get(h), ...(t.get(h) || [])] : p.get(h)) { if (x.ap) continue; const c = tx(x.m); if (!c) continue; const e = M.get(c); if (/^CQ /.test(x.m)) M.set(c, { cq: x.m, t: T(h), hz: x.hz, dt: x.dt, u: T(h) }); else if (e) { e.hz = x.hz; e.dt = x.dt; e.u = T(h); } } }
      const L = [...M.values()].filter(e => e.u !== ora && (ora - e.t) % 30 === 0).sort((x, y) => y.t - x.t).slice(0, 60).map(e => `${e.hz} ${e.dt} ${e.cq}\n`).join('');
      const b = coppie ? await gira(f, '') : null, q = await gira(f, L); R.n++; if (q.rc || (b && b.rc)) R.err++; R.s1 += q.s;
      if (b) { R.s0 += b.s; const Q = new Set(q.out.map(x => x.m)); for (const x of b.out) if (!Q.has(x.m)) { if (x.lim) R.cambiate++; else { R.perse++; console.log('PERSA', f, x.m, x.db, x.hz); } } }
      const mie = new Set([...p.get(f), ...(t.get(f) || [])].map(x => x.m)); for (const x of q.out) { if (!x.a7) continue; const v = al.some(A => A.get(f)?.has(x.m)); if (mie.has(x.m)) { R.gia++; continue; } if (x.lim) { R.limite++; if (v) R.limVere++; } else { R.sicure++; if (v) R.vere++; } console.log(x.lim ? '?' : '+', f, x.m, x.db, x.hz, x.dt, v ? 'vera' : ''); } } };
    await Promise.all(Array.from({ length: LAV }, lavora)); console.log(g, JSON.stringify(R));
  }
})();
