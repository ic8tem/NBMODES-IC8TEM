// Prova della voce 896 (ctest test_nbm_confronto_notturno): node prova.js
'use strict';
const assert = require('assert'), { leggi, confronta, tabella, inOrario } = require('./righe.js');
const riga = (t, db, hz, m) => `${t} ${String(db).padStart(3)}  0.1 ${String(hz).padStart(4)} ~  ${m}`;
const L = (f, cpu, ...out) => JSON.stringify({ f, rc: 0, cpu, t: 1, out });
const p = leggi([L('g/261229_101400.wav', 2, riga('101400', -5, 1000, 'CQ DJ1SL JO42                          '), riga('101400', -9, 700, 'IK0AAA DJ2AB -12')),
  L('g/261229_101430.wav', 2, riga('101430', -7, 1003, 'IK0BBB DJ1SL -10'), riga('101430', -20, 2000, 'CQ DJ9ZZ JO50                       ? a1')), 'riga a meta'].join('\n'));
const d = leggi([L('g/261229_101400.wav', 3, riga('101400', -3, 1000, 'CQ DJ1SL JO42')), L('g/261229_101430.wav', 3, riga('101430', -7, 1003, 'IK0BBB DJ1SL -10'),
  riga('101430', -19, 703, 'IK0AAA DJ2AB RR73'), riga('101430', -22, 2500, 'CQ XX9XYZ OL62'), riga('101430', -20, 2000, 'CQ DJ9ZZ JO50')), L('g/261229_101445.wav', 3)].join('\r\n'));
const r = confronta(p, d);
assert.deepStrictEqual([r.periodi, r.prima, r.dopo, r.db, r.errori], [2, 4, 5, 1, 0]);
assert.deepStrictEqual(r.perse.map(x => [x.m, x.credibile]), [['IK0AAA DJ2AB -12', true]]);
assert.deepStrictEqual(r.nuove.map(x => [x.m, x.credibile]), [['IK0AAA DJ2AB RR73', true], ['CQ XX9XYZ OL62', false]]);
assert.ok(p.get('g/261229_101430.wav').righe.get('CQ DJ9ZZ JO50').lim && !d.get('g/261229_101430.wav').righe.get('CQ DJ9ZZ JO50').lim);
assert.strictEqual(confronta(p, p).perse.length + confronta(p, p).nuove.length, 0);
assert.ok(tabella([['g', r]]).includes('| g | 2 | 4 | 5 | 1 (1) | 1 | 1 | 1 | 2.00 s | 3.00 s (+50%) | 0 |'), tabella([['g', r]]));
assert.ok(inOrario('0-8', 0) && inOrario('0-8', 7) && !inOrario('0-8', 8) && !inOrario('0-8', 14) && inOrario('22-6', 23) && inOrario('22-6', 5) && !inOrario('22-6', 12));
console.log('prova.js: ok');
