// IC8TEM-Claude (31/12, voce 896, IC8TEM: «confronto di notte fra una versione e la precedente sulle stesse registrazioni»).
//   node confronto.js -prima <nbmodes-decoder.exe> -dopo <nbmodes-decoder.exe> -uscita <cartella> [-gruppi 20m-2,20m-4,ft4-banda]
//                     [-ore 0-8] [-max 200] [-fili 2] [-insieme 2] [-modi princ,tardiva]
// Lavora solo nelle ore date, a priorita' bassa, un blocco di 20 periodi alla volta, prima l'uno e poi l'altro; fuori orario aspetta e
// la notte dopo riprende da dove era. Scrive <uscita>/confronto.md dopo ogni blocco. Le registrazioni si leggono e basta; il decoder
// lavora in cartelle temporanee sue. Codice d'uscita: 0 nessuna riga credibile persa, 1 qualcuna persa, 2 errore.
// princ = decoder principale (FT8 a piu' fili, con memoria fra i periodi); tardiva = un processo per periodo, come la fase tardiva.
'use strict';
const fs = require('fs'), path = require('path'), { spawn } = require('child_process'), { leggi, confronta, tabella, inOrario } = require('./righe.js');
const a = process.argv.slice(2), opt = (k, d) => { const i = a.indexOf(k); return i < 0 ? d : a[i + 1]; };
const exe = { prima: opt('-prima'), dopo: opt('-dopo') }, uscita = opt('-uscita'), ore = opt('-ore', '0-8'), max = +opt('-max', 200);
if (!uscita || !exe.prima || !exe.dopo || !fs.existsSync(exe.prima) || !fs.existsSync(exe.dopo)) { console.error('uso: node confronto.js -prima <exe> -dopo <exe> -uscita <cartella> [-gruppi a,b] [-ore 0-8] [-max 200] [-fili 2] [-insieme 2]'); process.exit(2); }
const gruppi = opt('-gruppi', '20m-2,20m-4,ft8-banda,ft4-banda').split(','), modi = opt('-modi', 'princ,tardiva').split(',');
const giro = path.join(__dirname, '../banco888/giro.ps1'), dir = path.resolve(uscita).replace(/\\/g, '/');
const dormi = ms => new Promise(r => setTimeout(r, ms)), ora = () => new Date().toTimeString().slice(0, 5);
const lancia = (nome, modo, g, n) => new Promise((si, no) => {
  const p = spawn('pwsh', ['-NoProfile', '-File', giro, '-Exe', path.resolve(exe[nome]), '-Nome', `${nome}-${modo}`, '-Gruppi', g, '-Modo', modo, '-Max', String(n),
    '-Insieme', opt('-insieme', '2'), '-Fili', opt('-fili', '2'), '-Uscite', dir, '-Prio', 'Idle'], { stdio: ['ignore', 'ignore', 'pipe'], windowsHide: true });
  let e = ''; p.stderr.on('data', x => { e += x; }); p.on('error', no); p.on('close', c => c ? no(new Error(e.slice(0, 500) || `giro.ps1: codice ${c}`)) : si());
});
const file = (nome, modo, g) => `${dir}/${nome}-${modo}/${g}.jsonl`, dati = f => fs.existsSync(f) ? leggi(fs.readFileSync(f, 'utf8')) : new Map();
function rapporto(finito) {
  const T = [], D = [];
  for (const m of modi) for (const g of gruppi) { const r = confronta(dati(file('prima', m, g)), dati(file('dopo', m, g))); if (!r.periodi) continue; T.push([`${g} ${m}`, r]);
    for (const [t, v] of [['persa', r.perse], ['nuova dubbia', r.nuove.filter(x => !x.credibile)]]) for (const x of v) D.push(`- ${m}, ${t}: \`${x.f}\` ${x.m} (${x.db} dB, ${x.hz} Hz${x.lim ? ', «?»' : ''}${x.credibile ? ', credibile' : ''})`); }
  fs.writeFileSync(`${dir}/confronto.md`, `# Confronto fra due versioni\n\nPrima: \`${path.basename(exe.prima)}\`. Dopo: \`${path.basename(exe.dopo)}\`. ${finito ? 'Finito' : 'In corso'}, ore ${ora()}.\n\n${tabella(T)}\n\n«Credibile»: la stessa stazione si sente entro 10 Hz e 10 minuti in un altro periodo.\n\n## Righe da guardare\n\n${D.join('\n') || 'Nessuna.'}\n`);
  return T.some(([, r]) => r.errori) ? 2 : T.some(([, r]) => r.perse.some(x => x.credibile && !x.lim)) ? 1 : 0;
}
(async () => {
  fs.mkdirSync(dir, { recursive: true });
  for (const m of modi) for (const g of gruppi) for (let n = 20, fatti = -1; n < max + 20; n += 20) {
    while (!inOrario(ore, new Date().getHours())) await dormi(60000);
    const ordine = (n / 20) % 2 ? ['prima', 'dopo'] : ['dopo', 'prima'];   // cosi' il carico del PC pesa uguale sui due
    for (const nome of ordine) await lancia(nome, m, g, Math.min(n, max));
    rapporto(false);
    const ora2 = dati(file('dopo', m, g)).size; if (ora2 === fatti) break; fatti = ora2;   // registrazioni finite
  }
  const c = rapporto(true); console.log(`${dir}/confronto.md`); process.exit(c);
})().catch(e => { console.error(String(e.message || e)); process.exit(2); });
