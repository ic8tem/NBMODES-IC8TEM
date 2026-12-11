// IC8TEM-Claude (11/12, voce 11, IC8TEM: «Addestramento con REGISTRAZIONI VERE ... usate per riaddestrare prima di ogni
// installatore»): addestra la rete N2 (21 ingressi, 8 neuroni tanh, uscita logistica, come NbmFalseDecodeWeights.hpp)
// sugli ingressi calcolati da nbm_n2_features sulle decodifiche vere etichettate da etichette.js.
//   node addestra.js ingressi.tsv [NbmFalseDecodeWeights.hpp]
// Stampa la prova incrociata (5 parti) della rete vecchia e di quella nuova e la soglia scelta: la piu' alta che segna
// al massimo lo 0,2% delle righe vere (IC8TEM il 30/11: «troppe e, controllate, buone»). Scrive i pesi solo se la rete
// nuova segna meno righe vere della vecchia e almeno tante false.
'use strict';
const fs = require ('fs');
const [inFile, outFile] = process.argv.slice (2);
if (!inFile) {console.error ('uso: node addestra.js ingressi.tsv [pesi.hpp]'); process.exit (2);}
const kIn = 21, kHid = 8, kMaxTrueMarked = 0.002;

// numeri casuali ripetibili (stesso risultato a ogni giro)
let seed = 12345;
const rnd = () => {seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed / 0x7fffffff;};
const gauss = () => {const u = rnd () || 1e-9, v = rnd (); return Math.sqrt (-2 * Math.log (u)) * Math.cos (2 * Math.PI * v);};

const X = [], Y = [], OLD = [];
for (const l of fs.readFileSync (inFile, 'utf8').split (/\r?\n/))
  {
    const p = l.split ('\t');
    if (p[0] !== '0' && p[0] !== '1') continue;
    const x = p.slice (1, 1 + kIn).map (Number);
    if (x.length !== kIn || x.some ((v) => !Number.isFinite (v))) continue;
    X.push (x); Y.push (+p[0]); OLD.push (+p[1 + kIn]);
  }
const nPos = Y.filter ((y) => y).length, nNeg = Y.length - nPos;
console.log (`righe: ${Y.length}, vere ${nPos}, false ${nNeg}`);
if (nNeg < 10) {console.log ('troppo poche righe false per addestrare: pesi NON scritti'); process.exit (1);}

function init ()
{
  const m = {W1: [], B1: new Array (kHid).fill (0), W2: [], B2: 0};
  for (let i = 0; i < kIn * kHid; ++i) m.W1.push (gauss () * 0.3);
  for (let j = 0; j < kHid; ++j) m.W2.push (gauss () * 0.3);
  return m;
}
function forward (m, x)
{
  const h = new Array (kHid);
  let z = m.B2;
  for (let j = 0; j < kHid; ++j)
    {
      let a = m.B1[j];
      for (let i = 0; i < kIn; ++i) a += x[i] * m.W1[i * kHid + j];
      h[j] = Math.tanh (a);
      z += h[j] * m.W2[j];
    }
  return {h, p: 1 / (1 + Math.exp (-z))};
}
// Adam, pesi delle classi bilanciati (le false sono poche), L2 piccola
function train (idx, epochs = 60)
{
  const m = init ();
  const keys = ['W1', 'B1', 'W2'];
  const mom = {}, vel = {};
  for (const k of keys) {mom[k] = new Array (m[k].length).fill (0); vel[k] = new Array (m[k].length).fill (0);}
  let mB2 = 0, vB2 = 0, t = 0;
  const pos = idx.filter ((i) => Y[i]).length, neg = idx.length - pos;
  const wPos = 0.5 / pos, wNeg = 0.5 / neg;
  const lr = 0.01, b1 = 0.9, b2 = 0.999, l2 = 1e-4, batch = 256;
  for (let e = 0; e < epochs; ++e)
    {
      const order = idx.slice ();
      for (let i = order.length - 1; i > 0; --i) {const j = Math.floor (rnd () * (i + 1)); [order[i], order[j]] = [order[j], order[i]];}
      for (let s = 0; s < order.length; s += batch)
        {
          const g = {W1: new Array (kIn * kHid).fill (0), B1: new Array (kHid).fill (0), W2: new Array (kHid).fill (0)};
          let gB2 = 0;
          for (const r of order.slice (s, s + batch))
            {
              const x = X[r], {h, p} = forward (m, x);
              const d = (p - Y[r]) * (Y[r] ? wPos : wNeg) * idx.length / batch;
              gB2 += d;
              for (let j = 0; j < kHid; ++j)
                {
                  g.W2[j] += d * h[j];
                  const dh = d * m.W2[j] * (1 - h[j] * h[j]);
                  g.B1[j] += dh;
                  for (let i = 0; i < kIn; ++i) g.W1[i * kHid + j] += dh * x[i];
                }
            }
          ++t;
          for (const k of keys)
            for (let i = 0; i < m[k].length; ++i)
              {
                const gi = g[k][i] + l2 * m[k][i];
                mom[k][i] = b1 * mom[k][i] + (1 - b1) * gi;
                vel[k][i] = b2 * vel[k][i] + (1 - b2) * gi * gi;
                m[k][i] -= lr * (mom[k][i] / (1 - b1 ** t)) / (Math.sqrt (vel[k][i] / (1 - b2 ** t)) + 1e-8);
              }
          mB2 = b1 * mB2 + (1 - b1) * gB2;
          vB2 = b2 * vB2 + (1 - b2) * gB2 * gB2;
          m.B2 -= lr * (mB2 / (1 - b1 ** t)) / (Math.sqrt (vB2 / (1 - b2 ** t)) + 1e-8);
        }
    }
  return m;
}

// prova incrociata in 5 parti: ogni riga e' giudicata da una rete che non l'ha vista
const folds = 5, P = new Array (Y.length);
const perm = [...Y.keys ()];
for (let i = perm.length - 1; i > 0; --i) {const j = Math.floor (rnd () * (i + 1)); [perm[i], perm[j]] = [perm[j], perm[i]];}
for (let f = 0; f < folds; ++f)
  {
    const test = perm.filter ((_, k) => k % folds === f), tr = perm.filter ((_, k) => k % folds !== f);
    const m = train (tr);
    for (const r of test) P[r] = forward (m, X[r]).p;
  }
function rates (pp, th)
{
  let tm = 0, fm = 0;
  for (let i = 0; i < Y.length; ++i) if (pp[i] < th) {if (Y[i]) ++tm; else ++fm;}
  return {tm, fm, trueMarked: tm / nPos, falseMarked: fm / nNeg};
}
const fmt = (r) => `vere segnate ${r.tm}/${nPos} (${(100 * r.trueMarked).toFixed (2)}%), false segnate ${r.fm}/${nNeg} (${(100 * r.falseMarked).toFixed (1)}%)`;
console.log ('rete vecchia, soglia 0,2: ' + fmt (rates (OLD, 0.2)));
for (const th of [0.02, 0.05, 0.1, 0.2, 0.3]) console.log (`rete nuova (prova incrociata), soglia ${th}: ` + fmt (rates (P, th)));
// soglia: la piu' alta (fra quelle provate) che segna al massimo lo 0,2% delle vere
let best = null;
for (let th = 0.01; th <= 0.5 + 1e-9; th += 0.01) if (rates (P, th).trueMarked <= kMaxTrueMarked) best = th;
if (best === null) {console.log ('nessuna soglia segna meno dello 0,2% delle vere: pesi NON scritti'); process.exit (1);}
const rNew = rates (P, best), rOld = rates (OLD, 0.2);
console.log (`soglia scelta ${best.toFixed (2)}: ` + fmt (rNew));
const m = train (perm);
const f6 = (v) => v.toFixed (6) + 'f';
const hpp = `// NBMODES-IC8TEM N2 - pesi della rete (generati da tools/n2/addestra.js, ${new Date ().toISOString ().slice (0, 10)})
// IC8TEM-Claude (voce 11): addestrata su decodifiche VERE (WAV dell'operatore e registro ALL.TXT, etichette di
// tools/n2/etichette.js): ${nPos} vere e ${nNeg} false. Prova incrociata con la soglia ${best.toFixed (2)}: ${fmt (rNew)};
// la rete di prima (simulazioni, soglia 0,2): ${fmt (rOld)}.
// 21 ingressi, 8 neuroni nascosti (tanh), 1 uscita (logistica)
#pragma once
namespace nbm { namespace n2 {
constexpr int kIn = 21, kHid = 8;
constexpr float W1[kIn * kHid] = {${m.W1.map (f6).join (', ')}};
constexpr float B1[kHid] = {${m.B1.map (f6).join (', ')}};
constexpr float W2[kHid] = {${m.W2.map (f6).join (', ')}};
constexpr float B2 = ${f6 (m.B2)};
constexpr bool kTrainedOnReal = true;
constexpr float kThreshold = ${best.toFixed (2)}f;
} }
`;
if (rNew.tm > rOld.tm || rNew.fm === 0) {console.log ('la rete nuova non e\' migliore della vecchia: pesi NON scritti'); process.exit (1);}
if (outFile) {fs.writeFileSync (outFile, hpp); console.log ('pesi scritti in ' + outFile);}
else process.stdout.write (hpp);
