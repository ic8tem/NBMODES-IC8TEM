// IC8TEM-Claude (10/12, voce 177): scrive le traduzioni controllate in una lingua.
// Prende <trad>/<lingua>.json (traduttore) e, sopra, <trad>/<lingua>.rev.json (correzioni della verifica avversaria);
// ogni testo passa da verifica.js. Scrive SOLO nelle voci attive, non finite e vuote dell'insieme di lavoro
// (<lavoro>/<lingua>.json, stessa chiave contesto+sorgente+commento): le traduzioni gia' presenti non si toccano.
// Uso: node applica.js <translations> <lavoro> <trad> <lingua>
const fs = require('fs'), path = require('path'); const T = require('../traduzioni-v108/tslib');
const V = require('./verifica');
const [dir, lav, trad, lang] = process.argv.slice(2);
const items = JSON.parse(fs.readFileSync(path.join(lav, lang + '.json'), 'utf8'));
const base = V.load(path.join(trad, lang + '.json'), lav, lang);
const revFile = path.join(trad, lang + '.rev.json');
const rev = fs.existsSync(revFile) ? V.load(revFile, lav, lang) : { out: new Map(), bad: [] };
if (base.bad.length || rev.bad.length) { console.error(lang + ': errori nelle traduzioni', base.bad.concat(rev.bad).slice(0, 5)); process.exit(1); }
const byKey = new Map();
for (const it of items) {
  const tr = rev.out.has(String(it.id)) ? rev.out.get(String(it.id)) : base.out.get(String(it.id));
  if (tr == null) { console.error(lang + ': manca id ' + it.id); process.exit(1); }
  byKey.set(it.ctx + '\u0001' + it.en + '\u0001' + (it.comment || ''), { it, tr });
}
const file = path.join(dir, `wsjtx_${lang}.ts`);
let text = fs.readFileSync(file, 'utf8'); let n = 0;
text = text.replace(/<context>([\s\S]*?)<\/context>/g, (whole, body) => {
  const ctx = T.unesc((/<name>([\s\S]*?)<\/name>/.exec(body) || [, ''])[1]);
  return '<context>' + body.replace(/<message( numerus="yes")?>([\s\S]*?)<\/message>/g, (mw, num, b) => {
    const src = T.unesc((/<source>([\s\S]*?)<\/source>/.exec(b) || [, ''])[1]);
    const cm = /<comment>([\s\S]*?)<\/comment>/.exec(b);
    const hit = byKey.get(ctx + '\u0001' + src + '\u0001' + (cm ? T.unesc(cm[1]) : '')); if (!hit) return mw;
    const tm = /<translation type="unfinished">([\s\S]*?)<\/translation>|<translation type="unfinished"\/>/.exec(b); if (!tm) return mw;
    const inner = tm[1] || '';
    if (num) {
      if (/<numerusform>[^<]*\S[^<]*<\/numerusform>/.test(inner)) return mw;
      const ind = (/\n([ \t]*)<numerusform/.exec(inner) || [, '            '])[1];
      const forms = hit.tr.map(f => `\n${ind}<numerusform>${T.esc(f)}</numerusform>`).join('');
      n++; return '<message numerus="yes">' + b.replace(tm[0], `<translation>${forms}\n        </translation>`) + '</message>';
    }
    if (inner.trim()) return mw;
    n++; return '<message>' + b.replace(tm[0], `<translation>${T.esc(hit.tr)}</translation>`) + '</message>';
  }) + '</context>';
});
fs.writeFileSync(file, text);
console.log(`${lang}: scritte ${n}/${items.length} (correzioni della verifica ${rev.out.size})`);
if (n !== items.length) process.exit(1);
