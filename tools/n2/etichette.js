// IC8TEM-Claude (11/12, voce 11, IC8TEM: «Addestramento con REGISTRAZIONI VERE»): etichette vera/falsa per le
// decodifiche dei WAV veri, dal registro ALL.TXT del mese (copia!) e dall'elenco LoTW. Nessun dato nel repository.
//   node etichette.js --righe righe.tsv --all ALL.TXT[,ALTRO.TXT] --lotw lotw-user-activity.csv --mio IC8TEM > etichette.tsv
// righe.tsv: «aammgg_hhmmss<TAB>riga del decoder» (nome del WAV e riga di nbmodes-decoder --ft8, vedi LEGGIMI.md).
// Con --da-all N si aggiungono anche le righe ricevute FT8/FT4 dei registri (le decodifiche in aria degli stessi
// segnali: fase tardiva, a priori e MSHV compresi, dove stanno quasi tutte le false), tutte le false e una vera ogni N.
// Regola (il mittente e' il secondo nominativo, o il primo dopo CQ):
//   1 = vera:  il mittente e' nel registro in almeno 2 ALTRI periodi entro 3 ore (le stazioni vere chiamano di nuovo);
//   0 = falsa: il mittente non e' mai nel registro del mese fuori da quel periodo e non e' ne' nell'elenco LoTW ne' in
//       CALL3.TXT (--call3: 1,3 milioni di nominativi veri; una stazione vera sentita una volta sola di solito c'e');
//   le altre righe sono incerte e restano fuori. Le righe con il mio nominativo non si giudicano mai.
'use strict';
const fs = require ('fs');
const arg = (k, d) => {const i = process.argv.indexOf ('--' + k); return i > 0 ? process.argv[i + 1] : d;};
const righe = arg ('righe'), allFiles = (arg ('all') || '').split (',').filter (Boolean);
const lotwFile = arg ('lotw'), call3File = arg ('call3'), mio = (arg ('mio') || '').toUpperCase ();
if (!righe || !allFiles.length) {console.error ('uso: --righe --all [--lotw] [--mio]'); process.exit (2);}

const STD = /^[A-Z0-9]{1,2}[0-9][A-Z]{1,4}$|^[0-9][A-Z][0-9][A-Z]{1,3}$/;
const bare = (s) => s.replace (/[<>]/g, '');
const base = (c) => {c = bare (c); if (c.includes ('/')) c = c.split ('/').reduce ((a, b) => (b.length > a.length ? b : a)); return c;};
const epoch = (t) => Date.UTC (2000 + +t.slice (0, 2), +t.slice (2, 4) - 1, +t.slice (4, 6), +t.slice (7, 9), +t.slice (9, 11), +t.slice (11, 13)) / 1000;

// mittente come n2Features: dopo CQ (e CQ DX / CQ NA ...) il primo nominativo, altrimenti il secondo
function sender (msg)
{
  const w = msg.trim ().split (/\s+/);
  const cq = w[0] === 'CQ';
  let words = cq ? w.slice (1) : w;
  if (cq && words.length >= 2 && !STD.test (bare (words[0])) && words[0].length <= 4 && /^[A-Z]+$/.test (words[0])) words = words.slice (1);
  return cq ? words[0] || '' : words[1] || '';
}

// registro: nominativo -> periodi (secondi) in cui compare in qualunque posizione, righe ricevute FT8/FT4
const seen = new Map ();
const reAll = /^(\d{6}_\d{6})\s+[\d.]+\s+Rx\s+(FT8|FT4)\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+(.*)$/;
const daAll = +(arg ('da-all') || 0);
const fromAll = [];
for (const f of allFiles)
  for (const l of fs.readFileSync (f, 'latin1').split (/\r?\n/))
    {
      const m = reAll.exec (l);
      if (!m) continue;
      const t = epoch (m[1]);
      if (daAll) fromAll.push (m[1] + '\t' + m[1].slice (7) + ' ' + m[3].padStart (3) + ' ' + m[4].padStart (4) + ' '
                               + m[5].padStart (4) + ' ~  ' + m[6].trimEnd ());
      for (const tok of m[6].replace (/\s{2,}.*$/, '').split (/\s+/))
        {
          const c = base (tok);
          if (!STD.test (c)) continue;
          let s = seen.get (c);
          if (!s) seen.set (c, s = new Set ());
          s.add (t);
        }
    }
const lotw = new Set ();
if (lotwFile) for (const l of fs.readFileSync (lotwFile, 'latin1').split (/\r?\n/)) {const c = l.split (',')[0]; if (c) lotw.add (base (c.trim ()));}
if (call3File)
  for (const l of fs.readFileSync (call3File, 'latin1').split (/\r?\n/))
    {
      if (l.startsWith ('//')) continue;
      const c = l.split (',')[0];
      if (c) lotw.add (base (c.trim ().toUpperCase ()));
    }

const reLine = /^\s*\d+\s+-?\d+\s+-?[\d.]+\s+\d+\s+~\s+(.*?)\s*$/;
let n1 = 0, n0 = 0, nu = 0, k = 0;
const rows = fs.readFileSync (righe, 'latin1').split (/\r?\n/).map ((r) => [r, 'wav']).concat (fromAll.map ((r) => [r, 'all']));
for (const [r, src] of rows)
  {
    const tab = r.indexOf ('\t');
    if (tab < 0) continue;
    const wav = r.slice (0, tab), line = r.slice (tab + 1).trimEnd ();
    const m = reLine.exec (line);
    if (!m) continue;
    const msg = m[1].replace (/\s{2,}(\?|a\d|\?\s+a\d)\s*$/, '');
    if (mio && msg.split (/\s+/).some ((t) => base (t) === mio)) continue;
    const s = sender (msg);
    if (!s || s.startsWith ('<')) {++nu; continue;}
    const c = base (s);
    if (!STD.test (c)) {++nu; continue;}
    const t = epoch (wav.slice (0, 13));
    const periods = [...(seen.get (c) || [])];
    const near = periods.filter ((p) => Math.abs (p - t) <= 3 * 3600 && Math.abs (p - t) >= 10).length;
    const elsewhere = periods.filter ((p) => Math.abs (p - t) >= 10).length;
    let y = null;
    if (near >= 2) y = 1;
    else if (elsewhere === 0 && !lotw.has (c)) y = 0;
    if (y === null) {++nu; continue;}
    if (src === 'all' && y === 1 && (++k % daAll) !== 0) continue;
    if (y) ++n1; else ++n0;
    process.stdout.write (y + '\t' + line + '\t' + src + '\t' + wav + '\n');
  }
console.error (`vere ${n1}, false ${n0}, incerte (fuori) ${nu}`);
