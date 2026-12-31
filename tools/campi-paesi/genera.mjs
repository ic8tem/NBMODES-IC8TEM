// IC8TEM-Claude (29/12, voce 840, IC8TEM: «si potrebbe fare un controllo di congruenza della decodifica tra paese e
// locatore?»): genera widgets/NbmGridCountryData.hpp, i campi (prime due lettere del locatore) dove stanno davvero le
// stazioni di ogni paese DXCC. Fonti: cty.dat e il CALL3.TXT di serie dei sorgenti, mai quello dell'operatore: la
// tabella non impara dalle decodifiche false. Uso, dalla cartella dei sorgenti: node tools/campi-paesi/genera.mjs
import fs from 'node:fs';
const WAE_PARENT = {'*4U1V': 'OE', '*GM/s': 'GM', '*IG9': 'I', '*IT9': 'I', '*JW/b': 'JW', '*TA1': 'TA'};
// stessa amministrazione, stessi blocchi di nominativi: chi ha KH6 o KP4 abita spesso negli Stati Uniti
const USA = new Set(['K', 'KL', 'KH0', 'KH1', 'KH2', 'KH3', 'KH4', 'KH5', 'KH6', 'KH7K', 'KH8', 'KH8/s', 'KH9', 'KP1', 'KP2', 'KP4', 'KP5', 'KG4']);
const MIN_CALLS = 20;
const prefixes = new Map(), exact = new Map(), home = new Map();
for (const rec of fs.readFileSync('cty.dat', 'latin1').replace(/\r/g, '').split(';')) {
  const i = rec.lastIndexOf(':');
  if (i < 0) continue;
  const head = rec.slice(0, i).split(':').map(s => s.trim());
  let key = head[7];
  if (key.startsWith('*')) {
    if (!WAE_PARENT[key]) throw new Error('entita\' WAE senza paese DXCC: ' + key);
    key = WAE_PARENT[key];
  }
  // campo del centro del paese (in cty.dat la longitudine e' positiva a ovest): vale sempre, anche con pochi in CALL3
  if (!home.has(key)) home.set(key, String.fromCharCode(65 + Math.floor((180 - Number(head[5])) / 20) % 18, 65 + Math.floor((90 + Number(head[4])) / 10)));
  for (const raw of rec.slice(i + 1).split(',')) {
    const a = raw.trim().replace(/\(.*?\)|\[.*?\]|<.*?>|\{.*?\}|~.*?~/g, '');
    if (!a) continue;
    if (a[0] === '=') exact.set(a.slice(1), key); else prefixes.set(a, key);
  }
}
const lookup = call => {
  if (exact.has(call)) return exact.get(call);
  for (let n = call.length; n > 0; --n) { const e = prefixes.get(call.slice(0, n)); if (e) return e; }
  return null;
};
const table = new Map();
for (const line of fs.readFileSync('CALL3.TXT', 'latin1').split(/\r?\n/)) {
  const [c = '', g = ''] = line.split(',').map(s => s.trim().toUpperCase());
  if (!/^[A-R]{2}\d\d/.test(g) || !/^[A-Z0-9]{3,}$/.test(c)) continue;
  let e = lookup(c);
  if (!e) continue;
  if (USA.has(e)) e = 'K';
  let t = table.get(e);
  if (!t) table.set(e, t = {n: 0, f: new Map()});
  ++t.n;
  t.f.set(g.slice(0, 2), (t.f.get(g.slice(0, 2)) || 0) + 1);
}
for (const u of USA) if (u !== 'K') table.set(u, table.get('K'));
const rows = [];
for (const [e, t] of [...table].sort((a, b) => a[0] < b[0] ? -1 : 1)) {
  if (t.n < MIN_CALLS) continue;
  // un campo vale se ci stanno in tanti. Uno con poche stazioni vale solo accanto a quelli: il Canada artico (EQ) si', un
  // tedesco in Giappone (RM: errore di CALL3 o stazione di passaggio) no
  const need = t.n < 500 ? 2 : Math.max(3, t.n * 1e-3), few = Math.max(2, t.n * 2e-4);
  const main = [home.get(e), ...[...t.f].filter(x => x[1] >= need).map(x => x[0])];
  const near = (a, b) => {
    const d = Math.abs(a.charCodeAt(0) - b.charCodeAt(0));
    return Math.min(d, 18 - d) <= 1 && Math.abs(a.charCodeAt(1) - b.charCodeAt(1)) <= 1;
  };
  const f = [...new Set([...main, ...[...t.f].filter(x => x[1] >= few && main.some(m => near(m, x[0]))).map(x => x[0])])].sort();
  if (f.length) rows.push(`      {"${e}", "${f.join('')}"},`);
}
fs.writeFileSync('widgets/NbmGridCountryData.hpp', `// Generato da tools/campi-paesi/genera.mjs: non modificare a mano (voce 840)
#ifndef NBM_GRID_COUNTRY_DATA_HPP
#define NBM_GRID_COUNTRY_DATA_HPP

namespace nbm
{
  namespace gridcountry
  {
    // prefisso primario DXCC di cty.dat; campi di due lettere uno dietro l'altro. In ordine di prefisso (ASCII)
    struct Row {char const * prefix; char const * fields;};
    constexpr Row kRows[] = {
${rows.join('\n')}
    };
  }
}

#endif
`);
console.log(rows.length, 'paesi');
