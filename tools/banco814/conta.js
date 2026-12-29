// Voce 814: conteggio dei 40 periodi veri con WS, NBMODES e Decodium in gara, col metodo della voce 795.
//   node conta.js <tools/banco795> <cartella righe> <cartella decodium> <uscita> [giri]
'use strict';
const fs = require('fs'), [, , T, R, DD, U, giri = '3'] = process.argv, G = 'ft8-vere';
const cieco = require(T + '/cieco.js'), { punteggio, pulisci, trasmette } = require(T + '/punteggio.js'), S = require(T + '/statistica.js');
const leggi = f => new Map(fs.readFileSync(f, 'utf8').split('\n').filter(Boolean).map(JSON.parse).map(j => [j.f, j]));
const righe = (us, g = G) => leggi(`${R}/${us}/${g}/righe.jsonl`);
function unisci (...m) { const o = new Map(); for (const [f, j] of m[0]) { const v = { f, rc: 0, righe: [] }, ho = new Set(); for (const x of m) { const k = x.get(f); v.rc = v.rc || k.rc; for (const r of k.righe) { const p = pulisci(r.msg); if (!ho.has(p)) { ho.add(p); v.righe.push(r); } } } o.set(f, v); } return o; }
const scrivi = (d, m) => { fs.mkdirSync(d, { recursive: true }); fs.writeFileSync(d + '/righe.jsonl', [...m.values()].map(x => JSON.stringify(x)).join('\n') + '\n'); return d; };
const med = a => [...a].sort((x, y) => x - y)[a.length >> 1], tab = {}, conf = {}, vantaggi = {}, soloWs = new Map();
for (let g = 1; g <= +giri; g++) for (const modo of ['tre famiglie', 'severo']) {
  const c = {
    'WS Normal': ['WS', righe('ws-normal-1'), righe('ws-normal-solo')],
    'WS Deep': ['WS', righe('ws-deep-' + g), righe('ws-deep-solo')],
    'WS multithread': ['WS', righe('ws-mtd-' + g), righe('ws-mtd-solo')],
    'WS completo': ['WS', unisci(righe('ws-mtd-' + g), righe('ws-deep-' + g)), unisci(righe('ws-mtd-solo'), righe('ws-deep-solo'))],
    'NBMODES principale': ['NBMODES', righe('nbm-princ-' + g), righe('nbm-princ-solo')],
    'NBMODES completo': ['NBMODES', unisci(righe('nbm-princ-' + g), righe('nbm-beta8-solo-' + g), righe('mshv-1')), unisci(righe('nbm-princ-solo'), righe('nbm-beta8-solo-' + g), righe('mshv-1'))],
    Decodium: ['Decodium', leggi(DD + '/D1065-tutto_f6/righe.jsonl'), leggi(DD + '/D1065-tutto_f6solo/righe.jsonl')] };
  const base = `${U}/${modo.replace(' ', '-')}-${g}`; fs.rmSync(base, { recursive: true, force: true });
  const fam = f => modo === 'severo' && f !== 'Decodium' ? 'WS+NBMODES' : f;
  const conc = Object.entries(c).map(([nome, [f, m, s]], i) => ({ nome, famiglia: fam(f), righe: scrivi(`${base}/in/${i}`, m), senza: scrivi(`${base}/in/${i}s`, s) }));
  const coppie = [['WS completo', 'NBMODES completo'], ['WS multithread', 'NBMODES principale'], ['WS Deep', 'NBMODES principale'], ['Decodium', 'NBMODES completo'], ['Decodium', 'WS completo']];
  const imp = cieco.chiudi({ concorrenti: conc, confronti: coppie.map(([a, b]) => ({ a, b, uso: 'periodi' })) }, base + '/cieca', base + '/chiave.json');
  const L = f => JSON.parse(fs.readFileSync(`${base}/cieca/${f}.json`)), fa = L('famiglie'), Q = {}, V = {};
  for (const s in fa) Q[s] = fs.readFileSync(`${base}/cieca/${s}.jsonl`, 'utf8').split('\n').filter(Boolean).map(JSON.parse);
  for (const j of Q.A) V[j.f] = { g: 'V1', tipo: 'V', sessione: 1 };
  const E = punteggio(Q, fa, V, L('regole')), k = JSON.parse(fs.readFileSync(base + '/chiave.json')).lettere; fs.writeFileSync(base + '/impronta.txt', imp);
  for (const n in k) for (const cl of ['confermata', 'ripetuta', 'plausibile', 'sospetta']) (((tab[modo] ||= {})[n] ||= {})[cl] ||= []).push(Object.values(E.esiti).reduce((a, e) => a + e.per[k[n]][cl].length, 0));
  for (const [a, b] of coppie) { const v = S.confronta(E.esiti, k[a], k[b], { ...S.SOGLIE, blocco: 5 }).classifiche.totale.V.V1; ((vantaggi[modo] ||= {})[`${a} contro ${b}`] ||= []).push(v); }
  // righe confermate che WS completo ha e NBMODES completo no
  if (modo === 'tre famiglie') for (const f in E.esiti) {
    const tutti = [...new Set(Q[Object.keys(Q)[0]] && Object.values(Q).flatMap(v => v.find(j => j.f === f).righe.map(x => pulisci(x.msg))))].sort((x, y) => x < y ? -1 : 1), p = E.esiti[f].per, no = new Set(p[k['NBMODES completo']].confermata);
    for (const i of p[k['WS completo']].confermata) if (!no.has(i)) { const m = tutti[i], q = f + '|' + m, r = c['WS completo'][1].get(f).righe.find(x => pulisci(x.msg) === m), z = soloWs.get(q) || { f, m, hz: r.hz, dt: r.dt, snr: r.snr, giri: 0, std: 0, mtd: 0, dec: 0, solo: 0 };
      z.giri++; const ha = n => +c[n][1].get(f).righe.some(x => pulisci(x.msg) === m); z.std += ha('WS Deep'); z.mtd += ha('WS multithread'); z.dec += ha('Decodium'); z.solo += +c['WS completo'][2].get(f).righe.some(x => pulisci(x.msg) === m); soloWs.set(q, z); } }
}
const pc = x => `${x > 0 ? '+' : ''}${(100 * x).toFixed(1)}%`.replace('.', ',');
for (const m in tab) { console.log(`\n## ${m}\n\n| | confermate (giri) | mediana | ripetute | plausibili | sospette |\n|---|---|---|---|---|---|`);
  for (const [n, t] of Object.entries(tab[m])) console.log(`| ${n} | ${t.confermata.join(' / ')} | ${med(t.confermata)} | ${med(t.ripetuta)} | ${med(t.plausibile)} | ${med(t.sospetta)} |`);
  console.log('\n| confronto | giro | +/- | differenza (95%) |\n|---|---|---|---|');
  for (const [n, v] of Object.entries(vantaggi[m])) v.forEach((x, i) => console.log(`| ${n} | ${i + 1} | +${x.vinte}/-${x.perse} | ${pc(x.stima)} (${pc(x.da)}…${pc(x.a)}) |`)); }
fs.writeFileSync(U + '/solo-ws.json', JSON.stringify([...soloWs.values()], null, 1));
const z = [...soloWs.values()], st = z.filter(x => x.giri === +giri); console.log(`\nSolo WS completo (confermate): ${z.length} in almeno un giro, ${st.length} in tutti; di queste: standard ${st.filter(x => x.std).length}, multithread ${st.filter(x => x.mtd).length}, anche Decodium ${st.filter(x => x.dec).length}, anche senza memoria ${st.filter(x => x.solo).length}`);
const D = {}; for (const x of st) { const b = x.snr <= -21 ? '-21 o meno' : x.snr <= -18 ? '-20..-18' : x.snr <= -12 ? '-17..-12' : 'piu\' di -12'; D[b] = (D[b] || 0) + 1; } console.log('SNR', D);
