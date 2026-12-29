// Voce 823 seguito: soglie del controllo. node filtro.js cerca file...   |   node filtro.js prova <R|S|RS> <prove> <distacco> <finestra> <ping> file...
const fs = require('fs'), a = process.argv.slice(2), fisso = a[0] === 'prova';
const cond = fisso ? {tipo: a[1], p: +a[2], d: +a[3], f: +a[4], n: +a[5]} : null, files = a.slice(fisso ? 6 : 1);
const scene = [];
for (const x of files) {
  let c = [];
  for (const l of fs.readFileSync(x, 'utf8').split(/\r?\n/)) {
    let m = l.match(/^C (\w) (\d) (\d) (\S+) (\S+) (\d+) (\d+) (\d+) per (\d+)\|(.*)\|(.*)$/);
    if (m) c.push({tipo: m[1], ok: +m[2], gia: +m[3], p: +m[4], d: +m[5], f: +m[6], n: +m[7], t: m[10], v: m[11]});
    m = l.match(/^FINE (.*?) \| righe oggi (\d+) giuste (\d+) sbagliate (\d+).*letti (\d+) \| cicli.* (\d+)$/);
    if (m) {scene.push({nome: m[1], righe: +m[2], sb: +m[4], letti: +m[5], cicli: +m[6], c}); c = [];}
  }
}
const passa = (s, q) => s.c.filter(x => q.tipo.includes(x.tipo) && x.p >= q.p && x.d >= q.d && x.f >= q.f && x.n >= (x.tipo === 'S' ? q.n : 1));
const conta = q => {let g = 0, f = 0; for (const s of scene) for (const x of passa(s, q)) if (!x.ok) ++f; else if (!x.gia) ++g; return [g, f];};
if (fisso) {
  for (const s of scene) {const v = passa(s, cond); console.log(`${s.nome} | oggi letti ${s.letti}, righe ${s.righe}, sbagliate ${s.sb} | in piu' ${v.filter(x => x.ok && !x.gia).length}, false ${v.filter(x => !x.ok).length} | ms CPU a periodo ${(s.cicli / 3.6e6).toFixed(1)}`);
    for (const x of v.filter(x => !x.ok)) console.log(`   falsa: ${x.t} (vero ${x.v}) prove ${x.p} distacco ${x.d} finestra ${x.f} ping ${x.n}`);}
  console.log('TOTALE in piu, false:', conta(cond).join(' '), 'letti oggi', scene.reduce((s, x) => s + x.letti, 0), 'sbagliate oggi', scene.reduce((s, x) => s + x.sb, 0));
} else for (const tipo of ['R', 'S']) {
  const best = {};
  for (const p of [0, 5, 10, 15, 20, 30, 40, 60, 80, 90, 100, 110, 120, 130, 140, 150]) for (const d of [0, 1, 2, 3, 4, 5, 6, 8, 10]) for (const f of [0, 2, 3, 4, 5, 6, 8, 10]) for (const n of tipo === 'S' ? [2, 3, 4, 5, 6, 7, 8] : [1]) {
    const q = {tipo, p, d, f, n}, [g, fa] = conta(q);
    if (!best[fa] || g > best[fa].g) best[fa] = {g, ...q};
  }
  console.log(tipo); let m = -1;
  for (const k of Object.keys(best).map(Number).sort((x, y) => x - y)) if (best[k].g > m) {m = best[k].g; console.log(`  false ${k}: in piu' ${m}  prove ${best[k].p} distacco ${best[k].d} finestra ${best[k].f} ping ${best[k].n}`);}
}
