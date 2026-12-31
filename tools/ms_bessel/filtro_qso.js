// Voce 907: somma delle ripetizioni dentro lo stesso ping (candidati R di banco_fsk_filtro), solo messaggi interi coi due
// nominativi del QSO (il mio e quello del DX = i primi due del primo messaggio vero). node filtro_qso.js file...
const fs = require('fs'), scene = [];
for (const x of process.argv.slice(2)) {
  let c = [];
  for (const l of fs.readFileSync(x, 'utf8').split(/\r?\n/)) {
    let m = l.match(/^C (\w) (\d) (\d) (\S+) (\S+) (\d+) (\d+) (\d+) per (\d+)\|(.*)\|(.*)$/);
    if (m) {
      const t = m[10].split(' '), v = m[11].split(' ');
      if (m[1] === 'R' && v.length >= 2 && v[0] !== 'CQ' && t[0] === v[0] && t[1] === v[1])
        c.push({ok: +m[2], gia: +m[3], p: +m[4], d: +m[5], f: +m[6], t: m[10], v: m[11]});
    }
    m = l.match(/^FINE (.*?) \| righe oggi (\d+) giuste (\d+) sbagliate (\d+).*letti (\d+) \| cicli.* (\d+)$/);
    if (m) {scene.push({nome: m[1], letti: +m[5], c}); c = [];}
  }
}
const letti = scene.reduce((s, x) => s + x.letti, 0);
for (const d of [0, 1, 2, 3, 4, 5, 6, 8]) for (const f of [0, 4, 8]) {
  let g = 0, n = 0;
  for (const s of scene) for (const x of s.c) if (x.d >= d && x.f >= f) {if (!x.ok) ++n; else if (!x.gia) ++g;}
  console.log(`distacco >= ${d}, finestra >= ${f}: in piu' ${g}, false ${n} (letti oggi ${letti})`);
}
for (const s of scene) {
  const v = s.c.filter(x => !x.ok);
  console.log(`${s.nome} | letti oggi ${s.letti} | in piu' ${s.c.filter(x => x.ok && !x.gia).length}, false ${v.length}`);
  for (const x of v) console.log(`   falsa: ${x.t} (vero ${x.v}) distacco ${x.d} finestra ${x.f}`);
}
