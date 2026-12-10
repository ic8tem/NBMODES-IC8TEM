// IC8TEM-Claude (10/12, voce 177): «voci senza contesto». In wsjtx_it.ts ci sono voci attive senza <location>:
// lo stesso testo inglese e' in un altro contesto (lupdate perde lo spazio dei nomi: «IcomLanCore» invece di
// «nbm::IcomLanCore», o il testo e' passato da Configuration a configuration_dialog). A runtime tr() cerca il
// contesto della classe vera, quindi la traduzione deve stare in TUTTI e due. Senza toccare il C++: in ogni lingua,
// per i testi di queste coppie, una voce non finita e vuota prende la traduzione finita dello stesso testo
// nell'altro contesto della coppia (mai il contrario, mai sovrascritture).
// Uso: node contesti.js <cartella translations> [--scrivi] [lingue]
const fs = require('fs'), path = require('path'); const T = require('../traduzioni-v108/tslib');
const dir = process.argv[2]; const write = process.argv.includes('--scrivi');
const langs = process.argv.slice(3).filter(a => a !== '--scrivi');
// coppie dall'italiano: testo senza posizione nel contesto A e con posizione nel contesto B
const it = T.parse(fs.readFileSync(path.join(dir, 'wsjtx_it.ts'), 'utf8'));
const pairs = new Map(); // source\u0001comment -> Set di contesti coinvolti
const withLoc = new Map();
for (const c of it) for (const m of c.msgs) if (T.active(m) && m.files.length) { const s = m.source + '\u0001' + (m.comment || ''); if (!withLoc.has(s)) withLoc.set(s, new Set()); withLoc.get(s).add(c.ctx); }
for (const c of it) for (const m of c.msgs) if (T.active(m) && !m.files.length && !m.numerus) {
  const s = m.source + '\u0001' + (m.comment || ''); const others = withLoc.get(s); if (!others) continue;
  if (!pairs.has(s)) pairs.set(s, new Set()); pairs.get(s).add(c.ctx); for (const o of others) pairs.get(s).add(o);
}
// stessa traduzione italiana nei due contesti, oppure stesso nome di classe a meno di «nbm::» e «::impl»:
// cosi' «Call» di nbm::KstDialog non prende per sbaglio il «Call» (verbo?) di MainWindow
const itTr = new Map();
for (const c of it) for (const m of c.msgs) if (T.active(m) && !m.numerus && m.type === '' && m.trans.trim()) itTr.set(m.source + '\u0001' + (m.comment || '') + '\u0002' + c.ctx, m.trans);
const norm = c => c.replace(/^nbm::/, '').replace(/::impl$/, '');
const compatible = (s, a, b) => norm(a) === norm(b) || (itTr.has(s + '\u0002' + a) && itTr.get(s + '\u0002' + a) === itTr.get(s + '\u0002' + b));
const files = (langs.length ? langs.map(l => `wsjtx_${l}.ts`) : fs.readdirSync(dir).filter(f => /^wsjtx_.*\.ts$/.test(f)).sort());
for (const f of files) {
  if (/wsjtx_en(_GB)?\.ts$/.test(f)) continue;
  const file = path.join(dir, f); let text = fs.readFileSync(file, 'utf8');
  // traduzioni finite per (testo, contesto)
  const fin = new Map();
  for (const c of T.parse(text)) for (const m of c.msgs) if (T.active(m) && m.type === '' && !m.numerus && m.trans.trim()) fin.set(m.source + '\u0001' + (m.comment || '') + '\u0002' + c.ctx, m.trans);
  let n = 0;
  text = text.replace(/<context>([\s\S]*?)<\/context>/g, (whole, body) => {
    const ctx = T.unesc((/<name>([\s\S]*?)<\/name>/.exec(body) || [, ''])[1]);
    return '<context>' + body.replace(/<message>([\s\S]*?)<\/message>/g, (mw, b) => {
      const tm = /<translation type="unfinished"><\/translation>|<translation type="unfinished"\/>/.exec(b); if (!tm) return mw;
      const src = T.unesc((/<source>([\s\S]*?)<\/source>/.exec(b) || [, ''])[1]);
      const cm = /<comment>([\s\S]*?)<\/comment>/.exec(b); const s = src + '\u0001' + (cm ? T.unesc(cm[1]) : '');
      const set = pairs.get(s); if (!set || !set.has(ctx)) return mw;
      let tr = null; for (const o of set) if (o !== ctx && fin.has(s + '\u0002' + o)) { tr = fin.get(s + '\u0002' + o); break; }
      if (tr == null) return mw;
      n++; return '<message>' + b.replace(tm[0], '<translation>' + T.esc(tr) + '</translation>') + '</message>';
    }) + '</context>';
  });
  if (write && n) fs.writeFileSync(file, text);
  console.log(f, 'coppie', pairs.size, 'riempite', n);
}
