// IC8TEM-Claude (10/12, voce 177): controllo meccanico delle traduzioni di una lingua.
// Uso: node verifica.js <cartella lavoro> <cartella trad> <lingua> [file.json]
// <trad>/<lingua>.json = {"id": "testo"} (plurali: {"id": ["forma1", ...]} con tante forme quante nforms).
// Regole: stessi segnaposto (%1..%99, %L1, %n), stessi a capo, stessi tag HTML (<b>, <br>, <p>...), scorciatoia &
// conservata (una & singola nell'inglese => una sola nella traduzione), && restano &&, niente spazi in testa/coda
// diversi dall'inglese, niente testo vuoto, ogni id esistente, nessuna voce mancante.
const fs = require('fs'), path = require('path');
const [lav, trad, lang, fileArg] = process.argv.slice(2);
let items = [], byId = new Map();
function setItems(l, g) { items = JSON.parse(fs.readFileSync(path.join(l, g + '.json'), 'utf8')); byId = new Map(items.map(x => [String(x.id), x])); }
const ph = s => (s.match(/%L?\d+|%n/g) || []).sort().join(',');
const singleAmp = s => (s.replace(/&&/g, '').match(/&(?=[^\s&])/g) || []).length;
const nl = s => (s.match(/\n/g) || []).length;
const tags = s => (s.match(/<\/?[a-zA-Z][^>]*>/g) || []).map(t => t.replace(/\s.*?(\/?)>$/, '$1>').toLowerCase()).sort().join('');
const edge = s => [/^\s/.test(s), /\s$/.test(s)].join();
function check(en, tr) {
  const errs = [];
  if (typeof tr !== 'string' || !tr.trim()) { errs.push('vuota'); return errs; }
  if (ph(en) !== ph(tr)) errs.push(`segnaposto ${ph(en)} -> ${ph(tr)}`);
  if (nl(en) !== nl(tr)) errs.push(`a capo ${nl(en)} -> ${nl(tr)}`);
  if (tags(en) !== tags(tr)) errs.push(`tag HTML diversi`);
  const a = singleAmp(en), b = singleAmp(tr);
  if (a !== b) errs.push(`scorciatoia & ${a} -> ${b}`);
  if ((en.match(/&&/g) || []).length !== (tr.match(/&&/g) || []).length) errs.push('&& diverse');
  if (edge(en) !== edge(tr)) errs.push('spazi in testa/coda diversi');
  return errs;
}
function load(file, l, g) {
  if (l) setItems(l, g);
  const out = new Map(), bad = [];
  let j; try { j = JSON.parse(fs.readFileSync(file, 'utf8')); } catch (e) { return { out, bad: ['JSON non valido: ' + e.message] }; }
  for (const [id, tr] of Object.entries(j)) {
    const it = byId.get(String(id)); if (!it) { bad.push(`id ${id} inesistente`); continue; }
    let e = [];
    if (it.numerus) {
      if (!Array.isArray(tr) || tr.length !== it.nforms) e.push(`plurale: servono ${it.nforms} forme`);
      else tr.forEach(f => e.push(...check(it.en, f)));
    } else if (Array.isArray(tr)) e.push('non e\' un plurale'); else e = check(it.en, tr);
    if (e.length) bad.push(`id ${id}: ${e.join('; ')} | EN: ${JSON.stringify(it.en)} | TR: ${JSON.stringify(tr)}`); else out.set(String(id), tr);
  }
  return { out, bad };
}
module.exports = { load, check };
if (require.main === module) {
  setItems(lav, lang);
  const { out, bad } = load(fileArg || path.join(trad, lang + '.json'));
  const missing = fileArg ? [] : items.filter(x => !out.has(String(x.id))).map(x => x.id);
  console.log(`${lang}: buone ${out.size}/${items.length}, errori ${bad.length}, mancanti ${missing.length}`);
  bad.slice(0, 80).forEach(b => console.log('  ERR ' + b));
  if (missing.length) console.log('  mancano: ' + missing.join(' '));
  process.exit(bad.length || missing.length ? 1 : 0);
}
