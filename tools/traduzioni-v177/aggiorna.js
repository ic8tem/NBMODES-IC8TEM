// IC8TEM-Claude (10/12, voce 177): porto in node di tools/update-translations.py (sulla macchina non c'e' Python).
// Aggiorna translations/wsjtx_*.ts con lupdate-qt5 SENZA perdere traduzioni; stesse prudenze dello script Python:
// - sorgenti identici a quelli di CMake (Sources.cmake + widgets/mainwindow_qso.cpp), -I della radice;
// - euristiche di lupdate spente (sametext, similartext, number), MAI -no-obsolete;
// - le voci che PRIMA erano attive con testo e che lupdate segna vanished/obsolete tornano al tipo di prima
//   solo se il testo inglese e' ancora nei sorgenti (stringhe dietro funzioni di comodo come T());
// - controlli per file: finite non perse, testi tradotti non cambiati, voci nuove unfinished e vuote,
//   xmllint --noout; se un controllo fallisce si rimettono TUTTI i .ts dalla copia di sicurezza.
// Uso (dalla radice del repo): node tools/traduzioni-v177/aggiorna.js <cartella copia> [lingua ...]
const fs = require('fs'), path = require('path'), cp = require('child_process');
const T = require('../traduzioni-v108/tslib');
const ROOT = path.resolve(__dirname, '..', '..');
const BIN = 'C:/msys64/ucrt64/bin';
const LISTS = ['wsjt_qt_CXXSRCS', 'wsjtx_CXXSRCS', 'wsjt_qt_UISRCS', 'wsjtx_UISRCS'];
const EXTRA = ['widgets/mainwindow_qso.cpp'];
const backup = path.resolve(process.argv[2] || '');
if (!process.argv[2]) { console.error('uso: node aggiorna.js <cartella copia> [lingue]'); process.exit(2); }
process.chdir(ROOT);
const langs = process.argv.slice(3);
const tsFiles = langs.length ? langs.map(l => `translations/wsjtx_${l}.ts`)
  : fs.readdirSync('translations').filter(f => /^wsjtx_.*\.ts$/.test(f)).sort().map(f => 'translations/' + f);

function cmakeSources() {
  let txt = fs.readFileSync('CMake/Sources.cmake', 'utf8').replace(/#[^\n]*/g, '');
  const out = [];
  const re = /(set|list)\s*\(\s*(APPEND\s+)?(\w+)([\s\S]*?)\)/g; let m;
  while ((m = re.exec(txt))) {
    if (!LISTS.includes(m[3])) continue;
    for (const tok of m[4].split(/\s+/).filter(Boolean)) {
      if (tok.startsWith('$') || out.includes(tok)) continue;
      if (fs.existsSync(tok)) out.push(tok); else console.log('  (manca nel repo, saltato: ' + tok + ')');
    }
  }
  for (const t of EXTRA) if (!out.includes(t) && fs.existsSync(t)) out.push(t);
  return out;
}

// chiave -> {type, text}
function snapshot(file) {
  const d = new Map();
  for (const c of T.parse(fs.readFileSync(file, 'utf8'))) for (const m of c.msgs) {
    let text = m.trans;
    if (m.numerus) { const p = (m.forms || []).slice(); while (p.length && p[p.length - 1] === '') p.pop(); text = p.join(''); }
    d.set(T.key(c.ctx, m), { type: m.type, text, numerus: m.numerus });
  }
  return d;
}
const activeWithText = o => (o.type === '' || o.type === 'unfinished') && o.text.trim() !== '';
const finished = d => new Set([...d].filter(([k, o]) => o.type === '' && o.text.trim()).map(([k]) => k));

// testi presenti nei sorgenti (piu' l'intestazione accanto a ogni .cpp)
function codeTexts(srcs) {
  const files = srcs.slice();
  for (const s of srcs) for (const ext of ['.hpp', '.h']) {
    const h = s.replace(/\.[^./]+$/, '') + ext;
    if (fs.existsSync(h) && !files.includes(h)) files.push(h);
  }
  const code = [], ui = [];
  for (const f of files) { try { (f.endsWith('.ui') ? ui : code).push(fs.readFileSync(f, 'utf8')); } catch (e) {} }
  const C = code.join('\n').replace(/"\s*(?:u8|L|u|U)?"/g, ''), U = ui.join('\n');
  const cache = new Map();
  return s => {
    if (!cache.has(s)) {
      const c = s.replace(/\\/g, '\\\\').replace(/"/g, '\\"').replace(/\n/g, '\\n');
      const u = s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
      cache.set(s, C.includes('"' + c + '"') || U.includes('>' + u + '<') || U.includes('>' + u.replace(/"/g, '&quot;') + '<'));
    }
    return cache.get(s);
  };
}

const KEY_RE = /^((Ctrl|Shift|Alt|Meta)\+)+\S+$/;
function restore(file, before, inCode) {
  const src = fs.readFileSync(file, 'utf8');
  let restored = 0; const dead = new Set();
  const out = src.replace(/<context>[\s\S]*?<\/context>/g, ctext => {
    const ctx = T.unesc((/<name>([\s\S]*?)<\/name>/.exec(ctext) || [, ''])[1]);
    return ctext.replace(/<message[^>]*>[\s\S]*?<\/message>/g, mtext => {
      const source = T.unesc((/<source>([\s\S]*?)<\/source>/.exec(mtext) || [, ''])[1]);
      const cm = /<comment>([\s\S]*?)<\/comment>/.exec(mtext);
      const k = ctx + '\u0001' + source + '\u0001' + (cm ? T.unesc(cm[1]) : '');
      const old = before.get(k);
      const tm = /<translation type="(vanished|obsolete)">/.exec(mtext);
      if (!tm) {
        // scorciatoie da tastiera rimesse attive da lupdate: restano vanished come prima
        if (!mtext.includes('<translation>') || !mtext.includes('+')) return mtext;
        if (old && (old.type === 'vanished' || old.type === 'obsolete') && KEY_RE.test(source)) {
          restored++; return mtext.replace('<translation>', `<translation type="${old.type}">`);
        }
        return mtext;
      }
      if (!old || !activeWithText(old)) return mtext;
      if (!inCode(source)) { dead.add(k); return mtext; }
      restored++;
      const tag = old.type === '' ? '<translation>' : '<translation type="unfinished">';
      return mtext.slice(0, tm.index) + tag + mtext.slice(tm.index + tm[0].length);
    });
  });
  if (out !== src) fs.writeFileSync(file, out);
  return { restored, dead };
}

fs.mkdirSync(backup, { recursive: true });
const before = new Map();
for (const ts of tsFiles) { fs.copyFileSync(ts, path.join(backup, path.basename(ts))); before.set(ts, snapshot(ts)); }
const srcs = cmakeSources();
const inCode = codeTexts(srcs);
const lst = path.join(backup, 'lupdate-files.lst');
fs.writeFileSync(lst, srcs.join('\n') + '\n');
console.log('sorgenti (come CMake): ' + srcs.length + ' file');
const r = cp.spawnSync(BIN + '/lupdate-qt5.exe', ['-I', '.', '@' + lst, '-locations', 'absolute',
  '-disable-heuristic', 'sametext', '-disable-heuristic', 'similartext', '-disable-heuristic', 'number', '-ts', ...tsFiles],
  { encoding: 'utf8', maxBuffer: 1 << 28 });
fs.writeFileSync(path.join(backup, 'lupdate.log'), (r.stdout || '') + (r.stderr || ''));
if (r.status !== 0) { console.error('lupdate fallito (' + r.status + ')'); process.exit(1); }

const failed = [];
for (const ts of tsFiles) {
  const b = before.get(ts);
  const { restored, dead } = restore(ts, b, inCode);
  const deadFin = new Set([...dead].filter(k => b.get(k).type === ''));
  const after = snapshot(ts);
  const fb = finished(b), fa = finished(after);
  const errs = [];
  const lost = [...fb].filter(k => !fa.has(k) && !deadFin.has(k));
  if (lost.length) errs.push(lost.length + ' finite perse, es. ' + JSON.stringify(lost[0]));
  const changed = [...b].filter(([k, o]) => after.has(k) && after.get(k).text !== o.text);
  if (changed.length) errs.push(changed.length + ' testi cambiati, es. ' + JSON.stringify(changed[0][0]));
  const nuove = [...after.keys()].filter(k => !b.has(k));
  const badNew = nuove.filter(k => after.get(k).type !== 'unfinished' || after.get(k).text.trim());
  if (badNew.length) errs.push(badNew.length + ' voci nuove non vuote, es. ' + JSON.stringify(badNew[0]));
  const x = cp.spawnSync(BIN + '/xmllint.exe', ['--noout', ts], { encoding: 'utf8' });
  if (x.status !== 0) errs.push('xmllint: ' + (x.stderr || '').slice(0, 200));
  const unfB = [...b.values()].filter(o => o.type === 'unfinished').length;
  const unfA = [...after.values()].filter(o => o.type === 'unfinished').length;
  console.log(`${ts.padEnd(30)} finite ${fb.size}->${fa.size} unfinished ${unfB}->${unfA} nuove ${nuove.length} ripristinate ${restored} morte ${dead.size}` + (errs.length ? '  ERRORE: ' + errs.join('; ') : ''));
  if (errs.length) failed.push(ts);
}
if (failed.length) {
  for (const ts of tsFiles) fs.copyFileSync(path.join(backup, path.basename(ts)), ts);
  console.error('controlli falliti su ' + failed.join(' ') + ': tutti i .ts rimessi dalla copia');
  process.exit(1);
}
console.log('OK: ' + tsFiles.length + ' file aggiornati');
