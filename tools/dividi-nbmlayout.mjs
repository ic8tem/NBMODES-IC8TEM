#!/usr/bin/env node
// IC8TEM-Claude (17/12, voce 468, IC8TEM: «si procedi» sulla proposta 1 di docs/CRITICITA-E-LEZIONI.md):
// divide widgets/mainwindow_nbmlayout.cpp in piu' file per zona, senza cambiare una riga di logica, cosi' piu' sessioni
// possono lavorare sull'interfaccia insieme (la fila sul file, dal 14/12). Piano: docs/piano-468-divisione-layout.md.
//
// Uso (dalla radice dei sorgenti):
//   node tools/dividi-nbmlayout.mjs            prova a vuoto: stampa il piano, non scrive niente
//   node tools/dividi-nbmlayout.mjs --scrivi   scrive i file nuovi e aggiorna CMake/Sources.cmake
// Opzioni: --zone <file.json> (di serie tools/dividi-nbmlayout-zone.json), --radice <cartella>.
//
// Cosa fa:
//  - divide il file in unita' di primo livello (direttive, blocchi namespace, funzioni, dichiarazioni) leggendo
//    commenti, stringhe e raw string; i blocchi namespace si dividono a loro volta nelle loro voci;
//  - ogni funzione MainWindow:: va nella zona della prima regola di tools/dividi-nbmlayout-zone.json il cui
//    nome la descrive (espressione regolare intera); le altre restano in mainwindow_nbmlayout.cpp;
//  - ogni aiutante (classi, funzioni e costanti dei namespace anonimi, static, extern) va dove serve:
//    usato da una zona sola -> nel file di quella zona; da piu' zone -> in widgets/mainwindow_nbmlayout_comune.hpp,
//    ma solo se duplicarlo e' innocuo (tipi, dichiarazioni, funzioni a collegamento interno senza static locali,
//    costanti). Se un aiutante con stato (variabile, static locale, funzione esterna) servirebbe a piu' zone, lo
//    strumento si ferma e lo dice: allora si sposta la regola delle zone, mai il codice;
//  - i testi si copiano tali e quali, nell'ordine originale; ogni file nuovo include l'intestazione comune, che
//    contiene tutti gli #include dell'originale.
// Non gestisce (e si ferma): #if/#define al primo livello, funzioni MainWindow:: inline o template, file gia' diviso.
// Niente Python (regola del progetto): solo node, senza pacchetti.

import fs from 'node:fs';
import path from 'node:path';

const args = process.argv.slice(2);
const opt = (k, d) => { const i = args.indexOf(k); return i >= 0 ? args[i + 1] : d; };
const ROOT = path.resolve(opt('--radice', '.'));
const SCRIVI = args.includes('--scrivi');
const ZONE_FILE = path.resolve(ROOT, opt('--zone', 'tools/dividi-nbmlayout-zone.json'));
const SRC_REL = 'widgets/mainwindow_nbmlayout.cpp';
const HDR_REL = 'widgets/mainwindow_nbmlayout_comune.hpp';
const SOURCES_REL = 'CMake/Sources.cmake';

function stop (msg) { console.error('FERMO: ' + msg); process.exit(2); }

const srcPath = path.join(ROOT, SRC_REL);
const raw = fs.readFileSync(srcPath, 'utf8');
const NL = raw.includes('\r\n') ? '\r\n' : '\n';
const src = raw.replace(/\r\n/g, '\n');
if (fs.existsSync(path.join(ROOT, HDR_REL)) || src.includes('mainwindow_nbmlayout_comune.hpp'))
  stop(`${HDR_REL} esiste gia': il file sembra gia' diviso`);

// ---------- lettura: codice senza commenti e senza stringhe (stesse posizioni, a capo conservati) ----------
function blank (s) { return s.replace(/[^\n]/g, ' '); }
// l'apice e' un separatore di cifre (1'000, 0xFF'FF) solo dentro un numero: u8'x' e L'x' sono caratteri
function digitSep (text, i) {
  let j = i - 1; while (j >= 0 && /[0-9A-Za-z_'.]/.test(text[j])) j--;
  return /^[0-9]/.test(text.slice(j + 1, i));
}
function codeOnly (text) {
  let out = '', i = 0; const n = text.length;
  while (i < n) {
    const c = text[i], d = text[i + 1];
    if (c === '/' && d === '/') {
      // un commento // che finisce con \ continua alla riga dopo
      let k = i; for (;;) { k = text.indexOf('\n', k); if (k < 0) { k = n; break; } if (!/\\\r?$/.test(text.slice(i, k))) break; k++; }
      out += blank(text.slice(i, k)); i = k; continue;
    }
    if (c === '/' && d === '*') { const k = text.indexOf('*/', i + 2); if (k < 0) stop('commento /* non chiuso'); out += blank(text.slice(i, k + 2)); i = k + 2; continue; }
    const rm = /^(?:u8|u|U|L)?R"([^()\\\s]{0,16})\(/.exec(text.slice(i, i + 24));
    if (rm && !/[A-Za-z0-9_]/.test(text[i - 1] || ' ')) {
      const endTok = ')' + rm[1] + '"'; const k = text.indexOf(endTok, i + rm[0].length);
      if (k < 0) stop('raw string non chiusa');
      out += '"' + blank(text.slice(i + 1, k + endTok.length - 1)) + '"'; i = k + endTok.length; continue;
    }
    if (c === '"' || (c === "'" && !digitSep(text, i))) {
      let k = i + 1; while (k < n && text[k] !== c && text[k] !== '\n') { if (text[k] === '\\') k++; k++; }
      if (text[k] !== c) stop(`stringa non chiusa alla riga ${text.slice(0, i).split('\n').length}`);
      out += c + blank(text.slice(i + 1, k)) + c; i = k + 1; continue;
    }
    out += c; i++;
  }
  return out;
}

// ---------- unita' di primo livello ----------
// Ogni unita' comprende i commenti e le righe vuote che la precedono e il resto della sua ultima riga.
function units (text) {
  const code = codeOnly(text); const n = code.length; const out = [];
  let i = 0, depth = 0, paren = 0, start = 0, lineStart = true;
  const eol = (p) => { const k = code.indexOf('\n', p); return k < 0 ? n : k + 1; };
  const close = (e) => { out.push({ s: start, e }); start = e; };
  const endAfter = (p) => { const q = eol(p); return code.slice(p, q).trim() === '' ? q : p; };
  while (i < n) {
    const c = code[i];
    if (c === '\n') { lineStart = true; i++; continue; }
    if (lineStart && depth === 0 && c === '#') {
      let p = i; for (;;) { const q = eol(p); const line = code.slice(p, q).replace(/\n$/, ''); p = q; if (!/\\\s*$/.test(line) || p >= n) break; }
      close(p); i = p; lineStart = true; continue;
    }
    if (c !== ' ' && c !== '\t') lineStart = false;
    if (c === '(') paren++;
    else if (c === ')') paren--;
    else if (c === '{') depth++;
    else if (c === '}') {
      depth--;
      if (depth < 0) stop('graffa chiusa in piu\'');
      if (depth === 0 && paren === 0) {
        let p = i + 1; while (p < n && (code[p] === ' ' || code[p] === '\t')) p++;
        // struct X {...} var; oppure };
        // (la variabile solo sulla stessa riga e solo dopo un tipo: extern x; della riga dopo e' un'altra unita')
        if (code[p] === ';') p++;
        else if (/^\s*(?:template\s*<[^{;]*>\s*)?(?:typedef\s+)?(?:class|struct|union|enum)\b/.test(code.slice(start, i))) {
          const m = /^[ \t\w*&,\[\]]*;/.exec(code.slice(p)); if (m && /\w/.test(m[0])) p += m[0].length;
        }
        const e = endAfter(p); close(e); i = e; lineStart = code[e - 1] === '\n'; continue;
      }
    } else if (c === ';' && depth === 0 && paren === 0) {
      const e = endAfter(i + 1); close(e); i = e; lineStart = code[e - 1] === '\n'; continue;
    }
    i++;
  }
  if (depth !== 0 || paren !== 0) stop(`graffe o parentesi non bilanciate (graffe ${depth}, parentesi ${paren})`);
  if (start < n) out.push({ s: start, e: n, coda: true });
  return out.map((u) => ({ ...u, text: text.slice(u.s, u.e), code: code.slice(u.s, u.e) }));
}

const IDENT = /[A-Za-z_]\w*/g;
const identsOf = (code) => new Set(code.match(IDENT) || []);
const lineOf = (pos) => src.slice(0, pos).split('\n').length;

// static o thread_local che tengono stato (static constexpr no)
const STATE = /\b(static|thread_local)\b(?!\s+constexpr)/;
// il testo che sta ad almeno «min» graffe di profondita' (i corpi delle funzioni membro di una classe)
function deepText (c, min) {
  let d = 0, out = '';
  for (const ch of c) { if (ch === '{') d++; else if (ch === '}') d--; else if (d >= min) out += ch; else out += ' '; }
  return out;
}
// il primo «nome (» fuori dalle < >: in «std::function<void (int)> f ()» il nome e' f, non void
function firstCallName (pre) {
  const re = /(~?[A-Za-z_]\w*)\s*\(/g; let m;
  while ((m = re.exec(pre))) {
    const before = pre.slice(0, m.index);
    if ((before.match(/</g) || []).length === (before.match(/>/g) || []).length) return m;
  }
  return null;
}
// divide alle virgole di primo livello (fuori da ( ) [ ] { } < >)
function splitTop (s) {
  const out = []; let d = 0, last = 0;
  for (let i = 0; i < s.length; i++) {
    const ch = s[i];
    if ('([{<'.includes(ch)) d++; else if (')]}>'.includes(ch)) d--;
    else if (ch === ',' && d === 0) { out.push(s.slice(last, i)); last = i + 1; }
  }
  out.push(s.slice(last)); return out;
}

// ---------- classificazione ----------
// tipo: pp | extern | header (va sempre nell'intestazione) | ns (blocco namespace con voci) | mw | voce
function classifyItem (u, inAnonNs, nsName) {
  const c = u.code.trim();
  const it = { ...u, names: new Set(), dup: false, why: '' };
  const internal = inAnonNs;
  if (/^using\s+namespace\b/.test(c) || /^using\s+[\w:]+::\w+\s*;$/.test(c)) { it.kind = 'header'; it.dup = true; return it; }
  let m;
  if ((m = /^(?:template\s*<[^{;]*>\s*)?(class|struct|union|enum(?:\s+class|\s+struct)?)\s+([\w:]+)\s*(?:final\s*)?(?::[^{;]*)?\{/.exec(c))) {
    it.kind = 'tipo'; it.names.add(m[2].split('::').pop());
    if (m[1].startsWith('enum')) {
      const body = c.slice(c.indexOf('{') + 1, c.lastIndexOf('}'));
      for (const part of body.split(',')) { const e = /^\s*([A-Za-z_]\w*)/.exec(part); if (e) it.names.add(e[1]); }
    }
    const tail = c.slice(c.lastIndexOf('}') + 1).replace(/;\s*$/, '').trim();
    if (tail) { for (const v of tail.match(IDENT) || []) it.names.add(v); it.dup = false; it.why = 'tipo con variabile'; return it; }
    // dati static di classe (definiti fuori) e static locali nelle funzioni membro: stato, non si duplicano
    if (/\bstatic\b(?!\s+constexpr)[^;(){}]*;/.test(c)) { it.dup = false; it.why = 'membro static'; return it; }
    if (STATE.test(deepText(c, 2))) { it.dup = false; it.why = 'static locale in una funzione membro'; return it; }
    it.dup = true;
    return it;
  }
  if (/^(class|struct|union|enum)\s+[\w:]+\s*;$/.test(c)) { it.kind = 'decl'; it.names.add(c.replace(/;$/, '').trim().split(/\s+/).pop().split('::').pop()); it.dup = true; return it; }
  if ((m = /^(?:using\s+(\w+)\s*=|typedef\b[^;]*?\b(\w+)\s*;)/.exec(c))) { it.kind = 'tipo'; it.names.add(m[1] || m[2]); it.dup = true; return it; }
  const brace = c.indexOf('{');
  const hasBody = c.endsWith('}') && brace >= 0;
  const pre = hasBody ? c.slice(0, brace) : c;
  const fm = firstCallName(pre);
  if (hasBody && fm && !/=/.test(pre.slice(0, fm.index))) {
    it.kind = 'funzione'; it.names.add(fm[1]);
    const isStatic = /^(?:\[\[[^\]]*\]\]\s*)?static\b/.test(c);
    const body = c.slice(brace);
    if (!(internal || isStatic)) { it.dup = false; it.why = 'funzione a collegamento esterno'; }
    else if (STATE.test(body)) { it.dup = false; it.why = 'static locale (stato)'; }
    else it.dup = true;
    return it;
  }
  // dichiarazione di funzione: davanti al nome c'e' un tipo e fra le parentesi solo parametri. «static T x (3);»,
  // «QHash<..> g (16);» o «T x ("a");» sono variabili costruite: hanno un numero, una stringa o una graffa fra le
  // parentesi, oppure nessun tipo davanti al nome
  if (!hasBody && fm && c.endsWith(';') && !/=/.test(pre.slice(0, fm.index))) {
    const args = pre.slice(fm.index + fm[0].length);
    const typeBefore = (pre.slice(0, fm.index).replace(/\b(static|inline|extern|constexpr|const)\b/g, '').match(IDENT) || []).length > 0;
    if (typeBefore && !/(^|[^\w])[0-9]|["'{]/.test(args)) { it.kind = 'decl'; it.names.add(fm[1]); it.dup = true; return it; }
  }
  // variabile, anche con piu' nomi: «constexpr int a = 47, b = 60;»
  it.kind = 'variabile';
  const decl = c.replace(/;\s*$/, '');
  const parts = splitTop(decl);
  const vpre = parts[0].split(/[={[(]/)[0];
  const ids = vpre.match(IDENT) || [];
  if (ids.length) it.names.add(ids[ids.length - 1]);
  for (const p of parts.slice(1)) { const e = /^[\s*&]*([A-Za-z_]\w*)/.exec(p); if (e) it.names.add(e[1]); }
  const isConst = /\bconstexpr\b/.test(vpre) || (/\bconst\b/.test(vpre) && !/\*/.test(vpre));
  if (STATE.test(decl.slice(vpre.length))) { it.dup = false; it.why = 'static nell\'inizializzatore (stato)'; }
  else if (isConst && (internal || !/\bextern\b/.test(vpre))) it.dup = true;
  else { it.dup = false; it.why = 'variabile (stato)'; }
  return it;
}

function classifyTop (u) {
  const c = u.code.trim();
  if (c === '') return [{ ...u, kind: 'vuoto' }];
  if (c.startsWith('#')) {
    if (/^#\s*include\b/.test(c)) return [{ ...u, kind: 'include' }];
    stop(`direttiva non gestita alla riga ${lineOf(u.s)}: ${c.split('\n')[0]}`);
  }
  // macro davanti a un namespace (Q_DECLARE_METATYPE (x) namespace {...}): la macro diventa una unita' a se'
  const pm = /^([A-Z_][A-Z0-9_]*\s*\([^()]*\)\s*)+(?=namespace\b)/.exec(c);
  if (pm) {
    const off = u.code.indexOf(c) + pm[0].length;
    const a = { s: u.s, e: u.s + off, text: u.text.slice(0, off), code: u.code.slice(0, off), kind: 'header' };
    const b = { s: u.s + off, e: u.e, text: u.text.slice(off), code: u.code.slice(off) };
    return [a, ...classifyTop(b)];
  }
  if (/^extern\b/.test(c)) return [{ ...u, kind: 'header' }];
  const nm = /^namespace\s*(\w*)\s*\{/.exec(c);
  if (nm) {
    const open = u.code.indexOf('{') + 1, closeAt = u.code.lastIndexOf('}');
    const inner = u.text.slice(open, closeAt);
    const ns = { ...u, kind: 'ns', name: nm[1], openText: u.text.slice(0, open), closeText: u.text.slice(closeAt) };
    const parts = units(inner);
    // commenti fra l'ultima voce e la } (unita' senza codice in coda): restano con la chiusura
    while (parts.length && parts[parts.length - 1].code.trim() === '') ns.closeText = parts.pop().text + ns.closeText;
    if (parts.some((x) => x.code.trim() === '')) stop(`testo senza codice in mezzo al namespace della riga ${lineOf(u.s)}`);
    ns.items = parts.map((x) => classifyItem({ ...x, s: u.s + open + x.s, e: u.s + open + x.e }, nm[1] === '', nm[1]));
    for (const x of ns.items) { x.ns = ns; if (x.kind === 'ns' || /^namespace\b/.test(x.code.trim())) stop(`namespace annidato alla riga ${lineOf(x.s)}`); }
    // testo in coda al blocco (righe vuote, commenti) resta con la chiusura
    return [ns];
  }
  const head = (c.indexOf('{') >= 0 ? c.slice(0, c.indexOf('{')) : c);
  const mm = /\bMainWindow::(~?\w+)\s*\(/.exec(head);
  if (mm && !/^(struct|class)\b/.test(c)) {
    if (/\b(inline|template)\b/.test(head)) stop(`funzione MainWindow::${mm[1]} inline o template alla riga ${lineOf(u.s)}`);
    return [{ ...u, kind: 'mw', name: mm[1] }];
  }
  return [classifyItem(u, false, '')];
}

const all = units(src).flatMap(classifyTop);
// commento iniziale del file: resta in testa a mainwindow_nbmlayout.cpp
const first = all[0];
const lead = /^(?:\s*(?:\/\/[^\n]*\n|\/\*[\s\S]*?\*\/))*\s*/.exec(first.text)[0];

// ---------- zone ----------
const zoneCfg = JSON.parse(fs.readFileSync(ZONE_FILE, 'utf8'));
const rules = zoneCfg.zone.flatMap((z) => z.funzioni.map((r) => ({ z: z.file, re: new RegExp('^(?:' + r + ')$') })));
const BASE = 'mainwindow_nbmlayout.cpp';
const mws = all.filter((u) => u.kind === 'mw');
const usedRules = new Set();
for (const u of mws) {
  const r = rules.find((x) => x.re.test(u.name));
  u.zone = r ? r.z : BASE; if (r) usedRules.add(r);
}
for (const r of rules) if (!usedRules.has(r)) console.warn(`avviso: la regola ${r.re} (${r.z}) non prende nessuna funzione`);

// ---------- aiutanti: gruppi per nome e zone che li usano ----------
const items = [];
for (const u of all) { if (u.kind === 'ns') items.push(...u.items); else if (['tipo', 'funzione', 'decl', 'variabile'].includes(u.kind)) items.push(u); }
for (const it of items) it.refs = identsOf(it.code);
for (const u of mws) u.refs = identsOf(u.code);
const parent = new Map(items.map((x) => [x, x]));
const find = (x) => { while (parent.get(x) !== x) x = parent.get(x); return x; };
const byName = new Map();
for (const it of items) for (const nm of it.names) {
  if (byName.has(nm)) parent.set(find(it), find(byName.get(nm))); else byName.set(nm, it);
}
const groups = new Map();
for (const it of items) { const r = find(it); if (!groups.has(r)) groups.set(r, { items: [], users: new Set(), names: new Set() }); const g = groups.get(r); g.items.push(it); for (const nm of it.names) g.names.add(nm); }
const groupOfName = (nm) => (byName.has(nm) ? groups.get(find(byName.get(nm))) : null);
const ALL = '*';
for (const u of mws) for (const nm of u.refs) { const g = groupOfName(nm); if (g) g.users.add(u.zone); }
for (const u of all) if (u.kind === 'header') for (const nm of identsOf(u.code)) { const g = groupOfName(nm); if (g) g.users.add(ALL); }
for (let changed = true; changed;) {
  changed = false;
  for (const g of groups.values()) for (const it of g.items) for (const nm of it.refs) {
    const h = groupOfName(nm); if (!h || h === g) continue;
    for (const z of g.users) if (!h.users.has(z)) { h.users.add(z); changed = true; }
  }
}
const errors = [];
for (const g of groups.values()) {
  const zones = [...g.users];
  if (zones.length === 0) g.place = BASE;
  else if (zones.length === 1 && zones[0] !== ALL) g.place = zones[0];
  else {
    g.place = 'comune';
    for (const it of g.items) if (!it.dup)
      errors.push(`riga ${lineOf(it.s)}: ${[...it.names].join(', ')} (${it.why}) serve a ${zones.join(', ')}: metti queste funzioni nella stessa zona`);
  }
  for (const it of g.items) it.place = g.place;
}
if (errors.length) { console.error('Aiutanti con stato usati da piu\' zone:\n  ' + errors.join('\n  ')); process.exit(3); }

// Un tipo del namespace anonimo messo nell'intestazione sarebbe un tipo diverso in ogni file .cpp, con un typeinfo
// suo. Due guai:
//  - dynamic_cast e typeid fra file diversi falliscono senza avvisi: NbmBodySplitter, NbmVScroll, NbmHScroll e
//    NbmLeftColumn nascono in nbmBuildMockupLayout (barre) e si cercano con dynamic_cast in nbmFitMainArrangement e
//    nbmSetAsideWindow (viste) e nbmRefreshWspr (stato): darebbero sempre nullptr (revisione del 17/12);
//  - un tipo a collegamento esterno dell'intestazione (struct MainWindow::NbmMockup) con un campo di quel tipo
//    (MsLevelBar *) da' -Wsubobject-linkage (errore con -Werror) ed e' una violazione dell'ODR.
// Per questo TUTTI i tipi anonimi che vanno nell'intestazione, e quelli che essi usano, vanno in un namespace con
// nome, seguiti da una using: il testo della classe non cambia, il nome si trova come prima e il tipo e' uno solo.
// (Le funzioni membro sono tutte dentro la classe, quindi inline: nessuna definizione doppia.)
const PROMO_NS = 'nbm_layout_comune';
const promote = new Set();
const isAnon = (it) => it.ns && it.ns.name === '';
const extTypes = items.filter((it) => it.place === 'comune' && it.kind === 'tipo');
for (const it of extTypes) if (isAnon(it)) promote.add(it);
for (const todo = [...extTypes]; todo.length;) {
  const t = todo.pop();
  for (const nm of t.refs) {
    const g = groupOfName(nm); if (!g || g.items.includes(t)) continue;
    for (const it of g.items) {
      if (!isAnon(it) || promote.has(it) || it.place !== 'comune') continue;
      if (it.kind !== 'tipo') continue;   // le funzioni non hanno campi: restano dove sono
      promote.add(it); todo.push(it);
    }
  }
}

// ---------- uscita ----------
const files = new Map(); // nome -> lista di pezzi di testo
const put = (f, t) => { if (!files.has(f)) files.set(f, []); files.get(f).push(t); };
const includes = [];
for (const u of all) {
  if (u.kind === 'include') { includes.push(u === first ? u.text.slice(lead.length) : u.text); continue; }
  if (u.kind === 'header') { put('comune', u.text); continue; }
  if (u.kind === 'mw') { put(u.zone, u.text); continue; }
  if (u.kind === 'vuoto') { put(BASE, u.text); continue; }
  if (u.kind === 'ns') {
    // ogni file riceve il blocco namespace con le sole voci sue, nell'ordine originale
    // le voci promosse (vedi sopra) spezzano il blocco anonimo: prima, la voce nel namespace con nome, dopo
    const per = new Map();
    let emitted = false;
    const flush = (f) => { const texts = per.get(f); if (texts && texts.length) { put(f, u.openText + texts.join('') + u.closeText); emitted = true; } per.set(f, []); };
    for (const it of u.items) {
      if (promote.has(it)) {
        flush('comune');
        // di un enum class si importa solo il tipo: i suoi valori non sono nomi del namespace
        const scoped = /^\s*enum\s+(class|struct)\b/.test(it.code);
        const nms = scoped ? [[...it.names][0]] : [...it.names];
        put('comune', `\nnamespace ${PROMO_NS}   // voce 468: un tipo solo in tutti i file (dynamic_cast, ODR)\n{` +
          it.text.replace(/\s+$/, '') + `\n}\n${nms.map((nm) => `using ${PROMO_NS}::${nm};\n`).join('')}`);
        emitted = true;
        continue;
      }
      if (!per.has(it.place)) per.set(it.place, []); per.get(it.place).push(it.text);
    }
    for (const f of per.keys()) flush(f);
    // blocco fatto solo di tipi promossi: i suoi commenti di apertura e chiusura restano nell'intestazione
    if (!emitted) put('comune', u.openText + u.closeText);
    continue;
  }
  put(u.place, u.text);
}

const zoneDesc = new Map(zoneCfg.zone.map((z) => [z.file, z.descrizione]));
const fileOut = new Map();
const header = [
  '// NBMODES-IC8TEM: parti comuni dei file widgets/mainwindow_nbmlayout*.cpp.',
  '// IC8TEM-Claude (voce 468, IC8TEM: «si procedi», 17/12): generato da tools/dividi-nbmlayout.mjs dividendo',
  '// mainwindow_nbmlayout.cpp. Contiene tutti gli #include del file originale e gli aiutanti (tipi, dichiarazioni,',
  '// funzioni e costanti senza stato) usati da piu\' di uno dei file divisi, copiati tali e quali.',
  '// Le pragma tolgono solo l\'avviso «definito ma non usato» per i file che non usano tutti gli aiutanti.',
  '#ifndef NBMODES_MAINWINDOW_NBMLAYOUT_COMUNE_HPP',
  '#define NBMODES_MAINWINDOW_NBMLAYOUT_COMUNE_HPP',
  '',
  includes.join('').replace(/\s+$/, ''),
  '',
  '#pragma GCC diagnostic push',
  '#pragma GCC diagnostic ignored "-Wunused-function"',
  '#pragma GCC diagnostic ignored "-Wunused-variable"',
  '#ifdef __clang__',
  '#pragma GCC diagnostic ignored "-Wunused-const-variable"',
  '#pragma GCC diagnostic ignored "-Wunneeded-internal-declaration"',
  '#endif',
  '',
  (files.get('comune') || []).join('').replace(/^\s+/, '').replace(/\s+$/, ''),
  '',
  '#pragma GCC diagnostic pop',
  '',
  '#endif',
  '',
].join('\n');
fileOut.set(HDR_REL, header);
const inc = '#include "mainwindow_nbmlayout_comune.hpp"   // voce 468: include e aiutanti comuni\n';
fileOut.set(SRC_REL, lead.replace(/\s+$/, '') + '\n\n' + inc + '\n' + (files.get(BASE) || []).join('').replace(/^\s+/, ''));
const zoneFiles = zoneCfg.zone.map((z) => z.file).filter((f) => files.has(f));
for (const f of zoneFiles) {
  fileOut.set('widgets/' + f, [
    `// NBMODES-IC8TEM: ${zoneDesc.get(f)}`,
    '// IC8TEM-Claude (voce 468, IC8TEM: «si procedi», 17/12): parte di mainwindow_nbmlayout.cpp, divisa con',
    '// tools/dividi-nbmlayout.mjs. Funzioni e commenti sono quelli del file originale, nello stesso ordine.',
    '',
    inc,
    '',
  ].join('\n') + files.get(f).join('').replace(/^\s+/, ''));
}

// controllo: ogni riga di codice dell'originale (tolti gli #include e le righe vuote) si ritrova nell'uscita
// lo stesso numero di volte o di piu' (di piu' solo per gli aiutanti comuni e le aperture dei namespace)
const count = (texts) => { const m = new Map(); for (const t of texts) for (const l of t.split('\n')) { const k = l.trim(); if (k) m.set(k, (m.get(k) || 0) + 1); } return m; };
const before = count([src]);
const after = count([...fileOut.values()]);
for (const [l, k] of before) if ((after.get(l) || 0) < k) stop(`riga persa nella divisione: «${l.slice(0, 100)}»`);

// controllo 2 (revisione del 17/12): ogni funzione e ogni aiutante sta nel file previsto una volta sola e negli altri
// mai; ogni aiutante usato da un file e' definito nel file stesso o nell'intestazione
const fileOf = (place) => (place === BASE ? SRC_REL : place === 'comune' ? HDR_REL : 'widgets/' + place);
const occ = (hay, needle) => { let k = 0, p = 0; while ((p = hay.indexOf(needle, p)) >= 0) { k++; p += needle.length; } return k; };
const placeErr = [];
for (const it of [...mws.map((u) => ({ o: u, place: u.zone, what: 'MainWindow::' + u.name })), ...items.map((x) => ({ o: x, place: x.place, what: [...x.names].join(', ') }))]) {
  const want = fileOf(it.place);
  const t = promote.has(it.o) ? it.o.text.replace(/\s+$/, '') : it.o.text;
  const long = t.trim().length >= 30;
  for (const [f, body] of fileOut) {
    const k = occ(body, t);
    if (f === want ? (long ? k !== 1 : k < 1) : (long && k !== 0)) placeErr.push(`riga ${lineOf(it.o.s)} (${it.what}): ${k} volte in ${f}, attesa in ${want}`);
  }
  for (const nm of identsOf(it.o.code)) {
    const g = groupOfName(nm); if (!g || g.items.includes(it.o)) continue;
    if (g.place !== it.place && g.place !== 'comune') placeErr.push(`riga ${lineOf(it.o.s)} (${it.what}, in ${want}) usa ${nm}, che sta in ${fileOf(g.place)}`);
  }
}
if (placeErr.length) stop('divisione incoerente:\n  ' + placeErr.slice(0, 30).join('\n  '));

console.log(`Origine: ${SRC_REL}, ${src.split('\n').length} righe, ${mws.length} funzioni MainWindow::, ${items.length} aiutanti.`);
for (const [f, t] of fileOut) {
  const nmw = f === SRC_REL ? mws.filter((u) => u.zone === BASE).length : f === HDR_REL ? 0 : mws.filter((u) => 'widgets/' + u.zone === f).length;
  console.log(`  ${f.padEnd(48)} ${String(t.split('\n').length).padStart(6)} righe, ${nmw} funzioni`);
}
const shared = [...groups.values()].filter((g) => g.place === 'comune');
console.log(`Aiutanti comuni (${shared.length}): ${shared.map((g) => [...g.names][0]).join(', ')}`);

if (!SCRIVI) { console.log('Prova a vuoto: niente scritto (aggiungi --scrivi).'); process.exit(0); }
// prima si prepara Sources.cmake, poi si scrive tutto: se manca la riga non resta una divisione a meta'
const sp = path.join(ROOT, SOURCES_REL);
const sraw = fs.readFileSync(sp, 'utf8');
const SNL = sraw.includes('\r\n') ? '\r\n' : '\n';
const lines = sraw.split(SNL);
const at = lines.findIndex((l) => l.trim() === SRC_REL);
if (at < 0) stop(`${SRC_REL} non trovato in ${SOURCES_REL}`);
for (const f of zoneFiles) if (fs.existsSync(path.join(ROOT, 'widgets', f))) stop(`widgets/${f} esiste gia'`);
const indent = /^\s*/.exec(lines[at])[0];
// anche l'intestazione, come le altre .hpp dell'elenco: cosi' lupdate legge i tr() degli aiutanti comuni (MsLevelBar)
lines.splice(at + 1, 0, `${indent}${HDR_REL}   # voce 468: include e aiutanti comuni`,
  ...zoneFiles.map((f) => `${indent}widgets/${f}   # voce 468: parte di mainwindow_nbmlayout.cpp`));
const out = (t) => (NL === '\r\n' ? t.replace(/\n/g, '\r\n') : t);
for (const [f, t] of fileOut) fs.writeFileSync(path.join(ROOT, f), out(t));
fs.writeFileSync(sp, lines.join(SNL));
console.log(`Scritti ${fileOut.size} file e aggiornato ${SOURCES_REL}.`);
