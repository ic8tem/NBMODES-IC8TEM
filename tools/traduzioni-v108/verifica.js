// Voce 108: controllo delle traduzioni di una lingua. Uso: node verifica.js <lingua> [--quiet]
// Regole: stessi segnaposto (%1..%9, %L1, %n), stesso numero di a capo, scorciatoia & conservata
// (una & singola nell'inglese => esattamente una & singola nella traduzione), && restano &&, JSON valido.
const fs = require('fs'), path = require('path');
const B = __dirname;
const lang = process.argv[2];
const quiet = process.argv.includes('--quiet');
const items = require(path.join(B, 'scelte.json'));
const byId = new Map(items.map(x => [String(x.id), x]));
const ph = s => (s.match(/%L?\d|%n/g) || []).sort().join(',');
const singleAmp = s => (s.replace(/&&/g, '').match(/&(?=[^\s&])/g) || []).length;
const nl = s => (s.match(/\n/g) || []).length;
function check(en, tr) {
  const errs = [];
  if (typeof tr !== 'string' || !tr.trim()) errs.push('vuota');
  else {
    if (ph(en) !== ph(tr)) errs.push(`segnaposto ${ph(en)} -> ${ph(tr)}`);
    if (nl(en) !== nl(tr)) errs.push(`a capo ${nl(en)} -> ${nl(tr)}`);
    const a = singleAmp(en), b = singleAmp(tr);
    if (a !== b) errs.push(`scorciatoia & ${a} -> ${b}`);
    if ((en.match(/&&/g) || []).length && !(tr.match(/&&/g) || []).length && a === 0) errs.push('&& perso');
  }
  return errs;
}
function load(lang) {
  const dir = path.join(B, 'trad', lang);
  const out = new Map(); const bad = [];
  if (!fs.existsSync(dir)) return { out, bad, files: 0 };
  const files = fs.readdirSync(dir).filter(f => /^b\d+[a-z]?\.json$/.test(f));
  for (const f of files) {
    let j;
    try { j = JSON.parse(fs.readFileSync(path.join(dir, f), 'utf8')); } catch (e) { bad.push(`${f}: JSON non valido: ${e.message}`); continue; }
    for (const [id, tr] of Object.entries(j)) {
      const it = byId.get(String(id));
      if (!it) { bad.push(`${f}: id ${id} inesistente`); continue; }
      const e = check(it.en, tr);
      if (e.length) bad.push(`${f} id ${id}: ${e.join('; ')} | EN: ${JSON.stringify(it.en)} | TR: ${JSON.stringify(tr)}`);
      else out.set(it.en, tr);
    }
  }
  return { out, bad, files: files.length };
}
module.exports = { load, check };
if (require.main === module) {
  const { out, bad, files } = load(lang);
  const blocks = fs.readdirSync(path.join(B, 'blocchi')).filter(f => f.endsWith('.json'));
  const missing = [];
  for (const f of blocks) for (const x of JSON.parse(fs.readFileSync(path.join(B, 'blocchi', f), 'utf8'))) if (!out.has(x.en)) missing.push(`${f}:${x.id}`);
  console.log(`${lang}: file ${files}/${blocks.length}, buone ${out.size}/${items.length}, errori ${bad.length}, mancanti ${missing.length}`);
  if (!quiet) { bad.slice(0, 60).forEach(b => console.log('  ERR ' + b)); if (missing.length && missing.length < 40) console.log('  mancano: ' + missing.join(' ')); }
}
