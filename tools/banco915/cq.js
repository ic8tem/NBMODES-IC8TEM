// Voce 915: confronto coi CQ recenti sui periodi veri di 20 m (residui della voce 888). node cq.js <exe> <gruppi> [n] [-v] [-min m] [-wav]
// Elenco come quello del programma: chi ha chiamato CQ negli ultimi m minuti (5), stessa parita', righe sicure senza sigla a priori,
// alla frequenza dell'ultima trasmissione; non chi si e' gia' letto nel periodo.
// «vera» = lo stesso CQ letto da un altro programma nello stesso periodo. «finta» = CQ di un'altra stazione dell'elenco, provato
// sulla frequenza sbagliata: li' trasmette (o no) qualcun altro, quindi ogni punteggio alto e' una riga falsa. «zitta» = stazione
// dell'altra parita', alla sua frequenza, quando non trasmette. «altro» = un altro programma le ha letto un messaggio diverso.
'use strict';
const fs = require('fs'), os = require('os'), path = require('path'), { spawn } = require('child_process'), B = 'C:/Users/IC8TEM/Documents/NBMODES-build/';
const a = process.argv.slice(2), vb = a.includes('-v'), wav = a.includes('-wav'), im = a.indexOf('-min'), MIN = im < 0 ? 5 : +a[im + 1], [exe, GG, N = 100] = a.filter((x, i) => x[0] !== '-' && (im < 0 || i !== im + 1));
const env = { ...process.env, OMP_NUM_THREADS: '1', PATH: [B + 'bench-v750/dll', 'C:/msys64/ucrt64/bin', process.env.PATH].join(';') };
const norm = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '').trim();
const RE = /^\s*(\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*\S)\s*$/, T = f => { const h = f.slice(-10, -4); return +h.slice(0, 2) * 3600 + +h.slice(2, 4) * 60 + +h.slice(4); };
const righe = (d, g) => { const M = new Map(), n = `${B}banco-888/righe/${d}/${g}.jsonl`; for (const l of fs.readFileSync(n, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { const j = JSON.parse(l); M.set(j.f, [].concat(j.out || []).map(o => RE.exec(o)).filter(Boolean).map(m => ({ m: norm(m[5]), hz: +m[4], dt: +m[3], db: +m[2], ap: /\s(\?|a\d+)\s*$/.test(m[5]), lim: /\?/.test(m[5]) }))); } return M; };
const altri = (u, g) => { const M = new Map(); for (const l of fs.readFileSync(`${B}banco-795/gruppi/righe/${u}/${g}.jsonl`, 'utf8').split(/\r?\n/).filter(l => l.endsWith('}'))) { const j = JSON.parse(l); M.set(j.f, new Map(j.righe.map(x => [norm(x.msg), x.hz]))); } return M; };
const tx = m => { const w = m.split(' '); return w[0] === 'CQ' && /^[A-Z]{1,4}$/.test(w[1]) ? w[2] : w[1]; };
(async () => {
  const casi = [], tempi = [];
  for (const g of GG.split(',')) {
    const p = righe('princ', g), t = righe('tardi', g), v = righe('v910', g), al = ['WSM-1', 'WSD-1', 'ARIA'].map(u => altri(u, g)), F = [...p.keys()].sort().slice(0, +N), piano = [];
    for (const f of F) {
      const ora = T(f), S = new Map(), Z = new Map(), mie = [...p.get(f), ...(t.get(f) || []), ...(v.get(f) || []).filter(x => !x.lim)], detti = new Set(mie.map(x => tx(x.m)));
      for (const h of F) { const d = ora - T(h); if (d <= 0 || d > MIN * 60) continue; const Q = d % 30 ? Z : S; for (const x of [...p.get(h), ...(t.get(h) || [])]) { if (x.ap) continue; const c = tx(x.m); if (!c) continue; const e = Q.get(c) || {}; if (/^CQ /.test(x.m)) { e.cq = x.m; e.t = T(h); } e.hz = x.hz; e.dt = x.dt; Q.set(c, e); } }
      const L = [...S].filter(([c, e]) => e.cq && !detti.has(c)), dette = new Set(); for (const A of al) for (const m of (A.get(f) || new Map()).keys()) dette.add(m); const chi = new Set([...dette].map(tx));
      const prove = [];
      L.forEach(([c, e], i) => { prove.push({ f, k: dette.has(e.cq) ? 'vera' : chi.has(c) ? 'altro' : 'boh', m: e.cq, e, eta: ora - e.t }); for (let q = 1; q <= 3; q++) { const o = L[(i + q * 7) % L.length]; if (o[0] !== c && Math.abs(o[1].hz - e.hz) > 30) prove.push({ f, k: 'finta', m: o[1].cq, e }); } });
      for (const [c, e] of Z) if (e.cq && !S.has(c) && !detti.has(c) && !chi.has(c)) prove.push({ f, k: 'zitta', m: e.cq, e, eta: ora - e.t });
      piano.push({ f, prove });
    }
    const out = await Promise.all([0, 1, 2].map(k => new Promise(r => { const mio = piano.filter((_, i) => i % 3 === k), l = path.join(os.tmpdir(), `p915-${process.pid}-${g}-${k}.txt`);
      fs.writeFileSync(l, (wav ? '' : 'P\n') + mio.map(x => `F ${wav ? `${B}banco-795/gruppi/V1/${x.f}` : `${B}banco-888/res/${x.f.replace('.wav', '.res')}`}\n` + x.prove.map(y => `E ${y.e.hz} ${y.e.dt} ${y.m}\n`).join('')).join(''));
      const c = spawn(exe, [l], { env, windowsHide: true }); let o = ''; c.stdout.on('data', x => o += x); c.stderr.on('data', x => o += x);
      c.on('close', s => { fs.unlinkSync(l); if (s) console.log('ERRORE', s, o.slice(-400)); let i = 0; const q = mio.flatMap(x => x.prove); for (const l of o.split(/\r?\n/)) { const m = /^\s*([\d.]+)\s+(-?[\d.]+)\s+(-?[\d.*]+)\s+(-?[\d.]+) (CQ .*)$/.exec(l); if (m) { const y = q[i++]; if (y.m !== m[5].trim()) throw 'fuori passo'; y.hz = +m[1]; y.dt = +m[2]; y.s = +m[3]; y.db = +m[4]; casi.push(y); } else if (l[0] === '#') { const w = l.trim().split(/\s+/); tempi.push([+w[1], +w[2]]); } } r(); }); })));
  }
  const q = k => casi.filter(x => x.k === k).map(x => x.s).sort((a, b) => b - a), S = [-10, 0, 5, 10, 12, 15, 20, 25, 30, 40];
  console.log('punteggio >=', S.join(' ')); for (const k of ['vera', 'boh', 'altro', 'zitta', 'finta']) { const s = q(k); console.log(k.padEnd(6), String(s.length).padStart(5), S.map(z => s.filter(x => x >= z).length).join(' '), '| massimi', s.slice(0, 8).join(' ')); }
  const n = tempi.reduce((s, x) => s + x[1], 0), tt = tempi.reduce((s, x) => s + x[0], 0); console.log(`ms a prova ${(1000 * tt / n).toFixed(2)}`);
  if (vb) for (const x of casi.filter(x => x.k === 'vera' || x.s > 8).sort((a, b) => b.s - a.s)) console.log(x.k, x.f, x.m, x.s, 'dB', x.db, 'hz', x.e.hz, '->', x.hz, 'dt', x.e.dt, '->', x.dt, 'eta', x.eta);
})();
