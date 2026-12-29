// IC8TEM-Claude (23/12, voce 758, IC8TEM: «in tedesco voglio un pdf con colori e immagini se servano a spiegare»,
// «anche in italiano pdf con immagini»): dai testi docs/Q65-BESSEL-de.md, -it.md e -en.md crea i PDF con le figure a colori.
// Il testo resta solo nei .md; qui ci sono le figure. I numeri dei grafici si leggono dalle tabelle dei .md.
// Serve: node, pandoc e Chrome/Chromium (variabile CHROME se non si trova). Uso: node docs/build-q65-bessel.mjs [de] [it] [en]
// 25/12: anche in inglese (IC8TEM: «carica i pdf bessel route su github»)
import {execFileSync} from 'node:child_process';
import {existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {dirname, join} from 'node:path';
import {fileURLToPath, pathToFileURL} from 'node:url';

const docs = dirname (fileURLToPath (import.meta.url));
const chrome = process.env.CHROME || ['C:/Program Files/Google/Chrome/Application/chrome.exe', '/usr/bin/google-chrome',
  '/usr/bin/chromium', '/usr/bin/chromium-browser'].find (existsSync);
if (!chrome) throw new Error ('Chrome non trovato: imposta la variabile CHROME');

// blu = metodo di prima, arancione = Bessel, in tutte le figure
const BLUE = '#2a78d6', ORANGE = '#eb6834', NAVY = '#1f4e8c', INK = '#222', SOFT = '#5c6670', GRID = '#dde4ec', PALE = '#c9d1da';

const L = {
  de: {
    lang: 'de', subtitle: 'NBMODES-IC8TEM ab 1.14.0 · Erklärung mit Bildern',
    afterShort: '## 1. ', fig1: 'In anderen Fällen', fig2: '**Jetzt: Zuerst', fig3: '**Das Zeichen (B).**', fig4: '**Wo sie nicht',
    fig5: '- **Stabile, schmale', fig6: '- Liest die Bessel', fig7: '- Nach Entscheidung',
    old: 'Bisher', bes: 'Mit Bessel',
    tiles: [['126 → 188', 'dekodiert, von je 200', '60A, −27 dB, stabil, simuliert'],
            ['+28 %', 'Rechenzeit, wenn nichts da ist', 'gemessen auf dem Entwicklungs-PC'],
            ['0', 'Tests im Funkbetrieb', 'alle Signale sind simuliert']],
    cap: ['Der Weg über den Mond (Schema, nicht maßstäblich). Der Ton geht schmal hinaus und kann verbreitert zurückkommen.',
      'Zwei Signale, zwei Arten zu messen (Schema, keine Messdaten). Farbig: die Bins, die in die Auswertung eingehen.',
      'Reihenfolge im Decoder, vereinfacht. Sobald ein Schritt die Nachricht liest, ist die Suche nach diesem Signal beendet.',
      'So sieht eine Zeile mit dem Zeichen (B) aus (erfundenes Beispiel).',
      'Dekodierte Dateien von je 200, ohne bekannte Rufzeichen, simulierte Signale. Die Werte stehen in der Tabelle oben.',
      'Mittlere Rechenzeit für einen Durchgang nur mit Rauschen (Entwicklungs-PC, ein Thread, Tiefe „Tief“).',
      'Der Menüpunkt (gezeichnet, kein Bildschirmfoto). Mit Häkchen ist die Bessel-Metrik eingeschaltet.'],
    fig: 'Bild',
    moon: {moon: 'Mond', moonSub: 'unebene Oberfläche', earthA: 'Sendestation', earthB: 'Empfangsstation', sent: 'gesendet: schmal',
      calm: 'empfangen: noch schmal', wide: 'empfangen: verbreitert', calmTag: 'Hier hilft Bessel', wideTag: 'Hier helfen die breiten Modelle', freq: 'Frequenz'},
    grid: {cols: ['Bisher: mehrere Bins addieren', 'Bessel: nur das mittlere Bin'], rows: ['Schmales Signal', 'Breites Signal'],
      v: [['Viel Rauschen wird mitgezählt', false], ['Nur der Ton zählt', true], ['Die ganze Energie wird genutzt', true], ['Energie an den Seiten geht verloren', false]],
      noise: 'Rauschen'},
    flow: [['1', 'Bekannte Rufzeichen', 'Suche in der Liste', 'Zeile mit q3'], ['2', 'Bessel-Metrik', 'ein Bin pro Ton', 'q0, q1, q2 mit (B)'],
      ['3', 'Breite Modelle', 'mehrere Breiten', 'q0, q1, q2 ohne (B)']], no: 'nicht gelesen', neu: 'NEU',
    line: ['Uhrzeit', 'dB', 'Zeitversatz', 'Tonhöhe', 'Nachricht', 'Kürzel', 'mit Bessel gelesen'],
    groups: ['Stabile, schmale Signale', 'Durch Doppler verbreitert'], files: 'dekodierte Dateien von 200',
    ms: 'Millisekunden', cases: ['60A, ohne Rufzeichen', '60A, mit Rufzeichen', '60B, ohne Rufzeichen'],
    menu: ['Dekodieren', 'Q65 Pile-up (EME-DXpedition)', 'Q65 Mehrfach-FTOL (schmale Fenster)', 'Q65 Bessel metric (narrow signals)', 'Hier klicken: ein oder aus'],
  },
  it: {
    lang: 'it', subtitle: 'NBMODES-IC8TEM dalla 1.14.0 · Spiegazione con immagini',
    afterShort: '## 1. ', fig1: 'Altre volte il segnale', fig2: '**Adesso: prima', fig3: '**Il segno (B).**', fig4: '**Dove non si usa',
    fig5: '- **Segnali fermi', fig6: '- Se la Bessel legge', fig7: '- Per decisione',
    old: 'Prima', bes: 'Con la Bessel',
    tiles: [['126 → 188', 'periodi letti su 200', '60A, −27 dB, segnale fermo simulato'],
            ['+28%', 'di calcolo a banda vuota', 'misurato sul PC di sviluppo'],
            ['0', 'prove in aria', 'tutti i segnali sono simulati']],
    cap: ['Il percorso via Luna (schema, non in scala). Il tono parte stretto e può tornare allargato.',
      'Due segnali, due modi di misurarli (schema, non dati misurati). A colori: i bin che entrano nel calcolo.',
      'L\'ordine delle prove nel decoder, semplificato. Appena un passo legge il messaggio, la ricerca di quel segnale finisce.',
      'Come appare una riga con il segno (B) (esempio inventato).',
      'File letti su 200 per ogni caso, senza nominativi noti, segnali simulati. I valori sono nella tabella qui sopra.',
      'Tempo medio di calcolo per un periodo di solo rumore (PC di sviluppo, un thread, decodifica «Profondo»).',
      'La voce di menu (disegnata, non è una foto dello schermo). Con la spunta la metrica di Bessel è accesa.'],
    fig: 'Figura',
    moon: {moon: 'Luna', moonSub: 'superficie irregolare', earthA: 'Chi trasmette', earthB: 'Chi riceve', sent: 'trasmesso: stretto',
      calm: 'ricevuto: ancora stretto', wide: 'ricevuto: allargato', calmTag: 'Qui aiuta la Bessel', wideTag: 'Qui servono i modelli larghi', freq: 'frequenza'},
    grid: {cols: ['Prima: somma di più bin', 'Bessel: solo il bin centrale'], rows: ['Segnale stretto', 'Segnale largo'],
      v: [['Si somma anche molto rumore', false], ['Conta solo il tono', true], ['Si usa tutta l\'energia', true], ['L\'energia ai lati si perde', false]],
      noise: 'rumore'},
    flow: [['1', 'Nominativi noti', 'ricerca nella lista', 'riga con q3'], ['2', 'Metrica di Bessel', 'un bin per tono', 'q0, q1, q2 con (B)'],
      ['3', 'Modelli larghi', 'diverse larghezze', 'q0, q1, q2 senza (B)']], no: 'non letto', neu: 'NUOVO',
    line: ['ora', 'dB', 'ritardo', 'tono', 'messaggio', 'sigla', 'letta con la Bessel'],
    groups: ['Segnali fermi e stretti', 'Allargati dal Doppler'], files: 'file letti su 200',
    ms: 'millisecondi', cases: ['60A, senza nominativi', '60A, con i nominativi', '60B, senza nominativi'],
    menu: ['Decodifica', 'Q65 Pile-up (DXpedition EME)', 'Q65, FTOL multiplo (finestre strette)', 'Q65, metrica di Bessel (segnali stretti)', 'Clic qui: accesa o spenta'],
  },
  en: {
    lang: 'en', subtitle: 'NBMODES-IC8TEM since 1.14.0 · Explained with pictures',
    afterShort: '## 1. ', fig1: 'At other times', fig2: '**Now: the narrow', fig3: '**The (B) mark.**', fig4: '**Where it is not',
    fig5: '- **Steady, narrow', fig6: '- If the Bessel', fig7: '- By IC8TEM',
    old: 'Before', bes: 'With Bessel',
    tiles: [['126 → 188', 'periods decoded out of 200', '60A, −27 dB, steady simulated signal'],
            ['+28%', 'computing with nothing there', 'measured on the development PC'],
            ['0', 'on-air tests', 'all the signals are simulated']],
    cap: ['The path via the Moon (sketch, not to scale). The tone leaves narrow and may come back widened.',
      'Two signals, two ways to measure them (sketch, not measured data). In colour: the bins used in the calculation.',
      'The order of attempts in the decoder, simplified. As soon as a step reads the message, the search for that signal ends.',
      'What a line with the (B) mark looks like (made-up example).',
      'Files decoded out of 200 in each case, without known callsigns, simulated signals. The values are in the table above.',
      'Average computing time for a period of noise only (development PC, one thread, "Deep" decoding).',
      'The menu entry (drawn, not a screenshot). A tick means the Bessel metric is on.'],
    fig: 'Figure',
    moon: {moon: 'Moon', moonSub: 'rough surface', earthA: 'Transmitting', earthB: 'Receiving', sent: 'sent: narrow',
      calm: 'received: still narrow', wide: 'received: widened', calmTag: 'Bessel helps here', wideTag: 'Wide models work here', freq: 'frequency'},
    grid: {cols: ['Before: sum of several bins', 'Bessel: the central bin only'], rows: ['Narrow signal', 'Wide signal'],
      v: [['A lot of noise is added too', false], ['Only the tone counts', true], ['All the energy is used', true], ['Energy at the sides is lost', false]],
      noise: 'noise'},
    flow: [['1', 'Known callsigns', 'search in the list', 'line with q3'], ['2', 'Bessel metric', 'one bin per tone', 'q0, q1, q2 with (B)'],
      ['3', 'Wide models', 'several widths', 'q0, q1, q2 without (B)']], no: 'not read', neu: 'NEW',
    line: ['time', 'dB', 'delay', 'tone', 'message', 'tag', 'read with Bessel'],
    groups: ['Steady, narrow signals', 'Widened by Doppler'], files: 'files decoded out of 200',
    ms: 'milliseconds', cases: ['60A, no callsigns', '60A, with callsigns', '60B, no callsigns'],
    menu: ['Decode', 'Q65 Pile-up (EME DXpedition)', 'Q65 multiple FTOL (narrow windows)', 'Q65 Bessel metric (narrow signals)', 'Click here: on or off'],
  },
};

const esc = s => String (s).replace (/&/g, '&amp;').replace (/</g, '&lt;');
const text = (x, y, s, o = {}) => `<text x="${x}" y="${y}" font-size="${o.size || 12}" fill="${o.fill || INK}" text-anchor="${o.a || 'start'}"`
  + `${o.b ? ' font-weight="700"' : ''}${o.mono ? ' font-family="Consolas, monospace"' : ''}>${esc (s)}</text>`;
const rect = (x, y, w, h, fill, r = 0, extra = '') => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${fill}" ${extra}/>`;
const line = (x1, y1, x2, y2, c, w = 2, extra = '') => `<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" stroke="${c}" stroke-width="${w}" ${extra}/>`;
const svg = (h, body) => `<svg viewBox="0 0 680 ${h}" width="100%" xmlns="http://www.w3.org/2000/svg" role="img">`
  + `<defs>${[['n', NAVY], ['o', ORANGE], ['b', BLUE], ['s', SOFT]].map (([i, c]) => `<marker id="a${i}" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0 0L10 5L0 10z" fill="${c}"/></marker>`).join ('')}</defs>${body}</svg>`;
// barra con l'estremita' arrotondata e la base diritta
const hbar = (x, y, w, h, c) => {const r = Math.min (4, w / 2); return `<path d="M${x} ${y}h${w - r}a${r} ${r} 0 0 1 ${r} ${r}v${h - 2 * r}a${r} ${r} 0 0 1 -${r} ${r}h-${w - r}z" fill="${c}"/>`;};

// altezze disegnate, uguali a ogni esecuzione
const NOISE = [9, 14, 7, 12, 16, 8, 11, 15, 10, 13, 8, 14, 9];
const NARROW = NOISE.map ((n, i) => i === 6 ? 70 : n);
const WIDE = NOISE.map ((n, i) => n + [0, 0, 0, 8, 20, 30, 34, 29, 19, 9, 0, 0, 0][i]);
const bins = (x, base, data, w, colour) => data.map ((h, i) => rect ((x + i * w).toFixed (1), base - h, w - 2, h, colour (i), 1.5)).join ('');

function figMoon (t) {
  let s = rect (0, 0, 680, 262, '#f3f6fa', 8);
  s += `<circle cx="340" cy="62" r="42" fill="#d5d9de" stroke="#a9b1ba"/>` + [[322, 48, 9], [354, 72, 11], [360, 42, 6], [328, 82, 6], [342, 60, 4]]
    .map (([x, y, r]) => `<circle cx="${x}" cy="${y}" r="${r}" fill="#b9c0c8"/>`).join ('');
  s += text (286, 34, t.moon, {b: 1, size: 13, a: 'end'}) + text (286, 50, t.moonSub, {fill: SOFT, size: 11, a: 'end'});
  const dish = (x, flip) => `<g transform="translate(${x} 168) scale(${flip ? -1 : 1} 1)"><path d="M-14 -26A26 26 0 0 0 16 4z" fill="${NAVY}"/><path d="M0 -8L12 -22" stroke="${NAVY}" stroke-width="2"/><path d="M-2 0L-10 24M-2 0L8 24M-14 24H12" stroke="${NAVY}" stroke-width="3" fill="none"/></g>`;
  s += dish (70, false) + dish (420, true);
  s += line (92, 142, 296, 80, NAVY, 2.5, 'marker-end="url(#an)"') + line (372, 100, 408, 138, NAVY, 2.5, 'marker-end="url(#an)"');
  s += text (70, 212, t.earthA, {a: 'middle', b: 1}) + text (420, 212, t.earthB, {a: 'middle', b: 1});
  // spettro trasmesso
  s += bins (130, 226, NARROW.map ((h, i) => i === 6 ? 52 : 1), 9, i => i === 6 ? NAVY : PALE) + text (187, 244, t.sent, {a: 'middle', size: 11});
  // spettri ricevuti
  s += rect (478, 8, 194, 116, '#fff', 6, `stroke="${ORANGE}" stroke-width="1.5"`) + bins (517, 84, NARROW.map (h => h * .8), 9, i => i === 6 ? ORANGE : PALE)
    + text (575, 101, t.calm, {a: 'middle', size: 11}) + text (575, 116, t.calmTag, {a: 'middle', size: 11.5, b: 1});
  s += rect (478, 136, 194, 116, '#fff', 6, `stroke="${BLUE}" stroke-width="1.5"`) + bins (517, 212, WIDE.map (h => h * .95), 9, i => i > 2 && i < 10 ? BLUE : PALE)
    + text (575, 229, t.wide, {a: 'middle', size: 11}) + text (575, 244, t.wideTag, {a: 'middle', size: 11.5, b: 1});
  return svg (262, s);
}

function figGrid (t) {
  let s = '';
  t.cols.forEach ((c, i) => {s += rect (100 + i * 292, 0, 284, 26, i ? ORANGE : BLUE, 5) + text (242 + i * 292, 18, c, {a: 'middle', b: 1, fill: i ? '#1d1108' : '#fff', size: 12.5});});
  for (let r = 0; r < 2; ++r) {
    const y = 34 + r * 134;
    const words = t.rows[r].split (' ');
    s += text (0, y + 54, words[0], {b: 1, size: 13}) + text (0, y + 71, words.slice (1).join (' '), {b: 1, size: 13});
    for (let c = 0; c < 2; ++c) {
      const x = 100 + c * 292, [verdict, good] = t.v[r * 2 + c];
      s += rect (x, y, 284, 126, '#fff', 6, `stroke="${GRID}" stroke-width="1.5"`);
      const used = c ? i => i === 6 : i => i > 2 && i < 10;
      const bx = x + 64, from = c ? 6 : 3, n = c ? 1 : 7;
      s += rect (bx + from * 12 - 3, y + 8, n * 12 + 4, 84, c ? '#fde9e0' : '#e4eefb', 3);
      s += bins (bx, y + 90, r ? WIDE : NARROW, 12, i => used (i) ? (c ? ORANGE : BLUE) : PALE) + line (x + 40, y + 91, x + 244, y + 91, '#9aa5b1', 1);
      // il giudizio non e' affidato al solo colore: segno e frase
      const cx = x + 18, cy = y + 109;
      s += `<circle cx="${cx}" cy="${cy}" r="8" fill="${good ? '#00763a' : '#8a939c'}"/>` + (good
        ? `<path d="M${cx - 4} ${cy}l3 3l5 -6" stroke="#fff" stroke-width="2" fill="none"/>` : `<path d="M${cx - 3} ${cy - 3}l6 6m0 -6l-6 6" stroke="#fff" stroke-width="2"/>`);
      s += text (x + 32, y + 113, verdict, {size: 12});
    }
  }
  return svg (296, s);
}

function figFlow (t) {
  let s = '';
  t.flow.forEach (([n, title, sub, out], i) => {
    const x = i * 238, c = i === 1 ? ORANGE : BLUE;
    s += rect (x + 1, 14, 202, 78, i === 1 ? '#fde9e0' : '#eaf2fc', 8, `stroke="${c}" stroke-width="2"`);
    s += `<circle cx="${x + 24}" cy="42" r="13" fill="${NAVY}"/>` + text (x + 24, 46.5, n, {a: 'middle', b: 1, fill: '#fff', size: 13});
    s += text (x + 45, 46, title, {b: 1, size: 13}) + text (x + 45, 66, sub, {fill: SOFT});
    if (i === 1) s += rect (x + 144, 4, 52, 19, NAVY, 9) + text (x + 170, 17.5, t.neu, {a: 'middle', b: 1, fill: '#fff', size: 10.5});
    if (i < 2) s += line (x + 206, 53, x + 235, 53, SOFT, 2, 'marker-end="url(#as)"');
    s += line (x + 102, 94, x + 102, 118, '#00763a', 2.5) + `<path d="M${x + 96} 115l6 8l6 -8z" fill="#00763a"/>`;
    s += rect (x + 14, 125, 176, 28, '#e5f3ea', 5) + text (x + 102, 143, out, {a: 'middle', b: 1, size: 12});
  });
  s += text (220, 108, t.no, {a: 'middle', size: 10.5, fill: SOFT}) + text (458, 108, t.no, {a: 'middle', size: 10.5, fill: SOFT});
  return svg (156, s);
}

function figLine (t) {
  const cols = [[22, '1200'], [76, '-27'], [126, '2.5'], [176, '640'], [240, 'CQ VK9ZZZ QH70'], [440, 'q0'], [476, '(B)']];
  let s = rect (0, 0, 680, 40, '#fff', 6, `stroke="${NAVY}" stroke-width="1.5"`) + rect (470, 7, 36, 26, '#fbd3c1', 4);
  const mid = [38, 89, 139, 189, 297, 449, 488];
  cols.forEach (([x, v], i) => {s += text (x, 26, v, {mono: 1, size: 15, b: i === 6});});
  t.line.forEach ((v, i) => {
    if (i === 6) return;
    s += line (mid[i], 42, mid[i], 50, '#9aa5b1', 1) + text (mid[i], 63, v, {a: 'middle', size: 10.5, fill: SOFT});
  });
  s += `<path d="M508 20H530" stroke="${ORANGE}" stroke-width="2"/>` + text (535, 24, t.line[6], {b: 1, size: 12});
  return svg (68, s);
}

const legend = (t, y) => rect (150, y, 12, 12, BLUE, 2) + text (168, y + 10.5, t.old) + rect (250, y, 12, 12, ORANGE, 2) + text (268, y + 10.5, t.bes);

function figGain (t, rows) {
  const X = 170, W = 455, sc = v => v / 200 * W;
  const steady = rows.filter (r => !/Doppler/.test (r[0])), spread = rows.filter (r => /Doppler/.test (r[0]));
  let y = 18, marks = '', s = legend (t, 0);
  [steady, spread].forEach ((g, k) => {
    marks += text (0, y + 14, t.groups[k], {b: 1, size: 12.5, fill: NAVY});
    y += 20;
    for (const [name, db, a, b] of g) {
      marks += text (X - 8, y + 14, `${k ? name.replace (/ ?Doppler ?/, ' ').trim () : name.split (',')[0]}, ${db} dB`, {a: 'end'});
      marks += (a > 0 ? hbar (X, y, sc (a), 9, BLUE) : '') + text (X + sc (a) + 5, y + 8, a, {size: 10.5});
      marks += (b > 0 ? hbar (X, y + 11, sc (b), 9, ORANGE) : '') + text (X + sc (b) + 5, y + 19.5, b, {size: 10.5, b: 1});
      y += 25;
    }
    y += 4;
  });
  for (let v = 0; v <= 200; v += 50) s += line (X + sc (v), 34, X + sc (v), y, v ? GRID : '#9aa5b1', 1) + text (X + sc (v), y + 14, v, {a: 'middle', size: 10.5, fill: SOFT});
  return svg (y + 32, s + marks + text (X + W / 2, y + 29, t.files, {a: 'middle', size: 11, fill: SOFT}));
}

function figCpu (t, rows) {
  const X = 150, W = 470, sc = v => v / 4000 * W;
  let y = 26, s = legend (t, 0), marks = '';
  rows.forEach (([, a, b], i) => {
    marks += text (X - 8, y + 18, t.cases[i], {a: 'end', size: 11.5});
    marks += hbar (X, y, sc (a), 13, BLUE) + text (X + sc (a) + 5, y + 11, a, {size: 11}) + hbar (X, y + 15, sc (b), 13, ORANGE) + text (X + sc (b) + 5, y + 26, b, {size: 11, b: 1});
    y += 40;
  });
  for (let v = 0; v <= 4000; v += 1000) s += line (X + sc (v), 22, X + sc (v), y - 4, v ? GRID : '#9aa5b1', 1) + text (X + sc (v), y + 10, v, {a: 'middle', size: 10.5, fill: SOFT});
  return svg (y + 28, s + marks + text (X + W / 2, y + 25, t.ms, {a: 'middle', size: 11, fill: SOFT}));
}

function figMenu (t) {
  const m = t.menu;
  let s = rect (0, 0, 34, 28, NAVY, 5) + [9, 14, 19].map (y => line (9, y, 25, y, '#fff', 2)).join ('');
  s += text (44, 19, '›', {size: 16, fill: SOFT}) + rect (58, 0, 112, 28, '#e3eaf3', 5) + text (114, 19, m[0], {a: 'middle', b: 1, size: 13});
  s += rect (58, 34, 330, 94, '#fff', 6, `stroke="#9aa5b1"`) + text (223, 48, '⋯', {a: 'middle', fill: SOFT});
  s += text (92, 68, m[1], {size: 12.5}) + text (92, 91, m[2], {size: 12.5});
  s += rect (62, 98, 322, 26, '#fbd3c1', 4) + `<path d="M72 111l5 5l9 -11" stroke="${INK}" stroke-width="2.5" fill="none"/>` + text (92, 116, m[3], {b: 1, size: 12.5});
  s += line (468, 111, 394, 111, ORANGE, 2.5, 'marker-end="url(#ao)"') + text (476, 115, m[4], {b: 1, size: 12.5});
  return svg (130, s);
}

const css = `
@page { size: A4; margin: 15mm 16mm 16mm 16mm; @bottom-left { content: "NBMODES-IC8TEM · Q65 Bessel"; font: 8pt "Segoe UI", sans-serif; color: #777; }
  @bottom-right { content: counter(page) " / " counter(pages); font: 8pt "Segoe UI", sans-serif; color: #777; } }
* { -webkit-print-color-adjust: exact; print-color-adjust: exact; }
body { font-size: 9.7pt; line-height: 1.38; font-family: "Segoe UI", "DejaVu Sans", sans-serif; }
header#title-block-header { background: ${NAVY}; border: 0; border-radius: 6pt; padding: 8pt 16pt; margin-bottom: 9pt; }
h1.title { color: #fff; font-size: 22pt; border: 0; padding: 0; } p.subtitle { color: #dbe7f6; font-size: 11pt; }
h1 { font-size: 15pt; page-break-before: auto; page-break-after: avoid; break-after: avoid; margin: 12pt 0 5pt; }
p { margin: 6pt 0; } ul { margin: 6pt 0; padding-left: 16pt; }
svg { display: block; font-family: "Segoe UI", "DejaVu Sans", sans-serif; }
figure { margin: 11pt 0 13pt; break-inside: avoid; } figcaption { margin-top: 5pt; } figcaption b { color: ${NAVY}; }
.tiles { display: flex; gap: 8pt; margin: 10pt 0; break-inside: avoid; }
.tiles div { flex: 1; border-radius: 6pt; padding: 7pt 10pt; background: #f3f6fa; border-top: 4pt solid ${NAVY}; }
.tiles b { display: block; font-size: 19pt; color: ${NAVY}; line-height: 1.25; } .tiles span { display: block; font-weight: 600; }
.tiles small { color: ${SOFT}; font-size: 8.5pt; }
td, th { padding: 2pt 6pt; } td code { word-break: break-word; font-size: 8.5pt; } li { break-inside: avoid; }
`;

// righe di una tabella del .md: celle senza grassetto, la tabella si riconosce dall'intestazione
function table (md, header) {
  const at = md.indexOf (`\n${header}`);
  if (at < 0) throw new Error (`tabella non trovata: ${header}`);
  return md.slice (at + 1).split ('\n\n')[0].split ('\n').slice (2).map (r => r.split ('|').slice (1, -1).map (c => c.trim ().replace (/\*\*/g, '')));
}

const tmp = mkdtempSync (join (tmpdir (), 'q65-bessel-'));
try {
  for (const lang of process.argv.slice (2).length ? process.argv.slice (2) : ['de', 'it', 'en']) {
    const t = L[lang];
    let md = readFileSync (join (docs, `Q65-BESSEL-${lang}.md`), 'utf8').replace (/\r\n/g, '\n');
    const title = md.match (/^# (.*)$/m)[1];
    const heads = md.split ('\n').filter (r => r.startsWith ('| ') && !r.startsWith ('|---'));
    const gain = table (md, heads.find (r => /\| dB \|/.test (r))).map (([n, db, a, b]) => [n, db, +a, +b]);
    const cpu = table (md, heads.find (r => r.includes (t.old) && !/\| dB \|/.test (r))).map (([n, a, b]) => [n, parseInt (a), parseInt (b)]);
    if (gain.length !== 11 || cpu.length !== 3 || [...gain, ...cpu].flat ().some (Number.isNaN)) throw new Error (`${lang}: tabelle non lette bene`);
    md = md.replace (/^# .*\n+/, '').replace (/^.*(English|Italiano).*·.*\n+/, '');   // titolo e riga delle lingue
    md = md.replace (/ [^.]*\[PDF\]\([^)]*\)\./, '');   // il rimando al PDF serve solo nel .md
    const put = (anchor, html) => {
      if (md.split (`\n${anchor}`).length !== 2) throw new Error (`${lang}: punto non trovato o doppio: ${anchor}`);
      md = md.replace (`\n${anchor}`, () => `\n\`\`\`{=html}\n${html}\n\`\`\`\n\n${anchor}`);
    };
    const figure = (n, body) => `<figure>${body}<figcaption><b>${t.fig} ${n}.</b> ${esc (t.cap[n - 1])}</figcaption></figure>`;
    put (t.afterShort, `<div class="tiles">${t.tiles.map (([v, a, b]) => `<div><b>${v}</b><span>${esc (a)}</span><small>${esc (b)}</small></div>`).join ('')}</div>`);
    put (t.fig1, figure (1, figMoon (t.moon)));
    put (t.fig2, figure (2, figGrid (t.grid)));
    put (t.fig3, figure (3, figFlow (t)));
    put (t.fig4, figure (4, figLine (t)));
    put (t.fig5, figure (5, figGain (t, gain)));
    put (t.fig6, figure (6, figCpu (t, cpu)));
    put (t.fig7, figure (7, figMenu (t)));
    const src = join (tmp, `${lang}.md`), extra = join (tmp, 'extra.css'), html = join (tmp, `${lang}.html`), pdf = join (docs, `Q65-BESSEL-${lang}.pdf`);
    writeFileSync (src, md);
    writeFileSync (extra, css);
    execFileSync ('pandoc', [src, '-f', 'markdown-smart', '-t', 'html5', '-s', '--shift-heading-level-by=-1', '-M', `lang=${lang}`, '-M', `title=${title}`,
      '-M', `subtitle=${t.subtitle}`, '-M', 'author-meta=IC8TEM', `--css=${join (docs, '../manual/print.css')}`, `--css=${extra}`, '--embed-resources', '-o', html], {stdio: 'inherit'});
    execFileSync (chrome, ['--headless', '--disable-gpu', '--no-first-run', `--user-data-dir=${join (tmp, 'profilo')}`, '--no-pdf-header-footer',
      `--print-to-pdf=${pdf}`, pathToFileURL (html).href], {stdio: 'ignore', timeout: 90000});
    console.log (pdf);
  }
} finally {
  try {rmSync (tmp, {recursive: true, force: true, maxRetries: 10, retryDelay: 300});} catch {console.error (`cartella temporanea rimasta: ${tmp}`);}
}
