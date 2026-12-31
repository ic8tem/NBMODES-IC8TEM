// Voce 896: conto delle righe fra due versioni sulle stesse registrazioni (senza file ne' processi: lo prova prova.js).
'use strict';
const RE = /^\s*(\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+[~+]\s+(.*\S)\s*$/;
const nudo = s => s.replace(/\s+/g, ' ').trim().replace(/(\s+(a\d+|q\d+|[?^*.#dLSB]|\d+%))+$/, '').replace(/[<>]/g, '');
const chiama = m => m.split(' ').filter(w => /\d/.test(w) && /[A-Z]/.test(w) && !/^[A-R]{2}\d\d$/.test(w) && !/^R?[+-]\d+$/.test(w) && w !== 'RR73').pop() || '';
const secondi = f => { const h = f.slice(-10, -4); return +h.slice(0, 2) * 3600 + +h.slice(2, 4) * 60 + +h.slice(4); };

// jsonl di tools/banco888/giro.ps1 -> Map file -> {cpu, rc, righe: Map testo -> {db, hz, lim}}
function leggi(testo) {
  const M = new Map();
  for (const l of testo.split(/\r?\n/)) {
    if (!l.endsWith('}')) continue;
    const j = JSON.parse(l), righe = new Map();
    for (const o of [].concat(j.out || [])) {
      const m = RE.exec(o);
      if (m && !righe.has(nudo(m[5]))) righe.set(nudo(m[5]), { db: +m[2], hz: +m[4], lim: /\s\?(\s+a\d+)?$/.test(m[5]) });
    }
    M.set(j.f, { cpu: +j.cpu, rc: j.rc, righe });
  }
  return M;
}

// Le registrazioni vere non dicono la verita': una riga e' «credibile» se la stessa stazione si sente entro 10 Hz e 10 minuti in un
// altro periodo, in una delle due versioni; altrimenti e' «dubbia» e va guardata a mano.
function confronta(prima, dopo) {
  const uditi = new Map(), file = [...prima.keys()].filter(f => dopo.has(f)).sort();
  for (const f of file) for (const v of [prima, dopo]) for (const [m, x] of v.get(f).righe) { const c = chiama(m); if (c) { if (!uditi.has(c)) uditi.set(c, []); uditi.get(c).push([f, secondi(f), x.hz]); } }
  const credibile = (f, m, x) => (uditi.get(chiama(m)) || []).some(u => u[0] !== f && Math.abs(u[2] - x.hz) <= 10 && Math.abs(u[1] - secondi(f)) <= 600);
  const r = { periodi: file.length, prima: 0, dopo: 0, perse: [], nuove: [], db: 0, cpuPrima: 0, cpuDopo: 0, errori: 0 };
  for (const f of file) {
    const a = prima.get(f), b = dopo.get(f);
    r.prima += a.righe.size; r.dopo += b.righe.size; r.cpuPrima += a.cpu; r.cpuDopo += b.cpu; if (a.rc || b.rc) r.errori++;
    for (const [m, x] of a.righe) { const y = b.righe.get(m); if (!y) r.perse.push({ f, m, ...x, credibile: credibile(f, m, x) }); else if (y.db !== x.db) r.db++; }
    for (const [m, x] of b.righe) if (!a.righe.has(m)) r.nuove.push({ f, m, ...x, credibile: credibile(f, m, x) });
  }
  return r;
}

const conta = (v, c) => v.filter(x => x.credibile === c).length;
function tabella(gruppi) {   // [[nome, risultato]]
  const o = ['| gruppo | periodi | righe prima | righe dopo | perse (credibili) | nuove credibili | nuove dubbie | dB diversi | CPU prima | CPU dopo | errori |', '|---|---|---|---|---|---|---|---|---|---|---|'];
  for (const [g, r] of gruppi) { const n = r.periodi || 1, p = r.cpuPrima ? ` (${r.cpuDopo >= r.cpuPrima ? '+' : '−'}${Math.abs(100 * (r.cpuDopo / r.cpuPrima - 1)).toFixed(0)}%)` : '';
    o.push(`| ${g} | ${r.periodi} | ${r.prima} | ${r.dopo} | ${r.perse.length} (${conta(r.perse, true)}) | ${conta(r.nuove, true)} | ${conta(r.nuove, false)} | ${r.db} | ${(r.cpuPrima / n).toFixed(2)} s | ${(r.cpuDopo / n).toFixed(2)} s${p} | ${r.errori} |`); }
  return o.join('\n');
}
// ore «0-8»: da mezzanotte alle 8; «22-6» passa la mezzanotte
function inOrario(ore, ora) { const [a, b] = ore.split('-').map(Number); return a <= b ? ora >= a && ora < b : ora >= a || ora < b; }

module.exports = { leggi, confronta, tabella, inOrario, nudo };
