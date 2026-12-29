// IC8TEM-Claude (29/12, voce 826, IK0XBX): ricava la scheda dell'IC-7610 dal capitolo del manuale.
// Uso: node scheda-ic7610.js manuale-it.md  ->  manuale-ic7610-it.md. Il testo si cambia solo nel manuale.
const fs = require('fs');
const src = process.argv[2];
const lang = src.replace(/^.*manuale-(.*)\.md$/, '$1');
const s = fs.readFileSync(src, 'utf8');
const m = /<!-- scheda ic7610: inizio -->\n([\s\S]*?)<!-- scheda ic7610: fine -->/.exec(s);
if (!m) { console.error(src + ': manca il capitolo'); process.exit(1); }
const body = m[1].replace(/<!-- solo nel manuale -->[\s\S]*?<!-- fine -->/g, '')
  .replace(/^## (.*)$/m, '').replace(/^### /gm, '# ').trim();
const title = /^## (.*)$/m.exec(m[1])[1];
const toc = /toc-title: *"([^"]*)"/.exec(s)[1];
fs.writeFileSync('manuale-ic7610-' + lang + '.md',
  '---\ntitle: "' + title + '"\nsubtitle: "NBMODES-IC8TEM"\nlang: ' + /^lang: *(.*)$/m.exec(s)[1] + '\ntoc-title: "' + toc
  + '"\n---\n\n<!-- File ricavato da ' + src.replace(/^.*[\\/]/, '') + ' con scheda-ic7610.js: non modificarlo a mano -->\n\n' + body + '\n');
