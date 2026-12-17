#!/usr/bin/env node
// Recupero dei QSO finiti ma assenti dal registro, per NBMODES-IC8TEM.
// Legge SOLO (mai scrive) ALL.TXT, registro verboso e ADIF; scrive un ADIF nuovo
// coi soli QSO mancanti e un elenco leggibile con le prove. Lavorare su copie.
//
// --copia: una copia precedente del registro (per esempio nbmodes_log.adi.prima-di-modifica).
// I QSO che stanno li' e non piu' nel registro escono col record originale, completo.
//
// node recupera-qso.mjs --call <nominativo> --grid <locatore> --adif <registro.adi>
//      --out <cartella> [--copia <vecchio-registro.adi>] [--minuti 10] [--fino AAAA-MM-GGTHH:MM] <ALL.TXT | verboso.log ...>
import fs from 'node:fs';
import path from 'node:path';
import readline from 'node:readline';

const opt = {minuti: 10}, files = [];
for (let i = 2, a = process.argv; i < a.length; ++i)
  a[i].startsWith ('--') ? opt[a[i].slice (2)] = a[++i] : files.push (a[i]);
if (!opt.call || !opt.adif || !opt.out || !files.length) {
  console.error ('uso: --call X --grid Y --adif registro.adi --out cartella file...');
  process.exit (2);
}
const MY = opt.call.toUpperCase (), WIN = opt.minuti * 60000;
const LIMIT = opt.fino ? Date.parse (opt.fino + ':00Z') : Infinity;
const MS = new Set (['MSK144', 'JT6M', 'FSK441', 'FSK315', 'JTMS', 'ISCAT-A', 'ISCAT-B']);
const bare = c => c.replace (/[<>]/g, '').toUpperCase ();
// forma base: il pezzo piu' lungo con una cifra (EA5/IC8TEM -> IC8TEM)
const base = c => bare (c).split ('/').sort ((a, b) => b.length - a.length).find (p => /\d/.test (p)) || bare (c);
const isCall = c => /^(?=.*\d)(?=.*[A-Z])[A-Z0-9/]{3,11}$/.test (bare (c)) && !/^[A-R]{2}\d\d$/.test (bare (c));
const REP = /^R?[+-]\d\d$/, GRID = /^[A-R]{2}\d\d$/, END = /^(RR73|RRR|73)$/;
const BANDS = [[1.8, 2, '160m'], [3.5, 4, '80m'], [5, 5.5, '60m'], [7, 7.3, '40m'], [10.1, 10.15, '30m'], [14, 14.35, '20m'],
  [18, 18.2, '17m'], [21, 21.45, '15m'], [24.8, 25, '12m'], [28, 29.7, '10m'], [50, 54, '6m'], [70, 71, '4m'], [144, 148, '2m'],
  [430, 440, '70cm'], [1240, 1300, '23cm'], [10000, 10500, '3cm']];
const bandOf = f => (BANDS.find (b => f >= b[0] && f <= b[1]) || [])[2] || '';
// IC8TEM-Claude (17/12, voce 460, verifica 451 R5-14): una data rotta (QSO_DATE malformato nella copia) faceva lanciare
// RangeError a toISOString e lo strumento si fermava prima di elenco.txt
const iso = t => { const d = new Date (t); return isNaN (d) ? '0000-00-00 00:00:00' : d.toISOString ().replace ('T', ' ').slice (0, 19); };
// IC8TEM-Claude (17/12, voce 460, verifica 451 R5-14): MODE + SUBMODE come vuole l'ADIF 3.1 (alcuni programmi di log
// rifiutano MODE «Q65», «FST4» o «ISCAT-A»)
const adifMode = m => /^(FT4|FST4W?|JS8)$/.test (m) ? ['MFSK', m] : /^Q65/.test (m) ? ['MFSK', 'Q65']
  : /^ISCAT-[AB]$/.test (m) ? ['ISCAT', m] : [m, ''];

// --- messaggio -> [{call, what}] dal punto di vista della mia stazione
function parse (msg, dir) {
  const w = msg.trim ().split (/\s+/);
  if (dir === 'RX') {
    // Fox: "IC8TEM RR73; ALTRO <FOX> -10" oppure "ALTRO RR73; IC8TEM <FOX> -10"
    if (w[1] === 'RR73;') {
      if (base (w[0]) === MY) return {call: bare (w[3] || ''), what: 'RR73'};
      if (base (w[2] || '') === MY) return {call: bare (w[3] || ''), what: w[4] || ''};
      return null;
    }
    if (base (w[0]) !== MY || !w[1] || !isCall (w[1])) return null;
    return {call: bare (w[1]), what: w[2] || ''};
  }
  if (!w[1] || base (w[1]) !== MY || !isCall (w[0])) return null;
  return {call: bare (w[0]), what: w[2] || ''};
}

const ev = [], logged = [], gridSeen = new Map ();
let verbFreq = 0, verbMode = '';
function add (t, dir, freq, mode, df, msg, src, snr) {
  const g = msg.trim ().split (/\s+/);
  if (g.length >= 3 && GRID.test (g[g[0] === 'CQ' ? g.length - 1 : 2] || '') && g[2] !== 'RR73') {
    const c = g[0] === 'CQ' ? g[g.length - 2] : g[1], l = g[0] === 'CQ' ? g[g.length - 1] : g[2];
    if (isCall (c) && l !== 'RR73') gridSeen.set (bare (c), l);
  }
  const weak = /\?\s*(a\d)?|\ba\d\b/.test (msg.slice (msg.indexOf (' ', 8)));
  const p = parse (msg, dir);
  if (p && t <= LIMIT) ev.push ({t, dir, freq, band: bandOf (freq), mode, df, call: p.call, what: p.what, weak, src, snr, msg: msg.trim ().replace (/\s+/g, ' ')});
}
for (const f of files) {
  const name = path.basename (f);
  let n = 0;
  for await (const l of readline.createInterface ({input: fs.createReadStream (f, 'latin1')})) {
    ++n;
    let m = /^(\d\d)(\d\d)(\d\d)_(\d\d)(\d\d)(\d\d)\s+([\d.]+) (Rx|Tx) (\S+)\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+) (.*)$/.exec (l);
    if (m) {
      add (Date.UTC (2000 + +m[1], m[2] - 1, m[3], m[4], m[5], m[6]), m[8].toUpperCase (), +m[7], m[9], +m[12], m[13], name + ':' + n, +m[10]);
      continue;
    }
    if (!(m = /^\[SYSLOG\]\[(\S+ [\d:]+)\.\d+\]\[\w+\] (.*)$/.exec (l))) continue;
    const t = Date.parse (m[1].replace (' ', 'T') + 'Z'), s = m[2];
    if ((m = /^LOG QSO (\S+) (\S*) banda (\S+) frequenza ([\d.]+) MHz modo (\S+) rapporto inviato (\S*) ricevuto (\S*) automatico/.exec (s)))
      logged.push ({t, call: m[1], grid: m[2], band: m[3], freq: +m[4], mode: m[5], sent: m[6], rcvd: m[7], src: name + ':' + n});
    else if ((m = /^TX: messaggio "([^"]+)" a (\d+)/.exec (s))) add (t, 'TX', 0, '', +m[2], m[1], name + ':' + n, 0);
    else if ((m = /^RX (\S+): (\d{6})\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+) \S\s+(.*)$/.exec (s))) add (t, 'RX', 0, m[1], +m[5], m[6], name + ':' + n, +m[3]);
  }
}

// --- registro vero, sola lettura
const gridLog = new Map ();
function readAdif (file) {
  const adi = [];
  for (const rec of fs.readFileSync (file, 'latin1').split (/<eor>/i)) {
    const r = {}, re = /<([a-z_0-9]+):(\d+)(?::[^>]*)?>/gi;
    let m;
    while ((m = re.exec (rec))) r[m[1].toLowerCase ()] ??= rec.substr (re.lastIndex, +m[2]).trim ();
    if (!r.call || !r.qso_date) continue;
    const ts = (d, h) => Date.UTC (d.slice (0, 4), d.slice (4, 6) - 1, d.slice (6, 8), h.slice (0, 2), h.slice (2, 4), h.slice (4, 6) || 0);
    const on = ts (r.qso_date, r.time_on || '000000'), off = r.time_off ? ts (r.qso_date_off || r.qso_date, r.time_off) : on;
    adi.push ({call: r.call.toUpperCase (), band: (r.band || '').toLowerCase (), mode: (r.submode || r.mode || '').toUpperCase (), on, off, r});
    if (r.gridsquare) gridLog.set (r.call.toUpperCase (), r.gridsquare);
  }
  return adi;
}
const adi = readAdif (opt.adif), old = opt.copia ? readAdif (opt.copia) : [];
const byCall = new Map ();
for (const q of adi) { const k = base (q.call); byCall.has (k) ? byCall.get (k).push (q) : byCall.set (k, [q]); }
const near = (q, a, b) => q.on <= b + WIN && Math.max (q.off, q.on) >= a - WIN;
// voce 460 (revisione): il modo del registro e' il SUBMODE (Q65), quello di ALL.TXT puo' avere il sottomodo (Q65-30A)
const sameMode = (x, y) => (adifMode (x)[1] || x) === (adifMode (y)[1] || y);
const inLog = (c, band, mode, a, b) => (byCall.get (base (c)) || []).filter (q => near (q, a, b) && (!band || q.band === band) && (!mode || sameMode (q.mode, mode)))[0];

// QSO spariti: stanno nella copia e non piu' nel registro (stesso nominativo e banda entro 10 minuti)
// solo i miei nominativi, e una volta sola se la copia ha dei doppi
const mine = q => !q.r.station_callsign || base (q.r.station_callsign) === MY;
const gone = [];
for (const q of old) if (mine (q) && !inLog (q.call, q.band, '', q.on, q.off)
    && !gone.some (g => base (g.call) === base (q.call) && g.band === q.band && near (g, q.on, q.off))) gone.push (q);
// da qui in poi conta come registrato anche quello che sta nella copia
for (const q of old) { const k = base (q.call); byCall.has (k) ? byCall.get (k).push (q) : byCall.set (k, [q]); }

// --- sessioni: stesso DX (le righe del verboso senza banda prendono quella di ALL.TXT vicina)
ev.sort ((a, b) => a.t - b.t);
const groups = new Map ();
for (const e of ev) { const k = base (e.call); groups.has (k) ? groups.get (k).push (e) : groups.set (k, [e]); }
const found = [];
for (const list of groups.values ()) {
  const ref = list.filter (e => e.freq);
  for (const e of list) if (!e.freq) {
    const r = ref.reduce ((b, x) => Math.abs (x.t - e.t) < Math.abs ((b ? b.t : 0) - e.t) ? x : b, null);
    if (r && Math.abs (r.t - e.t) < 300000) { e.band = r.band; e.mode ||= r.mode; e.freqNear = r.freq; }
  }
  const open = new Map ();
  for (const e of list) {
    const k = e.band + '|' + e.mode;
    let s = open.get (k);
    if (!s || e.t - s.last > (MS.has (e.mode) ? 3 : 1) * 600000) { s = {band: e.band, mode: e.mode, ev: []}; open.set (k, s); found.push (s); }
    s.ev.push (e); s.last = e.t;
  }
}
const qso = [];
let partial = 0;
for (const s of found) {
  const pick = (d, re) => s.ev.filter (e => e.dir === d && re.test (e.what));
  const txR = pick ('TX', REP), rxR = pick ('RX', REP), txE = pick ('TX', END), rxE = pick ('RX', END);
  if (!txR.length || !rxR.length || !(txE.length + rxE.length)) { if (txR.length && rxR.length) ++partial; continue; }
  const rogerRx = rxR.some (e => e.what[0] === 'R'), good = l => l.some (e => !e.weak);
  const why = [];
  // prova dell'altra parte: lui ha confermato il mio rapporto (R+nn, RR73, RRR, 73)
  if (!rogerRx && !rxE.length) why.push ('il DX non ha mai confermato il mio rapporto');
  if (!good (rxR)) why.push ('rapporto del DX letto solo con aiuto a priori o incerto');
  if (!good ([...rxE, ...rxR.filter (e => e.what[0] === 'R')])) why.push ('conferma del DX letta solo con aiuto a priori o incerta');
  if (rogerRx && !rxE.length && !txE.some (e => /^RR/.test (e.what))) why.push ('nessun RR73 mio');
  if (!s.band || !s.mode) why.push ('banda o modo mancanti');
  const first = [...txR, ...rxR].sort ((a, b) => a.t - b.t)[0], last = [...txE, ...rxE].sort ((a, b) => b.t - a.t)[0];
  const tx = txR.filter (e => e.freq).pop () || txR[txR.length - 1], rep = e => e.what.replace (/^R/, '');
  qso.push ({call: s.ev[0].call.length >= base (s.ev[0].call).length ? s.ev[0].call : base (s.ev[0].call), band: s.band, mode: s.mode,
    on: first.t, off: last.t, sent: rep (txR[txR.length - 1]), rcvd: rep (rxR[rxR.length - 1]),
    freq: (tx.freq || tx.freqNear || 0) + tx.df / 1e6, why, ev: s.ev, verb: s.ev.filter (e => !/ALL/i.test (e.src)).length});
}
const miss = [], oddBand = [];
for (const q of qso) {
  if (inLog (q.call, q.band, q.mode, q.on, q.off)) continue;
  const other = inLog (q.call, '', '', q.on, q.off);
  if (other) q.why.push (`nel registro c'e' gia' ${other.call} ${other.band} ${other.mode} alla stessa ora`);
  miss.push (q);
}
const lostLog = logged.filter (l => l.t <= LIMIT && !inLog (l.call, l.band, l.mode, l.t, l.t));
for (const l of lostLog) if (!miss.some (q => base (q.call) === base (l.call) && q.band === l.band && Math.abs (q.off - l.t) < WIN))
  miss.push ({call: l.call, band: l.band, mode: l.mode, on: l.t, off: l.t, sent: l.sent, rcvd: l.rcvd, freq: l.freq, grid: l.grid, why: ['solo riga LOG QSO, manca l\'ora d\'inizio'], ev: [], log: l.src, verb: 1});
miss.sort ((a, b) => a.on - b.on);

// --- uscite
const fld = (k, v) => v ? `<${k}:${v.length}>${v} ` : '', d8 = t => iso (t).slice (0, 10).replace (/-/g, ''), t6 = t => iso (t).slice (11).replace (/:/g, '');
const adif = q => {
  const sub = adifMode (q.mode);
  return (fld ('CALL', q.call) + fld ('GRIDSQUARE', q.grid) + fld ('MODE', sub[0]) + fld ('SUBMODE', sub[1]) + fld ('RST_SENT', q.sent) + fld ('RST_RCVD', q.rcvd)
    + fld ('QSO_DATE', d8 (q.on)) + fld ('TIME_ON', t6 (q.on)) + fld ('QSO_DATE_OFF', d8 (q.off)) + fld ('TIME_OFF', t6 (q.off)) + fld ('BAND', q.band)
    + fld ('FREQ', q.freq ? q.freq.toFixed (6) : '') + fld ('STATION_CALLSIGN', MY) + fld ('MY_GRIDSQUARE', opt.grid)) + '<EOR>';
};
const head = t => `${t}\n<ADIF_VER:5>3.1.4\n<PROGRAMID:14>NBMODES-IC8TEM\n<EOH>\n`;
for (const q of miss) q.grid ||= gridSeen.get (q.call) || (gridLog.get (q.call) || '').slice (0, 6);
const sure = miss.filter (q => !q.why.length), check = miss.filter (q => q.why.length);
fs.mkdirSync (opt.out, {recursive: true});
fs.writeFileSync (path.join (opt.out, 'qso-sicuri.adi'), head ('QSO recuperati, sicuri') + sure.map (adif).join ('\n') + '\n');
if (gone.length) {
  const raw = q => Object.entries (q.r).filter (([k]) => !/^app_/.test (k)).map (([k, v]) => fld (k.toUpperCase (), v)).join ('') + '<EOR>';
  fs.writeFileSync (path.join (opt.out, 'qso-spariti-dalla-copia.adi'), head ('QSO presenti nella copia e non piu\' nel registro') + gone.map (raw).join ('\n') + '\n', 'latin1');
  const c = {}, st = {};
  for (const q of gone) { const d = iso (q.on).slice (0, 10), k = d < '2026-11-27' ? d.slice (0, 4) + ' (prima del 27/11)' : d; c[k] = (c[k] || 0) + 1; st[q.r.station_callsign] = (st[q.r.station_callsign] || 0) + 1; }
  console.log ('spariti', gone.length, c, st);
}
fs.writeFileSync (path.join (opt.out, 'qso-da-controllare.adi'), head ('QSO recuperati, da controllare') + check.map (adif).join ('\n') + '\n');
const say = q => `${q.why.length ? 'DA CONTROLLARE' : 'SICURO'}  ${iso (q.on)} - ${iso (q.off).slice (11)}  ${q.call} ${q.grid || '(senza locatore)'}  ${q.band} ${q.mode} ${q.freq ? q.freq.toFixed (6) : '?'} MHz  inviato ${q.sent} ricevuto ${q.rcvd}\n`
  + q.why.map (w => `    perche': ${w}\n`).join ('') + (q.log ? `    ${q.log}\n` : '')
  + q.ev.filter (e => REP.test (e.what) || END.test (e.what)).slice (0, 14).map (e => `    ${iso (e.t).slice (11)} ${e.dir}  ${e.msg}   [${e.src}]\n`).join ('');
const sum = `QSO finiti trovati: ${qso.length}; gia' nel registro: ${qso.length - miss.filter (q => !q.log).length}; mancanti: ${miss.length} (sicuri ${sure.length}, da controllare ${check.length})\n`
  + `Righe LOG QSO nel verboso: ${logged.length}, senza riscontro nell'ADIF: ${lostLog.length}\n`
  + `Rapporti scambiati ma senza RR73/73 (non contati): ${partial}\nQSO trovati che il verboso vede almeno in parte: ${qso.filter (q => q.verb).length}\n`;
fs.writeFileSync (path.join (opt.out, 'elenco.txt'), sum + `Spariti dal registro ma presenti nella copia: ${gone.length}\n\nMAI REGISTRATI\n\n`
  + [...sure, ...check].map (say).join ('\n') + '\nSPARITI DAL REGISTRO, presi dalla copia col record originale\n\n'
  + gone.map (q => `${iso (q.on)} - ${iso (q.off).slice (11)}  ${q.call} ${q.r.gridsquare || ''}  ${q.band} ${q.mode}  inviato ${q.r.rst_sent || '?'} ricevuto ${q.r.rst_rcvd || '?'}\n`).join (''));
// quanto basta il solo verboso: rapporti e chiusura visti senza ALL.TXT
const v = {};
for (const q of qso) {
  const e = q.ev.filter (x => !/ALL/i.test (x.src)), has = (d, re) => e.some (x => x.dir === d && re.test (x.what));
  (v[q.mode] ??= {trovati: 0, bastaIlVerboso: 0}).trovati++;
  if (has ('TX', REP) && has ('RX', REP) && (has ('TX', END) || has ('RX', END))) v[q.mode].bastaIlVerboso++;
}
console.log (sum, v);
