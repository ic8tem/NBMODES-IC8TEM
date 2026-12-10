// Lettura semplice dei .ts di Qt (voce 108)
const fs = require('fs');
function unesc(s) {
  return s.replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&quot;/g, '"').replace(/&apos;/g, "'")
    .replace(/&#x([0-9a-fA-F]+);/g, (m, h) => String.fromCodePoint(parseInt(h, 16)))
    .replace(/&#([0-9]+);/g, (m, d) => String.fromCodePoint(parseInt(d, 10))).replace(/&amp;/g, '&');
}
function esc(s) {
  return s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
    .replace(/[\u0000-\u0008\u000b\u000c\u000e-\u001f]/g, c => '&#x' + c.charCodeAt(0).toString(16) + ';');
}
// restituisce [{ctx, msgs:[{raw, source, comment, numerus, type, trans, forms, start, end, files}]}]
function parse(text) {
  const out = [];
  const reCtx = /<context>([\s\S]*?)<\/context>/g;
  let m;
  while ((m = reCtx.exec(text))) {
    const body = m[1];
    const name = unesc((/<name>([\s\S]*?)<\/name>/.exec(body) || [, ''])[1]);
    const msgs = [];
    const reMsg = /<message( numerus="yes")?>([\s\S]*?)<\/message>/g;
    let mm;
    while ((mm = reMsg.exec(body))) {
      const b = mm[2];
      const source = unesc((/<source>([\s\S]*?)<\/source>/.exec(b) || [, ''])[1]);
      const cm = /<comment>([\s\S]*?)<\/comment>/.exec(b);
      const tm = /<translation(?: type="(\w+)")?>([\s\S]*?)<\/translation>|<translation(?: type="(\w+)")?\/>/.exec(b);
      let type = '', trans = '', forms = null;
      if (tm) {
        type = tm[1] || tm[3] || '';
        const inner = tm[2] || '';
        if (mm[1]) {
          forms = [];
          const rf = /<numerusform>([\s\S]*?)<\/numerusform>|<numerusform\/>/g; let f;
          while ((f = rf.exec(inner))) forms.push(unesc(f[1] || ''));
        } else trans = unesc(inner);
      }
      const files = []; const rl = /<location filename="([^"]*)"/g; let l;
      while ((l = rl.exec(b))) files.push(l[1]);
      msgs.push({ source, comment: cm ? unesc(cm[1]) : null, numerus: !!mm[1], type, trans, forms, files });
    }
    out.push({ ctx: name, msgs });
  }
  return out;
}
const key = (ctx, m) => ctx + '\u0001' + m.source + '\u0001' + (m.comment || '');
const active = m => m.type !== 'vanished' && m.type !== 'obsolete';
const done = m => m.type !== 'unfinished' && (m.numerus ? (m.forms || []).some(f => f.trim()) : m.trans.trim() !== '');
const hasText = m => (m.numerus ? (m.forms || []).some(f => f.trim()) : m.trans.trim() !== '');
module.exports = { parse, key, active, done, hasText, esc, unesc };
