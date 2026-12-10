// voce 112: prepara l'ini di prova di prova-v112 partendo da quello (di prova) di prova-v132 e mette in [NBM] le chiavi
// della FT8 Activity. Uso: node foto-v112-ini.js <base.ini> <ini> <chiave=valore>...
const fs = require('fs');
const [base, out, ...kv] = process.argv.slice(2);
const keys = kv.map(s => s.split('=')[0]);
const BS = String.fromCharCode(92);   // barra rovesciata delle chiavi annidate (Activity\Confine)
let lines = fs.readFileSync(base, 'utf8').split(/\r?\n/);
let grp = '';
lines = lines.filter(l => {
  const m = l.match(/^\[(.*)\]$/);
  if (m) {grp = m[1]; return true;}
  const k = l.split('=')[0];
  return !(grp === 'NBM' && (keys.includes(k) || k.startsWith('Activity' + BS) || k.startsWith('Ft8Activity')));
});
const i = lines.indexOf('[NBM]');
if (i < 0) lines.push('[NBM]', ...kv); else lines.splice(i + 1, 0, ...kv);
fs.writeFileSync(out, lines.join('\n'));
