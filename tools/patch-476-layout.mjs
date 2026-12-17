// IC8TEM-Claude (17/12, voce 476): il minimo nel layout per il popup esterno dell'orologio.
// Toglie il riquadro dell'orologio dalla testata di Attivita' di banda (al suo posto: nbmClockStart dopo 4 s),
// collega il tasto destro dello scarto NTP al menu nuovo, toglie la vecchia raccolta del DT (ora in nbmClockDtLine/Done)
// e le due funzioni nbmClockFixRefresh/nbmClockFixApply, che stanno in widgets/mainwindow_orologio.cpp.
// Lavora per testo (non per numero di riga): vale prima della divisione 468 su widgets/mainwindow_nbmlayout.cpp e, dopo,
// sui file divisi (si passano tutti: ogni pezzo deve stare in uno solo).
// Uso: node tools/patch-476-layout.mjs [--scrivi] file...   (senza --scrivi controlla soltanto)
import fs from 'node:fs';

const write = process.argv.includes('--scrivi');
const files = process.argv.slice(2).filter(a => a !== '--scrivi');
if (!files.length) files.push('widgets/mainwindow_nbmlayout.cpp');

// [inizio, fine (inclusa), sostituto]: il testo da inizio a fine (compresa) diventa sostituto
const cuts = [
  {name: 'riquadro nella testata',
   from: "          // IC8TEM-Claude (9/12, voce 2): avviso dell'orologio dentro la testata (non una finestra che blocca):",
   to: "          QTimer::singleShot (4000, this, [this] {nbmClockFixRefresh ();});   // primo controllo (poi NTP e decodifiche)",
   by: "          // IC8TEM-Claude (17/12, voce 476): l'avviso dell'orologio e' un popup esterno (widgets/mainwindow_orologio.cpp),\n" +
       "          // non piu' una riga sotto questa testata; primo controllo 4 s dopo l'avvio (poi NTP e decodifiche)\n" +
       "          QTimer::singleShot (4000, this, [this] {nbmClockStart ();});"},
  {name: 'posto del riquadro',
   from: "      if (h.title == ui->lh_decodes_title_label && m_nbmClockBox) h.layout->insertWidget (1, m_nbmClockBox);   // voce 2",
   to: null, by: null},
  {name: 'fumetto dello scarto NTP',
   from: 'clock->setToolTip (tr ("UTC time of this PC and its offset from the NTP server (right click: choose the server)"));',
   to: null,
   by: 'clock->setToolTip (tr ("UTC time of this PC and its offset from the NTP server (right click: clock correction and server)"));'},
  {name: 'collegamento della misura NTP',
   from: "    connect (ntp, &nbm::NtpCheck::measured, this, [this] {nbmClockFixRefresh ();});",
   to: null, by: null},
  {name: 'tasto destro dello scarto NTP',
   from: "    connect (clock, &QWidget::customContextMenuRequested, this, [this, ntp] {",
   to: "        ntp->query ();\n      });",
   by: "    // voce 476: correzione automatica, togli la correzione, server NTP (widgets/mainwindow_orologio.cpp)\n" +
       "    connect (clock, &QWidget::customContextMenuRequested, this, [this, clock] (QPoint const& pos) {nbmClockMenu (clock, pos);});"},
  {name: 'server nel fumetto dello scarto NTP',
   from: ".arg (ntp->server ()).arg (ntp->offsetSeconds (), 0, 'f', 3)",
   to: null,
   by: ".arg (ntp->usedServer ().isEmpty () ? ntp->server () : ntp->usedServer ()).arg (ntp->offsetSeconds (), 0, 'f', 3)"},
  {name: 'vecchia raccolta del DT',
   from: "  // IC8TEM-Claude (9/12, voce 2): DT medio per l'avviso dell'orologio, solo FT8/FT4 (negli altri modi il DT",
   to: "  if ((m_mode == \"FT8\" || m_mode == \"FT4\") && !m_transmitting) m_nbmDtTrack.addPeriod (dt, m_nbmStatN);\n  nbmClockFixRefresh ();",
   by: "  // voce 2 -> 476: il DT per l'orologio lo raccolgono nbmClockDtLine/nbmClockDtDone (widgets/mainwindow_orologio.cpp)"},
  {name: 'funzioni dell\'orologio',
   from: "// IC8TEM-Claude (9/12, COMMIT-MANCANTI voce 2): avviso dell'orologio nella testata di Attivita' di banda.",
   to: "  m_nbmClockHidden = 1e9;\n  nbmClockFixRefresh ();\n}\n",
   by: "// IC8TEM-Claude (17/12, voce 476): nbmClockFixRefresh e nbmClockFixApply stanno in widgets/mainwindow_orologio.cpp\n"},
];

const texts = files.map(f => {
  const raw = fs.readFileSync(f, 'utf8');
  return {f, crlf: raw.includes('\r\n'), t: raw.replace(/\r\n/g, '\n')};
});
let bad = 0;
for (const c of cuts) {
  const where = [];
  for (const x of texts) {
    let i = x.t.indexOf(c.from);
    while (i >= 0) { where.push({x, i}); i = x.t.indexOf(c.from, i + 1); }
  }
  if (where.length !== 1) { console.error(`${c.name}: trovato ${where.length} volte (atteso 1)`); bad++; continue; }
  const {x, i} = where[0];
  let end;
  if (c.to === null) {
    end = i + c.from.length;
    if (c.by === null && x.t[end] === '\n') end++;   // riga tolta tutta
  } else {
    const j = x.t.indexOf(c.to, i + c.from.length);
    if (j < 0) { console.error(`${c.name}: fine non trovata`); bad++; continue; }
    end = j + c.to.length;
    const span = x.t.slice(i, end);
    if (span.length > 12000) { console.error(`${c.name}: tratto troppo lungo (${span.length} caratteri)`); bad++; continue; }
  }
  const by = c.by === null ? '' : c.by;
  x.t = x.t.slice(0, i) + by + x.t.slice(end);
  console.log(`${c.name}: ${x.f}`);
}
// dopo: nessun resto del riquadro
for (const x of texts)
  for (const w of ['m_nbmClockBox', 'm_nbmClockText', 'm_nbmClockFixBtn', 'm_nbmClockUndoBtn', 'm_nbmClockHideBtn',
                   'm_nbmDtTrack', 'void MainWindow::nbmClockFixRefresh', 'void MainWindow::nbmClockFixApply'])
    if (x.t.includes(w)) { console.error(`resta ${w} in ${x.f}`); bad++; }
if (bad) { console.error(`${bad} problemi: niente scritto`); process.exit(2); }
if (!write) { console.log('controllo a vuoto riuscito (aggiungi --scrivi)'); process.exit(0); }
for (const x of texts) fs.writeFileSync(x.f, x.crlf ? x.t.replace(/\n/g, '\r\n') : x.t);
console.log('scritto');
