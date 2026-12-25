#!/usr/bin/env node
// IC8TEM-Claude (25/12, voce 779): banco di prova del Q65. Passa una cartella di registrazioni a uno o due decoder
// (nbmodes-decoder, cioe' jt9), confronta le righe lette e misura tempo e memoria. Istruzioni: docs/BANCO-Q65.md.
// Idea dallo studio su Q65Live (docs/STUDIO-Q65LIVE-OZ9AAR.md, idea 3); scritto da zero.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {spawn, spawnSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';

const QUI = path.dirname(fileURLToPath(import.meta.url));
const DI_SERIE = '-d 19 -f 1000 -F 1000 -X 16777216';   // Profondo, media accesa, tutta la banda, Bessel (voce 716)

const AIUTO = `Uso: node tools/banco-q65.mjs --decoder EXE [opzioni]
  --vere CARTELLA      registrazioni vere (di serie samples/Q65); una sottocartella per modo: 60B_nota, 120E_nota...
  --simulate CARTELLA  segnali simulati; con --sim li crea li' se mancano
  --sim EXE            q65sim, per creare i simulati
  --solo TESTO         solo i gruppi col nome che contiene TESTO (piu' testi con la virgola)
  --opzioni "..."      opzioni del decoder A, aggiunte a: ${DI_SERIE}
  --decoder2 EXE       secondo decoder (B); se manca ma c'e' --opzioni2, e' lo stesso di A
  --opzioni2 "..."     opzioni aggiunte per B (al posto di --opzioni)
  --dll CARTELLE       cartelle delle DLL, separate da ;
  --core N             limita ogni decoder a N core veri (2 = PC lento)
  --insieme N          decoder insieme, da 1 a 3 (di serie 1: i tempi sono piu' attendibili)
  --giri N             ripete tutto N volte e controlla che le righe siano uguali
  --salva FILE.json    salva le righe di A; --riferimento FILE.json le confronta con quelle di A
  --tempi FILE.tsv     tempo di ogni file, per giro e decoder, con le finestre di «FTOL multiplo»
Uscita: 0 tutto bene, 1 righe perse o giri diversi, 2 errore.`;

function fine(testo) { console.error('banco-q65: ' + testo); process.exit(2); }

const o = {vere: null, simulate: null, insieme: '1', giri: '1'};
const NOTE = ['vere', 'simulate', 'sim', 'solo', 'opzioni', 'decoder', 'decoder2', 'opzioni2', 'dll', 'core', 'insieme',
  'giri', 'salva', 'riferimento', 'tempi'];
const argomenti = process.argv.slice(2);
if (!argomenti.length || argomenti.includes('--aiuto') || argomenti.includes('--help')) { console.log(AIUTO); process.exit(0); }
for (let i = 0; i < argomenti.length; i += 2) {
  const nome = argomenti[i].replace(/^--/, '');
  if (!argomenti[i].startsWith('--') || !NOTE.includes(nome)) fine(`opzione sconosciuta: ${argomenti[i]}`);
  if (argomenti[i + 1] === undefined) fine(`manca il valore di --${nome}`);
  o[nome] = argomenti[i + 1];
}
const intero = (nome, min, max) => {
  const n = Number(o[nome]);
  if (!Number.isInteger(n) || n < min || n > max) fine(`--${nome} deve stare fra ${min} e ${max}`);
  return n;
};
if (!o.decoder) fine('manca --decoder');
for (const n of ['decoder', 'decoder2', 'sim']) {
  if (o[n] && !fs.existsSync(o[n])) fine(`non trovo --${n}: ${o[n]}`);
  if (o[n]) o[n] = path.resolve(o[n]);
}
if (!o.vere && !o.simulate) o.vere = path.join(QUI, '..', 'samples', 'Q65');
const giri = intero('giri', 1, 20);
let insieme = intero('insieme', 1, 3);
const core = o.core ? intero('core', 1, 16) : 0;
const ambiente = {...process.env};
const chiavePath = Object.keys(ambiente).find(k => k.toUpperCase() === 'PATH') || 'PATH';
if (o.dll) ambiente[chiavePath] = o.dll + path.delimiter + ambiente[chiavePath];

// Core veri: con l'hyper-threading si prende un processore logico ogni due. Ogni decoder ha i suoi core.
let maschere = [0];
if (core) {
  if (process.platform !== 'win32') fine('--core funziona solo su Windows');
  const r = spawnSync('powershell', ['-NoProfile', '-Command',
    '(Get-CimInstance Win32_Processor | Measure-Object NumberOfCores -Sum).Sum'], {encoding: 'utf8'});
  const veri = Number(r.stdout.trim()) || os.cpus().length;
  const passo = Math.max(1, Math.floor(os.cpus().length / veri));
  if (core > veri) fine(`questo PC ha solo ${veri} core veri`);
  maschere = [];
  for (let c = 0; c + core <= veri; c += core) {
    let m = 0;
    for (let k = 0; k < core; k++) m += 2 ** ((c + k) * passo);
    maschere.push(m);
  }
  if (insieme > maschere.length) {
    insieme = maschere.length;
    console.log(`(--insieme ridotto a ${insieme}: ogni decoder ha i suoi ${core} core)`);
  }
}

const lavoro = fs.mkdtempSync(path.join(os.tmpdir(), 'banco-q65-'));
process.on('exit', () => { try { fs.rmSync(lavoro, {recursive: true, force: true}); } catch { /* resta in TEMP */ } });
for (const s of ['SIGINT', 'SIGTERM']) process.on(s, () => process.exit(2));

// ---------------------------------------------------------------- segnali simulati
// q65sim parte sempre dallo stesso seme: stessi parametri = stessi file, su ogni giro. Per i nomi dei file non si
// superano i 60 minuti (oltre, q65sim scrive minuti da 60 a 99 e il decoder li rifiuta).
const MSG = 'K1ABC W9XYZ EN37';
const SIMULATI = [
  // gruppo                per  sm  file  Hz    allarg. DT   dB
  ['30B_scatter',          30, 'B', 6, 1000, 5, 0.3, -23],
  ['60A_debole',           60, 'A', 6, 1000, 2, 2.5, -28],
  ['60C_EME_1296',         60, 'C', 6, 1000, 10, 2.5, -27],
  ['60E_EME_10GHz',        60, 'E', 4, 1000, 80, 2.5, -23],
  ['120F_largo',          120, 'F', 4, 800, 150, 0.3, -21],
  ['60B_solo_rumore',      60, 'B', 6, 1000, 3, 2.5, -99],
];
// Otto chiamanti insieme, alcuni quasi sulla stessa frequenza e col vicino piu' forte: [nominativo, locatore, Hz, dB]
const CHIAMANTI = [['W9XYZ', 'EN37', 700, -16], ['G4ABC', 'IO91', 730, -20], ['DL7ACA', 'JO40', 1000, -14],
  ['PA0XYZ', 'JO22', 1010, -21], ['OK1TEH', 'JO70', 1400, -18], ['SM7GVF', 'JO77', 1440, -22],
  ['VK3AXB', 'QF22', 1900, -20], ['JA1ABC', 'PM95', 2200, -23]];

function q65sim(dove, msg, sm, hz, allargamento, dt, periodo, file, db) {
  fs.mkdirSync(dove, {recursive: true});
  if (file > Math.floor(3600 / (2 * periodo))) fine('troppi file per q65sim');
  const r = spawnSync(o.sim, [msg, sm, hz, allargamento, dt, 0, 1, periodo, 1, file, db].map(String),
    {cwd: dove, env: {...ambiente, Q65SIM_SHAPE: ''}, encoding: 'utf8'});
  const wav = fs.readdirSync(dove).filter(f => f.endsWith('.wav')).sort();
  if (r.status !== 0 || wav.length !== file) fine(`q65sim non riuscito (${r.status}): ${r.stderr || r.error || ''}`);
  return wav;
}

function creaSimulati(radice) {
  // Coi parametri cambiati i file vecchi non valgono piu': meglio fermarsi che confrontare cose diverse
  const attesi = {}, parametri = JSON.stringify([MSG, SIMULATI, CHIAMANTI]), elenco = path.join(radice, 'attesi.json');
  if (fs.existsSync(elenco) ? JSON.parse(fs.readFileSync(elenco, 'utf8')).parametri !== parametri : fs.readdirSync(radice).length) {
    fine(`${radice} ha file di un'altra versione del banco: usa una cartella vuota`);
  }
  fs.writeFileSync(elenco, JSON.stringify({completi: true, parametri, gruppi: {}}) + '\n');
  for (const [nome, periodo, sm, file, hz, allarg, dt, db] of SIMULATI) {
    attesi[nome] = {'*': db < -90 ? [] : [MSG]};
    const dove = path.join(radice, nome);
    if (!fs.existsSync(dove)) {
      q65sim(dove + '.parziale', MSG, sm, hz, allarg, dt, periodo, file, db);
      fs.renameSync(dove + '.parziale', dove);
    }
  }
  // I chiamanti: segnale pulito = (segnale + rumore) - (stesso rumore da solo), poi si sommano su un rumore solo.
  // Ogni chiamante prende l'evanescenza di un periodo diverso, se no andrebbero su e giu' tutti insieme.
  const nome = '60B_chiamanti', dove = path.join(radice, nome), n = 4, allarg = 3;
  attesi[nome] = {'*': CHIAMANTI.map(([c, g]) => `K1ABC ${c} ${g}`)};
  if (!fs.existsSync(dove)) {
    const tmp = path.join(lavoro, 'sim'), campioni = f => {
      const b = fs.readFileSync(f);
      return new Int16Array(b.buffer.slice(b.byteOffset + 44, b.byteOffset + b.length));
    };
    const nomi = q65sim(path.join(tmp, 'rumore'), MSG, 'B', 1000, allarg, 2.5, 60, n, -99);
    const rumore = nomi.map(f => campioni(path.join(tmp, 'rumore', f)));
    const somma = rumore.map(r => Float64Array.from(r));
    CHIAMANTI.forEach(([c, g, hz, db], k) => {
      const d = path.join(tmp, c);
      q65sim(d, `K1ABC ${c} ${g}`, 'B', hz, allarg, 2.5, 60, n, db);
      for (let i = 0; i < n; i++) {
        const j = (i + k) % n, s = campioni(path.join(d, nomi[j]));
        for (let t = 0; t < s.length; t++) somma[i][t] += s[t] - rumore[j][t];
      }
      fs.rmSync(d, {recursive: true});
    });
    fs.mkdirSync(dove + '.parziale', {recursive: true});
    nomi.forEach((f, i) => {
      const dati = Int16Array.from(somma[i], x => Math.max(-32767, Math.min(32767, x)));
      const testa = fs.readFileSync(path.join(tmp, 'rumore', f)).subarray(0, 44);
      fs.writeFileSync(path.join(dove + '.parziale', f), Buffer.concat([testa, Buffer.from(dati.buffer)]));
    });
    fs.renameSync(dove + '.parziale', dove);
  }
  fs.writeFileSync(elenco, JSON.stringify({completi: true, parametri, gruppi: attesi}, null, 1) + '\n');
}

// ---------------------------------------------------------------- gruppi e righe attese
const pulisci = m => m.trim().replace(/\s+/g, ' ');
const orario = nome => { const m = /(\d{6})_(\d{4})(\d\d)?/.exec(nome); return m && `${m[1]}_${m[2]}${m[3] || '00'}`; };

// Righe Q65 ricevute di un ALL.TXT, per orario: «261224_122245 50.190 Rx Q65 -20 2.8 1420 W7GJ W1VD FN31 q0»
function leggiAll(file) {
  const per = new Map();
  for (const riga of fs.readFileSync(file, 'latin1').split(/\r?\n/)) {
    const m = /^(\d{6}_\d{6})\s+\S+\s+Rx\s+Q65\S*\s+-?\d+\s+-?[\d.]+\s+\d+\s+(.*)$/.exec(riga);
    if (!m) continue;
    const msg = pulisci(m[2].replace(/\s+q\d.*$/, ''));
    if (!per.has(m[1])) per.set(m[1], []);
    if (msg && !per.get(m[1]).includes(msg)) per.get(m[1]).push(msg);
  }
  return per;
}

function trovaGruppi(radice, vere) {
  if (!fs.existsSync(radice)) fine(`non trovo la cartella ${radice}`);
  let file = path.join(radice, 'attesi.json');
  if (!fs.existsSync(file) && vere) file = path.join(QUI, 'banco-q65-attesi.json');
  const tabella = fs.existsSync(file) ? JSON.parse(fs.readFileSync(file, 'utf8')) : {gruppi: {}};
  const solo = o.solo ? o.solo.split(',') : null, gruppi = [];
  for (const nome of fs.readdirSync(radice).sort()) {
    const dove = path.join(radice, nome), m = /^(15|30|60|120|300)([A-F])(?![A-Za-z0-9])/.exec(nome);
    if (!fs.statSync(dove).isDirectory() || nome.endsWith('.parziale')) continue;
    if (!m) { console.log(`(salto ${nome}: il nome deve cominciare col modo, per esempio 60B_)`); continue; }
    if (solo && !solo.some(s => nome.includes(s))) continue;
    const wav = fs.readdirSync(dove).filter(f => /\.wav$/i.test(f)).sort();
    if (!wav.length) continue;
    const t = tabella.gruppi[nome] || {}, all = path.join(dove, 'ALL.TXT');
    const daAll = fs.existsSync(all) ? leggiAll(all) : new Map();
    const attesi = wav.map(f => t[f] || t['*'] || daAll.get(orario(f)) || []).map(l => l.map(pulisci));
    gruppi.push({nome, vere, periodo: m[1], sm: m[2], wav: wav.map(f => path.resolve(dove, f)), attesi,
      completi: !!tabella.completi});
  }
  return gruppi;
}

// ---------------------------------------------------------------- un decoder su un gruppo
// Tutto il gruppo in un processo solo: la media fra i periodi lavora come nel programma. Su Windows lo avvia
// PowerShell: i core si limitano prima di partire (il figlio li eredita) e la memoria massima si legge alla fine.
const PS = path.join(lavoro, 'avvia.ps1');
fs.writeFileSync(PS, `param([string]$job)
$ErrorActionPreference='Stop'
$j=Get-Content -Raw -Encoding UTF8 $job | ConvertFrom-Json
[Console]::OutputEncoding=New-Object Text.UTF8Encoding $false
Add-Type -Namespace Banco -Name Mem -MemberDefinition @'
[StructLayout(LayoutKind.Sequential)] public struct C { public uint cb,faults; public UIntPtr peak,ws,a,b,c,d,pf,peakpf; }
[DllImport("psapi.dll")] public static extern bool GetProcessMemoryInfo(IntPtr h, out C c, uint n);
'@
if($j.maschera -gt 0){[Diagnostics.Process]::GetCurrentProcess().ProcessorAffinity=[IntPtr][long]$j.maschera}
$i=New-Object Diagnostics.ProcessStartInfo
$i.FileName=$j.exe; $i.Arguments=$j.argomenti; $i.WorkingDirectory=$j.cartella
$i.UseShellExecute=$false; $i.CreateNoWindow=$true; $i.RedirectStandardOutput=$true; $i.RedirectStandardError=$true
$t=[Diagnostics.Stopwatch]::StartNew()
$p=[Diagnostics.Process]::Start($i); $h=$p.Handle
$e=$p.StandardError.ReadToEndAsync()
while($null -ne ($r=$p.StandardOutput.ReadLine())){[Console]::Out.WriteLine("$($t.ElapsedMilliseconds)|$r")}
$p.WaitForExit()
$c=New-Object Banco.Mem+C; $c.cb=[Runtime.InteropServices.Marshal]::SizeOf($c)
[void][Banco.Mem]::GetProcessMemoryInfo($h,[ref]$c,$c.cb)
[Console]::Out.WriteLine("FINE|$($p.ExitCode)|$([long]$p.TotalProcessorTime.TotalMilliseconds)|$($c.peak.ToUInt64())")
[Console]::Error.Write($e.Result)
`);

const spezza = s => (s || '').match(/"[^"]*"|\S+/g)?.map(x => x.replace(/^"|"$/g, '')) || [];
let contatore = 0;

function esegui(g, exe, opzioni, maschera) {
  const cartella = path.join(lavoro, 'g' + (++contatore));
  fs.mkdirSync(cartella);
  const arg = ['-3', '-p', g.periodo, '-b', g.sm, ...spezza(DI_SERIE), ...spezza(opzioni), '-a', cartella, '-t', cartella, ...g.wav];
  const linea = arg.map(a => /[\s]/.test(a) ? `"${a}"` : a).join(' ');
  if (linea.length > 30000) return Promise.reject(new Error(`${g.nome}: troppi file, dividi il gruppo`));
  const win = process.platform === 'win32', t0 = Date.now();
  let comando = exe, lista = arg;
  if (win) {
    const job = path.join(cartella, 'job.json');
    fs.writeFileSync(job, JSON.stringify({exe, argomenti: linea, cartella, maschera}));
    comando = 'powershell';
    lista = ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', PS, job];
  }
  return new Promise((ok, no) => {
    const p = spawn(comando, lista, {cwd: cartella, env: ambiente, windowsHide: true});
    let resto = '', errori = '', cpu = null, mem = null, codice = null, prima = 0;
    const periodi = [{righe: [], ms: 0}];
    const riga = testo => {
      let ms = Date.now() - t0;
      if (win) {
        const k = testo.indexOf('|');
        if (testo.startsWith('FINE|')) { [codice, cpu, mem] = testo.slice(5).split('|').map(Number); return; }
        ms = Number(testo.slice(0, k));
        testo = testo.slice(k + 1);
      }
      const ultimo = periodi[periodi.length - 1];
      if (testo.startsWith('<DecodeFinished>')) {
        ultimo.ms = ms - prima;
        prima = ms;
        periodi.push({righe: [], ms: 0});
        return;
      }
      // Riepilogo di «FTOL multiplo»: finestre provate, saltate a tempo finito, millisecondi. Non e' una decodifica.
      const w = /^<Q65Windows> done=(\d+) skipped=(\d+) ms=(\d+)/.exec(testo);
      if (w) { ultimo.finestre = w.slice(1).map(Number); return; }
      const m = /^\d{4,6}\s*(-?\d+)\s+(-?[\d.]+)\s+(\d+) :  (.{37}) (q\S*.*)$/.exec(testo.trimEnd());
      if (m) ultimo.righe.push({msg: pulisci(m[4]), db: +m[1], dt: +m[2], hz: +m[3], q: m[5].trim()});
    };
    p.stdout.setEncoding('latin1');
    p.stdout.on('data', d => { const v = (resto + d).split(/\r?\n/); resto = v.pop(); v.forEach(riga); });
    p.stderr.on('data', d => { errori += d; });
    p.on('error', no);
    p.on('close', c => {
      if (resto) riga(resto);
      if (codice === null) codice = c;
      periodi.pop();
      fs.rmSync(cartella, {recursive: true, force: true});
      if (codice !== 0 || periodi.length !== g.wav.length) {
        no(new Error(`${g.nome}: codice ${codice}, letti ${periodi.length} file su ${g.wav.length}. ` +
          (codice === -1073741515 ? 'Mancano le DLL: usa --dll. ' : '') + errori.trim().slice(0, 400)));
      } else ok({periodi, cpu, mem});
    });
  });
}

async function giro(gruppi, exe, opzioni) {
  const esiti = new Array(gruppi.length);
  let prossimo = 0;
  await Promise.all(Array.from({length: insieme}, async (_, posto) => {
    while (prossimo < gruppi.length) {
      const k = prossimo++;
      esiti[k] = await esegui(gruppi[k], exe, opzioni, maschere[posto] || 0);
      process.stderr.write('.');
    }
  }));
  return esiti;
}

// ---------------------------------------------------------------- confronto
const nominativi = m => m.replace(/[<>]/g, '').split(' ').filter(w => /^(?=.*\d)(?=.*[A-Z])[A-Z0-9/]{3,}$/.test(w) &&
  !/^[A-R]{2}\d\d$/.test(w) && !/^R?[-+]?\d+$/.test(w));

// Riga attesa = giusta. Se si sa tutto di quel che c'e' nel file (simulati) il resto e' falso. Nelle registrazioni vere
// e' «probabilmente falsa» solo se nessuno dei suoi nominativi compare altrove nel gruppo; se no e' «da guardare».
function giudica(g, k, msg, esito) {
  if (g.attesi[k].includes(msg)) return 'giusta';
  if (g.completi) return 'falsa';
  const noti = new Set(g.attesi.flat().flatMap(nominativi));
  esito.periodi.forEach((p, j) => { if (j !== k) p.righe.forEach(r => nominativi(r.msg).forEach(n => noti.add(n))); });
  return nominativi(msg).some(n => noti.has(n)) ? 'da guardare' : 'probabilmente falsa';
}

const uniche = p => [...new Map(p.righe.map(r => [r.msg, r]).reverse()).values()].reverse();

// Percentile col metodo del rango piu' vicino: e' sempre un tempo misurato davvero
const percentile = (ms, p) => [...ms].sort((a, b) => a - b)[Math.max(0, Math.ceil(ms.length * p / 100) - 1)];

function somma(g, esito) {
  const s = {ms: esito.periodi.map(p => p.ms), doppie: 0, finestre: 0, saltate: 0, giuste: 0, guardare: 0, false_: 0, attese: g.attesi.flat().length, periodi: g.wav.length,
    cpu: esito.cpu, max: Math.max(...esito.periodi.map(p => p.ms)), mem: esito.mem};
  esito.periodi.forEach(p => {
    s.doppie += p.righe.length - uniche(p).length;
    if (p.finestre) { s.finestre += p.finestre[0]; s.saltate += p.finestre[1]; }
  });
  esito.periodi.forEach((p, k) => uniche(p).forEach(r => {
    const v = giudica(g, k, r.msg, esito);
    if (v === 'giusta') s.giuste++; else if (v === 'da guardare') s.guardare++; else s.false_++;
  }));
  return s;
}

const testoRiga = (g, k, r) => `${g.nome}/${path.basename(g.wav[k])}  ${r.db} dB  ${r.hz} Hz  ${r.msg}  ${r.q}`;

function confronta(g, a, b) {
  const piu = [], meno = [];
  a.periodi.forEach((pa, k) => {
    const ua = uniche(pa), ub = uniche(b.periodi[k]);
    ub.filter(r => !ua.some(x => x.msg === r.msg)).forEach(r => piu.push({r, k, v: giudica(g, k, r.msg, b)}));
    ua.filter(r => !ub.some(x => x.msg === r.msg)).forEach(r => meno.push({r, k, v: giudica(g, k, r.msg, a)}));
  });
  return {piu, meno};
}

function tabella(titolo, righe) {
  const larghe = righe[0].map((_, c) => Math.max(...righe.map(r => String(r[c]).length)));
  console.log('\n' + titolo);
  righe.forEach((r, i) => {
    console.log('| ' + r.map((x, c) => c ? String(x).padStart(larghe[c]) : String(x).padEnd(larghe[c])).join(' | ') + ' |');
    if (!i) console.log('|' + larghe.map((l, c) => c ? '-'.repeat(l + 1) + ':' : '-'.repeat(l + 2)).join('|') + '|');
  });
}

const s1 = ms => ms === null ? 'n.d.' : (ms / 1000).toFixed(1).replace('.', ',');
const mb = b => b === null ? 'n.d.' : Math.round(b / 1048576);

function tabellaEsiti(titolo, gruppi, esiti) {
  const somme = gruppi.map((g, i) => ({nome: g.nome, ...somma(g, esiti[i])}));
  const conFinestre = esiti.some(e => e.periodi.some(p => p.finestre));
  const piu = k => somme.reduce((v, s) => v + s[k], 0), alto = k => Math.max(...somme.map(s => s[k]));
  const totale = {nome: 'TOTALE', ms: somme.flatMap(s => s.ms), max: alto('max'), mem: alto('mem'),
    cpu: somme.some(s => s.cpu === null) ? null : piu('cpu')};
  for (const k of ['periodi', 'attese', 'giuste', 'guardare', 'false_', 'doppie', 'finestre', 'saltate']) totale[k] = piu(k);
  tabella(titolo, [['Gruppo', 'Periodi', 'Attese', 'Lette', 'Da guardare', 'False', 'Doppie', 'CPU s', 'Mediana s', '95% s',
    'Max s', 'MB', ...(conFinestre ? ['Finestre', 'Saltate'] : [])],
  ...[...somme, totale].map(s => [s.nome, s.periodi, s.attese, s.giuste, s.guardare, s.false_, s.doppie, s1(s.cpu),
    s1(percentile(s.ms, 50)), s1(percentile(s.ms, 95)), s1(s.max), mb(s.mem || null),
    ...(conFinestre ? [s.finestre, s.saltate] : [])])]);
}

function elenco(titolo, gruppi, diff, quale) {
  const righe = gruppi.flatMap((g, i) => diff[i][quale].map(x => `  [${x.v}] ${testoRiga(g, x.k, x.r)}`));
  console.log(`\n${titolo}: ${righe.length}`);
  righe.forEach(r => console.log(r));
}

// ---------------------------------------------------------------- programma
const firma = (g, e) => e.periodi.map((p, k) => p.righe.map(r => testoRiga(g, k, r) + ` ${r.dt}`)).flat();

async function principale() {
  if (o.simulate && o.sim) { fs.mkdirSync(o.simulate, {recursive: true}); creaSimulati(path.resolve(o.simulate)); }
  const gruppi = [...(o.vere ? trovaGruppi(o.vere, true) : []), ...(o.simulate ? trovaGruppi(o.simulate, false) : [])];
  if (!gruppi.length) fine('nessuna registrazione da provare');
  const due = !!(o.decoder2 || o.opzioni2 !== undefined);
  const parti = [['A', o.decoder, o.opzioni], ...(due ? [['B', o.decoder2 || o.decoder, o.opzioni2]] : [])];
  let uscita = 0;
  const primi = {}, tempi = ['giro\tdecoder\tgruppo\tfile\tms\tfinestre\tsaltate\tms_finestre'];
  for (let n = 1; n <= giri; n++) {
    for (const [nome, exe, opz] of parti) {
      const esiti = await giro(gruppi, exe, opz);
      process.stderr.write('\n');
      if (n === 1) primi[nome] = esiti;
      gruppi.forEach((g, i) => esiti[i].periodi.forEach((p, k) =>
        tempi.push([n, nome, g.nome, path.basename(g.wav[k]), p.ms, ...(p.finestre || ['', '', ''])].join('\t'))));
      const diversi = gruppi.filter((g, i) => firma(g, esiti[i]).join('\n') !== firma(g, primi[nome][i]).join('\n'));
      if (n > 1) {
        console.log(`Giro ${n}, decoder ${nome}: ` + (diversi.length ? 'DIVERSO in ' + diversi.map(g => g.nome).join(', ') : 'righe uguali al primo'));
        if (diversi.length) uscita = 1;
      }
      if (n === 1 || diversi.length) {
        for (const vere of [true, false]) {
          const k = gruppi.map((g, i) => i).filter(i => gruppi[i].vere === vere);
          if (k.length) tabellaEsiti(`Decoder ${nome}${opz ? ` (${opz})` : ''}, ${vere ? 'registrazioni VERE' : 'segnali SIMULATI'}`,
            k.map(i => gruppi[i]), k.map(i => esiti[i]));
        }
      }
    }
  }
  const confrontaTutti = (titolo, a, b) => {
    for (const vere of [true, false]) {
      const k = gruppi.map((g, i) => i).filter(i => gruppi[i].vere === vere);
      if (!k.length) continue;
      const gg = k.map(i => gruppi[i]), diff = k.map(i => confronta(gruppi[i], a[i], b[i]));
      const dove = vere ? 'VERE' : 'SIMULATI';
      elenco(`${titolo}, ${dove}, righe in piu'`, gg, diff, 'piu');
      elenco(`${titolo}, ${dove}, righe perse`, gg, diff, 'meno');
      if (diff.some(d => d.meno.some(x => x.v === 'giusta' || x.v === 'da guardare'))) uscita = 1;
    }
  };
  if (due) confrontaTutti('B rispetto ad A', primi.A, primi.B);
  if (o.riferimento) {
    const rif = JSON.parse(fs.readFileSync(o.riferimento, 'utf8'));
    const vecchi = gruppi.map(g => {
      const r = rif[g.nome];
      if (!r || r.length !== g.wav.length) fine(`il riferimento non ha il gruppo ${g.nome} con ${g.wav.length} periodi`);
      return {periodi: r.map(righe => ({righe}))};
    });
    confrontaTutti('A rispetto al riferimento', vecchi, primi.A);
  }
  if (o.tempi) fs.writeFileSync(o.tempi, tempi.join('\n') + '\n');
  if (o.salva) {
    fs.writeFileSync(o.salva, JSON.stringify(Object.fromEntries(gruppi.map((g, i) => [g.nome, primi.A[i].periodi.map(p => p.righe)])), null, 1) + '\n');
  }
  process.exitCode = uscita;
}

principale().catch(e => fine(e.message));
