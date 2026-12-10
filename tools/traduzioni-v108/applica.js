// Voce 108: applica le traduzioni (trad/<lingua>/b*.json, controllate da verifica.js) ai .ts delle lingue nuove.
// - voci non finite col testo inglese nel dizionario: traduzione scritta, tolto type="unfinished";
// - voci attive di wsjtx_it.ts che mancano nella lingua (catalogo fermo a prima delle voci 97-100): aggiunte
//   nel loro contesto, tradotte se possibile, altrimenti «unfinished» vuote come farebbe lupdate.
// Le traduzioni gia' presenti non si toccano. Uso: node applica.js <cartella translations> [lingue...]
const fs = require('fs'), path = require('path');
const T = require('./tslib');
const V = require('./verifica');
const dir = process.argv[2];
const langs = process.argv.slice(3).length ? process.argv.slice(3) : 'cs el ko lt nb nl ro sk ar he hi id is th ur'.split(' ');

const reCtx = /<context>([\s\S]*?)<\/context>/g;
const reMsg = /(\s*)<message( numerus="yes")?>([\s\S]*?)<\/message>/g;
const srcOf = b => T.unesc((/<source>([\s\S]*?)<\/source>/.exec(b) || [, ''])[1]);
const cmtOf = b => { const c = /<comment>([\s\S]*?)<\/comment>/.exec(b); return c ? T.unesc(c[1]) : ''; };
const ctxName = b => T.unesc((/<name>([\s\S]*?)<\/name>/.exec(b) || [, ''])[1]);
const k = (ctx, b) => ctx + '\u0001' + srcOf(b) + '\u0001' + cmtOf(b);
const isActive = b => !/<translation type="(vanished|obsolete)"/.test(b);

// voci attive di wsjtx_it.ts, per contesto
const itText = fs.readFileSync(path.join(dir, 'wsjtx_it.ts'), 'utf8');
const itCtx = [];
let m;
while ((m = reCtx.exec(itText))) {
  const name = ctxName(m[1]); const msgs = [];
  let mm; const re = new RegExp(reMsg.source, 'g');
  while ((mm = re.exec(m[1]))) if (isActive(mm[3])) msgs.push({ numerus: !!mm[2], body: mm[3] });
  itCtx.push({ name, msgs });
}

const indentTr = '        ';
function trElem(numerus, tr) {
  if (tr == null) return numerus ? '<translation type="unfinished"></translation>' : '<translation type="unfinished"></translation>';
  return `<translation>${T.esc(tr)}</translation>`;
}

const report = {};
for (const lg of langs) {
  const file = path.join(dir, `wsjtx_${lg}.ts`);
  let text = fs.readFileSync(file, 'utf8');
  const { out: dict, bad } = V.load(lg);
  let filled = 0, added = 0, addedTr = 0;
  const present = new Set();
  // 1) riempire le voci esistenti
  text = text.replace(reCtx, (whole, body) => {
    const name = ctxName(body);
    const nb = body.replace(new RegExp(reMsg.source, 'g'), (mw, ws, num, b) => {
      present.add(k(name, b));
      if (num || !isActive(b)) return mw;
      const t = /<translation type="unfinished">([\s\S]*?)<\/translation>|<translation type="unfinished"\/>/.exec(b);
      if (!t || (t[1] || '').trim()) return mw;
      const tr = dict.get(srcOf(b));
      if (tr == null) return mw;
      filled++;
      return ws + '<message>' + b.replace(t[0], trElem(false, tr)) + '</message>';
    });
    return '<context>' + nb + '</context>';
  });
  // 2) aggiungere le voci mancanti
  const addByCtx = new Map();
  for (const c of itCtx) for (const x of c.msgs) {
    if (present.has(k(c.name, x.body))) continue;
    const tr = x.numerus ? null : dict.get(srcOf(x.body));
    let b = x.body.replace(/\s*<translatorcomment>[\s\S]*?<\/translatorcomment>/, '');
    b = b.replace(/<translation(?: type="\w+")?>[\s\S]*?<\/translation>|<translation(?: type="\w+")?\/>/, trElem(x.numerus, tr));
    const blk = `\n    <message${x.numerus ? ' numerus="yes"' : ''}>${b}</message>`;
    if (!addByCtx.has(c.name)) addByCtx.set(c.name, []);
    addByCtx.get(c.name).push(blk); added++; if (tr != null) addedTr++;
  }
  text = text.replace(reCtx, (whole, body) => {
    const name = ctxName(body); const a = addByCtx.get(name);
    if (!a) return whole;
    addByCtx.delete(name);
    return '<context>' + body.replace(/\s*$/, '') + a.join('') + '\n</context>';
  });
  let tail = '';
  for (const [name, a] of addByCtx) tail += `<context>\n    <name>${T.esc(name)}</name>${a.join('')}\n</context>\n`;
  if (tail) text = text.replace(/<\/TS>\s*$/, tail + '</TS>\n');
  fs.writeFileSync(file, text);
  report[lg] = { dizionario: dict.size, scartate: bad.length, riempite: filled, aggiunte: added, aggiunteTradotte: addedTr };
  console.log(lg, JSON.stringify(report[lg]));
}
