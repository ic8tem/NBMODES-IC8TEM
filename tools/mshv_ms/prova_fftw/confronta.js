// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 809, IC8TEM: «occhio che non voglio erodere le decodifiche»): stesse registrazioni al decoder MSHV
// con la FFTW di oggi e con quella nuova, a turno. FFTW sceglie il piano misurando il tempo, quindi gli ultimi bit possono
// cambiare anche fra due giri uguali: per questo ogni programma gira piu' volte.
// Uso: node confronta.js <banco di oggi> <banco nuovo> <giri> <uscita.md> <ft8|ft4> <messaggi.txt o -> <file.wav ...>
// Esce con 1 se un messaggio trovato in tutti i giri di oggi manca in anche un solo giro nuovo.
'use strict';
const fs = require('fs'), path = require('path'), {spawnSync} = require('child_process');
const [today, next, times, out, mode, truthFile, ...wavs] = process.argv.slice(2);
if (!wavs.length || !(times > 0)) {console.error('uso: vedi in testa al file'); process.exit(2);}

function run(exe) {
  const r = spawnSync(exe, [...(mode === 'ft4' ? ['--ft4'] : []), ...wavs], {encoding: 'latin1', maxBuffer: 1 << 28, timeout: 1800000});
  if (r.error || r.status !== 0) throw new Error(`${exe}: ${r.error || 'uscita ' + r.status + ' ' + r.signal}\n${r.stderr}`);
  const res = {msgs: new Set(), rows: [], ms: 0, periods: 0};
  for (const line of r.stdout.split(/\r?\n/)) {
    const c = line.split('\t');
    if (c[0] === 'L') {
      const file = path.basename(c[1]);
      res.msgs.add(file + '\t' + c[2].split('|')[4].trim().replace(/\s+/g, ' '));
      res.rows.push(file + '\t' + c[2]);
    }
    if (c[0] === 'S') {res.periods = +c[1]; res.ms = +c[3];}
  }
  res.rows = res.rows.sort().join('\n');
  if (res.periods !== wavs.length) throw new Error(`${exe}: ${res.periods} periodi su ${wavs.length}`);
  return res;
}
const a = [], b = [];
for (let i = 0; i < +times; ++i) {   // a turno, e una volta comincia uno e una volta l'altro
  if (i % 2) {b.push(run(next)); a.push(run(today));} else {a.push(run(today)); b.push(run(next));}
}
const every = l => [...l[0].msgs].filter(m => l.every(r => r.msgs.has(m)));
const some = l => new Set(l.flatMap(r => [...r.msgs]));
const lost = every(a).filter(m => !b.every(r => r.msgs.has(m)));
const gained = every(b).filter(m => !some(a).has(m));
const med = l => {const s = l.map(r => r.ms).sort((x, y) => x - y), k = s.length >> 1; return s.length % 2 ? s[k] : (s[k - 1] + s[k]) / 2;};
const truth = truthFile === '-' ? null : new Set(fs.readFileSync(truthFile, 'latin1').split(/\r?\n/).filter(Boolean));
const row = (name, l) => {
  const all = every(l), n = l.map(r => r.msgs.size).join(' / ');
  const good = truth ? `${all.filter(m => truth.has(m)).length} | ${[...some(l)].filter(m => !truth.has(m)).length}` : '- | -';
  return `| ${name} | ${n} | ${all.length} | ${good} | ${new Set(l.map(r => r.rows)).size === 1 ? 'si' : 'no'} | ${l.map(r => r.ms).join(' / ')} | ${med(l)} |`;
};
const same = new Set([...a, ...b].map(r => r.rows)).size === 1;
const text = [`### ${mode.toUpperCase()}: ${wavs.length} periodi, ${times} giri per libreria`, '',
  '| FFTW | Messaggi a ogni giro | In tutti i giri | Giusti | Falsi (in un giro qualsiasi) | Giri uguali fra loro | ms a ogni giro | ms, mediana |',
  '|---|---|---|---|---|---|---|---|', row('oggi', a), row('nuova', b), '',
  `Tempo della nuova: ${((med(b) / med(a) - 1) * 100).toFixed(1)}%. Righe identiche anche in dB, tempo e frequenza: ${same ? 'si' : 'no'}.`, '',
  lost.length ? `**DA SCARTARE: ${lost.length} messaggi di oggi mancano almeno una volta.**` : '**Nessun messaggio perso.**',
  ...lost.slice(0, 40).map(m => '- perso: ' + m.replace('\t', ' ')), ...gained.slice(0, 40).map(m => '- in piu\': ' + m.replace('\t', ' ')), ''].join('\n');
console.log(text);
fs.appendFileSync(out, text + '\n');
if (!every(a).length) {console.error('nessuna riga trovata: prova non valida'); process.exit(1);}
process.exit(lost.length ? 1 : 0);
