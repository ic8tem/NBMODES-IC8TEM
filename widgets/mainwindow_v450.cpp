// IC8TEM-Claude (16/12, voce 450, IV3DXW: «combinare più ricevitori»; IC8TEM: «Strada 1 subito», «Solo per
// KiwiSDR/remoti»): doppio ascolto SDR + radio misurabile e piu' sicuro.
//  - contatori S+R / solo S / solo R per banda e per periodo, nel riquadro Stato e nel registro verboso, con una riga
//    riassuntiva ogni 15 minuti (00, 15, 30, 45): IV3DXW confronta due antenne scambiandole a blocchi;
//  - differenza di dB S-R sulle righe sentite da tutti e due (quale antenna sente meglio);
//  - a scelta: segno «S+R» (con «S +n dB» se l'SDR ha sentito meglio) e «R» sulle righe della radio, WAV dell'SDR di
//    ogni periodo accanto a quello della radio (…_S.wav), per confrontare fuori linea;
//  - freno: le righe «solo S» di un ricevitore lontano (KiwiSDR, SpyServer, rtl_tcp/TCI/SDRangel non di casa) non
//    fanno partire risposte automatiche; il clic dell'operatore resta libero, con un SDR di casa resta tutto com'era.
// Le regole stanno in widgets/NbmDiversity.hpp (test_nbm_diversity); qui solo i collegamenti con la finestra.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "models/Bands.hpp"
#include "Decoder/decodedtext.h"
#include "Audio/NbmRtlTcp.hpp"
#include "Audio/NbmTciIq.hpp"
#include "NbmClockFix.hpp"
#include "NbmDiversity.hpp"
#include "nbm_dual_listen.hpp"
#include <QCheckBox>
#include <QDataStream>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

namespace
{
  char const * const kMarks = "NBM/Sdr/DivMarks";   // segni S+R / R sulle righe della radio (spento di serie)
  char const * const kWav = "NBM/Sdr/DivWav";       // WAV dell'SDR accanto a quello della radio (spento di serie)

  // ora sull'orologio corretto (voce 396), come i periodi del secondo canale (revisione 16/12, punto 7)
  qint64 nowMs ()
  {
    return nbm::clockfix::fromPc (QDateTime::currentMSecsSinceEpoch ());
  }

  QString signedDb (double v)
  {
    return (v >= 0 ? QStringLiteral ("+") : QString {}) + QString::number (v, 'f', 1);
  }

  // una riga del registro: «S+R 120, solo S 14 (9%), solo R 30 (18%), S-R medio +1,2 dB su 118 (SDR meglio 70, radio 30)»
  QString tallyText (nbm::diversity::Tally const& t)
  {
    using nbm::diversity::percent;
    auto s = QStringLiteral ("S+R %1, solo S %2 (%3%), solo R %4 (%5%)")
      .arg (t.both).arg (t.sdrOnly).arg (percent (t.sdrOnly, t)).arg (t.radioOnly).arg (percent (t.radioOnly, t));
    if (t.dbN > 0)
      s += QStringLiteral (", S-R medio %1 dB su %2 (SDR meglio %3, radio meglio %4)")
        .arg (signedDb (t.meanDiff ())).arg (t.dbN).arg (t.sdrBetter).arg (t.radioBetter);
    return s;
  }

  // WAV a 12 kHz, 16 bit, mono (come quelli della radio), scritto fuori dal thread della finestra
  void writeWav12k (QString const& path, QVector<short> const& x)
  {
    QFile f {path};
    if (!f.open (QIODevice::WriteOnly)) return;
    QDataStream o {&f};
    o.setByteOrder (QDataStream::LittleEndian);
    quint32 const bytes = quint32 (x.size ()) * 2;
    o.writeRawData ("RIFF", 4); o << quint32 (36 + bytes);
    o.writeRawData ("WAVE", 4);
    o.writeRawData ("fmt ", 4); o << quint32 (16) << quint16 (1) << quint16 (1) << quint32 (12000)
                                  << quint32 (24000) << quint16 (2) << quint16 (16);
    o.writeRawData ("data", 4); o << bytes;
    o.writeRawData (reinterpret_cast<char const *> (x.constData ()), int (bytes));
  }
}

// IC8TEM-Claude (17/12, voce 457, verifica 451 R2-5): nbmDivOn e nbmDivRemoteSecond girano per ogni riga della radio;
// il ricevitore lontano (3-4 letture del .ini e per TCI anche un URL) si rilegge al massimo ogni 2 s; SameFreq si legge
// sempre (una lettura sola), cosi' accendere o spegnere il doppio ascolto vale subito (revisione avversaria)
void MainWindow::nbmDivRefreshCache () const
{
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  if (!nbm::diversity::cacheStale (now, m_nbmDivCacheMs, 2000)) return;
  m_nbmDivCacheMs = now;
  m_nbmDivRemoteCached = nbmDivRemoteSecondNow ();
}

bool MainWindow::nbmDivOn () const
{
  return m_settings->value ("NBM/Sdr/SameFreq", false).toBool ();
}

bool MainWindow::nbmDivRemoteSecond () const
{
  nbmDivRefreshCache ();
  return m_nbmDivRemoteCached;
}

QString MainWindow::nbmDivBand () const
{
  auto const b = m_config.bands ()->find (m_operatingFrequency.rx ());
  return b.isEmpty () ? QStringLiteral ("?") : b;
}

// IC8TEM (16/12): «kiwisdr, kiwisdr-audio, spyserver, e rtl_tcp/TCI solo se l'host non è locale». L'host e' quello che
// usa davvero la sorgente (rtl_tcp: indirizzo predefinito se il campo e' vuoto; TCI: anche il controllo della radio)
bool MainWindow::nbmDivRemoteSecondNow () const
{
  auto const backend = m_nbmSdrBackend;   // voce 565: quello in uso, anche mentre MAP65 e QMAP ne usano un altro
  auto const device = m_nbmSdrDevice;
  QString host = device;
  if (backend == QLatin1String ("rtl_tcp"))
    host = nbm::rtltcp::parseDevice (device).host;
  else if (backend == QLatin1String ("tci"))
    {
      QString ctl;
      int rx = 0;
      if (m_config.is_tci ())
        {
          ctl = m_settings->value ("Configuration/CATTCIPort").toString ().trimmed ();
          if (ctl.isEmpty ()) ctl = QStringLiteral ("localhost:40001");
          rx = m_config.rig_name () == "TCI-client2" ? 1 : 0;
        }
      auto const pick = nbm::tciiq::choose (device, ctl, rx);
      // dall'indirizzo ws://…: un IPv6 ha le parentesi quadre (in hostPort no) (revisione 16/12, punto 6)
      host = pick.main.ok ? QUrl {pick.main.url}.host () : device;
    }
  else if (backend == QLatin1String ("sdrangel"))
    host = m_settings->value ("NBM/Sdr/AngelApi", "127.0.0.1:8091").toString ();
  return nbm::diversity::remoteSource (backend, host);
}

// la riga «solo S» di un ricevitore lontano non fa partire risposte automatiche: riga nel registro quando avrebbe
// potuto farlo (un CQ o una chiamata per me, con una funzione automatica accesa), per non riempirlo con ogni riga.
// La riga si ricorda anche per le risposte che arrivano da altri programmi via UDP (nbmDivRefuseUdp*)
void MainWindow::nbmDivBrakeLog (DecodedText const& d)
{
  m_nbmDivGuard.noteSdrOnly (nbm::diversity::lineMs (nowMs (), d.string ().left (6)), d.message0 ());
  bool const anyAuto = m_config.Wait_features_enabled () || ui->cbAutoSeq->isChecked () || ui->autoButton->isChecked ()
    || ui->DX_Call_Button->isChecked () || autoRespondPolicy () != AutoRespondPolicy::None;
  if (!anyAuto) return;
  auto const msg = d.message ().simplified ();
  auto const me = Radio::base_callsign (m_config.my_callsign ());
  bool const cq = msg.startsWith (QLatin1String ("CQ ")) || msg.startsWith (QLatin1String ("QRZ "));
  bool const toMe = !me.isEmpty () && Radio::base_callsign (msg.section (QLatin1Char (' '), 0, 0)) == me;
  if (!cq && !toMe) return;
  LOG_INFO ("Doppio ascolto (voce 450): risposta automatica bloccata, riga solo S da un ricevitore lontano ("
            << m_nbmSdrBackend << "): " << msg);
}

// cambio di modo: i periodi aperti si chiudono col passo vecchio
void MainWindow::nbmDivSync ()
{
  qint64 const per = qint64 (m_TRperiod * 1000);
  if (per > 0 && per != m_nbmDiv.periodMs ()) nbmDivReport (m_nbmDiv.setPeriodMs (per, nowMs ()));
}

// riga della radio (anche della fase tardiva), col dB per il confronto S-R. Non le righe di un WAV riaperto
// (revisione 16/12, punto 8)
void MainWindow::nbmDivNoteRadio (DecodedText const& d)
{
  if (m_diskData) return;
  // anche col secondo canale su un'altra frequenza o prima del primo periodo dell'SDR: la radio ha sentito questa
  // stazione, una risposta UDP e' libera (revisione 16/12, punto 4)
  if (nbmDivRemoteSecond ())
    m_nbmDivGuard.noteRadio (nbm::diversity::lineMs (nowMs (), d.string ().left (6)), d.message0 ());
  if (!nbmDivOn ()) return;
  nbmDivSync ();
  auto const hms = d.string ().left (6);
  qint64 const ms = nbm::diversity::lineMs (nowMs (), hms);
  auto const msg = d.message0 ().trimmed ();
  auto const late = m_nbmDiv.noteRadio (ms, nbmDivBand (), nbm::dual::key (msg), hms, msg, d.snr ());
  if (!late.found) return;
  // IC8TEM-Claude (31/12, voce 771): riga gia' data come «solo S»: il suo «[S]» diventa «[S+R]». Quella della radio si scrive
  // fra un attimo e, a pari frequenza, prende il posto di quella dell'SDR: il segno va anche a lei, dopo, se no sparirebbe
  auto const mark = nbm::diversity::bothMark (d.snr (), late.sdrDb);
  LOG_INFO ("Doppio ascolto (voce 771): la radio ha trovato dopo una riga «solo S», ora S+R: " << msg);
  for (auto * w : {ui->decodedTextBrowser, ui->decodedTextBrowser2}) w->nbmUpgradeSdrMark (late.hms, late.msg, mark);
  QTimer::singleShot (0, this, [this, hms, msg, mark] {nbmDivMark (hms, msg, mark);});
}

void MainWindow::nbmDivBoth (QString const& utc, int sdrDb, QString const& msg)
{
  nbmDivSync ();
  qint64 const ms = nbm::diversity::lineMs (nowMs (), utc);
  auto const hit = m_nbmDiv.noteBoth (ms, nbmDivBand (), nbm::dual::key (msg), sdrDb);
  if (hit.found && m_settings->value (kMarks, false).toBool ())
    nbmDivMark (hit.hms, hit.msg, nbm::diversity::bothMark (hit.radioDb, sdrDb));
}

void MainWindow::nbmDivSdrOnly (QString const& utc, int sdrDb, QString const& msg)
{
  nbmDivSync ();
  m_nbmDiv.noteSdrOnly (nbm::diversity::lineMs (nowMs (), utc), nbmDivBand (), nbm::dual::key (msg), sdrDb,
                        utc.left (6), msg.trimmed ().left (37).trimmed ());
}

// periodo del secondo canale mandato al decoder (non saltato per la TX); WAV a scelta; chiusura dei periodi finiti.
// Solo un periodo quasi intero (almeno l'80%) conta come «decodificato dall'SDR»: con un KiwiSDR che si ricollega a
// meta' periodo MSHV non decodifica (FT8 sotto 6 s, FT4 sotto 4 s) e le righe della radio sarebbero «solo R»
// (revisione 16/12, punto 2)
void MainWindow::nbmDivSdrPeriod (QString const& utc, QVector<short> const& samples)
{
  if (!nbmDivOn ()) return;
  nbmDivSync ();
  qint64 const now = nowMs ();
  qint64 const start = nbm::diversity::lineMs (now, utc);
  qint64 const per = m_nbmDiv.periodMs ();
  // voce 457 (verifica 451, punto 7): soglia dell'80 % in NbmDiversity.hpp, prima sbagliata di un fattore 1000
  if (nbm::diversity::sdrPeriodComplete (samples.size (), per)) m_nbmDiv.noteSdrDecoded (start, nbmDivBand ());
  else LOG_INFO ("Doppio ascolto (voce 450): periodo " << utc << " dell'SDR incompleto (" << samples.size ()
                 << " campioni), le righe della radio non contano come solo R");
  // solo con «Salva tutto» nel menu File, come il WAV della radio (con «Salva solo i decodificati» quello si cancella)
  if (m_settings->value (kWav, false).toBool () && m_saveAll && start >= 0 && per > 0 && !m_diskData)
    {
      // stesso nome del WAV della radio (yyMMdd_hhmmss.wav) con «_S»; in FT4 il periodo delle 12:00:07,5 la radio
      // lo chiama 120008: inizio vero del periodo arrotondato in su al secondo (revisione 16/12, punto 9)
      qint64 const idx = nbm::diversity::periodIndex (start, per);
      qint64 const name = (idx * per + 999) / 1000 * 1000;
      auto const path = m_config.save_directory ().absoluteFilePath (
        QDateTime::fromMSecsSinceEpoch (name, Qt::UTC).toString ("yyMMdd_hhmmss") + QStringLiteral ("_S.wav"));
      QVector<short> const copy = samples;   // condivisa, nessuna copia vera finche' nessuno la cambia
      QtConcurrent::run ([path, copy] {writeWav12k (path, copy);});
    }
  nbmDivReport (m_nbmDiv.flush (now));
  m_nbmDivGuard.prune (now);
}

// IC8TEM (16/12): «Segnale remoto nell'UDP». Le righe «solo S» lontane vanno agli altri programmi come sempre (spot,
// mappe); se uno di loro risponde (Reply su quella riga, Free Text da trasmettere a una stazione sentita solo da li')
// la risposta si ferma come quella automatica, con una riga nel registro e una nella barra di stato
bool MainWindow::nbmDivRefuseUdpReply (QString const& hms, QString const& msg)
{
  m_nbmDivGuard.prune (nowMs ());   // righe vecchie anche col secondo canale fermo da ore (revisione 16/12, punto 5)
  if (!m_nbmDivGuard.blockReply (nowMs (), hms, msg)) return false;
  LOG_INFO ("Doppio ascolto (voce 450): Reply UDP da un altro programma bloccato, riga solo S da un ricevitore lontano ("
            << m_nbmSdrBackend << "): " << hms << " " << msg.simplified ());
  showStatusRefusal (tr ("UDP reply refused: the line was heard only by the remote SDR"));
  return true;
}

bool MainWindow::nbmDivRefuseUdpFreeText (QString const& text)
{
  m_nbmDivGuard.prune (nowMs ());
  if (!m_nbmDivGuard.blockFreeText (nowMs (), text)) return false;
  LOG_INFO ("Doppio ascolto (voce 450): Free Text UDP da un altro programma bloccato, stazione sentita solo da un "
            "ricevitore lontano (" << m_nbmSdrBackend << "): " << text.simplified ());
  showStatusRefusal (tr ("UDP free text refused: the station was heard only by the remote SDR"));
  return true;
}

// Configure con DX call (e «genera i messaggi»): con la TX gia' accesa al periodo dopo partirebbe la chiamata a quella
// stazione (revisione 16/12, punto 1)
bool MainWindow::nbmDivRefuseUdpDxCall (QString const& call)
{
  m_nbmDivGuard.prune (nowMs ());
  if (!m_nbmDivGuard.remoteOnlyCall (nowMs (), call)) return false;
  LOG_INFO ("Doppio ascolto (voce 450): DX call via UDP (Configure) da un altro programma non applicato, stazione sentita "
            "solo da un ricevitore lontano (" << m_nbmSdrBackend << "): " << call.simplified ());
  showStatusRefusal (tr ("UDP DX call refused: the station was heard only by the remote SDR"));
  return true;
}

// righe del registro (per periodo e ogni 15 minuti) e segni «R» a scelta
void MainWindow::nbmDivReport (nbm::diversity::FlushResult const& r)
{
  bool const marks = m_settings->value (kMarks, false).toBool ();
  for (auto const& p : r.periods)
    {
      LOG_INFO ("DIVERSITA' periodo " << QDateTime::fromMSecsSinceEpoch (p.startMs, Qt::UTC).toString ("hhmmss")
                << " " << p.band << ": " << tallyText (p.tally));
      if (marks)
        for (auto const& l : p.radioOnly) nbmDivMark (l.hms, l.msg, QStringLiteral ("R"));
    }
  for (auto const& b : r.blocks)
    for (auto it = b.byBand.constBegin (); it != b.byBand.constEnd (); ++it)
      LOG_INFO ("DIVERSITA' 15 minuti " << QDateTime::fromMSecsSinceEpoch (b.startMs, Qt::UTC).toString ("hh:mm") << "-"
                << QDateTime::fromMSecsSinceEpoch (b.startMs + nbm::diversity::kBlockMs, Qt::UTC).toString ("hh:mm")
                << " UTC " << it.key () << ": " << tallyText (it.value ()));
}

void MainWindow::nbmDivMark (QString const& hms, QString const& msg, QString const& mark)
{
  ui->decodedTextBrowser->nbmAppendLineMark (hms, msg, mark);
  ui->decodedTextBrowser2->nbmAppendLineMark (hms, msg, mark);
}

// IC8TEM-Claude (31/12, voce 771, IK0NHT: «Come si interpreta l'assenza di indicazioni sulla fonte?»)
QString MainWindow::marksHelp ()
{
  return tr ("Marks in Band Activity: «[S]» = heard only by the SDR; it becomes «[S+R]» if the radio finds the same line later. "
             "A radio line has no mark when the marks of the radio lines are off, when the period is not counted yet («[R]» "
             "comes after about three periods), when the SDR did not receive at least 80% of that period, or when the period "
             "was skipped because you were transmitting.");
}

// riquadro Stato, riga SDR: blocco di 15 minuti in corso sulla banda della radio (periodi gia' chiusi)
QString MainWindow::nbmDivStatusText () const
{
  auto const band = nbmDivBand ();
  auto const t = m_nbmDiv.currentBlock ().value (band);
  qint64 const start = m_nbmDiv.currentBlockStartMs ();
  auto const since = start >= 0 ? QDateTime::fromMSecsSinceEpoch (start, Qt::UTC).toString ("hh:mm") : QStringLiteral ("--:--");
  return tr ("S+R %1 · S only %2 · R only %3 (%4, from %5 UTC)").arg (t.both).arg (t.sdrOnly).arg (t.radioOnly).arg (band, since);
}

QString MainWindow::nbmDivStatusTip () const
{
  QString tip = tr ("Dual listening (S = SDR, R = radio): lines heard by both (S+R), only by the SDR (marked «[S]») and only by "
                    "the radio, in blocks of 15 minutes (00, 15, 30, 45), counted when the period is over. "
                    "The verbose log has one line per period and a summary every 15 minutes.")
    + QStringLiteral ("\n") + marksHelp ();
  auto const add = [&] (QString const& title, QMap<QString, nbm::diversity::Tally> const& m) {
      for (auto it = m.constBegin (); it != m.constEnd (); ++it)
        {
          auto const& t = it.value ();
          tip += QStringLiteral ("\n") + title + QStringLiteral (" ") + it.key () + QStringLiteral (": ")
            + tr ("S+R %1 · S only %2 · R only %3").arg (t.both).arg (t.sdrOnly).arg (t.radioOnly);
          if (t.dbN > 0) tip += QStringLiteral (" · ") + tr ("S-R %1 dB").arg (signedDb (t.meanDiff ()));
        }
    };
  auto const& last = m_nbmDiv.lastBlock ();
  if (!last.byBand.isEmpty ())
    add (tr ("Previous 15 minutes (%1 UTC)").arg (QDateTime::fromMSecsSinceEpoch (last.startMs, Qt::UTC).toString ("hh:mm")), last.byBand);
  add (tr ("Since the program started"), m_nbmDiv.totals ());
  if (nbmDivRemoteSecond ())
    tip += QStringLiteral ("\n") + tr ("Remote receiver: the lines heard only by the SDR do not start automatic answers.");
  return tip;
}

// popup 7: le due scelte della voce 450, salvate col pulsante «Attiva il doppio ascolto»
void MainWindow::nbmDivPopupOptions (QVBoxLayout * v, QDialog * d)
{
  auto * marks = new QCheckBox {tr ("Mark the radio lines «S+R» (with «S +n dB» when the SDR heard better) and «R»")};
  marks->setChecked (m_settings->value (kMarks, false).toBool ());
  marks->setToolTip (marksHelp ());
  auto * wav = new QCheckBox {tr ("Save the SDR audio of each period next to the radio WAV (…_S.wav)")};
  wav->setChecked (m_settings->value (kWav, false).toBool ());
  wav->setToolTip (tr ("For comparing the two receivers later. Only with File › Save › Save all, like the radio WAV. "
                       "About 360 kB every 15 s."));
  v->addWidget (marks);
  v->addWidget (wav);
  connect (d, &QDialog::accepted, this, [this, marks, wav] {
      m_settings->setValue (kMarks, marks->isChecked ());
      m_settings->setValue (kWav, wav->isChecked ());
      LOG_INFO ("Doppio ascolto (voce 450): segni S+R/R " << (marks->isChecked () ? "accesi" : "spenti")
                << ", WAV dell'SDR " << (wav->isChecked () ? "accesi" : "spenti")
                << (nbmDivRemoteSecond () ? ", ricevitore lontano: righe solo S senza risposte automatiche" : ""));
    });
}
